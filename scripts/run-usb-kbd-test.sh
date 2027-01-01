#!/usr/bin/env bash
# USB HID keyboard test: boot with an emulated xHCI controller and a USB
# keyboard, type "help" through QEMU's monitor sendkey and check that the kernel
# decoded the HID report and the shell answered.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required for the monitor driver" >&2; exit 1; fi

cd "$ROOT"
TARGET="${1:-}"
if [ -z "$TARGET" ]; then
  if [ -f build/kernel/bloodos.iso ]; then TARGET=build/kernel/bloodos.iso; else TARGET=build/kernel/kernel.elf; fi
fi
if [ ! -f "$TARGET" ]; then echo "FAIL: boot image not found: $TARGET" >&2; exit 1; fi
wpath() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi; }
case "$TARGET" in
  *.iso) BOOT=(-cdrom "$(wpath "$TARGET")") ;;
  *)     BOOT=(-kernel "$(wpath "$TARGET")") ;;
esac
LOG="build/kernel/qemu-usb.log"
PORT="${USB_MONITOR_PORT:-4478}"
QEMU="${QEMU:-qemu-system-x86_64}"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

"$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 -serial "file:$LOG" \
  -display none -no-reboot -monitor "tcp:127.0.0.1:$PORT,server,nowait" \
  -device qemu-xhci -device usb-kbd \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 &
QPID=$!

for _ in $(seq 1 80); do
  if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
  sleep 0.5
done
sleep 1

"$PY" - "$PORT" <<'EOF'
import socket, sys, time
port = int(sys.argv[1])
deadline = time.time() + 15
while True:
    try:
        s = socket.create_connection(("127.0.0.1", port), timeout=2)
        break
    except OSError:
        if time.time() > deadline:
            raise
        time.sleep(0.2)
time.sleep(0.5)
for key in ["h", "e", "l", "p", "ret"]:
    s.sendall(("sendkey " + key + "\n").encode())
    time.sleep(0.25)
time.sleep(1.5)
s.close()
EOF

sleep 1
kill "$QPID" 2>/dev/null || true
wait "$QPID" 2>/dev/null || true

if ! grep -aqF "[usb] xHCI keyboard online" "$LOG"; then
  echo "FAIL: the xHCI keyboard was not brought up" >&2
  grep -a "usb\]" "$LOG" >&2 || tail -10 "$LOG" >&2
  exit 1
fi
if ! grep -aqF "[usb] HID report received" "$LOG"; then
  echo "FAIL: no HID report arrived from the USB keyboard" >&2
  exit 1
fi
if ! grep -aqF "commands:" "$LOG"; then
  echo "FAIL: the shell did not answer the USB keyboard input" >&2
  tail -15 "$LOG" >&2
  exit 1
fi
echo "ok - xHCI USB keyboard enumerated, HID reports decoded, shell answered"
