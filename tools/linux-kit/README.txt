DipStick Lite installer for Linux (2.8" NanoVNA-H)
===================================================

For the 2.8" NanoVNA-H only. Not for the 4" H4.

DipStick is free software with no warranty. You install it at your own risk.

1. Put this whole folder somewhere, for example your Downloads folder.
   Put the NanoVNA-H_DipStick-Lite-*.bin file in the same folder.
2. Install dfu-util if you do not have it:
     Debian/Ubuntu/Raspberry Pi OS: sudo apt install dfu-util
     Fedora: sudo dnf install dfu-util
     Arch: sudo pacman -S dfu-util
3. Open a terminal in this folder and run:
     bash install.sh
   It asks which version you want, then backs up your H and installs DipStick Lite.
4. To go back to what was on your H before, run:
     bash restore.sh

If the scripts cannot open the H (LIBUSB_ERROR_ACCESS or "Cannot open"):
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

When run with sudo, the backup file (h-backup-*.bin) is owned by root. The
udev rule above lets you run the scripts as your normal user instead. To take
back a root-owned backup: sudo chown "$USER" h-backup-*.bin


If the H is not found
---------------------
Check first: the screen is dark (update mode), and the USB cable carries data
(try another cable and another USB port). On Linux check the kernel sees the
device with `lsusb`; in update mode it shows as 0483:df11 "STM32 BOOTLOADER".


If something goes wrong
-----------------------
Update mode is built into the chip and is not erased by this, so a failed
install can normally be flashed again: put the H back in update mode and run
install.sh (or restore.sh) again. There is still no warranty.

Step-by-step guide, with pictures of what to expect:
  https://github.com/HamRadioDude/NanoVNA-DipStick/blob/main/INSTALL-Lite.md
Help: open an issue at https://github.com/HamRadioDude/NanoVNA-DipStick/issues
with your hardware version and what the terminal said.


What is in this folder
----------------------
install.sh, restore.sh     The installer and the way back (plain text scripts).
NanoVNA-H_DipStick-Lite-*.bin
                           DipStick Lite, standard and with Smith chart.
dfu-util                   Installed on your system, not included in this kit.

DipStick Lite is free software under the GNU General Public License, version 3
or later. Source: https://github.com/HamRadioDude/NanoVNA-DipStick
