#!/usr/bin/env bash
# Create a partitioned disk image that carries a BOFS volume with the kernel
# image and any extra files, and print the dd / Rufus steps for writing it to a
# USB stick or disk.
#
#   tools/make-bofs-disk.sh [output.img] [file ...]
#
# Layout: LBA 0 is an MBR with one partition (type 0x99, BOFS) starting at LBA
# 2048. The BOFS superblock sits at that partition's first sector and the files
# follow; each directory entry stores the absolute LBA and the byte size.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
IMG="${1:-$ROOT/build/kernel/bofs-disk.img}"
shift || true
if [ "$#" -eq 0 ]; then
  set -- "$ROOT/build/kernel/kernel.elf"
fi

PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required" >&2; exit 1; fi

for f in "$@"; do
  if [ ! -f "$f" ]; then echo "FAIL: file not found: $f" >&2; exit 1; fi
done

mkdir -p "$(dirname "$IMG")"
if command -v cygpath >/dev/null 2>&1; then
  HOST_IMG="$(cygpath -m "$IMG")"
  HOST_FILES=()
  for f in "$@"; do HOST_FILES+=("$(cygpath -m "$f")"); done
else
  HOST_IMG="$IMG"
  HOST_FILES=("$@")
fi
"$PY" - "$HOST_IMG" "${HOST_FILES[@]}" <<'EOF'
import os, sys

img, files = sys.argv[1], sys.argv[2:]
PART_START = 2048
PART_SECTORS = 28672          # 14 MiB BOFS volume
TOTAL_SECTORS = PART_START + PART_SECTORS

disk = bytearray(TOTAL_SECTORS * 512)

# --- MBR -------------------------------------------------------------------
mbr = bytearray(512)
mbr[446] = 0x00               # status: not active (no boot code in the MBR)
mbr[447:450] = bytes([0xFE, 0xFF, 0xFF])   # CHS of first sector (LBA-only value)
mbr[450] = 0x99               # partition type: BOFS
mbr[451:454] = bytes([0xFE, 0xFF, 0xFF])
mbr[454:458] = PART_START.to_bytes(4, "little")
mbr[458:462] = PART_SECTORS.to_bytes(4, "little")
mbr[510] = 0x55
mbr[511] = 0xAA
disk[0:512] = mbr

# --- BOFS volume -----------------------------------------------------------
entries = []
cursor = PART_START + 1       # sector after the superblock
sb = bytearray(512)
sb[0:4] = b"BOFS"
sb[4] = len(files)
for i, path in enumerate(files[:8]):
    data = open(path, "rb").read()
    name = os.path.basename(path).encode()[:15]
    off = 16 + i * 24
    sb[off:off + len(name)] = name
    sb[off + 16:off + 20] = cursor.to_bytes(4, "little")
    sb[off + 20:off + 24] = len(data).to_bytes(4, "little")
    sectors = max(1, (len(data) + 511) // 512)
    disk[cursor * 512:cursor * 512 + len(data)] = data
    entries.append((name.decode(), cursor, len(data)))
    cursor += sectors
disk[PART_START * 512:PART_START * 512 + 512] = sb

open(img, "wb").write(disk)
print("wrote %s (%d bytes)" % (img, len(disk)))
print("  MBR partition 1: type 0x99 (BOFS), start LBA %d, %d sectors" % (PART_START, PART_SECTORS))
print("  BOFS superblock at LBA %d" % PART_START)
for name, lba, size in entries:
    print("  file %-16s lba %-6d %d bytes" % (name, lba, size))
EOF

cat <<EOF

Write it on Linux/macOS:
  sudo dd if=$IMG of=/dev/sdX bs=4M conv=fsync status=progress

Write it on Windows:
  Rufus -> SELECT $IMG -> Start (DD mode) on the target USB stick.
  Or:  diskpart, then  dd if=$IMG of=\\?\Device\\HarddiskN  with your disk number.

The volume is a BOFS partition (type 0x99) at LBA 2048; the kernel mounts the
first partition whose sector starts with the BOFS magic, so 'fs ls' sees the
files installed above. The bootable image remains build/kernel/bloodos.iso
(scripts/make-disk.sh writes that to a USB stick).
EOF
