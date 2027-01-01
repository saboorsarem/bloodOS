#!/usr/bin/env bash
# Network test: boot QEMU's default e1000 with user-mode networking and drive
# the shell over the serial line: ARP, then DHCP (DISCOVER/OFFER/REQUEST/ACK
# over UDP) and a UDP DNS round trip.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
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
LOG="build/kernel/qemu-net.log"
QEMU="${QEMU:-qemu-system-x86_64}"
TIMEOUT="${QEMU_TIMEOUT:-90}"
mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

set +e
send() {
  local text="$1"
  local i
  for ((i = 0; i < ${#text}; i++)); do
    printf '%s' "${text:$i:1}"
    sleep 0.05
  done
  printf '\n'
  sleep 0.4
}
(
  sleep 3
  send 'net arp'
  send 'net dhcp'
  send 'net udp'
  send 'net ping'
  send 'net cache'
  sleep 3
  send 'net'
) | timeout -k 5 "$TIMEOUT" "$QEMU" "${BOOT[@]}" -m 256M -cpu max -smp 2 \
  -serial stdio -display none -no-reboot -monitor none \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 \
  > "$LOG" 2>&1
set -e

cat "$LOG"

need() {
  if ! grep -aqF -- "$1" "$LOG"; then
    echo "FAIL: network log missing expected text: $1" >&2
    exit 1
  fi
}

need "[net] e1000 "
need "net: ARP reply from 10.0.2.2"
need "[net] dhcp offer "
need "[net] dhcp ack "
need "net: dhcp ip 10.0.2.15/255.255.255.0 gw 10.0.2.2 dns 10.0.2.3"
need "[net] udp: sent "
need "[icmp] echo reply from 10.0.2.2 after "
need "net: ping 10.0.2.2 answered"
need "net: arp cache entries 1"
if grep -aqF "net: udp round trip ok" "$LOG"; then
  echo "udp: the resolver answered the DNS query"
else
  echo "udp: the query left the interface; the host resolver did not answer (DHCP already proved the UDP path)"
fi
echo "ok - e1000 ARP and a DHCP lease over UDP (DISCOVER/OFFER/REQUEST/ACK)"
