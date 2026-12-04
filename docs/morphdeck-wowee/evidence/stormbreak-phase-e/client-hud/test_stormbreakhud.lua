--[[ Deterministic off-client test harness for the Stormbreak HUD parser/state.

The WoWee client bundles no Lua CLI, so this runs under a stock Lua 5.1 built
from extern/lua-5.1.5. It stubs the handful of WoW string globals the pure code
uses, loads Data/interface/framexml/stormbreakhud.lua (whose top level touches
no frame/clock API), and drives ParseFields / ApplyRecord / ApplyInfo /
CooldownLeft against fixed inputs and a fixed `now`. No frame is created.

Run:  lua test_stormbreakhud.lua
Pass prints STORMBREAK_HUD_TESTS_OK and exits 0; any failure exits 1.       ]]

-- WoW string globals used by the pure code.
strfind = string.find;
strsub  = string.sub;
strlen  = string.len;
format  = string.format;

-- Load the module under test (path relative to this file's directory).
local here = string.match(arg and arg[0] or "", "^(.*[/\\])") or "";
dofile(here .. "../stormbreakhud.lua");

local passed, failed = 0, 0;
local function check(name, cond)
	if cond then
		passed = passed + 1;
	else
		failed = failed + 1;
		print("FAIL: " .. name);
	end
end
local function eq(name, got, want)
	check(name .. " (got " .. tostring(got) .. ", want " .. tostring(want) .. ")", got == want);
end

-- --- ParseFields --------------------------------------------------------------
local f = StormbreakHUD_ParseFields("SBREC|v=1|phase=EMBER|rank=2|burst=18|targets=5");
check("parse returns table", f ~= nil);
eq("parse v", f.v, "1");
eq("parse phase", f.phase, "EMBER");
eq("parse rank", f.rank, "2");
eq("parse burst", f.burst, "18");
check("non-record is nil", StormbreakHUD_ParseFields("Stormbreak: Gale Arc hit") == nil);
check("nil input is nil", StormbreakHUD_ParseFields(nil) == nil);
-- Robust to a leading prefix on the system line.
local fp = StormbreakHUD_ParseFields("[System] SBREC|v=1|phase=FIGHT|radius=60");
eq("prefix-tolerant phase", fp and fp.phase, "FIGHT");

-- --- Lifecycle: FIGHT / HELLO / LOADOUT ---------------------------------------
local s = StormbreakHUD_NewState();
eq("fresh not active", s.active, false);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 100);
eq("FIGHT active", s.active, true);
eq("FIGHT storm holding", s.storm, "holding");
eq("FIGHT hp default", s.hp, 100);
eq("FIGHT radius", s.radius, 60);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=HELLO|proto=1|abilities=galearc,ember,dew,root|cost=0", 100);
eq("HELLO proto", s.proto, 1);

StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=LOADOUT|slot0=galearc:1|slot1=ember:3", 100);
eq("loadout gale equipped", s.slots.galearc.equipped, true);
eq("loadout gale rank", s.slots.galearc.rank, 1);
eq("loadout ember equipped", s.slots.ember.equipped, true);
eq("loadout ember rank", s.slots.ember.rank, 3);
eq("loadout dew not equipped", s.slots.dew.equipped, false);
eq("loadout root not equipped", s.slots.root.equipped, false);

-- Re-loadout replaces the set deterministically.
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=LOADOUT|slot0=galearc:2|slot1=dew:1", 100);
eq("reload ember cleared", s.slots.ember.equipped, false);
eq("reload dew equipped", s.slots.dew.equipped, true);
eq("reload gale rank2", s.slots.galearc.rank, 2);

-- --- Progression --------------------------------------------------------------
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=LEVELUP|level=2|xp=30|hp=112|maxhp=112|sg=5", 100);
eq("levelup level", s.level, 2);
eq("levelup hp", s.hp, 112);
eq("levelup maxhp", s.maxHp, 112);
eq("levelup sg", s.stormglass, 5);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=KILL|kind=gustling|xp=10|sg=8|remaining=4", 100);
eq("kill sg", s.stormglass, 8);
eq("kill remaining", s.remaining, 4);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=CACHE|xp=5|sg=12|remaining=4", 100);
eq("cache sg", s.stormglass, 12);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=MOTE|target=player|heal=25|real_hp=100|real_maxhp=112|remaining=4", 100);
eq("mote hp", s.hp, 100);
eq("mote maxhp", s.maxHp, 112);

-- --- Abilities: cooldowns + shield --------------------------------------------
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=DEW|rank=1|shield=30|dur_ms=4000", 200);
eq("dew shield", s.shield, 30);
check("dew cooldown started", s.slots.dew.cdStart == 200 and s.slots.dew.cdDur == 10);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=ABSORB|absorbed=10|shield_left=20", 201);
eq("absorb shield_left", s.shield, 20);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=DEWEND|shield_left=0", 205);
eq("dewend clears shield", s.shield, 0);

StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=EMBER|rank=1|burst=18|targets=5|radius=30", 210);
check("ember cooldown started", s.slots.ember.cdStart == 210);
eq("ember cd dur", s.slots.ember.cdDur, 7);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=ROOT|rank=1|dmg=10|slow_rate=0.55|dur_ms=2500|targets=1", 215);
eq("root cd dur", s.slots.root.cdDur, 8);

-- A BOT cast must never touch the player's cooldown/shield.
local sb = StormbreakHUD_NewState();
StormbreakHUD_ApplyRecord(sb, "SBREC|v=1|phase=FIGHT|radius=60", 0);
StormbreakHUD_ApplyRecord(sb, "SBREC|v=1|phase=EMBER|owner=bot|slot=3|rank=1|burst=18|targets=2|radius=30", 5);
eq("bot ember no player cd", sb.slots.ember.cdStart, 0);
StormbreakHUD_ApplyRecord(sb, "SBREC|v=1|phase=DEW|owner=bot|slot=3|rank=1|shield=30|dur_ms=4000", 6);
eq("bot dew no player shield", sb.shield, 0);
-- A BOT kill reports the rival's own Stormglass (owner=bot|sg=..); it must not
-- overwrite the player's total, but the shared `remaining` count may refresh.
StormbreakHUD_ApplyRecord(sb, "SBREC|v=1|phase=KILL|kind=gustling|xp=10|sg=8|remaining=5", 7);
eq("player kill sets sg", sb.stormglass, 8);
StormbreakHUD_ApplyRecord(sb, "SBREC|v=1|phase=KILL|owner=bot|slot=3|kind=normal|level=2|xp=4|sg=99|remaining=4", 8);
eq("bot kill keeps player sg", sb.stormglass, 8);
eq("bot kill refreshes remaining", sb.remaining, 4);

-- --- Cooldown math ------------------------------------------------------------
eq("cd left full", StormbreakHUD_CooldownLeft(s, "ember", 210), 7);
eq("cd left partway", StormbreakHUD_CooldownLeft(s, "ember", 214), 3);
eq("cd left expired", StormbreakHUD_CooldownLeft(s, "ember", 220), 0);
eq("cd left after expiry", StormbreakHUD_CooldownLeft(s, "ember", 999), 0);

-- --- Storm + results ----------------------------------------------------------
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=SHRINK|radius=45", 300);
eq("shrink storm closing", s.storm, "closing");
eq("shrink radius", s.radius, 45);
StormbreakHUD_ApplyRecord(s, "SBREC|v=1|phase=VICTORY|radius=20", 400);
eq("victory result", s.result, "VICTORY");

local sd = StormbreakHUD_NewState();
StormbreakHUD_ApplyRecord(sd, "SBREC|v=1|phase=DEFEAT|radius=30", 10);
eq("defeat result", sd.result, "DEFEAT");
StormbreakHUD_ApplyRecord(sd, "SBREC|v=1|phase=FORFEIT|reason=reconnect", 11);
eq("forfeit result", sd.result, "FORFEIT");
eq("forfeit not active", sd.active, false);

-- --- Version safety -----------------------------------------------------------
local sv = StormbreakHUD_NewState();
StormbreakHUD_ApplyRecord(sv, "SBREC|v=1|phase=FIGHT|radius=60", 0);
StormbreakHUD_ApplyRecord(sv, "SBREC|v=1|phase=LEVELUP|level=3|xp=60|hp=124|maxhp=124|sg=1", 0);
eq("pre-mismatch level", sv.level, 3);
-- A future-version record is refused: mismatch flag set, gameplay unchanged.
StormbreakHUD_ApplyRecord(sv, "SBREC|v=2|phase=LEVELUP|level=9|xp=999|hp=500|maxhp=500|sg=99", 0);
eq("mismatch flagged", sv.versionMismatch, true);
eq("mismatch did not apply level", sv.level, 3);
eq("mismatch records proto", sv.proto, 2);
-- A compatible record clears the flag again.
StormbreakHUD_ApplyRecord(sv, "SBREC|v=1|phase=LEVELUP|level=4|xp=105|hp=136|maxhp=136|sg=2", 0);
eq("mismatch cleared", sv.versionMismatch, false);
eq("recovered level", sv.level, 4);

-- --- UI_INFO (area-trigger) cues ----------------------------------------------
local si = StormbreakHUD_NewState();
StormbreakHUD_ApplyRecord(si, "SBREC|v=1|phase=FIGHT|radius=60", 0);
check("gale info cast", StormbreakHUD_ApplyInfo(si, "Gale Arc R1 - 24", 50) == true);
check("gale cooldown started", si.slots.galearc.cdStart == 50 and si.slots.galearc.cdDur == 5);
-- The cooldown-remaining line ("Gale Arc - 4.5s") must NOT re-arm the cooldown.
check("gale cooldown line ignored", StormbreakHUD_ApplyInfo(si, "Gale Arc - 4.5s", 60) == false);
eq("gale cd unchanged", si.slots.galearc.cdStart, 50);
check("storm burn warning", StormbreakHUD_ApplyInfo(si, "The storm burns!", 70) == true);
check("outside window set", si.outsideUntil > 70);
check("countdown parsed", StormbreakHUD_ApplyInfo(si, "Stormbreak - 3", 80) == true);
eq("countdown value", si.countdown, 3);
check("fight cue", StormbreakHUD_ApplyInfo(si, "FIGHT!", 81) == true);
eq("fight countdown zero", si.countdown, 0);
check("unrelated info ignored", StormbreakHUD_ApplyInfo(si, "Welcome to WoWee", 82) == false);

-- --- Summary ------------------------------------------------------------------
print(format("Stormbreak HUD tests: %d passed, %d failed", passed, failed));
if failed == 0 then
	print("STORMBREAK_HUD_TESTS_OK");
	os.exit(0);
else
	os.exit(1);
end
