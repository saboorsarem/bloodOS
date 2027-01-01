#!/usr/bin/env bash
# PS/2 keyboard + framebuffer smoke test: boot the image, type "help\n" through
# QEMU's monitor sendkey (the PS/2 keyboard path, not the serial port), check the
# shell answered, then dump the screen and check the framebuffer console drew it.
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
case "$TARGET" in
  *.iso) BOOT=(-cdrom "$(wpath "$TARGET" 2>/dev/null || printf '%s' "$TARGET")") ;;
  *)     BOOT=(-kernel "$(wpath "$TARGET" 2>/dev/null || printf '%s' "$TARGET")") ;;
esac
LOG="build/kernel/qemu-kbd.log"
PORT="${KBD_MONITOR_PORT:-4477}"
QEMU="${QEMU:-qemu-system-x86_64}"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG" build/kernel/fb.ppm

"$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 -serial "file:$LOG" \
  -display none -no-reboot -monitor "tcp:127.0.0.1:$PORT,server,nowait" \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 &
QPID=$!
sleep 4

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
# shifted keys: "echo SHIFT!" exercises the shift map
time.sleep(0.5)
for key in ["e", "c", "h", "o", "spc", "shift-s", "shift-h", "shift-i", "shift-f", "shift-t", "shift-1", "ret"]:
    s.sendall(("sendkey " + key + "\n").encode())
    time.sleep(0.25)
time.sleep(1.0)
for key in ["f", "b", "ret"]:
    s.sendall(("sendkey " + key + "\n").encode())
    time.sleep(0.25)
time.sleep(1.5)
s.sendall(b"screendump build/kernel/fb.ppm\n")
time.sleep(1.0)
s.close()
EOF

sleep 1
kill "$QPID" 2>/dev/null || true
wait "$QPID" 2>/dev/null || true

if grep -qF "commands:" "$LOG"; then
  echo "ok - PS/2 keyboard input reached the kernel shell (help output via sendkey)"
else
  echo "FAIL: shell did not answer keyboard input" >&2
  tail -20 "$LOG" >&2
  exit 1
fi

if grep -qF "echo: SHIFT!" "$LOG"; then
  echo "ok - shift keys produced uppercase and shifted symbols (echo: SHIFT!)"
else
  echo "FAIL: shifted PS/2 keys did not reach the shell" >&2
  grep -a "echo:" "$LOG" >&2 || tail -10 "$LOG" >&2
  exit 1
fi

# the framebuffer console must have drawn the same text: the screendump has ink
"$PY" - <<'EOF'
import sys
data = open("build/kernel/fb.ppm", "rb").read()
head, _, rest = data.partition(b"\n255\n")
w, h = (int(v) for v in head.split()[1:3])
pixels = rest[: w * h * 3]
bg = pixels[:3]
ink = sum(1 for i in range(0, len(pixels), 3) if pixels[i : i + 3] != bg)
if ink < 200:
    print("FAIL: framebuffer console is blank (ink pixels: %d)" % ink, file=sys.stderr)
    sys.exit(1)
if ink < 20000:
    print("FAIL: the framebuffer graphics demo did not draw (ink pixels: %d)" % ink, file=sys.stderr)
    sys.exit(1)
print("ok - framebuffer console + graphics demo rendered %dx%d pixels with %d ink pixels" % (w, h, ink))
EOF
