"""Give an object file that TASM wrote the record layout BCC writes.  Runs before the link; no code or data changes.

    order(path)

TLINK lists a segment's relocations in the order the object files give them.  BCC writes a module's code in records of
1024 bytes and lists the fixups of each record from the last to the first; TASM uses smaller records and another order.
PROKEY was a BCC object in the original, but here it goes through TASM (see prepare.MERGED).  order() writes the same
code bytes and the same fixups again in BCC's layout.  It fails when anything but the grouping and order would change.
"""
import struct
from pathlib import Path

LEDATA, FIXUPP, SEGDEF = 0xA0, 0x9C, 0x98
BLOCK = 1024                                             # bytes of code in one of BCC's records


def records(data):
    at = 0
    while at < len(data):
        size = struct.unpack_from('<H', data, at + 1)[0]
        assert sum(data[at:at + 3 + size]) & 0xFF == 0, 'checksum'
        yield data[at], data[at + 3:at + 2 + size]
        at += 3 + size


def record(kind, body):
    head = struct.pack('<BH', kind, len(body) + 1) + body
    return head + bytes([-sum(head) & 0xFF])


def fixups(body):
    """The fixups of one FIXUPP record: (offset in the data record, first byte without the offset bits, the rest)."""
    at, out = 0, []
    while at < len(body):
        start = at
        assert body[at] & 0x80, 'THREAD subrecord'
        how = body[at + 2]
        assert not how & 0x88, 'fixup that uses a thread'
        at += 3
        for wanted in (how >> 4 & 7) < 3, True:          # frame index (methods 0-2), target index
            if wanted: at += 2 if body[at] & 0x80 else 1
        if not how & 4: at += 2                          # target displacement
        out.append(((body[start] & 3) << 8 | body[start + 1], body[start] & 0xFC, body[start + 2:at]))
    return out


def order(path, segment=1):
    """Rewrite the object file at path; segment is the index of its code segment."""
    path = Path(path)
    old = list(records(path.read_bytes()))
    code, fixes, base, first, rest = bytearray(), [], None, None, []
    for kind, body in old:
        if kind == LEDATA:
            base = None
            if body[0] == segment:
                base = struct.unpack_from('<H', body, 1)[0]
                assert base == len(code), 'code records are not in order'
                code += body[3:]
                if first is None: first = len(rest)
                continue
        elif kind == FIXUPP and base is not None:
            fixes += [(base + offset, loc, tail) for offset, loc, tail in fixups(body)]
            continue
        rest.append((kind, body))
    new = []
    for start in range(0, len(code), BLOCK):
        new.append((LEDATA, bytes([segment]) + struct.pack('<H', start) + bytes(code[start:start + BLOCK])))
        body, count = b'', 0
        for at, loc, tail in sorted(fixes, reverse=True):
            if not start <= at < start + BLOCK: continue
            width = {0: 1, 1: 2, 2: 2, 3: 4, 5: 2}[loc >> 2 & 15]
            assert at + width <= min(start + BLOCK, len(code)), 'fixup across two records'
            body += bytes([loc | (at - start) >> 8, at - start & 0xFF]) + tail
            count += 1
        if body: new.append((FIXUPP, body))
    assert len(set(at for at, _, _ in fixes)) == len(fixes)
    rest[first:first] = new
    path.write_bytes(b''.join(record(*r) for r in rest))
    return len(fixes)
