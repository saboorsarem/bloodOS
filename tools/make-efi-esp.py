#!/usr/bin/env python3
"""Build a minimal FAT32 EFI system partition image holding the files given on
command line:  make-efi-esp.py out.img [SIZE_MB] [fat_path=host_path ...].
FAT32 needs at least 65525 clusters, so the image has to be ~70 MB or more;
OVMF reports "Not Found" and falls through to the next boot option on a
smaller volume."""
import struct, sys

def build_esp(path, files, size_mb=8):
    """Build a minimal FAT32 ESP disk image (MBR partition 0xEF at LBA 2048).
    files: list of (path_parts, bytes)."""
    SEC = 512
    base = 2048
    esp_sectors = size_mb * 1024 * 1024 // SEC - base
    rsvd = 32
    fsec = 1024          # sectors per FAT
    dstart = rsvd + 2 * fsec

    img = bytearray(esp_sectors * SEC)
    full = bytearray((base + esp_sectors) * SEC)

    mbr = bytearray(512)
    mbr[446 + 4] = 0xEF
    struct.pack_into('<II', mbr, 446 + 8, base, esp_sectors)
    mbr[510] = 0x55
    mbr[511] = 0xAA
    full[0:512] = mbr

    bpb = bytearray(512)
    bpb[0:3] = bytes([0xEB, 0x58, 0x90])
    bpb[3:11] = b'BLOODOS '
    struct.pack_into('<HBHB', bpb, 11, SEC, 1, rsvd, 2)
    bpb[21] = 0xF8
    struct.pack_into('<HH', bpb, 24, 63, 255)
    struct.pack_into('<I', bpb, 28, base)
    struct.pack_into('<I', bpb, 32, esp_sectors)
    struct.pack_into('<I', bpb, 36, fsec)
    struct.pack_into('<I', bpb, 44, 2)
    struct.pack_into('<H', bpb, 48, 1)
    struct.pack_into('<H', bpb, 50, 6)
    bpb[64] = 0x80
    bpb[66] = 0x29
    struct.pack_into('<I', bpb, 67, 0x12345678)
    bpb[71:82] = b'BLOODOS    '
    bpb[82:90] = b'FAT32   '
    bpb[510] = 0x55
    bpb[511] = 0xAA
    img[0:512] = bpb
    img[6 * SEC:7 * SEC] = bpb

    fsi = bytearray(512)
    struct.pack_into('<I', fsi, 0, 0x41615252)
    struct.pack_into('<I', fsi, 484, 0x61417272)
    struct.pack_into('<I', fsi, 488, 0xFFFFFFFF)
    struct.pack_into('<I', fsi, 492, 0xFFFFFFFF)
    fsi[510] = 0x55
    fsi[511] = 0xAA
    img[1 * SEC:2 * SEC] = fsi

    fat = bytearray(fsec * SEC)
    struct.pack_into('<I', fat, 0, 0x0FFFFFF8)
    struct.pack_into('<I', fat, 4, 0x0FFFFFFF)

    nextc = [3]

    def alloc(data):
        start = nextc[0]
        n = max(1, (len(data) + SEC - 1) // SEC)
        for i in range(n):
            c = start + i
            struct.pack_into('<I', fat, c * 4, c + 1 if i < n - 1 else 0x0FFFFFFF)
            chunk = data[i * SEC:(i + 1) * SEC]
            off = (dstart + (c - 2)) * SEC
            img[off:off + len(chunk)] = chunk
        nextc[0] += n
        return start

    def name83(n):
        base_n, _, ext = n.partition('.')
        return (base_n.upper().ljust(8)[:8] + ext.upper().ljust(3)[:3]).encode()

    def dirent(name, attr, cl, size):
        e = bytearray(32)
        e[0:11] = name83(name)
        e[11] = attr
        struct.pack_into('<H', e, 20, (cl >> 16) & 0xFFFF)
        struct.pack_into('<H', e, 26, cl & 0xFFFF)
        struct.pack_into('<I', e, 28, size)
        return bytes(e)

    tree = {}
    for parts, data in files:
        node = tree
        for p in parts[:-1]:
            node = node.setdefault(p, {})
        node[parts[-1]] = data

    def write_dir(node, force=None):
        entries = bytearray()
        for nm, val in node.items():
            if isinstance(val, dict):
                cl = write_dir(val)
                entries += dirent(nm, 0x10, cl, 0)
            else:
                cl = alloc(val)
                entries += dirent(nm, 0x20, cl, len(val))
        data = bytes(entries)
        if force is not None:
            struct.pack_into('<I', fat, force * 4, 0x0FFFFFFF)
            off = (dstart + (force - 2)) * SEC
            img[off:off + len(data)] = data
            return force
        return alloc(data)

    write_dir(tree, force=2)

    img[rsvd * SEC:(rsvd + fsec) * SEC] = fat
    img[(rsvd + fsec) * SEC:(rsvd + 2 * fsec) * SEC] = fat
    full[base * SEC:] = img
    open(path, 'wb').write(full)
    print("wrote", path, "clusters used up to", nextc[0] - 1)

if __name__ == "__main__":
    out = sys.argv[1]
    size_mb = 70
    specs = sys.argv[2:]
    if specs and specs[0].isdigit():
        size_mb = int(specs[0])
        specs = specs[1:]
    files = []
    for spec in specs:
        p, src = spec.split('=', 1)
        files.append((p.strip('\\').split('\\'), open(src, 'rb').read()))
    build_esp(out, files, size_mb)
