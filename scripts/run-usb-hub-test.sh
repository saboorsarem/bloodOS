#!/usr/bin/env bash
# USB hub test: boot with qemu-xhci, a USB 2.0 hub on root port 1 and a keyboard
# behind it. The kernel must read the hub descriptor, power its downstream
# ports, enumerate the keyboard through the hub route string and decode reports.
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
LOG="build/kernel/qemu-usb-hub.log"
PORT="${USB_MONITOR_PORT:-4480}"
QEMU="${QEMU:-qemu-system-x86_64}"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

"$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 -serial "file:$LOG" \
  -display none -no-reboot -monitor "tcp:127.0.0.1:$PORT,server,nowait" \
  -device qemu-xhci,id=xhci -device usb-hub,id=hub0,port=1 -device usb-kbd,id=kbd0,port=1.2 \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 &
QPID=$!

for _ in $(seq 1 80); do
  if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
  sleep 0.5
done
sleep 2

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
for k in ["h", "e", "l", "p", "ret"]:
    s.sendall(("sendkey " + k + "\n").encode())
    time.sleep(0.25)
time.sleep(1.5)
s.close()
EOF

sleep 1
kill "$QPID" 2>/dev/null || true
wait "$QPID" 2>/dev/null || true

if ! grep -aqF "[usb] hub online" "$LOG"; then
  echo "FAIL: the USB hub was not enumerated" >&2
  grep -a "usb\]" "$LOG" >&2 || tail -10 "$LOG" >&2
  exit 1
fi
if ! grep -aqF "[usb] keyboard behind hub" "$LOG"; then
  echo "FAIL: the keyboard behind the hub was not found" >&2
  grep -a "usb\]" "$LOG" >&2 || tail -10 "$LOG" >&2
  exit 1
fi
if ! grep -aqF "commands:" "$LOG"; then
  echo "FAIL: the shell did not answer the keyboard behind the hub" >&2
  tail -15 "$LOG" >&2
  exit 1
fi
echo "ok - USB hub enumerated, downstream keyboard addressed through the hub route string and decoded"
