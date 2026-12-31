#!/usr/bin/env bash
# bloodOS installer: partition a disk, create a BOFS volume, install the kernel
# and files, and install the GRUB bootloader (BIOS and/or UEFI).
#
#   tools/install-disk.sh <image-or-device> [--size-mb N] [--boot auto|uefi|bios|none]
#                         [--yes] [file ...]
#
# The target is a disk image path (created at --size-mb if missing) or a block
# device such as /dev/sdX. Installing the bootloader needs root (loop mount) and
# the grub tools; --boot none writes the partitions and BOFS volume only and
# works everywhere, including Windows under Git Bash.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
TARGET=""
SIZE_MB=64
BOOT="auto"
ASSUME_YES=0
FILES=()
ESP_START=2048
ESP_SECTORS=65536          # 32 MiB FAT32 ESP
BOFS_START=$((ESP_START + ESP_SECTORS))

while [ "$#" -gt 0 ]; do
  case "$1" in
    --size-mb) SIZE_MB="${2:?--size-mb needs a number}"; shift 2 ;;
    --boot) BOOT="${2:?--boot needs auto|uefi|bios|none}"; shift 2 ;;
    --yes|-y) ASSUME_YES=1; shift ;;
    -h|--help) sed -n '2,12p' "$0"; exit 0 ;;
    -*) echo "FAIL: unknown option $1" >&2; exit 1 ;;
    *) if [ -z "$TARGET" ]; then TARGET="$1"; else FILES+=("$1"); fi; shift ;;
  esac
done

if [ -z "$TARGET" ]; then echo "FAIL: usage: tools/install-disk.sh <image-or-device> [files...]" >&2; exit 1; fi
if [ "${#FILES[@]}" -eq 0 ]; then FILES=("$ROOT/build/kernel/kernel.elf"); fi
for f in "${FILES[@]}"; do
  if [ ! -f "$f" ]; then echo "FAIL: file not found: $f" >&2; exit 1; fi
done

PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required" >&2; exit 1; fi

IS_BLOCK=0
if [ -b "$TARGET" ]; then IS_BLOCK=1; fi

if [ "$IS_BLOCK" -eq 0 ]; then
  if [ -f "$TARGET" ] && [ "$ASSUME_YES" -eq 0 ]; then
    echo "FAIL: $TARGET exists; pass --yes to overwrite it" >&2
    exit 1
  fi
  mkdir -p "$(dirname "$TARGET")"
  dd if=/dev/zero of="$TARGET" bs=1M count="$SIZE_MB" status=none
  echo "created $TARGET (${SIZE_MB} MiB)"
elif [ "$ASSUME_YES" -eq 0 ]; then
  echo "FAIL: $TARGET is a block device; pass --yes once you are sure it is the right disk" >&2
  exit 1
fi

if command -v cygpath >/dev/null 2>&1; then
  HOST_TARGET="$(cygpath -m "$TARGET")"
  HOST_FILES=(); for f in "${FILES[@]}"; do HOST_FILES+=("$(cygpath -m "$f")"); done
else
  HOST_TARGET="$TARGET"
  HOST_FILES=("${FILES[@]}")
fi

TOTAL_SECTORS=$(( $(wc -c < "$TARGET" 2>/dev/null || echo 0) / 512 ))
if [ "$IS_BLOCK" -eq 1 ]; then
  TOTAL_SECTORS=$(( $(blockdev --getsize64 "$TARGET") / 512 ))
fi
if [ "$TOTAL_SECTORS" -le $((BOFS_START + 2048)) ]; then
  echo "FAIL: $TARGET is too small for an ESP plus a BOFS partition" >&2
  exit 1
fi
BOFS_SECTORS=$((TOTAL_SECTORS - BOFS_START))

"$PY" - "$HOST_TARGET" "$BOFS_START" "$BOFS_SECTORS" "${HOST_FILES[@]}" <<'EOF'
import os, sys

img = sys.argv[1]
bofs_start = int(sys.argv[2])
bofs_sectors = int(sys.argv[3])
files = sys.argv[4:]

with open(img, "r+b") as fh:
    def put(lba, data):
        fh.seek(lba * 512)
        fh.write(data)

    # --- MBR: p1 = EFI system partition, p2 = BOFS -------------------------
    mbr = bytearray(512)
    for i, (ptype, start, length) in enumerate([
        (0xEF, 2048, 65536),
        (0x99, bofs_start, bofs_sectors),
    ]):
        o = 446 + i * 16
        mbr[o] = 0x00
        mbr[o + 1:o + 4] = bytes([0xFE, 0xFF, 0xFF])
        mbr[o + 4] = ptype
        mbr[o + 5:o + 8] = bytes([0xFE, 0xFF, 0xFF])
        mbr[o + 8:o + 12] = start.to_bytes(4, "little")
        mbr[o + 12:o + 16] = length.to_bytes(4, "little")
    mbr[510] = 0x55
    mbr[511] = 0xAA
    put(0, mbr)

    # --- BOFS volume in partition 2 ---------------------------------------
    sb = bytearray(512)
    sb[0:4] = b"BOFS"
    sb[4] = len(files)
    cursor = bofs_start + 1
    for i, path in enumerate(files[:8]):
        data = open(path, "rb").read()
        name = os.path.basename(path).encode()[:15]
        off = 16 + i * 24
        sb[off:off + len(name)] = name
        sb[off + 16:off + 20] = cursor.to_bytes(4, "little")
        sb[off + 20:off + 24] = len(data).to_bytes(4, "little")
        put(cursor, data)
        cursor += max(1, (len(data) + 511) // 512)
    put(bofs_start, sb)
    print("  MBR: p1 ESP (type 0xEF) at LBA 2048, p2 BOFS (type 0x99) at LBA %d, %d sectors" % (bofs_start, bofs_sectors))
    print("  BOFS superblock at LBA %d with %d file(s)" % (bofs_start, len(files)))
EOF

if [ "$BOOT" = "none" ]; then
  echo "partitions and BOFS volume written; skipping the bootloader (--boot none)"
  exit 0
fi

if [ "$(id -u)" -ne 0 ]; then
  echo "FAIL: installing the bootloader needs root (loop mount, grub-install); re-run with sudo or pass --boot none" >&2
  exit 1
fi
for tool in grub-install mkfs.vfat losetup mount; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "FAIL: $tool not found (install grub-common, grub-pc-bin, grub-efi-amd64-bin and dosfstools)" >&2
    exit 1
  fi
done

mkfs.vfat -F 32 -n BLOODOS --offset "$ESP_START" -S 512 "$TARGET" > /dev/null
LOOP="$(losetup --find --show --offset $((ESP_START * 512)) --sizelimit $((ESP_SECTORS * 512)) "$TARGET")"
MNT="$(mktemp -d)"
cleanup() { umount "$MNT" 2>/dev/null || true; [ -n "${LOOP:-}" ] && losetup -d "$LOOP" 2>/dev/null || true; rmdir "$MNT" 2>/dev/null || true; }
trap cleanup EXIT
mount "$LOOP" "$MNT"
mkdir -p "$MNT/boot/grub"
cp "${FILES[0]}" "$MNT/boot/kernel.elf"
cat > "$MNT/boot/grub/grub.cfg" <<'EOF'
set timeout=0
set default=0

menuentry "bloodOS" {
    multiboot /boot/kernel.elf
    boot
}
EOF
case "$BOOT" in
  uefi) TARGETS="x86_64-efi" ;;
  bios) TARGETS="i386-pc" ;;
  *)    TARGETS="x86_64-efi i386-pc" ;;
esac
for t in $TARGETS; do
  if [ "$t" = "x86_64-efi" ]; then
    grub-install --target=x86_64-efi --efi-directory="$MNT" --boot-directory="$MNT/boot" \
      --no-nvram --removable --modules="part_msdos" "$TARGET" > /dev/null
  else
    grub-install --target=i386-pc --boot-directory="$MNT/boot" --modules="part_msdos" "$TARGET" > /dev/null
  fi
  echo "installed GRUB for $t"
done
sync
umount "$MNT"
LOOP=""
echo "installed: partitions, BOFS volume and GRUB on $TARGET"
cat <<EOF

Write the image to a USB stick or disk:
  Linux/macOS:  sudo dd if=$TARGET of=/dev/sdX bs=4M conv=fsync status=progress
  Windows:      Rufus -> SELECT $TARGET -> Start (DD mode)
The disk boots on UEFI x86-64 firmware and on legacy BIOS (GRUB multiboot), and
the BOFS partition holds the installed files (fs ls in the kernel shell).
EOF
