#!/usr/bin/env bash
# Integration smoke test for the bloodOS Phase 0 CLI.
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
cmp -s "$OUT/help.txt" "$OUT/help-flag.txt" || fail "--help differs from help"
cmp -s "$OUT/help.txt" "$OUT/help-short.txt" || fail "-h differs from help"
for needle in "USAGE:" "COMMANDS:" "OPTIONS:" "EXAMPLES:" "--output <value>" "not a bootable kernel"; do
  grep -q -- "$needle" "$OUT/help.txt" || fail "help is missing: $needle"
done
pass "help text"

# 3. info reports the honest Phase 0 stage
"$BIN" info > "$OUT/info.txt"
grep -q '^bloodOS 0\.1\.0 (phase-1-dev)$' "$OUT/info.txt" || fail "info is missing the version line"
grep -q '^stage ' "$OUT/info.txt" || fail "info is missing the stage line"
grep -q 'not a bootable kernel' "$OUT/info.txt" || fail "info must state that this is not a kernel"
grep -q '^kernel        none' "$OUT/info.txt" || fail "info must state that no kernel is present"
grep -q '^toolchain     Blood 0\.0\.26$' "$OUT/info.txt" || fail "info is missing the toolchain line"
grep -q '^cwd ' "$OUT/info.txt" || fail "info is missing the cwd line"
pass "info keeps the Phase 0 claim honest"

# 4. env
"$BIN" env > "$OUT/env.txt"
grep -q '^PATH=' "$OUT/env.txt" || fail "env listing has no PATH"
[ "$("$BIN" env HOME)" = "${HOME:-}" ] || fail "env HOME does not match HOME"
set +e
"$BIN" env BLOODOS_DEFINITELY_UNSET_VAR > "$OUT/env-missing.txt" 2> "$OUT/env-missing.err"
RC=$?
set -e
[ "$RC" -ne 0 ] || fail "env for an unset variable should fail"
[ -s "$OUT/env-missing.err" ] || fail "env for an unset variable printed no stderr message"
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
set +e
"$BIN" path > "$OUT/path-noargs.txt" 2> "$OUT/path-noargs.err"
RC=$?
set -e
[ "$RC" -ne 0 ] || fail "path with no arguments should fail"
set +e
"$BIN" path wobble x > "$OUT/path-unknown.txt" 2> "$OUT/path-unknown.err"
RC=$?
set -e
[ "$RC" -ne 0 ] || fail "path with an unknown operation should fail"
grep -q 'unknown path operation' "$OUT/path-unknown.err" || fail "unknown path operation message missing"
pass "path"

# 6. stat
"$BIN" stat package.blood > "$OUT/stat.txt"
grep -q '^size ' "$OUT/stat.txt" || fail "stat printed no size line"
EXPECTED_BYTES="$(wc -c < package.blood | tr -d ' ')"
grep -q "size ${EXPECTED_BYTES} bytes" "$OUT/stat.txt" || fail "stat size does not match wc -c: $(cat "$OUT/stat.txt")"
set +e
"$BIN" stat does-not-exist.txt > "$OUT/stat-missing.txt" 2> "$OUT/stat-missing.err"
RC=$?
set -e
[ "$RC" -ne 0 ] || fail "stat on a missing path should fail"
grep -q 'missing' "$OUT/stat-missing.err" || fail "missing stat message absent"
pass "stat"

# 7. ls
"$BIN" ls > "$OUT/ls.txt"
grep -q 'package.blood' "$OUT/ls.txt" || fail "ls of the repo root has no package.blood"
grep -q 'src/' "$OUT/ls.txt" || fail "ls does not mark directories with a slash"
"$BIN" ls src > "$OUT/ls-src.txt"
grep -q 'args\.blood$' "$OUT/ls-src.txt" || fail "ls src has no modules"
set +e
"$BIN" ls no-such-dir > "$OUT/ls-missing.txt" 2> "$OUT/ls-missing.err"
RC=$?
set -e
[ "$RC" -ne 0 ] || fail "ls on a missing directory should fail"
pass "ls"

# 8. cat
"$BIN" cat package.blood > "$OUT/cat.txt"
cmp -s "$OUT/cat.txt" package.blood || fail "cat does not reproduce the file byte for byte"
set +e
"$BIN" cat no-such-file.txt > "$OUT/cat-missing.txt" 2> "$OUT/cat-missing.err"
RC=$?
set -e
[ "$RC" -ne 0 ] || fail "cat on a missing file should fail"
grep -q 'cannot read' "$OUT/cat-missing.err" || fail "cat missing-file message absent"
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

# 10b. Phase 1: sysinfo
"$BIN" sysinfo > "$OUT/sysinfo.txt"
grep -q '^sysinfo ' "$OUT/sysinfo.txt" || fail "sysinfo header missing"
grep -q '^kernel        none' "$OUT/sysinfo.txt" || fail "sysinfo must state that no kernel is present"
grep -q 'not a bootable kernel' "$OUT/sysinfo.txt" || fail "sysinfo must stay honest about the stage"
grep -q '^path entries ' "$OUT/sysinfo.txt" || fail "sysinfo is missing path entries"
pass "sysinfo"

# 10c. Phase 1: in-memory VFS demo
"$BIN" vfs demo > "$OUT/vfs.txt"
grep -q '^vfs demo ' "$OUT/vfs.txt" || fail "vfs demo header missing"
grep -q 'cat /etc/motd -> welcome to bloodOS' "$OUT/vfs.txt" || fail "vfs read failed"
grep -q 'checks: exists /etc/motd true is_dir /etc true' "$OUT/vfs.txt" || fail "vfs checks failed"
grep -q 'rm /var -> ok' "$OUT/vfs.txt" || fail "vfs remove failed"
pass "vfs demo"

# 10d. Phase 1: process table demo
"$BIN" proc demo > "$OUT/proc.txt"
grep -q 'pid 1 ppid 0 state ready cwd / name init' "$OUT/proc.txt" || fail "proc init row missing"
grep -q 'pid 2 ppid 1 state running cwd /root name shell' "$OUT/proc.txt" || fail "proc shell row missing"
grep -q 'total 3 alive 2' "$OUT/proc.txt" || fail "proc totals wrong"
grep -q 'reap 3 -> true; remaining 2' "$OUT/proc.txt" || fail "proc reap failed"
pass "proc demo"

# 10e. Phase 1: allocator simulation
"$BIN" alloc-sim > "$OUT/alloc.txt"
grep -q 'alloc 16 -> 0' "$OUT/alloc.txt" || fail "alloc first block wrong"
grep -q 'alloc 8 -> 16' "$OUT/alloc.txt" || fail "alloc second block wrong"
grep -q 'free 16 -> ok' "$OUT/alloc.txt" || fail "free failed"
grep -q 'consistent true' "$OUT/alloc.txt" || fail "allocator is inconsistent"
pass "alloc-sim"

# 10f. Phase 1: scheduler simulation
"$BIN" sched-sim 2 7 4 5 > "$OUT/sched.txt"
grep -q 'sched-sim quantum 2 tasks 3 pending 16' "$OUT/sched.txt" || fail "sched-sim header wrong"
grep -q 'finish pid 2 at tick 10' "$OUT/sched.txt" || fail "sched-sim finish order wrong (pid 2)"
grep -q 'finish pid 3 at tick 15' "$OUT/sched.txt" || fail "sched-sim finish order wrong (pid 3)"
grep -q 'finish pid 1 at tick 16' "$OUT/sched.txt" || fail "sched-sim finish order wrong (pid 1)"
grep -q 'total ticks 16' "$OUT/sched.txt" || fail "sched-sim total ticks wrong"
pass "sched-sim"

# 10g. Phase 1: syscall dispatch simulation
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

# 10h. Phase 1: ring buffer demo
"$BIN" ring-sim > "$OUT/ring.txt"
grep -q 'ring-sim capacity 4' "$OUT/ring.txt" || fail "ring-sim header wrong"
grep -q 'write abcdef -> stored 4; len 4 full true' "$OUT/ring.txt" || fail "ring-sim write wrong"
grep -q 'peek -> 97' "$OUT/ring.txt" || fail "ring-sim peek wrong"
grep -q 'overwrite 65 -> len 4' "$OUT/ring.txt" || fail "ring-sim overwrite wrong"
grep -q 'drain -> 4 bytes; empty true' "$OUT/ring.txt" || fail "ring-sim drain wrong"
pass "ring-sim"

# 10i. Phase 1: shell script and pipelines
cat > "$OUT/script.txt" <<'EOFSCRIPT'
# phase 1 shell script
version | count
env | grep PATH
path join /etc bloodos
EOFSCRIPT
"$BIN" shell "$OUT/script.txt" > "$OUT/shell.txt"
grep -q '^1
expect_fail() {
  local label="$1"; shift
  set +e
  "$@" > "$OUT/err.out" 2> "$OUT/err.txt"
  local rc=$?
  set -e
  [ "$rc" -ne 0 ] || fail "$label should have failed"
  [ -s "$OUT/err.txt" ] || fail "$label produced no stderr message"
}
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
 "$OUT/shell.txt" || fail "shell pipeline count wrong"
grep -q '^PATH=' "$OUT/shell.txt" || fail "shell pipeline grep PATH missing"
grep -q '^/etc/bloodos
expect_fail() {
  local label="$1"; shift
  set +e
  "$@" > "$OUT/err.out" 2> "$OUT/err.txt"
  local rc=$?
  set -e
  [ "$rc" -ne 0 ] || fail "$label should have failed"
  [ -s "$OUT/err.txt" ] || fail "$label produced no stderr message"
}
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
 "$OUT/shell.txt" || fail "shell direct command failed"
"$BIN" -c 'env | grep PATH | count' > "$OUT/shell-c.txt"
grep -q '^1
expect_fail() {
  local label="$1"; shift
  set +e
  "$@" > "$OUT/err.out" 2> "$OUT/err.txt"
  local rc=$?
  set -e
  [ "$rc" -ne 0 ] || fail "$label should have failed"
  [ -s "$OUT/err.txt" ] || fail "$label produced no stderr message"
}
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
 "$OUT/shell-c.txt" || fail "-c pipeline wrong"
pass "shell and pipelines"

# 11. Error paths
expect_fail() {
  local label="$1"; shift
  set +e
  "$@" > "$OUT/err.out" 2> "$OUT/err.txt"
  local rc=$?
  set -e
  [ "$rc" -ne 0 ] || fail "$label should have failed"
  [ -s "$OUT/err.txt" ] || fail "$label produced no stderr message"
}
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
