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
TIMEOUT="${QEMU_TIMEOUT:-300}"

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

# small raw disk image for the polled ATA PIO read path (sector 0 holds a marker)
DISK="$ROOT/build/kernel/disk.img"
dd if=/dev/zero of="$DISK" bs=512 count=8 2>/dev/null
printf 'bloodOS persistent disk0' | dd of="$DISK" conv=notrunc 2>/dev/null
# BOFS read-only volume at LBA 1: superblock + two files at LBA 2 and 3
{
  printf 'BOFS\x02\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00'
  printf 'readme.txt\x00\x00\x00\x00\x00\x00'
  printf '\x02\x00\x00\x00\x14\x00\x00\x00'
  printf 'hello.txt\x00\x00\x00\x00\x00\x00\x00'
  printf '\x03\x00\x00\x00\x10\x00\x00\x00'
  dd if=/dev/zero bs=1 count=448 2>/dev/null
} | dd of="$DISK" bs=512 seek=1 conv=notrunc 2>/dev/null
printf 'readme: bloodOS BOFS' | dd of="$DISK" bs=512 seek=2 conv=notrunc 2>/dev/null
printf 'hello from BOFS!' | dd of="$DISK" bs=512 seek=3 conv=notrunc 2>/dev/null

set +e
send() {
  # type one command a character at a time so the 16-byte UART FIFO never overflows
  local text="$1"
  local i
  local before
  before=$(grep -ao 'bloodOS> ' "$LOG" 2>/dev/null | wc -l)
  for ((i = 0; i < ${#text}; i++)); do
    printf '%s' "${text:$i:1}"
    sleep 0.04
  done
  printf '\n'
  # wait for the shell prompt to come back so the next command is not typed
  # into the middle of the previous one's output
  local tries=0
  while [ "$tries" -lt 100 ]; do
    local now
    now=$(grep -ao 'bloodOS> ' "$LOG" 2>/dev/null | wc -l)
    if [ "${now:-0}" -gt "${before:-0}" ]; then
      break
    fi
    sleep 0.2
    tries=$((tries + 1))
  done
  # let asynchronous output (user processes, AP jobs) settle before typing again
  local stable=0
  local last=0
  local settle=0
  while [ "$stable" -lt 2 ] && [ "$settle" -lt 18 ]; do
    settle=$((settle + 1))
    local size
    size=$(wc -c < "$LOG" 2>/dev/null || echo 0)
    if [ "$size" = "$last" ]; then
      stable=$((stable + 1))
    else
      stable=0
      last="$size"
    fi
    sleep 0.15
  done
}

wait_boot() {
  # keep polling the serial log until the shell prompt shows up
  local tries=0
  while [ "$tries" -lt 150 ]; do
    if grep -aq 'bloodOS> ' "$LOG" 2>/dev/null; then
      return 0
    fi
    sleep 0.2
    tries=$((tries + 1))
  done
  return 1
}

(
  wait_boot
  send 'help'
  send 'status'
  send 'ticks'
  send 'ticks'
  send 'run 0'
  send 'run 3'
  send 'run 4'
  send 'run 5'
  send 'run 1'
  send 'run 6'
  send 'run 7'
  send 'run 8'
  send 'run 9'
  send 'run 10'
  send 'run 11'
  send 'run 12'
  send 'run 13'
  send 'disk'
  send 'fs ls'
  send 'fs read hello.txt'
  send 'fs mount'
  send 'fs write hello.txt hi from bloodOS write path'
  send 'fs read hello.txt'
  send 'vfs read readme.txt'
  send 'vfs read disk0'
  sleep 1
  send 'vfs read fromuser'
  sleep 1
  send 'vfs write motd hello vfs'
  send 'run 3'
  sleep 1
  send 'churn 30'
  send 'work 8'
  send 'runap 0'
  send 'balance'
  send 'cpus'
  send 'run 2'
  send 'run 2'
  sleep 4
  send 'ps'
  sleep 1
  send 'ps'
  send 'kill 1'
  send 'ps'
  send 'spawn'
  send 'spawn'
  send 'ps'
  send 'vfs mkdir etc'
  send 'vfs write etc/motd hello vfs'
  send 'vfs read etc/motd'
  send 'vfs list'
  send 'vfs quota 18'
  send 'vfs write etc/motd hello vfs'
  send 'vfs write etc/big 0123456789'
  send 'vfs quota'
  send 'ls'
  send 'ps'
  send 'kill 1'
  send 'ps'
  send 'ticks'
  send 'probe 1099511627776'
  send 'net'
  send 'net arp'
  send 'heap'
  send 'panic'
  sleep 2
) | timeout "$TIMEOUT" "$QEMU" \
  "${BOOT_ARGS[@]}" \
  -m 256M \
  -cpu max \
  -smp 2 \
  -drive file="$(wpath "$DISK")",if=ide,format=raw,index=0,media=disk \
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
  if ! grep -qF -- "$1" "$LOG"; then
    echo "FAIL: boot log missing expected text: $1" >&2
    exit 1
  fi
}

need "Hello from bloodOS!"
need "commands:"
need "phase-3 multiprocessing image"
# linear framebuffer: the kernel reports the mode it found on the serial console
if ! grep -Eq '\[fb\] linear framebuffer [0-9a-f]{16} [0-9a-f]{4}x[0-9a-f]{4}' "$LOG"; then
  echo "FAIL: no linear framebuffer was detected" >&2
  exit 1
fi

# kernel-fault recovery: a probe of an unmapped address is turned into a fixup
# return instead of a panic, and the shell keeps running
# e1000 NIC: the MAC from the EEPROM and an ARP request answered by QEMU's user net
need "[net] e1000 "
need "net: online 1 mac "
need "net: ARP reply from 10.0.2.2"

need "PROBE: kernel fault recovered at"
need "probe: kernel fault recovered at 1099511627776"

need "PIT timer on IDT vector 32"
need "round-robin every 5 timer ticks (preemptive)"
need "IDT vectors 0-31 installed; user faults kill the process"
need "ring 3 preemptible, per-process page tables, int 0x80"
need "syscalls:       1 write, 2 exit, 3 ticks, 4 read, 5 open, 6 close"
need "caps:           console=1, vfs=2, ticks=4 (per-process mask)"
if ! grep -Eq 'ticks: +[1-9][0-9]*' "$LOG"; then
  echo "FAIL: timer tick counter did not advance" >&2
  exit 1
fi

# ring 3 user mode: isolated per-process address spaces, preemptible slots,
# int 0x80 syscalls (write, exit, ticks, read, open, close)
need "hello from ring 3"
need "file says: bloodOS says hi from a kernel file"
need "open denied"
need "user read: no console input (0 bytes)"

# fork: two branches run in separate address spaces; exec replaces the image;
# the syscall instruction path works alongside int 0x80
need "fork: parent branch"
need "fork: child branch"
need "exec: replacing image"
need "hello via syscall/sysret"

# waitpid: the parent blocks until the forked child exits and reads its status
need "wait: child exits with 3"
need "wait: reaped child exit status 3"

# FD surface: create + write + read + readdir + unlink on a hosted VFS file
need "read: hello fd"
need "dir: userfile"
need "fd: create, write, read, readdir and unlink ok"

# ELF loader: a real ELF64 image (built from user/init.S) is loaded from the
# hosted VFS with argv and envp
need "init.elf: argv[1]=from-exec"
need "init.elf: env=BLOODOS=1"
need "init.elf: done"

# COW fork: the child's write to a shared page must not reach the parent
need "cow: child sees C"
need "cow: parent sees A"

# bidirectional VFS: a file created and written in user mode is readable by the shell
need "vfs: fromuser = written by user"

# VFS-backed user FD: after the Blood shell writes "motd", a user open() sees the
# VFS content instead of the compiled-in file
if [ "$(grep -c 'file says: hello vfs' "$LOG")" -lt 1 ]; then
  echo "FAIL: user open/read did not see the VFS-backed motd file" >&2
  exit 1
fi

# page-table reclamation: 30 spawn/exit cycles would exhaust the 64-page pool
# (3 pages per process) without freeing
need "churn: ok 30 processes spawned, exited and recycled"

# faulting user programs are killed by the kernel instead of panicking
if [ "$(grep -c 'USERFAULT: ring-3 process killed' "$LOG")" -lt 2 ]; then
  echo "FAIL: expected two killed ring-3 processes (page fault + invalid opcode)" >&2
  exit 1
fi
need "vector: 0x000000000000000e (page fault)"
need "cr2:    0x0000000000100000"
need "vector: 0x0000000000000006 (invalid opcode)"
need "slot marked exited with status 139"

# user processes are real scheduler slots: two spinning ring-3 programs are
# preempted by the timer and both accumulate ticks
if [ "$(grep -Ec '^[0-9]+ [0-9]+ user (ready|running) [1-9][0-9]* 0 0 5 spin' "$LOG")" -lt 2 ]; then
  echo "FAIL: ring-3 spin processes did not accumulate timer ticks" >&2
  exit 1
fi
# kernel survived the user faults: the following commands still answer
need "spawned pid"
if ! grep -Eq '^[0-9]+ [0-9]+ kernel running [0-9]+ [0-9]+ 0 0 shell' "$LOG"; then
  echo "FAIL: ps did not show the shell thread running" >&2
  exit 1
fi
if [ "$(grep -Ec '^[0-9]+ [0-9]+ kernel (ready|running) [1-9][0-9]* [1-9][0-9]* 0 0 worker' "$LOG")" -lt 2 ]; then
  echo "FAIL: worker threads did not accumulate ticks and work counters" >&2
  exit 1
fi
need "killed thread index 1"
if ! grep -Eq '^[0-9]+ [0-9]+ kernel exited [0-9]+ [0-9]+ 0 0 worker' "$LOG"; then
  echo "FAIL: kill did not move the thread to exited" >&2
  exit 1
fi

# in-memory VFS
need "vfs: mkdir etc"
need "vfs: wrote 9 byte(s) to etc/motd"
need "vfs: etc/motd = hello vfs"
need "dir   etc  0 bytes"
need "file  etc/motd  9 bytes"
# byte quota: an 18-byte cap lets the 9-byte overwrite through and rejects a second file
need "vfs: quota set to 18 bytes"
need "vfs: quota exceeded (cap 18 bytes, need 28)"
need "vfs: quota 18 bytes (18 used)"

# SMP: the BSP parses the ACPI MADT and starts the AP through the SIPI trampoline;
# both CPUs report online, the AP's own LAPIC timer delivers ticks to it, and it
# answers TLB shootdown IPIs
need "CPUs online: 0x0000000000000002"
need "cpu 0 online 1"
need "cpu 1 online 1"
if ! grep -Eq '^cpu 1 online 1 ticks [1-9][0-9]* idle [1-9][0-9]* work [1-9][0-9]* ipis [1-9][0-9]* user [1-9][0-9]*' "$LOG"; then
  echo "FAIL: AP did not run or did not work" >&2
  exit 1
fi
if ! grep -Eq '^cpu 0 online 1 ticks [1-9][0-9]* idle 0 work 0 ipis 0 user 0$' "$LOG"; then
  echo "FAIL: BSP cpu line changed" >&2
  exit 1
fi

# polled ATA PIO: sector 0 of the attached raw disk is published as disk0
need "disk: lba 0 = bloodOS persistent disk0"
need "disk: published as disk0 (24 bytes)"
need "vfs: disk0 = bloodOS persistent disk0"

# BOFS read-only filesystem: directory table + file read from the ATA disk
need "fs: BOFS volume at LBA 1, 2 file(s)"
need "hello.txt  lba 3  16 bytes"
need "fs: hello.txt = hello from BOFS!"
need "fs: mounted hello.txt into the hosted VFS"
need "vfs: readme.txt = readme: bloodOS BOFS"
# BOFS write: an in-place write of an existing file updates its sector and the
# superblock size, and the new bytes really land in the disk image
need "fs: wrote 26 byte(s) to hello.txt"
need "fs: hello.txt = hi from bloodOS write path"
if ! grep -aq "hi from bloodOS write path" "$DISK"; then
  echo "FAIL: BOFS write did not reach the disk image" >&2
  exit 1
fi

# per-CPU run queues: jobs queued on the AP are executed and counted there
need "work: queued 8 job(s) on APs"

# AP user scheduling: the BSP hands a user slot to an AP, the AP switches into it
# with its own TSS rsp0 and the process CR3, the program runs and exits there
need "runap: spawned user pid"
need "runap: pid done"
need "balance: moved 0 slot(s)"

# in-kernel Blood heap: bump allocator over a fixed arena, self-tested
need "heap: bump arena 512 bytes, 3 allocations, 48 bytes in use; offsets 0 16 40"
need "heap: alloc/store/load self-test ok"
need "heap: oversized request rejected"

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
