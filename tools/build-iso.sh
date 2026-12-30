#!/usr/bin/env bash
# Build a bootable ISO for bloodOS using GRUB's multiboot loader.
# Requires: tools/build-kernel.sh output, grub-mkrescue (grub-pc-bin + xorriso).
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
    multiboot /boot/kernel.elf
    boot
}
EOF

if ! command -v grub-mkrescue >/dev/null 2>&1; then
  echo "FAIL: grub-mkrescue not found (install grub-pc-bin and xorriso)" >&2
  exit 1
fi

grub-mkrescue -o "$(wpath "$ISO")" "$(wpath "$TREE")" --quiet
ls -lh "$ISO"
