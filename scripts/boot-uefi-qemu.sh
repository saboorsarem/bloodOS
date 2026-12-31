#!/usr/bin/env bash
# Boot the bloodOS ISO under UEFI firmware (OVMF) in QEMU and check the serial
# banner. Used by CI as the UEFI smoke test; also works locally when OVMF is
# installed.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
ISO="${1:-$ROOT/build/kernel/bloodos.iso}"
LOG="$ROOT/build/kernel/qemu-uefi.log"
TIMEOUT="${QEMU_TIMEOUT:-90}"
QEMU="${QEMU:-qemu-system-x86_64}"

if [ ! -f "$ISO" ]; then
  echo "FAIL: ISO not found: $ISO (run tools/build-iso.sh first)" >&2
  exit 1
fi

QEMU_DIR="$(dirname "$(command -v "$QEMU" 2>/dev/null || echo /nonexistent/qemu)")"
FIRMWARE=""
for cand in \
  "${OVMF_CODE:-}" \
  "$QEMU_DIR/../share/edk2-x86_64-code.fd" \
  /usr/share/OVMF/OVMF_CODE_4M.fd \
  /usr/share/OVMF/OVMF_CODE.fd \
  /usr/share/ovmf/OVMF.fd \
  /usr/share/qemu/OVMF.fd; do
  if [ -n "$cand" ] && [ -f "$cand" ]; then FIRMWARE="$cand"; break; fi
done
if [ -z "$FIRMWARE" ]; then
  echo "FAIL: no OVMF firmware found (install the ovmf package or set OVMF_CODE)" >&2
  exit 1
fi

mkdir -p "$(dirname "$LOG")"
rm -f "$LOG"

set +e
(
  sleep 8
  for c in h a l t; do printf '%s' "$c" || true; sleep 0.05; done
  printf '\n' || true
  sleep 2
) | timeout "$TIMEOUT" "$QEMU" \
  -m 256M \
  -cpu max \
  -smp 2 \
  -drive "if=pflash,format=raw,readonly=on,file=$FIRMWARE" \
  -cdrom "$ISO" \
  -serial stdio \
  -display none \
  -no-reboot \
  -monitor none \
  > "$LOG" 2>&1
set -e

if ! grep -qF "Hello from bloodOS!" "$LOG"; then
  echo "FAIL: UEFI boot did not print the kernel banner" >&2
  tail -20 "$LOG" >&2
  exit 1
fi
echo "ok - bloodOS booted under UEFI (OVMF) and printed the kernel banner"
