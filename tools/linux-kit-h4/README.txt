DipStick installer for Linux (4" NanoVNA-H4)
============================================

For the 4" NanoVNA-H4 only. Not for the 2.8" NanoVNA-H, which has its own
kit (DipStick Lite). install.sh checks which one is plugged in and stops if
it is the wrong one.

DipStick is free software with no warranty. You install it at your own risk.

1. Put this whole folder somewhere, for example your Downloads folder.
   Put the NanoVNA-H4_*.dfu file and the check-*.dat files in the same folder.
2. Install dfu-util if you do not have it:
     Debian/Ubuntu/Raspberry Pi OS: sudo apt install dfu-util
     Fedora: sudo dnf install dfu-util
     Arch: sudo pacman -S dfu-util
3. Open a terminal in this folder and run:
     bash install.sh
   It backs up your H4, installs DipStick, and then reads the H4 back to
   check what was written. Each step takes up to a minute, and a row of
   dots shows that it is still working.
4. To go back to what was on your H4 before, run:
     bash restore.sh

If the scripts cannot open the H4 (LIBUSB_ERROR_ACCESS or "Cannot open"):
run them with sudo, for example `sudo bash install.sh`. Or add a udev rule
for STM32 DFU devices. Save this as /etc/udev/rules.d/60-nanovna-dfu.rules:

  SUBSYSTEM=="usb", ATTR{idVendor}=="0483", ATTR{idProduct}=="df11", TAG+="uaccess"

Then reload the rules:
  sudo udevadm control --reload-rules
  sudo udevadm trigger

This kit does not create that file, and neither script changes system files.
If you added the rule for this install and do not want to keep it, remove it
when you are done:
  sudo rm /etc/udev/rules.d/60-nanovna-dfu.rules
  sudo udevadm control --reload-rules
  sudo udevadm trigger
Each script also says at the end whether that file is present.

When run with sudo, the backup file (h4-backup-*.bin) is owned by root. The
udev rule above lets you run the scripts as your normal user instead. To take
back a root-owned backup: sudo chown "$USER" h4-backup-*.bin

From DipStick 2.0 the file for the H4 is a .dfu, not a .bin. The firmware is
in two parts, and between them is the place where the stock firmware keeps
its factory calibration. A .dfu lets the installer write the two parts and
leave that place alone. Don't flash a 2.0 file any other way than with this
kit or the steps in the README.

Coming from the stock firmware for the first time: the factory calibration
is kept and DipStick imports it. Calibrations you saved yourself in the
stock firmware's SAVE 1 and SAVE 2 are not carried over. They are still in
the backup this kit makes.


If the H4 is not found
----------------------
Check first: the screen is dark (update mode), and the USB cable carries data
(try another cable and another USB port). On Linux check the kernel sees the
device with `lsusb`; in update mode it shows as 0483:df11 "STM32 BOOTLOADER".


If it stops partway
-------------------
On some computers the transfer to the H4 starts and then stops for good.
install.sh does not wait for ever: it ends the step after a few minutes,
shows what happened and says what to do. This does not harm the H4.
To try again: unplug the H4, switch it off, put it back in update mode and
run install.sh once more. If it stops again, plug the H4 in through a USB
hub (that usually fixes it), or use another USB port and a shorter cable.


If something goes wrong
-----------------------
Update mode is built into the chip and is not erased by this, so a failed
install can normally be flashed again: put the H4 back in update mode and run
install.sh (or restore.sh) again. There is still no warranty.

The same steps done by hand are in the README, under Install:
  https://github.com/HamRadioDude/NanoVNA-DipStick#install
Help: open an issue at https://github.com/HamRadioDude/NanoVNA-DipStick/issues
with your hardware version and what the terminal said.


What is in this folder
----------------------
install.sh, restore.sh     The installer and the way back (plain text scripts).
NanoVNA-H4_*.dfu           DipStick for the H4.
check-*.dat                Copies of the two parts of DipStick, which
                           install.sh compares with what it reads back.
                           They are not files to install: never flash them.
dfu-util                   Installed on your system, not included in this kit.

DipStick is free software under the GNU General Public License, version 3
or later. Source: https://github.com/HamRadioDude/NanoVNA-DipStick
