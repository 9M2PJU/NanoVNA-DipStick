#!/usr/bin/env bash
# DipStick Lite installer for Linux (2.8" NanoVNA-H).
# Same job as tools/windows-kit/install.bat: check the unit, back it up,
# flash DipStick Lite, and keep the backup so restore.sh can put it back.
set -u
cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit 1

echo
echo " =========================================================="
echo "  DipStick Lite installer for the 2.8\" NanoVNA-H"
echo " =========================================================="
echo
echo "  This puts DipStick Lite on your NanoVNA-H. It makes a backup"
echo "  of what is on it now first, so you can go back."
echo
echo "  For the 2.8\" NanoVNA-H only. Not for the 4\" H4."
echo
echo "  Free software with no warranty. You install it at your own risk."
echo

if ! command -v dfu-util >/dev/null 2>&1; then
  echo "  dfu-util is not installed."
  echo "  Install it first:"
  echo "    Debian/Ubuntu/Raspberry Pi OS: sudo apt install dfu-util"
  echo "    Fedora: sudo dnf install dfu-util"
  echo "    Arch: sudo pacman -S dfu-util"
  exit 1
fi

TMP=$(mktemp -d "${TMPDIR:-/tmp}/dipstick.XXXXXX") || exit 1
trap 'rm -rf "$TMP"' EXIT

file_size() {
  if [ -f "$1" ]; then wc -c < "$1" | tr -d '[:space:]'; else echo 0; fi
}

pause() {
  printf '  Press Enter to continue...'
  IFS= read -r _ || true
  printf '\n'
}

confirm() {   # prompt, default y or n
  local prompt=$1 def=${2:-n} ans suffix
  if [ "$def" = y ]; then suffix='[Y/n]'; else suffix='[y/N]'; fi
  while :; do
    printf '%s %s ' "$prompt" "$suffix"
    if ! IFS= read -r ans; then
      printf '\n'
      ans=$def
    fi
    ans=${ans:-$def}
    case "${ans,,}" in
      y|yes) return 0 ;;
      n|no) return 1 ;;
      *) printf '  Please answer y or n.\n' ;;
    esac
  done
}

# Run dfu-util with a log file, a row of dots, and an optional time limit
# (0 means no limit) so a transfer that stops partway cannot hang for ever.
# Sets RUN to done or stopped.
run_du() {   # log limit mark grace quiet args...
  local log=$1 limit=$2 mark=$3 grace=$4 quiet=$5
  shift 5
  local pid t=0 mt=-1 after rc=0
  RUN=done
  : > "$log"
  dfu-util "$@" > "$log" 2>&1 &
  pid=$!
  if [ "$quiet" != 1 ]; then printf '  Working '; fi
  while kill -0 "$pid" 2>/dev/null; do
    sleep 1
    t=$((t + 1))
    if ! kill -0 "$pid" 2>/dev/null; then break; fi
    if [ "$quiet" != 1 ]; then printf '.'; fi
    if [ -n "$mark" ] && [ "$mt" -lt 0 ] && grep -qF -- "$mark" "$log" 2>/dev/null; then
      mt=$t
    fi
    if [ "$mt" -ge 0 ]; then
      after=$((t - mt))
      if [ "$after" -ge "$grace" ]; then
        RUN=stopped
        break
      fi
    fi
    if [ "$limit" -gt 0 ] && [ "$t" -ge "$limit" ]; then
      RUN=stopped
      break
    fi
  done
  if [ "$RUN" = stopped ]; then
    kill "$pid" 2>/dev/null || true
    sleep 1
    kill -9 "$pid" 2>/dev/null || true
  fi
  wait "$pid" 2>/dev/null || rc=$?
  if [ "$quiet" != 1 ]; then printf '\n'; fi
}

udev_rule_note() {
  local rule=/etc/udev/rules.d/60-nanovna-dfu.rules
  echo
  if [ -e "$rule" ]; then
    echo "  Note: $rule is present. This kit did not create it."
    echo "  If you added it for this install and don't need it, remove it:"
    echo "    sudo rm $rule"
    echo "    sudo udevadm control --reload-rules"
    echo "    sudo udevadm trigger"
  else
    echo "  This kit did not change any system files."
  fi
}

help_and_exit() {
  echo
  echo "  Need help? Open an issue at"
  echo "    https://github.com/HamRadioDude/NanoVNA-DipStick/issues"
  echo "  with your hardware version and the text above (copy and paste it)."
  echo
  exit 1
}

# ---- Which file -----------------------------------------------------------
FW_STD=""
FW_SMITH=""
shopt -s nullglob
for f in NanoVNA-H_DipStick-Lite-*.bin; do
  case "${f,,}" in
    *-smith*) FW_SMITH=$f ;;
    *)        FW_STD=$f ;;
  esac
done
if [ -z "$FW_STD" ] && [ -z "$FW_SMITH" ]; then
  echo "  No DipStick Lite file found in this folder."
  echo "  Unzip the whole kit into one folder and run install.sh from there."
  exit 1
fi
FW=$FW_STD
if [ -n "$FW_STD" ] && [ -n "$FW_SMITH" ]; then
  echo "  Which version?"
  echo "    1  Standard           $FW_STD"
  echo "    2  With Smith chart   $FW_SMITH  (no SD card or PC link commands)"
  echo
  while :; do
    printf '  Press 1 or 2: '
    if ! IFS= read -r choice; then
      printf '\n'
      choice=1
    fi
    case "$choice" in
      1) FW=$FW_STD; break ;;
      2) FW=$FW_SMITH; break ;;
      *) echo "  Please type 1 or 2." ;;
    esac
  done
fi
if [ -z "$FW" ]; then FW=$FW_SMITH; fi
echo
echo "  File: $FW"
echo

# ---- Update mode ----------------------------------------------------------
while :; do
  echo " ----------------------------------------------------------"
  echo "  1. Switch the H off."
  echo "  2. Hold the jog button in (push it like a button) and switch the H on."
  echo "     The screen stays dark (or blank white). That is update mode."
  echo "  3. Plug the H into this computer with a USB cable that carries data."
  echo " ----------------------------------------------------------"
  echo
  pause
  echo
  echo "  Looking for the H..."
  run_du "$TMP/list.txt" 30 "" 10 1 -l
  if ! grep -q '0483:df11' "$TMP/list.txt"; then
    echo
    echo "  The H was not found. Check, then try again:"
    echo "    - the screen is dark (update mode): switch it off, hold the jog in, switch on"
    echo "    - the cable carries data (try another cable and another USB port)"
    echo
    if ! confirm "  Try again?" y; then
      exit 1
    fi
    echo
    continue
  fi
  # Only the lines about this unit count: another USB device with an update
  # mode of its own can be listed as "Cannot open" while the H is fine.
  if grep '0483:df11' "$TMP/list.txt" | grep -Eiq 'Cannot open|LIBUSB_ERROR'; then
    echo
    echo "  The H was found, but this user is not allowed to open it."
    echo "  Run the installer with sudo, for example:"
    echo "    sudo bash install.sh"
    echo "  Or add a udev rule yourself (see README.txt; this kit does not"
    echo "  create it)."
    exit 1
  fi
  # ---- Is it really a 2.8" H? ---------------------------------------------
  # The H and the 4" H4 look the same in update mode. dfu-util shows the chip's
  # flash layout: the H says 064*0002Kg, the H4 128*0002Kg.
  if grep -qF -- '/0x08000000/128*' "$TMP/list.txt"; then
    echo
    echo "  This looks like a 4 inch NanoVNA-H4, not a 2.8 inch NanoVNA-H."
    echo "  DipStick Lite is for the 2.8 inch H only. On an H4 it gives a blank screen."
    echo "  Nothing was changed. The H4 has its own DipStick file."
    exit 1
  fi
  if ! grep -qF -- '/0x08000000/064*' "$TMP/list.txt"; then
    echo
    echo "  This does not look like the usual 2.8 inch NanoVNA-H with a 128 KB chip."
    echo "  DipStick Lite may not fit or may not work on it. What it reported:"
    grep '0483:df11' "$TMP/list.txt"
    echo
    if ! confirm "  Carry on anyway?" n; then
      exit 1
    fi
  fi
  echo "  Found it."
  echo
  break
done

# ---- Backup ---------------------------------------------------------------
TS=$(date +%Y%m%d-%H%M%S 2>/dev/null || echo "$$")
BACKUP="h-backup-${TS}.bin"
if [ -e "$BACKUP" ]; then BACKUP="h-backup-${TS}-$$.bin"; fi
echo "  Step 1 of 2: backing up what is on the H now to $BACKUP"
run_du "$TMP/backup.log" 0 "" 10 0 -d 0483:df11 -a 0 -s 0x08000000:131072 -U "$BACKUP"
BSIZE=$(file_size "$BACKUP")
if [ "$BSIZE" != 131072 ]; then
  echo
  echo "  The backup did not complete, so nothing was installed. Your H is unchanged."
  rm -f "$BACKUP"
  echo "  What dfu-util said:"
  cat "$TMP/backup.log"
  help_and_exit
fi
echo "  Backup done (131,072 bytes). Keep this file: it is how you go back."
echo

# ---- Install --------------------------------------------------------------
echo "  Step 2 of 2: installing $FW"
echo "  Don't unplug the H until this says it is done."
run_du "$TMP/flash.log" 0 "" 10 0 -d 0483:df11 -a 0 -s 0x08000000:leave -D "$FW"
if ! grep -qF -- 'File downloaded successfully' "$TMP/flash.log"; then
  echo
  echo "  The install did not finish. The H can always be flashed again:"
  echo "  put it back in update mode and run install.sh once more."
  echo "  What dfu-util said:"
  cat "$TMP/flash.log"
  help_and_exit
fi

echo
echo " =========================================================="
echo "  Done. DipStick Lite is installed."
echo " =========================================================="
echo
echo "  The H restarts by itself. If the screen stays dark, unplug it and"
echo "  switch it off and on."
echo
echo "  Next:"
echo "    1. Settings > Generator: check it matches the chip in your H"
echo "       (the FAQ explains how to tell)."
echo "    2. Menu > Calibrate: do HF ALL and VHF/UHF with the parts that"
echo "       came with the H. Readings aren't trustworthy until you do."
echo
echo "  Your backup is $BACKUP in this folder."
echo "  To go back to what was on the H before, run restore.sh."
echo
udev_rule_note
