"""Compare the built HVSGD.DLL with the original, segment by segment.

    python3 compare.py      exit 0 only when byte-identical

The original carries two bytes after its last NE structure: the CRC-16/ARC (reflected, 0xA001, start 0,
low byte first) of everything before them.  The module reads its own file at start-up and checks it
(PROKEY.CPP, CheckFile); TLINK cannot write it, so build.py runs SRC/CRCTAIL.C on TLINK's output.
This script reports the linked part and the trailer separately, and recomputes the trailer from the built
file's own bytes.  It never writes a DLL.
"""
import sys
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
from ne import NE

HERE = Path(__file__).resolve().parent
ORIG = HERE / 'ref/HVSGD.DLL'
SHA = '05f6931e9edf6f4e2b7d4fc26fd6ba4b976237cac60fa9b7430aa4a7993de4dc'


def diff(x, y): return sum(p != q for p, q in zip(x, y)) + abs(len(x) - len(y))


def table(ne, s):
    """The segment's stored relocation table, count word included."""
    p = s['start'] + s['size']
    return ne.b[p:p + 2 + 8 * s['nrel']] if s['nrel'] else b''


def end(ne): return max(s['start'] + s['size'] + len(table(ne, s)) for s in ne.segs if s['size'])


def crc16(b):
    c = 0
    for x in b:
        c ^= x
        for _ in range(8): c = c >> 1 ^ (0xA001 if c & 1 else 0)
    return c


A, B = NE(ORIG), NE(HERE / 'HVSGD.DLL')
assert sha256(A.b).hexdigest() == SHA, 'not the original 1.02 DLL'
for tag, n in (('original', A), ('built', B)):
    print(f'{tag:8} {len(n.b)} bytes  sha256 {sha256(n.b).hexdigest()}  NE image ends at {end(n)}')
first = lambda n: min(s['start'] for s in n.segs if s['size'])
print(f'header and NE tables: {diff(A.b[:first(A)], B.b[:first(B)])} of {first(A)} bytes differ')
print('seg kind    size(o/b)   data-diff  relocs(o/b)  reloc-diff')
tot = segdiff = 0
for a, b in zip(A.segs, B.segs):
    d, r = diff(a['data'], b['data']), diff(table(A, a), table(B, b))
    tot += a['nrel']; segdiff += bool(d or r or a['flags'] != b['flags'] or a['alloc'] != b['alloc'])
    print(f'{a["n"]:3} {"code" if a["code"] else "data"} {a["size"]:6}/{b["size"]:<6} {d:9}  '
          f'{a["nrel"]:5}/{b["nrel"]:<5} {r:9}')
print(f'segments {len(A.segs)}/{len(B.segs)}, {segdiff} differing; relocation records {tot}')
n = min(len(A.b), len(B.b))
print(f'common length {n}: {diff(A.b[:n], B.b[:n])} bytes differ; length difference {len(A.b) - len(B.b)}')
la, lb = A.b[:end(A)], B.b[:end(B)]                          # what TLINK wrote
print(f'TLINK output {len(la)}/{len(lb)} bytes: {diff(la, lb)} differ; built part sha256 {sha256(lb).hexdigest()}')
good = True
for tag, n, linked in (('original', A, la), ('built', B, lb)):
    tail, crc = n.b[len(linked):], crc16(linked).to_bytes(2, 'little')
    good &= tail == crc
    print(f'{tag:8} trailer {tail.hex(" ") or "none"}; CRC-16/ARC of its TLINK output {crc.hex(" ")}: '
          f'{"valid" if tail == crc else "NOT VALID"}')
same = A.b == B.b and good
print('IDENTICAL' if same else 'DIFFERENT')
sys.exit(0 if same else 1)
