#!/usr/bin/env bash
# Build a bootable disk image from the bloodOS hybrid ISO and print the commands
# for writing it to a USB stick or disk (dd on Linux/macOS, Rufus or balenaEtcher
# on Windows).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ISO="${1:-$ROOT/build/kernel/bloodos.iso}"
IMG="${2:-$ROOT/build/kernel/bloodos-disk.img}"

if [ ! -f "$ISO" ]; then
  echo "ISO not found: $ISO — running tools/build-iso.sh"
  bash "$ROOT/tools/build-iso.sh"
fi

cp "$ISO" "$IMG"
echo "wrote $IMG ($(wc -c < "$IMG" | tr -d ' ') bytes)"
cat <<EOF

Write it on Linux/macOS:
  sudo dd if=$IMG of=/dev/sdX bs=4M conv=fsync status=progress

Write it on Windows:
  Rufus -> SELECT $IMG -> Start (DD mode) on the target USB stick.
  Or:  diskpart, then  dd if=$IMG of=\\?\Device\\HarddiskN  with your disk number.

The image boots on legacy BIOS and on UEFI x86-64 firmware (OVMF tested in CI).
EOF
