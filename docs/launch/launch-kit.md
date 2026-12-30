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

## v0.1.0 pre-release notes (copy-ready, NOT published)

Title: `bloodOS v0.1.0 — Phase 0 (experimental)`
Tag: `v0.1.0` → commit `aa91d75` (the Phase 0 tree) · check **Set as a pre-release** · do **not** check "latest".
Do **not** tag `main`: `main` contains unreleased Phase 1 work that is not part of v0.1.0.

Body (also stored as `docs/launch/v0.1.0-release-notes.md` for `--notes-file`):

```markdown
**bloodOS v0.1.0 — Phase 0 (experimental)**

The first milestone of bloodOS: the pure-Blood userspace layer that later phases will
build on. Written in Blood 0.0.26 only — no C, no Rust, no TypeScript, no Node, no FFI.

**This is not a kernel and it does not boot.** `bloodos info` prints `kernel        none`
on purpose. A bootable image is Phase 1 and is blocked on the Blood toolchain; see
GAP_ANALYSIS.md for exactly what is missing.

### What's in this release

- `bloodos` CLI: `version`, `info`, `env`, `path` (join/dirname/basename/ext/stem/normalize),
  `stat`, `ls`, `cat`, `wc`, `help`; flags `-h/--help`, `-V/--version`, `-o/--output <file>`.
- Six library modules with VM tests: `paths`, `args`, `envx`, `fileops`, `procinfo`, `version`.
- 13 VM tests passing; `blood check` and `blood lint src/` clean.
- Linux CI: check, lint, VM tests, native build, shell integration suite.

### What's next / what's blocked

- Phase 1: boot entry, physical memory, serial console — blocked on a freestanding target
  and inline assembly in Blood.
- Phase 2: interrupts, timer, keyboard, heap, in-memory filesystem.
- Phase 3: Linux ABI compatibility.
- Full list: GAP_ANALYSIS.md · coverage map: docs/SYSCALLS.md · roadmap: docs/ROADMAP.md.

Licence: MIT (original bloodOS code only; no Linux kernel code is included).
```

---

## Launch-day checklist (owner only)

Run only after the owner sends exactly `publish bloodOS at 2027-01-01 00:00:00`.

1. Confirm the exact phrase has been sent: `publish bloodOS at 2027-01-01 00:00:00`.
2. Verify CI is green on `main` (check, lint, VM tests, build, integration):
   `gh run list -R saboorsarem/bloodOS --limit 1 --json conclusion --jq '.[0].conclusion'` → `success`.
3. Flip visibility to public:
   `gh repo edit saboorsarem/bloodOS --visibility public --accept-visibility-change-consequences`.
4. Publish the v0.1.0 pre-release against the **Phase 0 commit** `aa91d75` (not `main`):
   `gh release create v0.1.0 aa91d75 -R saboorsarem/bloodOS --title "bloodOS v0.1.0 — Phase 0 (experimental)" --notes-file docs/launch/v0.1.0-release-notes.md --prerelease`.
   This creates tag `v0.1.0` at `aa91d75`; `main` stays ahead with Phase 1 unreleased.
5. Post on X from `x-post.md` (thread of three; link `https://github.com/saboorsarem/bloodOS`).
   Do not alter the "not a kernel" claim.
6. Post-flip check: open the repo and `docs/launch/` links in a logged-out browser; confirm
   `bloodos info`, README hero, and every relative link render. Pin the repo on the owner's
   GitHub profile if desired (`gh api -X PUT user/pinned_repositories/...` or via profile UI).
7. Do **not** create a v1.0 tag or any "bootable" / "kernel shipped" claim.
