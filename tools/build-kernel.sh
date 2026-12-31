#!/usr/bin/env bash
# Build the bloodOS kernel image:
#   1. Blood kernel -> x86-64 ELF static library (Blood 0.0.28)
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

echo "[1/3] building Blood kernel static library"
(
  cd "$ROOT/kernel"
  "$BLOOD" --no-color build kernel.entry --emit staticlib \
    --target x86_64-unknown-linux-gnu --release -o "$(wpath "$BUILD/kernel.a")"
)

echo "[2/3] compiling boot stub and freestanding shim"
CFLAGS=(--target=x86_64-unknown-none-elf -ffreestanding -fno-pic -fno-pie
        -fno-stack-protector -mno-red-zone -mgeneral-regs-only -O2 -Wall -Wextra)
"$CC" "${CFLAGS[@]}" -c "$(wpath "$ROOT/boot/boot.S")" -o "$(wpath "$BUILD/boot.o")"
"$CC" "${CFLAGS[@]}" -c "$(wpath "$ROOT/boot/shim.c")" -o "$(wpath "$BUILD/shim.o")"

echo "[3/3] linking kernel.elf"
"$LD" -T "$(wpath "$ROOT/boot/linker.ld")" -nostdlib -static \
  -o "$(wpath "$BUILD/kernel.elf")" "$(wpath "$BUILD/boot.o")" "$(wpath "$BUILD/shim.o")" "$(wpath "$BUILD/kernel.a")"

ls -lh "$BUILD/kernel.elf"
