#!/usr/bin/env bash
# In-kernel ESP test: boot with a blank disk attached, run `install esp 0` in the
# kernel shell and parse the resulting image from the host side: MBR partition
# type 0xEF, a FAT32 BPB, the FAT chain and the directory tree with the files.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PY="$(command -v python3 || command -v python || true)"
if [ -z "$PY" ]; then echo "FAIL: python3/python required" >&2; exit 1; fi
cd "$ROOT"
TARGET="${1:-}"
if [ -z "$TARGET" ]; then
  if [ -f build/kernel/bloodos.iso ]; then TARGET=build/kernel/bloodos.iso; else TARGET=build/kernel/kernel.elf; fi
fi
LOG="build/kernel/qemu-esp-install.log"
IMG="build/kernel/esp-disk.img"
TIMEOUT="${QEMU_TIMEOUT:-90}"
QEMU="${QEMU:-qemu-system-x86_64}"
wpath() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi; }
case "$TARGET" in
  *.iso) BOOT_ARGS=(-cdrom "$(wpath "$TARGET")") ;;
  *)     BOOT_ARGS=(-kernel "$(wpath "$TARGET")") ;;
esac

dd if=/dev/zero of="$IMG" bs=1M count=40 status=none

send() {
  local text="$1" i
  for ((i = 0; i < ${#text}; i++)); do printf '%s' "${text:$i:1}"; sleep 0.12; done
  printf '\n'; sleep 0.8
}

set +e
(
  for _ in $(seq 1 80); do
    if grep -aq "bloodOS>" "$LOG" 2>/dev/null; then break; fi
    sleep 0.5
  done
  sleep 2
  printf '
'
  sleep 0.5
  send 'install esp 0'
  sleep 2
) | timeout "$TIMEOUT" "$QEMU" "${BOOT_ARGS[@]}" -m 256M -cpu max -smp 2 \
  -drive file="$(wpath "$IMG")",format=raw,if=ide,index=0,media=disk \
  -serial stdio -display none -no-reboot -monitor none -boot order=d \
  -device isa-debug-exit,iobase=0x501,iosize=0x04 > "$LOG" 2>&1
set -e

if ! grep -aqF "install: FAT32 ESP written to disk 0" "$LOG"; then
  echo "FAIL: the kernel did not report the ESP write" >&2
  tail -25 "$LOG" >&2
  exit 1
fi

"$PY" - "$IMG" <<'EOF'
import struct, sys

img = open(sys.argv[1], "rb").read()
base = 2048 * 512

def fail(msg):
    print("FAIL: " + msg)
    sys.exit(1)

ptype = img[446 + 4]
start, count = struct.unpack_from("<II", img, 446 + 8)
if ptype != 0xEF:
    fail("partition 1 type is 0x%02x, expected 0xEF" % ptype)
if start != 2048:
    fail("partition 1 starts at LBA %d, expected 2048" % start)

bpb = img[base:base + 512]
if bpb[510:512] != b"\x55\xaa":
    fail("no boot sector signature")
bps, spc, rsvd, nfats = struct.unpack_from("<HBHB", bpb, 11)
if (bps, spc, rsvd, nfats) != (512, 1, 32, 2):
    fail("unexpected BPB geometry: bps=%d spc=%d rsvd=%d fats=%d" % (bps, spc, rsvd, nfats))
fatsz, = struct.unpack_from("<I", bpb, 36)
rootclus, = struct.unpack_from("<I", bpb, 44)
if fatsz != 1024 or rootclus != 2:
    fail("unexpected FAT size %d or root cluster %d" % (fatsz, rootclus))

fat = img[base + rsvd * 512:base + rsvd * 512 + 512]
for c in range(2, 10):
    v, = struct.unpack_from("<I", fat, c * 4)
    if (v & 0x0FFFFFFF) != 0x0FFFFFFF:
        fail("cluster %d is not end-of-chain in the FAT" % c)

dstart = base + (rsvd + nfats * fatsz) * 512

def cluster(c):
    return img[dstart + (c - 2) * 512:dstart + (c - 1) * 512]

def entries(c):
    sec = cluster(c)
    out = []
    for i in range(16):
        e = sec[i * 32:(i + 1) * 32]
        if e[0] == 0:
            break
        base = e[0:8].decode("ascii", "replace").rstrip()
        ext = e[8:11].decode("ascii", "replace").rstrip()
        name = base + "." + ext if ext else base
        out.append((name, e[11],
                    (e[26] | (e[27] << 8) | (e[20] << 16) | (e[21] << 24)),
                    struct.unpack_from("<I", e, 28)[0]))
    return out

def lfn_names(c):
    """Reassemble long-file-name entries (attribute 0x0F) in one directory."""
    sec = cluster(c)
    out = {}
    pending = {}
    for i in range(16):
        e = sec[i * 32:(i + 1) * 32]
        if e[0] == 0 or e[0] == 0xE5:
            continue
        if e[11] == 0x0F:
            order = e[0] & 0x3F
            units = []
            for off in (1, 3, 5, 7, 9, 14, 16, 18, 20, 22, 24, 28, 30):
                units.append(e[off] | (e[off + 1] << 8))
            pending[order] = (units, e[13])
            continue
        if pending:
            chars = []
            for k in sorted(pending):
                chars.extend(pending[k][0])
            text = []
            for u in chars:
                if u == 0 or u == 0xFFFF:
                    break
                text.append(chr(u))
            short = e[0:8].decode("ascii", "replace").rstrip() + e[8:11].decode("ascii", "replace").rstrip()
            out["".join(text)] = (short, len(pending), pending[1][1])
            pending = {}
    return out

root = entries(2)
names = {n.strip(): (a, c, s) for n, a, c, s in root}
lfns = lfn_names(2)
if "bloodOS notes.txt" not in lfns:
    fail("root directory has no long file name entry (found %s)" % sorted(lfns))
short, seq, chk = lfns["bloodOS notes.txt"]
if short != "BLOODN~1TXT" or seq != 2:
    fail("long name is attached to %r via %d entries" % (short, seq))
def fat_checksum(name11):
    total = 0
    for ch in name11.encode():
        total = ((total >> 1) + (0x80 if total & 1 else 0) + ch) & 0xFF
    return total
if chk != fat_checksum(short):
    fail("long-name checksum 0x%02x does not match the short name" % chk)
long_entry = names.get("BLOODN~1.TXT")
if long_entry is None or long_entry[2] != 23:
    fail("the long-named file has no short entry of 23 bytes")
for need in ("EFI", "BOOT", "INSTALL.TXT"):
    if need not in names:
        fail("root directory has no %s entry (found %s)" % (need, sorted(names)))
if names["EFI"][0] != 0x10 or names["BOOT"][0] != 0x10:
    fail("EFI/BOOT are not directories")
efi = {n.strip(): (a, c, s) for n, a, c, s in entries(3)}
if "BOOT" not in efi or efi["BOOT"][1] != 4:
    fail("EFI/BOOT directory entry missing")
efiboot = {n.strip(): (a, c, s) for n, a, c, s in entries(4)}
if "GRUB.CFG" not in efiboot:
    fail("EFI/BOOT/grub.cfg missing")
cfg = cluster(efiboot["GRUB.CFG"][1])[:efiboot["GRUB.CFG"][2]].decode()
if not cfg.startswith("set timeout=0"):
    fail("grub.cfg content is wrong: %r" % cfg[:40])
bootdir = {n.strip(): (a, c, s) for n, a, c, s in entries(6)}
if "GRUB" not in bootdir:
    fail("/boot/grub missing")
grubdir = {n.strip(): (a, c, s) for n, a, c, s in entries(7)}
if "GRUB.CFG" not in grubdir:
    fail("/boot/grub/grub.cfg missing")
note = cluster(names["INSTALL.TXT"][1])[:names["INSTALL.TXT"][2]].decode()
if note != "ESP written by bloodOS\n":
    fail("install.txt content is wrong: %r" % note)
longdata = cluster(long_entry[1])[:long_entry[2]]
if longdata != b"ESP written by bloodOS\n":
    fail("the long-named file has the wrong content: %r" % longdata)
extra = {n.strip(): (a, c, s) for n, a, c, s in entries(4)}
if "EXTRA" not in extra or extra["EXTRA"][0] != 0x10:
    fail("EFI/BOOT/EXTRA directory missing")
deep = {n.strip(): (a, c, s) for n, a, c, s in entries(extra["EXTRA"][1])}
if "NOTES.TXT" not in deep:
    fail("EFI/BOOT/EXTRA/notes.txt missing")
deep_text = cluster(deep["NOTES.TXT"][1])[:deep["NOTES.TXT"][2]].decode()
if deep_text != "deep dir file\n":
    fail("third-level file content is wrong: %r" % deep_text)
print("host-side FAT32 parse ok: BPB, FAT chain 2..9, /EFI/BOOT/grub.cfg, /boot/grub/grub.cfg, /install.txt")
EOF

echo "ok - in-kernel installer formatted a FAT32 ESP at LBA 2048 and wrote a grub.cfg tree"
