# Syscall coverage map

bloodOS has no syscall table of its own yet. This file lists every host call Phase 0 makes, through which Blood standard-library service, and what that call needs to become in Phase 1–3. Statuses are one of:

- **SUPPORTED** — works today, on a normal host process.
- **BLOCKED** — cannot be built yet because Blood 0.0.28 lacks the required capability.
- **OUT OF SCOPE** — deliberately not part of bloodOS (at any phase listed).

## What Phase 0 actually calls

Every call below goes through `std.sys.*`, which Blood implements as a typed layer over the host C library (`std.os.Libc`). bloodOS declares no `extern` bindings of its own.

| Need | bloodOS module | Blood std API | Host path (indirect) | Linux syscall family it lands on | Status |
|---|---|---|---|---|---|
| Read an environment variable | `envx.get`, `envx.get_or`, `envx.is_set` | `std.sys.Env` | libc `getenv` | none — process environment is read from the initial stack block | SUPPORTED |
| List the environment | `envx.entries`, `envx.count` | `std.sys.Env` | libc `environ` | none — same stack block | SUPPORTED |
| Current directory | `procinfo.cwd` | `std.sys.Env` (`PWD`) | `getenv("PWD")` | none (host-side fallback; see [BUGS.md](BUGS.md) #1) | SUPPORTED (host fallback) |
| Wall-clock time | `procinfo.now_seconds` | `std.sys.Clock` | libc `clock_gettime(CLOCK_REALTIME)` | `clock_gettime` (228) | SUPPORTED |
| Does a path exist | `fileops.exists` | `std.sys.Fs` | `stat`/`lstat` | `newfstatat` (262) | SUPPORTED |
| File size | `fileops.size`, `stat` | `std.sys.Fs` | `stat`/`lstat` | `newfstatat` (262) | SUPPORTED |
| Read a file as text | `fileops.read_text`, `cat`, `wc` | `std.sys.Fs` | `openat` + `read` + `close` | `openat` (257), `read` (0), `close` (3) | SUPPORTED |
| Write a file (`--output`) | `fileops.write_text` | `std.sys.Fs` | `openat` + `write` + `close` | `openat` (257), `write` (1), `close` (3) | SUPPORTED |
| List a directory | `cmd_ls`, `ls` | `std.sys.Fs`, `std.fs_ops.walk_dir` | `openat` + `getdents64` | `openat` (257), `getdents64` (217) | SUPPORTED |
| Program arguments | `main.run` | `std.os.args()` | the `argc`/`argv` handed to `main` | none — set by the loader | SUPPORTED |
| Standard output | `main.out_text` | `std.sys.Stdio` | libc `write` | `write` (1) | SUPPORTED |
| Standard error | `main.err_text` | `std.sys.Stdio` | libc `write` | `write` (1) | SUPPORTED |
| Exit code | `main.main` | process exit | runtime `exit` | `exit_group` (231) | SUPPORTED |

Numbers in parentheses are the x86-64 Linux syscall numbers, given for orientation only — bloodOS does not issue them itself.

## What a bloodOS syscall layer (Phase 3) would have to implement

Grouped by the Linux ABI area, with the honest status for each today.

### Process and program

| Call | Purpose | Status |
|---|---|---|
| `exit_group` | end a process | BLOCKED — needs a kernel with processes (Phase 2) |
| `getpid` / `gettid` | identify a process | BLOCKED — same |
| `execve` | replace the program image | BLOCKED — needs an ELF loader |
| `fork` / `clone` | new address space and thread | BLOCKED — needs memory management and scheduling |
| `wait4` | collect a child's exit status | BLOCKED — same |
| `exit` (60) | legacy single-thread exit | BLOCKED — same as `exit_group` |

### Memory

| Call | Purpose | Status |
|---|---|---|
| `brk` | grow the data segment | BLOCKED — needs a page allocator (Phase 1) |
| `mmap` / `munmap` / `mprotect` | anonymous and file-backed mappings | BLOCKED — needs page tables |
| `mremap` | resize a mapping | BLOCKED — same |

### Filesystem

| Call | Purpose | Status |
|---|---|---|
| `openat` | open a path relative to a directory fd | BLOCKED — needs a VFS (Phase 2) |
| `read` / `write` / `close` | data transfer on a descriptor | BLOCKED — needs a descriptor table |
| `newfstatat` (`statx` on newer ABIs) | path metadata | BLOCKED — needs a VFS |
| `getdents64` | directory entries | BLOCKED — needs a VFS |
| `lseek` | reposition a descriptor | BLOCKED — needs a descriptor table |
| `mkdirat` / `unlinkat` / `renameat2` | mutation | BLOCKED — read-only VFS first (Phase 2) |

### Time

| Call | Purpose | Status |
|---|---|---|
| `clock_gettime` | monotonic and real time | BLOCKED — needs a timer tick (Phase 2); the host call works today |
| `nanosleep` | sleep | BLOCKED — needs a timer and a scheduler |

### Signals and process control

| Call | Purpose | Status |
|---|---|---|
| `rt_sigaction` / `rt_sigprocmask` / `rt_sigreturn` | signal delivery | BLOCKED — needs user-mode kernel frames (Phase 3) |
| `kill` / `tgkill` | send a signal | BLOCKED — same |
| `prctl`, `arch_prctl` | thread-local storage, process attributes | BLOCKED — same |

### Deliberately not planned

| Area | Why |
|---|---|
| `io_uring` | needs an async engine; out of scope for every phase listed |
| `bpf`, `perf_event_open` | out of scope |
| `socket`/`connect`/`recvmsg` (networking) | out of scope before Phase 3 is met |
| `futex` | needed only for a later, multi-threaded user model |
| `ptrace` | out of scope |

## Why almost everything is BLOCKED above

Three toolchain facts, none of them about design:

1. **No freestanding build.** Blood 0.0.28 emits binaries linked against the host C library; there is no way to produce an image that runs without an OS beneath it, so there is nothing for a syscall handler to run inside.
2. **No inline assembly.** A syscall entry stub, an interrupt gate and a context switch are assembly-level constructs; pure Blood has no construct for them, and the project will not ship C or assembler to get around that.
3. **No raw instruction emission.** There is no intrinsic to emit `syscall`, `int 0x80`, `sti`/`cli` or an `iretq`.

The full list of what Blood would need is in [../GAP_ANALYSIS.md](../GAP_ANALYSIS.md).

---

## Phase 1 — what changed in the coverage map

Phase 1 did not move any real syscall from BLOCKED to SUPPORTED: bloodOS still has no
kernel, so no syscall is issued by bloodOS itself. What Phase 1 adds is a
**userspace simulation** of the dispatch surface, in `src/syscallsim.blood`, so the
table shape and conventions can be tested before a kernel exists.

| Simulated call | Linux x86-64 nr | Simulation behaviour | Status in a real kernel |
|---|---|---|---|
| `read` | 0 | pops bytes from the simulated stdin ring (fd 0) | BLOCKED — needs process + FD table + user memory |
| `write` | 1 | counts bytes written to fd 1/2, updates a write counter | BLOCKED — same |
| `close` | 3 | frees a simulated descriptor (fd ≥ 3) | BLOCKED — same |
| `getpid` | 39 | returns the simulated init pid (1) | BLOCKED — needs a process table backing it |
| `exit` | 60 | marks the simulated process exited | BLOCKED — same |
| `clock_gettime` | 228 | returns advancing nanosecond counter | BLOCKED — needs a timer tick |
| `openat` | 257 | allocates the next free descriptor ≥ 3 | BLOCKED — needs a path/VFS layer |
| unknown number | — | returns `-ENOSYS` (-38) | BLOCKED — same |

The simulator returns the errno-shaped errors `EPERM`, `EBADF`, `ENOENT`, `EINVAL`,
`EAGAIN`, `ENOSYS` so the dispatch contract is exercised in VM tests. It does not
issue a `syscall` instruction, does not touch user memory and does not run privileged
code. Pointer-bearing arguments (paths, buffers) are placeholders until Blood has a
raw syscall ABI.

Pipes in `bloodos shell` / `-c` are **in-process string composition**, not the
`pipe`/`pipe2` syscalls: each stage's output text becomes the next stage's input.
