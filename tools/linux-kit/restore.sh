#!/usr/bin/env bash
# Put the backup made by install.sh back on a 2.8" NanoVNA-H.
set -u
cd -- "$(dirname -- "${BASH_SOURCE[0]}")" || exit 1

echo
echo "  This puts the backup made by install.sh back on your 2.8\" NanoVNA-H,"
echo "  exactly as it was before."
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

shopt -s nullglob
backups=(h-backup-*.bin)
if [ "${#backups[@]}" -eq 0 ]; then
  echo "  No backup (h-backup-....bin) found in this folder."
  exit 1
fi
n=0
for b in "${backups[@]}"; do
  n=$((n + 1))
  echo "    $n  $b"
done
echo
pick=1
if [ "$n" -gt 1 ]; then
  while :; do
    printf '  Which backup? Type its number and press Enter: '
    if ! IFS= read -r pick; then
      printf '\n'
      pick=1
    fi
    if [[ "$pick" =~ ^[0-9]+$ ]] && [ "$pick" -ge 1 ] && [ "$pick" -le "$n" ]; then
      break
    fi
    echo "  No backup with that number."
  done
fi
BACKUP=${backups[$((pick - 1))]}
BSIZE=$(file_size "$BACKUP")
if [ "$BSIZE" != 131072 ]; then
  echo "  $BACKUP is not a whole backup ($BSIZE bytes, not 131,072). Not using it."
  exit 1
fi
echo
echo "  Put the H in update mode: switch it off, hold the jog button in,"
echo "  switch it on, and plug it in."
echo
pause
echo
echo "  Putting $BACKUP back. Don't unplug the H until this says it is done."
run_du "$TMP/restore.log" 0 "" 10 0 -d 0483:df11 -a 0 -s 0x08000000:leave -D "$BACKUP"
if ! grep -qF -- 'File downloaded successfully' "$TMP/restore.log"; then
  echo
  echo "  It did not finish. What dfu-util said:"
  cat "$TMP/restore.log"
  echo
  echo "  Check the H is in update mode and try again. Help:"
  echo "    https://github.com/HamRadioDude/NanoVNA-DipStick/issues"
  exit 1
fi
echo
echo "  Done. Your H is back as it was before. It restarts by itself."
echo
udev_rule_note
