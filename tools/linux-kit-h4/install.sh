#!/usr/bin/env bash
# DipStick installer for Linux (4" NanoVNA-H4).
# Same job as tools/windows-kit-h4/install.bat: check the unit, back it up,
# flash the two-part .dfu, read it back to check what was written, restart,
# and keep the backup so restore.sh can put it back.
set -u
cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit 1

echo
echo " =========================================================="
echo "  DipStick installer for the 4\" NanoVNA-H4"
echo " =========================================================="
echo
echo "  This puts DipStick on your NanoVNA-H4. It makes a backup"
echo "  of what is on it now first, so you can go back."
echo
echo "  For the 4\" NanoVNA-H4 only. Not for the 2.8\" NanoVNA-H."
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

# Run dfu-util with a log file, a row of dots, and a time limit so a transfer
# that stops partway cannot hang for ever. Sets RUN to done or stopped.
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
    if [ "$t" -ge "$limit" ]; then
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

retry_help() {
  echo
  echo "  To try again:"
  echo "    1. Unplug the H4 and switch it off."
  echo "    2. Hold the jog button in and switch it on (update mode)."
  echo "    3. Plug it in and run install.sh once more."
  echo
  echo "  If it stops partway again, change one thing and try once more:"
  echo "    - plug the H4 in through a USB hub. Some newer computers find the"
  echo "      H4 but then lose the transfer partway, and a hub between the"
  echo "      computer and the H4 usually fixes that;"
  echo "    - or use another USB port (one on the computer itself, a black"
  echo "      USB 2.0 one if it has any) and another, shorter cable."
  help_and_exit
}

# ---- Which file -----------------------------------------------------------
# From DipStick 2.0 the H4 file is a .dfu: the firmware is in two parts, with
# the stock firmware's factory calibration between them, and a .dfu lets
# dfu-util write the two parts and leave what is between them alone.
FW=""
shopt -s nullglob
for f in NanoVNA-H4_*.dfu; do FW=$f; done
if [ -z "$FW" ]; then
  echo "  No DipStick file for the H4 (NanoVNA-H4_....dfu) found in this folder."
  echo "  Unzip the whole kit into one folder and run install.sh from there."
  exit 1
fi
echo "  File: $FW"
echo

# ---- Update mode ----------------------------------------------------------
while :; do
  echo " ----------------------------------------------------------"
  echo "  1. Switch the H4 off."
  echo "  2. Hold the jog button in (push it like a button) and switch the H4 on."
  echo "     The screen stays dark (or blank white). That is update mode."
  echo "  3. Plug the H4 into this computer with a USB cable that carries data."
  echo " ----------------------------------------------------------"
  echo
  pause
  echo
  echo "  Looking for the H4..."
  run_du "$TMP/list.txt" 30 "" 10 1 -l
  if ! grep -q '0483:df11' "$TMP/list.txt"; then
    echo
    echo "  The H4 was not found. Check, then try again:"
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
  # mode of its own can be listed as "Cannot open" while the H4 is fine.
  if grep '0483:df11' "$TMP/list.txt" | grep -Eiq 'Cannot open|LIBUSB_ERROR'; then
    echo
    echo "  The H4 was found, but this user is not allowed to open it."
    echo "  Run the installer with sudo, for example:"
    echo "    sudo bash install.sh"
    echo "  Or add a udev rule yourself (see README.txt; this kit does not"
    echo "  create it)."
    exit 1
  fi
  # ---- Is it really an H4? -----------------------------------------------
  # The H4 and the 2.8 inch H look the same in update mode. dfu-util shows the
  # chip's flash layout: the H4 says 128*0002Kg, the 2.8 inch H 064*0002Kg.
  if grep -qF -- '/0x08000000/064*' "$TMP/list.txt"; then
    echo
    echo "  This looks like a 2.8 inch NanoVNA-H, not a 4 inch NanoVNA-H4."
    echo "  This file is for the H4 only and is too big for the 2.8 inch H."
    echo "  Nothing was changed. The 2.8 inch H has its own kit, DipStick Lite."
    exit 1
  fi
  if ! grep -qF -- '/0x08000000/128*' "$TMP/list.txt"; then
    echo
    echo "  This does not look like the usual NanoVNA-H4. DipStick may not work on it."
    echo "  What it reported:"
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

# ---- A name for the backup ------------------------------------------------
TS=$(date +%Y%m%d-%H%M%S 2>/dev/null || echo "$$")
BACKUP="h4-backup-${TS}.bin"
if [ -e "$BACKUP" ]; then BACKUP="h4-backup-${TS}-$$.bin"; fi

# ---- Backup ---------------------------------------------------------------
echo "  Step 1 of 3: backing up what is on the H4 now to $BACKUP"
echo "  It takes up to a minute; the dots show it is still working."
run_du "$TMP/log.txt" 180 "" 10 0 -d 0483:df11 -a 0 -s 0x08000000:262144 -U "$BACKUP"
BSIZE=$(file_size "$BACKUP")
if [ "$BSIZE" != 262144 ]; then
  echo
  echo "  The backup did not complete, so nothing was installed. Your H4 is unchanged."
  if [ "$RUN" = stopped ]; then
    echo "  It stopped partway and did not go on, so it was ended after 180 seconds."
  fi
  rm -f "$BACKUP"
  echo "  What dfu-util said:"
  cat "$TMP/log.txt"
  retry_help
fi
echo "  Backup done (262,144 bytes). Keep this file: it is how you go back,"
echo "  and it holds your old calibrations too."

# The place where the stock firmware keeps its factory calibration, as it is
# now. DipStick's installer never writes there; step 3 checks that it didn't.
CAL_OK=1
rm -f "$TMP/cal_before.bin"
run_du "$TMP/log.txt" 60 "" 10 1 -d 0483:df11 -a 0 -s 0x08023800:18432 -U "$TMP/cal_before.bin"
CSIZE=$(file_size "$TMP/cal_before.bin")
if [ "$CSIZE" != 18432 ]; then CAL_OK=""; fi
echo

# ---- Install --------------------------------------------------------------
echo "  Step 2 of 3: installing $FW"
echo "  Don't unplug the H4 until this says it is done. It takes up to a minute;"
echo "  the dots show it is still working."
run_du "$TMP/log.txt" 240 "" 10 0 -d 0483:df11 -a 0 -D "$FW"
if ! grep -qF -- 'done parsing DfuSe file' "$TMP/log.txt"; then
  echo
  echo "  The install did not finish."
  if [ "$RUN" = stopped ]; then
    echo "  It stopped partway and did not go on, so it was ended after 240 seconds."
  fi
  echo
  echo "  This does not harm the H4. Update mode is built into the chip and"
  echo "  cannot be erased, so the H4 can always be flashed again. The screen"
  echo "  may stay white or dark until it is."
  echo "  What dfu-util said:"
  cat "$TMP/log.txt"
  retry_help
fi
echo "  Installed."
echo

# ---- Check ----------------------------------------------------------------
# Each part of DipStick is read back and compared with the copy of it in this
# folder (check-ADDRESS.dat), and the stock firmware's factory calibration
# area is compared with what it was before the install.
# CHECK: 0 all as it should be, 1 the stock calibration area changed,
# 2 a part of DipStick reads back wrong, 9 could not be checked.
echo "  Step 3 of 3: checking what was written"
CHECK=0
shopt -s nullglob
check_files=(check-*.dat)
nparts=${#check_files[@]}
if [ "$nparts" -eq 0 ]; then CHECK=9; fi
if [ "$nparts" -gt 0 ] || [ -n "$CAL_OK" ]; then printf '  Working '; fi
if [ "$nparts" -gt 0 ]; then
  for pf in "${check_files[@]}"; do
    PSIZE=$(file_size "$pf")
    base=${pf##*/}
    hex=${base#check-}
    hex=${hex%.dat}
    if [[ ! "$hex" =~ ^[0-9A-Fa-f]{8}$ ]]; then
      if [ "$CHECK" -eq 0 ]; then CHECK=9; fi
      continue
    fi
    PADDR="0x$hex"
    rm -f "$TMP/part.bin"
    run_du "$TMP/log.txt" 120 "" 10 1 -d 0483:df11 -a 0 -s "${PADDR}:${PSIZE}" -U "$TMP/part.bin"
    printf '.'
    RSIZE=$(file_size "$TMP/part.bin")
    if [ "$RSIZE" != "$PSIZE" ]; then
      if [ "$CHECK" -eq 0 ]; then CHECK=9; fi
      continue
    fi
    if ! cmp -s "$TMP/part.bin" "$pf"; then CHECK=2; fi
  done
fi

if [ -z "$CAL_OK" ]; then
  if [ "$CHECK" -eq 0 ]; then CHECK=9; fi
else
  rm -f "$TMP/cal_after.bin"
  run_du "$TMP/log.txt" 60 "" 10 1 -d 0483:df11 -a 0 -s 0x08023800:18432 -U "$TMP/cal_after.bin"
  printf '.'
  CSIZE=$(file_size "$TMP/cal_after.bin")
  if [ "$CSIZE" != 18432 ]; then
    if [ "$CHECK" -eq 0 ]; then CHECK=9; fi
  elif ! cmp -s "$TMP/cal_before.bin" "$TMP/cal_after.bin"; then
    CHECK=1
    cp -f "$TMP/cal_after.bin" "h4-calarea-after-${TS}.bin" 2>/dev/null || true
  fi
fi
if [ "$nparts" -gt 0 ] || [ -n "$CAL_OK" ]; then echo; fi

# ---- Restart --------------------------------------------------------------
# Ask the H4 to leave update mode and start DipStick. On some computers
# dfu-util never notices that the H4 has gone and would wait for good, so it
# is ended a few seconds after it has sent the request.
rm -f "$TMP/leave.bin"
run_du "$TMP/log.txt" 30 "Submitting leave request" 6 1 -d 0483:df11 -a 0 -s 0x08000000:2048:leave -U "$TMP/leave.bin"
LEFT=""
if grep -qF -- 'Submitting leave request' "$TMP/log.txt"; then LEFT=1; fi
echo

if [ "$CHECK" -eq 0 ]; then
  echo "  Checked: both parts of DipStick read back correctly, and the stock"
  echo "  firmware's factory calibration area is exactly as it was."
fi
if [ "$CHECK" -eq 1 ]; then
  echo
  echo "  WARNING: the area that holds the stock firmware's factory calibration"
  echo "  changed during the install. That should never happen."
  echo "  Your backup $BACKUP still holds it: keep that file safe."
  echo "  Please report this, with $BACKUP and"
  echo "  h4-calarea-after-${TS}.bin kept as they are."
  help_and_exit
fi
if [ "$CHECK" -eq 2 ]; then
  echo
  echo "  WARNING: DipStick did not read back as it is in $FW."
  echo "  Put the H4 back in update mode and run install.sh once more."
  echo "  If it happens again, please report it."
  help_and_exit
fi
if [ "$CHECK" -eq 9 ]; then
  echo "  The check could not be run. DipStick is installed; this only"
  echo "  means the result was not read back and compared."
fi

echo
echo " =========================================================="
echo "  Done. DipStick is installed."
echo " =========================================================="
echo
if [ -n "$LEFT" ]; then
  echo "  The H4 restarts by itself. If the screen stays dark, unplug it and"
  echo "  switch it off and on."
else
  echo "  The H4 did not restart by itself. Unplug it, then switch it off and on."
fi
echo
echo "  Updating from an earlier DipStick? You are done: your settings,"
echo "  calibrations and saved results are kept."
echo
echo "  First time on DipStick? Three things to do once:"
echo "    1. Settings > Generator chip: check it matches your H4"
echo "       (the back label ends in MS for MS5351; the FAQ explains)."
echo "    2. Settings > Touch cal, with the stylus or a fingernail."
echo "    3. Menu > Calibrate: do HF ALL and VHF/UHF with the parts that"
echo "       came with the H4."
echo
echo "  Your backup is $BACKUP in this folder."
echo "  To go back to what was on the H4 before, run restore.sh."
echo
udev_rule_note
