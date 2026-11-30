"""Check that data/gate/ holds no personal data (docs/gate_data.md).

It looks at the bytes of each snapshot and at the decoded values of each call file:
- a Windows user folder must be a placeholder of scrub.py ("Name00xxx"),
- the value of each "password=" line must be only "x",
- no address in text, except the loopback and the public game servers,
- no user name or PC name of the PC that runs the check, and no line of build/scrub_names.txt.

Usage: python -I instrumentation/recording/check_gate_data.py    (exit code 1 when a rule fails)
"""
import os
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'instrumentation' / 'recording'))
import scrub  # noqa: E402

USER_FOLDER = re.compile(rb'(?i)[a-z]:\\users\\([^\\\x00"\r\n]+)')
PLACEHOLDER = re.compile(rb'^Name\d\dx*$')


def decoded_blobs(path):
    """The bytes of a snapshot, or each hex blob of a call file."""
    if path.suffix == '.bin':
        yield path.read_bytes()
        return
    for line in path.read_text(encoding='utf-8', errors='replace').splitlines():
        for token in line.split(' '):
            blob = token.rpartition(':')[2]
            if len(blob) >= 6 and len(blob) % 2 == 0 and scrub.HEX.match(blob):
                yield bytes.fromhex(blob)


def personal_words():
    words = set()
    home = Path(os.path.expanduser('~')).name
    for v in (home, os.environ.get('USERNAME', ''), os.environ.get('COMPUTERNAME', '')):
        words.update(w for w in v.replace('_', ' ').split() + [v] if len(w) >= 4)
    names = ROOT / 'build' / 'scrub_names.txt'
    if names.exists():
        words.update(w.strip() for w in names.read_text(encoding='utf-8').splitlines() if len(w.strip()) >= 3)
    return {w.encode('latin-1', 'replace') for w in words}


def main():
    words = personal_words()
    problems = []
    files = sorted(p for p in (ROOT / 'data' / 'gate').glob('*/*/*') if p.is_file())
    for path in files:
        seen = set()
        for blob in decoded_blobs(path):
            for mo in USER_FOLDER.finditer(blob):
                if not PLACEHOLDER.match(mo.group(1)):
                    seen.add('a user folder that is not a placeholder')
            for mo in scrub.PASSWORD.finditer(blob):
                if set(mo.group(2)) != {ord('x')}:
                    seen.add('a password value')
            for mo in scrub.IPV4_TEXT.finditer(blob):
                if mo.group(0) not in scrub.KEEP_IPS:
                    seen.add('an address in text')
            low = blob.lower()
            for w in words:
                if w.lower() in low:
                    seen.add('a name of this PC or of the names list')
        for why in sorted(seen):
            problems.append((path.relative_to(ROOT).as_posix(), why))
    for f, why in problems:
        print(f'{f}: {why}')
    print(f'{len(files)} files checked, {len(problems)} problem(s)')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
