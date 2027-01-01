#!/usr/bin/env bash
# In-kernel installer test: boot with a blank disk attached, run
# `install list` and `install bofs 0` in the kernel shell, then check that the
# image really carries the MBR and the BOFS volume the kernel wrote.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
TARGET="${1:-}"
if [ -z "$TARGET" ]; then
  if [ -f build/kernel/bloodos.iso ]; then TARGET=build/kernel/bloodos.iso; else TARGET=build/kernel/kernel.elf; fi
fi
LOG="build/kernel/qemu-inkernel-install.log"
IMG="build/kernel/inkernel-disk.img"
TIMEOUT="${QEMU_TIMEOUT:-90}"
QEMU="${QEMU:-qemu-system-x86_64}"
wpath() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi; }
case "$TARGET" in
  *.iso) BOOT_ARGS=(-cdrom "$(wpath "$TARGET")") ;;
  *)     BOOT_ARGS=(-kernel "$(wpath "$TARGET")") ;;
esac

dd if=/dev/zero of="$IMG" bs=1M count=40 status=none

send() {
  local text="$1" i
  for ((i = 0; i < ${#text}; i++)); do printf '%s' "${text:$i:1}"; sleep 0.08; done
  printf '\n'; sleep 0.8
}

set +e
(
  for _ in $(seq 1 80); do
    if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
    sleep 0.5
  done
  sleep 1
  send 'install list'
  send 'install bofs 0'
  send 'fs ls'
  sleep 1
) | timeout "$TIMEOUT" "$QEMU" "${BOOT_ARGS[@]}" -m 256M -cpu max -smp 2 \
  -drive file="$(wpath "$IMG")",format=raw,if=ide,index=0,media=disk \
  -serial stdio -display none -no-reboot -monitor none -boot order=d \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1
set -e

need() {
  if ! grep -aqF -- "$1" "$LOG"; then
    echo "FAIL: in-kernel installer log missing: $1" >&2
    tail -25 "$LOG" >&2
    exit 1
  fi
}

need "install: block devices"
need "install: BOFS volume written to disk 0 at LBA 2048 with install.txt"
need "fs: BOFS volume at LBA 2048, 1 file(s)"
if ! grep -aq "installed by bloodOS" "$IMG"; then
  echo "FAIL: the BOFS file written by the kernel is not in the disk image" >&2
  exit 1
fi
if [ "$(dd if="$IMG" bs=1 skip=510 count=2 2>/dev/null | od -An -tx1 | tr -d ' \n')" != "55aa" ]; then
  echo "FAIL: the kernel did not write a valid MBR signature" >&2
  exit 1
fi
if [ "$(dd if="$IMG" bs=512 skip=2048 count=1 2>/dev/null | head -c 4)" != "BOFS" ]; then
  echo "FAIL: no BOFS superblock at LBA 2048 of the installed image" >&2
  exit 1
fi
echo "ok - in-kernel installer wrote an MBR + BOFS volume at LBA 2048 with install.txt"
