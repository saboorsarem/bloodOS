#!/usr/bin/env bash
# Installer test: run tools/install-disk.sh on a fresh image, then boot it.
# With root and the GRUB tools the image boots on its own (UEFI under OVMF, else
# legacy BIOS); without them the script checks the partition layout by booting
# the kernel with the installed image attached and listing the BOFS volume.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
IMG="build/kernel/installed.img"
KERNEL="build/kernel/kernel.elf"
MOTD="build/kernel/installed.txt"
LOG="build/kernel/qemu-install.log"
TIMEOUT="${QEMU_TIMEOUT:-60}"
QEMU="${QEMU:-qemu-system-x86_64}"

wpath() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi; }

printf 'installed by tools/install-disk.sh' > "$MOTD"

CAN_BOOT=0
if [ "$(id -u)" -eq 0 ] && command -v grub-install >/dev/null 2>&1 && command -v mkfs.vfat >/dev/null 2>&1; then
  CAN_BOOT=1
fi

if [ "$CAN_BOOT" -eq 1 ]; then
  bash tools/install-disk.sh "$IMG" --size-mb 64 --yes --boot auto "$KERNEL" "$MOTD"
else
  bash tools/install-disk.sh "$IMG" --size-mb 64 --yes --boot none "$KERNEL" "$MOTD"
fi

OVMF=""
for cand in "${OVMF_CODE:-}" /usr/share/OVMF/OVMF_CODE.fd /usr/share/ovmf/OVMF.fd /usr/share/qemu/OVMF.fd; do
  if [ -n "$cand" ] && [ -f "$cand" ]; then OVMF="$cand"; break; fi
done

rm -f "$LOG"
if [ "$CAN_BOOT" -eq 1 ] && [ -n "$OVMF" ]; then
  echo "booting the installed disk under UEFI"
  set +e
  timeout "$TIMEOUT" "$QEMU" -m 256M -cpu max -smp 2 \
    -drive "if=pflash,format=raw,readonly=on,file=$OVMF" \
    -drive file="$(wpath "$IMG")",format=raw,if=ide \
    -serial stdio -display none -no-reboot -monitor none > "$LOG" 2>&1 < /dev/null
  set -e
  if ! grep -aqF "Hello from bloodOS!" "$LOG"; then
    echo "FAIL: the installed disk did not boot under UEFI" >&2
    tail -20 "$LOG" >&2
    exit 1
  fi
  echo "ok - installed disk boots on its own under UEFI and prints the kernel banner"
elif [ "$CAN_BOOT" -eq 1 ]; then
  echo "booting the installed disk with legacy BIOS"
  set +e
  timeout "$TIMEOUT" "$QEMU" -m 256M -cpu max -smp 2 \
    -drive file="$(wpath "$IMG")",format=raw,if=ide \
    -serial stdio -display none -no-reboot -monitor none > "$LOG" 2>&1 < /dev/null
  set -e
  if ! grep -aqF "Hello from bloodOS!" "$LOG"; then
    echo "FAIL: the installed disk did not boot with legacy BIOS" >&2
    tail -20 "$LOG" >&2
    exit 1
  fi
  echo "ok - installed disk boots on its own with legacy BIOS and prints the kernel banner"
else
  echo "GRUB tools or root not available: checking the installed layout instead"
  send() {
    local text="$1" i
    for ((i = 0; i < ${#text}; i++)); do printf '%s' "${text:$i:1}"; sleep 0.08; done
    printf '\n'; sleep 0.8
  }
  set +e
  (
    for _ in $(seq 1 80); do
      if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
      sleep 0.5
    done
    sleep 1
    send 'fs ls'
    send 'fs read installed.txt'
    sleep 1
  ) | timeout "$TIMEOUT" "$QEMU" -kernel "$(wpath "$KERNEL")" -m 256M -cpu max -smp 2 \
      -drive file="$(wpath "$IMG")",format=raw,if=ide,index=0,media=disk \
      -serial stdio -display none -no-reboot -monitor none -boot order=c \
      -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1
  set -e
  need() {
    if ! grep -aqF -- "$1" "$LOG"; then
      echo "FAIL: installed layout check missing: $1" >&2
      tail -25 "$LOG" >&2
      exit 1
    fi
  }
  need "fs: BOFS volume at LBA 67584, 2 file(s)"
  need "kernel.elf"
  need "fs: installed.txt = installed by tools/install-disk.sh"
  echo "ok - installer layout: BOFS volume in partition 2 at LBA 67584 with kernel.elf and the installed file"
fi
