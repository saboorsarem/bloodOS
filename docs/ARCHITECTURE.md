# Architecture — bloodOS v0.1.0 (Phase 0)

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

Blood 0.0.26 targets Linux, macOS, Windows and wasm32 and produces binaries linked against the host C library. It has no `no_std` mode, no inline assembly and no way to emit a bare-metal image. A "kernel" written today would either violate the pure-Blood rule (dropping to C or assembler) or be a lie. See [../GAP_ANALYSIS.md](../GAP_ANALYSIS.md) for the precise list of missing features and [SYSCALLS.md](SYSCALLS.md) for the host calls in use.
