#!/usr/bin/env bash
# Read-only smoke test of a running AzerothCore + MorphDeck stack.
#
# Usage: deploy/smoke.sh [--expect M0|M1|M2]
#   Default --expect M0: M1/M2 content is checked if installed and skipped otherwise.
#   --expect M1 / M2: missing content of that milestone (and earlier) is a failure, not a skip.
#
# Exits non-zero on the first failure with a one-line reason. Changes nothing.
set -euo pipefail

# shellcheck source=deploy/lib.sh
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib.sh"

expect=0
while [[ $# -gt 0 ]]; do
  case "$1" in
    --expect)
      [[ $# -ge 2 ]] || die "--expect needs a value (M0, M1 or M2)"
      case "$2" in
        M0) expect=0 ;;
        M1) expect=1 ;;
        M2) expect=2 ;;
        *) die "--expect must be M0, M1 or M2 (got '$2')" ;;
      esac
      shift 2
      ;;
    -h|--help)
      sed -n '2,8p' "$0"
      exit 0
      ;;
    *) die "unknown argument: $1" ;;
  esac
done

WORLD="ac-worldserver"
MODULE_SQL="$REPO_ROOT/modules/mod-morphdeck/data/sql"

fail() {
  echo "SMOKE FAIL: $*" >&2
  exit 1
}

pass() {
  echo "  ok   $*"
}

# One query, tab-separated, no header. stdin is closed so `docker exec -i` cannot consume the caller's input.
db_query() {
  db_exec mysql -uroot -N -B -e "$1" </dev/null || fail "query failed: $1"
}

# expect_eq <check name> <sql> <expected output>
expect_eq() {
  local actual
  actual="$(db_query "$2")"
  [[ "$actual" == "$3" ]] || fail "$1: expected '$3', got '${actual//$'\n'/ | }'"
  pass "$1"
}

tmpdir="$(mktemp -d)"
trap 'rm -rf "$tmpdir"' EXIT

# ---------------------------------------------------------------------------
# 1. Containers
# ---------------------------------------------------------------------------
command -v docker >/dev/null 2>&1 || fail "docker is not installed or not on PATH"
for c in ac-database ac-authserver ac-worldserver; do
  container_running "$c" || fail "container $c is not running"
  pass "container $c running"
done
import_state="$(docker inspect -f '{{.State.Status}} {{.State.ExitCode}}' ac-db-import 2>/dev/null || true)"
[[ "$import_state" == "exited 0" ]] || fail "ac-db-import: expected 'exited 0', got '${import_state:-missing}'"
pass "ac-db-import exited 0"

# ---------------------------------------------------------------------------
# 2. Worldserver log of the CURRENT container start only (docker logs keeps earlier runs too).
# ---------------------------------------------------------------------------
started="$(docker inspect -f '{{.State.StartedAt}}' "$WORLD")"
log="$tmpdir/world.log"
# No fallback to the whole log: an earlier run's "World Initialized" must never satisfy the reopen gate.
docker logs --since "$started" "$WORLD" >"$log" 2>&1 \
  || fail "cannot read the current run's docker logs of $WORLD (docker logs --since $started failed)"
# Exact text: World.cpp `WORLD: World Initialized In {} Minutes {} Seconds`.
grep -q "World Initialized" "$log" || fail "worldserver log has no 'World Initialized' since $started"
pass "World Initialized"

# ---------------------------------------------------------------------------
# 3. Module loaded
# ---------------------------------------------------------------------------
# Config.cpp LoadModulesConfigs prints `Using modules configuration:` then `> <file>` per module config.
# CONFIG_FILE_LIST is generated at build time from compiled-in modules (modules/CMakeLists.txt), so this line
# proves mod-morphdeck is compiled into this worldserver binary.
if ! grep -q "> morphdeck.conf" "$log"; then
  # The file list is compiled in, so a failed open also proves the module is built in, but the operator skipped
  # the config copy (apps/docker/entrypoint.sh copies only *.conf.dist into env/dist/etc/modules/).
  if grep -q "Failed open file '[^']*modules/morphdeck.conf'" "$log"; then
    fail "mod-morphdeck is built in but env/dist/etc/modules/morphdeck.conf is missing (RUNBOOK §2 step 4)"
  fi
  fail "worldserver log does not list '> morphdeck.conf' (mod-morphdeck not built into this image?)"
fi
pass "module config morphdeck.conf loaded"

# Every module SQL file in this checkout must be recorded by name in the matching updates table (the updater stores
# the bare file name, state MODULE). A count would be fooled by extra or legacy rows; names are not.
check_module_files() {
  local db="$1" dir="$2" applied f base missing="" n=0
  applied="$(db_query "SELECT name FROM ${db}.updates WHERE state = 'MODULE'")"
  shopt -s nullglob
  for f in "$dir"/*.sql; do
    base="$(basename "$f")"
    [[ "$base" =~ ^[A-Za-z0-9_.-]+$ ]] || fail "unexpected module SQL file name: $f"
    n=$((n + 1))
    grep -qxF -- "$base" <<<"$applied" || missing="$missing $base"
  done
  shopt -u nullglob
  (( n > 0 )) || fail "no module SQL files found in $dir"
  [[ -z "$missing" ]] || fail "${db}.updates (state MODULE) lacks:$missing (rebuild/re-run ac-db-import?)"
  pass "${db}.updates records all $n module files of ${dir#"$REPO_ROOT"/} by name"
}
check_module_files acore_world "$MODULE_SQL/db-world"
check_module_files acore_characters "$MODULE_SQL/db-characters"

# ---------------------------------------------------------------------------
# 4. M0
# ---------------------------------------------------------------------------
expect_eq "M0 creature_template 900001 present" \
  "SELECT COUNT(*) FROM acore_world.creature_template WHERE entry = 900001" "1"
expect_eq "M0 retired creature_template 900000/910001 absent" \
  "SELECT COUNT(*) FROM acore_world.creature_template WHERE entry IN (900000, 910001)" "0"
expect_eq "M0 character_morphdeck_cards has no card_name column" \
  "SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = 'acore_characters'
     AND TABLE_NAME = 'character_morphdeck_cards' AND COLUMN_NAME = 'card_name'" "0"
expect_eq "M0 character_morphdeck_state.wind_curl_energy_ts exists" \
  "SELECT COUNT(*) FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = 'acore_characters'
     AND TABLE_NAME = 'character_morphdeck_state' AND COLUMN_NAME = 'wind_curl_energy_ts'" "1"

have_ids=" $(db_query "SELECT id FROM acore_world.module_string
  WHERE module = 'mod-morphdeck' AND id BETWEEN 1 AND 11 ORDER BY id" | tr '\n' ' ') "
missing=""
for id in 1 2 3 4 5 6 7 8 9 10 11; do
  [[ "$have_ids" == *" $id "* ]] || missing="$missing $id"
done
[[ -z "$missing" ]] || fail "M0 module_string (mod-morphdeck): missing ids:$missing"
pass "M0 module_string ids 1-11 present"

# Command security levels are enforced from this table (2026_12_06_02_morphdeck_command_help.sql).
expect_eq "M0 command security levels" \
  "SELECT CONCAT(name, '=', security) FROM acore_world.command
     WHERE name IN ('morphdeck', 'morphdeck status', 'morphdeck grant', 'morphdeck reset') ORDER BY name" \
  $'morphdeck=0\nmorphdeck grant=2\nmorphdeck reset=3\nmorphdeck status=0'

done_list="M0"

# ---------------------------------------------------------------------------
# 5. M1 (SPEC-M1 §6.3, verbatim)
# ---------------------------------------------------------------------------
m1_present="$(db_query "SELECT COUNT(*) FROM acore_world.quest_template WHERE ID = 900301")"
if [[ "$m1_present" == "0" ]]; then
  (( expect < 1 )) || fail "M1 content not installed (quest_template 900301 missing) but --expect M$expect"
  echo "  skip M1 content not installed, skipped"
else
  expect_eq "M1 creature_template 900002/900003" \
    "SELECT COUNT(*) FROM acore_world.creature_template WHERE entry IN (900002, 900003)" "2"
  # Exact spawn tuples (guid, entry, map), SPEC-00 guid registry. Sources: Purrli 9000001-3 (map 0) in
  # 2026_07_12_00_morphdeck_purrli_level5.sql; Purrli 9000004-6 (map 1), Wardens 9000020 (map 0) / 9000021 (map 1),
  # Thornbacks 9000030-34 (map 0) / 9000035-39 (map 1) in 2026_12_07_01_morphdeck_slice_spawns.sql.
  # Selecting every row with one of the entries OR a guid in the reserved range (SPEC-00 §2: 9000000-9099999)
  # catches missing, extra, moved-to-another-map and re-keyed spawns, not just a wrong total.
  expect_eq "M1 spawn tuples guid:entry:map (Purrli x6, Warden x2, Thornback x10)" \
    "SELECT CONCAT(guid, ':', id, ':', map) FROM acore_world.creature
       WHERE id IN (900001, 900002, 900003) OR guid BETWEEN 9000000 AND 9099999 ORDER BY guid" \
    "$(printf '%s\n' 9000001:900001:0 9000002:900001:0 9000003:900001:0 \
         9000004:900001:1 9000005:900001:1 9000006:900001:1 \
         9000020:900003:0 9000021:900003:1 \
         9000030:900002:0 9000031:900002:0 9000032:900002:0 9000033:900002:0 9000034:900002:0 \
         9000035:900002:1 9000036:900002:1 9000037:900002:1 9000038:900002:1 9000039:900002:1)"
  expect_eq "M1 creature_template_model rows for 900001/900002/900003" \
    "SELECT CONCAT(CreatureID, ':', Idx, ':', CreatureDisplayID) FROM acore_world.creature_template_model
       WHERE CreatureID IN (900001, 900002, 900003) ORDER BY CreatureID, Idx" \
    $'900001:0:5555\n900001:1:5556\n900001:2:5585\n900002:0:389\n900003:0:3033'
  expect_eq "M1 item_template 900201/900202" \
    "SELECT COUNT(*) FROM acore_world.item_template WHERE entry IN (900201, 900202)" "2"
  expect_eq "M1 quest 900301 required/reward items" \
    "SELECT RequiredItemId1, RewardItem1 FROM acore_world.quest_template WHERE ID = 900301" $'900201\t900202'
  expect_eq "M1 Warden starts 900301" \
    "SELECT COUNT(*) FROM acore_world.creature_queststarter WHERE id = 900003 AND quest = 900301" "1"
  expect_eq "M1 Warden ends 900301" \
    "SELECT COUNT(*) FROM acore_world.creature_questender WHERE id = 900003 AND quest = 900301" "1"
  expect_eq "M1 Thornback loot (Bramble Plate, 100 %, quest-only)" \
    "SELECT Item, Chance, QuestRequired FROM acore_world.creature_loot_template WHERE Entry = 900002" \
    $'900201\t100\t1'
  expect_eq "M1 Thornback lootid" \
    "SELECT lootid FROM acore_world.creature_template WHERE entry = 900002" "900002"
  expect_eq "M1 Warden gossip_menu_id" \
    "SELECT gossip_menu_id FROM acore_world.creature_template WHERE entry = 900003" "900400"
  expect_eq "M1 gossip_menu 900400 -> npc_text 900400" \
    "SELECT COUNT(*) FROM acore_world.gossip_menu gm JOIN acore_world.npc_text nt ON nt.ID = gm.TextID
       WHERE gm.MenuID = 900400 AND gm.TextID = 900400" "1"
  done_list="$done_list, M1"
fi

# ---------------------------------------------------------------------------
# 6. M2 (SPEC-M2 §9)
# ---------------------------------------------------------------------------
m2_present="$(db_query "SELECT COUNT(*) FROM acore_world.item_template WHERE entry = 900203")"
if [[ "$m2_present" == "0" ]]; then
  (( expect < 2 )) || fail "M2 content not installed (item_template 900203 missing) but --expect M$expect"
  echo "  skip M2 content not installed, skipped"
else
  # Stock spell 50216 "Zephyr": no other item uses it, so its per-spell cooldown cannot collide with Swiftness
  # Potion (2379) or any item (core cooldowns are keyed by spell id). Stock creatures trigger it via spell 50215;
  # the module charges energy only for casts from item 900203, so those are never charged (SPEC-M2 §2).
  expect_eq "M2 Wind Curl item spell/trigger/cooldown/category" \
    "SELECT spellid_1, spelltrigger_1, spellcooldown_1, spellcategory_1
       FROM acore_world.item_template WHERE entry = 900203" \
    $'50216\t0\t30000\t0'
  expect_eq "M2 Warden ScriptName" \
    "SELECT ScriptName FROM acore_world.creature_template WHERE entry = 900003" "npc_morphdeck_warden"
  expect_eq "M2 npc_text 900401 (deck page)" \
    "SELECT COUNT(*) FROM acore_world.npc_text WHERE ID = 900401" "1"
  # The deck page sends npc_text 900401 directly (no gossip_menu row). If a module file ever adds one, check it.
  if grep -qE "gossip_menu.*900401|\(900401, *900401\)" "$MODULE_SQL"/db-world/*.sql; then
    expect_eq "M2 gossip_menu 900401 -> npc_text 900401" \
      "SELECT COUNT(*) FROM acore_world.gossip_menu gm JOIN acore_world.npc_text nt ON nt.ID = gm.TextID
         WHERE gm.MenuID = 900401 AND gm.TextID = 900401" "1"
  fi
  expect_eq "M2 command 'morphdeck deck' security" \
    "SELECT security FROM acore_world.command WHERE name = 'morphdeck deck'" "0"
  expect_eq "M2 module_string ids (1-11, 20-23, 30-35)" \
    "SELECT GROUP_CONCAT(id ORDER BY id) FROM acore_world.module_string WHERE module = 'mod-morphdeck'" \
    "1,2,3,4,5,6,7,8,9,10,11,20,21,22,23,30,31,32,33,34,35"
  done_list="$done_list, M2"
fi

# ---------------------------------------------------------------------------
# 7. Error scan for MorphDeck IDs
# ---------------------------------------------------------------------------
# The console appender has no level prefix (Appender.Console flags 0), and most DB validation errors
# (LOG_ERROR "sql.sql", e.g. LootMgr "Table '...' Entry ...") contain neither "ERROR" nor "error". So error-level
# lines are taken from two sources:
#   a) Errors.log of the current run (Appender.Errors=2,2,0,Errors.log,w: error level and above, overwritten at
#      each start), read inside the container;
#   b) docker log lines containing ERROR/error or the console's red colour code (ESC[31, fatal/error).
errors="$tmpdir/errors.log"
# An unreadable Errors.log fails the gate: it is the only source for errors the console scan cannot see.
# shellcheck disable=SC2016
docker exec "$WORLD" sh -c 'f="${AC_LOGS_DIR:-/azerothcore/env/dist/logs}/Errors.log"; [ -r "$f" ] && cat "$f"' \
  >"$errors" </dev/null || fail "cannot read Errors.log of the current run inside $WORLD"
grep -E "ERROR|error|"$'\e'"\[31" "$log" >>"$errors" || true
id_re='(^|[^0-9])(9002(0[1-3])|90030[01]|9000(0[1-3])|9004(00|01))([^0-9]|$)'
if hits="$(grep -E "$id_re" "$errors")"; then
  fail "error-level log lines mention MorphDeck IDs: $(head -n 1 <<<"$hits" | sed $'s/\e\\[[0-9;]*m//g' | tr -d '\r' | cut -c1-200)"
fi
pass "no error-level log lines mention MorphDeck IDs"

echo "SMOKE OK ($done_list)"
