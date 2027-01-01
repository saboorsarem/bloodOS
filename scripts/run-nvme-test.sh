#!/usr/bin/env bash
# NVMe test: boot with an emulated NVMe controller whose namespace 1 is a
# partitioned BOFS volume (tools/make-bofs-disk.sh), check the controller comes
# up and that BOFS lists, reads and rewrites a file through the NVMe write path.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
TARGET="${1:-}"
if [ -z "$TARGET" ]; then
  if [ -f build/kernel/bloodos.iso ]; then TARGET=build/kernel/bloodos.iso; else TARGET=build/kernel/kernel.elf; fi
fi
if [ ! -f "$TARGET" ]; then echo "FAIL: boot image not found: $TARGET" >&2; exit 1; fi
LOG="build/kernel/qemu-nvme.log"
IMG="build/kernel/nvme.img"
MOTD="build/kernel/nvme-motd.txt"
TIMEOUT="${QEMU_TIMEOUT:-90}"
QEMU="${QEMU:-qemu-system-x86_64}"

wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

case "$TARGET" in
  *.iso) BOOT_ARGS=(-cdrom "$(wpath "$TARGET")") ;;
  *)     BOOT_ARGS=(-kernel "$(wpath "$TARGET")") ;;
esac

printf 'nvme volume file' > "$MOTD"
bash tools/make-bofs-disk.sh "$IMG" build/kernel/kernel.elf "$MOTD" > /dev/null

send() {
  local text="$1"
  local i
  local before
  before=$(grep -ao 'bloodOS> ' "$LOG" 2>/dev/null | wc -l)
  for ((i = 0; i < ${#text}; i++)); do
    printf '%s' "${text:$i:1}"
    sleep 0.08
  done
  printf '\n'
  local tries=0
  while [ "$tries" -lt 80 ]; do
    local now
    now=$(grep -ao 'bloodOS> ' "$LOG" 2>/dev/null | wc -l)
    if [ "${now:-0}" -gt "${before:-0}" ]; then break; fi
    sleep 0.2
    tries=$((tries + 1))
  done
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
  send 'fs read nvme-motd.txt'
  send 'fs write nvme-motd.txt written over NVMe'
  send 'fs read nvme-motd.txt'
  sleep 1
  send 'nvme'
  sleep 1
) | timeout "$TIMEOUT" "$QEMU" "${BOOT_ARGS[@]}" -m 256M -cpu max -smp 2 \
  -drive file="$(wpath "$IMG")",if=none,id=nvme0,format=raw \
  -device nvme,serial=bloodos,drive=nvme0 \
  -serial stdio -display none -no-reboot -monitor none -boot order=d \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1
set -e

need() {
  if ! grep -aqF -- "$1" "$LOG"; then
    echo "FAIL: NVMe log missing expected text: $1" >&2
    tail -25 "$LOG" >&2 || true
    exit 1
  fi
}

need "[nvme] controller online"
need "fs: BOFS volume at LBA 2048, 2 file(s)"
need "fs: nvme-motd.txt = nvme volume file"
need "fs: wrote 17 byte(s) to nvme-motd.txt"
need "fs: nvme-motd.txt = written over NVMe"
need "[nvme] msi-x enabled, vector 0x83"
if ! grep -aEq 'nvme: interrupts [0-9]+, io queues 2' "$LOG"; then
  echo "FAIL: the nvme shell command did not report its interrupt and queue counts" >&2
  tail -25 "$LOG" >&2
  exit 1
fi
IRQS="$(grep -aEo 'nvme: interrupts [0-9]+' "$LOG" | tail -1 | grep -Eo '[0-9]+')"
echo "note: NVMe MSI-X completions counted: $IRQS (QEMU 9+ delivers them; older hosts stay on polling)"
if ! grep -aq "written over NVMe" "$IMG"; then
  echo "FAIL: the NVMe write did not reach the namespace image" >&2
  exit 1
fi
echo "ok - NVMe controller online, BOFS volume read and rewritten through the NVMe write path"
