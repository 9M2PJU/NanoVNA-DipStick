#!/usr/bin/env python3
"""Save the VNA's screen as a PNG over USB.

Writes register 0xEE; the firmware answers with a 5-byte header (width,
height, bits per pixel) and then the frame as big-endian RGB565, read back
from the panel. DipStick builds send the portrait frame (320 x 480).

Usage: screenshot.py /dev/ttyACM0 screen.png     (needs pyserial and Pillow)
"""
import struct, sys, time
import serial
from PIL import Image

port, out = sys.argv[1], sys.argv[2]
with serial.Serial(port, 115200, timeout=3) as s:
    s.write(bytes(8))                       # 8 x NOP: reset the protocol parser
    time.sleep(0.1)
    s.reset_input_buffer()
    s.write(bytes([0x20, 0xEE, 0x00]))      # WRITE register 0xEE
    w, h, bpp = struct.unpack('<HHB', s.read(5))
    need = w * h * 2
    buf = bytearray()
    while len(buf) < need:
        chunk = s.read(need - len(buf))
        if not chunk:
            sys.exit(f'short read: {len(buf)} of {need} bytes')
        buf += chunk

img = Image.new('RGB', (w, h))
px = img.load()
for i in range(w * h):
    v = (buf[2 * i] << 8) | buf[2 * i + 1]
    px[i % w, i // w] = (((v >> 11) & 31) * 255 // 31, ((v >> 5) & 63) * 255 // 63, (v & 31) * 255 // 31)
img.save(out)
print(f'{out}: {w}x{h}')
