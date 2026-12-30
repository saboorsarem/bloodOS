# bloodOS

**A phased, pure-Blood operating-system project. Phase 0 ships userspace utilities — it is not a kernel and it does not boot.**

bloodOS is an attempt to build an operating system in [Blood](https://github.com/anomalyco/blood) 0.0.26 and nothing else: no C, no Rust, no TypeScript, no Node, no FFI. It starts where the toolchain honestly allows it to start — with the userspace layer that every later phase needs: path handling, argument parsing, environment access, file I/O and process reporting — and it says out loud what the toolchain cannot do yet.

```
$ bloodos info
bloodOS 0.1.0 (phase-0)
stage         pure-Blood userspace utilities - not a bootable kernel
toolchain     Blood 0.0.26
cwd           /home/you/projects
argv count    1
env entries   23
unix time     1798667541
kernel        none: Phase 0 runs as a normal process on the host OS
```

## Status

| | |
|---|---|
| Stage | **Phase 0** — userspace utilities and a CLI |
| Runs as | a normal process on Linux (or any host Blood targets) |
| Kernel | none. No bootloader, no image, no syscall ABI of our own |
| Language | Blood 0.0.26 only — 100 % of `src/` is `.blood` |
| Dependencies | none (`blood pkg lock` → `verified dependencies: 0`) |
| Tests | 13 VM tests + a shell integration suite |
| Licence | MIT (original bloodOS code only — see [Licence](#licence)) |

If you were looking for a bootable operating system today, this is not it. The [roadmap](docs/ROADMAP.md) shows the path and the [gap analysis](GAP_ANALYSIS.md) explains exactly which Blood features are missing to reach it.

## What is real today

- A working CLI, `bloodos`, built from pure Blood sources that runs as a native binary.
- Six library modules with unit tests: `paths`, `args`, `envx`, `fileops`, `procinfo`, `version`.
- Commands: `version`, `info`, `env`, `path`, `stat`, `ls`, `cat`, `wc`, `help`.
- Global options: `-h/--help`, `-V/--version`, `-o/--output <file>`.
- Linux CI that runs `blood check`, `blood lint`, `blood test --engine vm --all-reaching`, a native build and the integration suite on every push.

## What it is not

- It is not a kernel. `bloodos info` prints `kernel        none`, by design.
- It is not a Linux distribution, not a shell and not a bootable image.
- It does not claim to replace coreutils: the commands exist to exercise the library layer that later phases will reuse inside a kernel-facing runtime.
- It contains no code from the Linux kernel, no GPL-derived source, and no code from other projects.

## Quick start

Install Blood 0.0.26 and clone this repository:

```bash
git clone https://github.com/saboorsarem/bloodOS.git
cd bloodOS

blood pkg lock                       # verified dependencies: 0
blood check                          # ok: check
blood lint src/                      # ok: 0 lint findings
blood test --engine vm --all-reaching  # 13 executed, 13 passed
blood build bloodos.main -o bloodos  # native binary
./bloodos info
bash tests/integration.sh ./bloodos  # integration suite
```

Linking a native binary needs a C toolchain for the final link step (clang 18 was used during development); the Blood sources themselves never call C directly — the standard library wires the host through `std.sys.*` services.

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
| `bloodos help` | Print usage, options and examples |

Options: `-h, --help`, `-V, --version`, `-o, --output <file>` (write the command output to a file instead of stdout).

## Repository layout

```
src/
  main.blood          CLI entry: dispatch, help, error rendering, output redirection
  version.blood       version, stage, toolchain, licence constants
  args.blood          option specs, parsing, usage rendering
  paths.blood         join, dirname, basename, extension, stem, segments, normalize
  envx.blood          environment lookup and listing
  fileops.blood       exists, read_text, write_text, size, line/word/byte counts, format_size
  procinfo.blood      process snapshot: cwd, argv, env count, clock
  *_tests.blood       VM tests for each library module
docs/
  ARCHITECTURE.md     module map, dependency rules, data flow
  ROADMAP.md          Phase 0 → Phase 3 with exit criteria
  SYSCALLS.md         host calls used today and what a syscall layer would need
  BUGS.md             known limitations and rough edges
  launch/             launch copy, kept unpublished until the release flip
tests/
  integration.sh      shell smoke suite over the built binary
GAP_ANALYSIS.md       what works, what is blocked, what Blood would need next
CHANGELOG.md          release history
```

## Roadmap in one table

| Phase | Goal | State |
|---|---|---|
| 0 | Userspace utilities and the library layer | **this release (v0.1.0)** |
| 1 | Minimal kernel prototypes: boot, memory, serial console | not started |
| 2 | Drivers and subsystems (timer, interrupts, filesystem, scheduler) | not started |
| 3 | Linux ABI compatibility | not started |

Details, exit criteria and the blockers for each phase are in [docs/ROADMAP.md](docs/ROADMAP.md).

## Honest limits

Three things stop Phase 1 from starting today, all recorded in [GAP_ANALYSIS.md](GAP_ANALYSIS.md):

1. **No freestanding target.** Blood 0.0.26 compiles for Linux, macOS, Windows and wasm32 and links against the host C library through `extern service` declarations. There is no `no_std` mode and no way to emit a bare-metal image.
2. **No inline assembly and no raw syscall instruction.** Kernel entry stubs, page-table setup and interrupt handlers cannot be written in pure Blood today.
3. **No fixed-address, no-runtime codegen.** The runtime brings an allocator and host I/O; without a freestanding build it cannot sit at 0x7C00 or an ELF entry point in ring 0.

Phase 0 is the work that is possible before those land, and the library layer is written so later phases reuse it unchanged.

## Licence

MIT for the original Blood code in this repository — see `LICENSE`. The Linux kernel is studied as a read-only reference for how a syscall layer is shaped; no kernel source is copied, ported or redistributed here, and the Linux kernel's licence does not extend to this code.
