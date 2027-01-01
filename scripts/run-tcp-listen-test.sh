#!/usr/bin/env bash
# TCP listener test: the kernel listens on a port, the host connects through
# QEMU's user-net hostfwd, sends a line and reads the echo back.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required" >&2; exit 1; fi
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
LOG="build/kernel/qemu-tcp-listen.log"
GUESTPORT="${TCP_LISTEN_PORT:-2323}"
HOSTPORT=$((GUESTPORT + 1))
QEMU="${QEMU:-qemu-system-x86_64}"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

send() {
  local text="$1" i
  for ((i = 0; i < ${#text}; i++)); do printf '%s' "${text:$i:1}"; sleep 0.1; done
  printf '\n'; sleep 0.5
}

set +e
(
  sleep 4
  printf '\n'
  sleep 0.5
  send "net listen $GUESTPORT"
  sleep 40
) | timeout -k 5 45 "$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 \
  -netdev "user,id=n0,hostfwd=tcp:127.0.0.1:$HOSTPORT-:$GUESTPORT" -device e1000,netdev=n0 \
  -serial stdio -display none -no-reboot -monitor none \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1 &
QPID=$!

"$PY" - "$LOG" "$HOSTPORT" <<'EOF'
import socket, sys, time
log, port = sys.argv[1], int(sys.argv[2])
deadline = time.time() + 40
while time.time() < deadline:
    try:
        text = open(log, "rb").read().decode("utf-8", "replace")
    except OSError:
        text = ""
    if "listening on port" in text:
        break
    time.sleep(0.2)
else:
    print("FAIL: the kernel never reported a listening socket")
    sys.exit(1)
time.sleep(0.5)
s = socket.create_connection(("127.0.0.1", port), timeout=10)
s.sendall(b"ping from host\n")
s.settimeout(10)
data = b""
try:
    while len(data) < 15:
        chunk = s.recv(64)
        if not chunk:
            break
        data += chunk
except socket.timeout:
    pass
s.close()
if data != b"ping from host\n":
    print("FAIL: the echo server returned %r" % data)
    sys.exit(1)
print("client ok")
EOF
CLIENT_RC=$?
wait $QPID 2>/dev/null || true
set -e

if [ "$CLIENT_RC" -ne 0 ]; then
  tail -20 "$LOG" >&2
  exit 1
fi
need() {
  if ! grep -aqF -- "$1" "$LOG"; then
    echo "FAIL: listener log missing: $1" >&2
    tail -25 "$LOG" >&2
    exit 1
  fi
}
need "net: tcp listening on port $GUESTPORT"
need "[tcp] accepted a connection from 10.0.2.2"
need "net: tcp received 15 bytes: ping from host"
need "net: tcp echoed 15 bytes"
need "net: tcp closed"
echo "ok - bloodOS accepted a TCP connection from the host, echoed the line and closed"
