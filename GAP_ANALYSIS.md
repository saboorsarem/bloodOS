# Gap analysis — what Blood 0.0.26 can and cannot do for an OS

This document is the honest ledger between bloodOS' goal (an operating system written
in pure Blood) and what the Blood 0.0.26 toolchain actually permits today. Every
"BLOCKED" item below was checked against the 0.0.26 release (compiler, stdlib and
documented guide) rather than assumed. If a future Blood release adds one of these
capabilities, the corresponding phase in [docs/ROADMAP.md](docs/ROADMAP.md) unblocks.

## Summary

| Capability an OS needs | Blood 0.0.26 | Consequence for bloodOS |
|---|---|---|
| Freestanding / bare-metal target | **Missing** — targets are Linux, macOS, Windows and wasm32 only | Phase 1 cannot produce a bootable image |
| Inline assembly | **Missing** — no `asm` construct in the language | No boot stubs, no IDT/GDT loads, no `syscall`/`iret` emission |
| Custom entry point & linker-script control | **Missing** — the runtime owns `main` and links libc | Cannot place code at `0x7C00` or an ELF entry without a runtime |
| No-allocation (`no_std`) mode | **Missing** — the runtime allocates on startup | Early boot path cannot be allocation-free |
| Raw syscall ABI (issue `syscall` with raw registers) | **Missing** — every host call goes through typed `std.sys.*` services over libc | A bloodOS syscall table cannot be invoked from Blood code |
| `unsafe` / raw memory access | **Partially present but constrained** — no pointer arithmetic outside `@ptr` FFI slices | Cannot walk page tables, MMIO registers, or descriptor tables |
| FFI / `extern` declarations | **Prohibited by project rule** — bloodOS ships zero `extern` bindings | No C shims, no assembly glue, no borrowed libraries |
| Volatile memory access | **Missing** | Cannot talk to MMIO devices reliably |
| Fixed-width and unaligned load/store primitives (`u16`/`u32`/`u64` at an address) | **Missing** — values live in typed memory, not raw addresses | No GDT/IDT/page-table construction |
| Interrupt / exception handling hooks | **Missing** | No fault handlers, no timer interrupts |
| Port I/O (`in`/`out`) | **Missing** | No serial, PS/2, or PCI access without memory-mapped I/O |
| Threads / concurrency primitives usable in a kernel | **Present for hosts only** (`std.tasks`) | Phase 2 scheduler cannot be written on top of host threads |
| Explicit memory layout control (`repr(C)`-style structs) | **Partial** (`@derive(Copy)` exists; layout guarantees not documented for OS use) | Structs cannot yet be relied on for hardware-defined layouts |

## What Phase 0 uses, and why it is enough for now

Blood 0.0.26 can build ordinary native programs on Linux, macOS and Windows. That is
exactly the surface Phase 0 needs. The delivered modules (`paths`, `args`, `envx`,
`fileops`, `procinfo`, `version`, CLI `bloodos`) are written 100 % in Blood, use only
`std.sys.*`, `std.bytes`, `std.os`, `std.fs_ops`, and `std.fs_ops.walk_dir`, and make no
direct host calls. The phase is honest because it claims nothing beyond
"a userspace tool set written in Blood".

The modules were chosen so that later phases can point them at a bloodOS runtime
instead of the host: `fileops` behind a VFS, `envx`/`procinfo` behind kernel-provided
process state, `args` behind a future process bootstrap, `paths` unchanged.

## Gap detail — by OS layer

### 1. Boot and early init (Phase 1)

- **Missing:** freestanding target, inline asm, custom linker script, custom entry
  symbol, no-runtime linking.
- **Needed from Blood:** a `--target freestanding` (or `none`) that emits an object/ELF
  with no libc and no runtime prologue; an `asm { ... }` construct for a handful of
  instructions; a way to set the entry symbol and load address.
- **Alternative unblock:** a documented `@naked` / `@entry` function attribute that
  compiles to a raw symbol with no prologue — this removes most of the need for inline
  asm at boot.

### 2. Memory management (Phase 1–2)

- **Missing:** raw pointer load/store, volatile access, page-table walks, physical
  address access.
- **Needed from Blood:** a small `unsafe` model (or `@ptr` read/write with explicit
  alignment and volatile qualifiers) plus a way to express "integer to pointer" and
  "pointer to integer" conversions.
- **What bloodOS will do when available:** a physical frame allocator over the boot
  memory map and a bump allocator for early state, reusing Phase 0's size-formatting
  and byte helpers.

### 3. Interrupts, timer, devices (Phase 2)

- **Missing:** IDT/GDT construction, `iret`/`syscall`/`int` emission, port I/O,
  volatile MMIO.
- **Needed from Blood:** inline asm (or builtins) for descriptor-table loads, interrupt
  return, port I/O, and `hlt`/`cli`/`sti`; volatile raw memory access.
- **Unblocked without asm:** serial output over a pre-configured COM port via MMIO would
  still need volatile access.

### 4. Syscall ABI and Linux compatibility (Phase 3)

- **Missing:** the ability to issue a raw syscall and to write the kernel-side entry
  that receives one; an x86-64 `syscall` entry that saves registers.
- **Needed from Blood:** inline asm (or an intrinsic `syscall(nr, a1..a6)`) and a way
  to define the kernel entry stub with a custom calling convention.
- **Scope note:** even with those, Phase 3 is a multi-release effort. bloodOS commits
  only to the syscall families listed in [docs/SYSCALLS.md](docs/SYSCALLS.md) and marks
  the rest out of scope.

## What is explicitly NOT a gap (already available)

- Text, bytes, vectors, maps, slicing, options/results, error sets — all in `std`.
- Deterministic VM tests (`blood test --engine vm`) — used for every Phase 0 module.
- Soundness/style lints (`blood lint`) and ownership checking (`blood check`).
- Native compilation to Linux/macOS/Windows binaries.
- WASM compilation — not used by bloodOS today, noted as available.

## Rules bloodOS holds itself to

1. No claim of kernel or boot until a real image boots under QEMU in CI.
2. No C, Rust, TypeScript, Node, or FFI in the repository.
3. No copied Linux kernel code, no borrowed project names.
4. Every BLOCKED item here must be removed only when the toolchain actually provides
   the capability — verified by compiling a test in CI, not by documentation alone.

## Re-checking this document

When a new Blood release ships, rerun the Phase 1 probes referenced in
[docs/ROADMAP.md](docs/ROADMAP.md). If `asm`, freestanding targets, or volatile memory
land in the language, update the table above and move the matching phase from
"blocked" to "startable" in the same commit.
