#!/usr/bin/env bash
# Integration smoke test for the bloodOS CLI.
# Usage: bash tests/integration.sh [path-to-binary]
set -euo pipefail

BIN="${1:-./bloodos}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

if [ ! -x "$BIN" ]; then
  echo "FAIL: binary not found or not executable: $BIN" >&2
  exit 1
fi

OUT="target/integration"
rm -rf "$OUT"
mkdir -p "$OUT"

fail() { echo "FAIL: $*" >&2; exit 1; }
pass() { echo "ok - $*"; }
expect_fail() {
  local label="$1"; shift
  set +e
  "$@" > "$OUT/err.out" 2> "$OUT/err.txt"
  local rc=$?
  set -e
  [ "$rc" -ne 0 ] || fail "$label should have failed"
  [ -s "$OUT/err.txt" ] || fail "$label produced no stderr message"
}

# 1. Version strings
"$BIN" version > "$OUT/version.txt"
[ "$(cat "$OUT/version.txt")" = "bloodOS 0.1.0 (phase-1-dev)" ] || fail "unexpected version output: $(cat "$OUT/version.txt")"
"$BIN" --version > "$OUT/version-flag.txt"
"$BIN" -V > "$OUT/version-short.txt"
cmp -s "$OUT/version.txt" "$OUT/version-flag.txt" || fail "--version differs from version"
cmp -s "$OUT/version.txt" "$OUT/version-short.txt" || fail "-V differs from version"
pass "version strings"

# 2. Help
"$BIN" help > "$OUT/help.txt"
"$BIN" --help > "$OUT/help-flag.txt"
"$BIN" -h > "$OUT/help-short.txt"
cmp -s "$OUT/help.txt" "$OUT/help-flag.txt" || fail "--help differs from version"
cmp -s "$OUT/help.txt" "$OUT/help-short.txt" || fail "-h differs from version"
for needle in "USAGE:" "COMMANDS:" "OPTIONS:" "EXAMPLES:" "--output <value>" "not a bootable kernel" "vfs demo" "sched-sim" "syscall-sim" "shell [script]"; do
  grep -q -- "$needle" "$OUT/help.txt" || fail "help is missing: $needle"
done
pass "help text"

# 3. info reports the honest Phase 1 dev stage
"$BIN" info > "$OUT/info.txt"
grep -q '^bloodOS 0\.1\.0 (phase-1-dev)$' "$OUT/info.txt" || fail "info is missing the version line"
grep -q '^stage ' "$OUT/info.txt" || fail "info is missing the stage line"
grep -q 'not a bootable kernel' "$OUT/info.txt" || fail "info must state that this is not a kernel"
grep -q '^kernel        none' "$OUT/info.txt" || fail "info must state that no kernel is present"
grep -q '^toolchain     Blood 0\.0\.30$' "$OUT/info.txt" || fail "info is missing the toolchain line"
grep -q '^cwd ' "$OUT/info.txt" || fail "info is missing the cwd line"
pass "info keeps the claim honest"

# 4. env
"$BIN" env > "$OUT/env.txt"
grep -q '^PATH=' "$OUT/env.txt" || fail "env listing has no PATH"
[ "$("$BIN" env HOME)" = "${HOME:-}" ] || fail "env HOME does not match HOME"
expect_fail "env unset" "$BIN" env BLOODOS_DEFINITELY_UNSET_VAR
pass "env"

# 5. path operations
[ "$("$BIN" path join /etc bloodos)" = "/etc/bloodos" ] || fail "path join broke"
[ "$("$BIN" path join /etc/ bloodos)" = "/etc/bloodos" ] || fail "path join duplicated a separator"
[ "$("$BIN" path dirname /a/b/c.txt)" = "/a/b" ] || fail "path dirname broke"
[ "$("$BIN" path basename /a/b/c.txt)" = "c.txt" ] || fail "path basename broke"
[ "$("$BIN" path ext /a/b/c.txt)" = "txt" ] || fail "path ext broke"
[ "$("$BIN" path stem /a/b/c.txt)" = "c" ] || fail "path stem broke"
[ "$("$BIN" path normalize ./a//b/../c)" = "a/c" ] || fail "path normalize broke"
[ "$("$BIN" path normalize /a/b/../..)" = "/" ] || fail "path normalize did not stop at root"
expect_fail "path no args" "$BIN" path
expect_fail "path unknown op" "$BIN" path wobble x
grep -q 'unknown path operation' "$OUT/err.txt" || fail "unknown path operation message absent"
pass "path"

# 6. stat
SIZE="$(wc -c < package.blood | tr -d ' ')"
"$BIN" stat package.blood > "$OUT/stat.txt"
grep -q "^size $SIZE bytes" "$OUT/stat.txt" || fail "stat size wrong: $(cat "$OUT/stat.txt")"
expect_fail "stat missing" "$BIN" stat no-such-file.txt
grep -q 'missing: no-such-file.txt' "$OUT/err.txt" || fail "stat missing message absent"
pass "stat"

# 7. ls
"$BIN" ls > "$OUT/ls.txt"
grep -q 'package.blood' "$OUT/ls.txt" || fail "ls of the repo root has no package.blood"
grep -q 'src/' "$OUT/ls.txt" || fail "ls does not mark directories with a slash"
"$BIN" ls src > "$OUT/ls-src.txt"
grep -q 'args\.blood$' "$OUT/ls-src.txt" || fail "ls src has no modules"
expect_fail "ls missing" "$BIN" ls no-such-dir
pass "ls"

# 8. cat
"$BIN" cat package.blood > "$OUT/cat.txt"
cmp -s "$OUT/cat.txt" package.blood || fail "cat does not reproduce the file byte for byte"
expect_fail "cat missing" "$BIN" cat no-such-file.txt
grep -q 'cannot read' "$OUT/err.txt" || fail "cat missing-file message absent"
pass "cat"

# 9. wc
"$BIN" wc package.blood > "$OUT/wc.txt"
read -r LINES WORDS BYTES NAME < "$OUT/wc.txt"
[ "$NAME" = "package.blood" ] || fail "wc did not name the file: $(cat "$OUT/wc.txt")"
[ "$BYTES" = "$(wc -c < package.blood | tr -d ' ')" ] || fail "wc byte count is wrong"
[ "$LINES" = "$(wc -l < package.blood | tr -d ' ')" ] || fail "wc line count is wrong: $(cat "$OUT/wc.txt")"
[ "$WORDS" -gt 0 ] || fail "wc word count is zero"
pass "wc"

# 10. -o/--output redirects command output to a file
"$BIN" -o "$OUT/info-via-file.txt" info
grep -q "^bloodOS 0.1.0 (phase-1-dev)$" "$OUT/info-via-file.txt" || fail "-o did not write the info output"
"$BIN" --output "$OUT/version-via-file.txt" version
cmp -s "$OUT/version-via-file.txt" "$OUT/version.txt" || fail "--output did not write the version output"
pass "output redirection"

# 11. Phase 1: sysinfo
"$BIN" sysinfo > "$OUT/sysinfo.txt"
grep -q '^sysinfo ' "$OUT/sysinfo.txt" || fail "sysinfo header missing"
grep -q '^stage ' "$OUT/sysinfo.txt" || fail "sysinfo stage missing"
grep -q 'not a bootable kernel' "$OUT/sysinfo.txt" || fail "sysinfo must stay honest about the stage"
grep -q '^kernel        none' "$OUT/sysinfo.txt" || fail "sysinfo must state that no kernel is present"
grep -q '^path entries ' "$OUT/sysinfo.txt" || fail "sysinfo is missing path entries"
pass "sysinfo"

# 12. Phase 1: in-memory VFS demo
"$BIN" vfs demo > "$OUT/vfs.txt"
grep -q '^vfs demo ' "$OUT/vfs.txt" || fail "vfs demo header missing"
grep -q 'cat /etc/motd -> welcome to bloodOS' "$OUT/vfs.txt" || fail "vfs read failed"
grep -q 'checks: exists /etc/motd true is_dir /etc true' "$OUT/vfs.txt" || fail "vfs checks failed"
grep -q 'rm /var -> ok' "$OUT/vfs.txt" || fail "vfs remove failed"
pass "vfs demo"

# 13. Phase 1: process table demo
"$BIN" proc demo > "$OUT/proc.txt"
grep -q 'pid 1 ppid 0 state ready cwd / name init' "$OUT/proc.txt" || fail "proc init row missing"
grep -q 'pid 2 ppid 1 state running cwd /root name shell' "$OUT/proc.txt" || fail "proc shell row missing"
grep -q 'total 3 alive 2' "$OUT/proc.txt" || fail "proc totals wrong"
grep -q 'get 2 -> shell running' "$OUT/proc.txt" || fail "proc get failed"
grep -q 'reap 3 -> true; remaining 2' "$OUT/proc.txt" || fail "proc reap failed"
pass "proc demo"

# 14. Phase 1: allocator simulation
"$BIN" alloc-sim > "$OUT/alloc.txt"
grep -q 'alloc 16 -> 0' "$OUT/alloc.txt" || fail "alloc first block wrong"
grep -q 'alloc 8 -> 16' "$OUT/alloc.txt" || fail "alloc second block wrong"
grep -q 'free 16 -> ok' "$OUT/alloc.txt" || fail "free failed"
grep -q 'consistent true' "$OUT/alloc.txt" || fail "allocator is inconsistent"
pass "alloc-sim"

# 15. Phase 1: scheduler simulation
"$BIN" sched-sim 2 7 4 5 > "$OUT/sched.txt"
grep -q 'sched-sim quantum 2 tasks 3 pending 16' "$OUT/sched.txt" || fail "sched-sim header wrong"
grep -q 'finish pid 2 at tick 10' "$OUT/sched.txt" || fail "sched-sim finish order wrong (pid 2)"
grep -q 'finish pid 3 at tick 15' "$OUT/sched.txt" || fail "sched-sim finish order wrong (pid 3)"
grep -q 'finish pid 1 at tick 16' "$OUT/sched.txt" || fail "sched-sim finish order wrong (pid 1)"
grep -q 'total ticks 16' "$OUT/sched.txt" || fail "sched-sim total ticks wrong"
pass "sched-sim"

# 16. Phase 1: syscall dispatch simulation
"$BIN" syscall-sim > "$OUT/syscall.txt"
grep -q 'getpid -> ok 1' "$OUT/syscall.txt" || fail "syscall getpid wrong"
grep -q 'openat -> ok 3' "$OUT/syscall.txt" || fail "syscall openat wrong"
grep -q 'write fd 1 len 5 -> ok 5' "$OUT/syscall.txt" || fail "syscall write wrong"
grep -q 'read fd 0 len 8 -> ok 3' "$OUT/syscall.txt" || fail "syscall read wrong"
grep -q 'close fd 3 -> ok 0' "$OUT/syscall.txt" || fail "syscall close wrong"
grep -q 'unknown 999 -> error -38' "$OUT/syscall.txt" || fail "syscall ENOSYS wrong"
grep -q 'exit -> ok 0' "$OUT/syscall.txt" || fail "syscall exit wrong"
grep -q 'exited true' "$OUT/syscall.txt" || fail "syscall exited flag wrong"
pass "syscall-sim"

# 17. Phase 1: ring buffer demo
"$BIN" ring-sim > "$OUT/ring.txt"
grep -q 'ring-sim capacity 4' "$OUT/ring.txt" || fail "ring-sim header wrong"
grep -q 'write abcdef -> stored 4; len 4 full true' "$OUT/ring.txt" || fail "ring-sim write wrong"
grep -q 'peek -> 97' "$OUT/ring.txt" || fail "ring-sim peek wrong"
grep -q 'overwrite 65 -> len 4' "$OUT/ring.txt" || fail "ring-sim overwrite wrong"
grep -q 'drain -> 4 bytes; empty true' "$OUT/ring.txt" || fail "ring-sim drain wrong"
pass "ring-sim"

# 18. Phase 1: shell script and pipelines
cat > "$OUT/script.txt" <<'EOFSCRIPT'
# phase 1 shell script
version | count
env | grep PATH
path join /etc bloodos
EOFSCRIPT
"$BIN" shell "$OUT/script.txt" > "$OUT/shell.txt"
grep -q '^1$' "$OUT/shell.txt" || fail "shell pipeline count wrong"
grep -q '^PATH=' "$OUT/shell.txt" || fail "shell pipeline grep PATH missing"
grep -q '^/etc/bloodos$' "$OUT/shell.txt" || fail "shell direct command failed"
"$BIN" -c 'env | grep PATH | count' > "$OUT/shell-c.txt"
grep -qE '^[0-9]+$' "$OUT/shell-c.txt" || fail "-c pipeline did not print a count"
pass "shell and pipelines"

# 19. Error paths
expect_fail "unknown command" "$BIN" wobble
grep -q 'unknown command wobble' "$OUT/err.txt" || fail "unknown command message missing"
expect_fail "unknown option" "$BIN" --bogus info
expect_fail "missing option value" "$BIN" -o
set +e
"$BIN" > "$OUT/noargs.out" 2> "$OUT/noargs.err"
RC=$?
set -e
[ "$RC" -eq 0 ] || fail "running with no command should print help and exit 0"
grep -q 'COMMANDS:' "$OUT/noargs.out" || fail "no-command run printed no usage"
pass "error paths"

echo "All integration checks passed."
