# bloodOS

**A phased, pure-Blood operating-system project. Phase 3 boots a real x86-64 kernel image in QEMU — the Blood kernel prints `Hello from bloodOS!`, runs a preemptive round-robin scheduler over kernel threads and ring-3 processes, gives each process its own page tables with supervisor-only kernel mappings, serves an in-memory VFS from its serial shell, dispatches `int 0x80` and `syscall`/`sysret` syscalls (`write`, `exit`, `ticks`, `read`, `open`, `close`, `fork`, `exec`, `yield`) under a per-process capability mask, backs user `open()` with files published from the Blood VFS, reclaims page tables on exit, and kills faulting user processes instead of panicking — while the userspace CLI remains separate. There is no ELF loader, no persistent storage and no SMP yet.**

bloodOS is an attempt to build an operating system in [Blood](https://github.com/anomalyco/blood) 0.0.28 and nothing else: no C, no Rust, no TypeScript, no Node, no FFI. v0.1.0 is the Phase 0 release (userspace utilities, 13 VM tests, prepared from the Phase 0 commit `aa91d75`). Phases 2–3 (in progress) add a real bootable multiprocessing kernel image: `boot/` (multiboot trampoline + minimal hardware boundary), `kernel/` (Blood kernel: shell, scheduler policy, in-memory VFS) and `tools/` + `scripts/` (build, ISO, QEMU boot test). Phase 1 — unreleased and on `main` only — adds the layer an OS runtime would actually sit on — an in-memory VFS abstraction, a process table, host configuration facts, a shell/pipeline mode — plus userspace prototypes of kernel-shaped pieces (allocator, ring buffer, round-robin scheduler, syscall dispatch). It says out loud what the toolchain cannot do yet.

```
$ bloodos info
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.28
cwd           /home/you/projects
argv count    1
env entries   23
unix time     1798667541
kernel        none: Phase 1 runs as a normal process on the host OS
```

## Status

| | |
|---|---|
| Stage | **Phase 1 on `main` (unreleased, in progress)** — userspace core + prototype layer; **v0.1.0 is the Phase 0 release** (held for the public flip) |
| Runs as | a normal process on Linux (or any host Blood targets) |
| Kernel | **bootable x86-64 image** (`build/kernel/kernel.elf`, GRUB ISO): Blood entry + serial shell + PIT timer interrupt, ring-3 processes, COW fork, ELF loader, SMP bring-up (APs online + TLB shootdown IPIs); run queue is BSP-only |
| Language | Blood 0.0.28 only — 100 % of `src/` is `.blood` |
| Dependencies | none (`blood pkg lock` → `verified dependencies: 0`) |
| Tests | 48 VM tests + a shell integration suite |
| Licence | MIT (original bloodOS code only — see [Licence](#licence)) |

A bootable x86-64 kernel image exists and is verified in CI with QEMU ([docs/BOOT.md](docs/BOOT.md)). It is not yet a usable OS: the scheduler has one run queue on the BSP, the VFS is a fixed in-memory table, and there is no block driver or persistent filesystem. The [roadmap](docs/ROADMAP.md) shows the path and the [gap analysis](GAP_ANALYSIS.md) explains which Blood features are still missing.

## What is real today

**Phase 0 — the v0.1.0 release (13 VM tests, tag target `aa91d75`):**
- A working CLI, `bloodos`, built from pure Blood sources that runs as a native binary.
- Six library modules with VM tests: `paths`, `args`, `envx`, `fileops`, `procinfo`, `version`.
- Commands: `version`, `info`, `env`, `path`, `stat`, `ls`, `cat`, `wc`, `help`.
- Global options: `-h/--help`, `-V/--version`, `-o/--output <file>`.

**Phase 1 — on `main`, unreleased (not part of v0.1.0):**
- Userspace core modules: `vfs` (in-memory VFS abstraction), `proctable` (process table), `sysinfo` (host/config facts), `shell` (script tokenizer, pipelines).
- Kernel-adjacent prototypes, testable on the host: `allocs` (first-fit allocator with coalescing), `ringbuf` (fixed-capacity byte ring), `schedsim` (round-robin scheduler simulation), `syscallsim` (syscall dispatch table simulation).
- Commands: `sysinfo`, `vfs demo`, `proc demo`, `alloc-sim`, `sched-sim`, `syscall-sim`, `ring-sim`, `shell [script]`, `grep <needle>`, `count`, and `-c/--command '<script>'` for pipelines.
- Linux CI that runs `blood check`, `blood lint`, `blood test --engine vm --all-reaching`, a native build and the integration suite on every push.

## What it is not

- The userspace CLI (`bloodos`) is not a kernel and prints `kernel        none`; the kernel image is a separate artifact built from `kernel/`.
- The kernel is not a Linux distribution and not a usable OS yet: one BSP run queue, an in-memory fixed-size VFS, no block driver or persistent filesystem.
- The userspace "scheduler", "allocator", "ring buffer" and "syscall table" modules are **simulations** that validate data structures and interfaces; the kernel shell's `ps`/`ls` output is a static in-kernel model, not a scheduler or VFS.
- It contains no code from the Linux kernel, no GPL-derived source, and no code from other projects.

## Quick start

Install Blood 0.0.28 and clone this repository:

```bash
git clone https://github.com/saboorsarem/bloodOS.git
cd bloodOS

blood pkg lock                       # verified dependencies: 0
blood check                          # ok: check
blood lint src/                      # ok: 0 lint findings
blood test --engine vm --all-reaching  # 48 executed, 48 passed
blood build bloodos.main -o bloodos  # native binary
./bloodos info
bash tests/integration.sh ./bloodos  # integration suite
```

Linking a native binary needs a C toolchain for the final link step (clang 18 was used during development); the Blood sources themselves never call C directly — the standard library wires the host through `std.sys.*` services.

## Boot the kernel (Phase 3)

Requirements: Blood 0.0.28, clang/lld, QEMU, and for the ISO: `grub-mkrescue` (`grub-pc-bin`, `xorriso`).

```bash
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks the output
```

Expected serial output:

```
[boot] long mode, serial online
Hello from bloodOS!
bloodOS kernel shell — Phase 3
type 'help' for commands
bloodOS> ps
IDX PID STATE TICKS COUNTER NAME
0 1 running 1024 0 shell
1 2 ready 365 17722406 worker
2 3 exited 335 16006526 worker
```

The kernel shell is real: serial input, in-kernel command dispatch, a PIT-driven
preemptive round-robin scheduler switching kernel threads (`spawn`, `kill`, `ps`,
`ticks`) and preemptible ring-3 processes (`run N`), an in-memory VFS
(`vfs mkdir|write|read|list`, `ls`), IDT exception handlers that print vector,
error code and RIP before halting (`panic` triggers `#UD`), and isolated user
processes: per-process page tables keep kernel memory supervisor-only (`run 5`
faults on it), syscalls go through `int 0x80` (`write`, `exit`, `ticks`,
`read`, `open`, `close`) under a per-process capability mask, and a faulting
user process is killed (`USERFAULT`) without bringing the kernel down. `fork` is copy-on-write over 4 KiB page tables (`run 13`), `exec` loads a static
ELF64 from the hosted VFS with argv/env (`run 12`), user `open()` reads/writes files
the shell published and the shell's `vfs read`/`vfs list` see files user programs
create, page tables and pages are reclaimed on exit (`churn 30`), and both
`int 0x80` and `syscall`/`sysret` (`run 9`) work. `exec` loads a real static ELF64 (`user/init.S` → `init.elf`) with argv/env, `wait`
reaps children, and `open`/`read`/`write`/`readdir`/`unlink` work on the hosted VFS
table; `swapgs` per-CPU GS state backs the `syscall`/`sysret` path. Dynamic ELF,
copy-on-write fork, SMP bring-up (ACPI MADT parse, INIT-SIPI-SIPI trampoline, x2APIC
TLB shootdown IPIs, `cpus` shell command) and persistent storage is still not there — see the BLOCKED
list in [docs/BOOT.md](docs/BOOT.md). See [docs/BOOT.md](docs/BOOT.md) for the boot sequence and the hardware boundary.

## Commands

| Command | What it does |
|---|---|
| `bloodos version` | Print `bloodOS <version> (<stage>)` |
| `bloodos info` | Print the process summary: version, stage summary, toolchain, cwd, argv count, env count, unix time, and the explicit `kernel none` line |
| `bloodos env` | List the environment as `NAME=value` lines |
| `bloodos env <name>` | Print one variable, or fail with `not set: <name>` |
| `bloodos path join <base> <child> …` | Join path segments without doubled separators |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Path decomposition |
| `bloodos path normalize <value>` | Collapse `.`, `..` and repeated separators; stops at root |
| `bloodos stat <path>` | Print `size <n> bytes (<human>)` or `missing: <path>` |
| `bloodos ls [path]` | List a directory, marking directories with `/` |
| `bloodos cat <path>` | Print a file |
| `bloodos wc <path>` | Print `<lines> <words> <bytes> <name>` |
| `bloodos sysinfo` | Print host facts: os, cwd, home, shell, tmpdir, env count, path entries, unix time, `kernel none` |
| `bloodos vfs demo` | Run the in-memory VFS demo (write, read, list, remove) |
| `bloodos proc demo` | Run the process table demo (spawn, state, exit, reap) |
| `bloodos alloc-sim` | Run the first-fit allocator demo (split, free, reuse, coalesce) |
| `bloodos sched-sim [quantum] [work…]` | Round-robin scheduler simulation, default quantum 2 and workloads 7 4 5 |
| `bloodos syscall-sim` | Syscall dispatch table simulation with Linux x86-64 numbers and errno values |
| `bloodos ring-sim` | Fixed-capacity ring buffer demo (full, overwrite, peek, drain) |
| `bloodos shell [script]` | Run shell script lines (supports `\|` pipelines); reads stdin when no script |
| `bloodos grep <needle>` | Filter piped input lines containing `<needle>` |
| `bloodos count` | Count piped input lines |
| `bloodos help` | Print usage, options and examples |

Options: `-h, --help`, `-V, --version`, `-o, --output <file>` (write the command output to a file instead of stdout), `-c, --command <script>` (run shell script lines with pipelines, e.g. `bloodos -c 'env | grep PATH | count'`).

## Repository layout

```
boot/
  boot.S              multiboot header + 32→64-bit long-mode trampoline
  linker.ld           kernel link layout (1 MiB)
  shim.c              freestanding boundary: serial, QEMU exit, minimal libc
kernel/
  package.blood       Blood kernel package (bloodos.kernel)
  src/kernel.blood    kernel entry + serial shell (help/status/ps/ls/echo/halt)
tools/
  build-kernel.sh     Blood staticlib + clang/lld -> kernel.elf
  build-iso.sh        GRUB multiboot ISO builder
scripts/
  run-qemu.sh         QEMU boot + serial shell test
src/
  main.blood          CLI entry: dispatch, help, error rendering, output redirection, script runner
  version.blood       version, stage, toolchain, licence constants
  args.blood          option specs, parsing, usage rendering
  paths.blood         join, dirname, basename, extension, stem, segments, normalize
  envx.blood          environment lookup and listing
  fileops.blood       exists, read_text, write_text, size, line/word/byte counts, format_size
  procinfo.blood      process snapshot: cwd, argv, env count, clock
  vfs.blood           in-memory VFS abstraction: entries, mkdir/write/read/remove, children
  proctable.blood     userspace process table: spawn, state, exit, reap, children
  sysinfo.blood       host/config facts: os, cwd, home, shell, tmpdir, path entry count
  shell.blood         script lines, pipeline split, quote-aware tokenizer, grep filter
  allocsim.blood      first-fit allocator prototype with split and coalesce
  ringbuf.blood       fixed-capacity byte ring buffer prototype
  schedsim.blood      round-robin scheduler simulation
  syscallsim.blood    syscall dispatch table simulation (Linux numbers, errno shape)
  *_tests.blood       VM tests for each module
docs/
  ARCHITECTURE.md     module map, dependency rules, data flow, Phase 1 layers
  ROADMAP.md          Phase 0 → Phase 3 with exit criteria
  SYSCALLS.md         host calls used today and what a syscall layer would need
  BUGS.md             known limitations and rough edges
  BOOT.md             boot sequence, boundary, what is real vs not yet
  launch/             launch copy, kept unpublished until the release flip
tests/
  integration.sh      shell smoke suite over the built binary
GAP_ANALYSIS.md       what works, what is blocked, what Blood would need next
CHANGELOG.md          release history
```

## Roadmap in one table

| Phase | Goal | State |
|---|---|---|
| 0 | Userspace utilities and the library layer | **the v0.1.0 release** — 13 VM tests; tag on the Phase 0 commit `aa91d75` |
| 1 | Userspace core, VFS/process/model layer and kernel-adjacent prototypes | **in progress (unreleased)** — prototypes are userspace simulations; real kernel boot still blocked |
| 2 | Kernel image (boot, shell) → then drivers/subsystems | **bootable kernel image + serial shell shipped on `main` (unreleased)**; ring-3, COW fork, ELF loader and SMP bring-up done; persistent FS, per-CPU run queues and quotas still blocked |
| 3 | Linux ABI compatibility | not started |

Details, exit criteria and the blockers for each phase are in [docs/ROADMAP.md](docs/ROADMAP.md).

## Honest limits

Three things still stop a real kernel from starting today, all recorded in [GAP_ANALYSIS.md](GAP_ANALYSIS.md):

1. **No freestanding target.** Blood 0.0.28 compiles for Linux, macOS, Windows and wasm32 and links against the host C library. There is no `no_std` mode and no way to emit a bare-metal image.
2. **No inline assembly and no raw syscall instruction.** Kernel entry stubs, page-table setup and interrupt handlers cannot be written in pure Blood today.
3. **No unsafe/volatile raw memory access, no fixed-address codegen.** The runtime brings an allocator and host I/O; without a freestanding build it cannot sit at an ELF entry point in ring 0.

Phases 2–3 boot around those limits with a minimal assembly/C boundary (`boot/`) and the Blood kernel in `kernel/`: the boundary holds descriptor tables, exception stubs, the context switch and the runtime shim, while the shell, command dispatch, VFS and thread-table decisions are Blood. User mode, per-process address spaces and persistent storage still wait on Blood gaining freestanding targets and inline assembly.

## Licence

MIT for the original Blood code in this repository — see `LICENSE`. The Linux kernel is studied as a read-only reference for how a syscall layer is shaped; no kernel source is copied, ported or redistributed here, and the Linux kernel's licence does not extend to this code.
