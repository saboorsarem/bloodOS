# Architecture — bloodOS (Phase 0 shipped, Phase 1 in progress)

Phase 0 is a **userspace library layer plus a CLI**. There is no kernel, no bootloader and no syscall table. What exists is the code that every later phase needs to build on, written so that the same modules can be reused once a freestanding Blood target makes kernel work possible.

## Module map

```
                 ┌──────────────────────────────────────┐
                 │            src/main.blood            │
                 │  entry, dispatch, help, errors,      │
                 │  --output redirection                │
                 └───┬────────┬────────┬────────┬───────┘
                     │        │        │        │
             ┌───────▼──┐ ┌───▼────┐ ┌─▼──────┐ ┌▼────────┐
             │ args     │ │ envx   │ │ fileops│ │procinfo │
             │ spec/    │ │ get,   │ │ read,  │ │ cwd,    │
             │ parse/   │ │ entries│ │ size,  │ │ now,    │
             │ usage    │ │        │ │ counts │ │ snapshot│
             └──────────┘ └────────┘ └────────┘ └─────────┘
                     │        │        │        │
             ┌───────▼────────▼────────▼────────▼─────────┐
             │ paths.joined helpers · version constants    │
             └────────────────────────────────────────────┘
                     │
             ┌───────▼─────────────────────────────────────┐
             │ std.sys.*  (Host services, provided in main)│
             │  Env · Fs · Clock · Stdio                   │
             └─────────────────────────────────────────────┘
```

## Modules

| Module | Responsibility | Public surface |
|---|---|---|
| `version.blood` | Identity of the build | `VERSION`, `STAGE`, `STAGE_SUMMARY`, `TOOLCHAIN`, `LICENSE` |
| `paths.blood` | Pure string path math, no filesystem calls | `MAX_PATH`, `is_absolute`, `is_separator`, `join`, `dirname`, `basename`, `extension`, `stem`, `segments`, `normalize` |
| `args.blood` | Declarative option specs and parsing | `Spec`, `Parsed`, `spec`, `parse`, `has_flag`, `option`, `usage_text` |
| `envx.blood` | Environment reads | `split_assignment`, `get`, `get_or`, `is_set`, `entries`, `count` |
| `fileops.blood` | File reads, sizes, counters | `exists`, `read_text`, `write_text`, `size`, `line_count`, `word_count`, `byte_count`, `format_size` |
| `procinfo.blood` | What the process knows about itself | `Snapshot`, `cwd`, `now_seconds`, `snapshot`, `version_line`, `phase_line` |
| `main.blood` | CLI: name → command map, usage text, error rendering, output target | `AppError`, `main` |

## Design rules

1. **Effects are declared.** Every function that touches the host declares `needs { std.sys.Env }`, `needs { std.sys.Fs }` or `needs { std.sys.Clock }`. `main()` is the only place that supplies the real host (`provide { std.sys.Host }`). Pure modules (`paths`, `version`) declare nothing.
2. **Library functions never print.** They return strings or data; `main.blood` owns the only two output paths (`out_text`, `err_text`). That keeps the modules testable in the VM without a terminal.
3. **Errors are values.** Parsing fails with `ArgError`; file operations fail with `FsError`; both are mapped to `AppError` at the CLI boundary and rendered as `bloodos: <message>` on stderr with exit code 1.
4. **Tests live next to the code.** Each module has a `*_tests.blood` file with VM tests; the VM runner executes them with `blood test --engine vm --all-reaching`.
5. **Zero dependencies.** `package.lock` records `verified dependencies: 0`. Nothing outside Blood's own standard library is linked.
6. **No FFI.** The only host interaction is through `std.sys.*`, which is Blood's own typed layer over the platform. `bloodos` contains no `extern` declarations of its own.

## Data flow of one CLI call

```
argv (std.os.args)
   │
   ▼
bloodos.args.parse(argv, global_specs)
   │  ├─ flags:    -h/--help, -V/--version
   │  ├─ options:  -o/--output <file>
   │  └─ positionals: command + rest
   ▼
run(parsed)
   │  ├─ help flag or no command → help_text() → stdout, exit 0
   │  └─ dispatch(cmd, rest, argv)
   │        ├─ version  → procinfo.version_line()
   │        ├─ info     → procinfo.snapshot(argv)
   │        ├─ env      → envx.get / envx.entries
   │        ├─ path     → paths.*
   │        ├─ stat/ls/cat/wc → fileops.* (and std.sys.Fs for listing)
   │        └─ help     → help_text()
   ▼
--output set ? write_text(path, text) : out_text(text)
   │
   ▼
exit code: 0 on success, 1 on AppError
```

## The service seam

`std.sys.*` is where a future kernel would slot in. Phase 0 asks the host for exactly four things:

| Service | Used for | In a kernel (Phase 1+) this becomes |
|---|---|---|
| `std.sys.Env` | environment variables, cwd fallback | an initial environment block parsed from the boot handoff |
| `std.sys.Fs` | stat, read, write, list | a VFS layer over an in-memory or disk filesystem |
| `std.sys.Clock` | unix seconds | a timer tick counter wired to an interrupt |
| `std.sys.Stdio` | stdout/stderr | a serial console or framebuffer writer |

Because the CLI only ever talks to those services, swapping the host for a kernel runtime is a matter of providing different implementations of the same interfaces — once Blood can compile without the host.

## Why there is no kernel in this repository

Blood 0.0.28 targets Linux, macOS, Windows and wasm32 and produces binaries linked against the host C library. It has no `no_std` mode, no inline assembly and no way to emit a bare-metal image. A "kernel" written today would either violate the pure-Blood rule (dropping to C or assembler) or be a lie. See [../GAP_ANALYSIS.md](../GAP_ANALYSIS.md) for the precise list of missing features and [SYSCALLS.md](SYSCALLS.md) for the host calls in use.

---

## Phase 1 layers (in progress, unreleased)

Phase 1 adds the layer an OS runtime would sit on, plus userspace prototypes of the
kernel-shaped pieces. Stays deliberately behind the same service seam: the new modules
are either pure data structures (no host effects at all) or read host facts through
`std.sys.Env` / `std.sys.Clock`.

```
                      ┌────────────────────────────────────────────┐
                      │              src/main.blood                │
                      │  CLI dispatch · script runner · demos      │
                      │  -c/--command · grep/count filters         │
                      └───┬──────────┬──────────┬──────────┬───────┘
                          │          │          │          │
             ┌────────────▼──┐ ┌─────▼─────┐ ┌──▼───────┐ ┌▼────────────┐
             │ shell         │ │ vfs       │ │ proctable│ │ sysinfo     │
             │ lines, pipes, │ │ in-memory │ │ spawn,   │ │ host facts, │
             │ tokenize      │ │ tree      │ │ states   │ │ path count  │
             └───────────────┘ └───────────┘ └──────────┘ └─────────────┘
                          │
             ┌────────────▼──────────────────────────────────────────────┐
             │ Kernel-adjacent prototypes (userspace simulations)        │
             │  allocs (first-fit free list) · ringbuf (byte ring)      │
             │  schedsim (round-robin)       · syscallsim (dispatch)    │
             └───────────────────────────────────────────────────────────┘
                          │
             ┌────────────▼──────────────────────────────────────────────┐
             │ std.sys.* host services (Env · Fs · Clock · Stdio)         │
             └───────────────────────────────────────────────────────────┘
```

### Phase 1 modules

| Module | Layer | Pure? | Public surface |
|---|---|---|---|
| `vfs.blood` | userspace core | yes | `Vfs`, `Entry`, `NodeKind`, `VfsError`, `new`, `mkdir`, `write`, `read`, `remove`, `children`, `exists`, `is_dir`, `count`, `file_count`, `dir_count`, `total_bytes`, `snapshot` |
| `proctable.blood` | userspace core | yes | `ProcTable`, `Proc`, `ProcState`, `new`, `spawn`, `get`, `set_state`, `exit`, `reap`, `alive`, `children`, `all`, `state_name` |
| `sysinfo.blood` | userspace core (host facts) | `std.sys.Env`, `std.sys.Clock` | `HostInfo`, `snapshot`, `os_name`, `cwd`, `home`, `shell`, `tmpdir`, `entry_count` |
| `shell.blood` | userspace core | yes | `script_lines`, `split_pipeline`, `tokenize`, `grep_lines` |
| `allocs.blood` | prototype | yes | `Allocator`, `Block`, `new`, `alloc`, `free`, `used_bytes`, `free_bytes`, `largest_free`, `is_consistent` |
| `ringbuf.blood` | prototype | yes | `RingBuf`, `new`, `push`, `pop`, `peek`, `overwrite`, `write_str`, `read_bytes`, `capacity`, `len`, `is_empty`, `is_full` |
| `schedsim.blood` | prototype | yes | `Scheduler`, `Task`, `new`, `add`, `step`, `run_to_completion`, `tick`, `quantum_of`, `done_count`, `pending_work` |
| `syscallsim.blood` | prototype | yes (uses `proctable`, `ringbuf`) | `KernelSim`, `Response`, `dispatch`, `feed`, `syscall_name`, `SYS_*`, errno constants |

### Phase 1 data flow

```
bloodos -c 'env | grep PATH | count'
   │
   ▼
shell.script_lines → shell.split_pipeline → shell.tokenize
   │
   ▼  stage 1: env      → envx.entries()              → "NAME=value\n..."
   ▼  stage 2: grep PATH → shell.grep_lines(input, …) → matched lines
   ▼  stage 3: count     → input.lines().len()        → "1\n"
   │
   ▼
stdout (or -o file)
```

Pipelines are in-process: each stage's returned string becomes the next stage's
`input`. There are no OS pipes, no subprocesses and no concurrency; it is composition
of pure functions, which is what the userspace layer can honestly provide before a
process model exists.

### What is simulated, and what would turn each prototype into a kernel piece

| Prototype | Proves today | Needs to become a kernel piece |
|---|---|---|
| `allocs` | first-fit placement, split, coalesce, consistency invariant | raw memory over physical page frames, volatile page-table writes, a boot memory map |
| `ringbuf` | fixed-capacity FIFO with overwrite | MMIO/console memory, interrupt-safe producer/consumer, volatile access |
| `schedsim` | round-robin order, quantum accounting, completion ticks | a timer interrupt, context switching, per-task stacks, privilege transitions |
| `syscallsim` | dispatch-table shape, Linux syscall numbering, errno convention | raw `syscall` entry, user-memory access, a real process/FD table |

Until Blood can compile a freestanding image with inline assembly and unsafe/volatile
memory (see [../GAP_ANALYSIS.md](../GAP_ANALYSIS.md)), these stay userspace
simulations — the tests prove their logic, not a kernel.


---

## Phase 3 — multiprocessing kernel image (in progress, unreleased)

```
boot/boot.S  ──►  32-bit multiboot entry
                    │  zero .bss, identity page tables (2 MiB pages, 1 GiB),
                    │  PAE + SSE + OSXSAVE/AVX + GDT, ljmp to 64-bit
                    ▼
                 64-bit: stack, TLS block (FS base), call boundary init
                    │
                    ▼
boot/shim.c  ──►  bloodos_boot_init()   serial, IDT (0-31 + timer 32), PIC, PIT 100 Hz
                  thread table (slot 0 = shell, 16 KiB stacks), scheduling enabled
                  exception handlers → panic printer (vector/error/RIP/CR2)
                  bloodos_timer_isr → round-robin context switch every 5 ticks
                  bloodos_context_switch + bloodos_thread_trampoline (asm)
                  minimal libc symbols for the Blood runtime
                    │
                    ▼
kernel/src/kernel.blood  ──►  @export("bloodos_entry")
                               Console.puts("Hello from bloodOS!")
                               shell loop: read line → tokenize → dispatch
                               help · status · ticks · ps · spawn · kill · ls
                               vfs mkdir|write|read|list · echo · panic · halt
                               in-memory VFS (fixed 8-entry table, no heap)
```

| File | Layer | Language | Role |
|---|---|---|---|
| `boot/boot.S` | hardware boundary | asm | multiboot header, long-mode trampoline, page tables (U/S=1), GDT, TLS base, exception/timer/syscall stubs, context switch, thread trampoline, ring-3 enter/resume, demo user programs |
| `boot/shim.c` | hardware boundary | C | COM1 serial, QEMU exit, IDT/PIC/PIT, runtime GDT + TSS, syscall dispatcher (write, exit), panic and user-fault printers, thread table, minimal libc surface |
| `boot/linker.ld` | link layout | ld script | 1 MiB load address and section order |
| `kernel/src/kernel.blood` | kernel | Blood | entry, shell, command dispatch, in-memory VFS (published to the boundary), ps/spawn/kill/ticks/run/churn |
| `tools/build-kernel.sh` | tooling | shell | Blood staticlib + clang/lld link |
| `tools/build-iso.sh` | tooling | shell | GRUB multiboot ISO |
| `scripts/run-qemu.sh` | verification | shell | boots QEMU, drives ticks/spawn/ps/vfs/panic, asserts exit 35 |

The boundary is intentionally small and documented in [BOOT.md](BOOT.md); kernel
policy and the shell are Blood. Kernel data structures use fixed-size arrays — the
Blood heap is not usable inside the kernel yet.

Ring 3 runs as scheduler slots in per-process address spaces. Each process has its
own PML4/PDPT/user PD: `PDPT[0]` maps the shared kernel PD supervisor-only, `PDPT[1]`
maps one 2 MiB physical region at VA `0x40000000` with U/S=1. `sched_pick()` loads the
process CR3 and sets `TSS.rsp0` to the process's 16 KiB kernel stack. Processes run
with `IF=1` and are preempted by the PIT timer. Syscalls reach the same dispatcher
through a DPL3 `int 0x80` gate or through `syscall`/`sysret` (EFER.SCE, STAR, LSTAR,
SFMASK; GDT reordered so `sysret` loads CS=0x23 / SS=0x1B): `write`, `exit`, `ticks`,
`read`, `open`, `close`, `fork`, `exec`, `yield`. A per-slot capability mask
(`console=1`, `vfs=2`, `ticks=4`) is enforced per call; the dispatcher only accepts
CPL3 callers and validates user pointers. `fork` clones the 2 MiB region and page
tables into a free slot, `exec` installs a built-in program blob in the current
region, `open` serves hosted VFS files (published from the Blood shell) and the
built-in file table, and page-table pages are reclaimed on exit (`pt_owner`, `churn`).
A ring-3 exception kills the process slot (`USERFAULT`, status 139) and switches away;
kernel faults still panic.

`exec` parses a static ELF64 image (`user/init.S` is built at build time and
embedded as `init.elf` in the hosted VFS) or a built-in blob, copies argv/env to the
top of the user region and enters with `rdi=argc, rsi=argv, rdx=envp`. `fork` records
the parent and `wait(pid, &status)` yields until the child exits. The user FD surface
is `open` (O_CREAT), `read`, `write`, `close`, `readdir`, `unlink` over a hosted
VFS table (12 × 8 KiB). All user↔kernel transitions run `swapgs` against a per-CPU
`cpu_local` struct reached through `IA32_GS_BASE` (the shape SMP needs).

The user region is 512 × 4 KiB PTEs over a refcounted 16 MiB page pool; `fork`
write-protects the shared pages with a software `PTE_COW` bit and the `#PF` handler
resolves COW (the exception stub can now resume via `iretq`). The hosted VFS table is
two-way: the Blood shell publishes into it and reads/lists it back. Spinlocks guard the
page pool, page-table pool and hosted table.

SMP is live through the same boundary: `smp_init()` parses ACPI (RSDP -> XSDT/RSDT ->
MADT), enables x2APIC and sends INIT-SIPI-SIPI; `boot/ap_trampoline.S` (copied to
0x8000) walks an AP 16 -> 32 -> 64-bit and drops it into `ap_main`, which enables
x2APIC, marks the CPU online and idles. TLB shootdowns travel as fixed IPIs on vector
0x81 (`bloodos_ipi_isr` reloads CR3 and writes the x2APIC EOI); `cpus` reports online
state, BSP timer ticks, AP idle iterations and IPI counts. The run queue is still one
instance on the BSP.

Honest BLOCKED list: per-CPU scheduler instances (APs idle after bring-up), dynamic ELF
(PT_INTERP/relocations/ASLR), directories/persistent storage, byte-level quotas,
kernel-fault recovery, in-kernel Blood heap. See
[../GAP_ANALYSIS.md](../GAP_ANALYSIS.md) for the remaining Blood capability gaps.
