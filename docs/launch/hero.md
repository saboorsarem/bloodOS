# hero.md — launch hero copy (draft, unpublished)

## One line

**bloodOS — an operating system being written in Blood, starting with the part that can exist today: the userspace layer.**

## Two-line version

A phased project that builds toward a kernel without pretending the kernel is here.
Phase 0 ships a pure-Blood CLI and six tested library modules — and says out loud what still blocks the boot.

## README hero block

```html
<h1 align="center">bloodOS — Phase 0</h1>

<p align="center">
  A pure-Blood userspace layer on the road to a kernel.<br>
  <strong>Not a kernel. Does not boot.</strong> Says so in <code>bloodos info</code>.
</p>

<p align="center">
  <a href="#quick-start">Quick start</a> ·
  <a href="docs/ROADMAP.md">Roadmap</a> ·
  <a href="GAP_ANALYSIS.md">Gap analysis</a> ·
  <a href="docs/SYSCALLS.md">Syscall coverage</a>
</p>
```

## Stat strip for the launch page

| | |
|---|---|
| Phase | 0 — userspace utilities |
| Language | Blood 0.0.28, 100 % |
| Dependencies | 0 |
| VM tests | 13 / 13 passing |
| Kernel | none — documented, not hidden |
| Licence | MIT |

## Headline options (pick one on the day)

1. **New Year with New Operating System** — planned launch title.
2. **An OS in Blood, starting with the truth**
3. **Phase 0 of an operating system that tells you what stopped it**

## What not to write

- Do not write "kernel", "bootable" or "operating system" without "Phase 0 / userspace layer" next to it.
- Do not write "syscalls implemented" — the table in `docs/SYSCALLS.md` is a target, not code.
- Do not write "Linux-compatible" — Phase 3 is a plan, not a feature.
