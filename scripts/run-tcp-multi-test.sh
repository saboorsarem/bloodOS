#!/usr/bin/env bash
# TCP multi-socket test: the kernel opens three sockets to the host echo server
# at the same time, sends a different line on each and prints every reply.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required for the echo server" >&2; exit 1; fi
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
LOG="build/kernel/qemu-tcp-multi.log"
PORT="${TCP_MULTI_PORT:-5610}"
TIMEOUT="${QEMU_TIMEOUT:-120}"
QEMU="${QEMU:-qemu-system-x86_64}"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

"$PY" - "$PORT" <<'EOF' &
import socket, sys, threading
port = int(sys.argv[1])
srv = socket.socket()
srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
srv.bind(("127.0.0.1", port))
srv.listen(4)
srv.settimeout(60)

def serve(conn):
    try:
        while True:
            data = conn.recv(1024)
            if not data:
                break
            conn.sendall(b"echo: " + data)
    except OSError:
        pass
    finally:
        conn.close()

while True:
    try:
        conn, _ = srv.accept()
    except OSError:
        break
    threading.Thread(target=serve, args=(conn,), daemon=True).start()
EOF
SERVER_PID=$!
sleep 1

set +e
send() {
  local text="$1" i
  for ((i = 0; i < ${#text}; i++)); do printf '%s' "${text:$i:1}"; sleep 0.1; done
  printf '\n'; sleep 0.5
}
(
  for _ in $(seq 1 80); do
    if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
    sleep 0.5
  done
  sleep 2
  printf '\n'
  sleep 0.4
  send "net multi $PORT"
  sleep 8
) | timeout -k 5 "$TIMEOUT" "$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 \
  -netdev "user,id=n0,hostfwd=tcp:127.0.0.1:$((PORT + 1))-:$PORT" -device e1000,netdev=n0 \
  -serial stdio -display none -no-reboot -monitor none \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1
RC=$?
set -e
kill "$SERVER_PID" 2>/dev/null || true

if ! grep -aqF "net: tcp multi replies 3" "$LOG"; then
  echo "FAIL: the kernel did not complete all three sockets (qemu rc=$RC)" >&2
  tail -25 "$LOG" >&2
  exit 1
fi
for k in 0 1 2; do
  if ! grep -aqF "[tcp] multi socket $k reply echo: sock$k" "$LOG"; then
    echo "FAIL: socket $k did not get its own echoed line" >&2
    tail -25 "$LOG" >&2
    exit 1
  fi
done
echo "ok - three TCP sockets open at once, each exchanging its own line with the host echo server"
