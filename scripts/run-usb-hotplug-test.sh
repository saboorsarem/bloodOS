#!/usr/bin/env bash
# USB hot-plug test: boot with qemu-xhci and a USB keyboard, type "help",
# unplug the keyboard through the QEMU monitor, plug it back in and type "help"
# again. The kernel must drop the keyboard, re-enumerate the port and keep
# answering the shell without a reboot.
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
LOG="build/kernel/qemu-usb-hotplug.log"
PORT="${USB_MONITOR_PORT:-4479}"
QEMU="${QEMU:-qemu-system-x86_64}"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

"$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 -serial "file:$LOG" \
  -display none -no-reboot -monitor "tcp:127.0.0.1:$PORT,server,nowait" \
  -device qemu-xhci,id=xhci -device usb-kbd,id=kbd \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 &
QPID=$!

for _ in $(seq 1 80); do
  if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
  sleep 0.5
done
sleep 1

"$PY" - "$PORT" "$LOG" <<'EOF'
import socket, sys, time
port = int(sys.argv[1])
log = sys.argv[2]

def read_log():
    try:
        with open(log, "rb") as fh:
            return fh.read().decode("utf-8", "replace")
    except OSError:
        return ""

def wait_for(text, count, seconds=15):
    end = time.time() + seconds
    while time.time() < end:
        if read_log().count(text) >= count:
            return True
        time.sleep(0.2)
    return False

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

def keys(text):
    for ch in text:
        s.sendall(("sendkey " + ch + "\n").encode())
        time.sleep(0.25)

if not wait_for("[usb] xHCI keyboard online", 1):
    print("FAIL: the keyboard was not brought up at boot")
    sys.exit(1)
for k in ["h", "e", "l", "p", "ret"]:
    s.sendall(("sendkey " + k + "\n").encode())
    time.sleep(0.25)
if not wait_for("commands:", 1):
    print("FAIL: the shell did not answer the keyboard before the unplug")
    sys.exit(1)

s.sendall(b"device_del kbd\n")
if not wait_for("[usb] keyboard disconnected", 1, 20):
    print("FAIL: the kernel did not notice the unplug")
    sys.exit(1)

s.sendall(b"device_add usb-kbd,id=kbd,bus=xhci.0,port=1\n")
if not wait_for("[usb] device connected, re-enumerating", 1, 20):
    print("FAIL: the kernel did not notice the re-plug")
    sys.exit(1)
if not wait_for("[usb] xHCI keyboard online", 2, 20):
    print("FAIL: the re-plugged keyboard was not re-enumerated")
    sys.exit(1)

for k in ["h", "e", "l", "p", "ret"]:
    s.sendall(("sendkey " + k + "\n").encode())
    time.sleep(0.25)
if not wait_for("commands:", 2, 15):
    print("FAIL: the shell did not answer the re-plugged keyboard")
    sys.exit(1)
s.close()
print("driver ok")
EOF

sleep 1
kill "$QPID" 2>/dev/null || true
wait "$QPID" 2>/dev/null || true

if [ "$(grep -ac "\[usb\] keyboard disconnected" "$LOG")" -lt 1 ]; then
  echo "FAIL: the kernel did not report the unplug" >&2
  grep -a "usb\]" "$LOG" >&2 || tail -10 "$LOG" >&2
  exit 1
fi
if [ "$(grep -ac "\[usb\] xHCI keyboard online" "$LOG")" -lt 2 ]; then
  echo "FAIL: the keyboard was not re-enumerated after the re-plug" >&2
  grep -a "usb\]" "$LOG" >&2 || tail -10 "$LOG" >&2
  exit 1
fi
if [ "$(grep -ac "commands:" "$LOG")" -lt 2 ]; then
  echo "FAIL: the shell did not answer the re-plugged keyboard" >&2
  tail -15 "$LOG" >&2
  exit 1
fi
echo "ok - xHCI keyboard hot-plug: unplug drops the device, re-plug re-enumerates it and the shell keeps answering"
