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

## Phase 1 — Minimal kernel prototypes

**Goal:** code that runs without a host operating system: a boot entry, a memory map, and a writer to a serial port or framebuffer.

**State:** not started — blocked by the toolchain.

What is needed before any line is written:

| Need | Why | Status in Blood 0.0.26 |
|---|---|---|
| A freestanding target | the output cannot link libc or start a runtime at boot | BLOCKED — targets are Linux, macOS, Windows, wasm32 only |
| Inline assembly | boot entry stubs, `lgdt`, `lidt`, register saves | BLOCKED — no `asm` construct |
| Raw `syscall`/`int` instruction emission | syscall entry | BLOCKED — follows from the missing assembly support |
| Fixed-address linking and custom entry point | `0x7C00` or an ELF entry with no `main` | BLOCKED — no `no_std`, no linker script control |
| A no-allocation mode | the kernel heap comes later, the early boot path must not allocate | BLOCKED — the Blood runtime allocates |

What Phase 1 will contain once those exist:

1. **Boot path** — one entry function, a stack, a serial writer, a `halt` loop. Nothing else.
2. **Memory** — a physical page allocator over the boot memory map; a simple bump allocator for early state.
3. **Console** — a text writer that Phase 0's formatting helpers can drive.
4. **Panic path** — print the message over the console and stop, no recovery claimed.

**Exit criterion:** a built image boots under QEMU to the point where the console prints `bloodOS phase-1` and halts, with no C or assembler in the repository. **Not met.**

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
