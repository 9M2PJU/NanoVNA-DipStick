#!/usr/bin/env python3
"""Pack parts of a firmware image into one DfuSe .dfu file.

    dfuse_pack.py OUT.dfu ADDRESS:FILE [ADDRESS:FILE ...]
    dfuse_pack.py --list FILE.dfu

Each ADDRESS:FILE pair becomes one element: the bytes of FILE, to be written at
ADDRESS. dfu-util erases and writes only the flash pages each element covers, so
whatever lies between two elements is left as it is. Install with:

    dfu-util -a 0 -D OUT.dfu

The H4 build uses this for DipStick's two parts, which have the stock firmware's
first calibration slot between them (NANOVNA_STM32_F303/STM32F303xC.ld). The file
layout is ST's DfuSe format, the same one dfu-util's dfuse-pack.py writes. KJ5HST
packed and flashed the first two-part image this way (issue #147).
"""
import struct
import sys
import zlib

PREFIX = '<5sBIB'           # "DfuSe", format version 1, size of everything but the suffix, targets
TARGET = '<6sBI255sII'      # "Target", alternate setting, named, name, size of its elements, elements
ELEMENT = '<II'             # address, size
SUFFIX = '<HHHH3sB'         # device, product, vendor, DFU version 1.1a, "UFD", suffix length (CRC follows)


def crc(data):
    return 0xFFFFFFFF & ~zlib.crc32(data)


def pack(out, parts, vid=0x0483, pid=0xDF11, name=b'ST...'):
    parts = sorted(parts)
    elements = b''
    end = None
    for address, data in parts:
        if not data:
            sys.exit('dfuse_pack: nothing to write at 0x%08X' % address)
        if end is not None and address < end:
            sys.exit('dfuse_pack: the part at 0x%08X starts inside the one before it' % address)
        end = address + len(data)
        elements += struct.pack(ELEMENT, address, len(data)) + data
    target = struct.pack(TARGET, b'Target', 0, 1, name, len(elements), len(parts)) + elements
    body = struct.pack(PREFIX, b'DfuSe', 1, struct.calcsize(PREFIX) + len(target), 1) + target
    body += struct.pack(SUFFIX, 0, pid, vid, 0x011A, b'UFD', 16)
    with open(out, 'wb') as f:
        f.write(body + struct.pack('<I', crc(body)))


def read(path):
    """The elements of a DfuSe file as (address, data) pairs, after checking its sums."""
    raw = open(path, 'rb').read()
    if len(raw) < 16 + struct.calcsize(PREFIX):
        sys.exit('dfuse_pack: %s is too short to be a DfuSe file' % path)
    body, (stored,) = raw[:-4], struct.unpack('<I', raw[-4:])
    if crc(body) != stored:
        sys.exit('dfuse_pack: %s fails its CRC' % path)
    sig, version, size, targets = struct.unpack_from(PREFIX, raw)
    if sig != b'DfuSe' or version != 1 or size != len(raw) - 16:
        sys.exit('dfuse_pack: %s is not a DfuSe file' % path)
    at = struct.calcsize(PREFIX)
    out = []
    for _ in range(targets):
        tsig, _alt, _named, _name, tsize, count = struct.unpack_from(TARGET, raw, at)
        if tsig != b'Target':
            sys.exit('dfuse_pack: %s has a damaged target' % path)
        at += struct.calcsize(TARGET)
        stop = at + tsize
        for _ in range(count):
            address, n = struct.unpack_from(ELEMENT, raw, at)
            at += struct.calcsize(ELEMENT)
            out.append((address, raw[at:at + n]))
            at += n
        if at != stop:
            sys.exit('dfuse_pack: %s has a target whose size does not match its elements' % path)
    return out


def main(argv):
    if len(argv) == 3 and argv[1] == '--list':
        for address, data in read(argv[2]):
            print('0x%08X to 0x%08X  %7d bytes' % (address, address + len(data), len(data)))
        return
    if len(argv) < 3 or argv[1].startswith('-'):
        sys.exit(__doc__)
    parts = []
    for arg in argv[2:]:
        address, _, path = arg.partition(':')
        parts.append((int(address, 0), open(path, 'rb').read()))
    pack(argv[1], parts)


if __name__ == '__main__':
    main(sys.argv)
