# bloodOS launch kit — "New Year with New Operating System"

**HOLD — PRIVATE.** Nothing in this file is published until the owner explicitly says
`publish bloodOS at 2027-01-01 00:00:00`. Do not tag v1.0. Do not describe bloodOS as a
bootable kernel: Phase 0 is userspace software, not an OS image.

Planned flip: **2027-01-01 00:00:00 (Europe/Moscow)** — repository visibility changed
from private to public at that moment, v0.1.0 release published, launch post sent.

---

## README hero (already live in README.md)

> **A phased, pure-Blood operating-system project. Phase 0 ships userspace utilities —
> it is not a kernel and it does not boot.**

This framing stays unchanged whether the repo is private or public. The honesty is the
product.

---

## X launch post draft (short)

> New Year with New Operating System.
>
> I'm starting bloodOS: an operating system written in pure Blood, no C, no Rust, no FFI.
>
> Today it is not a kernel. v0.1.0 (Phase 0) is a real pure-Blood userspace layer —
> `bloodos` CLI + 6 tested library modules (paths, args, env, file ops, process info) +
> Linux CI.
>
> Phase 1 (boot) is blocked until Blood gains freestanding targets and inline asm.
> The gap analysis says exactly what's missing.
>
> Private today. Public 2027-01-01 00:00 MSK.
>
> https://github.com/saboorsarem/bloodOS

Character count is within a single post. Keep the "not a kernel" line — it is the point.

---

## What's real today / What's next / What's blocked

### What's real today (v0.1.0, Phase 0)

- A working `bloodos` binary built from 100 % Blood 0.0.26 sources.
- Nine commands: `version`, `info`, `env`, `path`, `stat`, `ls`, `cat`, `wc`, `help`.
- Six library modules with 13 VM tests, all passing; `blood check` and `blood lint` clean.
- Linux CI that type-checks, lints, tests, builds and runs a shell integration suite.
- Explicit self-reporting: `bloodos info` says `kernel none`.
- MIT licence, zero dependencies, no C/Rust/TS/Node/FFI.

### What's next

| Phase | Goal | When |
|---|---|---|
| 1 | Minimal kernel prototypes: boot path, serial console, physical page allocator | Blocked on toolchain — see below |
| 2 | Interrupts, timer, keyboard, heap, in-memory filesystem | After Phase 1 |
| 3 | Linux ABI compatibility for unmodified binaries | After Phase 2 |

### What's blocked

Blood 0.0.26 cannot yet express what an OS kernel requires:

- **No freestanding / bare-metal target** — only Linux, macOS, Windows and wasm32.
- **No inline assembly** — no boot stubs, descriptor-table loads, or `syscall` entry.
- **No custom entry point or linker-script control** — the runtime owns `main` and libc.
- **No volatile / raw pointer access** — cannot walk page tables or touch MMIO.
- **No raw syscall ABI** — every host call goes through typed `std.sys.*` services.

The full list, with what each future Blood release needs to add, is in
[GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

---

## Launch-day checklist (owner only)

1. Confirm the exact phrase has been sent: `publish bloodOS at 2027-01-01 00:00:00`.
2. Verify CI is green on `main` (check, lint, VM tests, build, integration).
3. Change repository visibility: Settings → General → Danger Zone → Change visibility → Public.
4. Publish the v0.1.0 release with `CHANGELOG.md` v0.1.0 notes; mark it **pre-release**.
5. Send the X post above; do not alter the "not a kernel" claim.
6. Do not create a v1.0 tag or any "bootable" claim.
