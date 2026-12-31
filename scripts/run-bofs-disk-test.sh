#!/usr/bin/env bash
# Partitioned BOFS disk test: build a disk image with tools/make-bofs-disk.sh
# (MBR + one BOFS partition carrying the kernel image and a text file), boot it
# and check that the kernel finds the volume through the partition table, lists
# the installed files and reads and rewrites one of them.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
TARGET="${1:-}"
if [ -z "$TARGET" ]; then
  if [ -f build/kernel/bloodos.iso ]; then TARGET=build/kernel/bloodos.iso; else TARGET=build/kernel/kernel.elf; fi
fi
if [ ! -f "$TARGET" ]; then echo "FAIL: boot image not found: $TARGET" >&2; exit 1; fi
LOG="build/kernel/qemu-bofs-disk.log"
IMG="build/kernel/bofs-disk.img"
MOTD="build/kernel/motd.txt"
TIMEOUT="${QEMU_TIMEOUT:-90}"
QEMU="${QEMU:-qemu-system-x86_64}"

wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

case "$TARGET" in
  *.iso) BOOT_ARGS=(-cdrom "$(wpath "$TARGET")") ;;
  *)     BOOT_ARGS=(-kernel "$(wpath "$TARGET")") ;;
esac

printf 'installed by make-bofs-disk' > "$MOTD"
bash tools/make-bofs-disk.sh "$IMG" build/kernel/kernel.elf "$MOTD" > /dev/null

send() {
  local text="$1"
  local i
  for ((i = 0; i < ${#text}; i++)); do
    printf '%s' "${text:$i:1}"
    sleep 0.08
  done
  printf '\n'
  sleep 0.8
}

set +e
(
  # wait for the shell prompt in the serial log before typing anything
  for _ in $(seq 1 80); do
    if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
    sleep 0.5
  done
  sleep 1
  send 'fs ls'
  send 'fs read motd.txt'
  send 'fs write motd.txt rewritten on the partitioned volume'
  send 'fs read motd.txt'
  sleep 2
) | timeout "$TIMEOUT" "$QEMU" "${BOOT_ARGS[@]}" -m 256M -cpu max -smp 2 \
  -drive file="$(wpath "$IMG")",if=ide,format=raw,index=0,media=disk \
  -serial stdio -display none -no-reboot -monitor none -boot order=d \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1
set -e

need() {
  if ! grep -aqF -- "$1" "$LOG"; then
    echo "FAIL: partitioned BOFS log missing expected text: $1" >&2
    tail -25 "$LOG" >&2 || true
    exit 1
  fi
}

need "fs: BOFS volume at LBA 2048, 2 file(s)"
need "kernel.elf"
need "fs: motd.txt = installed by make-bofs-disk"
need "fs: wrote 35 byte(s) to motd.txt"
need "fs: motd.txt = rewritten on the partitioned volume"
if ! grep -aq "rewritten on the partitioned volume" "$IMG"; then
  echo "FAIL: the BOFS write did not reach the partitioned image" >&2
  exit 1
fi
echo "ok - partitioned BOFS volume mounted at LBA 2048, kernel.elf listed and motd.txt read/written"
