#!/usr/bin/env bash
# Boot the bloodOS kernel under QEMU and verify it really runs:
#   - prints the kernel banner on the serial console
#   - answers the serial shell (help, status, ps, ls, echo)
#   - exits through the QEMU debug-exit device from the shell's `halt` command
#
# Usage: scripts/run-qemu.sh [kernel.elf | bloodos.iso]
# Defaults to build/kernel/bloodos.iso when present, otherwise kernel.elf
# (with QEMU's multiboot -kernel loader, which requires a recent QEMU).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TARGET="${1:-}"
if [ -z "$TARGET" ]; then
  if [ -f "$ROOT/build/kernel/bloodos.iso" ]; then
    TARGET="$ROOT/build/kernel/bloodos.iso"
  else
    TARGET="$ROOT/build/kernel/kernel.elf"
  fi
fi
LOG="$ROOT/build/kernel/qemu.log"
TIMEOUT="${QEMU_TIMEOUT:-30}"

wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

QEMU="${QEMU:-qemu-system-x86_64}"

if [ ! -f "$TARGET" ]; then
  echo "FAIL: boot image not found: $TARGET (run tools/build-kernel.sh first)" >&2
  exit 1
fi

BOOT_ARGS=()
case "$TARGET" in
  *.iso) BOOT_ARGS=(-cdrom "$(wpath "$TARGET")") ;;
  *)     BOOT_ARGS=(-kernel "$(wpath "$TARGET")") ;;
esac

mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

set +e
(
  sleep 3
  printf 'help\n'
  sleep 1
  printf 'status\n'
  sleep 1
  printf 'ps\n'
  sleep 1
  printf 'ls\n'
  sleep 1
  printf 'echo hi\n'
  sleep 1
  printf 'halt\n'
  sleep 1
) | timeout "$TIMEOUT" "$QEMU" \
  "${BOOT_ARGS[@]}" \
  -m 256M \
  -cpu max \
  -serial stdio \
  -display none \
  -no-reboot \
  -monitor none \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 \
  > "$LOG" 2>&1
RC=$?
set -e

cat "$LOG"

need() {
  if ! grep -q -- "$1" "$LOG"; then
    echo "FAIL: boot log missing expected text: $1" >&2
    exit 1
  fi
}

need "Hello from bloodOS!"
need "commands:"
need "phase-2 boot image"
need "PIT 100 Hz via IDT vector 32"
if ! grep -Eq 'ticks: +[1-9][0-9]*' "$LOG"; then
  echo "FAIL: timer tick counter did not advance" >&2
  exit 1
fi
need "bloodos-kernel"
need "motd"
need "echo: hi"

# isa-debug-exit returns (value << 1) | 1. The shell's halt exits with 0x10 -> 33.
if [ "$RC" -ne 33 ] && [ "$RC" -ne 0 ]; then
  echo "FAIL: unexpected qemu exit code $RC" >&2
  exit 1
fi

echo "ok - bloodOS kernel booted in QEMU, ran the serial shell and halted cleanly"
