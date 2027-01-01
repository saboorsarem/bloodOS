#!/usr/bin/env bash
# TCP backlog test: the kernel listens with a backlog and two host clients
# connect while it is serving, each sending its own line and reading the echo.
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
LOG="build/kernel/qemu-tcp-backlog.log"
GUESTPORT="${TCP_BACKLOG_PORT:-2383}"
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
  for _ in $(seq 1 80); do
    if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
    sleep 0.5
  done
  printf '\n'
  sleep 0.4
  send "net backlog $GUESTPORT"
  sleep 40
) | timeout -k 5 50 "$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 \
  -netdev "user,id=n0,hostfwd=tcp:127.0.0.1:$HOSTPORT-:$GUESTPORT" -device e1000,netdev=n0 \
  -serial stdio -display none -no-reboot -monitor none \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1 &
QPID=$!

"$PY" - "$LOG" "$HOSTPORT" <<'EOF'
import socket, sys, threading, time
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
time.sleep(0.4)

results = {}
def client(name, line):
    try:
        s = socket.create_connection(("127.0.0.1", port), timeout=15)
        s.sendall(line)
        s.settimeout(15)
        data = b""
        while len(data) < len(line):
            chunk = s.recv(64)
            if not chunk:
                break
            data += chunk
        results[name] = data
        s.close()
    except OSError as exc:
        results[name] = ("error: %s" % exc).encode()

threads = [threading.Thread(target=client, args=("one", b"first client\n")),
           threading.Thread(target=client, args=("two", b"second client\n"))]
for t in threads:
    t.start()
for t in threads:
    t.join()
bad = {k: v for k, v in results.items() if v != (b"first client\n" if k == "one" else b"second client\n")}
if bad:
    print("FAIL: backlog echo mismatch: %r" % bad)
    sys.exit(1)
print("clients ok")
EOF
CLIENT_RC=$?
wait $QPID 2>/dev/null || true
set -e

if [ "$CLIENT_RC" -ne 0 ]; then
  tail -25 "$LOG" >&2
  exit 1
fi
need() {
  if ! grep -aqF -- "$1" "$LOG"; then
    echo "FAIL: backlog log missing: $1" >&2
    tail -25 "$LOG" >&2
    exit 1
  fi
}
need "net: tcp listening on port $GUESTPORT"
need "[tcp] backlog connection "
need "echoed first client"
need "echoed second client"
need "net: tcp backlog served 2"
echo "ok - bloodOS queued two connections in the listen backlog and echoed both"
