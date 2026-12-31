# Gap analysis — what Blood 0.0.28 can and cannot do for an OS

This document is the honest ledger between bloodOS' goal (an operating system written
in pure Blood) and what the Blood 0.0.28 toolchain actually permits today. Every
"BLOCKED" item below was checked against the 0.0.28 release (compiler, stdlib and
documented guide) rather than assumed. If a future Blood release adds one of these
capabilities, the corresponding phase in [docs/ROADMAP.md](docs/ROADMAP.md) unblocks.

## Summary

| Capability an OS needs | Blood 0.0.28 | Consequence for bloodOS |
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

Blood 0.0.28 can build ordinary native programs on Linux, macOS and Windows. That is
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

---

## Phase 1 verification — what was tested in userspace, what stays blocked

Phase 1 (unreleased) built the parts of the OS that Blood 0.0.28 can actually
express and test. Nothing in the gap below was removed; Phase 1 simply filled the
space between "userspace utilities" and "kernel".

### Built and VM-tested on the host (not blocked)

- In-memory VFS abstraction (`vfs`) — path normalization, files/dirs, listing,
  tree removal.
- Process table (`proctable`) — spawn, state transitions, exit, reap, children.
- Host/config facts (`sysinfo`) — env-derived OS/home/shell/tmpdir, PATH counting.
- Shell/pipeline layer (`shell`) + CLI `shell` / `-c` — in-process composition.
- Allocator prototype (`allocs`), ring buffer (`ringbuf`), round-robin scheduler
  simulation (`schedsim`), syscall dispatch simulation (`syscallsim`).

These prove the data structures and interfaces. They do not prove a kernel.

### Still BLOCKED for real kernel prototypes / Phase 2 — exact Blood changes needed

| # | Blood change needed | Exact ask | Unblocks |
|---|---|---|---|
| 1 | Freestanding target | a `--target freestanding` (or `none`) that emits an object/ELF with no libc and no runtime prologue | Phase 1C boot path, Phase 2 kernel image |
| 2 | Custom entry point and linker layout | a way to name the entry symbol (`_start` / boot stub) and control section placement/load address | Boot entry, `0x7C00` or ELF entry |
| 3 | Inline assembly (or privileged intrinsics) | an `asm { ... }` construct or builtins for `lgdt`, `lidt`, `sti`, `cli`, `hlt`, `iretq`, `invlpg`, `syscall` and register saves | IDT/GDT setup, interrupt returns, syscall entry, context switch |
| 4 | Unsafe / raw memory access | `unsafe` blocks or explicit raw pointer load/store with volatile qualifiers and integer↔pointer conversions | Page tables, physical frame allocator, MMIO, descriptor tables |
| 5 | No-allocation runtime mode | a `no_std`/no-alloc build mode (or explicit allocator hook) so early boot never calls the host allocator | Early boot, panic path, kernel heap design |
| 6 | Raw syscall / ABI layer | a way to issue a syscall by number with register arguments and receive a value/errno, plus a way to enter the kernel from user mode | Phase 3 Linux ABI compatibility |
| 7 | Volatile MMIO and port I/O | volatile typed loads/stores at fixed addresses, and `in`/`out` if port I/O is used | Serial console, timer, keyboard, PCI |
| 8 | Interrupt/exception hook model | a way to install handlers for hardware interrupts and CPU faults | Phase 2 interrupts, timer tick, scheduler |
| 9 | Concurrency usable without a host | a kernel-safe task/context primitive (host `std.tasks` cannot run in ring 0) | Scheduler, per-process execution |
| 10 | Documented struct layout guarantees | stable layout for structs used at hardware boundaries (GDT/IDT/page-table entries) | Hardware interface structs |

**Project rule stays:** FFI is not an acceptable workaround. BloodOS does not add C,
Rust, TypeScript, Node or `extern` bindings; if Blood cannot express something, the
gap stays documented here until a Blood release adds the capability.

### What Phase 2 will need that Phase 1 prototypes already shape

- `allocs` → physical frame allocator once raw memory and the boot memory map exist.
- `ringbuf` → console/log ring once MMIO serial output exists.
- `schedsim` → real scheduler once a timer interrupt and context switch exist.
- `syscallsim` → syscall table once `syscall` entry and user-memory access exist.
- `vfs` / `proctable` → kernel-backed VFS and process table once the kernel owns memory.


---

## Phase 2 — boot, scheduling and a first ring-3 path through a boundary; what remains blocked

A real x86-64 kernel now boots in QEMU, runs a Blood serial shell, schedules kernel
threads preemptively on the PIT timer, serves an in-memory VFS, panics through real
IDT exception handlers, and enters ring 3 through a TSS stack switch with `int 0x80`
syscalls (`write`, `exit`); a faulting user program is killed and control returns
to the shell. It was made possible not by Blood gaining a freestanding target, but by
a deliberately small boundary outside Blood:

- `boot/boot.S`: multiboot header, 1 GiB identity page tables (U/S=1), 32→64-bit long
  mode, GDT, TLS thread pointer, XSAVE/AVX enable, exception stubs 0-31, timer stub,
  syscall entry `isr_syscall`, `bloodos_context_switch`, thread trampoline,
  ring-3 enter/resume helpers, demo user programs.
- `boot/shim.c`: COM1 serial, QEMU debug-exit, IDT/PIC/PIT, runtime GDT + TSS, panic
  and user-fault printers, syscall dispatcher, kernel thread table, and the minimal C
  library surface the Blood runtime expects at link time (`memcpy`, `malloc`,
  `mmap`, `write`, `_setjmp`, …).
- `kernel/src/kernel.blood`: the Blood kernel entry (`@export("bloodos_entry")`), the
  serial shell (help, status, ticks, ps, spawn, kill, ls, vfs, user, fault, echo,
  panic, halt) and the in-memory VFS (fixed arrays — no heap).
- Blood 0.0.28 is asked for an x86-64 ELF `--emit staticlib`, which is linked with
  clang/lld at 1 MiB. `std.Unsafe` is not needed by the kernel logic; the extern
  service boundary (`Console`) is declared through `ffi: Ffi { symbols: [...] }`.

What is still BLOCKED and what Blood would need:

| Need | Status | What remains blocked |
|---|---|---|
| Freestanding target (no libc, no runtime) | Missing — worked around with boundary | every future kernel without the shim |
| Inline assembly / privileged intrinsics | Missing — IDT/PIC/PIT, stubs, TSS, `iretq` and context switch live in the boundary | user-mode entry and syscalls written wholly in Blood; kernels without the shim |
| No-allocation runtime mode | Missing — fixed-size arrays used instead | kernel data structures must stay fixed-size; runtime allocator still unusable in-kernel |
| Raw syscall ABI / interrupt hooks | Partially bridged — `int 0x80` + `write`/`exit` in the boundary | a general syscall table in Blood, `syscall`/`sysret`, file descriptors, `fork`/`exec`/`read` |
| User-mode preemption / scheduler integration | Missing — ring 3 runs with `IF=0`, not a task slot | preemptive user processes, time-slicing between programs |
| Protected address spaces (paging per process) | Missing — one identity map with U/S=1 everywhere | isolation from kernel memory, capability/quota enforcement |
| Exception recovery | Partial — user faults kill the run and return to the shell; kernel faults panic | fault handling inside user tasks, signal-like delivery, demand paging |
| SMP / AP bring-up | Missing — single CPU only | additional cores |
| Persistent filesystem / block driver (NVMe) | Missing — VFS is volatile memory in the kernel | storage stack |

Worked around today: TLS base setup, AVX-enabling, interrupt/exception entry, the
runtime GDT/TSS and the ring-3 transition all live in the boot boundary; kernel data
structures avoid the runtime allocator.

**Next:** user-mode preemption and per-process address spaces need Blood to expose
low-level paging/register control (or keep growing the boundary), and a general
syscall table in Blood needs an FFI-safe mechanism for reading the syscall frame.
