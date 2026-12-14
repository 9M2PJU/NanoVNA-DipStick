#!/usr/bin/env python3
"""Read-only: reset the V2 protocol parser and read the identity registers 0xF0-0xF4.

Usage: probe.py /dev/ttyACM0   (app mode: fw_major 1; bootloader: fw_major 255)
"""
import sys, time, serial
port = sys.argv[1]
with serial.Serial(port, 115200, timeout=1) as s:
    s.write(bytes(8))            # 8x NOP: reset protocol state
    time.sleep(0.1); s.reset_input_buffer()
    names = {0xF0:'variant',0xF1:'protocol',0xF2:'hw_rev',0xF3:'fw_major',0xF4:'fw_minor'}
    for reg, n in names.items():
        s.write(bytes([0x10, reg]))   # READ 1 byte
        b = s.read(1)
        print(f"0x{reg:02X} {n:9s} = {b[0] if b else None}")
