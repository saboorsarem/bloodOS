<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="assets/logo-light.svg">
    <img src="assets/logo-dark.svg" alt="bloodOS — a phased x86-64 operating-system project in Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="License: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  A phased operating-system project written in Blood.<br>
  A pure-Blood userspace CLI and library layer, plus a bootable x86-64 kernel image with
  ring-3 processes, COW fork, a static ELF64 loader, an in-memory VFS and SMP bring-up.
</p>

<p align="center">
  <img src="assets/cover.svg" alt="bloodOS cover — bootable x86-64 kernel, ring 3, COW fork, static ELF64, SMP bring-up" width="100%">
</p>

<p align="center">
  <strong>English</strong> · <a href="docs/readmes/README.es.md">Español</a> · <a href="docs/readmes/README.pt.md">Português</a> · <a href="docs/readmes/README.de.md">Deutsch</a> · <a href="docs/readmes/README.fr.md">Français</a> · <a href="docs/readmes/README.zh-CN.md">简体中文</a> · <a href="docs/readmes/README.zh-TW.md">繁體中文</a> · <a href="docs/readmes/README.ko.md">한국어</a> · <a href="docs/readmes/README.ja.md">日本語</a> · <a href="docs/readmes/README.ar.md">العربية</a> · <a href="docs/readmes/README.ru.md">Русский</a> · <a href="docs/readmes/README.it.md">Italiano</a> · <a href="docs/readmes/README.nl.md">Nederlands</a> · <a href="docs/readmes/README.pl.md">Polski</a> · <a href="docs/readmes/README.cs.md">Čeština</a> · <a href="docs/readmes/README.id.md">Bahasa Indonesia</a> · <a href="docs/readmes/README.ms.md">Bahasa Melayu</a> · <a href="docs/readmes/README.th.md">ไทย</a> · <a href="docs/readmes/README.hi.md">हिन्दी</a> · <a href="docs/readmes/README.he.md">עברית</a> · <a href="docs/readmes/README.vi.md">Tiếng Việt</a> · <a href="docs/readmes/README.tr.md">Türkçe</a> · <a href="docs/readmes/README.hu.md">Magyar</a> · <a href="docs/readmes/README.prs.md">دری</a>
</p>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="assets/badges/x-follow.svg" alt="Follow me on X"></a>
</p>

> **Project status: experimental (`0.1.0`, no tagged release yet).** `main` carries active
> kernel bring-up and the Phase 1 userspace core. The kernel boots in QEMU and passes a
> scripted CI boot test, but it is **not yet a usable operating system**: the scheduler runs
> one run queue on the BSP, storage is volatile, the ELF loader handles static `ET_EXEC`
> images only, and kernel faults panic. See [Limitations](#limitations) and
> [GAP_ANALYSIS.md](GAP_ANALYSIS.md).

## Contents

- [Overview](#overview)
- [Current capabilities](#current-capabilities)
- [Quick start](#quick-start)
- [Kernel shell](#kernel-shell)
- [CLI reference](#cli-reference)
- [Repository layout](#repository-layout)
- [Testing and CI](#testing-and-ci)
- [Roadmap](#roadmap)
- [Limitations](#limitations)
- [Contributing](#contributing)
- [License](#license)

## Overview

bloodOS is an attempt to build an operating system in [Blood](https://github.com/anomalyco/blood)
0.0.30 while being explicit about what the toolchain can and cannot express. The repository is
organized in phases, each with a checkable exit criterion:

1. **Userspace baseline (`src/`)** — a working `bloodos` CLI, library modules and 48 VM tests.
   This code is pure Blood, has zero external dependencies and uses no FFI.
2. **Userspace core and prototypes (`src/`)** — an in-memory VFS, process table, host-fact
   layer, shell/pipeline engine, plus testable prototypes of kernel-shaped data structures
   (first-fit allocator, ring buffer, round-robin scheduler, syscall dispatch table).
3. **Bootable kernel bring-up (`boot/`, `kernel/`, `user/`)** — a real x86-64 kernel image that
   boots under QEMU through a GRUB multiboot ISO. Kernel policy — serial shell, command
   dispatch, in-memory VFS and thread decisions — is Blood. The hardware boundary (boot stub,
   descriptor tables, exception/timer stubs, context switch and runtime shim) is deliberately
   small assembly/C because Blood 0.0.30 has no freestanding target, inline assembly or
   volatile raw-memory access.

The project keeps two things separate: the **userspace `bloodos` CLI** is a normal host process
and reports `kernel none`; the **kernel image** is a separate artifact built from `kernel/` and
`boot/`.

## Current capabilities

### Userspace (`bloodos` CLI)

- **Pure Blood, zero dependencies** — `blood pkg lock` reports zero verified dependencies; no
  C, Rust, TypeScript, Node or FFI in `src/`.
- **14 library modules** covering paths, argument parsing, environment access, file operations,
  process info, version metadata, in-memory VFS, process tables, host facts, shell pipelines,
  allocator, ring buffer, scheduler and syscall-dispatch simulations.
- **48 VM tests** running against Blood's deterministic in-memory layers, plus a shell
  integration suite.
- **Scripted pipelines** through `bloodos -c 'env | grep PATH | count'` or `bloodos shell`.

### Bootable x86-64 kernel

- **Boot and shell** — GRUB multiboot ISO → 32→64-bit long-mode trampoline → Blood kernel entry;
  COM1 serial shell with in-kernel command dispatch.
- **USB keyboard (xHCI)** — the kernel brings the xHCI controller up itself, enumerates an
  attached HID keyboard in boot protocol and decodes its reports into the shell's input ring;
  `scripts/run-usb-kbd-test.sh` proves it with QEMU's `qemu-xhci` + `usb-kbd`.
- **Framebuffer graphics primitives** — a 1024×768×32 back buffer with `fb_rect`, Bresenham
  `fb_line`, scaled text from the built-in 5×7 font and `fb_flip`; the `fb` shell command
  draws a demo frame that `scripts/run-kbd-test.sh` checks from a screendump. No GPU
  acceleration or window system.
- **Framebuffer console and PS/2 keyboard** — the kernel takes the linear framebuffer from the
  multiboot info (GRUB/UEFI) or programs Bochs VBE for 1024×768×32, and mirrors the whole
  console onto it through a built-in 5×7 font; IRQ1 on vector 0x21 decodes PS/2 scancodes into
  the shell's input ring, so `help` can be typed on a real keyboard. COM1 stays the primary console.
- **e1000 network stack** — polled RX/TX rings and EEPROM MAC, an ARP cache (`net arp`,
  `net cache`), IPv4 + UDP, a DHCP client (`net dhcp`), a UDP DNS round trip (`net udp`),
  ICMP echo (`net ping`), a TCP client (`net tcp <port>`) and a TCP listener
  (`net listen <port>`) against QEMU's user-mode network.
- **NVMe storage** — a polled NVMe driver (PCI scan, BAR0 MMIO, admin queue pair, one IO
  queue pair) serves the block layer: NVM read and NVM write, so BOFS mount/read/write work on
  an NVMe namespace; the driver enumerates the active namespace list (Identify CNS=2) and uses
  the first one. `scripts/run-nvme-test.sh` proves it against an emulated controller.
- **Installer** — `tools/install-disk.sh` partitions a disk, creates a BOFS volume with the
  kernel and files, installs GRUB for UEFI and legacy BIOS, and prints the dd/Rufus steps;
  `scripts/run-install-test.sh` boots the result.
- **Partitioned BOFS disks** — `tools/make-bofs-disk.sh` builds an MBR-partitioned image whose
  BOFS partition (type 0x99 at LBA 2048) carries the kernel image and extra files; the kernel
  mounts the first partition that starts with the BOFS magic. `scripts/run-bofs-disk-test.sh`
  covers it.
- **Timer and preemptive scheduler** — PIT at 100 Hz on IDT vector 32; round-robin scheduling
  every 5 ticks across kernel threads and ring-3 processes.
- **Exceptions and fault isolation** — IDT vectors 0–31 print vector, name, error code and RIP
  (plus CR2 for `#PF`) before halting; user-mode faults kill the offending process (`status
  139`) and return control to the shell.
- **Ring-3 processes** — per-process page tables with supervisor-only kernel mappings, a
  dedicated user region at `0x40000000`, TSS stack switching, preemptible user slots and
  per-process capability masks (`console`, `vfs`, `ticks`) with fixed quotas.
- **Syscalls** — both `int 0x80` and `syscall`/`sysret` (with `swapgs` per-CPU GS state):
  `write`, `exit`, `ticks`, `read`, `open` (including `O_CREAT`), `close`, `fork`, `exec`,
  `yield`, `wait`, `readdir`, `unlink`.
- **Copy-on-write `fork`** — 4 KiB page tables over a refcounted 16 MiB page pool; writes to
  shared pages trap and copy; page tables and pages are reclaimed on exit (`churn 30`).
- **Static ELF64 loader** — `exec` loads `ET_EXEC` images from the hosted VFS with `argc`,
  `argv` and `envp`; `user/init.S` is assembled into a real static `init.elf` at build time.
- **In-memory VFS and user FDs** — the Blood shell's VFS is directory-aware (parents are
  validated on create/write), enforces a configurable byte quota (`vfs quota <bytes>`) and reports
  used/cap bytes in `vfs list`; it publishes files to a hosted table (12 files × 8 KiB) where user
  `open`/`read`/`write`/`readdir`/`unlink` operate, and the shell's `vfs read`/`vfs list` see
  user-created files.
- **SMP bring-up** — ACPI MADT parsing, x2APIC enablement, INIT-SIPI-SIPI AP startup through
  `boot/ap_trampoline.S`, per-CPU state and TLB shootdown IPIs (vector `0x81`); spinlocks guard
  the page pool, page-table pool and hosted VFS table. APs run their own LAPIC timers and keep
  independent per-CPU tick counts, but the scheduler run queue remains on the BSP.
- **CI-verified boot** — the `Kernel` workflow builds the kernel and ISO, boots it in QEMU with
  `-smp 2` and asserts the scripted session (ring-3 demos, fork/exec/ELF, COW, FD surface,
  VFS round-trip, churn, SMP online/IPIs, panic path).

### Status at a glance

| | |
|---|---|
| Version | `0.1.0` (experimental; no tagged release yet) |
| Userspace CLI | Pure Blood 0.0.30, zero dependencies, 48 VM tests |
| Kernel image | Bootable x86-64 `kernel.elf` / GRUB ISO; Blood kernel + minimal boot boundary |
| Kernel CI | Check, lint, build, ISO, scripted QEMU boot (`-smp 2`) |
| License | MIT (original code only — see [License](#license)) |

## Quick start

### Prerequisites

- **Blood 0.0.30** (pinned in `package.blood` and `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) for native linking and kernel assembly
- **For the kernel image:** QEMU (`qemu-system-x86_64`) and, for the ISO, `grub-mkrescue`
  (`grub-pc-bin`, `xorriso`, `mtools`)

Install Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Build and run the userspace CLI

```sh
git clone https://github.com/saboorsarem/bloodOS.git
cd bloodOS

blood pkg lock                         # verified dependencies: 0
blood check                            # ok: check
blood lint src/                        # ok: 0 lint findings
blood test --engine vm --all-reaching  # 48 executed, 48 passed
blood build bloodos.main -o bloodos    # native binary
./bloodos info
bash tests/integration.sh ./bloodos    # shell integration suite
```

`bloodos info` reports the build stage and states explicitly that the userspace CLI is not a
kernel:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Build and boot the kernel

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Expected opening serial output:

```text
[boot] long mode, serial online
Hello from bloodOS!
bloodOS kernel shell — Phase 3
type 'help' for commands
bloodOS> cpus
CPUs online: 0x0000000000000002
cpu 0 online 1 ticks ... idle 0 ipis ...
cpu 1 online 1 ticks 0 idle ... ipis ...
```

`scripts/run-qemu.sh` runs a scripted session and fails unless all expected markers appear
(ring-3 hello/fault/capability checks, fork, exec, ELF loader, `syscall`/`sysret`, waitpid, FD
operations, COW fork, bidirectional VFS, churn, SMP online/IPIs, kernel panic).

## Kernel shell

The kernel shell reads lines from COM1. Run `help` for the full command list.

<p align="center">
  <img src="docs/screenshots/kernel-shell.png" alt="bloodOS kernel shell in QEMU: help output and the bloodOS> prompt on COM1" width="100%">
</p>

<p align="center">
  <sub>QEMU serial console — <code>help</code> output and the <code>bloodOS&gt;</code> prompt on COM1.</sub>
</p>

| Command | Description |
|---|---|
| `help` | Print the shell command list. |
| `status` | Kernel boot state, timer, scheduler, CPU, user-mode and VFS summary. |
| `ticks` | Print the PIT timer tick counter. |
| `ps` | Print the thread table: index, PID, kind, state, ticks, work counter, exit code, capabilities, name. |
| `spawn` / `kill N` | Start a worker kernel thread / kill thread index `N`. |
| `cpus` | Per-CPU online state, BSP timer ticks, AP idle loops and TLB-shootdown IPI counts. |
| `ls` | List the in-memory VFS. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Create directories, write/read files, list the in-memory VFS and cap its stored bytes. |
| `run N` | Spawn user program `N` in its own address space (see below). |
| `churn N` | Spawn and reap `N` processes to exercise page-table reclamation. |
| `echo X` | Print `X`. |
| `panic` | Trigger `#UD` and the kernel panic path (used by the boot test). |
| `halt` | Stop the kernel through the QEMU debug-exit device. |

### `run N` demo programs

| N | Demo | What it exercises |
|---|---|---|
| 0 | `hello` | Ring-3 entry, `write` syscall, `exit`. |
| 1 | `fault` | Invalid opcode in ring 3 → `USERFAULT`, process killed, shell survives. |
| 2 | `spin` | Two preemptible ring-3 processes accumulate timer ticks. |
| 3 | `file` | `open`/`read` on built-in and VFS-published files. |
| 4 | `nocap` | Capability mask denies `open`. |
| 5 | `peek` | User read of supervisor-only kernel memory faults (`CR2=0x100000`). |
| 6 | `read0` | Non-blocking console read returns 0 bytes. |
| 7 | `fork` | Fork with separate parent/child branches. |
| 8 | `exec` | `exec` replaces the process image with a built-in blob. |
| 9 | `syscall`/`sysret` | `syscall` instruction path with per-CPU GS state. |
| 10 | `waitfork` | Parent blocks in `wait`, reaps child exit status. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` on hosted VFS. |
| 12 | `loader` | Static ELF64 `init.elf` loaded with `argv`/`envp`. |
| 13 | `cow` | Copy-on-write `fork`: child sees `C`, parent still sees `A`. |

## CLI reference

`bloodos <command> [args...]` runs as a normal process on the host.

| Command | Description |
|---|---|
| `bloodos version` | Print `bloodOS <version> (<stage>)`. |
| `bloodos info` | Process summary: version, stage, toolchain, cwd, argv/env counts, Unix time, `kernel none`. |
| `bloodos env [name]` | List environment as `NAME=value` lines, or print one variable (fails with `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Join path segments without doubled separators. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Path decomposition. |
| `bloodos path normalize <value>` | Collapse `.`, `..` and repeated separators; stops at root. |
| `bloodos stat <path>` | Print `size <n> bytes (<human>)` or `missing: <path>`. |
| `bloodos ls [path]` | List a directory, marking directories with `/`. |
| `bloodos cat <path>` | Print a file. |
| `bloodos wc <path>` | Print `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Host facts: OS, cwd, home, shell, tmpdir, env count, PATH entries, Unix time, `kernel none`. |
| `bloodos vfs demo` | In-memory VFS demo: write, read, list, remove. |
| `bloodos proc demo` | Process-table demo: spawn, state, exit, reap. |
| `bloodos alloc-sim` | First-fit allocator demo: split, free, reuse, coalesce. |
| `bloodos sched-sim [quantum] [work...]` | Round-robin scheduler simulation (default quantum 2, workloads `7 4 5`). |
| `bloodos syscall-sim` | Syscall dispatch simulation using Linux x86-64 numbers and errno shapes. |
| `bloodos ring-sim` | Fixed-capacity ring buffer demo: full, overwrite, peek, drain. |
| `bloodos shell [script]` | Run script lines with `\|` pipelines; reads stdin when no script is given. |
| `bloodos grep <needle>` | Filter piped input lines containing `<needle>`. |
| `bloodos count` | Count piped input lines. |
| `bloodos help` | Print usage, options and examples. |

**Global options**

| Option | Meaning |
|---|---|
| `-h`, `--help` | Show help. |
| `-V`, `--version` | Show version. |
| `-o`, `--output <file>` | Write command output to a file instead of stdout. |
| `-c`, `--command <script>` | Run shell script lines with pipelines, e.g. `bloodos -c 'env \| grep PATH \| count'`. |

> **Note:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` and `proc demo` are
> userspace prototypes/simulations over ordinary memory. The real scheduler, allocator and VFS
> are the ones inside the bootable kernel image.

## Repository layout

```text
assets/                  Theme-aware logo lockups, icon set (SVG/PNG/favicon), PNG exports and 1280×640 cover
boot/
  boot.S                 Multiboot header, 32→64-bit trampoline, exception/timer/syscall stubs, context switch
  ap_trampoline.S        Application-processor startup trampoline (real → 32-bit → 64-bit)
  shim.c                 Freestanding hardware boundary: serial, IDT/PIC/PIT, paging, syscalls, SMP, panic
  linker.ld              Kernel link layout (1 MiB)
kernel/
  package.blood          Blood kernel package (bloodos.kernel, Blood 0.0.30, explicit FFI boundary symbols)
  src/kernel.blood       Blood kernel: entry, serial shell, command dispatch, in-memory VFS, scheduler policy
user/
  init.S                 Static ELF64 user program (syscall-based init) loaded by `run 12`
  user.ld                User-space linker script (0x40000000)
tools/
  build-kernel.sh        Blood staticlib + clang/lld -> kernel.elf (embeds init.elf)
  build-iso.sh           GRUB multiboot ISO builder
scripts/
  run-qemu.sh            QEMU boot + scripted serial-shell verification
src/
  main.blood             CLI entry: dispatch, help, errors, output redirection, script runner
  version.blood          Version, stage, toolchain and license constants
  args.blood             Option specs, parsing, usage rendering
  paths.blood            Path join/dirname/basename/ext/stem/segments/normalize
  envx.blood             Environment lookup and listing
  fileops.blood          Exists, read/write text, size, line/word/byte counts, format_size
  procinfo.blood         Process snapshot: cwd, argv, env count, clock
  vfs.blood              In-memory VFS abstraction
  proctable.blood        Userspace process table
  sysinfo.blood          Host/config facts
  shell.blood            Script lines, pipeline splitting, quote-aware tokenizer, grep filter
  allocsim.blood         First-fit allocator prototype
  ringbuf.blood          Fixed-capacity byte ring buffer prototype
  schedsim.blood         Round-robin scheduler simulation
  syscallsim.blood       Syscall dispatch simulation (Linux numbers, errno shape)
  *_tests.blood          VM tests for each module (48 tests)
docs/
  ARCHITECTURE.md        Module map, dependency rules, data flow and kernel layers
  BOOT.md                Boot sequence, hardware boundary, kernel features and open gaps
  ROADMAP.md             Phased plan and exit criteria
  SYSCALLS.md            Host calls used today and syscall-layer coverage
  BUGS.md                Known limitations and rough edges
  launch/                Launch notes and drafts
  screenshots/           Kernel shell capture used in this README
tests/
  integration.sh         Shell smoke suite over the built CLI
GAP_ANALYSIS.md          Capability gaps in Blood 0.0.30 and what remains blocked
CHANGELOG.md             Change history
```

## Testing and CI

**Userspace**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

The Linux workflow (`.github/workflows/linux.yml`) runs all of the above, builds the native
`bloodos` binary and executes the integration suite on `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

The Kernel workflow (`.github/workflows/kernel.yml`) checks and lints the kernel package, builds
`kernel.elf` and `bloodos.iso`, then boots the ISO in QEMU with `-smp 2`. The boot script asserts
ring-3 output, capability denial, user-fault recovery, fork/exec, `syscall`/`sysret`, `wait`,
the FD surface, ELF64 loading with `argv`/`envp`, COW isolation, bidirectional VFS visibility,
page-table reclamation (`churn 30`), both CPUs online with AP TLB-shootdown IPIs, and the final
`#UD` panic path.

## Roadmap

| Phase | Goal | State |
|---|---|---|
| 0 | Userspace utilities and library layer | Baseline version `0.1.0`; pure-Blood CLI and core modules |
| 1 | Userspace core and kernel-adjacent prototypes | VFS, process table, host facts, shell pipelines, allocator/ring/scheduler/syscall simulations |
| Kernel bring-up | Bootable x86-64 kernel with processes, memory and SMP foundations | **On `main` (unreleased):** ring 3, syscalls, COW fork, static ELF64, hosted VFS, page reclamation, AP bring-up and TLB shootdown IPIs |
| Linux ABI compatibility | Run unmodified static Linux binaries | Not started; syscall surface and loader gaps remain |

Full phases, exit criteria and blockers are in [docs/ROADMAP.md](docs/ROADMAP.md). The current
priorities are per-CPU run queues fed by LAPIC timers, richer VFS/storage, dynamic ELF support
and stronger quota/accounting.

## Limitations

**Toolchain gaps (Blood 0.0.30)**

- No freestanding/bare-metal target; Blood targets host platforms and links a runtime.
- No inline assembly or privileged intrinsics for descriptor tables, traps, page tables or
  `syscall` entry.
- No volatile/unsafe raw-memory model for MMIO, page tables or descriptor structures.
- No no-allocation runtime mode; kernel data structures therefore use fixed-size pools.
- No raw syscall ABI or custom entry/linker layout control.

These gaps are why the kernel uses a minimal assembly/C hardware boundary (`boot/`) with an
explicit FFI symbol list in `kernel/package.blood`; Blood remains the kernel policy layer.

**Kernel limits today**

- **SMP:** APs are online, receive their own LAPIC timer ticks and service TLB shootdown IPIs,
  but the run queue and scheduler are still BSP-only; no user work runs on APs and per-CPU run
  queues are not implemented yet.
- **ELF:** static `ET_EXEC` x86-64 only — no `PT_INTERP`, dynamic linking, relocations or ASLR;
  `argv`/`envp` are capped at 4 entries × 32 bytes.
- **Storage and VFS:** volatile memory only — no block driver or persistent filesystem. The
  shell VFS holds 8 entries with directory-aware paths, a byte quota and byte accounting; the
  hosted user-file table is flat (no directories) and fixed at 12 × 8 KiB.
- **Memory and quotas:** fixed pools (slots, regions, FDs, page-table pages) with basic
  capability masks and a shell VFS byte quota; no per-process byte accounting, demand paging or
  signals.
- **Faults:** user faults kill the process; kernel faults panic and halt.
- **Kernel heap:** the Blood heap is not usable in-kernel; kernel structures use static pools.
- **Linux ABI:** not implemented. The kernel uses its own syscall numbers 1–12;
  `syscallsim` only simulates a Linux-numbered dispatch table.

The full gap ledger is in [GAP_ANALYSIS.md](GAP_ANALYSIS.md), [docs/BOOT.md](docs/BOOT.md) and
[docs/BUGS.md](docs/BUGS.md).

## Contributing

Issues and pull requests are welcome. Before opening a PR:

1. Run the userspace gates (`blood check`, `blood lint src/`, `blood test --engine vm
   --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. For kernel changes, run the kernel check/lint and the QEMU boot test, or confirm the
   `Kernel` workflow passes.
3. Keep claims tied to code and tests; if Blood 0.0.30 cannot express something, document it in
   [GAP_ANALYSIS.md](GAP_ANALYSIS.md) instead of working around it with copied or borrowed code.
4. Do not add code copied from the Linux kernel or other projects; Linux is studied only as a
   read-only reference for interface shape.

## License

MIT for the original code in this repository — see [LICENSE](LICENSE). The Linux kernel is
studied as a read-only reference for how a syscall layer is shaped; no kernel source is copied,
ported or redistributed here, and the Linux kernel's license does not extend to this code.
