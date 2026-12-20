#!/usr/bin/env python3
"""Cuts the parts of an H4 .dfu file out as check-ADDRESS.dat files for the Windows kit.

install.bat reads each part back from the unit and compares it with these files
(Windows' own "fc /b"), so the kit needs nothing but dfu-util to check an install.

    python3 tools/h4_kit_check_files.py NanoVNA-H4_DipStick-DT-2.0.dfu kit-folder
"""
import os
import struct
import sys


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    data = open(sys.argv[1], "rb").read()
    if data[:5] != b"DfuSe" or data[11:17] != b"Target":
        sys.exit("not a DfuSe file with one target")
    count = struct.unpack_from("<I", data, 281)[0]
    if not 1 <= count <= 8:
        sys.exit("unexpected number of parts: %d" % count)
    at = 285
    for _ in range(count):
        address, size = struct.unpack_from("<II", data, at)
        body = data[at + 8:at + 8 + size]
        if len(body) != size:
            sys.exit("file too short for a part")
        name = os.path.join(sys.argv[2], "check-%08x.dat" % address)
        with open(name, "wb") as out:
            out.write(body)
        print("%s  %d bytes" % (name, size))
        at += 8 + size


if __name__ == "__main__":
    main()
