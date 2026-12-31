#!/usr/bin/env bash
# PS/2 keyboard smoke test: boot the kernel, type "help\n" through QEMU's
# monitor sendkey (the PS/2 keyboard path, not the serial port) and check that
# the shell answered.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-build/kernel/kernel.elf}"
LOG="build/kernel/qemu-kbd.log"
PORT="${KBD_MONITOR_PORT:-4477}"
QEMU="${QEMU:-qemu-system-x86_64}"

if [ ! -f "$KERNEL" ]; then
  echo "FAIL: kernel not found: $KERNEL" >&2
  exit 1
fi
PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required for the monitor driver" >&2; exit 1; fi

cd "$ROOT"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"
case "$KERNEL" in /*) KERNEL="$(cd "$(dirname "$KERNEL")" && pwd)/$(basename "$KERNEL")";; esac

"$QEMU" -kernel "$KERNEL" -m 256M -cpu max -smp 2 -serial "file:$LOG" \
  -display none -no-reboot -monitor "tcp:127.0.0.1:$PORT,server,nowait" \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 &
QPID=$!
sleep 3


"$PY" - "$PORT" <<'EOF'
import socket, sys, time
port = int(sys.argv[1])
deadline = time.time() + 10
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

# the framebuffer console must have drawn the same text: the screendump has ink
"$PY" - <<'EOF'
import sys
data = open("build/kernel/fb.ppm", "rb").read()
head, _, rest = data.partition(b"\n255\n")
w, h = head.split()[1:3]
w, h = int(w), int(h)
pixels = rest[: w * h * 3]
bg = pixels[:3]
ink = sum(1 for i in range(0, len(pixels), 3) if pixels[i : i + 3] != bg)
if ink < 200:
    print("FAIL: framebuffer console is blank (ink pixels: %d)" % ink, file=sys.stderr)
    sys.exit(1)
print("ok - framebuffer console rendered %dx%d pixels with %d ink pixels" % (w, h, ink))
EOF
