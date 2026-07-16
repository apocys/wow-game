// Deterministic tests for the Stormbreak HUD record parser / state machine.
//
// These port the semantics of the contract-proven Lua harness
// Data/interface/framexml/tests/test_stormbreakhud.lua (71/71 assertions), which
// was itself verified field-by-field against the server emitter
// modules/mod-morphdeck/src/stormbreak/stormbreak_phase_a.cpp. The pure half
// takes `now` as a parameter, so no frame and no clock are involved.

#include <catch_amalgamated.hpp>

#include "game/stormbreak_record.hpp"

using namespace wowee::game::stormbreak;

// ── ParseFields ─────────────────────────────────────────────

TEST_CASE("ParseFields splits a record into fields", "[stormbreak]") {
    Fields f;
    REQUIRE(parseFields("SBREC|v=1|phase=EMBER|rank=2|burst=18|targets=5", f));
    CHECK(f["v"] == "1");
    CHECK(f["phase"] == "EMBER");
    CHECK(f["rank"] == "2");
    CHECK(f["burst"] == "18");
}

TEST_CASE("ParseFields rejects non-records", "[stormbreak]") {
    Fields f;
    CHECK_FALSE(parseFields("Stormbreak: Gale Arc hit", f));
    CHECK_FALSE(parseFields("", f));
}

TEST_CASE("ParseFields is tolerant of a leading prefix", "[stormbreak]") {
    Fields f;
    REQUIRE(parseFields("[System] SBREC|v=1|phase=FIGHT|radius=60", f));
    CHECK(f["phase"] == "FIGHT");
}

TEST_CASE("ParseFields stores a bare token as a flag", "[stormbreak]") {
    Fields f;
    REQUIRE(parseFields("SBREC|v=1|phase=FIGHT|sudden", f));
    REQUIRE(f.count("sudden") == 1);
    CHECK(f["sudden"].empty());
}

// ── Lifecycle: FIGHT / HELLO / LOADOUT ──────────────────────

TEST_CASE("Match lifecycle drives active/storm/loadout", "[stormbreak]") {
    State s;
    CHECK_FALSE(s.active);

    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 100);
    CHECK(s.active);
    CHECK(s.storm == Storm::Holding);
    CHECK(s.hp == 100);
    REQUIRE(s.radius.has_value());
    CHECK(*s.radius == Catch::Approx(60.0));

    applyRecord(s, "SBREC|v=1|phase=HELLO|proto=1|abilities=galearc,ember,dew,root|cost=0", 100);
    REQUIRE(s.proto.has_value());
    CHECK(*s.proto == 1);

    applyRecord(s, "SBREC|v=1|phase=LOADOUT|slot0=galearc:1|slot1=ember:3", 100);
    CHECK(s.slot(Family::GaleArc).equipped);
    CHECK(s.slot(Family::GaleArc).rank == 1);
    CHECK(s.slot(Family::Ember).equipped);
    CHECK(s.slot(Family::Ember).rank == 3);
    CHECK_FALSE(s.slot(Family::Dew).equipped);
    CHECK_FALSE(s.slot(Family::Root).equipped);

    // Re-loadout replaces the set deterministically.
    applyRecord(s, "SBREC|v=1|phase=LOADOUT|slot0=galearc:2|slot1=dew:1", 100);
    CHECK_FALSE(s.slot(Family::Ember).equipped);
    CHECK(s.slot(Family::Dew).equipped);
    CHECK(s.slot(Family::GaleArc).rank == 2);
}

TEST_CASE("FIGHT resets stale per-match progression", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 0);
    applyRecord(s, "SBREC|v=1|phase=LEVELUP|level=5|hp=50|maxhp=150|sg=42", 0);
    applyRecord(s, "SBREC|v=1|phase=DEW|rank=1|shield=30|dur_ms=4000", 0);
    applyRecord(s, "SBREC|v=1|phase=VICTORY|radius=20", 0);

    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 10);
    CHECK(s.result == Result::None);
    CHECK(s.hp == 100);
    CHECK(s.maxHp == 100);
    CHECK(s.level == 1);
    CHECK(s.stormglass == 0);
    CHECK(s.shield == 0);
    CHECK_FALSE(s.remaining.has_value());
    CHECK(s.storm == Storm::Holding);
    CHECK(s.slot(Family::Dew).cdDur == 0.0);
}

// ── Progression ─────────────────────────────────────────────

TEST_CASE("Progression records update level/hp/stormglass", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 100);

    applyRecord(s, "SBREC|v=1|phase=LEVELUP|level=2|xp=30|hp=112|maxhp=112|sg=5", 100);
    CHECK(s.level == 2);
    CHECK(s.hp == 112);
    CHECK(s.maxHp == 112);
    CHECK(s.stormglass == 5);

    applyRecord(s, "SBREC|v=1|phase=KILL|kind=gustling|xp=10|sg=8|remaining=4", 100);
    CHECK(s.stormglass == 8);
    REQUIRE(s.remaining.has_value());
    CHECK(*s.remaining == 4);

    applyRecord(s, "SBREC|v=1|phase=CACHE|xp=5|sg=12|remaining=4", 100);
    CHECK(s.stormglass == 12);

    applyRecord(s, "SBREC|v=1|phase=MOTE|target=player|heal=25|real_hp=100|real_maxhp=112|remaining=4", 100);
    CHECK(s.hp == 100);
    CHECK(s.maxHp == 112);
}

TEST_CASE("MOTE aimed at a bot leaves player HP alone", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 0);
    applyRecord(s, "SBREC|v=1|phase=MOTE|target=bot|heal=25|real_hp=7|real_maxhp=7|remaining=4", 0);
    CHECK(s.hp == 100);
    CHECK(s.maxHp == 100);
}

// ── Abilities: cooldowns + shield ───────────────────────────

TEST_CASE("Player casts arm cooldowns and the Dewguard shield", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 100);

    applyRecord(s, "SBREC|v=1|phase=DEW|rank=1|shield=30|dur_ms=4000", 200);
    CHECK(s.shield == 30);
    CHECK(s.slot(Family::Dew).cdStart == Catch::Approx(200.0));
    CHECK(s.slot(Family::Dew).cdDur == Catch::Approx(10.0));

    applyRecord(s, "SBREC|v=1|phase=ABSORB|absorbed=10|shield_left=20", 201);
    CHECK(s.shield == 20);

    applyRecord(s, "SBREC|v=1|phase=DEWEND|shield_left=0", 205);
    CHECK(s.shield == 0);

    applyRecord(s, "SBREC|v=1|phase=EMBER|rank=1|burst=18|targets=5|radius=30", 210);
    CHECK(s.slot(Family::Ember).cdStart == Catch::Approx(210.0));
    CHECK(s.slot(Family::Ember).cdDur == Catch::Approx(7.0));

    applyRecord(s, "SBREC|v=1|phase=ROOT|rank=1|dmg=10|slow_rate=0.55|dur_ms=2500|targets=1", 215);
    CHECK(s.slot(Family::Root).cdStart == Catch::Approx(215.0));
    CHECK(s.slot(Family::Root).cdDur == Catch::Approx(8.0));
}

TEST_CASE("Bot casts never touch the player's cooldowns, shield or Stormglass", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 0);

    applyRecord(s, "SBREC|v=1|phase=EMBER|owner=bot|slot=3|rank=1|burst=18|targets=2|radius=30", 5);
    CHECK(s.slot(Family::Ember).cdStart == Catch::Approx(0.0));
    CHECK(s.slot(Family::Ember).cdDur == Catch::Approx(0.0));

    applyRecord(s, "SBREC|v=1|phase=DEW|owner=bot|slot=3|rank=1|shield=30|dur_ms=4000", 6);
    CHECK(s.shield == 0);

    applyRecord(s, "SBREC|v=1|phase=ROOT|owner=bot|slot=3|rank=1|dmg=10|dur_ms=2500|targets=1", 6);
    CHECK(s.slot(Family::Root).cdDur == Catch::Approx(0.0));

    applyRecord(s, "SBREC|v=1|phase=DEWEND|owner=bot|shield_left=99", 6);
    CHECK(s.shield == 0);

    // A player kill sets Stormglass...
    applyRecord(s, "SBREC|v=1|phase=KILL|kind=gustling|xp=10|sg=8|remaining=5", 7);
    CHECK(s.stormglass == 8);
    // ...but a bot kill reports the RIVAL's own Stormglass and must not overwrite
    // the player's total. The shared `remaining` count may still refresh.
    applyRecord(s, "SBREC|v=1|phase=KILL|owner=bot|slot=3|kind=normal|level=2|xp=4|sg=99|remaining=4", 8);
    CHECK(s.stormglass == 8);
    REQUIRE(s.remaining.has_value());
    CHECK(*s.remaining == 4);
}

TEST_CASE("ABSORB is player-only and always authoritative", "[stormbreak]") {
    // The server emits ABSORB only for a player victim (victim->ToPlayer()), so it
    // carries no owner= and its shield_left is unconditional.
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 0);
    applyRecord(s, "SBREC|v=1|phase=DEW|rank=1|shield=30|dur_ms=4000", 0);
    applyRecord(s, "SBREC|v=1|phase=ABSORB|absorbed=10|shield_left=20", 1);
    CHECK(s.shield == 20);
}

// ── Cooldown math ───────────────────────────────────────────

TEST_CASE("CooldownLeft counts down and floors at zero", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 100);
    applyRecord(s, "SBREC|v=1|phase=EMBER|rank=1|burst=18|targets=5|radius=30", 210);

    CHECK(cooldownLeft(s, Family::Ember, 210) == Catch::Approx(7.0));
    CHECK(cooldownLeft(s, Family::Ember, 214) == Catch::Approx(3.0));
    CHECK(cooldownLeft(s, Family::Ember, 220) == Catch::Approx(0.0));
    CHECK(cooldownLeft(s, Family::Ember, 999) == Catch::Approx(0.0));
    // Never-cast family reads ready.
    CHECK(cooldownLeft(s, Family::Root, 210) == Catch::Approx(0.0));
}

// ── Storm + results ─────────────────────────────────────────

TEST_CASE("Storm shrink and results latch", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 100);

    applyRecord(s, "SBREC|v=1|phase=SHRINK|radius=45", 300);
    CHECK(s.storm == Storm::Closing);
    REQUIRE(s.radius.has_value());
    CHECK(*s.radius == Catch::Approx(45.0));

    applyRecord(s, "SBREC|v=1|phase=VICTORY|radius=20", 400);
    CHECK(s.result == Result::Victory);
}

TEST_CASE("Defeat and forfeit results", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=DEFEAT|radius=30", 10);
    CHECK(s.result == Result::Defeat);

    applyRecord(s, "SBREC|v=1|phase=FORFEIT|reason=reconnect", 11);
    CHECK(s.result == Result::Forfeit);
    CHECK_FALSE(s.active);
}

// ── Version safety ──────────────────────────────────────────

TEST_CASE("A version-mismatched record is refused and latches the banner", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 0);
    applyRecord(s, "SBREC|v=1|phase=LEVELUP|level=3|xp=60|hp=124|maxhp=124|sg=1", 0);
    CHECK(s.level == 3);

    // A future-version record is refused: mismatch flag set, gameplay unchanged.
    applyRecord(s, "SBREC|v=2|phase=LEVELUP|level=9|xp=999|hp=500|maxhp=500|sg=99", 0);
    CHECK(s.versionMismatch);
    CHECK(s.level == 3);
    CHECK(s.hp == 124);
    CHECK(s.stormglass == 1);
    REQUIRE(s.proto.has_value());
    CHECK(*s.proto == 2);

    // A compatible record clears the flag again.
    applyRecord(s, "SBREC|v=1|phase=LEVELUP|level=4|xp=105|hp=136|maxhp=136|sg=2", 0);
    CHECK_FALSE(s.versionMismatch);
    CHECK(s.level == 4);
}

TEST_CASE("A mismatch keeps the HUD visible so the failure is not silent", "[stormbreak]") {
    State s;
    CHECK_FALSE(shouldShow(s));
    applyRecord(s, "SBREC|v=2|phase=FIGHT|radius=60", 0);
    CHECK(s.versionMismatch);
    CHECK(shouldShow(s));
    CHECK_FALSE(s.active);  // refused: the mismatched record did not start a match
}

// ── UI_INFO (area-trigger) cues ─────────────────────────────

TEST_CASE("Area-trigger cues drive Gale Arc, the storm warning and countdown", "[stormbreak]") {
    State s;
    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 0);

    CHECK(applyInfo(s, "Gale Arc R1 - 24", 50));
    CHECK(s.slot(Family::GaleArc).cdStart == Catch::Approx(50.0));
    CHECK(s.slot(Family::GaleArc).cdDur == Catch::Approx(5.0));

    // The cooldown-remaining line ("Gale Arc - 4.5s") must NOT re-arm the cooldown.
    CHECK_FALSE(applyInfo(s, "Gale Arc - 4.5s", 60));
    CHECK(s.slot(Family::GaleArc).cdStart == Catch::Approx(50.0));

    CHECK(applyInfo(s, "The storm burns!", 70));
    CHECK(s.outsideUntil == Catch::Approx(70.0 + kOutsideWarnSeconds));

    CHECK(applyInfo(s, "Stormbreak - 3", 80));
    REQUIRE(s.countdown.has_value());
    CHECK(*s.countdown == 3);

    CHECK(applyInfo(s, "FIGHT!", 81));
    REQUIRE(s.countdown.has_value());
    CHECK(*s.countdown == 0);

    CHECK_FALSE(applyInfo(s, "Welcome to WoWee", 82));
    CHECK_FALSE(applyInfo(s, "Stormbreak: Gale Arc hit", 83));
}

// ── Feed filter ─────────────────────────────────────────────

TEST_CASE("isFeedLine admits records and cues, rejects ordinary chat", "[stormbreak]") {
    CHECK(isFeedLine("SBREC|v=1|phase=FIGHT|radius=60"));
    CHECK(isFeedLine("[System] SBREC|v=2|phase=FIGHT"));
    CHECK(isFeedLine("Gale Arc R1 - 24"));
    CHECK(isFeedLine("The storm burns!"));
    CHECK(isFeedLine("FIGHT!"));
    CHECK(isFeedLine("Stormbreak - 3"));

    CHECK_FALSE(isFeedLine("Welcome to WoWee"));
    CHECK_FALSE(isFeedLine("Stormbreak: Gale Arc hit"));
    CHECK_FALSE(isFeedLine(""));
    CHECK_FALSE(isFeedLine("LFG Deadmines"));
}

// ── Visibility ──────────────────────────────────────────────

TEST_CASE("HUD is hidden outside Stormbreak and shows across a match", "[stormbreak]") {
    State s;
    CHECK_FALSE(shouldShow(s));

    applyRecord(s, "SBREC|v=1|phase=HELLO|proto=1|cost=0", 0);
    CHECK(shouldShow(s));  // shows on HELLO

    applyRecord(s, "SBREC|v=1|phase=FIGHT|radius=60", 1);
    CHECK(shouldShow(s));

    // A result keeps the HUD up so the outcome is readable...
    applyRecord(s, "SBREC|v=1|phase=VICTORY|radius=20", 2);
    CHECK(shouldShow(s));

    // ...and a FORFEIT (return/disconnect) tears the match down but still reports.
    State f;
    applyRecord(f, "SBREC|v=1|phase=HELLO|proto=1|cost=0", 0);
    applyRecord(f, "SBREC|v=1|phase=FORFEIT|reason=reconnect", 1);
    CHECK_FALSE(f.active);
    CHECK(shouldShow(f));
}

// ── Family table ────────────────────────────────────────────

TEST_CASE("Family tags round-trip and mirror the server cooldowns", "[stormbreak]") {
    CHECK(familyFromTag("galearc") == Family::GaleArc);
    CHECK(familyFromTag("ember") == Family::Ember);
    CHECK(familyFromTag("dew") == Family::Dew);
    CHECK(familyFromTag("root") == Family::Root);
    CHECK_FALSE(familyFromTag("nope").has_value());
    CHECK_FALSE(familyFromTag("").has_value());

    CHECK(std::string(familyTag(Family::GaleArc)) == "galearc");
    CHECK(familyCooldownSeconds(Family::GaleArc) == Catch::Approx(5.0));
    CHECK(familyCooldownSeconds(Family::Ember) == Catch::Approx(7.0));
    CHECK(familyCooldownSeconds(Family::Dew) == Catch::Approx(10.0));
    CHECK(familyCooldownSeconds(Family::Root) == Catch::Approx(8.0));
}
