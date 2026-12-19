DipStick Lite installer for Windows (2.8" NanoVNA-H)
=====================================================

For the 2.8" NanoVNA-H only. Not for the 4" H4.

DipStick is free software with no warranty. You install it at your own risk.

1. Unzip this whole folder somewhere, for example on your Desktop.
   (Don't run it from inside the zip.)
2. Double-click install.bat and follow the screen.
   It asks which version you want, then backs up your H and installs DipStick Lite.
3. To go back to what was on your H before, double-click restore.bat.

Windows may warn that the file is from the internet. Choose "More info", then
"Run anyway". The scripts are plain text: open them in Notepad to see exactly
what they do.


If the H is not found
---------------------
Check first: the screen is dark (update mode), and the USB cable carries data
(try another cable and another USB port).

If it is still not found, Windows needs a driver for the H's update mode:
1. Put the H in update mode and plug it in.
2. Download Zadig from https://zadig.akeo.ie/ and run it.
3. Choose Options > List All Devices.
4. Pick "STM32 BOOTLOADER" from the list.
5. Make sure the box to the right of the green arrow says WinUSB.
6. Click Install Driver (or Replace Driver) and wait for it to finish.
7. Run install.bat again.


If something goes wrong
-----------------------
Update mode is built into the chip and is not erased by this, so a failed
install can normally be flashed again: put the H back in update mode and run
install.bat (or restore.bat) again. There is still no warranty.

Step-by-step guide, with pictures of what to expect:
  https://github.com/HamRadioDude/NanoVNA-DipStick/blob/main/INSTALL-Lite.md
Help: open an issue at https://github.com/HamRadioDude/NanoVNA-DipStick/issues
with your hardware version and what the window said.


What is in this folder
----------------------
install.bat, restore.bat   The installer and the way back (plain text scripts).
NanoVNA-H_DipStick-Lite-*.bin
                           DipStick Lite, standard and with Smith chart.
dfu-util.exe, libusb-1.0.dll
                           dfu-util 0.11, the program that talks to the H's
                           update mode. Not part of DipStick: see below.
dfu-util-COPYING.txt       The license dfu-util comes under.
libusb-COPYING.txt         The license libusb comes under.

dfu-util is free software under the GNU General Public License, version 2 or
later, by the dfu-util developers (https://dfu-util.sourceforge.net/).
libusb 1.0.24 is free software under the GNU Lesser General Public License,
version 2.1 or later (https://libusb.info/).
The source code of both, in the exact versions included here, is on this
project's releases page:
  https://github.com/HamRadioDude/NanoVNA-DipStick/releases/tag/third-party-sources
They are included unchanged, from the official dfu-util 0.11 Windows binaries (64-bit).
The archive they came from, dfu-util-0.11-binaries.tar.xz, has SHA-256
6450de30a7dcd8d8c1273f43f0b153f054fd24d85f7f38296b1ad8edbd2ddb25
so you can compare it with your own download from the dfu-util site.
DipStick Lite is free software under the GNU General Public License, version 3
or later. Source: https://github.com/HamRadioDude/NanoVNA-DipStick
