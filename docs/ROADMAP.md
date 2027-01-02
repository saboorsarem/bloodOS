# Roadmap

Four phases, each with an exit criterion that can be checked rather than claimed. A phase is only "done" when its criterion is demonstrated by code in this repository, a test that runs in CI, and a line in `CHANGELOG.md`.

The order is not negotiable: each phase depends on Blood gaining the capabilities listed in [../GAP_ANALYSIS.md](../GAP_ANALYSIS.md). Where a phase cannot start, that is stated as **blocked** with the reason.

---

## Phase 0 — Userspace utilities and library layer

**Goal:** a pure-Blood tool set that runs as a normal process, plus the library modules a kernel runtime will reuse.

**State:** shipped in v0.1.0.

Delivered:

- `paths`, `args`, `envx`, `fileops`, `procinfo`, `version` modules with VM tests.
- `bloodos` CLI with `version`, `info`, `env`, `path`, `stat`, `ls`, `cat`, `wc`, `help`.
- Global flags `-h/--help`, `-V/--version`, `-o/--output <file>`.
- Honest self-reporting: `info` prints `kernel none` and the stage summary.
- Linux CI: check, lint, 13 VM tests, native build, integration suite.
- Docs: architecture, roadmap, syscall coverage, gap analysis, known bugs.

**Exit criterion:** `blood check`, `blood lint src/`, `blood test --engine vm --all-reaching` and `bash tests/integration.sh ./bloodos` all pass on a clean checkout. **Demonstrated** — see `.github/workflows/linux.yml`.

---

## Phase 1 — Userspace core and kernel-adjacent prototypes (in progress)

**Goal:** the pure-Blood userspace core an OS runtime would sit on, plus userspace
prototypes of kernel-shaped pieces — everything that can honestly be built while the
toolchain cannot emit a freestanding kernel.

**State:** in progress (unreleased). The userspace core and simulations below ship on
`main` behind the `phase-1-dev` stage label; the real kernel boot part remains blocked.

### 1A. Delivered — userspace core, VM-tested (unreleased)

- `bloodos.vfs` — in-memory VFS abstraction: normalized paths, `mkdir`, `write`, `read`,
  `remove`, `children`, `exists`, `is_dir`, counts, snapshot.
- `bloodos.proctable` — process table: `spawn`, `get`, `set_state`, `exit`, `reap`,
  `alive`, `children`, `all`, `state_name`.
- `bloodos.sysinfo` — host/config layer: os, cwd, home, shell, tmpdir, env count,
  PATH entry count, unix time.
- `bloodos.shell` — script lines, pipeline split, quote-aware tokenizer, grep filter,
  plus a CLI `shell` / `-c` mode with pipe composition (`env | grep PATH | count`).
- CLI commands: `sysinfo`, `vfs demo`, `proc demo`, `alloc-sim`, `sched-sim`,
  `syscall-sim`, `ring-sim`, `shell`, `grep`, `count`.

### 1B. Delivered — kernel-adjacent prototypes, userspace only (unreleased)

- `bloodos.allocs` — first-fit allocator with split/free/coalesce and consistency
  checks (prototype of the early physical page allocator).
- `bloodos.ringbuf` — fixed-capacity byte ring with overwrite semantics (prototype of
  a console/log ring).
- `bloodos.schedsim` — round-robin scheduler with quantum and completion ticks
  (prototype of the scheduling policy).
- `bloodos.syscallsim` — syscall dispatch table simulation keyed by Linux x86-64
  numbers with errno-shaped results (prototype of the Phase 3 entry table).

All four are pure userspace functions over ordinary memory. They do not run
privileged code, own memory or switch context; they validate data structures and
interfaces before the hardware layer exists.

### 1C. Blocked — real kernel boot (not started)

What is needed before any boot code can be written:

| Need | Why | Status in Blood 0.0.30 |
|---|---|---|
| A freestanding target | the output cannot link libc or start a runtime at boot | BLOCKED — targets are Linux, macOS, Windows, wasm32 only |
| Inline assembly | boot entry stubs, `lgdt`, `lidt`, register saves | BLOCKED — no `asm` construct |
| Raw `syscall`/`int` instruction emission | syscall entry | BLOCKED — follows from the missing assembly support |
| Fixed-address linking and custom entry point | `0x7C00` or an ELF entry with no `main` | BLOCKED — no `no_std`, no linker script control |
| A no-allocation mode | the kernel heap comes later, the early boot path must not allocate | BLOCKED — the Blood runtime allocates |
| Unsafe/volatile raw memory access | page tables, MMIO registers, descriptor tables | BLOCKED — no `unsafe`, no pointer/volatile primitives |

What the boot milestone will contain once those exist:

1. **Boot path** — one entry function, a stack, a serial writer, a `halt` loop. Nothing else.
2. **Memory** — a physical page allocator over the boot memory map; a simple bump allocator for early state.
3. **Console** — a text writer that Phase 0's formatting helpers can drive.
4. **Panic path** — print the message over the console and stop, no recovery claimed.

**Exit criteria:**
- Phase 1A/1B (userspace): `blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`
  and `bash tests/integration.sh ./bloodos` all pass on a clean checkout with the new
  modules and commands. **Met on `main` (unreleased).**
- Phase 1C (kernel boot): a built image boots under QEMU to the point where the console
  prints `bloodOS phase-1` and halts, with no C or assembler in the repository. **Not met — blocked.**

---

## Phase 2 — Drivers and subsystems

**Goal:** a machine with interrupts, a clock, a keyboard and — for the first time — a filesystem.

Planned subsystems and their order (each depends on the previous one):

1. **Interrupts** — IDT, exception handlers, a fault that prints its vector.
2. **Timer** — the tick that makes scheduling possible; feeds Phase 0's `Clock` service on this side of the ABI.
3. **Keyboard / serial input** — the first input device; backs `Stdio`.
4. **Heap** — a real allocator over the page layer from Phase 1.
5. **VirFS** — in-memory files first, then a read-only filesystem image; backs `Fs`.

Each subsystem lands with a documented interface so the Phase 0 modules can be pointed at it without edits — that is the whole reason Phase 0 exists in this shape.

**Exit criterion:** a kernel that boots, handles a timer tick, reads a keystroke and lists files from an in-memory filesystem. **Not met — blocked on Phase 1.**

---

## Phase 3 — Linux ABI compatibility

**Goal:** run unmodified Linux userspace binaries by implementing the Linux syscall ABI (x86-64 `syscall` numbers and calling convention) on top of Phase 2.

Planned:

- A syscall dispatch table keyed by Linux syscall number.
- A user-mode process model: address space per process, ELF loader, minimal `argv`/`envp` handoff.
- The core call set first: `read`, `write`, `open`/`openat`, `close`, `stat`, `mmap`, `brk`, `exit`, `getpid`, `clock_gettime`.
- A compatibility test suite: small static Linux binaries whose output can be checked.

**Exit criterion:** a statically linked Linux binary run to completion on bloodOS with verified output. **Not met — blocked on Phase 2 and on the toolchain gaps above.**

This phase is a compatibility target, not a goal in itself: implementing a syscall table is how the project proves the kernel works, and where the Linux kernel is used as a reference, it is read for interface shape only — no GPL source is copied into this repository.

---

## Out of scope for every phase

- Graphics stacks, networking stacks and package management before Phase 3 is met.
- Any claim of "operating system" in the bootable sense until Phase 1's exit criterion is demonstrated.
- C, Rust, TypeScript, Node or FFI in the source tree. The project is pure Blood; if Blood cannot express something, it is recorded as a gap.


---

## Phase 2 — status update (multiprocessing kernel image)

**Delivered on `main` (unreleased):**
- A real x86-64 kernel image that boots in QEMU via a GRUB multiboot ISO:
  `boot/boot.S` (long-mode trampoline, exception/timer stubs, context switch),
  `boot/shim.c` (serial, IDT/PIC/PIT, panic printer, thread table, runtime
  boundary), `kernel/src/kernel.blood` (Blood kernel entry, shell, VFS).
- PIT timer at 100 Hz on IDT vector 32, driving a preemptive round-robin scheduler
  (`bloodos_context_switch`) over kernel threads with per-thread tick and work
  counters.
- IDT vectors 0-31 installed: on any CPU exception the kernel prints the vector,
  its name, the error code, RIP (and CR2 for #PF) and halts; the shell's `panic`
  command triggers #UD as the test path.
- Isolated, preemptible ring-3 processes: per-process page tables (kernel mapped
  supervisor-only, one 2 MiB user region per process at VA 0x40000000), CR3 and
  `TSS.rsp0` switched per slot, `IF=1` user processes preempted by the PIT timer, and
  a per-process capability mask (console, vfs, ticks).
- Syscalls via `int 0x80` and `syscall`/`sysret`: `write`, `exit`, `ticks`, `read`,
  `open`, `close`, `fork`, `exec`, `yield` with per-process FDs; user faults kill the
  process slot and the shell keeps running.
- `fork` cloning a process address space, `exec` replacing the image with a built-in
  program blob, user `open()` backed by files published from the Blood VFS, and
  page-table reclamation on exit (`churn N` test).
- ELF64 program loader for `exec` (`user/init.S` built at build time and embedded as
  `init.elf`) with argv/env, `wait(pid, &status)` + parent tracking, and a user FD
  surface: `open` (O_CREAT), `write`, `read`, `close`, `readdir`, `unlink` over
  the hosted VFS table.
- Per-CPU GS state (`cpu_local` + `swapgs` on every user↔kernel transition) for the
  `syscall`/`sysret` path.
- Copy-on-write `fork` over 4 KiB page tables with a refcounted page pool and a
  resumable `#PF` handler (`run 13`), plus bidirectional VFS/FD sync (hosted table
  read/dir bridge to the Blood shell) and spinlocks guarding the shared allocators.
- Shell commands: `help`, `status`, `ticks`, `ps`, `spawn`, `kill N`, `cpus`,
  `ls`, `vfs mkdir|write|read|list`, `run N`, `churn N`, `echo`, `panic`, `halt`.
- Kernel-resident process table (6 thread slots) and an in-memory VFS (8 entries,
  16-byte paths, 24-byte data), both fixed-size arrays with no heap allocation.
- CI job `Kernel x86-64 (check, lint, build, QEMU boot)` builds, lints, builds the
  ISO, boots it in QEMU and drives the scripted session: ticks, two spawned workers
  making counter progress, VFS round-trip, `kill`, then `panic`; requires exit
  code 35.

**Not yet delivered (still BLOCKED / static):**
- Dynamic ELF (PT_INTERP, relocations, ASLR); directory/persistent filesystem model.
- Per-process address spaces, capability/quota enforcement.
- Per-CPU load balancing and migration (a user slot can already be handed to an AP
  with `runap N` and ready slots are rebalanced, but migrating a *running* slot is
  blocked: it needs a stop-the-slot IPI whose handler saves the register frame, releases
  the per-CPU stack and resumes on the target CPU), per-process byte quotas,
  kernel-fault recovery (BLOCKED: needs a fixup table and a setjmp-style frame).
- BOFS filesystem exists (`fs ls|read|mount`, in-place `fs write` of existing files);
  file creation, a block allocator and NVMe are still missing.
- In-kernel heap backed by real page frames (a 512-byte Blood bump arena exists and
  self-tests, but kernel tables still live in fixed pools).
- Persistent filesystem and block driver (NVMe/ATA): NVMe read/write (MSI-X completions, active
  namespace list) and a partitioned BOFS image now work (`tools/make-bofs-disk.sh`,
  `scripts/run-nvme-test.sh`); the linear framebuffer console and the PS/2 keyboard (with shift
  and extended keys) are in place.
- USB HID keyboards over xHCI work and are polled, with PORTSC hot-plug (a re-plugged keyboard
  comes back without a reboot) and one level of USB hub traversal
  (`scripts/run-usb-kbd-test.sh`, `scripts/run-usb-hotplug-test.sh`, `scripts/run-usb-hub-test.sh`).
- Framebuffer graphics primitives: a 1024×768×32 back buffer with `fb_rect`, Bresenham
  `fb_line`, scaled text and `fb_flip` (`scripts/run-kbd-test.sh`); no GPU acceleration.
- Networking: e1000 with interrupt-driven receive (the PCI IRQ drains the RX ring into a
  software queue), an ARP cache, IPv4, UDP, a DHCP client (`net dhcp`, `net udp`), ICMP echo
  (`net ping`), a four-slot TCP socket table with a client (`net tcp`), several sockets at once
  (`net multi`), a listener (`net listen`), a listen backlog (`net backlog`), out-of-order
  reassembly and ICMP error handling — `scripts/run-net-test.sh`, `scripts/run-tcp-test.sh`,
  `scripts/run-tcp-listen-test.sh`, `scripts/run-tcp-multi-test.sh` and
  `scripts/run-tcp-backlog-test.sh`. TX completion is still polled.
- In-tree UEFI loader: `boot/efi/loader.c` + `boot/efi/jump.S` build into `\EFI\BOOT\BOOTX64.EFI`,
  read `\EFI\BOOT\KERNEL.ELF` from the same ESP, copy its `PT_LOAD` segments to their linked
  physical addresses, hand it a multiboot block and drop to 32-bit protected mode to enter the
  kernel entry point; `scripts/boot-efi-loader-test.sh` boots it under OVMF and requires the
  kernel's `Hello from bloodOS!` banner. The multiboot block carries no memory map or RSDP yet,
  so that path reports no MADT.
- In-kernel installer: `install list`, `install bofs <0|1>` and `install esp <0|1>` (a FAT32
  writer that lays down `/EFI/BOOT/grub.cfg`, `/boot/grub/grub.cfg` and `/install.txt`). The
  GRUB stages themselves are still installed by `tools/install-disk.sh`; see GAP_ANALYSIS.md.

**Exit criterion:** a booted kernel whose shell reports real timer ticks and switches
between two runnable kernel tasks. **Met for kernel threads (preemptive round-robin);
user-mode processes remain blocked on Blood inline assembly/freestanding support.**
