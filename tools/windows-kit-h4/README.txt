DipStick installer for Windows (4" NanoVNA-H4)
==============================================

For the 4" NanoVNA-H4 only. Not for the 2.8" NanoVNA-H, which has its own
kit (DipStick Lite). install.bat checks which one is plugged in and stops if
it is the wrong one.

DipStick is free software with no warranty. You install it at your own risk.

1. Unzip this whole folder somewhere, for example on your Desktop.
   (Don't run it from inside the zip.)
2. Double-click install.bat and follow the screen.
   It backs up your H4, installs DipStick, and then reads the H4 back to
   check what was written. Each step takes up to a minute, and a row of
   dots shows that it is still working.
3. To go back to what was on your H4 before, double-click restore.bat.

From DipStick 2.0 the file for the H4 is a .dfu, not a .bin. The firmware is
in two parts, and between them is the place where the stock firmware keeps
its factory calibration. A .dfu lets the installer write the two parts and
leave that place alone. Don't flash a 2.0 file any other way than with this
kit or the steps in the README.

Coming from the stock firmware for the first time: the factory calibration
is kept and DipStick imports it. Calibrations you saved yourself in the
stock firmware's SAVE 1 and SAVE 2 are not carried over. They are still in
the backup this kit makes.

Windows may warn that the file is from the internet. Choose "More info", then
"Run anyway". The scripts are plain text: open them in Notepad to see exactly
what they do.


If the H4 is not found
----------------------
Check first: the screen is dark (update mode), and the USB cable carries data
(try another cable and another USB port).

If it is still not found, Windows needs a driver for the H4's update mode:
1. Put the H4 in update mode and plug it in.
2. Download Zadig from https://zadig.akeo.ie/ and run it.
3. Choose Options > List All Devices.
4. Pick "STM32 BOOTLOADER" from the list.
5. Make sure the box to the right of the green arrow says WinUSB.
6. Click Install Driver (or Replace Driver) and wait for it to finish.
7. Run install.bat again.


If it stops partway
-------------------
On some computers the transfer to the H4 starts and then stops for good.
install.bat does not wait for ever: it ends the step after a few minutes,
shows what happened and says what to do. This does not harm the H4.
To try again: unplug the H4, switch it off, put it back in update mode and
run install.bat once more. If it stops again, plug the H4 in through a USB
hub (that usually fixes it), or use another USB port and a shorter cable.

If install.bat says dfu-util.exe is missing although you unzipped the whole
kit, your antivirus may have removed it. dfu-util is a well-known free
program; its source and where it came from are listed at the end of this
file. Allow it in your antivirus, unzip the kit again and try once more.


If something goes wrong
-----------------------
Update mode is built into the chip and is not erased by this, so a failed
install can normally be flashed again: put the H4 back in update mode and run
install.bat (or restore.bat) again. There is still no warranty.

The same steps done by hand are in the README, under Install:
  https://github.com/HamRadioDude/NanoVNA-DipStick#install
Help: open an issue at https://github.com/HamRadioDude/NanoVNA-DipStick/issues
with your hardware version and what the window said.


What is in this folder
----------------------
install.bat, restore.bat   The installer and the way back (plain text scripts).
NanoVNA-H4_*.dfu           DipStick for the H4.
check-*.dat                Copies of the two parts of DipStick, which
                           install.bat compares with what it reads back.
                           They are not files to install: never flash them.
dfu-util.exe, libusb-1.0.dll
                           dfu-util 0.11, the program that talks to the H4's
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
DipStick is free software under the GNU General Public License, version 3
or later. Source: https://github.com/HamRadioDude/NanoVNA-DipStick
