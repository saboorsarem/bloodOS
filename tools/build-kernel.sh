#!/usr/bin/env bash
# Build the bloodOS kernel image:
#   1. Blood kernel -> x86-64 ELF static library (Blood 0.0.29)
#   2. boot/boot.S + boot/shim.c -> freestanding objects (clang)
#   3. link with boot/linker.ld -> build/kernel/kernel.elf (multiboot)
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build/kernel"
mkdir -p "$BUILD"

# Windows-hosted toolchains want drive-letter paths; POSIX hosts pass through.
wpath() {
  if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s' "$1"; fi
}

BLOOD="${BLOOD:-blood}"
CC="${CC:-clang}"
LD="${LD:-ld.lld}"

echo "[1/4] building userland ELF images"
mkdir -p "$BUILD/user"
"$CC" --target=x86_64-unknown-none -ffreestanding -fno-pic -fno-pie -nostdlib \
  -c "$(wpath "$ROOT/user/init.S")" -o "$(wpath "$BUILD/user/init.o")"
"$LD" -T "$(wpath "$ROOT/user/user.ld")" -nostdlib -static \
  -o "$(wpath "$BUILD/user/init.elf")" "$(wpath "$BUILD/user/init.o")"
{
  echo "/* generated from build/kernel/user/init.elf by tools/build-kernel.sh; do not edit */"
  echo "static const unsigned char initrd_init_elf[] = {"
  od -An -v -tu1 "$BUILD/user/init.elf" | awk '{for (i = 1; i <= NF; i++) printf "%s,", $i; print ""}'
  echo "};"
  echo "static const unsigned long initrd_init_elf_len = $(wc -c < "$BUILD/user/init.elf");"
} > "$BUILD/initrd.h"

echo "[2/4] building Blood kernel static library"
(
  cd "$ROOT/kernel"
  "$BLOOD" --no-color build kernel.entry --emit staticlib \
    --target x86_64-unknown-linux-gnu --release -o "$(wpath "$BUILD/kernel.a")"
)

echo "[3/4] compiling boot stub and freestanding shim"
CFLAGS=(--target=x86_64-unknown-none-elf -ffreestanding -fno-pic -fno-pie
        -fno-stack-protector -mno-red-zone -mgeneral-regs-only -O2 -Wall -Wextra)
"$CC" "${CFLAGS[@]}" -c "$(wpath "$ROOT/boot/boot.S")" -o "$(wpath "$BUILD/boot.o")"
"$CC" "${CFLAGS[@]}" -c "$(wpath "$ROOT/boot/ap_trampoline.S")" -o "$(wpath "$BUILD/ap_trampoline.o")"
"$CC" "${CFLAGS[@]}" -I "$(wpath "$BUILD")" -c "$(wpath "$ROOT/boot/shim.c")" -o "$(wpath "$BUILD/shim.o")"

echo "[4/4] linking kernel.elf"
"$LD" -T "$(wpath "$ROOT/boot/linker.ld")" -nostdlib -static \
  -o "$(wpath "$BUILD/kernel.elf")" "$(wpath "$BUILD/boot.o")" "$(wpath "$BUILD/ap_trampoline.o")" "$(wpath "$BUILD/shim.o")" "$(wpath "$BUILD/kernel.a")"

ls -lh "$BUILD/kernel.elf"
