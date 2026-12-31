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
TIMEOUT="${QEMU_TIMEOUT:-90}"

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
send() {
  # type one command a character at a time so the 16-byte UART FIFO never overflows
  local text="$1"
  local i
  for ((i = 0; i < ${#text}; i++)); do
    printf '%s' "${text:$i:1}"
    sleep 0.05
  done
  printf '\n'
  sleep 0.3
}

(
  sleep 3
  send 'help'
  send 'status'
  send 'ticks'
  send 'ticks'
  send 'user'
  send 'fault'
  send 'spawn'
  send 'spawn'
  send 'ps'
  send 'vfs mkdir etc'
  send 'vfs write etc/motd hello vfs'
  send 'vfs read etc/motd'
  send 'vfs list'
  send 'ls'
  send 'ps'
  send 'kill 1'
  send 'ps'
  send 'ticks'
  send 'panic'
  sleep 2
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
need "phase-3 multiprocessing image"
need "PIT timer on IDT vector 32"
need "round-robin every 5 timer ticks (preemptive)"
need "IDT vectors 0-31 installed; user faults kill the process"
need "ring 3 demo via int 0x80"
if ! grep -Eq 'ticks: +[1-9][0-9]*' "$LOG"; then
  echo "FAIL: timer tick counter did not advance" >&2
  exit 1
fi

# ring 3 user mode: a real int 0x80 program writes and exits; a faulting user
# program is killed and control returns to the shell
need "hello from ring 3"
need "user: program exited with status 0"
need "USERFAULT: ring-3 process killed"
need "vector: 0x0000000000000006 (invalid opcode)"
need "action: returning to kernel shell"
need "user: program exited with status 139"

# kernel survived the user fault: the following commands still answer
need "spawned pid 2"
need "spawned pid 3"
need "spawned pid 2"
need "spawned pid 3"
if ! grep -Eq '^[0-9]+ [0-9]+ running [0-9]+ [0-9]+ shell' "$LOG"; then
  echo "FAIL: ps did not show the shell thread running" >&2
  exit 1
fi
if [ "$(grep -Ec '^[0-9]+ [0-9]+ (ready|running) [1-9][0-9]* [1-9][0-9]* worker' "$LOG")" -lt 2 ]; then
  echo "FAIL: worker threads did not accumulate ticks and work counters" >&2
  exit 1
fi
need "killed thread index 1"
if ! grep -Eq '^[0-9]+ [0-9]+ exited [0-9]+ [0-9]+ worker' "$LOG"; then
  echo "FAIL: kill did not move the thread to exited" >&2
  exit 1
fi

# in-memory VFS
need "vfs: mkdir etc"
need "vfs: wrote 9 byte(s) to etc/motd"
need "vfs: etc/motd = hello vfs"
need "dir   etc  0 bytes"
need "file  etc/motd  9 bytes"

# exception handler panic
need "triggering invalid opcode (#UD) -> exception handler"
need "PANIC: unhandled CPU exception"
need "vector: 0x0000000000000006 (invalid opcode)"
need "action: halting machine"

# isa-debug-exit returns (value << 1) | 1. The panic path exits with 0x11 -> 35.
if [ "$RC" -ne 35 ]; then
  echo "FAIL: expected panic exit code 35, got $RC" >&2
  exit 1
fi

echo "ok - bloodOS kernel booted in QEMU, scheduled threads, used the VFS and panicked on #UD"
