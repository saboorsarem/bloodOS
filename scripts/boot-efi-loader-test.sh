#!/usr/bin/env bash
# Boot the in-tree UEFI loader under OVMF: build boot/efi/loader.c into
# BOOTX64.EFI, put it on a FAT32 ESP image and check that the firmware runs it.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required" >&2; exit 1; fi
cd "$ROOT"
LOG="$ROOT/build/efi/qemu-efi-loader.log"
IMG="$ROOT/build/efi/esp-disk.img"
TIMEOUT="${QEMU_TIMEOUT:-90}"
QEMU="${QEMU:-qemu-system-x86_64}"
wpath() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi; }

bash tools/build-efi.sh > /dev/null
if [ ! -f build/kernel/kernel.elf ]; then
  echo "FAIL: build/kernel/kernel.elf not found (run tools/build-kernel.sh first)" >&2
  exit 1
fi
"$PY" tools/make-efi-esp.py "$(wpath "$IMG")" 70 "EFI\\BOOT\\BOOTX64.EFI=$(wpath build/efi/BOOTX64.EFI)" "EFI\\BOOT\\KERNEL.ELF=$(wpath build/kernel/kernel.elf)" > /dev/null

QEMU_DIR="$(dirname "$(command -v "$QEMU" 2>/dev/null || echo /nonexistent/qemu)")"
FIRMWARE=""
for cand in \
  "${OVMF_CODE:-}" \
  "$QEMU_DIR/../share/edk2-x86_64-code.fd" \
  "$QEMU_DIR/share/edk2-x86_64-code.fd" \
  /usr/share/OVMF/OVMF_CODE_4M.fd \
  /usr/share/OVMF/OVMF_CODE.fd \
  /usr/share/ovmf/OVMF.fd \
  /usr/share/qemu/OVMF.fd; do
  if [ -n "$cand" ] && [ -f "$cand" ]; then FIRMWARE="$cand"; break; fi
done
if [ -z "$FIRMWARE" ]; then
  echo "FAIL: no OVMF firmware found (install the ovmf package or set OVMF_CODE)" >&2
  exit 1
fi

rm -f "$LOG"
set +e
timeout "$TIMEOUT" "$QEMU" \
  -m 256M -cpu max -smp 2 \
  -drive "if=pflash,format=raw,readonly=on,file=$(wpath "$FIRMWARE")" \
  -drive "file=$(wpath "$IMG"),format=raw,if=ide,index=0,media=disk" \
  -serial stdio -display none -no-reboot -monitor none > "$LOG" 2>&1
set -e

if ! grep -aq "bloodOS EFI loader starting" "$LOG"; then
  echo "FAIL: OVMF did not run the in-tree EFI loader" >&2
  tr -d '\000' < "$LOG" | tail -15 >&2
  exit 1
fi
if ! grep -aq "Hello from bloodOS!" "$LOG"; then
  echo "FAIL: the loader did not hand off to the Blood kernel" >&2
  tr -d '\000' < "$LOG" | tail -15 >&2
  exit 1
fi
echo "ok - the in-tree UEFI loader loaded kernel.elf from the ESP and started the Blood kernel under OVMF"
