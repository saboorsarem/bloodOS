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
[ "$(cat "$OUT/version.txt")" = "bloodOS 0.1.0 (phase-0)" ] || fail "unexpected version output: $(cat "$OUT/version.txt")"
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
grep -q '^bloodOS 0\.1\.0 (phase-0)$' "$OUT/info.txt" || fail "info is missing the version line"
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
grep -q "^bloodOS 0.1.0 (phase-0)$" "$OUT/info-via-file.txt" || fail "-o did not write the info output"
"$BIN" --output "$OUT/version-via-file.txt" version
cmp -s "$OUT/version-via-file.txt" "$OUT/version.txt" || fail "--output did not write the version output"
pass "output redirection"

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
