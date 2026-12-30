# Known limitations and bugs — v0.1.0

Everything here is honest and observed, not hypothetical. "Workaround" means what the CLI does today; "blocked" means it cannot be fixed in Blood 0.0.28.

## Behaviour

### 1. `cwd` comes from the `PWD` environment variable
- **Where:** `procinfo.cwd`, printed by `bloodos info`.
- **What:** `std.sys.cwd()` needs the `std.sys.FsSys` capability, so `cwd` reads `PWD` instead.
- **Effect:** wrong if `PWD` is stale or unset (for example after a `cd` in a script that did not export it, or from a launcher that does not set it). An unset `PWD` prints an empty cwd.
- **Workaround:** `bloodos env PWD` shows the same value the CLI uses.
- **Status:** works as designed in Phase 0; will be replaced by a real `getcwd` when the service capability is wired.

### 2. Short flags cannot be combined
- **Where:** `args.parse`.
- **What:** `-hV` is rejected as an unknown option; `-h -V` works. Long flags accept both `--output file` and `--output=file`.
- **Effect:** cosmetic only; documented rather than fixed so the parser stays small.
- **Status:** by design.

### 3. `--` is the only way to pass a value that looks like an option
- `bloodos wc -- -weird-name.txt` works; `bloodos wc -weird-name.txt` is rejected as an unknown option.

### 4. `path normalize` is lexical, not filesystem-aware
- It collapses `.`, `..` and duplicate separators and stops at root (`/a/../..` → `/`).
- It does **not** resolve symlinks, does not check that the path exists and does not touch the filesystem. `bloodos path normalize` is a string operation.

### 5. `ls` sorts whatever the host returns
- The listing order is the host directory order, with directories marked by a trailing `/`. It is not sorted by name and there is no `-l`, `-a` or recursion flag.
- An unreadable directory fails with `cannot list: <path>` and exit code 1.

### 6. `wc` counts bytes, not characters
- `byte_count` counts UTF-8 bytes; `word_count` splits on ASCII whitespace only; `line_count` counts newline characters, so a final line without a trailing newline is not counted.
- No `-l`, `-w`, `-c` selection flags: the output is always `lines words bytes name`.

### 7. `stat` reports size only
- There is no type, mode, mtime or inode in the output — `size <n> bytes (<human>)` for an existing path, `missing: <path>` with exit code 1 otherwise.

### 8. `env` output order is host order
- `bloodos env` prints whatever order the environment block has. Not sorted, not stable across shells.

### 9. `info` prints volatile values
- `unix time` and `argv count` change between runs, so the output is intentionally not reproducible byte for byte (the integration test checks fields, not the whole file).

### 10. `--output` creates or truncates; no `--append`
- A failed command does not create the output file — the error goes to stderr and the exit code is 1.

## Toolchain limitations hit while building this

These are Blood 0.0.28 constraints, not bugs in bloodOS, recorded so the next phase does not rediscover them:

1. **No freestanding target.** Builds link the host C library and start a runtime; there is no bare-metal image and no custom entry point.
2. **No inline assembly or raw instruction emission.** No syscall stubs, no interrupt handlers, no page-table programming in pure Blood.
3. **No `no_std` mode or fixed-address linking.** See [../GAP_ANALYSIS.md](../GAP_ANALYSIS.md) for the full list and what would unblock Phase 1.
4. **Module paths use dots.** `bloodos.paths.join`, not `::`; a `::` path is rejected by the checker.
5. **`?` early-return needs a matching error type.** Cross-module errors have to be mapped in a `catch` block at the boundary (see `dispatch` in `src/main.blood`).
6. **Service-touching functions must declare `needs { … }`.** A helper that reads the environment cannot be called from a function that does not declare `std.sys.Env`.
7. **`Vec.pop()` returns a result.** It has to be caught or handled; the `normalize` loop rebuilds the stack instead of popping blindly.
8. **Passing a `view` to a `move` parameter needs `.clone()` or `move`.** This is where the first build of `main.blood` failed.

## Not a bug: what `bloodos` refuses to claim

- It does not call itself an operating system in any bootable sense: `info` prints `kernel        none`.
- There is no `uname`, no `mount`, no process control, no networking. Those belong to later phases and are listed as BLOCKED in [SYSCALLS.md](SYSCALLS.md).

## Phase 1 known limitations

1. **Simulations are not a kernel.** `allocs`, `ringbuf`, `schedsim` and
   `syscallsim` run as normal userspace code over owned memory. They prove logic and
   interface shape only; they do not touch page tables, interrupts or privileged
   instructions.
2. **`sysinfo` OS detection is env-based.** Blood 0.0.28 exposes no typed platform
   query, so `os` reads `OS`/`OSTYPE` and reports `unknown` when neither is set
   (common on Linux CI runners).
3. **Pipelines are in-process string composition.** `shell` / `-c` split on `|`,
   but a quoted argument containing `|` is still split; there is no escape syntax and
   no subprocess pipe. `grep`/`count` are the only stdin filters.
4. **VFS is flat and in-memory.** Paths are lexical; there are no permissions, no
   symlinks, no persistence and no host mount. Each CLI run starts from an empty tree.
5. **Scheduler simulation is single-queue round-robin** with a fixed quantum; there
   are no priorities, blocking states or preemption points.
6. **Syscall simulation has no pointers.** Paths and buffers cannot be passed as
   addresses; `openat` ignores its path argument and `read`/`write` count bytes
   only, because no raw register/user-memory ABI exists yet.
