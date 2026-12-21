# Installing DipStick Lite on a 2.8" NanoVNA-H, step by step

This guide is for the **2.8" NanoVNA-H** only. For the 4" H4, see the
[README](README.md). For the NanoVNA-F V2, see its [own page](NANOVNA_F_V2/README.md).

You don't need to have used a command line before. Each step says what you
should see before you go on. It takes about 15 minutes the first time.

**If it goes wrong, it can normally be fixed.** The H's update mode is built into
the chip and isn't erased by this, so a failed install can normally be flashed
again. DipStick is free software with no warranty, and you install it at your
own risk.

**Why not STM32CubeProgrammer?** Many H units show *NVM size 64 KB* in
STM32CubeProgrammer even though they have the full 128 KB, and then it refuses
to write the file ("exceeds memory"). That is normal and does not mean your unit
is fake. The tool in this guide, dfu-util, doesn't have that problem.

---

## On Windows? There is a shortcut

The Lite 0.16 release has a **Windows kit**: one zip with DipStick Lite,
dfu-util and two scripts. Unzip it, double-click `install.bat` and follow the
window. It checks that the unit is a 2.8" H, backs it up, installs, and tells
you if anything went wrong. `restore.bat` puts your backup back.

Download `DipStick-Lite-0.16-Windows-kit.zip` from the
[Lite 0.16 release](../../releases/tag/lite-0.16).

If the kit can't find the H, Windows needs a driver first: see the Zadig steps
under **Step 4** below. The rest of this guide is the same thing done by hand,
and is the way to go on a Mac or on Linux.

**On Linux** the same scripts are in the source tree: `tools/linux-kit/` for
DipStick Lite and `tools/linux-kit-h4/` for the H4. Copy the script folder next
to the Lite file and run `bash install.sh`; it checks the H, backs it up,
installs, and `restore.sh` puts the backup back. It uses the system `dfu-util`
from Step 2 below.

**Or install from your browser** at
[nanovna-dipstick.com](https://nanovna-dipstick.com), made by RaveOfTheWaves of
the DipStick team and still in beta. It backs up the H first, then installs the
same release files, from Chrome or Edge on a computer. On Windows it needs the
same driver as the kit.

---

## What you need

- The H, charged.
- A USB cable that carries data, not just charge. A quick test: plug the H in
  while it is running normally. On Windows, a new COM port appears in Device
  Manager under *Ports*. Nothing new usually means a charge-only cable.
- A computer: Windows, Mac or Linux.

---

## Step 1. Download DipStick Lite

1. Open the [Releases page](https://github.com/HamRadioDude/NanoVNA-DipStick/releases)
   and find the newest **DipStick Lite** release (not a "test" build, unless you
   want to help test).
2. Download **one** of the two files:
   - `NanoVNA-H_DipStick-Lite-x.y.bin`: the standard build. Start with this one.
   - `NanoVNA-H_DipStick-Lite-x.y-smith.bin`: adds a Smith chart, but has no SD
     card or PC link commands.
3. **Rename the file to `lite.bin`.** It makes the commands below much easier to
   type. On Windows, if you can't see the `.bin` ending, turn on
   *View → File name extensions* first, so you don't end up with `lite.bin.bin`.

Never install a file meant for the H4 on the H. It won't start (you get a blank
screen) until you flash the right one.

---

## Step 2. Get dfu-util

### Windows

1. Download the
   [dfu-util binaries](https://dfu-util.sourceforge.net/releases/dfu-util-0.11-binaries.tar.xz).
2. Unpack it. Windows 11 can usually do this itself: right-click the file and
   choose *Extract All*. If that isn't offered, install the free
   [7-Zip](https://www.7-zip.org/), right-click the file and choose
   *7-Zip → Extract Here*. 7-Zip may give you a `.tar` file first: extract that
   one the same way.
3. Inside, open the `dfu-util-0.11-binaries` folder, then the `win64` folder.
   You should see `dfu-util.exe` in it.
4. **Copy your `lite.bin` into this `win64` folder.**
5. Open a command window here: click the address bar at the top of the folder
   window, type `cmd` and press Enter. A black window opens, already in this
   folder.

### Mac

1. If you don't have Homebrew, install it first from [brew.sh](https://brew.sh/).
2. Open **Terminal** and type:
   ```
   brew install dfu-util
   ```
3. Go to the folder that holds `lite.bin`. If it is in Downloads:
   ```
   cd ~/Downloads
   ```

### Linux

1. Install it: `sudo apt install dfu-util` (Debian, Ubuntu, Raspberry Pi OS),
   `sudo dnf install dfu-util` (Fedora) or `sudo pacman -S dfu-util` (Arch).
2. Go to the folder that holds `lite.bin`, for example `cd ~/Downloads`.

---

## Step 3. Put the H in update mode

1. Switch the H off.
2. **Hold the jog button in** (push it like a button) and switch the H on. Keep
   holding for a second, then let go.
3. The screen stays dark (on some units, blank white). That is update mode.
4. Plug the H into the computer.

**If holding the jog does not work** (the H just starts normally, as some early
units from 2019 do), use the menu of the firmware that is on it:

- Stock NanoVNA-D firmware: *CONFIG → EXPERT SETTINGS → DFU*.
- Older stock firmware (hugen79 0.x): *CONFIG → DFU → RESET AND ENTER DFU*.
- DipStick Lite already installed: *Menu → Settings → Firmware*, pressed twice.

Entered this way, some firmware shows a line of text such as "DFU: Device
Firmware Update Mode" where the screen would otherwise stay dark. That is
update mode too. If neither the jog nor a menu gets you there, please open an
issue before opening the case: early boards also have a BOOT0 pad for this,
and it is worth checking the right one for your board first.

---

## Step 4. Check that dfu-util can see the H

Type this and press Enter:

```
dfu-util -l
```

**What you should see:** a few lines that start with `Found DFU:`, with
`[0483:df11]` and `Internal Flash` in them. Something like
`/0x08000000/064*0002Kg` means 64 pages of 2 KB, the full 128 KB. Good: go to
step 5.

**If it doesn't list anything:**

- **Windows:** the H needs a different driver. Download
  [Zadig](https://zadig.akeo.ie/) and run it. Choose *Options → List All
  Devices*, pick **STM32 BOOTLOADER** from the list, make sure the box to the
  right of the green arrow says **WinUSB**, and click *Install Driver* (or
  *Replace Driver*). Wait for it to finish, then run `dfu-util -l` again.
- **Linux:** if it finds the device but says it can't open it
  (`LIBUSB_ERROR_ACCESS` or a permission error), put `sudo ` in front of this
  command and the two below.
- **Any computer:** check the screen is still dark (update mode), try another
  USB port, and try another cable.

---

## Step 5. Back up what is on the H now

This saves the firmware, settings and calibrations on your H, so you can go back
exactly as it was. Type:

```
dfu-util -d 0483:df11 -a 0 -s 0x08000000:131072 -U h-backup.bin
```

**What you should see:** a progress bar that reaches 100%, then `Upload done.`
A file called `h-backup.bin` now sits in the same folder. It should be exactly
131,072 bytes. **Keep it somewhere safe.**

If it says it can't write the file, an `h-backup.bin` is already there from an
earlier try: change the name in the command, for example `h-backup2.bin`.

---

## Step 6. Install DipStick Lite

Type:

```
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D lite.bin
```

**What you should see:** a progress bar that reaches 100%, then
`Download done.` and `File downloaded successfully`. The H restarts by itself
and DipStick Lite comes up on the screen.

- You may also see an error about `get_status` at the very end. That happens
  because the H restarts while dfu-util is still talking to it, and is harmless
  if `File downloaded successfully` was shown first.
- **Mac:** dfu-util can stop at `Transitioning to dfuMANIFEST state` and not
  return. If it shows `File downloaded successfully` and the H's screen has come
  back on, it is done: press Ctrl-C.
- If the H doesn't restart, unplug it and switch it off and on.

---

## Step 7. Set it up

1. **Hold it with the ports at the top.** If the picture is upside down or the
   jog runs backwards, change *Settings → Screen* or *Settings → Jog*.
2. **Check *Settings → Generator*.** It must match the oscillator chip in your H.
   The [FAQ](FAQ.md#what-is-the-generator-chip-setting-and-which-one-do-i-pick)
   explains how to tell which one you have.
3. **Calibrate.** *Menu → Calibrate*, choose **HF ALL**, and follow the screen:
   OPEN, SHORT, then LOAD, using the parts that came with the H. Then do
   **VHF/UHF** the same way. About a minute each. Readings aren't trustworthy
   until the range you are using is calibrated.

That's it. Pick a band in Antenna Check and connect an antenna.

---

## If something goes wrong

| What happens | What to do |
|---|---|
| Blank or white screen after flashing | Usually the wrong file (the H4 one) or a flash that didn't finish. Go back to step 3 and flash again with the Lite file. |
| The install stops partway (the kit sits on "Don't unplug the H", or dfu-util's progress bar stops) | Put the H back in update mode and try again through a USB hub: on some newer computers the transfer stops partway, and a hub is the fix from ST, which makes the H's processor. Or install from your browser at [nanovna-dipstick.com](https://nanovna-dipstick.com), made by RaveOfTheWaves of the DipStick team and still in beta. VU22DX's [web installer](https://ds.vu22dx.com/) works too, though it is not part of this project. More in the [FAQ](FAQ.md#the-windows-kit-sits-at-dont-unplug-the-h-and-never-finishes). |
| `dfu-util` is "not recognized" (Windows) | The command window isn't in the `win64` folder. Open the `win64` folder and do step 2.5 again. |
| `lite.bin` "not found" | The file isn't in the same folder as the command window, or its name is different (check for `lite.bin.bin`). |
| `dfu-util -l` lists nothing | See the notes under step 4. |
| STM32CubeProgrammer says 64 KB or "exceeds memory" | Normal on many H units. Use dfu-util as in this guide. |

## Going back to the stock firmware

Put the H in update mode (step 3) and flash your backup the same way as in
step 6, with the backup's name in place of `lite.bin`:

```
dfu-util -d 0483:df11 -a 0 -s 0x08000000:leave -D h-backup.bin
```

You can also flash the NanoVNA-H file from the
[NanoVNA-D releases](https://github.com/DiSlord/NanoVNA-D/releases).

## Still stuck?

[Open an issue](https://github.com/HamRadioDude/NanoVNA-DipStick/issues) with:

- your hardware version (on the box, or on the stock firmware's Version screen),
- which file you downloaded,
- and what dfu-util printed (copy and paste the text).

Questions on GitHub get answered much faster than in YouTube comments, and other
owners with the same unit can help too.
