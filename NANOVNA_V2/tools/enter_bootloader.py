#!/usr/bin/env python3
"""Restart the VNA into its USB bootloader, ready for bootload_firmware.py.

Writes 0x5E to register 0xEF: this firmware then does a warm reset into the
bootloader (the same as Settings > Firmware update). Wait a few seconds for
the bootloader's serial port to appear (it reads fw_major 255 in probe.py).

Usage: enter_bootloader.py /dev/ttyACM0
"""
import sys
import serial

with serial.Serial(sys.argv[1], 115200, timeout=1) as s:
    s.write(bytes([0x20, 0xEF, 0x5E]))      # WRITE register 0xEF = 0x5E
print('sent; the bootloader should appear in a few seconds')
