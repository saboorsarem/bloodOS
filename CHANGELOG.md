# Changelog

All notable changes to bloodOS are recorded here. The project follows a phased plan
described in [docs/ROADMAP.md](docs/ROADMAP.md); versions below v1.0.0 are
**experimental** and carry no stability promise.

## [0.1.0] — 2026-12-31 — Phase 0 (experimental)

First milestone: the pure-Blood userspace layer that every later OS phase will reuse.
**Not a kernel, not bootable** — see [GAP_ANALYSIS.md](GAP_ANALYSIS.md) for what the
Blood 0.0.26 toolchain still lacks.

### Added

- **`bloodos` CLI** (pure Blood 0.0.26) with commands:
  `version`, `info`, `env`, `path join|dirname|basename|ext|stem|normalize`,
  `stat`, `ls`, `cat`, `wc`, `help`.
- **Global options:** `-h/--help`, `-V/--version`, `-o/--output <file>`.
- **Library modules** (each with VM tests):
  - `bloodos.paths` — lexical path handling, normalization, segment splitting.
  - `bloodos.args` — option specs, parsing, usage rendering.
  - `bloodos.envx` — environment lookup, fallback, sorted listing.
  - `bloodos.fileops` — exists/read/write/size and line/word/byte counts, size formatting.
  - `bloodos.procinfo` — process snapshot: cwd, argv count, env count, wall clock.
  - `bloodos.version` — version, stage, toolchain and licence constants.
- **Honest self-reporting:** `bloodos info` prints `kernel none` and the stage summary.
- **Linux CI** (`.github/workflows/linux.yml`): `blood check`, `blood lint src/`,
  `blood test --engine vm --all-reaching`, native build, and the shell integration
  suite on ubuntu-latest with Blood 0.0.26.
- **Documentation:** README, [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
  [docs/ROADMAP.md](docs/ROADMAP.md), [docs/SYSCALLS.md](docs/SYSCALLS.md),
  [docs/BUGS.md](docs/BUGS.md), [GAP_ANALYSIS.md](GAP_ANALYSIS.md).
- **Launch kit** under `docs/launch/`, kept private until the public flip.
- MIT licence, `package.blood` pinned to toolchain 0.0.26, zero dependencies.

### Notes

- 13 VM tests pass; `blood check` and `blood lint` are clean.
- Native linking needs a host C toolchain for the final link step (clang/lld on Linux).
- The repository is **private** until the owner announces the public flip.
