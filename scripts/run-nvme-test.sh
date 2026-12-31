#!/usr/bin/env bash
# NVMe smoke test: boot with an emulated NVMe controller whose namespace 1
# holds the BOFS superblock at LBA 1 and check that the in-kernel driver reads it.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
TARGET="${1:-}"
if [ -z "$TARGET" ]; then
  if [ -f build/kernel/bloodos.iso ]; then TARGET=build/kernel/bloodos.iso; else TARGET=build/kernel/kernel.elf; fi
fi
LOG="build/kernel/qemu-nvme.log"
IMG="build/kernel/nvme.img"
QEMU="${QEMU:-qemu-system-x86_64}"

wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

if [ ! -f "$TARGET" ]; then echo "FAIL: boot image not found: $TARGET" >&2; exit 1; fi
case "$TARGET" in
  *.iso) BOOT=(-cdrom "$(wpath "$TARGET")") ;;
  *)     BOOT=(-kernel "$(wpath "$TARGET")") ;;
esac
mkdir -p "$(dirname "$LOG")"

dd if=/dev/zero of="$IMG" bs=512 count=16 2>/dev/null
printf 'BOFS\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00' | dd of="$IMG" bs=512 seek=1 conv=notrunc 2>/dev/null
rm -f "$LOG"

"$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 -serial "file:$LOG" \
  -display none -no-reboot -monitor none \
  -drive file="$(wpath "$IMG")",if=none,id=nvme0,format=raw \
  -device nvme,serial=bloodos,drive=nvme0 \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 &
QPID=$!
sleep 4
kill "$QPID" 2>/dev/null || true
wait "$QPID" 2>/dev/null || true

if grep -qF "[nvme] read lba 1: BOFS ok" "$LOG"; then
  echo "ok - NVMe controller brought up and LBA 1 read through the NVMe queue pair"
else
  echo "FAIL: NVMe read did not happen" >&2
  grep -a "\[nvme\]" "$LOG" >&2 || true
  exit 1
fi
