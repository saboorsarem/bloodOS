#!/usr/bin/env bash
# Build a bootable hybrid ISO (BIOS via GRUB multiboot + UEFI via GRUB EFI) for
# bloodOS. Requires: tools/build-kernel.sh output, grub-mkrescue, xorriso; for the
# UEFI half also grub-efi-amd64-bin (Debian/Ubuntu package name) and mtools.
# grub-mkrescue picks up the EFI modules automatically when they are installed, so
# the same ISO boots on legacy BIOS and on UEFI x86-64 firmware (OVMF, real
# hardware).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build/kernel"
TREE="$BUILD/iso"
ISO="$BUILD/bloodos.iso"

wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

if [ ! -f "$BUILD/kernel.elf" ]; then
  echo "kernel.elf missing; building it first"
  bash "$ROOT/tools/build-kernel.sh"
fi

rm -rf "$TREE"
mkdir -p "$TREE/boot/grub"
cp "$BUILD/kernel.elf" "$TREE/boot/kernel.elf"

cat > "$TREE/boot/grub/grub.cfg" <<'EOF'
set timeout=0
set default=0

menuentry "bloodOS" {
    set gfxpayload=1024x768x32
    multiboot /boot/kernel.elf
    boot
}
EOF

if ! command -v grub-mkrescue >/dev/null 2>&1; then
  echo "FAIL: grub-mkrescue not found (install grub-pc-bin, grub-efi-amd64-bin and xorriso)" >&2
  exit 1
fi

grub-mkrescue -o "$(wpath "$ISO")" "$(wpath "$TREE")" --quiet
ls -lh "$ISO"

if command -v xorriso >/dev/null 2>&1; then
  if xorriso -indev "$(wpath "$ISO")" -report_el_torito plain 2>/dev/null | grep -qi "efi"; then
    echo "ISO is hybrid: BIOS (GRUB multiboot) + UEFI (El Torito EFI image)"
  else
    echo "ISO built for BIOS only (install grub-efi-amd64-bin to add the UEFI boot image)"
  fi
fi
