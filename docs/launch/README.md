# Launch assets — bloodOS v0.1.0

**Status: unpublished.** These files are drafts held in the repository. Nothing here may be posted, sent or made public until the publish phrase is given. The repository itself stays private until then.

Launch title: **New Year with New Operating System**

| File | What it is |
|---|---|
| [hero.md](hero.md) | the README hero block and one-line pitch |
| [x-post.md](x-post.md) | the short X post |
| [whats-real-next-blocked.md](whats-real-next-blocked.md) | the honest three-part explainer |

## The claim discipline

Every asset in this folder follows the same rules:

1. Say **Phase 0** and **userspace utilities** in the first two sentences.
2. Say "not a kernel, does not boot" explicitly — never imply a bootable OS.
3. Never claim a syscall ABI, a driver, or compatibility that does not exist in the tree.
4. Point at `GAP_ANALYSIS.md` when saying what is blocked, because that document is the proof.
5. No announcement, no tag, no public mirror before the publish phrase.

## Publish checklist (for the day, not now)

- [ ] The publish phrase has been given by the repository owner.
- [ ] `blood check`, `blood lint src/`, `blood test --engine vm --all-reaching` and `tests/integration.sh` are green on the default branch.
- [ ] The repo visibility is flipped to public **after** the phrase, not before.
- [ ] A `v0.1.0` tag and release are created against the **Phase 0 commit** `aa91d75` (not `main`), using `docs/launch/v0.1.0-release-notes.md` and marked pre-release.
- [ ] `main` (Phase 1, unreleased) is not tagged and not described as part of v0.1.0.
- [ ] The X post is published with the repository link.
- [ ] README hero is live on the public repo.

## Release blurb (v0.1.0)

> **bloodOS v0.1.0 — Phase 0.**
> Pure Blood 0.0.26 userspace utilities: a CLI plus six tested library modules (paths, args, env, file ops, process info, version).
> This is **not** a kernel and it does **not** boot. It is the layer a kernel will be built on, and the honest list of what the toolchain still lacks before that can start.
> MIT licensed. Zero dependencies. No C, no Rust, no FFI.
