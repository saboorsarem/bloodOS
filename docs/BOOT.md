# BOOT — how the bloodOS kernel boots

This is the Phase 2 boot path. It is real: the kernel image builds from Blood 0.0.28
sources plus a minimal assembly/C boundary, boots under QEMU x86-64, and prints
`Hello from bloodOS!` on the serial console before exiting through the QEMU debug-exit
device. Nothing in this document is a simulation unless it says so.

## What is real today

- `boot/boot.S` — multiboot header and a 32-bit to 64-bit long-mode trampoline. It
  zeroes `.bss`, builds a 1 GiB identity map with 2 MiB pages, enables PAE, SSE,
  OSXSAVE/AVX state, sets up the GDT and a TLS thread pointer, then calls the Blood
  entry.
- `kernel/` — a Blood package (`bloodos.kernel`) whose `@export("bloodos_entry")`
  function is the kernel entry. It calls the console boundary and exits QEMU.
- `boot/shim.c` — a freestanding boundary file: COM1 serial, QEMU exit, and the minimal
  C library surface the Blood runtime links against. It contains no kernel policy.
- `boot/linker.ld` — loads the ELF at 1 MiB (multiboot convention) and lays out
  `.boot`, `.text`, `.rodata`, `.data`, `.bss`.
- `tools/build-kernel.sh` — builds the Blood static library, compiles the boot files
  and links `build/kernel/kernel.elf`.
- `scripts/run-qemu.sh` — boots the image in QEMU and fails unless the serial log
  contains `Hello from bloodOS!` and the kernel exits via the debug-exit device.
- `.github/workflows/kernel.yml` — runs the build and the QEMU boot test on every push.

## Boot sequence

```
GRUB2 (multiboot loader, from bloodos.iso)
   │  loads kernel.elf at 0x100000, 32-bit protected mode
   ▼
boot/boot.S : _start (32-bit)
   │  zero .bss · 2 MiB page tables identity-map 0..1 GiB
   │  CR4: PAE + OSFXSR + OSXMMEXCPT + OSXSAVE · XCR0 = x87|SSE|AVX
   │  CR0: PG|PE · EFER.LME · GDT · ljmp 0x08:long_mode_start
   ▼
boot/boot.S : long_mode_start (64-bit)
   │  stack · TLS block + FS base (MSR 0xC0000100)
   │  call bloodos_boot_init(multiboot_info, magic)   [shim: serial init]
   │  call bloodos_entry()                            [Blood kernel]
   ▼
kernel/src/kernel.blood : entry()
   │  Console.puts("Hello from bloodOS!")
   │  Console.exit(0x10)  → QEMU debug-exit
```

## Why there is assembly and C at all

Blood 0.0.28 compiles for host targets (Linux, macOS, Windows, wasm32) and has no
freestanding target, no inline assembly, no custom entry point and no way to control
the linker layout from Blood. The kernel therefore uses the smallest possible
hardware boundary outside Blood:

- **Assembly (`boot/boot.S`)**: multiboot header, page tables, long-mode transition,
  GDT, TLS base.
- **C (`boot/shim.c`)**: serial port access, debug-exit, and the C library symbols the
  Blood runtime expects at link time (`memcpy`, `malloc`, `write`, …).

Everything else — the kernel entry and the console calls it makes — is Blood.

The Blood runtime expects a TLS thread pointer: it reads `%fs:0` and uses negative
offsets for thread-local state. The boot stub sets `FS_BASE` to a static TLS block
before the first Blood call. Blood 0.0.28 also emits AVX/BMI instructions, so the boot
stub enables OSXSAVE and sets XCR0 to x87+SSE+AVX, and QEMU is run with `-cpu max`.

## What a Blood kernel needs that 0.0.28 does not provide

- A freestanding target (no libc, no runtime prologue).
- A custom entry point + linker layout from Blood itself.
- Inline assembly/intrinsics for `lgdt`, `lidt`, `iretq`, `syscall`, `in`/`out`, `hlt`.
- A no-allocation runtime mode or explicit allocator hooks.
- A documented way to run without the host runtime's TLS/arena setup.

Until those exist, the kernel boots through this boundary. The boundary is intentionally
small and every symbol in it is listed above; no GPL or third-party OS code is used.

## Build and boot locally

Requirements: Blood 0.0.28, clang/lld (LLVM), QEMU (`qemu-system-x86_64`), and for the ISO: `grub-mkrescue` (package `grub-pc-bin` + `xorriso`).

```bash
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

The boot test drives the serial shell over stdin (`help`, `status`, `ps`, `ls`, `echo hi`, `halt`) and requires the kernel to exit via the QEMU debug-exit device.

Expected output:

```
[boot] long mode, serial online
Hello from bloodOS!
ok - bloodOS kernel booted in QEMU and printed the banner
```

## What is NOT real yet

- The IDT holds only the timer vector (32); there is no general exception/interrupt handling and no preemptive scheduler. A PIT timer at ~100 Hz increments a tick counter exposed in the shell's `status`.
- No isolated address spaces or privilege separation: kernel code runs in ring 0 with
  identity-mapped pages.
- No process model, filesystem, block device or shell in the kernel yet (those remain
  userspace/simulation work from Phase 1; moving them into the kernel is the next step).
- No SMP.
