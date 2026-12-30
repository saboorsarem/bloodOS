# What's real today · What's next · What's blocked (draft, unpublished)

Three sections, in that order, for the launch page and any explanation of bloodOS. Everything below is verifiable from the repository.

## What's real today

- **A working CLI** built from pure Blood 0.0.26 sources: `bloodos version | info | env | path | stat | ls | cat | wc | help`, with `-h/--help`, `-V/--version`, `-o/--output <file>`.
- **Six library modules**, each with VM tests: `paths`, `args`, `envx`, `fileops`, `procinfo`, `version`.
- **13 VM tests** — `blood test --engine vm --all-reaching` → 13 executed, 13 passed, 0 failed, 0 refused.
- **A clean toolchain run** — `blood check` → `ok: check`; `blood lint src/` → `ok: 0 lint findings`.
- **A native build and an integration suite** — `blood build bloodos.main -o bloodos`, then `bash tests/integration.sh ./bloodos` (11 check groups).
- **Linux CI** that runs all of the above on every push.
- **An honest self-report** — `bloodos info` prints `kernel        none: Phase 0 runs as a normal process on the host OS`.
- **Zero dependencies**, no C, no Rust, no TypeScript, no Node, no FFI. MIT for the Blood code.

## What's next

- **Phase 1 — minimal kernel prototypes.** A boot entry, a memory map, a serial console writer and a halt loop. Nothing more, and only once Blood can build without a host.
- **Phase 2 — drivers and subsystems.** Interrupts, a timer tick, keyboard/serial input, a heap, then a small filesystem (in-memory first, read-only image second).
- **Phase 3 — Linux ABI compatibility.** A syscall table keyed by Linux numbers, a user-mode process model and an ELF loader, tested against small static Linux binaries.

Each phase has an exit criterion in [../ROADMAP.md](../ROADMAP.md) and is only marked done when a test in CI demonstrates it.

## What's blocked

The blockers are toolchain capabilities, not design choices:

1. **No freestanding target.** Blood 0.0.26 targets Linux, macOS, Windows and wasm32 — everything links the host C library and a runtime. No `no_std`, no custom entry point, no bare-metal image.
2. **No inline assembly.** No boot entry stub, no IDT set-up, no context switch, no `syscall`/`iretq` pair. The project will not ship C or assembler to work around it.
3. **No raw instruction emission.** Privileged instructions (`lgdt`, `lidt`, `invlpg`, `sti`, `cli`) have no pure-Blood construct.
4. **No no-allocation code path.** The runtime allocator is always pulled in; an early boot path cannot opt out.
5. **No fixed-address placement.** There is no way to say "this code lives at 0x7C00" or to supply a linker layout.
6. **No user-mode process model.** Ring transitions, per-process address spaces and signal frames are all blocked behind the above.

**The line to repeat:** Phase 0 is the part that can be built honestly today. A kernel will exist when Blood can compile one — and not a day before. The full list, with what would unblock each item, is in [../../GAP_ANALYSIS.md](../../GAP_ANALYSIS.md); the syscall-by-syscall coverage map is in [../SYSCALLS.md](../SYSCALLS.md).
