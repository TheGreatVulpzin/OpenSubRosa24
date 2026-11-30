"""Make a small recording that can go into git: only the pages the calls touch, with no personal data.

A recording holds a snapshot of the game memory (hundreds of MB) and the recorded calls. The
short call file (sv_args.min.txt, see instrumentation/lift/min_calls.py) reads a small part of it.
This script:

1. Runs the harness in touch mode (HARNESS_TOUCH) on the short call file, once with the original
   function and once with the C version of each call. Every page of the snapshot has no access
   until a call reads or writes it, so the harness knows which pages matter.
2. Writes a new snapshot with only those pages (same format, so harness and gate read it as before).
3. Replaces names, addresses and paths with text of the same length, in the snapshot and in the
   calls (instrumentation/recording/scrub.py).

Output folder: sv_snapshot.bin and sv_args.txt. The gate target lists it with "dir".

Usage:
  python -I instrumentation/recording/trim_snapshot.py --target client_win --recording NAME --out DIR
"""
import argparse
import mmap
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'instrumentation' / 'lift'))
sys.path.insert(0, str(ROOT / 'instrumentation' / 'recording'))
from gate import load_target  # noqa: E402

PAGE = 4096
MAGIC = 0x50414e53
END = 0xffffffff


def read_snapshot(path):
    """(header fields, {page index: offset in file}, [(base, size, offset in file)], mmap)."""
    f = open(path, 'rb')
    m = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
    magic, base, data_rva, size, cw = struct.unpack_from('<IIIIH', m, 0)
    if magic != MAGIC:
        raise SystemExit(f'{path}: not a snapshot')
    pos = 18
    pages = {}
    while True:
        (idx,) = struct.unpack_from('<I', m, pos)
        pos += 4
        if idx == END:
            break
        pages[idx] = pos
        pos += PAGE
    regions = []
    while pos + 8 <= len(m):
        rbase, rsize = struct.unpack_from('<II', m, pos)
        pos += 8
        regions.append((rbase, rsize, pos))
        pos += rsize
    return (magic, base, data_rva, size, cw), pages, regions, m


def run_touch(t, args_file, snapshot, lifted, out_file, env_dir):
    env = dict(os.environ, SV_UI_WIDTH='220', HARNESS_ENV_DIR=str(env_dir), HARNESS_RESET='1',
               HARNESS_TOUCH=str(out_file))
    if lifted:
        env['HARNESS_TOUCH_LIFTED'] = '1'
    for key, value in t.get('env', {}).items():
        env[key] = str(ROOT / value) if (ROOT / value).exists() else value
    if t.get('path_prepend'):
        env['PATH'] = os.pathsep.join(str(ROOT / p) for p in t['path_prepend']) + os.pathsep + env.get('PATH', '')
    p = subprocess.run([str(t['harness']), str(t['image']), str(snapshot), str(args_file)],
                       capture_output=True, text=True, errors='replace', env=env, cwd=ROOT)
    if not Path(out_file).exists():
        raise SystemExit(f'the harness wrote no touch file (exit {p.returncode}):\n{p.stdout[-2000:]}\n{p.stderr[-2000:]}')
    return p.returncode


def read_touch(path, data_pages, heap):
    """data_pages and heap map a page (index or address) to the kinds seen: 1 read first, 2 write first."""
    for line in Path(path).read_text().splitlines():
        what, value, kind = line.split()
        target = data_pages if what == 'D' else heap
        key = int(value) if what == 'D' else int(value, 16)
        target[key] = target.get(key, 0) | int(kind)


def write_trimmed(out, header, pages, regions, m, data_touched, heap_touched, scrub, page_scrub=lambda i, b: b):
    magic, base, data_rva, size, cw = header
    kept_pages = kept_heap = 0
    with open(out, 'wb') as f:
        f.write(struct.pack('<IIIIH', magic, base, data_rva, size, cw))
        for idx in sorted(data_touched):
            if idx in pages:
                f.write(struct.pack('<I', idx))
                f.write(page_scrub(idx, scrub(bytes(m[pages[idx]:pages[idx] + PAGE]))))
                kept_pages += 1
        f.write(struct.pack('<I', END))
        for rbase, rsize, off in regions:
            first = (rbase & ~(PAGE - 1))
            run_start = None
            addr = first
            end = rbase + rsize
            # Maximal runs of touched pages inside the region.
            runs = []
            while addr < end:
                if addr in heap_touched:
                    if run_start is None:
                        run_start = addr
                elif run_start is not None:
                    runs.append((run_start, addr))
                    run_start = None
                addr += PAGE
            if run_start is not None:
                runs.append((run_start, addr))
            for a, b in runs:
                a = max(a, rbase)
                b = min(b, end)
                if b <= a:
                    continue
                f.write(struct.pack('<II', a, b - a))
                f.write(scrub(bytes(m[off + (a - rbase):off + (b - rbase)])))
                kept_heap += (b - a + PAGE - 1) // PAGE
    return kept_pages, kept_heap


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--target', required=True)
    ap.add_argument('--recording', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--read-only', action='store_true', help='drop the pages that calls only write')
    ap.add_argument('--no-scrub', action='store_true', help='keep the bytes as they are (a test run)')
    ap.add_argument('--reuse', help='folder with orig.txt and lifted.txt of an earlier run')
    a = ap.parse_args()
    t = load_target(a.target)
    rec = t['recordings_dir'] / a.recording
    snapshot = rec / 'sv_snapshot.bin'
    args_file = rec / 'sv_args.min.txt'
    if not snapshot.exists() or not args_file.exists():
        raise SystemExit(f'{rec}: needs sv_snapshot.bin and sv_args.min.txt (run min_calls.py first)')
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    work = Path(a.reuse) if a.reuse else Path(tempfile.mkdtemp(prefix='trim-', dir=t['out_dir']))
    work.mkdir(parents=True, exist_ok=True)
    data_pages, heap = {}, {}
    # The gate adds the hand-made calls to a recording marked "synth". They read pages of their own.
    touch_args = args_file
    entry = next((r for r in t['recordings'] if r['name'] == a.recording), {})
    if entry.get('synth') and t.get('synth') and t['synth'].exists():
        touch_args = work / 'args_with_synth.txt'
        touch_args.write_bytes(args_file.read_bytes() + b'\n' + t['synth'].read_bytes())
    for name, lifted in (('orig', False), ('lifted', True)):
        f = work / f'{name}.txt'
        if not (a.reuse and f.exists()):
            print(f'touch run: {name}')
            run_touch(t, touch_args, snapshot, lifted, f, work / f'env_{name}')
        read_touch(f, data_pages, heap)
    header, pages, regions, m = read_snapshot(snapshot)
    if a.read_only:
        # Data pages that no call read before it wrote them: a missing page of .data is zero, so the
        # content only matters if a call reads it. A heap page must exist, as the call writes to it.
        data_pages = {k: v for k, v in data_pages.items() if v & 1}
    print(f'touched: {len(data_pages)} data pages, {len(heap)} heap pages '
          f'(snapshot has {len(pages)} data pages, {len(regions)} heap regions)')
    if a.no_scrub:
        scrub = lambda b: b  # noqa: E731
        page_scrub = lambda i, b: b  # noqa: E731
        call_text = args_file.read_text(encoding='utf-8', errors='replace')
    else:
        import scrub as scrub_mod
        scrubber = scrub_mod.Scrubber.from_snapshot(header, pages, regions, m, args_file,
                                                   fields=t.get('scrub_fields', ()))
        scrub = scrubber.bytes
        page_scrub = scrubber.page
        call_text = scrubber.text(args_file.read_text(encoding='utf-8', errors='replace'))
        scrubber.report()
    kp, kh = write_trimmed(out / 'sv_snapshot.bin', header, pages, regions, m, data_pages, heap, scrub, page_scrub)
    (out / 'sv_args.txt').write_text(call_text, encoding='utf-8', newline='')
    size = (out / 'sv_snapshot.bin').stat().st_size + (out / 'sv_args.txt').stat().st_size
    print(f'wrote {out}: {kp} data pages, {kh} heap pages, {size / 1048576:.1f} MB')
    return 0


if __name__ == '__main__':
    sys.exit(main())
