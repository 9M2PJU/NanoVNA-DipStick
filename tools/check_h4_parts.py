#!/usr/bin/env python3
"""Check the two parts of an H4 build, and print their sizes.

    check_h4_parts.py [BUILDDIR]        (default: build)

DipStick 2.0 for the H4 is in two parts, with the stock firmware's first
calibration slot between them (NANOVNA_STM32_F303/STM32F303xC.ld). Flashing
anything into that slot erases a factory calibration, so this checks what the
build made before anyone installs it:

  - part A ends before the stock slot (0x08023800);
  - part B lies between 0x08028000 and DipStick's own slots (0x0802D800);
  - the .dfu holds exactly those two parts, and its sums are right;
  - the .hex has nothing in the stock slot either, and holds the same bytes;
  - part B starts and ends with its marks, both with one build number, and
    part A carries that number too, as the word its start-up check reads
    (dt_parta_build, found in the map file).

It exits with an error if any of these fails.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dfuse_pack

A_BASE, STOCK_SLOT0, B_BASE, DT_SLOTS = 0x08000000, 0x08023800, 0x08028000, 0x0802D800
MAGIC = 0x42325444          # "DT2B", DT_PARTB_MAGIC in ui.c
PAGE = 0x800                # the flash is erased in pages of 2 KB

problems = []


def check(ok, text):
    if not ok:
        problems.append(text)


def hex_segments(path):
    """Runs of bytes in an Intel HEX file, as (address, bytes) in address order."""
    segs, base = [], 0
    for n, line in enumerate(open(path), 1):
        line = line.strip()
        if not line:
            continue
        raw = bytes.fromhex(line[1:])
        if line[0] != ':' or sum(raw) & 0xFF:
            sys.exit('check_h4_parts: line %d of %s is damaged' % (n, path))
        count, offset, kind, data = raw[0], (raw[1] << 8) | raw[2], raw[3], raw[4:4 + raw[0]]
        if kind == 4:
            base = int.from_bytes(data, 'big') << 16
        elif kind == 2:
            base = int.from_bytes(data, 'big') << 4
        elif kind == 0:
            at = base + offset
            if segs and segs[-1][0] + len(segs[-1][1]) == at:
                segs[-1][1].extend(data)
            else:
                segs.append([at, bytearray(data)])
    return sorted((a, bytes(d)) for a, d in segs)


def symbol(map_path, name):
    """Address of a symbol in the linker's map file, or None."""
    import re
    try:
        text = open(map_path).read()
    except OSError:
        return None
    m = re.search(r'^\s+0x([0-9a-fA-F]+)\s+%s\s*$' % re.escape(name), text, re.M)
    return int(m.group(1), 16) if m else None


def image(segs, base, size):
    """The bytes from base to base+size as a flasher leaves them: gaps stay erased (0xFF)."""
    out = bytearray(b'\xff' * size)
    for at, data in segs:
        lo, hi = max(at, base), min(at + len(data), base + size)
        if lo < hi:
            out[lo - base:hi - base] = data[lo - at:hi - at]
    return bytes(out)


def main(argv):
    build = argv[1] if len(argv) > 1 else 'build'
    name = os.path.join(build, 'H4')
    a = open(name + '.bin', 'rb').read()
    b = open(name + '-partB.bin', 'rb').read()

    check(a and A_BASE + len(a) <= STOCK_SLOT0,
          'part A ends at 0x%08X, past the stock calibration slot at 0x%08X' % (A_BASE + len(a), STOCK_SLOT0))
    check(b and B_BASE + len(b) <= DT_SLOTS,
          "part B ends at 0x%08X, past DipStick's calibration slots at 0x%08X" % (B_BASE + len(b), DT_SLOTS))

    # The marks
    if len(b) >= 16:
        head, tail = struct.unpack('<II', b[:8]), struct.unpack('<II', b[-8:])
        check(head[0] == MAGIC, 'part B does not start with its mark')
        check(tail[0] == MAGIC ^ 0xFFFFFFFF, 'part B does not end with its mark')
        check(head[1] == tail[1], 'the two marks of part B carry different build numbers')
        # Part A holds the number as a word of its own (dt_parta_build in ui.c), which its start-up
        # check reads. Found by name in the map file: looking for the four bytes anywhere in part A
        # failed on a build where the compiler had worked the number out instead of storing it.
        at = symbol(name + '.map', 'dt_parta_build')
        if at is None or not A_BASE <= at <= A_BASE + len(a) - 4:
            check(False, 'part A has no build number of its own (dt_parta_build is not in %s.map)' % name)
        else:
            mine = struct.unpack('<I', a[at - A_BASE:at - A_BASE + 4])[0]
            check(mine == head[1], 'part A carries build number 0x%08X, part B 0x%08X' % (mine, head[1]))
    else:
        check(False, 'part B is too short to hold its marks')

    # The .dfu
    elements = dfuse_pack.read(name + '.dfu')
    check(elements == [(A_BASE, a), (B_BASE, b)],
          'the .dfu does not hold exactly part A at 0x%08X and part B at 0x%08X' % (A_BASE, B_BASE))
    for at, data in elements:
        first, last = at // PAGE * PAGE, (at + len(data) + PAGE - 1) // PAGE * PAGE
        check(last <= STOCK_SLOT0 or first >= B_BASE,
              'installing the .dfu would erase 0x%08X to 0x%08X, inside the stock calibration slot' % (first, last))
        check(last <= DT_SLOTS, "installing the .dfu would erase into DipStick's calibration slots")

    # The .hex
    segs = hex_segments(name + '.hex')
    check(not any(at < B_BASE and at + len(d) > STOCK_SLOT0 for at, d in segs),
          'the .hex has data inside the stock calibration slot')
    check(all(at >= A_BASE and at + len(d) <= DT_SLOTS for at, d in segs),
          'the .hex has data outside the two parts')
    # objcopy leaves the alignment gaps inside part A out of the .hex and fills them with zeros
    # in the .bin, so compare only the bytes the .hex holds
    for at, d in segs:
        src, base = (a, A_BASE) if at < STOCK_SLOT0 else (b, B_BASE)
        check(src[at - base:at - base + len(d)] == d, 'the .hex and the parts differ at 0x%08X' % at)
    covered = sum(len(d) for at, d in segs)
    check(covered >= len(a) + len(b) - 256, 'the .hex is missing part of the image')

    print('Part A: %6d bytes, 0x%08X to 0x%08X, %5d free below the stock calibration slot'
          % (len(a), A_BASE, A_BASE + len(a), STOCK_SLOT0 - A_BASE - len(a)))
    print('Part B: %6d bytes, 0x%08X to 0x%08X, %5d free below DipStick\'s slots'
          % (len(b), B_BASE, B_BASE + len(b), DT_SLOTS - B_BASE - len(b)))
    print('Never written: 0x%08X to 0x%08X (%d bytes)' % (STOCK_SLOT0, B_BASE, B_BASE - STOCK_SLOT0))
    if len(b) >= 16:
        print('Build number: 0x%08X' % struct.unpack('<I', b[4:8])[0])
    if problems:
        for p in problems:
            print('PROBLEM: ' + p)
        sys.exit(1)
    print('The two parts, the .dfu and the .hex agree.')


if __name__ == '__main__':
    main(sys.argv)
