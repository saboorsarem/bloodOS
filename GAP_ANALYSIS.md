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

## Phase 2 — isolated ring-3 processes, preemption and syscalls through a boundary

A real x86-64 kernel boots in QEMU, runs a Blood serial shell, schedules kernel threads
and ring-3 processes preemptively on the PIT timer, serves an in-memory VFS, panics
through IDT exception handlers, and runs isolated ring-3 processes in per-process page
tables with `int 0x80` syscalls (`write`, `exit`, `ticks`, `read`, `open`,
`close`) and per-process capability masks. A faulting user process is killed, its
slot marked exited, and the shell keeps running.

Delivered this pass (all in the documented boundary):

- **Per-process address spaces.** `boot/shim.c` builds a PML4 + PDPT + user PD per
  process from a static pool. The kernel's 1 GiB identity map is mapped supervisor-only
  at every level (`PDPT[0]` → shared kernel PD, U/S=0); the user's code/data/stack is
  one 2 MiB physical region (from a static 16 MiB pool, one region per slot) mapped at
  user VA `0x40000000` with U/S=1. The user "peek" demo reading `0x100000` takes a
  `#PF` (`cr2=0x100000`), proving kernel memory is unreachable from ring 3. `sched_pick`
  loads the process CR3 on every switch.
- **Preemptive ring-3.** Ring 3 runs with `IF=1` and is a normal scheduler slot; each
  user slot has its own 16 KiB kernel stack installed in `TSS.rsp0` on switch-in, so
  timer interrupts and `int 0x80` land on the process's own kernel stack. Two spinning
  ring-3 programs are both preempted and both accumulate timer ticks in `ps`.
- **Capability/quota model (basic).** Each slot carries a capability bitmask
  (`console=1`, `vfs=2`, `ticks=4`) checked per syscall; the "nocap" process is
  denied `open()` while the "file" process (caps 7) succeeds. Fixed quotas: 2 MiB user
  region per process, 8 process slots, 8 FDs per process, a 64-page page-table pool.
- **Syscalls.** `1 write(fd, buf, len)`, `2 exit(code)`, `3 ticks()`,
  `4 read(fd, buf, len)` (fd 0 = console, nonblocking; file FDs via open),
  `5 open(path, path_len, flags)`, `6 close(fd)`. The dispatcher rejects any call
  whose saved CS is not CPL3 and validates user pointers against the process's own
  user region.
- **Exception recovery.** A ring-3 exception prints `USERFAULT: ring-3 process killed`
  with vector, error, RIP and CR2 (for #PF), marks the slot exited with status 139 and
  switches away. Kernel faults still panic and halt.

What is still BLOCKED and what Blood would need:

| Need | Status | What remains blocked |
|---|---|---|
| Freestanding target (no libc, no runtime) | Missing — worked around with boundary | every kernel without the shim |
| Inline assembly / privileged intrinsics | Missing — IDT/PIC/PIT, TSS, CR3 switching, stubs, context switch all in the boundary | user-mode/scheduler code written wholly in Blood |
| No-allocation runtime mode | Missing — fixed pools instead | kernel objects must come from static pools; runtime allocator still unusable in-kernel |
| `syscall`/`sysret` fast path | Blocked/not done — `int 0x80` (DPL3 interrupt gate) stays; `sysret` needs STAR/LSTAR MSR setup and a safe user/kernel GS swap | the fast syscall path |
| `fork` / `exec` | Blocked — needs cloning a user region + page tables + kernel stack, and an ELF/program loader | multiprocess pipelines, executing files from the VFS |
| Kernel VFS ↔ user FDs | Disconnected — `open` serves a small static kernel read-only file table (`motd`, `info`); the Blood VFS lives in the shell | user programs reading/writing the VFS |
| Per-process quotas / memory accounting | Partial — fixed slot/region/FD caps, no byte accounting or reclamation; killed slots leak page-table pages until the pool is exhausted | resource accounting and reclamation |
| Protected kernel from user | Done (supervisor-only mappings, CR3 per process) | — |
| User-mode preemption | Done (`IF=1`, timer-driven slot switching) | — |
| SMP / AP bring-up | Missing — single CPU only | additional cores |
| Persistent filesystem / block driver | Missing — VFS is volatile memory; kernel files are compiled in | storage stack |

**Next:** `fork`/`exec` and VFS-backed FDs would need a program loader and a way to
expose the Blood VFS to user processes through the boundary; both stay blocked on
Blood-side memory/paging support or grow the boundary further.
