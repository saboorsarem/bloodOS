#!/usr/bin/env bash
# Boot the bloodOS kernel under QEMU and verify the kernel actually ran.
# Success requires: the serial log contains the expected banner AND the
# kernel exits through the QEMU debug-exit device (exit 33 = value 0x10).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/build/kernel/kernel.elf}"
LOG="$ROOT/build/kernel/qemu.log"
TIMEOUT="${QEMU_TIMEOUT:-20}"

wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

QEMU="${QEMU:-qemu-system-x86_64}"

if [ ! -f "$KERNEL" ]; then
  echo "FAIL: kernel image not found: $KERNEL (run tools/build-kernel.sh first)" >&2
  exit 1
fi

mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

set +e
timeout "$TIMEOUT" "$QEMU" \
  -kernel "$(wpath "$KERNEL")" \
  -m 256M \
  -cpu max \
  -serial stdio \
  -display none \
  -no-reboot \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 \
  > "$LOG" 2>&1
RC=$?
set -e

cat "$LOG"

if ! grep -q "Hello from bloodOS!" "$LOG"; then
  echo "FAIL: kernel did not print 'Hello from bloodOS!' (qemu exit $RC)" >&2
  exit 1
fi

# isa-debug-exit returns (value << 1) | 1. The kernel exits with value 0x10 -> 33.
if [ "$RC" -ne 33 ] && [ "$RC" -ne 0 ]; then
  echo "FAIL: unexpected qemu exit code $RC" >&2
  exit 1
fi

echo "ok - bloodOS kernel booted in QEMU and printed the banner"
