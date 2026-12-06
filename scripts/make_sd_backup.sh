#!/bin/bash
# Full image of the Jetson's SD card (/dev/mmcblk0), streamed over SSH and
# gzip-compressed on the Jetson, saved next to this script.
# Run from the Mac. You are asked once for the Jetson's sudo password.
# The Jetson keeps running (crash-consistent image); Ollama is paused meanwhile.
set -euo pipefail
cd "$(dirname "$0")"

OUT="jetson_sd_L4T-36.4.2_$(date +%F).img.gz"
if [ -e "$OUT" ]; then echo "Already exists: $OUT"; exit 1; fi

FREE_GB=$(df -g . | awk 'NR==2 {print $4}')
echo "Free space on the Mac: ${FREE_GB} GB (image is typically 10-40 GB)."
[ "$FREE_GB" -lt 50 ] && { echo "Less than 50 GB free, stopping."; exit 1; }

REMOTE='set -o pipefail
systemctl stop ollama 2>/dev/null || true
echo "Trimming free space..." >&2
fstrim -v / >&2 || true
sync
echo "Imaging /dev/mmcblk0 (125 GB raw)..." >&2
dd if=/dev/mmcblk0 bs=4M status=progress | gzip -1
rc=$?
systemctl start ollama 2>/dev/null || true
exit $rc'

read -rs -p "Jetson sudo password (user jetson): " PW; echo
START=$(date +%s)
# caffeinate keeps the Mac awake; the password goes only to sudo on the Jetson.
if printf '%s\n' "$PW" | caffeinate -i ssh -o ClearAllForwardings=yes -o ServerAliveInterval=15 jetson \
     "sudo -S -p '' bash -c $(printf %q "$REMOTE")" > "$OUT.part"; then
  unset PW
else
  unset PW; echo "Backup FAILED (partial file kept as $OUT.part)"; exit 1
fi

mv "$OUT.part" "$OUT"
echo "Checking the archive..."
gzip -t "$OUT"
SIG=$( (gzip -cd "$OUT" | head -c 520 | tail -c 8) 2>/dev/null || true)
[ "$SIG" = "EFI PART" ] && echo "GPT partition table found: OK" || echo "WARNING: no GPT header found"
shasum -a 256 "$OUT" > "$OUT.sha256"
ls -lh "$OUT"
echo "Done in $(( ($(date +%s) - START) / 60 )) min."
