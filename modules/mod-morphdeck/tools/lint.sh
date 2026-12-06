#!/usr/bin/env bash
# MorphDeck module lint (SPEC-00 §6). Runs the real upstream codestyle scripts against a temporary mirror of the
# module (they only scan src/ and data/sql/updates/pending_db_* of the current directory), plus module-specific
# greps, the frozen-SQL guard and tools/check_ids.py.
#
# Usage (from anywhere; the repo root is derived from this file's location):
#   bash modules/mod-morphdeck/tools/lint.sh
# Env:
#   MORPHDECK_FROZEN_BASE  git ref the four applied SQL files must be byte-identical to (default: HEAD).
#                          CI passes the PR base sha.
#
# Every section runs; the script exits non-zero if any section failed. Read-only on the project repo: the only
# `git init`/`commit` happens inside a temporary directory that is deleted on exit.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
MODULE="$ROOT/modules/mod-morphdeck"
FROZEN_BASE="${MORPHDECK_FROZEN_BASE:-HEAD}"
FROZEN_FILES=(
  "modules/mod-morphdeck/data/sql/db-characters/2026_07_10_00_morphdeck_state.sql"
  "modules/mod-morphdeck/data/sql/db-world/2026_07_10_00_morphdeck_acore_string.sql"
  "modules/mod-morphdeck/data/sql/db-world/2026_07_10_01_morphdeck_purrli_world.sql"
  "modules/mod-morphdeck/data/sql/db-world/2026_07_12_00_morphdeck_purrli_level5.sql"
)

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

declare -a FAILED=()
declare -a PASSED=()

section() {
  printf '\n=== %s ===\n' "$1"
}

record() {
  # record <name> <status>
  if [[ "$2" -eq 0 ]]; then
    PASSED+=("$1")
    echo "--> $1: PASS"
  else
    FAILED+=("$1")
    echo "--> $1: FAIL"
  fi
}

is_frozen() {
  local rel="$1" f
  for f in "${FROZEN_FILES[@]}"; do
    [[ "$rel" == "$f" ]] && return 0
  done
  return 1
}

# 1. C++ codestyle (upstream codestyle-cpp.py) -------------------------------------------------------------------
section "C++ codestyle (apps/codestyle/codestyle-cpp.py)"
mkdir -p "$tmp/cpp/src/mod-morphdeck"
for dir in src tests; do
  if [[ -d "$MODULE/$dir" ]]; then
    cp -R "$MODULE/$dir/." "$tmp/cpp/src/mod-morphdeck/"
  fi
done
status=0
(cd "$tmp/cpp" && python3 "$ROOT/apps/codestyle/codestyle-cpp.py") || status=$?
record "cpp-codestyle" "$status"

# 2. SQL codestyle (upstream codestyle-sql.py) -------------------------------------------------------------------
section "SQL codestyle (apps/codestyle/codestyle-sql.py)"
mkdir -p "$tmp/sql/data/sql/updates/pending_db_world" "$tmp/sql/data/sql/updates/pending_db_characters"
copied=0
while IFS= read -r -d '' file; do
  rel="${file#"$ROOT"/}"
  if is_frozen "$rel"; then
    echo "skip (frozen, SPEC-00 §3.1): $rel"
    continue
  fi
  case "$rel" in
    */db-world/*) cp "$file" "$tmp/sql/data/sql/updates/pending_db_world/" ;;
    */db-characters/*) cp "$file" "$tmp/sql/data/sql/updates/pending_db_characters/" ;;
    *) echo "unexpected module SQL location: $rel"; FAILED+=("sql-location") ; continue ;;
  esac
  copied=$((copied + 1))
done < <(find "$MODULE/data/sql" -type f -name '*.sql' -print0 | sort -z)
echo "checking $copied module SQL file(s)"

# The linter runs `git fetch origin master` and `git diff origin/master`: give it a throwaway repo whose origin is
# itself, so it works offline and never touches the project repository.
git -C "$tmp/sql" init -q
git -C "$tmp/sql" -c user.name=morphdeck-lint -c user.email=lint@localhost -c commit.gpgsign=false \
  commit -q --allow-empty --no-verify -m "lint base"
git -C "$tmp/sql" branch -M master
git -C "$tmp/sql" remote add origin "$tmp/sql"

sql_out="$tmp/sql-lint.out"
(cd "$tmp/sql" && python3 "$ROOT/apps/codestyle/codestyle-sql.py") > "$sql_out" 2>&1 || true
status=0
python3 - "$sql_out" <<'PY' || status=$?
import re
import sys

lines = open(sys.argv[1], encoding='utf-8').read().splitlines()
SUPPRESS = re.compile(r'Entries from (creature_template|item_template|quest_template) should not be deleted')
SUMMARY_FAIL = '❌ Please fix the codestyle issues above.'
kept, skip_next, suppressed = [], False, 0
for line in lines:
    if skip_next:
        skip_next = False
        if line.startswith('If this error is intended'):
            continue
    if SUPPRESS.search(line):
        # Module-owned template rows are delete-then-insert by decision (SPEC-00 §3.3).
        suppressed += 1
        skip_next = True
        continue
    kept.append(line)

failed = False
for line in kept:
    print(line)
    if ('❌' in line or '❗' in line) and line.strip() != SUMMARY_FAIL:
        failed = True
summary = {}
for line in kept:
    m = re.match(r'^(.+?) : (Passed|Failed)$', line)
    if m:
        summary[m.group(1)] = m.group(2)
if 'Table engine check' not in summary:
    print('lint.sh: SQL linter did not print its summary (crashed?)')
    failed = True
for check, result in summary.items():
    if result == 'Failed' and check != 'INSERT & DELETE safety usage check':
        print(f'lint.sh: "{check}" failed')
        failed = True
print(f'lint.sh: suppressed {suppressed} template-delete message(s) (SPEC-00 §3.3)')
sys.exit(1 if failed else 0)
PY
record "sql-codestyle" "$status"

# 3. Module-specific greps (SPEC-00 §4, §5, §6.4) ------------------------------------------------------------------
# Matched against code only: comments are blanked first, so documentation may name the forbidden APIs.
section "Module greps"
status=0
python3 - "$MODULE" <<'PY' || status=$?
import pathlib
import re
import sys

module = pathlib.Path(sys.argv[1])
TOKENS = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|//[^\n]*|/\*.*?\*/', re.S)


def strip_comments(text):
    def repl(m):
        tok = m.group()
        if tok.startswith('//') or tok.startswith('/*'):
            return re.sub(r'[^\n]', ' ', tok)
        return tok
    return TOKENS.sub(repl, text)


DB_POOL = re.compile(r'\b(CharacterDatabase|WorldDatabase|LoginDatabase)\b')
UNSAFE_STRINGS = re.compile(r'\b(PSendModuleSysMessage|PGetParseModuleString)\b')
GET_COUNTER = re.compile(r'GetCounter\(\)')
DISPLAY_CALL = re.compile(r'LOG_(TRACE|DEBUG|INFO|WARN|ERROR|FATAL)|SendSysMessage|\bSend\(|Format\(|StringFormat')
SOURCES = ('.h', '.hpp', '.cpp', '.cc', '.inl')

bad = False


def report(path, n, msg, line):
    global bad
    bad = True
    print(f'{path}:{n}: {msg}: {line.strip()}')


for sub in ('src', 'tests'):
    base = module / sub
    if not base.is_dir():
        continue
    for path in sorted(base.rglob('*')):
        if not path.is_file() or path.suffix not in SOURCES:
            continue
        raw = path.read_text(encoding='utf-8')
        raw_lines = raw.splitlines()
        code_lines = strip_comments(raw).splitlines()
        is_db_tu = path.name == 'morphdeck_db.cpp'
        for n, (line, code) in enumerate(zip(raw_lines, code_lines), 1):
            if '\t' in line:
                report(path, n, 'tab character', line)
            if len(line) > 120:
                report(path, n, f'{len(line)} columns (max 120)', line)
            if sub != 'src':
                continue
            if not is_db_tu and DB_POOL.search(code):
                report(path, n, 'database pool used outside morphdeck_db.cpp (SPEC-00 §4.1.1)', line)
            if UNSAFE_STRINGS.search(code):
                report(path, n, 'unsafe module-string helper, use MorphDeck::Text/Send/Format (SPEC-00 §5)', line)
            if not is_db_tu and GET_COUNTER.search(code) and DISPLAY_CALL.search(code):
                report(path, n, 'GetCounter() in a display/log call, use GetGUID().ToString() (SPEC-00 §6.4)', line)
sys.exit(1 if bad else 0)
PY
record "module-greps" "$status"

# 4. Frozen SQL files must be byte-identical to the base ref (SPEC-00 §3.1) -----------------------------------------
section "Frozen SQL files vs $FROZEN_BASE"
status=0
for f in "${FROZEN_FILES[@]}"; do
  if ! git -C "$ROOT" cat-file -e "$FROZEN_BASE:$f" 2>/dev/null; then
    echo "missing at $FROZEN_BASE: $f"; status=1
  elif [[ ! -f "$ROOT/$f" ]]; then
    echo "deleted: $f"; status=1
  elif ! git -C "$ROOT" diff --quiet "$FROZEN_BASE" -- "$f"; then
    echo "MODIFIED (never edit an applied module SQL file): $f"; status=1
  else
    echo "unchanged: $f"
  fi
done
record "frozen-sql" "$status"

# 5. ID registry and string cross-check ----------------------------------------------------------------------------
section "tools/check_ids.py"
status=0
python3 "$MODULE/tools/check_ids.py" || status=$?
record "check-ids" "$status"

# Summary -----------------------------------------------------------------------------------------------------------
section "Summary"
echo "passed: ${PASSED[*]:-none}"
echo "failed: ${FAILED[*]:-none}"
if [[ ${#FAILED[@]} -gt 0 ]]; then
  exit 1
fi
echo "lint.sh: all checks passed"
