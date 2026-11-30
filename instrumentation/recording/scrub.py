"""Replace personal data in a recording with text of the same length.

The harness runs the same bytes through the C version and the original, so a changed name or path
gives a valid test as long as the length stays (a string length decides loops and copies).
Library for trim_snapshot.py.

What it replaces:
- The Windows user name and the folders of this PC (found from the environment).
- Names in a list file, one name for each line (build/scrub_names.txt, never in git).
- Text strings in the fields of the game structures that hold a player name
  (the "names" list of the target file: rva, stride, count, offset, size).
- IPv4 addresses written as text.

The replacement of a name is the same length: "Name01" and "x" to fill.
"""
import os
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PAGE = 4096
IPV4_TEXT = re.compile(rb'(?<![0-9.])(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})(?![0-9])')
PASSWORD = re.compile(rb'(?i)(passw[a-z]*=)([ -~]+?)(?=[\x00\r\n]|$)')
HEX = re.compile(r'^[0-9a-fA-F]*$')
# Addresses that are not private data: the loopback and the "any" address.
# The two game servers of the author are public: their addresses stay (they are also in the call file as bytes).
KEEP_BINARY = {bytes([216, 55, 186, 104]), bytes([66, 96, 149, 1]), bytes(4), bytes([127, 0, 0, 1])}
KEEP_IPS = {b'0.0.0.0', b'127.0.0.1', b'255.255.255.255', b'216.55.186.104', b'66.96.149.1'}


def placeholder(index, length):
    base = f'Name{index:02d}'
    return (base + 'x' * length)[:length]


class Scrubber:
    def __init__(self, secrets, fills=None):
        # page index -> [(offset in the page, bytes)]: fields that the data pages overwrite (addresses of players).
        self.fills = fills or {}
        # Longest first, so a name that holds a shorter name is replaced as a whole.
        self.secrets = sorted({s for s in secrets if len(s) >= 3}, key=len, reverse=True)
        self.map = {s: placeholder(i, len(s)) for i, s in enumerate(self.secrets)}
        self.hits = {s: 0 for s in self.secrets}
        self.ips = 0

    @classmethod
    def from_snapshot(cls, header, pages, regions, m, args_file, names_file=None, fields=()):
        secrets = set()
        home = Path(os.path.expanduser('~'))
        user = home.name
        for v in (user, os.environ.get('USERNAME', ''), os.environ.get('COMPUTERNAME', '')):
            if v:
                secrets.add(v)
        for part in user.replace('_', ' ').split():
            secrets.add(part)
        # The short form of the user folder, as the shell writes it (LUIZHE~1).
        if len(user) > 8:
            secrets.add(user.replace(' ', '')[:6].upper() + '~1')
        nf = Path(names_file) if names_file else ROOT / 'build' / 'scrub_names.txt'
        if nf.exists():
            for line in nf.read_text(encoding='utf-8').splitlines():
                if line.strip():
                    secrets.add(line.strip())
        _, base, data_rva, size, _ = header
        fills = {}
        for f in fields:
            if 'fill' in f:
                fill = bytes.fromhex(f['fill'])
                for i in range(f['count']):
                    at = f['rva'] - data_rva + i * f['stride'] + f['offset']
                    for k in range(0, f['size'], len(fill)):
                        page, within = divmod(at + k, PAGE)
                        fills.setdefault(page, []).append((within, fill[:f['size'] - k]))
            else:
                secrets.update(read_names(header, pages, m, f))
        return cls({s.encode('latin-1', 'replace') for s in secrets if s}, fills)

    def page(self, index, data):
        """A data page after the fixed fields (player addresses) have their new value."""
        if index not in self.fills:
            return data
        out = bytearray(data)
        for within, fill in self.fills[index]:
            out[within:within + len(fill)] = fill
        return bytes(out)

    # -- bytes

    def bytes(self, data):
        out = data
        for s in self.secrets:
            # A name inside a longer word is not the name ("sub" in "subway").
            # The case does not matter: the system writes the name of the PC in capitals and the game does not.
            word = re.compile(rb'(?<![A-Za-z0-9])' + re.escape(s) + rb'(?![A-Za-z0-9])', re.I)
            found = len(word.findall(out))
            if found:
                self.hits[s] += found
                rep = self.map[s].encode('latin-1')
                out = word.sub(lambda mo: rep, out)
            wide = re.compile(re.escape(s.decode('latin-1').encode('utf-16-le')), re.I)
            found = len(wide.findall(out))
            if found:
                self.hits[s] += found
                rep = self.map[s].encode('latin-1').decode('latin-1').encode('utf-16-le')
                out = wide.sub(lambda mo: rep, out)
        # A "password=" line of the settings: the value stays the same length.
        out = PASSWORD.sub(lambda mo: mo.group(1) + b'x' * len(mo.group(2)), out)

        def ip(mo):
            if mo.group(0) in KEEP_IPS:
                return mo.group(0)
            self.ips += 1
            return re.sub(rb'\d', b'1', mo.group(0))  # same length, still a valid address
        return IPV4_TEXT.sub(ip, out)

    # -- the call file

    def text(self, text):
        lines = []
        for line in text.split('\n'):
            if line.startswith(('R', 'E', 'Z', 'S')) and ':' in line:
                line = ' '.join(self._token(tok) for tok in line.split(' '))
            lines.append(line)
        return '\n'.join(lines)

    def _token(self, tok):
        if ':' not in tok:
            return tok
        head, _, blob = tok.rpartition(':')
        if len(blob) < 6 or len(blob) % 2 or not HEX.match(blob):
            return tok
        raw = bytes.fromhex(blob)
        new = self.bytes(raw)
        # A sockaddr_in (16 bytes, family 2): the address of a player becomes the loopback.
        if len(new) == 16 and new[:2] == b'\x02\x00' and new[4:8] not in KEEP_BINARY:
            new = new[:4] + b'\x7f\x00\x00\x01' + new[8:]
        return tok if new == raw else head + ':' + new.hex()

    def report(self):
        used = [(s.decode('latin-1'), n) for s, n in self.hits.items() if n]
        print(f'scrub: {len(self.secrets)} names to find, replaced {sum(n for _, n in used)} times '
              f'({len(used)} different), {self.ips} address(es) in text')


def read_names(header, pages, m, field):
    """The text of one field in every record of a global array, from the data pages."""
    _, base, data_rva, size, _ = header
    rva, stride, count, off, length = (field[k] for k in ('rva', 'stride', 'count', 'offset', 'size'))
    names = set()
    for i in range(count):
        at = rva - data_rva + i * stride + off
        page, within = divmod(at, PAGE)
        if page not in pages or within + length > PAGE:
            continue
        raw = bytes(m[pages[page] + within:pages[page] + within + length]).split(b'\0')[0]
        if len(raw) >= 3 and all(32 <= c < 127 for c in raw):
            names.add(raw.decode('latin-1'))
    return names
