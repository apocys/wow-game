/* Stormbreak Arena — Phase A feasibility slice (memory-only). */
#include "Chat.h"
#include "CommandScript.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "TemporarySummon.h"
#include "WorldSession.h"
#include "stormbreak_ability.h"
#include "stormbreak_attribution.h"
#include "stormbreak_ledger.h"
#include "stormbreak_loadout.h"
#include "stormbreak_progression.h"
#include "stormbreak_protocol.h"
#include "stormbreak_reconnect.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <array>
#include <limits>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace Acore::ChatCommands;
using namespace std::chrono_literals;

namespace Stormbreak
{
constexpr uint32 ArenaMap = 44;
constexpr float ArenaX = 0.0f, ArenaY = 0.0f, ArenaZ = 20.0f, ArenaO = 0.0f;
constexpr uint32 BotEntry = 900100;
constexpr uint32 BoundaryEntry = 900101;
constexpr uint32 WispEntry = 900102;
constexpr uint32 BoundaryMarkerCount = 24;
constexpr uint32 RivalCount = 5;
// Protocol::ProtocolVersion is single-sourced in stormbreak_protocol.h (Protocol::ProtocolVersion) so the
// runtime and the unit tests read one wire version; the former local constant was relocated there.
constexpr std::array<std::array<float, 2>, RivalCount> RivalOffsets =
{{
    {{ 5.0f, 0.0f }},
    {{ -5.0f, 0.0f }},
    {{ 0.0f, 5.0f }},
    {{ 0.0f, -5.0f }},
    {{ 4.0f, 4.0f }}
}};
constexpr float InitialRadius = 30.0f;
constexpr float ShrunkRadius = 20.0f;
constexpr std::array<uint32, 3> GaleArcDamageByRank = {{ 24, 36, 48 }};
constexpr float GaleArcRange = 8.0f;
constexpr float GaleArcKnockback = 4.0f;
constexpr uint32 BoundaryDamage = 200;
constexpr float DodgeDistance = 5.0f;
constexpr uint32 DodgeIntervalMs = 10000;
constexpr uint32 WispCap = 3;
constexpr float WispSpawnRadius = 10.0f;
// Phase C Gate C4: summon-only neutral PvE pack. Twelve normals ring the arena at the
// outer radius; two elites sit opposite each other nearer the centre. Mobs are reactive —
// they engage only once the player attacks, so they never proximity-aggro on summon.
constexpr uint32 MarauderEntry = 900103;
constexpr uint32 WardenEntry = 900104;
constexpr uint32 PveNormalCount = 12;
constexpr float PveNormalRadius = 18.0f;
constexpr uint32 PveEliteCount = 2;
constexpr float PveEliteRadius = 6.0f;
constexpr uint32 PveNormalXp = 10;
constexpr uint32 PveNormalStormglass = 5;
constexpr uint32 PveEliteXp = 30;
constexpr uint32 PveEliteStormglass = 25;
// Phase C Gate C3: summon-only passive Stormglass caches arranged in a pentagon.
// Each is opened exactly once by a player standing within reach for its full reward.
constexpr uint32 CacheEntry = 900105;
constexpr uint32 CacheCount = 5;
constexpr float CacheSpawnRadius = 8.0f;
constexpr float CacheOpenRadius = 5.0f;
constexpr uint32 CacheXp = 15;
constexpr uint32 CacheStormglass = 20;
// Phase C Gate C5: summon-only passive Mending Motes. Three motes ring the centre; each
// is picked up exactly once by the nearest wounded target (player or rival bot) within
// reach and heals real Unit health, capped by GetMaxHealth — it never touches the model.
constexpr uint32 MoteEntry = 900106;
constexpr uint32 MoteCount = 3;
constexpr float MoteSpawnRadius = 6.0f;
constexpr float MotePickupRadius = 5.0f;
constexpr uint32 MoteHeal = 40;
// Match-only temporary contestant progression (Phase 3 Gate C1). Model numbers live in
// Stormbreak::Progression; they are session-scoped, not the player's persisted level/health.
constexpr uint32 LevelDamageBonus = 2;
// Phase C Gate C7: rival PvE combat enabler. A rival bot that has no current victim may,
// at a bounded cadence (never every tick), engage the nearest living PvE mob within
// EngageRange — but only while inside the storm's safe radius, so it never abandons player
// combat or chases a mob into the boundary. PvE mobs never scan; only rival bots (BotEntry)
// run the enabler, so pack neutrality is preserved.
constexpr float EngageRange = 8.0f;
constexpr uint32 EngageScanIntervalMs = 2000;

static bool IsPveMobEntry(uint32 entry)
{
    return entry == MarauderEntry || entry == WardenEntry;
}

struct PveMob
{
    ObjectGuid guid;
    bool elite;
};

struct State
{
    uint32 map;
    float x, y, z, o;
    std::array<ObjectGuid, RivalCount> bots{};
    std::vector<ObjectGuid> boundary;
    std::vector<ObjectGuid> wisps;
    std::vector<PveMob> pveMobs;
    std::vector<ObjectGuid> caches;
    std::vector<ObjectGuid> motes;
    float radius = 0.0f;
    uint32 generation = 1;
    bool ended = false;
    // Two-slot ranked ability loadout (Phase 4 Gate C9). Gale Arc lives in slot 0,
    // seeded to rank 1 on every StartMatch/replay so it is castable from t=0; wisp
    // shards rank it up via the pure Loadout model. Positioned here so HandleEnter's
    // aggregate initializer sets it with a `{}` element before lastCast.
    Loadout::Board loadout{};
    // Per-family last-cast timestamps (Phase 4 Gate C10), indexed by AbilitySpec::CooldownIndex
    // (GaleArc..Rootsnare -> 0..3). Each castable ability gates on its own cooldown, so Gale Arc's
    // 5 s and Ember Bloom's 7 s never share a timer. The `{}` element in HandleEnter's positional
    // aggregate still zero-inits every slot (epoch), exactly as the old single timestamp did.
    std::array<std::chrono::steady_clock::time_point, 4> lastCast{};
    // Dewguard absorb pool (Phase 4 Gate C11): soaks incoming player damage before HP via the
    // OnDamage module hook, then lapses. Declared after lastCast, so HandleEnter's positional
    // aggregate (which stops at lastCast) leaves it zero — no init-list change. CooldownMs(Dewguard)
    // (10 s) strictly exceeds DewguardDurationMs (4 s), so the player can never re-shield while one
    // is live; a single expiry closure guarded by generation suffices (no per-cast sequence needed).
    uint32 shield = 0;
    // Progression trailer — kept last so HandleEnter's positional aggregate
    // initializer leaves these at their fresh defaults. Do not insert members
    // above this line without updating that initializer.
    uint32 level = 1;
    uint32 xp = 0;
    uint32 hp = Progression::BaseMaxHp;
    uint32 maxHp = Progression::BaseMaxHp;
    uint32 stormglass = 0;
    // Six-slot owner-aware reward ledger (player = slot 0, rivals = slots 1..5). It
    // centralises owner validation, exact-once reward-token claims, and generation
    // invalidation. The player's fields above are retained as the record/HP mirror so
    // the existing SBREC output and Gale Arc damage bonus are preserved byte-for-byte;
    // the ledger is the additive authority that gates every reward and can credit a
    // rival bot owner. Default-initialised, so HandleEnter's positional aggregate
    // leaves it fresh — keep it in the trailer with the mirror fields.
    Ledger::Session ledger{};
    // Phase C Gate C7: PvE kill ownership captured at death time. RivalAI::JustDied resolves
    // the real killer to an owner slot and records mob GUID -> slot here; ConsumeDeadPveMobs
    // reads and erases it to credit that owner, then falls back to "no reward" when a mob
    // died with no recorded killer (unknown/environment). Default-initialised (empty), so
    // HandleEnter's positional aggregate leaves it fresh; replay/cleanup clear it.
    std::unordered_map<ObjectGuid, uint32> pveKillers{};
};

static std::unordered_map<ObjectGuid, State> Sessions;
static uint32 NextGeneration = 1;

static bool IsCurrent(ObjectGuid guid, uint32 generation)
{
    auto it = Sessions.find(guid);
    return it != Sessions.end() && it->second.generation == generation;
}

static void Countdown(ObjectGuid guid, uint32 generation, uint32 number)
{
    if (!IsCurrent(guid, generation))
        return;
    if (Player* player = ObjectAccessor::FindPlayer(guid))
    {
        if (number)
            player->GetSession()->SendAreaTriggerMessage("Stormbreak — {}", number);
        else
            player->GetSession()->SendAreaTriggerMessage("FIGHT!");
    }
}

static void BoundaryTick(ObjectGuid guid, uint32 generation)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.radius <= 0.0f ||
        it->second.ended)
        return;

    float dx = player->GetPositionX() - ArenaX;
    float dy = player->GetPositionY() - ArenaY;
    if (dx * dx + dy * dy > it->second.radius * it->second.radius)
    {
        player->GetSession()->SendAreaTriggerMessage("The storm burns!");
        player->EnvironmentalDamage(DAMAGE_FIRE, BoundaryDamage);
    }
    player->m_Events.AddEventAtOffset([guid, generation] { BoundaryTick(guid, generation); }, 2s);
}

static void SendRecord(Player* player, State const& state, char const* phase)
{
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase={}|radius={:.0f}", Protocol::ProtocolVersion, phase, state.radius);
}

static char const* AbilityTag(Loadout::Ability ability)
{
    switch (ability)
    {
        case Loadout::Ability::GaleArc:    return "galearc";
        case Loadout::Ability::EmberBloom: return "ember";
        case Loadout::Ability::Dewguard:   return "dew";
        case Loadout::Ability::Rootsnare:  return "root";
        default:                           return "none";
    }
}

// Human-facing ability name for the non-chat HUD (distinct from AbilityTag's lowercase machine tag).
static char const* AbilityLabel(Loadout::Ability ability)
{
    switch (ability)
    {
        case Loadout::Ability::GaleArc:    return "Gale Arc";
        case Loadout::Ability::EmberBloom: return "Ember Bloom";
        case Loadout::Ability::Dewguard:   return "Dewguard";
        case Loadout::Ability::Rootsnare:  return "Rootsnare";
        default:                           return "None";
    }
}

// Route transient, human-facing ability feedback through the already-rendered, non-chat area-trigger
// HUD seam (SMSG_AREA_TRIGGER_MESSAGE) — the same channel countdown / storm / level-up already use and
// the WoWee client already drains each frame. This is the AC-12 "HUD without relying on chat text" seam
// (Phase 4 Gate C12): the mode stays fully playable with the chat window closed. The structured SBREC
// chat records are unchanged and remain the additive machine/probe channel.
template <typename... Args>
static void SendHud(Player* player, char const* fmt, Args&&... args)
{
    player->GetSession()->SendAreaTriggerMessage(fmt, std::forward<Args>(args)...);
}

// Non-chat HUD mirror of the loadout: both slots' family + rank in one center-text line, so the
// selected families and their ranks are legible without chat. Called from SendLoadoutRecord, so every
// loadout emission (StartMatch, RANKUP, grant, status) carries the HUD line alongside the machine record.
static void SendLoadoutHud(Player* player, State const& state)
{
    Loadout::Slot const& slot0 = Loadout::SlotAt(state.loadout, 0);
    Loadout::Slot const& slot1 = Loadout::SlotAt(state.loadout, 1);
    SendHud(player, "Loadout: {} R{} / {} R{}", AbilityLabel(slot0.ability), slot0.rank,
        AbilityLabel(slot1.ability), slot1.rank);
}

// "Ready" cue, following DewguardExpireTick's guarded-closure idiom: resolve the caster (closure host)
// and bail when the player is gone, the session is missing, the match generation has moved on (a
// replay/leave silently drops it), or the match has ended. Presentation-only — it mutates no state and
// changes no mechanic, so it is permitted under the behavior-freeze. Stores GUIDs only; never reschedules.
static void AbilityReadyTick(ObjectGuid hostGuid, uint32 generation, Loadout::Ability family)
{
    Player* player = ObjectAccessor::FindPlayer(hostGuid);
    auto it = Sessions.find(hostGuid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;
    SendHud(player, "{} ready", AbilityLabel(family));
}

// Schedule the family's "ready" HUD cue at exactly its cooldown, so a successful cast tells the player
// when it comes back up. Because CooldownMs strictly exceeds every in-match recast opportunity, at most
// one cue per family is ever live; even a redundant cue would be harmless (presentation-only).
static void ScheduleReadyCue(Player* player, State const& state, Loadout::Ability family)
{
    ObjectGuid const hostGuid = player->GetGUID();
    uint32 const generation = state.generation;
    player->m_Events.AddEventAtOffset(
        [hostGuid, generation, family] { AbilityReadyTick(hostGuid, generation, family); },
        std::chrono::milliseconds(AbilitySpec::CooldownMs(family)));
}

// Version handshake (Phase 4 Gate C12; AC-07 "version records remain compatible", Gate C "stale/
// unsupported client behaviour is safe and explicit"): one additive, version-gated record naming the
// protocol version, the closed ability vocabulary, and the (free) Stormglass cost. Additive by
// construction — an older/other parser ignores an unknown phase — so it is forward/back compatible.
static void SendHandshake(Player* player)
{
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=HELLO|proto={}|abilities=galearc,ember,dew,root|cost={}",
        Protocol::ProtocolVersion, Protocol::ProtocolVersion, Protocol::AbilityCostStormglass);
}

// Additive client feedback (Phase 4 Gate C9): expose both loadout slots and their ranks
// as a versioned record. A new phase at v=1, consistent with the KILL/CACHE/MOTE additions;
// existing records are unchanged and unknown-phase records are ignored by older parsers.
static void SendLoadoutRecord(Player* player, State const& state)
{
    Loadout::Slot const& slot0 = Loadout::SlotAt(state.loadout, 0);
    Loadout::Slot const& slot1 = Loadout::SlotAt(state.loadout, 1);
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=LOADOUT|slot0={}:{}|slot1={}:{}", Protocol::ProtocolVersion,
        AbilityTag(slot0.ability), slot0.rank, AbilityTag(slot1.ability), slot1.rank);
    // Mirror the loadout to the non-chat HUD so selected families + ranks are legible without chat (C12).
    SendLoadoutHud(player, state);
}

// Seed a fresh loadout for the match: Gale Arc takes slot 0 at rank 1, so it is castable
// from t=0 before any shard is earned — byte-parity with the old galeArcRank=0 start.
static void SeedGaleArc(State& state)
{
    state.loadout = {};
    Loadout::ApplyShard(state.loadout, Loadout::Ability::GaleArc);
}

static void SendLevelUpRecord(Player* player, State const& state)
{
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=LEVELUP|level={}|xp={}|hp={}|maxhp={}|sg={}", Protocol::ProtocolVersion,
        state.level, state.xp, state.hp, state.maxHp, state.stormglass);
}

static void GrantExperience(Player* player, State& state, uint32 amount)
{
    if (amount == 0 || state.level >= Progression::LevelCap)
        return;

    // Drive the pure progression math on a model view of the state's numbers, resolving
    // one level-up at a time so each LEVELUP record reflects that level's HP snapshot.
    Progression::Model model{ state.level, state.xp, state.hp, state.maxHp };
    model.xp = Progression::SaturatingAdd(model.xp, amount);
    while (Progression::CanAdvance(model))
    {
        Progression::AdvanceOnce(model);
        state.level = model.level;
        state.xp = model.xp;
        state.hp = model.hp;
        state.maxHp = model.maxHp;
        SendLevelUpRecord(player, state);
        player->GetSession()->SendAreaTriggerMessage("Stormbreak — level {}!", state.level);
    }
    // Persist the accumulated XP even when no level-up occurred.
    state.xp = model.xp;
}

static void GrantStormglass(State& state, uint32 amount)
{
    // Saturating add so the Stormglass counter can never wrap around.
    if (state.stormglass > std::numeric_limits<uint32>::max() - amount)
        state.stormglass = std::numeric_limits<uint32>::max();
    else
        state.stormglass += amount;
}

// Gate a reward event through the six-slot ledger: validate the owner, claim the
// per-event token exactly once for the current generation, and tally the reward on
// the owner's ledger slot. Returns true only on a fresh, valid claim so callers
// apply their side effects (the player's record mirror and HUD output) exactly once.
// A stale generation, invalid owner, or already-claimed token returns false and
// mutates nothing.
static bool ClaimReward(State& state, uint64 tokenId, uint32 owner, uint32 xp, uint32 stormglass)
{
    Ledger::Token const token{ state.ledger.generation, tokenId };
    return Ledger::Claim(state.ledger, token, owner, Ledger::Reward{ xp, stormglass }) == Ledger::ClaimStatus::Granted;
}

static void ClearBoundary(Player* player, State& state)
{
    for (ObjectGuid markerGuid : state.boundary)
        if (Creature* marker = ObjectAccessor::GetCreature(*player, markerGuid))
            marker->DespawnOrUnsummon();
    state.boundary.clear();
}

static void RenderBoundary(Player* player, State& state)
{
    ClearBoundary(player, state);
    for (uint32 i = 0; i < BoundaryMarkerCount; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / BoundaryMarkerCount);
        if (Creature* marker = player->SummonCreature(BoundaryEntry, ArenaX + state.radius * std::cos(angle),
            ArenaY + state.radius * std::sin(angle), ArenaZ, angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.boundary.push_back(marker->GetGUID());
    }
}

static void EnsureWisps(Player* player, State& state)
{
    // Respawn below cap only; a failed summon simply leaves the flock short this pass.
    for (std::size_t i = state.wisps.size(); i < WispCap; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / WispCap);
        if (Creature* wisp = player->SummonCreature(WispEntry, ArenaX + WispSpawnRadius * std::cos(angle),
            ArenaY + WispSpawnRadius * std::sin(angle), ArenaZ, angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.wisps.push_back(wisp->GetGUID());
    }
}

static void ConsumeDeadWisps(Player* player, State& state)
{
    // Each dead or vanished wisp is consumed exactly once: it leaves the flock here and can
    // never be counted again, so a single death yields at most one Gale Arc rank.
    for (std::size_t i = 0; i < state.wisps.size();)
    {
        Creature* wisp = ObjectAccessor::GetCreature(*player, state.wisps[i]);
        if (wisp && wisp->IsAlive())
        {
            ++i;
            continue;
        }

        if (wisp)
            wisp->DespawnOrUnsummon();
        state.wisps.erase(state.wisps.begin() + i);

        Loadout::ShardResult const result = Loadout::ApplyShard(state.loadout, Loadout::Ability::GaleArc);
        if (result == Loadout::ShardResult::RankedUp || result == Loadout::ShardResult::Equipped)
        {
            SendRecord(player, state, "RANKUP");
            SendLoadoutRecord(player, state);
            player->GetSession()->SendAreaTriggerMessage("Gale Arc empowered!");
        }
    }
    EnsureWisps(player, state);
}

static void SummonPveMobs(Player* player, State& state)
{
    // Summon-only PvE pack: normals evenly ring the outer radius, elites sit opposite each
    // other nearer the centre. Mobs are reactive — no AttackStart here, so they engage only
    // when the player strikes. A failed summon simply leaves the pack short for this match;
    // it never aborts the fight.
    for (uint32 i = 0; i < PveNormalCount; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / PveNormalCount);
        if (Creature* mob = player->SummonCreature(MarauderEntry, ArenaX + PveNormalRadius * std::cos(angle),
            ArenaY + PveNormalRadius * std::sin(angle), ArenaZ, angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.pveMobs.push_back({ mob->GetGUID(), false });
    }
    for (uint32 i = 0; i < PveEliteCount; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / PveEliteCount);
        if (Creature* elite = player->SummonCreature(WardenEntry, ArenaX + PveEliteRadius * std::cos(angle),
            ArenaY + PveEliteRadius * std::sin(angle), ArenaZ, angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.pveMobs.push_back({ elite->GetGUID(), true });
    }
}

static void ConsumeDeadPveMobs(Player* player, State& state)
{
    // Each dead PvE mob is rewarded exactly once, to its real killer. Ownership is captured
    // at death time by RivalAI::JustDied into state.pveKillers; here we read and erase that
    // record. A mob with no recorded killer — a vanished (null) GUID, or an unknown/
    // environment death (the storm, a fall) — is erased silently and pays out nothing.
    for (std::size_t i = 0; i < state.pveMobs.size();)
    {
        Creature* mob = ObjectAccessor::GetCreature(*player, state.pveMobs[i].guid);
        if (mob && mob->IsAlive())
        {
            ++i;
            continue;
        }

        bool const elite = state.pveMobs[i].elite;
        ObjectGuid const guid = state.pveMobs[i].guid;
        uint64 const token = guid.GetCounter();
        if (mob)
            mob->DespawnOrUnsummon();
        state.pveMobs.erase(state.pveMobs.begin() + i);

        // No captured killer -> unknown/environment death (or a vanished mob): no reward.
        auto killerIt = state.pveKillers.find(guid);
        if (killerIt == state.pveKillers.end())
            continue;
        uint32 const owner = killerIt->second;
        state.pveKillers.erase(killerIt);

        uint32 const xp = elite ? PveEliteXp : PveNormalXp;
        uint32 const stormglass = elite ? PveEliteStormglass : PveNormalStormglass;
        // Route the kill reward through the six-slot ledger keyed by the mob's GUID so a
        // re-delivered death can never pay out twice. The owner is the real killer — the
        // player (slot 0) or a rival bot (slots 1..RivalCount). A stale generation or an
        // invalid/unregistered owner grants nothing.
        if (!ClaimReward(state, token, owner, xp, stormglass))
            continue;

        if (owner == Ledger::PlayerSlot)
        {
            // Player kill — semantics unchanged. Apply both rewards before GrantExperience
            // can emit a LEVELUP record, so its Stormglass field reflects the whole kill,
            // then emit the original player KILL record byte-for-byte.
            GrantStormglass(state, stormglass);
            GrantExperience(player, state, xp);
            // remaining reflects the post-erase count so consumers can track the pack draining.
            ChatHandler(player->GetSession()).PSendSysMessage("SBREC|v={}|phase=KILL|kind={}|xp={}|sg={}|remaining={}",
                Protocol::ProtocolVersion, elite ? "elite" : "normal", xp, stormglass, state.pveMobs.size());
        }
        else
        {
            // Bot kill — the rival's ledger slot already grew inside ClaimReward above. The
            // player's mirror and progression are untouched. Emit an honest additive record
            // reporting the owning bot's post-reward model level/xp and Stormglass.
            Ledger::Slot const& slot = state.ledger.slots[owner];
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=KILL|owner=bot|slot={}|kind={}|level={}|xp={}|sg={}|remaining={}",
                Protocol::ProtocolVersion, owner, elite ? "elite" : "normal", slot.model.level, slot.model.xp,
                slot.stormglass, state.pveMobs.size());
        }
    }
}

static void SummonCaches(Player* player, State& state)
{
    // Summon-only passive cache pentagon at the fixed spawn radius. A failed summon simply
    // leaves the ring short for this match; it never aborts the fight.
    for (uint32 i = 0; i < CacheCount; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / CacheCount);
        if (Creature* cache = player->SummonCreature(CacheEntry, ArenaX + CacheSpawnRadius * std::cos(angle),
            ArenaY + CacheSpawnRadius * std::sin(angle), ArenaZ, angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.caches.push_back(cache->GetGUID());
    }
}

static void SummonMotes(Player* player, State& state)
{
    // Summon-only passive Mending Mote ring at the fixed spawn radius. A failed summon
    // simply leaves the ring short for this match; it never aborts the fight.
    for (uint32 i = 0; i < MoteCount; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / MoteCount);
        if (Creature* mote = player->SummonCreature(MoteEntry, ArenaX + MoteSpawnRadius * std::cos(angle),
            ArenaY + MoteSpawnRadius * std::sin(angle), ArenaZ, angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.motes.push_back(mote->GetGUID());
    }
}

static void ConsumeMotes(Player* player, State& state)
{
    // Each Mending Mote is picked up exactly once by the nearest wounded target (the
    // player or a rival bot) within reach, healing that target's real Unit health capped
    // by GetMaxHealth. Full-health fields leave the mote untouched; a vanished (null) GUID
    // is pruned silently and heals no one. The mote is erased and despawned before the heal
    // is applied, so it can never heal twice.
    for (std::size_t i = 0; i < state.motes.size();)
    {
        Creature* mote = ObjectAccessor::GetCreature(*player, state.motes[i]);
        if (!mote || !mote->IsAlive())
        {
            if (mote)
                mote->DespawnOrUnsummon();
            state.motes.erase(state.motes.begin() + i);
            continue;
        }

        Unit* target = nullptr;
        float distance = MotePickupRadius;
        auto consider = [&](Unit* candidate)
        {
            if (!candidate || !candidate->IsAlive() || candidate->GetHealth() >= candidate->GetMaxHealth())
                return;
            float candidateDistance = mote->GetDistance(candidate);
            if (candidateDistance <= distance)
            {
                target = candidate;
                distance = candidateDistance;
            }
        };
        consider(player);
        for (ObjectGuid botGuid : state.bots)
            consider(ObjectAccessor::GetCreature(*player, botGuid));

        if (!target)
        {
            // No wounded target in reach — leave the mote for a later pass.
            ++i;
            continue;
        }

        bool const targetIsPlayer = target == player;
        mote->DespawnOrUnsummon();
        state.motes.erase(state.motes.begin() + i);

        // Heal real Unit health with the shared capped-heal arithmetic; the model's
        // hp/maxHp are deliberately left untouched — they do not track live health.
        target->SetHealth(Progression::CappedHeal(target->GetHealth(), target->GetMaxHealth(), MoteHeal));
        // remaining reflects the post-erase count so consumers can track the ring draining.
        // The player record reports real_hp/real_maxhp — the live Unit values, not the model.
        if (targetIsPlayer)
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=MOTE|target=player|heal={}|real_hp={}|real_maxhp={}|remaining={}",
                Protocol::ProtocolVersion, MoteHeal, player->GetHealth(), player->GetMaxHealth(), state.motes.size());
        else
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=MOTE|target=bot|heal={}|remaining={}",
                Protocol::ProtocolVersion, MoteHeal, state.motes.size());
    }
}

static void ShrinkOnce(ObjectGuid guid, uint32 generation)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;
    it->second.radius = ShrunkRadius;
    RenderBoundary(player, it->second);
    SendRecord(player, it->second, "SHRINK");
    player->GetSession()->SendAreaTriggerMessage("The storm shrinks!");
}

static void Cleanup(Player* player, bool restore);

static void EndMatch(ObjectGuid guid, uint32 generation, char const* result)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    it->second.ended = true;
    SendRecord(player, it->second, result);
    player->GetSession()->SendAreaTriggerMessage(std::string_view(result) == "VICTORY" ? "You win!" : "You fell!");
    player->m_Events.AddEventAtOffset([guid, generation]
    {
        Player* current = ObjectAccessor::FindPlayer(guid);
        if (current && IsCurrent(guid, generation))
            Cleanup(current, true);
    }, 3s);
}

static void ResultTick(ObjectGuid guid, uint32 generation)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    ConsumeDeadWisps(player, it->second);
    ConsumeDeadPveMobs(player, it->second);
    ConsumeMotes(player, it->second);

    bool rivalAlive = false;
    for (ObjectGuid botGuid : it->second.bots)
        if (Creature* bot = ObjectAccessor::GetCreature(*player, botGuid); bot && bot->IsAlive())
        {
            rivalAlive = true;
            break;
        }

    if (!rivalAlive)
        EndMatch(guid, generation, "VICTORY");
    else if (!player->IsAlive())
        EndMatch(guid, generation, "DEFEAT");
    else
        player->m_Events.AddEventAtOffset([guid, generation] { ResultTick(guid, generation); }, 1s);
}

static void StartMatch(ObjectGuid guid, uint32 generation)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation)
        return;

    it->second.radius = InitialRadius;
    SeedGaleArc(it->second);
    RenderBoundary(player, it->second);
    SendRecord(player, it->second, "FIGHT");
    SendHandshake(player);
    SendLoadoutRecord(player, it->second);
    uint32 spawnedCount = 0;
    for (uint32 i = 0; i < RivalCount; ++i)
    {
        if (Creature* bot = player->SummonCreature(BotEntry, player->GetPositionX() + RivalOffsets[i][0],
            player->GetPositionY() + RivalOffsets[i][1], player->GetPositionZ(), player->GetOrientation(),
            TEMPSUMMON_MANUAL_DESPAWN))
        {
            it->second.bots[i] = bot->GetGUID();
            bot->AI()->AttackStart(player);
            ++spawnedCount;
        }
    }
    if (!spawnedCount)
    {
        player->GetSession()->SendAreaTriggerMessage("Stormbreak failed to summon rivals.");
        Cleanup(player, true);
        return;
    }
    // Register the reward-ledger owners for this match: the player is slot 0, each
    // summoned rival takes slots 1..RivalCount. Only registered slots are valid reward
    // recipients, so an unsummoned rival's slot stays an invalid owner.
    Ledger::Occupy(it->second.ledger, Ledger::PlayerSlot);
    for (uint32 i = 0; i < RivalCount; ++i)
        if (it->second.bots[i])
            Ledger::Occupy(it->second.ledger, i + 1);
    EnsureWisps(player, it->second);
    SummonPveMobs(player, it->second);
    SummonCaches(player, it->second);
    SummonMotes(player, it->second);
    player->m_Events.AddEventAtOffset([guid, generation] { ResultTick(guid, generation); }, 1s);
    player->m_Events.AddEventAtOffset([guid, generation] { BoundaryTick(guid, generation); }, 2s);
    player->m_Events.AddEventAtOffset([guid, generation] { ShrinkOnce(guid, generation); }, 15s);
}

static void ScheduleCountdown(Player* player, ObjectGuid guid, uint32 generation)
{
    player->m_Events.AddEventAtOffset([guid, generation] { Countdown(guid, generation, 3); }, 1s);
    player->m_Events.AddEventAtOffset([guid, generation] { Countdown(guid, generation, 2); }, 2s);
    player->m_Events.AddEventAtOffset([guid, generation] { Countdown(guid, generation, 1); }, 3s);
    player->m_Events.AddEventAtOffset([guid, generation]
    {
        Countdown(guid, generation, 0);
        StartMatch(guid, generation);
    }, 4s);
}

static void Cleanup(Player* player, bool restore)
{
    auto it = Sessions.find(player->GetGUID());
    if (it == Sessions.end())
        return;

    State state = it->second;
    for (ObjectGuid botGuid : state.bots)
        if (Creature* bot = ObjectAccessor::GetCreature(*player, botGuid))
            bot->DespawnOrUnsummon();
    for (ObjectGuid wispGuid : state.wisps)
        if (Creature* wisp = ObjectAccessor::GetCreature(*player, wispGuid))
            wisp->DespawnOrUnsummon();
    for (PveMob const& mob : state.pveMobs)
        if (Creature* creature = ObjectAccessor::GetCreature(*player, mob.guid))
            creature->DespawnOrUnsummon();
    for (ObjectGuid cacheGuid : state.caches)
        if (Creature* cache = ObjectAccessor::GetCreature(*player, cacheGuid))
            cache->DespawnOrUnsummon();
    for (ObjectGuid moteGuid : state.motes)
        if (Creature* mote = ObjectAccessor::GetCreature(*player, moteGuid))
            mote->DespawnOrUnsummon();
    ClearBoundary(player, state);
    Sessions.erase(it);

    if (restore)
        player->TeleportTo(state.map, state.x, state.y, state.z, state.o);
}

class Rival final : public CreatureScript
{
public:
    Rival() : CreatureScript("stormbreak_rival") { }

    struct RivalAI final : public ScriptedAI
    {
        explicit RivalAI(Creature* creature) : ScriptedAI(creature) { }

        uint32 dodgeTimer = DodgeIntervalMs;
        uint32 engageTimer = EngageScanIntervalMs;

        void Reset() override
        {
            dodgeTimer = DodgeIntervalMs;
            engageTimer = EngageScanIntervalMs;
        }

        void JustEngagedWith(Unit* who) override
        {
            if (who)
                me->GetMotionMaster()->MoveChase(who);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type == POINT_MOTION_TYPE && id == 1)
                if (Unit* victim = me->GetVictim())
                    me->GetMotionMaster()->MoveChase(victim);
        }

        // Resolve the session that summoned this creature (player = the summoner). Returns a
        // pointer into the Sessions map, valid only for the current tick — never stored.
        State* OwningState() const
        {
            TempSummon const* summon = me->ToTempSummon();
            if (!summon)
                return nullptr;
            auto it = Sessions.find(summon->GetSummonerGUID());
            return it != Sessions.end() ? &it->second : nullptr;
        }

        // Capture PvE kill ownership at death time. Only PvE-pack deaths carry a reward
        // owner; a rival-bot death records nothing (ResultTick's VICTORY check handles it).
        // The killer is resolved to an owner slot and stored for ConsumeDeadPveMobs to
        // credit; an unknown/environment death (no killer, or a killer owned by neither the
        // player nor a rival) records nothing, so it pays out nothing.
        void JustDied(Unit* killer) override
        {
            if (!IsPveMobEntry(me->GetEntry()))
                return;
            TempSummon const* summon = me->ToTempSummon();
            if (!summon)
                return;
            auto it = Sessions.find(summon->GetSummonerGUID());
            if (it == Sessions.end())
                return;
            State& state = it->second;

            // A mob no longer tracked in the pack (a despawn from cleanup/replay) is not a
            // rewardable kill.
            ObjectGuid const guid = me->GetGUID();
            bool tracked = false;
            for (PveMob const& mob : state.pveMobs)
                if (mob.guid == guid)
                {
                    tracked = true;
                    break;
                }
            if (!tracked)
                return;

            // Pet/charm kills credit the owning player; a rival bot credits its own slot.
            ObjectGuid killerGuid = ObjectGuid::Empty;
            if (killer)
            {
                Unit* attributed = killer;
                if (Player* owner = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
                    attributed = owner;
                killerGuid = attributed->GetGUID();
            }
            uint32 const owner = Attribution::ResolveOwnerSlot(killerGuid, ObjectGuid::Empty,
                summon->GetSummonerGUID(), state.bots);
            if (owner != Attribution::UnownedSlot)
                state.pveKillers[guid] = owner;
        }

        // Combat enabler: only a rival bot with no current victim, at a bounded cadence and
        // only inside the storm's safe radius, engages the nearest living PvE mob within
        // reach. It never fires while the bot has a victim, so it can never make a rival
        // abandon player combat, and PvE mobs never run it, so pack neutrality is preserved.
        void MaybeEngagePveMob(uint32 diff)
        {
            if (me->GetEntry() != BotEntry)
                return;
            if (engageTimer > diff)
            {
                engageTimer -= diff;
                return;
            }
            engageTimer = EngageScanIntervalMs;

            State const* state = OwningState();
            if (!state || state->ended || state->radius <= 0.0f)
                return;

            // Safety: never chase a mob out past the boundary into the storm.
            float const dx = me->GetPositionX() - ArenaX;
            float const dy = me->GetPositionY() - ArenaY;
            if (dx * dx + dy * dy > state->radius * state->radius)
                return;

            // Nearest living mob within reach; ties broken deterministically by GUID order.
            Creature* best = nullptr;
            float bestDistance = 0.0f;
            for (PveMob const& mob : state->pveMobs)
            {
                Creature* creature = ObjectAccessor::GetCreature(*me, mob.guid);
                if (!creature || !creature->IsAlive())
                    continue;
                float const distance = me->GetDistance(creature);
                if (distance > EngageRange)
                    continue;
                if (!best || distance < bestDistance ||
                    (distance == bestDistance && creature->GetGUID() < best->GetGUID()))
                {
                    best = creature;
                    bestDistance = distance;
                }
            }
            if (best)
                AttackStart(best);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim())
            {
                MaybeEngagePveMob(diff);
                return;
            }

            if (dodgeTimer <= diff)
            {
                float angle = me->GetAngle(me->GetVictim()) + static_cast<float>(M_PI / 2.0);
                me->GetMotionMaster()->MovePoint(1, me->GetPositionX() + DodgeDistance * std::cos(angle),
                    me->GetPositionY() + DodgeDistance * std::sin(angle), me->GetPositionZ());
                dodgeTimer = DodgeIntervalMs;
            }
            else
                dodgeTimer -= diff;

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return new RivalAI(creature);
    }
};

// Additive cast record (Phase 4 Gate C10): the Ember Bloom burst, at v=1 like KILL/CACHE/MOTE.
// `targets` is the count of rivals the burst actually hit; older parsers ignore unknown phases.
static void SendEmberRecord(Player* player, State const& state, uint32 rank, uint32 burst, uint32 targets)
{
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=EMBER|rank={}|burst={}|targets={}|radius={:.0f}", Protocol::ProtocolVersion,
        rank, burst, targets, state.radius);
}

// Additive cast records (Phase 4 Gate C11), all v=1 like EMBER/KILL/CACHE/MOTE — unknown phases
// are ignored by older parsers. DEW reports the shield granted on a Dewguard cast; ROOT reports the
// Rootsnare strike, slow rate, and duration. The per-event ABSORB/DEWEND/ROOTEND records are emitted
// inline from the OnDamage hook and the two expiry closures (matching the inline KILL/CACHE/MOTE style).
static void SendDewRecord(Player* player, uint32 rank, uint32 shield, uint32 durMs)
{
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=DEW|rank={}|shield={}|dur_ms={}", Protocol::ProtocolVersion, rank, shield, durMs);
}

static void SendRootRecord(Player* player, uint32 rank, uint32 dmg, float slowRate, uint32 durMs, uint32 targets)
{
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=ROOT|rank={}|dmg={}|slow_rate={:.2f}|dur_ms={}|targets={}", Protocol::ProtocolVersion,
        rank, dmg, slowRate, durMs, targets);
}

// One Ember Bloom burn tick, following BoundaryTick's guarded-closure idiom verbatim: it resolves the
// caster (closure host) and session, bails when the player is gone, the session is missing, the match
// generation has moved on (a replay/leave silently drops the chain), or the match has ended. It stores
// GUIDs only — never a raw Creature*/Player* across the tick — and self-reschedules until the last tick.
static void EmberBurnTick(ObjectGuid hostGuid, uint32 generation, ObjectGuid victimGuid, uint32 ticksLeft)
{
    Player* player = ObjectAccessor::FindPlayer(hostGuid);
    auto it = Sessions.find(hostGuid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    if (Creature* victim = ObjectAccessor::GetCreature(*player, victimGuid))
    {
        if (victim->IsAlive())
        {
            Unit::DealDamage(player, victim, AbilitySpec::EmberBloomBurnPerTick, nullptr, DIRECT_DAMAGE,
                SPELL_SCHOOL_MASK_NATURE);
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=BURN|dmg={}|ticks_left={}", Protocol::ProtocolVersion,
                AbilitySpec::EmberBloomBurnPerTick, ticksLeft - 1);
        }
    }

    if (ticksLeft - 1 > 0)
        player->m_Events.AddEventAtOffset(
            [hostGuid, generation, victimGuid, ticksLeft]
            { EmberBurnTick(hostGuid, generation, victimGuid, ticksLeft - 1); },
            std::chrono::milliseconds(AbilitySpec::EmberBloomBurnTickMs));
}

// Gale Arc cast (Phase 4 Gate C10 extracted from HandleAbility, byte-frozen): single-target nearest-rival
// nature hit plus knockback. The only change from C9 is the cooldown authority — now AbilitySpec::CooldownMs
// (value-identical 5000 ms) against the per-family lastCast slot — so damage, knockback, records, and the
// message string are unchanged. Cooldown is checked first, then target selection, then the timestamp is
// consumed only once a rival is confirmed in range (no-target early-out spends nothing).
static bool CastGaleArc(ChatHandler* handler, Player* player, State& state, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::GaleArc);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - state.lastCast[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::GaleArc)))
    {
        handler->PSendSysMessage("Stormbreak: Gale Arc on cooldown.");
        SendHud(player, "Gale Arc — {:.1f}s", Protocol::CooldownRemainingMs(
            elapsed, AbilitySpec::CooldownMs(Loadout::Ability::GaleArc)) / 1000.0f);
        return true;
    }

    Creature* bot = nullptr;
    float distance = GaleArcRange;
    for (ObjectGuid botGuid : state.bots)
    {
        if (Creature* candidate = ObjectAccessor::GetCreature(*player, botGuid))
        {
            float candidateDistance = player->GetDistance(candidate);
            if (candidate->IsAlive() && candidateDistance <= distance)
            {
                bot = candidate;
                distance = candidateDistance;
            }
        }
    }
    if (!bot)
    {
        handler->PSendSysMessage("Stormbreak: no rival in range.");
        SendHud(player, "Gale Arc — no target");
        return true;
    }

    state.lastCast[idx] = now;
    // Preserve level-1 balance, then add +2 damage for each earned level.
    uint32 damage = GaleArcDamageByRank[rank - 1] + LevelDamageBonus * (state.level - 1);
    Unit::DealDamage(player, bot, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE);
    float angle = player->GetAngle(bot);
    bot->GetMotionMaster()->MovePoint(0, bot->GetPositionX() + GaleArcKnockback * std::cos(angle),
        bot->GetPositionY() + GaleArcKnockback * std::sin(angle), bot->GetPositionZ());
    handler->PSendSysMessage("Stormbreak: Gale Arc (rank {}) hit for {}! Rival knocked back.",
        rank, damage);
    SendHud(player, "Gale Arc R{} — {}", rank, damage);
    ScheduleReadyCue(player, state, Loadout::Ability::GaleArc);
    return true;
}

// Ember Bloom cast (Phase 4 Gate C10): an instantaneous AoE burst to every living rival within
// EmberBloomRadius of the caster, then a three-tick burn kindled on each rival hit. The burst is the
// ranked primary effect (level-scaled exactly like Gale Arc); the burn is a flat AC-07 constant. Like
// Gale Arc, the cooldown is consumed only when at least one rival is struck. Caster-parameterised so a
// future rival AI reuses it unchanged.
static bool CastEmberBloom(ChatHandler* handler, Player* player, State& state, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::EmberBloom);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - state.lastCast[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::EmberBloom)))
    {
        handler->PSendSysMessage("Stormbreak: Ember Bloom on cooldown.");
        SendHud(player, "Ember Bloom — {:.1f}s", Protocol::CooldownRemainingMs(
            elapsed, AbilitySpec::CooldownMs(Loadout::Ability::EmberBloom)) / 1000.0f);
        return true;
    }

    uint32 const burst = AbilitySpec::EmberBurstForRank(rank) + LevelDamageBonus * (state.level - 1);
    uint32 targets = 0;
    for (ObjectGuid botGuid : state.bots)
    {
        Creature* bot = ObjectAccessor::GetCreature(*player, botGuid);
        if (!bot || !bot->IsAlive() || player->GetDistance(bot) > AbilitySpec::EmberBloomRadius)
            continue;

        Unit::DealDamage(player, bot, burst, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE);
        ObjectGuid const hostGuid = player->GetGUID();
        ObjectGuid const victimGuid = bot->GetGUID();
        uint32 const generation = state.generation;
        player->m_Events.AddEventAtOffset(
            [hostGuid, generation, victimGuid]
            { EmberBurnTick(hostGuid, generation, victimGuid, AbilitySpec::EmberBloomBurnTicks); },
            std::chrono::milliseconds(AbilitySpec::EmberBloomBurnTickMs));
        ++targets;
    }

    if (targets == 0)
    {
        handler->PSendSysMessage("Stormbreak: no rival in range.");
        SendHud(player, "Ember Bloom — no target");
        return true;
    }

    state.lastCast[idx] = now;
    SendEmberRecord(player, state, rank, burst, targets);
    handler->PSendSysMessage("Stormbreak: Ember Bloom (rank {}) burst {} rivals for {}! Burn kindled.",
        rank, targets, burst);
    SendHud(player, "Ember Bloom R{} — {}", rank, burst);
    ScheduleReadyCue(player, state, Loadout::Ability::EmberBloom);
    return true;
}

// Dewguard shield-window lapse, following EmberBurnTick's guarded-closure idiom: resolve the caster
// (closure host) and session, bail when the player is gone, the session is missing, the match
// generation has moved on (replay/leave silently drops it), or the match has ended. It emits the
// unspent shield as a clean lapse marker, then zeroes the pool. Stores GUIDs only; never reschedules.
static void DewguardExpireTick(ObjectGuid hostGuid, uint32 generation)
{
    Player* player = ObjectAccessor::FindPlayer(hostGuid);
    auto it = Sessions.find(hostGuid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=DEWEND|shield_left={}", Protocol::ProtocolVersion, it->second.shield);
    it->second.shield = 0;
}

// Dewguard cast (Phase 4 Gate C11): a self-buff absorb shield. There is no target, so the cast always
// lands and the cooldown is consumed unconditionally. The absorb is rank-only (no level bonus): leveling
// already grants survivability via progression HP, and level-scaling the shield on top would double-dip
// defense. Caster-parameterised so a future rival AI reuses it unchanged.
static bool CastDewguard(ChatHandler* handler, Player* player, State& state, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::Dewguard);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - state.lastCast[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Dewguard)))
    {
        handler->PSendSysMessage("Stormbreak: Dewguard on cooldown.");
        SendHud(player, "Dewguard — {:.1f}s", Protocol::CooldownRemainingMs(
            elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Dewguard)) / 1000.0f);
        return true;
    }

    state.lastCast[idx] = now;
    uint32 const absorb = AbilitySpec::DewguardAbsorbForRank(rank);
    state.shield = absorb;

    ObjectGuid const hostGuid = player->GetGUID();
    uint32 const generation = state.generation;
    player->m_Events.AddEventAtOffset(
        [hostGuid, generation] { DewguardExpireTick(hostGuid, generation); },
        std::chrono::milliseconds(AbilitySpec::DewguardDurationMs));

    SendDewRecord(player, rank, absorb, AbilitySpec::DewguardDurationMs);
    handler->PSendSysMessage("Stormbreak: Dewguard (rank {}) — {} shield for {} ms.",
        rank, absorb, AbilitySpec::DewguardDurationMs);
    SendHud(player, "Dewguard R{} — {} shield", rank, absorb);
    ScheduleReadyCue(player, state, Loadout::Ability::Dewguard);
    return true;
}

// Rootsnare slow-window cleanup, following EmberBurnTick's guarded-closure idiom: same host/session/
// generation/ended guard. If the snared rival is still alive its run speed is restored to normal and
// restored=1 is recorded; a dead/despawned rival records restored=0 and writes no speed to a corpse.
// Stores GUIDs only; never reschedules.
static void RootsnareRestoreTick(ObjectGuid hostGuid, uint32 generation, ObjectGuid victimGuid)
{
    Player* player = ObjectAccessor::FindPlayer(hostGuid);
    auto it = Sessions.find(hostGuid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    Creature* victim = ObjectAccessor::GetCreature(*player, victimGuid);
    uint32 const restored = (victim && victim->IsAlive()) ? 1 : 0;
    if (restored)
        victim->SetSpeed(MOVE_RUN, 1.0f, true);
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=ROOTEND|restored={}", Protocol::ProtocolVersion, restored);
}

// Rootsnare cast (Phase 4 Gate C11): a 10-damage nature strike plus a 45% run-speed slow on the nearest
// living rival within RootsnareRadius. Target selection copies Gale Arc's nearest-rival loop; the strike
// is level-scaled exactly like Gale Arc/Ember offensive damage, the slow rate is flat, and rank scales the
// duration. Like Gale Arc, the cooldown is consumed only once a rival is confirmed in range. The slow is
// applied and broadcast via SetSpeed(forced=true) and cleaned up by a generation-guarded restore closure.
static bool CastRootsnare(ChatHandler* handler, Player* player, State& state, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::Rootsnare);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - state.lastCast[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Rootsnare)))
    {
        handler->PSendSysMessage("Stormbreak: Rootsnare on cooldown.");
        SendHud(player, "Rootsnare — {:.1f}s", Protocol::CooldownRemainingMs(
            elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Rootsnare)) / 1000.0f);
        return true;
    }

    Creature* bot = nullptr;
    float distance = AbilitySpec::RootsnareRadius;
    for (ObjectGuid botGuid : state.bots)
    {
        if (Creature* candidate = ObjectAccessor::GetCreature(*player, botGuid))
        {
            float candidateDistance = player->GetDistance(candidate);
            if (candidate->IsAlive() && candidateDistance <= distance)
            {
                bot = candidate;
                distance = candidateDistance;
            }
        }
    }
    if (!bot)
    {
        handler->PSendSysMessage("Stormbreak: no rival in range.");
        SendHud(player, "Rootsnare — no target");
        return true;
    }

    state.lastCast[idx] = now;
    uint32 const dmg = AbilitySpec::RootsnareDamage + LevelDamageBonus * (state.level - 1);
    Unit::DealDamage(player, bot, dmg, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE);
    bot->SetSpeed(MOVE_RUN, AbilitySpec::RootsnareSlowRate, true);

    uint32 const dur = AbilitySpec::RootsnareDurationForRank(rank);
    ObjectGuid const hostGuid = player->GetGUID();
    ObjectGuid const victimGuid = bot->GetGUID();
    uint32 const generation = state.generation;
    player->m_Events.AddEventAtOffset(
        [hostGuid, generation, victimGuid] { RootsnareRestoreTick(hostGuid, generation, victimGuid); },
        std::chrono::milliseconds(dur));

    SendRootRecord(player, rank, dmg, AbilitySpec::RootsnareSlowRate, dur, 1);
    handler->PSendSysMessage("Stormbreak: Rootsnare (rank {}) snared a rival for {} ({} ms).",
        rank, dmg, dur);
    SendHud(player, "Rootsnare R{} — {}", rank, dmg);
    ScheduleReadyCue(player, state, Loadout::Ability::Rootsnare);
    return true;
}

class Commands final : public CommandScript
{
public:
    Commands() : CommandScript("StormbreakCommands") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable sub =
        {
            { "enter", HandleEnter, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "leave", HandleLeave, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "status", HandleStatus, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "ability", HandleAbility, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "cache", HandleCache, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "replay", HandleReplay, rbac::RBAC_PERM_COMMAND_SERVER_INFO, Console::No },
            { "grant", HandleGrant, rbac::RBAC_PERM_COMMAND_DEV, Console::No },
            { "xp", HandleXp, rbac::RBAC_PERM_COMMAND_DEV, Console::No }
        };
        static ChatCommandTable root = { { "stormbreak", sub } };
        return root;
    }

    static bool HandleEnter(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        if (Sessions.contains(player->GetGUID()))
        {
            handler->PSendSysMessage("Stormbreak: already inside.");
            return true;
        }

        uint32 generation = NextGeneration++;
        Sessions.emplace(player->GetGUID(), State{ player->GetMapId(), player->GetPositionX(),
            player->GetPositionY(), player->GetPositionZ(), player->GetOrientation(), {}, {}, {}, {}, {}, {}, 0.0f,
            generation, false, {}, {} });
        player->TeleportTo(ArenaMap, ArenaX, ArenaY, ArenaZ, ArenaO);

        ObjectGuid guid = player->GetGUID();
        ScheduleCountdown(player, guid, generation);
        handler->PSendSysMessage("Stormbreak: entering arena.");
        return true;
    }

    static bool HandleLeave(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        if (!Sessions.contains(player->GetGUID()))
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }
        Cleanup(player, true);
        handler->PSendSysMessage("Stormbreak: returned.");
        return true;
    }

    static bool HandleStatus(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        auto it = Sessions.find(player->GetGUID());
        if (it == Sessions.end())
        {
            handler->PSendSysMessage("Stormbreak: outside.");
            return true;
        }
        State const& state = it->second;
        handler->PSendSysMessage("Stormbreak: inside — level {} xp {} hp {}/{} sg {}.",
            state.level, state.xp, state.hp, state.maxHp, state.stormglass);
        SendLoadoutRecord(player, state);
        return true;
    }

    static bool HandleReplay(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        auto it = Sessions.find(player->GetGUID());
        if (it == Sessions.end())
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }

        for (ObjectGuid botGuid : it->second.bots)
            if (Creature* bot = ObjectAccessor::GetCreature(*player, botGuid))
                bot->DespawnOrUnsummon();
        for (ObjectGuid wispGuid : it->second.wisps)
            if (Creature* wisp = ObjectAccessor::GetCreature(*player, wispGuid))
                wisp->DespawnOrUnsummon();
        for (PveMob const& mob : it->second.pveMobs)
            if (Creature* creature = ObjectAccessor::GetCreature(*player, mob.guid))
                creature->DespawnOrUnsummon();
        for (ObjectGuid cacheGuid : it->second.caches)
            if (Creature* cache = ObjectAccessor::GetCreature(*player, cacheGuid))
                cache->DespawnOrUnsummon();
        for (ObjectGuid moteGuid : it->second.motes)
            if (Creature* mote = ObjectAccessor::GetCreature(*player, moteGuid))
                mote->DespawnOrUnsummon();
        ClearBoundary(player, it->second);
        it->second.bots.fill(ObjectGuid::Empty);
        it->second.wisps.clear();
        it->second.pveMobs.clear();
        it->second.pveKillers.clear();
        it->second.caches.clear();
        it->second.motes.clear();
        it->second.radius = 0.0f;
        it->second.ended = false;
        SeedGaleArc(it->second);
        it->second.lastCast = {};
        it->second.shield = 0;
        it->second.level = 1;
        it->second.xp = 0;
        it->second.hp = Progression::BaseMaxHp;
        it->second.maxHp = Progression::BaseMaxHp;
        it->second.stormglass = 0;
        // Same pure reset the ledger takes on teardown: bump its generation (stale
        // reward tokens from the finished match are now rejected), forget claimed ids,
        // and clear every slot. StartMatch re-registers the owners for the fresh match.
        Ledger::Reset(it->second.ledger);
        uint32 generation = NextGeneration++;
        it->second.generation = generation;

        player->TeleportTo(ArenaMap, ArenaX, ArenaY, ArenaZ, ArenaO);
        ScheduleCountdown(player, player->GetGUID(), generation);
        handler->PSendSysMessage("Stormbreak: replaying — fresh match.");
        return true;
    }

    // Cast the ability equipped in `slot` (optional, default 0). The two-slot board (C9) dispatches
    // by slot: Gale Arc and Ember Bloom each cast through their own byte-frozen helper on their own
    // per-family cooldown; an empty slot and the not-yet-shipped families are guarded, never cast.
    // `.stormbreak ability` with no argument still casts slot 0 (Gale Arc), byte-identical to C9.
    static bool HandleAbility(ChatHandler* handler, Optional<uint32> slotArg)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        auto it = Sessions.find(player->GetGUID());
        if (it == Sessions.end())
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }
        if (it->second.radius <= 0.0f || it->second.ended)
        {
            handler->PSendSysMessage(it->second.ended ? "Stormbreak: match finished." : "Stormbreak: fight has not started.");
            SendHud(player, it->second.ended ? "Match finished" : "Fight not started");
            return true;
        }

        uint32 const slotIndex = slotArg.value_or(0);
        if (slotIndex >= Loadout::SlotCount)
        {
            handler->PSendSysMessage("Stormbreak: slot must be 0 or 1.");
            SendHud(player, "Slot must be 0 or 1");
            return true;
        }

        State& state = it->second;
        Loadout::Slot const& slot = Loadout::SlotAt(state.loadout, slotIndex);
        switch (slot.ability)
        {
            case Loadout::Ability::None:
                handler->PSendSysMessage("Stormbreak: that slot is empty.");
                SendHud(player, "Slot {} is empty", slotIndex);
                return true;
            case Loadout::Ability::GaleArc:
                return CastGaleArc(handler, player, state, slot.rank);
            case Loadout::Ability::EmberBloom:
                return CastEmberBloom(handler, player, state, slot.rank);
            case Loadout::Ability::Dewguard:
                return CastDewguard(handler, player, state, slot.rank);
            case Loadout::Ability::Rootsnare:
                return CastRootsnare(handler, player, state, slot.rank);
            default:
                return true; // Ability::None handled above; unreachable
        }
    }

    // Dev acquisition hook (Phase 4 Gate C10): funnel an ability shard into the board through the
    // pure Loadout::ApplyShard — the single seam every future shard source (world drops, AI) reuses.
    // It drives the C9 slot-1 rank-up and slot-0-weaker replacement paths at runtime.
    static bool HandleGrant(ChatHandler* handler, std::string abilityToken)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        auto it = Sessions.find(player->GetGUID());
        if (it == Sessions.end())
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }

        Loadout::Ability family = Loadout::Ability::None;
        if (abilityToken == "gale")
            family = Loadout::Ability::GaleArc;
        else if (abilityToken == "ember")
            family = Loadout::Ability::EmberBloom;
        else if (abilityToken == "dew")
            family = Loadout::Ability::Dewguard;
        else if (abilityToken == "root")
            family = Loadout::Ability::Rootsnare;
        else
        {
            handler->PSendSysMessage("Stormbreak: grant expects gale|ember|dew|root.");
            return true;
        }

        State& state = it->second;
        Loadout::ShardResult const result = Loadout::ApplyShard(state.loadout, family);
        char const* outcome = "Equipped";
        switch (result)
        {
            case Loadout::ShardResult::Equipped:       outcome = "Equipped";      break;
            case Loadout::ShardResult::RankedUp:       outcome = "RankedUp";      break;
            case Loadout::ShardResult::AlreadyMaxRank: outcome = "AlreadyMaxRank"; break;
            case Loadout::ShardResult::Replaced:       outcome = "Replaced";      break;
        }
        SendLoadoutRecord(player, state);
        handler->PSendSysMessage("Stormbreak: granted {} — {}.", AbilityTag(family), outcome);
        return true;
    }

    static bool HandleCache(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        auto it = Sessions.find(player->GetGUID());
        if (it == Sessions.end())
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }
        if (it->second.radius <= 0.0f || it->second.ended)
        {
            handler->PSendSysMessage(it->second.ended ? "Stormbreak: match finished." : "Stormbreak: fight has not started.");
            return true;
        }

        State& state = it->second;
        Creature* target = nullptr;
        std::size_t nearest = state.caches.size();
        float distance = CacheOpenRadius;
        for (std::size_t i = 0; i < state.caches.size();)
        {
            Creature* cache = ObjectAccessor::GetCreature(*player, state.caches[i]);
            if (!cache || !cache->IsAlive())
            {
                // Vanished caches are forgotten without reward and cannot inflate the
                // remaining count reported by a later successful open.
                state.caches.erase(state.caches.begin() + i);
                continue;
            }

            float candidateDistance = player->GetDistance(cache);
            if (candidateDistance <= distance)
            {
                target = cache;
                nearest = i;
                distance = candidateDistance;
            }
            ++i;
        }
        if (!target)
        {
            handler->PSendSysMessage("Stormbreak: no cache in reach.");
            return true;
        }

        // A vanished cache never becomes the target, so it earns no reward. The chosen
        // cache is erased and despawned exactly once here — it can never be opened again.
        uint64 const token = target->GetGUID().GetCounter();
        target->DespawnOrUnsummon();
        state.caches.erase(state.caches.begin() + nearest);

        // Route the reward through the six-slot ledger keyed by the cache GUID so a
        // re-processed open can never pay out twice. The player (slot 0) owns caches;
        // only a fresh, valid claim credits the player and emits the CACHE record.
        if (!ClaimReward(state, token, Ledger::PlayerSlot, CacheXp, CacheStormglass))
        {
            handler->PSendSysMessage("Stormbreak: cache already credited.");
            return true;
        }
        // Apply Stormglass before GrantExperience can emit a LEVELUP record, so its
        // Stormglass field reflects this cache's full reward.
        GrantStormglass(state, CacheStormglass);
        GrantExperience(player, state, CacheXp);
        // remaining reflects the post-erase count so consumers can track the ring draining.
        ChatHandler(player->GetSession()).PSendSysMessage("SBREC|v={}|phase=CACHE|xp={}|sg={}|remaining={}",
            Protocol::ProtocolVersion, CacheXp, CacheStormglass, state.caches.size());
        handler->PSendSysMessage("Stormbreak: cache opened — {} xp, {} sg.", CacheXp, CacheStormglass);
        return true;
    }

    static bool HandleXp(ChatHandler* handler, uint32 amount)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        if (amount == 0)
        {
            handler->PSendSysMessage("Stormbreak: xp amount must be greater than zero.");
            return true;
        }
        auto it = Sessions.find(player->GetGUID());
        if (it == Sessions.end())
        {
            handler->PSendSysMessage("Stormbreak: not inside.");
            return true;
        }
        if (it->second.radius <= 0.0f || it->second.ended)
        {
            handler->PSendSysMessage(it->second.ended ? "Stormbreak: match finished." : "Stormbreak: fight has not started.");
            return true;
        }

        GrantExperience(player, it->second, amount);
        handler->PSendSysMessage("Stormbreak: granted {} xp — level {} xp {} hp {}/{}.",
            amount, it->second.level, it->second.xp, it->second.hp, it->second.maxHp);
        return true;
    }
};

class Lifecycle final : public PlayerScript
{
public:
    Lifecycle() : PlayerScript("StormbreakLifecycle", { PLAYERHOOK_ON_LOGIN, PLAYERHOOK_ON_LOGOUT }) { }

    // Logout is unchanged: the player is still on the arena map here, so Cleanup
    // despawns every summon and erases the memory session. It does NOT teleport —
    // SaveToDB already ran, so the saved position stays on the arena map. The relog
    // eject below corrects that on the next login.
    void OnPlayerLogout(Player* player) override { Cleanup(player, false); }

    // Reconnect handling (C8): a player who materialises on the arena map has no live
    // match to resume — sessions are memory-only and were torn down on logout, or
    // wiped by a restart. Eject to homebind (match forfeit) and emit a fresh FORFEIT
    // snapshot record. Any lingering/stale session entry is cleaned up first so no
    // orphan summon or stale slot survives. Normal (off-arena) logins are a single
    // integer compare and no-op.
    void OnPlayerLogin(Player* player) override
    {
        if (!Reconnect::IsStrandedInArena(player->GetMapId(), ArenaMap))
            return;

        // Defensive: drop any stale in-memory session (despawns orphaned summons,
        // no teleport) before ejecting. Absent after a restart; present only in the
        // rare same-process reconnect race.
        if (Sessions.contains(player->GetGUID()))
            Cleanup(player, false);

        // Fresh snapshot, not a replay: the disconnected match's records are gone.
        ChatHandler(player->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=FORFEIT|reason=reconnect", Protocol::ProtocolVersion);
        player->GetSession()->SendAreaTriggerMessage("Stormbreak — match forfeit (reconnect).");

        // Homebind is a per-character, always-valid, restart-proof safe location.
        // Fall back to the race/class start only if homebind is (impossibly) the arena.
        if (Reconnect::IsStrandedInArena(player->m_homebindMapId, ArenaMap))
        {
            WorldLocation const start = player->GetStartPosition();
            player->TeleportTo(start.GetMapId(), start.GetPositionX(), start.GetPositionY(),
                start.GetPositionZ(), player->GetOrientation());
        }
        else
        {
            player->TeleportTo(player->m_homebindMapId, player->m_homebindX, player->m_homebindY,
                player->m_homebindZ, player->GetOrientation());
        }
    }
};

// Dewguard shield-before-HP (Phase 4 Gate C11). Enabled for ONLY the OnDamage hook so it is a cheap
// no-op on all unrelated damage. It keys on `victim->IsPlayer()` and a live Stormbreak session with a
// shield, so it never touches damage TO a rival (bots are creatures with no session/shield) — Gale Arc /
// Ember Bloom / Rootsnare damage to rivals is unchanged; it only soaks incoming PLAYER damage (melee,
// spell, and storm — all route through Unit::DealDamage) while a Dewguard pool is live, before HP.
class Shield final : public UnitScript
{
public:
    Shield() : UnitScript("StormbreakShield", true, { UNITHOOK_ON_DAMAGE }) { }

    void OnDamage(Unit* /*attacker*/, Unit* victim, uint32& damage) override
    {
        if (!victim || !victim->IsPlayer() || damage == 0)
            return;
        auto it = Sessions.find(victim->GetGUID());
        if (it == Sessions.end() || it->second.ended || it->second.shield == 0)
            return;

        uint32 const absorbed = AbilitySpec::AbsorbAmount(damage, it->second.shield);
        damage -= absorbed;
        it->second.shield -= absorbed;
        ChatHandler(victim->ToPlayer()->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=ABSORB|absorbed={}|shield_left={}", Protocol::ProtocolVersion,
            absorbed, it->second.shield);
    }
};
}

void AddStormbreakPhaseAScripts()
{
    new Stormbreak::Rival();
    new Stormbreak::Commands();
    new Stormbreak::Lifecycle();
    new Stormbreak::Shield();
}
