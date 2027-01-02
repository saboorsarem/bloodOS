#!/usr/bin/env bash
# Build the in-tree UEFI loader: boot/efi/loader.c -> build/efi/BOOTX64.EFI
# (PE32+ EFI application, linked with the COFF driver so only clang + lld are
# needed).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$ROOT/build/efi"
CC="${CC:-clang}"

wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

mkdir -p "$OUT"
"$CC" --target=x86_64-unknown-windows -ffreestanding -fno-stack-protector \
  -mno-red-zone -fshort-wchar -O2 -fuse-ld=lld -nostdlib \
  -Wl,/subsystem:efi_application -Wl,/entry:efi_main -Wl,/nodefaultlib \
  -o "$(wpath "$OUT/BOOTX64.EFI")" \
  "$(wpath "$ROOT/boot/efi/loader.c")" "$(wpath "$ROOT/boot/efi/jump.S")"
ls -l "$OUT/BOOTX64.EFI"
