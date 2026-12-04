/* Stormbreak Arena — Phase A feasibility slice (memory-only). */
#include "Chat.h"
#include "CommandScript.h"
#include "Creature.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "StringFormat.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "UpdateTime.h"
#include "WorldSession.h"
#include "morphdeck_protocol.h"
#include "stormbreak_ability.h"
#include "stormbreak_attribution.h"
#include "stormbreak_gate.h"
#include "stormbreak_ledger.h"
#include "stormbreak_loadout.h"
#include "stormbreak_progression.h"
#include "stormbreak_protocol.h"
#include "stormbreak_reconnect.h"
#include "stormbreak_resolution.h"
#include "stormbreak_reward.h"
#include "stormbreak_roster.h"
#include "stormbreak_storm.h"
#include "stormbreak_warden.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <array>
#include <limits>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace Acore::ChatCommands;
using namespace std::chrono_literals;

namespace Stormbreak
{
constexpr uint32 ArenaMap = 44;
// C17: the arena anchor moved from the map-44 void origin to the centre of grid/tile (32,32) —
// the one grid with generated terrain (server maps/0443232.map + client custom_zones/Monastery,
// both emitted from one height field by tools/wowee/build_stormbreak_arena.py). Ground at the
// anchor is ~100.3; ArenaZ spawns just above it. ArenaO faces the Zephyr Ring (azimuth 90).
constexpr float ArenaX = -266.66666f, ArenaY = -266.66666f, ArenaZ = 101.0f;
constexpr float ArenaO = static_cast<float>(M_PI / 2.0);
constexpr uint32 BoundaryEntry = 900101;
constexpr uint32 WispEntry = 900102;
constexpr uint32 BoundaryMarkerCount = 24;
constexpr uint32 RivalCount = 5;
// The canonical rival roster (Protocol::RivalNames) must cover exactly one name per slot.
static_assert(Protocol::RivalNames.size() == RivalCount, "one canonical name per rival slot");
// C23 (AC-10): each slot summons its own template entry (Protocol::RivalEntries, paired 1:1
// with the names) so the client's per-entry query cache shows the five distinct names. The
// former single BotEntry (900100) lives on as slot 1's entry ('Brin').
static_assert(Protocol::RivalEntries.size() == RivalCount, "one template entry per rival slot");
// Protocol::ProtocolVersion is single-sourced in stormbreak_protocol.h (Protocol::ProtocolVersion) so the
// runtime and the unit tests read one wire version; the former local constant was relocated there.
// C17 contestant separation (AC-04/AC-08): the player holds the arena centre and the five rivals
// spawn on a pentagon at RivalSpawnRadius around the ANCHOR (no longer stacked ±5 on the player),
// at the azimuth midpoints between the four point-landmarks — six separated spawn points total.
constexpr float RivalSpawnRadius = 24.0f;
constexpr std::array<float, RivalCount> RivalSpawnAzimuthDeg = {{ 126.0f, 198.0f, 270.0f, 342.0f, 54.0f }};
// C19 (AC-11): the storm timeline, radii, and damage table moved to stormbreak_storm.h — the
// pure, unit-pinned production authority (grace, four shrink phases, sudden break). The former
// InitialRadius/ShrunkRadius/BoundaryDamage locals are gone; every storm number reads Storm::.
constexpr std::array<uint32, 3> GaleArcDamageByRank = {{ 24, 36, 48 }};
constexpr float GaleArcRange = 8.0f;
constexpr float GaleArcKnockback = 4.0f;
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
// C17: the normal ring is rotated 15 degrees off the landmark azimuths so no mob spawns
// centred in a landmark footprint (in particular not in the Dewfall pool at azimuth 234).
constexpr float PveRingOffsetDeg = 15.0f;
constexpr uint32 PveEliteCount = 2;
constexpr float PveEliteRadius = 6.0f;
// C21 (AC-09): kill and cache payouts roll from the pure seeded reward tables in
// stormbreak_reward.h (RewardTable::Normal/Elite/Cache) — deterministic per
// (match seed, reward token), so a re-delivered event can never re-roll. The former
// fixed Xp/Stormglass constants live on as the tables' exact weighted means.
// Phase C Gate C3: summon-only passive Stormglass caches arranged in a pentagon.
// Each is opened exactly once by a player standing within reach for its full reward.
constexpr uint32 CacheEntry = 900105;
constexpr uint32 CacheCount = 5;
// C17 (AC-08 useful navigation): one cache per landmark instead of the void-era tight pentagon.
// Azimuth/radius pairs place each cache in a landmark footprint, clear of its props/water:
// Zephyr Ring centre, Rootspire mound foot, Dewfall pool shore, Ember Orchard heart, and the
// Outer Drift cache past every shrink phase (r 27 > Storm phase-1 radius 24, inside only the
// opening radius 30) so late navigation matters.
constexpr std::array<float, CacheCount> CacheAzimuthDeg = {{ 90.0f, 162.0f, 234.0f, 306.0f, 18.0f }};
constexpr std::array<float, CacheCount> CacheRadius = {{ 20.0f, 15.5f, 13.5f, 20.0f, 27.0f }};
constexpr float CacheOpenRadius = 5.0f;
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
// combat or chases a mob into the boundary. PvE mobs never scan; only rival bots (roster
// entries) run the enabler, so pack neutrality is preserved.
constexpr float EngageRange = 8.0f;
constexpr uint32 EngageScanIntervalMs = 2000;
// Phase 4 Gate C13: rival AI ability-decision cadence. A rival in combat attempts one cast through
// the shared seam at this bounded interval (never every tick). Actual casts are further gated by each
// family's own cooldown (5–10 s), so this only bounds how often the AI *considers* casting.
constexpr uint32 AbilityDecisionIntervalMs = 1500;

static bool IsPveMobEntry(uint32 entry)
{
    return entry == MarauderEntry || entry == WardenEntry;
}

// C23 (AC-10): the rival-only AI branches key on the whole per-slot roster, not the former
// single BotEntry — all five entries share the 'stormbreak_rival' script with the PvE pack.
static bool IsRivalEntry(uint32 entry)
{
    return std::find(Protocol::RivalEntries.begin(), Protocol::RivalEntries.end(), entry)
        != Protocol::RivalEntries.end();
}

// C17: snap a summon position to the real arena floor. Map 44 now carries generated
// terrain (maps/0443232.map), so GetHeight resolves the ground under (x, y); summons
// stand on the mound/bowls instead of hovering at a fixed void height. The fallback
// (ArenaZ) only fires if the grid file is absent — the pre-C17 void behaviour.
static float ArenaGroundZ(WorldObject* ref, float x, float y)
{
    float const z = ref->GetMap()->GetHeight(x, y, ArenaZ + 20.0f, true);
    return z > INVALID_HEIGHT ? z + 0.05f : ArenaZ;
}

struct PveMob
{
    ObjectGuid guid;
    bool elite;
};

// Per-caster ability state (Phase 4 Gate C13). Everything one contestant needs to cast through the
// shared Cast* seam: their loadout, per-family last-cast timestamps (indexed by AbilitySpec::CooldownIndex,
// GaleArc..Rootsnare -> 0..3), and absorb shield. The PLAYER keeps the canonical copy in State's own
// loadout/lastCast/shield fields (unchanged, so every existing record/hook stays byte-identical); each
// RIVAL BOT carries its own instance in State::botAbilities, so an AI cast gates on the same per-family
// cooldowns and rank rules as the player through one code path — never a parallel implementation.
struct AbilityState
{
    Loadout::Board loadout{};
    std::array<std::chrono::steady_clock::time_point, 4> lastCast{};
    uint32 shield = 0;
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
    // Per-rival-bot ability state (Phase 4 Gate C13): keyed by the bot's GUID, seeded in StartMatch
    // when each rival is summoned so the AI can cast through the shared Cast* seam with its own loadout,
    // per-family cooldowns, and shield. Kept in the trailer (after lastCast), so HandleEnter's positional
    // aggregate initializer leaves it fresh; replay/cleanup clear it exactly like pveKillers.
    std::unordered_map<ObjectGuid, AbilityState> botAbilities{};
    // P1.2 activation replay guard: highest action-bar requestId consumed this session.
    // Protocol::IsNewerRequest gates every ActionBarActivate frame against it, so a
    // duplicated / replayed frame can never double-cast. Trailer member — default 0
    // (the client starts at 1), and a fresh session (enter or replay) starts clean.
    uint32 lastActivationRequest = 0;
    // P1.1 explicit Leave surface: the in-arena Warden gatekeeper. StartMatch summons the
    // SAME template the Northshire gatekeeper uses (Gate::NpcEntry, ScriptName
    // 'stormbreak_warden_gate'), so the identical gossip contract — which already offers
    // Gate::LeaveLabel to a player with a live session — exists on the arena map with no
    // second script and no DB spawn. Session-tracked like every other match summon:
    // despawned in Cleanup (counted on the CLEANUP line) and on replay. Trailer member —
    // default-initialised, so HandleEnter's positional aggregate leaves it empty.
    ObjectGuid gateWarden{};
    // C19 storm production state (AC-11): the current storm phase (Storm::GracePhase until the
    // first scheduled shrink, then 1..Storm::PhaseCount, then Storm::SuddenBreakPhase) and how
    // many sudden-break ticks have already burned (drives the escalation). Trailer members —
    // default-initialised, reset on replay.
    uint32 stormPhase = Storm::GracePhase;
    uint32 breakTicks = 0;
    // C20 match resolution (AC-04/AC-05): the pure placement/elimination model (slots mirror
    // the ledger), rival-death killer capture (the pveKillers idiom — RivalAI::JustDied
    // records, ConsumeEliminatedRivals reads and erases), the player's PvE kill tally for
    // the RESULT record, and the FIGHT timestamp survival time is measured from. Trailer
    // members — default-initialised, reset on replay.
    Resolution::Match resolution{};
    std::unordered_map<ObjectGuid, uint32> rivalKillers{};
    uint32 creaturesDefeated = 0;
    std::chrono::steady_clock::time_point fightStart{};
    // C21 (AC-09): the match's reward seed. Every kill/cache payout is
    // RewardTable::Roll(table, rewardSeed, token) — a pure function, so a re-delivered
    // event re-rolls the identical reward and the ledger's exact-once claim does the
    // rest. Minted per match in StartMatch (guid + generation, so replays re-seed) and
    // stated on the FIGHT record. Trailer member — default-initialised, reset on replay.
    uint64 rewardSeed = 0;
};

static std::unordered_map<ObjectGuid, State> Sessions;
static uint32 NextGeneration = 1;

// P1.4 stage 2A: the match directory — the internal ownership structure the shared
// match hangs off (design §3's Matches/PlayerMatch/BotMatch/NextMatchId collapsed
// into one pure, tested registry). Kept in lockstep with Sessions at every lifecycle
// transition (enter, rival summon, replay, cleanup); nothing reads it for gameplay
// yet, so the H=1 practice runtime is byte-identical. Stage 2B moves the deferred
// guards and summon-owner resolution onto it.
static Roster::Directory MatchDirectory;

// P1.4 stage 2B-2: the match-owned timer pump. Deferred match actions migrate off
// player->m_Events — which dies with its host player, so a match timer could never
// outlive one human's exit — onto this module-owned scheduler, pumped once per world
// tick by the MatchPump WorldScript below. Every migrated closure captures
// (matchId, generation) and re-checks MatchDirectory.GuardHolds when it fires, so a
// stale capture is dropped, never applied to a successor match (design §4/§8 stage 2).
// Migrated families: countdown, storm phase/damage, result/end cleanup, and
// Rootsnare restore. Map-owned summons and replay identity remain later slices.
static TaskScheduler MatchScheduler;

// GUID -> owning match (a human's or a tracked rival summon's), through the
// directory's participant index.
static Roster::Match* MatchOf(ObjectGuid guid)
{
    return MatchDirectory.FindByParticipant(guid.GetRawValue());
}

// Resolve a rival bot's ledger slot (1..RivalCount) from its GUID, or Ledger::InvalidSlot
// when the GUID is not one of this match's rivals. Shared by the AI cast decision and the
// C18 AI sub-capability records so slot attribution has one authority.
//
// P1.4 stage 2B-2 (owner resolution): the directory answers first. `state.bots` is a
// SESSION-scoped array, so it can only ever name the rivals of the one human whose State
// was passed in; in a two-human match the other human's session knows none of them and the
// legacy scan would attribute every rival action to Ledger::InvalidSlot. The directory is
// the shared authority — it holds every participant of the match regardless of which human
// enrolled them — so slot attribution stays correct from either side. Only non-human
// participants resolve here: OwnerSlotOf's contract is rival-only, and a human GUID must
// keep falling through to InvalidSlot exactly as before. Rivals enroll at
// Roster::BotSlot(1, i) == i + 1, so for the H=1 practice runtime the directory returns the
// identical slot the scan did and the solo SBREC stream stays byte-identical.
static uint32 OwnerSlotOf(State const& state, ObjectGuid guid)
{
    if (Roster::Participant const* participant = MatchDirectory.ParticipantOf(guid.GetRawValue()))
        if (!participant->human)
            return participant->slot;
    for (uint32 i = 0; i < RivalCount; ++i)
        if (state.bots[i] == guid)
            return i + 1;
    return Ledger::InvalidSlot;
}

// P1.4 stage 2B-2 (map-owned summons): resolve the HUMAN whose session hosts a
// match-owned creature. This replaces `summon->GetSummonerGUID()` at every AI site.
//
// Making the summons map-owned deliberately cut the summoner link, so GetSummonerGUID()
// is now ObjectGuid::Empty on every rival and PvE mob. Every AI path used it to find its
// session (`Sessions.find(summon->GetSummonerGUID())`), so left unchanged they would all
// early-return and the rivals would stand inert: no casts, no aggro records, no warden
// pulses, no death attribution. Pure unit tests cannot see that — it only appears in a
// live match — so this seam is the one authority for creature -> owning human.
//
// The directory is the correct source: it holds every participant of the match no matter
// which human enrolled them, so this resolves from either side of a shared match. We take
// the match the creature belongs to, then its human participant; the session map is keyed
// by the human's GUID. For H=1 this returns exactly the summoner the old call returned,
// keeping the solo runtime byte-identical.
//
// H>=2 correctness: callers use the returned human to pick BOTH the chat target and the
// State whose `bots` array they index, so "any human of the match" is NOT good enough once
// a match holds two of them — the answer must be the human whose session actually tracks
// this creature. Today only one human is ever enrolled (HumanSlot(1, 0) at entry), so the
// two rules agree; rather than leave that as a trap that only fires in a live two-client
// match, a multi-human match disambiguates through the session that owns the creature and
// only then falls back to the first enrolled human.
//
// The session scan is also the fallback for a creature summoned before this change (or one
// the directory never enrolled), so it still resolves rather than silently going inert.
static ObjectGuid OwningHumanOf(Creature const* creature)
{
    if (!creature)
        return ObjectGuid::Empty;

    ObjectGuid const guid = creature->GetGUID();

    // Which session tracks this creature: the authority for "whose State do I read".
    auto trackingSession = [&guid]() -> ObjectGuid
    {
        for (auto const& [humanGuid, session] : Sessions)
        {
            for (ObjectGuid botGuid : session.bots)
                if (botGuid == guid)
                    return humanGuid;
            for (PveMob const& mob : session.pveMobs)
                if (mob.guid == guid)
                    return humanGuid;
            if (session.gateWarden == guid)
                return humanGuid;
        }
        return ObjectGuid::Empty;
    };

    if (Roster::Match const* match = MatchDirectory.FindByParticipant(guid.GetRawValue()))
    {
        ObjectGuid firstHuman = ObjectGuid::Empty;
        uint32 humans = 0;
        for (Roster::Participant const& participant : match->participants)
            if (participant.human)
            {
                ++humans;
                if (!firstHuman)
                    firstHuman = ObjectGuid(participant.guid);
            }

        // Solo match: the single human is both the tracker and the target. O(1), and
        // identical to what GetSummonerGUID() answered before the summons went map-owned.
        if (humans <= 1)
            return firstHuman;

        if (ObjectGuid const tracked = trackingSession())
            return tracked;
        return firstHuman;
    }

    return trackingSession();
}

// C24 (AC-14): server-log correlation seam. Every match-lifecycle transition writes one
// LOG_INFO line keyed by the match identity, so the worldserver log alone correlates match
// ID, participant GUIDs, action/result, and cleanup outcome against the client-observed
// SBREC stream. P1.4 stage 2B: when the directory knows the GUID the key is the GUID-free
// Roster::MatchKey ("M<id>:<generation>" — the id the ROSTER wire record states, so both
// humans' evidence greps agree without knowing either GUID); a GUID no longer enrolled
// (e.g. FORFEIT logged after Close) falls back to the legacy guid:generation key. Purely
// additive observability: no gameplay read/write, no wire change. The `morphdeck` logger is
// enabled at runtime in the (gitignored) env/dist/etc/worldserver.conf; without it these
// lines fall to the root logger.
// The "match=..." prefix of one correlation line, resolved from the directory
// while the GUID is still enrolled. Split from LogMatch so Cleanup can capture
// the MatchKey-form prefix BEFORE Directory::Close — the CLEANUP line must
// carry the same "M<id>:<gen>" key as every other line of its match (2B-core
// review N-1), not the legacy fallback Close would force.
static std::string MatchLogKey(ObjectGuid guid, uint32 generation)
{
    if (Roster::Match const* match = MatchOf(guid))
        return Acore::StringFormat("match={} owner={}",
            Roster::MatchKey(match->id, generation), guid.ToString());
    return Acore::StringFormat("match={}:{}", guid.ToString(), generation);
}

static void LogMatch(ObjectGuid guid, uint32 generation, std::string_view what)
{
    LOG_INFO("morphdeck.stormbreak", "{} {}", MatchLogKey(guid, generation), what);
}

// P1.4 stage 2B-2 note N-4 (acceptance verdict): the consistency assertion the verdict asks
// for, instead of relying on OwningHumanOf's fallback to paper over directory drift.
//
// The session's `bots` array and the directory's participant list are two ledgers of the
// same field, and the array index IS the ledger slot (bots[i] -> BotSlot(1, i)), which is
// exactly what OwnerSlotOf reads back. Comparing them turns a refused/inconsistent enroll
// from a one-shot LOG_ERROR at summon time into an observable state at the point the field
// is complete. Observability only: no gameplay read/write, no wire change, and the clean
// case is a single DRIFT line under the same match key as every other lifecycle line, so
// evidence greps see "the ledgers agreed" rather than having to infer it from silence.
// P1.4 stage 2B-2 note N-3 (acceptance verdict): the enroll-refused recovery, lifted out of
// the three-deep nesting at the entry site so the two near-duplicate LOG_ERROR + Enroll
// blocks live in ONE place and a future edit cannot update one branch and miss the other.
// Behaviour is unchanged from the 2B-core review N-5 response.
//
// A refused enroll means a stale index entry is desynchronizing the directory from Sessions
// (the Gate just admitted this player, so no live session owns the GUID). Recover instead of
// leaking: close the match the stale entry points at — freeing the GUID — and retry once,
// loudly logged (design NB-6). If even the retry is refused, close the fresh match too so
// neither match leaks; StartMatch then hard-fails the uncorrelatable session and tears it
// down. Returns whether the human ended up enrolled, so a caller can branch without
// re-deriving it from the directory.
static bool EnrollHumanOrRecover(uint32 matchId, ObjectGuid guid)
{
    auto enroll = [matchId, guid]
    {
        return MatchDirectory.Enroll(matchId, guid.GetRawValue(), Roster::HumanSlot(1, 0), true);
    };

    if (enroll())
        return true;

    Roster::Match const* stale = MatchOf(guid);
    LOG_ERROR("morphdeck.stormbreak",
        "stormbreak: directory enroll refused for player {} in match {} — closing stale match {}",
        guid.ToString(), matchId, stale ? stale->id : 0);
    if (stale)
        MatchDirectory.Close(stale->id);

    if (enroll())
        return true;

    MatchDirectory.Close(matchId);
    LOG_ERROR("morphdeck.stormbreak",
        "stormbreak: directory enroll for player {} refused again — match {} closed, "
        "session will hard-fail at match start", guid.ToString(), matchId);
    return false;
}

static void ReportDirectoryDrift(ObjectGuid guid, uint32 generation, Roster::Match const* match,
    State const& state)
{
    std::array<Roster::TrackedSummon, RivalCount> tracked{};
    for (uint32 i = 0; i < RivalCount; ++i)
        tracked[i] = { state.bots[i].GetRawValue(), Roster::BotSlot(1, i) };

    Roster::Drift const drift = Roster::MeasureDrift(match, std::span<Roster::TrackedSummon const>(tracked));
    LogMatch(guid, generation, Acore::StringFormat("DRIFT tracked={} missing={} misslotted={}",
        drift.tracked, drift.missing, drift.misslotted));
    if (!drift.Clean())
        LOG_ERROR("morphdeck.stormbreak",
            "stormbreak: directory drift in match {} — {} tracked rival(s), {} not enrolled, "
            "{} enrolled at the wrong slot; slot attribution is running on the session-scan "
            "fallback", match ? match->id : 0, drift.tracked, drift.missing, drift.misslotted);
}

// C24 (AC-14): rival-AI update cost accumulator — the "AI decision cost" half of the
// performance evidence. RivalAI::UpdateAI wraps its body with two steady_clock reads and
// accumulates here; the `.stormbreak perf` dev command reports and resets the window.
// Not a gameplay state: never read by any decision, cleared on read.
struct AiPerfWindow
{
    uint64 updates = 0;
    uint64 totalUs = 0;
    uint64 maxUs = 0;
};
static AiPerfWindow RivalAiPerf;

static bool IsCurrent(ObjectGuid guid, uint32 generation)
{
    auto it = Sessions.find(guid);
    return it != Sessions.end() && it->second.generation == generation;
}

static void Cleanup(Player* player, bool restore);
static void StartMatch(ObjectGuid guid, uint32 generation);

// P1.4 stage 2B-2: the match-owned countdown is arrival-aware. A far teleport removes
// the player from the world until WORLDPORT_ACK; advancing against wall time could therefore
// finish the countdown before the human existed on ArenaMap, leaving StartMatch's former
// `!player` return to leak the session/directory match. This single repeating task probes once
// per second, consumes a cue only after arrival, and aborts loudly after a bounded wait.
static void Countdown(ObjectGuid guid, uint32 matchId, uint32 generation, uint32 number,
    TaskContext context)
{
    uint32 const probes = Roster::ArrivalProbeNumber(context.GetRepeatCounter());
    Player* connected = ObjectAccessor::FindConnectedPlayer(guid);
    Roster::ArrivalAction const action = Roster::DecideArrivalAction(
        MatchDirectory.GuardHolds(matchId, generation), IsCurrent(guid, generation), connected,
        connected && connected->IsInWorld(), connected && connected->GetMapId() == ArenaMap, probes);
    if (action == Roster::ArrivalAction::Drop)
    {
        LOG_INFO("morphdeck.stormbreak", "{} COUNTDOWN_DROP step={} probes={} reason=stale",
            Roster::MatchKey(matchId, generation), number, probes);
        return;
    }
    if (action == Roster::ArrivalAction::Abort)
    {
        LOG_ERROR("morphdeck.stormbreak",
            "{} COUNTDOWN_ABORT step={} probes={} connected={} in_world={} map={}",
            MatchLogKey(guid, generation), number, probes, connected ? 1 : 0,
            connected && connected->IsInWorld() ? 1 : 0, connected ? connected->GetMapId() : 0);
        if (connected && IsCurrent(guid, generation) && connected->IsInWorld())
            Cleanup(connected, true);
        else
        {
            // A disconnected or mid-transfer player has no safe world context for summon lookup
            // or a second TeleportTo. Forget the memory-owned state immediately; logout/map
            // lifecycle cleanup handles world objects if the player later materialises.
            Sessions.erase(guid);
            MatchDirectory.Close(matchId);
        }
        return;
    }
    if (action == Roster::ArrivalAction::Wait)
    {
        context.Repeat(1s);
        return;
    }

    if (number)
    {
        connected->GetSession()->SendAreaTriggerMessage("Stormbreak — {}", number);
        context.Schedule(1s, [guid, matchId, generation, number](TaskContext next)
            { Countdown(guid, matchId, generation, number - 1, next); });
        return;
    }

    connected->GetSession()->SendAreaTriggerMessage("FIGHT!");
    StartMatch(guid, generation);
}

// C19 (AC-11): the server-owned storm damage tick — ONE authority for the player AND the rival
// bots. Every Storm::TickIntervalMs it applies the current phase's percent-of-max-health burn to
// each contestant the storm bites: nobody during the opening grace, only contestants outside the
// safe radius during the four shrink phases, and EVERYONE once the sudden break starts (with the
// per-tick escalation Storm::DamagePctAt drives off breakTicks). The player keeps the pre-C19
// surface — "The storm burns!" + environmental fire damage — so the client's outside-danger HUD
// state is untouched; a burned rival additionally emits an additive AISTORM record so AI storm
// damage is observable from the same record stream every other proof uses.
static void StormTick(ObjectGuid guid, uint32 matchId, uint32 generation, TaskContext context)
{
    if (Roster::DecideDeferredAction(MatchDirectory.GuardHolds(matchId, generation)) ==
        Roster::DeferredAction::Drop)
        return;

    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.radius <= 0.0f ||
        it->second.ended)
        return;
    State& state = it->second;

    if (state.stormPhase != Storm::GracePhase)
    {
        uint32 const pct = Storm::DamagePctAt(state.stormPhase, state.breakTicks);
        if (state.stormPhase >= Storm::SuddenBreakPhase)
            ++state.breakTicks;

        float const dx = player->GetPositionX() - ArenaX;
        float const dy = player->GetPositionY() - ArenaY;
        if (Storm::StormBites(state.stormPhase, Storm::OutsideSafety(dx * dx + dy * dy, state.radius)))
        {
            player->GetSession()->SendAreaTriggerMessage("The storm burns!");
            player->EnvironmentalDamage(DAMAGE_FIRE, Storm::TickDamage(pct, player->GetMaxHealth()));
        }

        for (ObjectGuid botGuid : state.bots)
        {
            Creature* bot = ObjectAccessor::GetCreature(*player, botGuid);
            if (!bot || !bot->IsAlive())
                continue;
            float const bx = bot->GetPositionX() - ArenaX;
            float const by = bot->GetPositionY() - ArenaY;
            if (!Storm::StormBites(state.stormPhase, Storm::OutsideSafety(bx * bx + by * by, state.radius)))
                continue;
            uint32 const damage = Storm::TickDamage(pct, bot->GetMaxHealth());
            Unit::DealDamage(bot, bot, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE);
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=AISTORM|slot={}|dmg={}|hp={}", Protocol::ProtocolVersion,
                OwnerSlotOf(state, botGuid), damage, bot->IsAlive() ? bot->GetHealth() : 0);
        }
    }

    context.Repeat(std::chrono::milliseconds(Storm::TickIntervalMs));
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

// Seed a fresh loadout for the match: Gale Arc and Ember Bloom take slots 0 and 1 at rank 1,
// so both action-bar keys are castable from t=0 before any shard is earned.
static void SeedGaleArc(State& state)
{
    state.loadout = {};
    Loadout::ApplyShard(state.loadout, Loadout::Ability::GaleArc);
    Loadout::ApplyShard(state.loadout, Loadout::Ability::EmberBloom);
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
        float x = ArenaX + state.radius * std::cos(angle);
        float y = ArenaY + state.radius * std::sin(angle);
        if (Creature* marker = player->SummonCreature(BoundaryEntry, x, y, ArenaGroundZ(player, x, y),
            angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.boundary.push_back(marker->GetGUID());
    }
}

static void EnsureWisps(Player* player, State& state)
{
    // Respawn below cap only; a failed summon simply leaves the flock short this pass.
    for (std::size_t i = state.wisps.size(); i < WispCap; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / WispCap);
        float x = ArenaX + WispSpawnRadius * std::cos(angle);
        float y = ArenaY + WispSpawnRadius * std::sin(angle);
        if (Creature* wisp = player->SummonCreature(WispEntry, x, y, ArenaGroundZ(player, x, y) + 1.5f,
            angle, TEMPSUMMON_MANUAL_DESPAWN))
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
        float angle = static_cast<float>(2.0 * M_PI * i / PveNormalCount + PveRingOffsetDeg * M_PI / 180.0);
        float x = ArenaX + PveNormalRadius * std::cos(angle);
        float y = ArenaY + PveNormalRadius * std::sin(angle);
        if (Creature* mob = player->SummonCreature(MarauderEntry, x, y, ArenaGroundZ(player, x, y),
            angle, TEMPSUMMON_MANUAL_DESPAWN))
            state.pveMobs.push_back({ mob->GetGUID(), false });
    }
    for (uint32 i = 0; i < PveEliteCount; ++i)
    {
        float angle = static_cast<float>(2.0 * M_PI * i / PveEliteCount);
        float x = ArenaX + PveEliteRadius * std::cos(angle);
        float y = ArenaY + PveEliteRadius * std::sin(angle);
        if (Creature* elite = player->SummonCreature(WardenEntry, x, y, ArenaGroundZ(player, x, y),
            angle, TEMPSUMMON_MANUAL_DESPAWN))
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

        // C21 (AC-09): the payout rolls from the kind's seeded table — pure in
        // (rewardSeed, token), so this exact mob's death always rolls this exact reward.
        Ledger::Reward const rolled = RewardTable::Roll(elite ? RewardTable::Elite : RewardTable::Normal,
            state.rewardSeed, token);
        uint32 const xp = rolled.xp;
        uint32 const stormglass = rolled.stormglass;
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
            // then emit the original player KILL record byte-for-byte. The creatures-defeated
            // tally feeds the C20 RESULT summary.
            ++state.creaturesDefeated;
            GrantStormglass(state, stormglass);
            GrantExperience(player, state, xp);
            // remaining reflects the post-erase count so consumers can track the pack draining.
            // token (C21, additive) names the roll input, so the payout is recomputable
            // offline from the FIGHT record's reward_seed alone.
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=KILL|kind={}|xp={}|sg={}|remaining={}|token={}",
                Protocol::ProtocolVersion, elite ? "elite" : "normal", xp, stormglass, state.pveMobs.size(), token);
        }
        else
        {
            // Bot kill — the rival's ledger slot already grew inside ClaimReward above. The
            // player's mirror and progression are untouched. Emit an honest additive record
            // reporting the owning bot's post-reward model level/xp and Stormglass.
            Ledger::Slot const& slot = state.ledger.slots[owner];
            // C20 (AC-05 shared vitals): the progression model is now the rival's real-vitals
            // authority — rivals spawn at the model's BaseMaxHp (100, via the retuned creature
            // template) — so any level-up this claim resolved grows the LIVE creature to the
            // model ceiling and heals it by the growth, exactly the player's +12/heal-12 rule.
            // The `<` guard makes a stale-template (pre-retune) rival a no-op, never a nerf.
            if (owner >= 1 && owner <= RivalCount)
                if (Creature* rival = ObjectAccessor::GetCreature(*player, state.bots[owner - 1]);
                    rival && rival->IsAlive() && rival->GetMaxHealth() < slot.model.maxHp)
                {
                    uint32 const growth = slot.model.maxHp - rival->GetMaxHealth();
                    rival->SetMaxHealth(slot.model.maxHp);
                    rival->SetHealth(Progression::CappedHeal(rival->GetHealth(), slot.model.maxHp, growth));
                }
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=KILL|owner=bot|slot={}|kind={}|level={}|xp={}|sg={}|remaining={}|token={}",
                Protocol::ProtocolVersion, owner, elite ? "elite" : "normal", slot.model.level, slot.model.xp,
                slot.stormglass, state.pveMobs.size(), token);
        }
    }
}

static void SummonCaches(Player* player, State& state)
{
    // Summon-only passive caches, one per landmark (C17): the cache positions ARE the
    // navigation loop — reaching every cache means visiting every landmark. A failed
    // summon simply leaves the set short for this match; it never aborts the fight.
    for (uint32 i = 0; i < CacheCount; ++i)
    {
        float angle = static_cast<float>(CacheAzimuthDeg[i] * M_PI / 180.0);
        float x = ArenaX + CacheRadius[i] * std::cos(angle);
        float y = ArenaY + CacheRadius[i] * std::sin(angle);
        if (Creature* cache = player->SummonCreature(CacheEntry, x, y, ArenaGroundZ(player, x, y),
            angle, TEMPSUMMON_MANUAL_DESPAWN))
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
        float x = ArenaX + MoteSpawnRadius * std::cos(angle);
        float y = ArenaY + MoteSpawnRadius * std::sin(angle);
        if (Creature* mote = player->SummonCreature(MoteEntry, x, y, ArenaGroundZ(player, x, y) + 0.5f,
            angle, TEMPSUMMON_MANUAL_DESPAWN))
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
        auto consider = [&](Unit* candidate, bool isBot)
        {
            if (!candidate || !candidate->IsAlive() || candidate->GetHealth() >= candidate->GetMaxHealth())
                return;
            // C18 (AC-10 recover tuning): a rival bot only claims a mote when it is wounded
            // enough to NEED one — the same threshold its disengage decision uses — so a
            // barely-scratched multi-thousand-HP bot brushing the ring cannot drain all
            // three motes 40 points at a time in the opening scrum (observed in the C18
            // probe: remaining 2->1->0 before any contestant meaningfully needed a heal).
            // The player's gate is unchanged: on the 100-HP match scale any wound counts.
            if (isBot && !Protocol::ShouldDisengage(static_cast<uint32>(candidate->GetHealth()),
                static_cast<uint32>(candidate->GetMaxHealth())))
                return;
            float candidateDistance = mote->GetDistance(candidate);
            if (candidateDistance <= distance)
            {
                target = candidate;
                distance = candidateDistance;
            }
        };
        consider(player, false);
        for (ObjectGuid botGuid : state.bots)
            consider(ObjectAccessor::GetCreature(*player, botGuid), true);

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

// C19 (AC-11): one scheduled storm phase transition. Phases 1..Storm::PhaseCount contract the
// boundary to the documented radius and re-render it; the SHRINK record keeps its frozen
// `radius` field (the client HUD keys on it) and additively gains `phase_n`/`dmg_pct` so the
// documented phase constants are visible on the wire. Storm::SuddenBreakPhase does NOT move
// the boundary — the safe zone FAILS: a BREAK record announces the escalation and StormTick
// burns every contestant from the next tick on, forcing the match to resolve.
static void StormPhaseAdvance(ObjectGuid guid, uint32 matchId, uint32 generation, uint32 phase)
{
    if (Roster::DecideDeferredAction(MatchDirectory.GuardHolds(matchId, generation)) ==
        Roster::DeferredAction::Drop)
        return;

    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;
    it->second.stormPhase = phase;
    if (phase >= Storm::SuddenBreakPhase)
    {
        ChatHandler(player->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=BREAK|dmg_pct={}|step_pct={}", Protocol::ProtocolVersion,
            Storm::DamagePctAt(phase, 0), Storm::SuddenBreakStepPct);
        player->GetSession()->SendAreaTriggerMessage("The storm breaks!");
        return;
    }
    it->second.radius = Storm::RadiusForPhase(phase);
    RenderBoundary(player, it->second);
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=SHRINK|radius={:.0f}|phase_n={}|dmg_pct={}", Protocol::ProtocolVersion,
        it->second.radius, phase, Storm::DamagePctAt(phase, 0));
    player->GetSession()->SendAreaTriggerMessage("The storm shrinks!");
}

static void Cleanup(Player* player, bool restore);

static void EndMatch(ObjectGuid guid, uint32 matchId, uint32 generation, char const* result,
    TaskContext context)
{
    if (Roster::DecideDeferredAction(MatchDirectory.GuardHolds(matchId, generation)) ==
        Roster::DeferredAction::Drop)
        return;

    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    it->second.ended = true;
    State const& state = it->second;
    SendRecord(player, state, result);
    // C20 (AC-04): the settled result summary — the player's placement (crowned 1 on victory,
    // the live count at the moment of death on defeat), eliminations credited to the player,
    // creatures defeated, Stormglass, and survival time from FIGHT. Emitted exactly once,
    // latched by the same `ended` flag as the frozen VICTORY/DEFEAT record above.
    uint32 const timeMs = static_cast<uint32>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - state.fightStart).count());
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=RESULT|placement={}|elims={}|kills={}|sg={}|time_ms={}",
        Protocol::ProtocolVersion, state.resolution.placement[Resolution::PlayerSlot],
        state.resolution.eliminations[Resolution::PlayerSlot], state.creaturesDefeated,
        state.stormglass, timeMs);
    LogMatch(guid, generation, Acore::StringFormat(
        "RESULT outcome={} placement={} elims={} kills={} sg={} time_ms={}", result,
        state.resolution.placement[Resolution::PlayerSlot],
        state.resolution.eliminations[Resolution::PlayerSlot], state.creaturesDefeated,
        state.stormglass, timeMs));
    player->GetSession()->SendAreaTriggerMessage(std::string_view(result) == "VICTORY" ? "You win!" : "You fell!");
    SendHud(player, "Placement {} — {} eliminations, {} creatures",
        state.resolution.placement[Resolution::PlayerSlot],
        state.resolution.eliminations[Resolution::PlayerSlot], state.creaturesDefeated);
    context.Schedule(3s, [guid, matchId, generation](TaskContext /*cleanup*/)
    {
        if (Roster::DecideDeferredAction(MatchDirectory.GuardHolds(matchId, generation)) ==
            Roster::DeferredAction::Drop)
            return;
        Player* current = ObjectAccessor::FindPlayer(guid);
        if (current && IsCurrent(guid, generation))
            Cleanup(current, true);
    });
}

// C20 (AC-04/AC-05): settle rival eliminations exactly once through the pure resolution model.
// A tracked rival that is dead — or vanished entirely — eliminates its slot: placement is the
// live contestant count at that moment, remaining decrements exactly once (the model rejects a
// re-delivered death), and the killer captured at death time is credited its elimination. An
// unattributed death (the storm's self-attributed burn, a PvE mob, an unknown/environment kill)
// places the victim but credits nobody. Each fresh elimination emits the additive ELIM record
// plus a non-chat HUD line, so eliminations are legible with the chat window closed.
static void ConsumeEliminatedRivals(Player* player, State& state)
{
    for (uint32 i = 0; i < RivalCount; ++i)
    {
        uint32 const slot = i + 1;
        if (!state.bots[i] || !Resolution::IsAlive(state.resolution, slot))
            continue;
        Creature* bot = ObjectAccessor::GetCreature(*player, state.bots[i]);
        if (bot && bot->IsAlive())
            continue;

        uint32 killer = Resolution::UnattributedSlot;
        if (auto killerIt = state.rivalKillers.find(state.bots[i]); killerIt != state.rivalKillers.end())
        {
            killer = killerIt->second;
            state.rivalKillers.erase(killerIt);
        }
        Resolution::Elimination const elim = Resolution::Eliminate(state.resolution, slot, killer);
        if (!elim.fresh)
            continue;

        if (killer < Resolution::ContestantCount && killer != slot)
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=ELIM|slot={}|placement={}|remaining={}|by={}",
                Protocol::ProtocolVersion, slot, elim.placement, elim.remaining, killer);
        else
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=ELIM|slot={}|placement={}|remaining={}|by=none",
                Protocol::ProtocolVersion, slot, elim.placement, elim.remaining);
        LogMatch(player->GetGUID(), state.generation, Acore::StringFormat(
            "ELIM slot={} guid={} placement={} remaining={} by={}", slot, state.bots[i].ToString(),
            elim.placement, elim.remaining,
            killer < Resolution::ContestantCount && killer != slot ? std::to_string(killer) : "none"));
        SendHud(player, "Rival down — {} remain", elim.remaining);
    }
}

static void ResultTick(ObjectGuid guid, uint32 matchId, uint32 generation, TaskContext context)
{
    if (Roster::DecideDeferredAction(MatchDirectory.GuardHolds(matchId, generation)) ==
        Roster::DeferredAction::Drop)
        return;

    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;
    State& state = it->second;

    ConsumeDeadWisps(player, state);
    ConsumeDeadPveMobs(player, state);
    ConsumeMotes(player, state);
    ConsumeEliminatedRivals(player, state);

    // The player's death is checked FIRST (C20): a dead player is never the sole survivor,
    // so on the simultaneous-death tick the match settles DEFEAT — and without this branch
    // leading, a match whose player AND rivals all fell could never settle at all. The
    // player's elimination records their placement at the moment of death; the killing
    // rival is not tracked (players have no JustDied seam here), so it is unattributed.
    if (!player->IsAlive())
    {
        Resolution::Elimination const elim =
            Resolution::Eliminate(state.resolution, Resolution::PlayerSlot, Resolution::UnattributedSlot);
        if (elim.fresh)
        {
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=ELIM|slot=0|placement={}|remaining={}|by=none",
                Protocol::ProtocolVersion, elim.placement, elim.remaining);
            LogMatch(guid, generation, Acore::StringFormat(
                "ELIM slot=0 guid={} placement={} remaining={} by=none", guid.ToString(),
                elim.placement, elim.remaining));
        }
        EndMatch(guid, matchId, generation, "DEFEAT", context);
    }
    else if (Resolution::SoleSurvivor(state.resolution, Resolution::PlayerSlot))
    {
        // Victory settles through the same model: the crown assigns placement 1 exactly
        // once (a repeat returns NoPlacement, and EndMatch is latched by `ended` anyway).
        Resolution::Crown(state.resolution, Resolution::PlayerSlot);
        EndMatch(guid, matchId, generation, "VICTORY", context);
    }
    else
        context.Repeat(1s);
}

static void StartMatch(ObjectGuid guid, uint32 generation)
{
    Player* player = ObjectAccessor::FindPlayer(guid);
    auto it = Sessions.find(guid);
    if (!player || it == Sessions.end() || it->second.generation != generation)
        return;

    // P1.4 stage 2B: the directory is authoritative for match identity from here on —
    // the reward seed, the ROSTER record, and the rival enrollments all read it. A live
    // session whose human is not enrolled is a bookkeeping desync, not a playable match:
    // hard-fail and tear the session down rather than start an uncorrelatable match.
    Roster::Match* match = MatchOf(guid);
    if (!match)
    {
        LOG_ERROR("morphdeck.stormbreak",
            "stormbreak: session {} gen {} has no directory match — aborting match start",
            guid.ToString(), generation);
        Cleanup(player, true);
        return;
    }

    it->second.radius = Storm::InitialRadius;
    SeedGaleArc(it->second);
    // C21 (AC-09): mint this match's reward seed — reproducible from (matchId, generation),
    // fresh per replay because Replay bumps the generation. Every reward roll this match
    // reads it, so the whole payout stream is replayable from the FIGHT record alone.
    it->second.rewardSeed = Roster::RewardSeed(match->id, generation);
    RenderBoundary(player, it->second);
    uint32 spawnedCount = 0;
    for (uint32 i = 0; i < RivalCount; ++i)
    {
        // C17: rivals take the five separated pentagon points around the anchor (AC-04/AC-08)
        // and face the centre; they immediately chase inward, so the opening seconds show
        // real cross-arena movement instead of a stacked scrum on the player.
        float const azimuth = static_cast<float>(RivalSpawnAzimuthDeg[i] * M_PI / 180.0);
        float const x = ArenaX + RivalSpawnRadius * std::cos(azimuth);
        float const y = ArenaY + RivalSpawnRadius * std::sin(azimuth);
        // P1.4 stage 2B-2 (map-owned summons): the rivals belong to the MATCH, not to the
        // human who happened to trigger the start. Summoning through the map with a null
        // summoner cuts the per-player summoner link, so one human leaving a shared match can
        // no longer drag the shared field down with them; the match's own cleanup path stays
        // the single despawn authority. Ownership is tracked in the directory by the Enroll
        // below, not by the summoner pointer. Visibility is unchanged (visibleBySummonerOnly
        // defaults false), and the player-summon path's own two post-Map steps are replayed
        // here so behaviour is otherwise byte-identical:
        //   1. SetTempSummonType — WorldObject::SummonCreature applies this AFTER InitStats,
        //      which is the ONLY reason TEMPSUMMON_MANUAL_DESPAWN survives; InitStats rewrites
        //      a duration-0 manual summon to TEMPSUMMON_DEAD_DESPAWN. Without this line the
        //      rivals would self-despawn the moment they die and the ELIM/reward paths, which
        //      look their corpses up by GUID, would silently find nothing.
        //   2. SetPhaseMask — a summonerless Map summon lands in PHASEMASK_NORMAL rather than
        //      inheriting the summoner's phase; mirroring the player's phase keeps the rivals
        //      visible to the match exactly as before.
        Position const spawn(x, y, ArenaGroundZ(player, x, y),
            Position::NormalizeOrientation(azimuth + static_cast<float>(M_PI)));
        if (TempSummon* bot = player->GetMap()->SummonCreature(Protocol::RivalEntries[i], spawn,
            nullptr, 0, nullptr))
        {
            bot->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
            bot->SetPhaseMask(player->GetPhaseMask(), true);
            // C22/C23 (AC-04/AC-10 "five named AI slots"): each slot summons its own template
            // entry (Protocol::RivalEntries), whose SQL name is the slot's canonical name — the
            // client's per-entry query cache resolves the five distinct names live. SetName
            // stays as the server-authoritative belt for records/emotes/logs, and guards the
            // wire names against a stale/drifted world DB.
            bot->SetName(std::string(Protocol::RivalNames[i]));
            it->second.bots[i] = bot->GetGUID();
            // Enroll the rival under its owning match at the slot OwnerSlotOf derives
            // (bots[i] -> i + 1). A refusal means a stale index entry is desynchronizing
            // the directory from Sessions — loudly logged, never silent (design NB-6).
            if (!MatchDirectory.Enroll(match->id, bot->GetGUID().GetRawValue(), Roster::BotSlot(1, i), false))
                LOG_ERROR("morphdeck.stormbreak",
                    "stormbreak: directory enroll refused for rival {} slot {} in match {}",
                    bot->GetGUID().ToString(), i + 1, match->id);
            // Seed the rival's ability loadout (Phase 4 Gate C13) so the AI casts through the shared seam:
            // Rootsnare (slot 0) + Ember Bloom (slot 1). Both are offensive, both target the player, and
            // both emit an SBREC record, so the AI demonstrably invokes two distinct validated abilities
            // with the same cooldowns/rank rules as a player. Seeded via ApplyShard — the same pure loadout
            // model the player uses — so each family lands at rank 1 in a fixed slot.
            AbilityState ability;
            Loadout::ApplyShard(ability.loadout, Loadout::Ability::Rootsnare);
            Loadout::ApplyShard(ability.loadout, Loadout::Ability::EmberBloom);
            it->second.botAbilities[bot->GetGUID()] = ability;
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
    // P1.4 stage 2B-2 note N-4 (acceptance verdict): OwningHumanOf's session-scan fallback
    // keeps a rival resolvable even when its directory enrollment was refused, so the AI
    // never goes inert — good for resilience, but it also means a directory-enrollment
    // regression would show only in the enroll-time LOG_ERROR and never in behaviour. The
    // verdict's own central finding was a defect invisible until a live match, so the two
    // ledgers are measured against each other here, at the one point where the field is
    // fully formed, and any drift is stated as a match-keyed line rather than inferred.
    ReportDirectoryDrift(guid, generation, match, it->second);
    // Register the reward-ledger owners for this match: the player is slot 0, each
    // summoned rival takes slots 1..RivalCount. Only registered slots are valid reward
    // recipients, so an unsummoned rival's slot stays an invalid owner. The resolution
    // field mirrors the same slots (C20): placement counts down from the REAL field size,
    // so an unsummoned rival never pads the placements. Survival time runs from here.
    Ledger::Occupy(it->second.ledger, Ledger::PlayerSlot);
    Resolution::Register(it->second.resolution, Resolution::PlayerSlot);
    for (uint32 i = 0; i < RivalCount; ++i)
        if (it->second.bots[i])
        {
            Ledger::Occupy(it->second.ledger, i + 1);
            Resolution::Register(it->second.resolution, i + 1);
        }
    it->second.fightStart = std::chrono::steady_clock::now();
    // C24 (AC-14): the participant roster in the server log — player GUID (slot 0) plus every
    // summoned rival's slot/name/GUID — and the reward seed the FIGHT wire record states, so
    // one grep correlates this match's log lines with the client-observed SBREC stream.
    {
        std::string participants = Acore::StringFormat("0:player:{}", player->GetGUID().ToString());
        for (uint32 i = 0; i < RivalCount; ++i)
            if (it->second.bots[i])
                participants += Acore::StringFormat(" {}:{}:{}", i + 1, Protocol::RivalNames[i],
                    it->second.bots[i].ToString());
        LogMatch(guid, generation, Acore::StringFormat("FIGHT reward_seed={} participants=[{}]",
            it->second.rewardSeed, participants));
    }
    // P1.4 stage 2B (design §5): the additive ROSTER wire record — the directory's match id,
    // the recipient's own slot, and the slot->kind:name layout of the ACTUAL field, emitted
    // before FIGHT exactly as the design orders the formation records. Entries carry their
    // REAL ledger slots (2B-core review N-2): a rival that failed to summon leaves a gap, so
    // the wire slots always match the ELIM/KILL numbers and the participants log line above.
    // Solo is the one-human form of the shared record: you=0, humans=1.
    {
        std::vector<Roster::RosterEntry> entries;
        entries.push_back({ Roster::HumanSlot(1, 0), true, player->GetName() });
        for (uint32 i = 0; i < RivalCount; ++i)
            if (it->second.bots[i])
                entries.push_back({ i + 1, false, Protocol::RivalNames[i] });
        ChatHandler(player->GetSession()).PSendSysMessage("{}",
            Roster::RosterRecord(Protocol::ProtocolVersion, match->id, 0, entries));
    }
    // FIGHT keeps its frozen `radius` field and additively declares the opening grace (C19)
    // and the match reward seed (C21), so the no-damage window and the payout stream are
    // server-stated on the wire, not client-guessed.
    ChatHandler(player->GetSession()).PSendSysMessage(
        "SBREC|v={}|phase=FIGHT|radius={:.0f}|grace_ms={}|reward_seed={}", Protocol::ProtocolVersion,
        it->second.radius, Storm::GraceMs, it->second.rewardSeed);
    SendHandshake(player);
    SendLoadoutRecord(player, it->second);
    EnsureWisps(player, it->second);
    SummonPveMobs(player, it->second);
    SummonCaches(player, it->second);
    SummonMotes(player, it->second);
    // P1.1 explicit Leave surface: the arena-side Warden gatekeeper — the same template and
    // gossip script as the Northshire entry gatekeeper (see State::gateWarden). Placed at the
    // unit-pinned anchor offset (inside the opening safe radius, on the azimuth the player
    // faces on arrival), facing the arena centre. Faction 35/friendly with no AI hooks in
    // scope here: the storm tick only bites contestants (player + bots), the PvE pack is
    // neutral, and rivals chase the player — so the leave surface survives the whole match.
    {
        float const gateX = ArenaX + Gate::ArenaGateOffsetX;
        float const gateY = ArenaY + Gate::ArenaGateOffsetY;
        if (Creature* gate = player->SummonCreature(Gate::NpcEntry, gateX, gateY,
            ArenaGroundZ(player, gateX, gateY),
            Position::NormalizeOrientation(std::atan2(ArenaY - gateY, ArenaX - gateX)),
            TEMPSUMMON_MANUAL_DESPAWN))
            it->second.gateWarden = gate->GetGUID();
    }
    // C18 (AC-08 "≥12 normal creatures, two elites, and five caches instantiate"): an additive
    // match-start census of what actually summoned, counted from the tracked GUID lists — not
    // the requested constants — so a failed summon is visible in the record, never papered over.
    {
        uint32 normals = 0, elites = 0;
        for (PveMob const& mob : it->second.pveMobs)
        {
            if (mob.elite)
                ++elites;
            else
                ++normals;
        }
        ChatHandler(player->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=POPULATION|rivals={}|normals={}|elites={}|caches={}|motes={}|wisps={}",
            Protocol::ProtocolVersion, spawnedCount, normals, elites, it->second.caches.size(),
            it->second.motes.size(), it->second.wisps.size());
    }
    uint32 const matchId = match->id;
    MatchScheduler.Schedule(1s, [guid, matchId, generation](TaskContext context)
        { ResultTick(guid, matchId, generation, context); });
    // C19 (AC-11): the production storm schedule, all offsets from the pure Storm timeline —
    // the damage tick chain (a no-op through the grace window), the four documented shrink
    // phases, and the final sudden break. Accelerating a test can never touch these defaults:
    // there is no override; the runtime and the unit tests read the same constants.
    MatchScheduler.Schedule(std::chrono::milliseconds(Storm::TickIntervalMs),
        [guid, matchId, generation](TaskContext context)
        { StormTick(guid, matchId, generation, context); });
    for (uint32 phase = 1; phase <= Storm::PhaseCount; ++phase)
        MatchScheduler.Schedule(std::chrono::milliseconds(Storm::PhaseStartMs(phase)),
            [guid, matchId, generation, phase](TaskContext /*context*/)
            { StormPhaseAdvance(guid, matchId, generation, phase); });
    MatchScheduler.Schedule(std::chrono::milliseconds(Storm::SuddenBreakStartMs()),
        [guid, matchId, generation](TaskContext /*context*/)
        { StormPhaseAdvance(guid, matchId, generation, Storm::SuddenBreakPhase); });
}

// P1.4 stage 2B-2: one match-owned task drives the countdown. Unlike four independent
// wall-time closures, it cannot overtake a slow far teleport: the first cue waits for the
// current-session human to be in-world on ArenaMap, then cues progress at one-second steps.
static void ScheduleCountdown(ObjectGuid guid, uint32 matchId, uint32 generation)
{
    MatchScheduler.Schedule(1s, [guid, matchId, generation](TaskContext context)
        { Countdown(guid, matchId, generation, 3, context); });
}

// Reset the player's run speed to the normal baseline (C13 speed cleanup). A rival-cast Rootsnare drives
// the player's MOVE_RUN to RootsnareSlowRate, and its deferred restore (RootsnareRestoreTick) is
// generation/ended/session guarded — it no-ops once the match ends, replays, or the session is erased.
// Every teardown path therefore force-restores the baseline here so a snare live at teardown can never
// strand the player below normal speed. Idempotent: forcing the baseline when already normal is a
// harmless broadcast, so no snare-active bookkeeping is needed.
static void RestorePlayerRunSpeed(Player* player)
{
    player->SetSpeed(MOVE_RUN, AbilitySpec::NormalRunSpeed, true);
}

// P1.5 runtime: a match defeat must not follow the player out of the arena. Elimination is
// match state (Resolution), but the killing blow lands on the real unit, so a defeated player
// is teleported home still dead — corpse, ghost aura and all — while the analysis is explicit
// that match-only elimination must not corrupt normal character state (ARENA_ANALYSIS §245).
// Worse, a dead player can never be teleported again, so the ghost silently blocks every later
// `.stormbreak enter`: the command still answers "entering arena" and mints a session, but the
// transfer never dispatches and the countdown ends in COUNTDOWN_ABORT. Revive on the same
// unconditional teardown seam as the run-speed restore — no teardown (match end, leave, logout,
// reconnect eject) may strand the player dead.
static void RestorePlayerLife(Player* player)
{
    if (player->IsAlive())
        return;
    player->ResurrectPlayer(1.0f);
    player->SpawnCorpseBones();
}

// P1.1 replay seam: a replayed match must start from a WHOLE player, not merely a living one.
// The session model's hp is reset to Progression::BaseMaxHp on replay, but defeat is settled from
// the REAL unit (`!player->IsAlive()` in the tick), and the storm's tick damage is a fraction of
// the real max health — so carrying the finished match's damage into the fresh one lets the very
// first storm tick finish the player off. Observed live through the Warden's command-free Replay
// option: a match settling DEFEAT at time_ms=1002 with zero player agency. `ResurrectPlayer(1.0f)`
// already full-heals the dead case; this covers the alive-but-wounded case that path never sees.
static void RestorePlayerHealth(Player* player)
{
    if (player->IsAlive() && player->GetHealth() < player->GetMaxHealth())
        player->SetFullHealth();
}

static void Cleanup(Player* player, bool restore)
{
    auto it = Sessions.find(player->GetGUID());
    if (it == Sessions.end())
        return;

    State state = it->second;
    // C24 (AC-14): tally what this teardown actually despawns (a GUID whose creature is
    // already gone counts as tracked, not despawned) so the CLEANUP log line below states
    // the real outcome instead of the requested one.
    uint32 despawnedBots = 0, despawnedWisps = 0, despawnedPve = 0, despawnedCaches = 0, despawnedMotes = 0;
    for (ObjectGuid botGuid : state.bots)
        if (Creature* bot = ObjectAccessor::GetCreature(*player, botGuid))
        {
            bot->DespawnOrUnsummon();
            ++despawnedBots;
        }
    for (ObjectGuid wispGuid : state.wisps)
        if (Creature* wisp = ObjectAccessor::GetCreature(*player, wispGuid))
        {
            wisp->DespawnOrUnsummon();
            ++despawnedWisps;
        }
    for (PveMob const& mob : state.pveMobs)
        if (Creature* creature = ObjectAccessor::GetCreature(*player, mob.guid))
        {
            creature->DespawnOrUnsummon();
            ++despawnedPve;
        }
    for (ObjectGuid cacheGuid : state.caches)
        if (Creature* cache = ObjectAccessor::GetCreature(*player, cacheGuid))
        {
            cache->DespawnOrUnsummon();
            ++despawnedCaches;
        }
    for (ObjectGuid moteGuid : state.motes)
        if (Creature* mote = ObjectAccessor::GetCreature(*player, moteGuid))
        {
            mote->DespawnOrUnsummon();
            ++despawnedMotes;
        }
    // P1.1: the arena-side Warden gatekeeper is a session summon like the rest — despawn it
    // here so no gossip surface outlives its match. Safe when Cleanup is invoked from the
    // gate's own OnGossipSelect: removal is deferred to the map's remove list, and the gossip
    // menu was already closed before LeaveStormbreak ran.
    uint32 despawnedGate = 0;
    if (state.gateWarden)
        if (Creature* gate = ObjectAccessor::GetCreature(*player, state.gateWarden))
        {
            gate->DespawnOrUnsummon();
            ++despawnedGate;
        }
    uint32 trackedBots = 0;
    for (ObjectGuid botGuid : state.bots)
        if (botGuid)
            ++trackedBots;
    uint32 const boundaryMarkers = static_cast<uint32>(state.boundary.size());
    ClearBoundary(player, state);
    // Capture the correlation prefix BEFORE Close (2B-core review N-1): once the
    // match is closed the GUID is no longer enrolled and the key would fall back
    // to the legacy guid:generation form, so a `match=M<id>` grep would miss the
    // cleanup outcome (design §5 "every LogMatch line"; AC-14).
    std::string const matchLogKey = MatchLogKey(player->GetGUID(), state.generation);
    // Stage 2A bookkeeping: the match dies with the session — close it so every
    // participant (human and rivals) leaves the directory's index.
    if (Roster::Match const* match = MatchOf(player->GetGUID()))
        MatchDirectory.Close(match->id);
    Sessions.erase(it);
    LOG_INFO("morphdeck.stormbreak", "{} {}", matchLogKey, Acore::StringFormat(
        "CLEANUP session_erased=1 restore={} despawned bots={}/{} wisps={}/{} pve={}/{} caches={}/{} motes={}/{} gate={}/{} boundary={}",
        restore ? 1 : 0, despawnedBots, trackedBots, despawnedWisps, state.wisps.size(),
        despawnedPve, state.pveMobs.size(), despawnedCaches, state.caches.size(),
        despawnedMotes, state.motes.size(), despawnedGate, state.gateWarden ? 1 : 0,
        boundaryMarkers));

    // A rival-cast Rootsnare may have left the player below normal run speed; the deferred restore
    // no-ops now the session is gone, so force the baseline unconditionally — no teardown (match end,
    // leave, logout, reconnect eject) may strand the player at RootsnareSlowRate.
    RestorePlayerRunSpeed(player);
    RestorePlayerLife(player);
    // P1.6 abandon path: RestorePlayerLife full-heals only the DEAD player (ResurrectPlayer(1.0f));
    // a player who walks out alive-but-wounded keeps the arena's damage. That damage is dealt by
    // arena-only sources (storm ticks, rivals, the Warden pulse), so leaving it on the unit leaks
    // match state into normal play and — because Cleanup runs before the return teleport — it is
    // persisted to the character row. Observed live through the Warden's command-free "Leave the
    // Stormbreak." option: entered at 136 hp, abandoned mid-fight, character saved at hp=126 in
    // the open world. Victory never showed this because the win path leaves the player full.
    // Same restore the replay seam already performs; teardown must not be weaker than replay.
    RestorePlayerHealth(player);

    if (restore)
        player->TeleportTo(state.map, state.x, state.y, state.z, state.o);
}

// Phase 4 Gate C13: the rival AI's ability decision. Defined after the shared Cast* seam (which it
// dispatches into) but forward-declared here so RivalAI::UpdateAI can call it. A no-op when the bot has
// no owning match, no seeded ability state, or nothing ready to cast — see the definition below.
static void RivalCastDecision(Creature* bot);

class Rival final : public CreatureScript
{
public:
    Rival() : CreatureScript("stormbreak_rival") { }

    struct RivalAI final : public ScriptedAI
    {
        explicit RivalAI(Creature* creature) : ScriptedAI(creature) { }

        uint32 dodgeTimer = DodgeIntervalMs;
        uint32 engageTimer = EngageScanIntervalMs;
        uint32 abilityTimer = AbilityDecisionIntervalMs;
        // C18 AI sub-capabilities (AC-10): bounded disengage/stuck scan state. `lastScan*`
        // holds the bot's position at the previous scan so progress-since-last-scan is a
        // pure local delta; `disengaging` marks an in-flight run to a Mending Mote (point
        // id 2); `dodgeReported` bounds the AIDODGE observation record to once per match.
        uint32 recoveryTimer = Protocol::AiRecoveryScanIntervalMs;
        float lastScanX = 0.0f;
        float lastScanY = 0.0f;
        bool haveLastScan = false;
        bool disengaging = false;
        // C19 (AC-10 ESCAPE_STORM): an in-flight run back inside the safe radius (point id 3).
        // While set, every other behaviour (engage, dodge, casts, disengage, stuck) yields.
        bool escaping = false;
        bool dodgeReported = false;
        // C21 (AC-09 Craggleam profile): the warden's telegraph/pulse cycle position —
        // pure model state (stormbreak_warden.h), advanced only while a WardenEntry
        // elite is in combat. Non-warden entries never touch it.
        Warden::Cycle wardenCycle{};

        void Reset() override
        {
            dodgeTimer = DodgeIntervalMs;
            engageTimer = EngageScanIntervalMs;
            abilityTimer = AbilityDecisionIntervalMs;
            recoveryTimer = Protocol::AiRecoveryScanIntervalMs;
            haveLastScan = false;
            disengaging = false;
            escaping = false;
            dodgeReported = false;
            Warden::Reset(wardenCycle);
        }

        void JustEngagedWith(Unit* who) override
        {
            if (who)
                me->GetMotionMaster()->MoveChase(who);
            // C21 (AC-09 "creatures can target any active contestant"): a PvE-pack mob
            // entering combat names the contestant it targets on the wire — slot 0 is the
            // player (retaliation: the pack never proximity-aggros players, so a player
            // target proves the strike-back path), 1..RivalCount a rival. One record per
            // engagement; a non-contestant target (unowned) records nothing.
            if (!who || !IsPveMobEntry(me->GetEntry()))
                return;
            // Match creatures are summons; a hand-spawned one owns no match.
            if (!me->IsSummon())
                return;
            ObjectGuid const ownerGuid = OwningHumanOf(me);
            Player* player = ObjectAccessor::FindPlayer(ownerGuid);
            auto it = Sessions.find(ownerGuid);
            if (!player || it == Sessions.end() || it->second.ended)
                return;
            ObjectGuid targetGuid = who->GetGUID();
            if (Player* owner = who->GetCharmerOrOwnerPlayerOrPlayerItself())
                targetGuid = owner->GetGUID();
            uint32 const slot = Attribution::ResolveOwnerSlot(targetGuid, ObjectGuid::Empty,
                ownerGuid, it->second.bots);
            if (slot == Attribution::UnownedSlot)
                return;
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=AGGRO|kind={}|target={}", Protocol::ProtocolVersion,
                me->GetEntry() == WardenEntry ? "elite" : "normal", slot);
        }

        void MovementInform(uint32 type, uint32 id) override
        {
            if (type != POINT_MOTION_TYPE)
                return;
            // Point 2 = the disengage run reached its Mending Mote (or its last known spot —
            // ConsumeMotes may already have granted the heal en route). Point 3 = the escape
            // run crossed back inside the safe radius. Either way, resume the fight.
            if (id == 2)
                disengaging = false;
            if (id == 3)
                escaping = false;
            if (id == 1 || id == 2 || id == 3)
                if (Unit* victim = me->GetVictim())
                    me->GetMotionMaster()->MoveChase(victim);
        }

        // C21 (AC-09 "player-side retaliation targeting"): a PvE-pack mob that takes damage
        // while it has no victim strikes back at the contestant who dealt it — the player or
        // a rival. Threat-driven retaliation already covers native melee; this seam makes the
        // strike-back deterministic for EVERY attributed damage path that resolves to
        // Unit::DealDamage (abilities, GM blows), because the pack is neutral to players and
        // would otherwise soak player damage passively. A non-contestant source (the storm,
        // environment) never triggers it, and a mob already fighting keeps its victim — the
        // threat list, not the last hit, owns that decision. The engagement this starts emits
        // the AGGRO record via JustEngagedWith.
        void DamageTaken(Unit* attacker, uint32& /*damage*/, DamageEffectType /*damagetype*/,
            SpellSchoolMask /*damageSchoolMask*/) override
        {
            if (!attacker || !IsPveMobEntry(me->GetEntry()) || me->GetVictim())
                return;
            if (!me->IsSummon())
                return;
            ObjectGuid const ownerGuid = OwningHumanOf(me);
            auto it = Sessions.find(ownerGuid);
            if (it == Sessions.end() || it->second.ended)
                return;
            ObjectGuid attackerGuid = attacker->GetGUID();
            if (Player* owner = attacker->GetCharmerOrOwnerPlayerOrPlayerItself())
                attackerGuid = owner->GetGUID();
            if (Attribution::ResolveOwnerSlot(attackerGuid, ObjectGuid::Empty,
                ownerGuid, it->second.bots) == Attribution::UnownedSlot)
                return;
            AttackStart(attacker);
        }

        // Resolve the session hosting this match-owned creature. Returns a pointer into the
        // Sessions map, valid only for the current tick — never stored. Since stage 2B-2 the
        // summons are map-owned (no summoner link), so the owning human comes from the
        // directory via OwningHumanOf rather than from GetSummonerGUID.
        State* OwningState() const
        {
            auto it = Sessions.find(OwningHumanOf(me));
            return it != Sessions.end() ? &it->second : nullptr;
        }

        // Capture PvE kill ownership at death time. Only PvE-pack deaths carry a reward
        // owner; a rival-bot death records nothing (ResultTick's VICTORY check handles it).
        // The killer is resolved to an owner slot and stored for ConsumeDeadPveMobs to
        // credit; an unknown/environment death (no killer, or a killer owned by neither the
        // player nor a rival) records nothing, so it pays out nothing.
        void JustDied(Unit* killer) override
        {
            bool const isRival = IsRivalEntry(me->GetEntry());
            if (!isRival && !IsPveMobEntry(me->GetEntry()))
                return;
            if (!me->IsSummon())
                return;
            ObjectGuid const ownerGuid = OwningHumanOf(me);
            auto it = Sessions.find(ownerGuid);
            if (it == Sessions.end())
                return;
            State& state = it->second;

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
                ownerGuid, state.bots);

            // C20 (AC-04): a rival bot's death captures its killer for ConsumeEliminatedRivals
            // to attribute — the pveKillers idiom, one map per victim kind. A storm burn is
            // dealt bot-to-self, so it resolves to the victim's own slot and the resolution
            // model refuses the self-credit; a PvE mob or environment death stays unowned.
            if (isRival)
            {
                state.rivalKillers[me->GetGUID()] = owner;
                return;
            }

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

            if (owner != Attribution::UnownedSlot)
                state.pveKillers[guid] = owner;
        }

        // Combat enabler: only a rival bot with no current victim, at a bounded cadence and
        // only inside the storm's safe radius, engages the nearest living PvE mob within
        // reach. It never fires while the bot has a victim, so it can never make a rival
        // abandon player combat, and PvE mobs never run it, so pack neutrality is preserved.
        void MaybeEngagePveMob(uint32 diff)
        {
            if (!IsRivalEntry(me->GetEntry()))
                return;
            // Never pick a new fight while running to a Mending Mote or escaping the
            // storm — recovery first.
            if (disengaging || escaping)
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

        // C18 AI sub-capabilities (AC-10 disengage/heal + stuck recovery), at a bounded scan
        // cadence — never every tick. Two decisions per scan, both driven by the pure
        // Protocol predicates so the thresholds are unit-tested:
        //   1. Disengage-to-heal: below DisengageHealthPct of real max health, run to the
        //      nearest living Mending Mote (point id 2). ConsumeMotes then heals the bot via
        //      the existing MOTE|target=bot path — disengage reuses the recovery loop end to
        //      end rather than inventing a parallel heal.
        //   2. Stuck-chase recovery: a bot whose victim is beyond reach and that made no
        //      progress since the previous scan re-issues its chase (wedged in crowded
        //      summons or on a terrain lip).
        // Each fires an additive SBREC observation (AIDISENGAGE / AISTUCK) so the behaviour
        // is runtime-verifiable from the same record stream every other proof uses.
        void MaybeRecover(uint32 diff)
        {
            if (!IsRivalEntry(me->GetEntry()))
                return;
            if (recoveryTimer > diff)
            {
                recoveryTimer -= diff;
                return;
            }
            recoveryTimer = Protocol::AiRecoveryScanIntervalMs;

            ObjectGuid const ownerGuid = OwningHumanOf(me);
            Player* player = ObjectAccessor::FindPlayer(ownerGuid);
            auto it = Sessions.find(ownerGuid);
            if (!player || it == Sessions.end() || it->second.ended || it->second.radius <= 0.0f)
                return;
            State& state = it->second;
            uint32 const slot = OwnerSlotOf(state, me->GetGUID());
            if (slot == Ledger::InvalidSlot)
                return;

            // Progress since the previous scan, taken before this scan updates the anchor.
            float const x = me->GetPositionX();
            float const y = me->GetPositionY();
            float const movedSq = (x - lastScanX) * (x - lastScanX) + (y - lastScanY) * (y - lastScanY);
            bool const hadScan = haveLastScan;
            lastScanX = x;
            lastScanY = y;
            haveLastScan = true;

            // C19 (AC-11/AC-10 ESCAPE_STORM): the three recovery predicates, ranked by the pure,
            // unit-pinned Storm::ChooseAiPriority seam — escaping the burn outranks a heal run,
            // which outranks a wedged-chase re-issue. Escape only makes sense while a shrink
            // phase is live: during grace there is no burn yet, and during the sudden break
            // there is no safe zone to escape to.
            float const cx = x - ArenaX;
            float const cy = y - ArenaY;
            bool const outside = !escaping &&
                state.stormPhase != Storm::GracePhase && state.stormPhase <= Storm::PhaseCount &&
                Storm::OutsideSafety(cx * cx + cy * cy, state.radius);
            bool const wounded = !disengaging && !escaping &&
                Protocol::ShouldDisengage(me->GetHealth(), me->GetMaxHealth());
            Unit* victim = me->GetVictim();
            bool const stuck = !disengaging && !escaping && hadScan && victim &&
                Protocol::IsStuckChase(movedSq, me->GetDistance(victim));

            switch (Storm::ChooseAiPriority(outside, wounded, stuck))
            {
                case Storm::AiPriority::EscapeStorm:
                {
                    // The burn outranks a heal run: an in-flight disengage is abandoned here.
                    disengaging = false;
                    escaping = true;
                    Storm::EscapePoint const target = Storm::EscapeTarget(x, y, ArenaX, ArenaY, state.radius);
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MovePoint(3, target.x, target.y, ArenaGroundZ(me, target.x, target.y));
                    ChatHandler(player->GetSession()).PSendSysMessage(
                        "SBREC|v={}|phase=AIESCAPE|slot={}|radius={:.0f}", Protocol::ProtocolVersion,
                        slot, state.radius);
                    break;
                }
                case Storm::AiPriority::DisengageHeal:
                {
                    // Nearest living mote; ties broken by scan order (the fixed motes ring).
                    Creature* mote = nullptr;
                    float best = std::numeric_limits<float>::max();
                    for (ObjectGuid moteGuid : state.motes)
                        if (Creature* candidate = ObjectAccessor::GetCreature(*me, moteGuid))
                            if (candidate->IsAlive())
                            {
                                float const distance = me->GetDistance(candidate);
                                if (distance < best)
                                {
                                    best = distance;
                                    mote = candidate;
                                }
                            }
                    if (mote)
                    {
                        disengaging = true;
                        me->GetMotionMaster()->MovePoint(2, mote->GetPositionX(), mote->GetPositionY(),
                            mote->GetPositionZ());
                        ChatHandler(player->GetSession()).PSendSysMessage(
                            "SBREC|v={}|phase=AIDISENGAGE|slot={}|hp={}|maxhp={}", Protocol::ProtocolVersion,
                            slot, me->GetHealth(), me->GetMaxHealth());
                    }
                    // No mote left to run to: keep fighting — RECOVER has nothing to offer.
                    break;
                }
                case Storm::AiPriority::RecoverStuck:
                {
                    me->GetMotionMaster()->Clear();
                    me->GetMotionMaster()->MoveChase(victim);
                    ChatHandler(player->GetSession()).PSendSysMessage(
                        "SBREC|v={}|phase=AISTUCK|slot={}", Protocol::ProtocolVersion, slot);
                    break;
                }
                case Storm::AiPriority::None:
                    break;
            }
        }

        // C21 (AC-09 Craggleam profile): the warden's telegraphed pulse, driven by the pure
        // cadence model — a readable windup (range-limited emote + additive WARDEN record)
        // TelegraphLeadMs ahead, then exactly Warden::PulseDamage (12, flat) to every
        // contestant within Warden::PulseRange of the warden. Runs only for WardenEntry and
        // only while in combat (the caller sits behind UpdateVictim), and the model bounds
        // it to at most one cue per tick, so a stall can never burst pulses.
        void MaybeWardenPulse(uint32 diff)
        {
            if (me->GetEntry() != WardenEntry)
                return;
            Warden::Cue const cue = Warden::Advance(wardenCycle, diff);
            if (cue == Warden::Cue::None)
                return;

            ObjectGuid const ownerGuid = OwningHumanOf(me);
            Player* player = ObjectAccessor::FindPlayer(ownerGuid);
            auto it = Sessions.find(ownerGuid);
            if (!player || it == Sessions.end() || it->second.ended)
                return;
            State& state = it->second;

            if (cue == Warden::Cue::Telegraph)
            {
                // The client-visible windup (a range-limited emote) plus the machine record,
                // both carrying nothing the pulse doesn't honour: the pulse lands in
                // TelegraphLeadMs, within PulseRange — step out and it misses.
                me->TextEmote("gathers the storm — PULSE incoming!");
                ChatHandler(player->GetSession()).PSendSysMessage(
                    "SBREC|v={}|phase=WARDEN|cue=telegraph|id={}", Protocol::ProtocolVersion,
                    me->GetGUID().GetCounter());
                return;
            }

            // Pulse: strike every contestant in reach — the player and any rival bot — for
            // exactly the flat, bounded damage. The squared-distance check is the same
            // authority the unit tests pin (InPulseRange), on 2D distance like the storm.
            uint32 hits = 0;
            bool playerHit = false;
            auto const strike = [&](Unit* target)
            {
                if (!target || !target->IsAlive())
                    return;
                if (!Warden::InPulseRange(static_cast<float>(me->GetExactDist2dSq(target))))
                    return;
                Unit::DealDamage(me, target, Warden::PulseDamage, nullptr, DIRECT_DAMAGE);
                ++hits;
            };
            if (player->IsAlive() && Warden::InPulseRange(static_cast<float>(me->GetExactDist2dSq(player))))
            {
                playerHit = true;
                SendHud(player, "Warden pulse — {}!", Warden::PulseDamage);
            }
            strike(player);
            for (ObjectGuid botGuid : state.bots)
                strike(ObjectAccessor::GetCreature(*me, botGuid));

            if (playerHit)
                ChatHandler(player->GetSession()).PSendSysMessage(
                    "SBREC|v={}|phase=WARDEN|cue=pulse|id={}|dmg={}|hits={}|player_hp={}",
                    Protocol::ProtocolVersion, me->GetGUID().GetCounter(), Warden::PulseDamage, hits,
                    player->GetHealth());
            else
                ChatHandler(player->GetSession()).PSendSysMessage(
                    "SBREC|v={}|phase=WARDEN|cue=pulse|id={}|dmg={}|hits={}",
                    Protocol::ProtocolVersion, me->GetGUID().GetCounter(), Warden::PulseDamage, hits);
        }

        // Bounded ability decision: a rival bot in combat considers one cast per AbilityDecisionIntervalMs
        // through the shared Cast* seam. Only roster rivals run it; the cast itself self-gates on the
        // family cooldown and target range, so this can never out-cast a player or fire every tick.
        void MaybeCastAbility(uint32 diff)
        {
            if (!IsRivalEntry(me->GetEntry()))
                return;
            if (abilityTimer > diff)
            {
                abilityTimer -= diff;
                return;
            }
            abilityTimer = AbilityDecisionIntervalMs;
            RivalCastDecision(me);
        }

        // C24 (AC-14): the override wraps the unchanged AI body with two steady_clock reads
        // and accumulates into the global AiPerfWindow — the "AI decision cost" evidence the
        // `.stormbreak perf` dev command reports. Pure observation: no decision reads it.
        void UpdateAI(uint32 diff) override
        {
            auto const start = std::chrono::steady_clock::now();
            UpdateAIInner(diff);
            uint64 const us = static_cast<uint64>(std::chrono::duration_cast<std::chrono::microseconds>(
                std::chrono::steady_clock::now() - start).count());
            ++RivalAiPerf.updates;
            RivalAiPerf.totalUs += us;
            RivalAiPerf.maxUs = std::max(RivalAiPerf.maxUs, us);
        }

        void UpdateAIInner(uint32 diff)
        {
            // The recover scan runs in AND out of combat: a wounded rival seeks a Mending
            // Mote (AC-10 RECOVER) even once its fight has ended — health does not stop
            // mattering when the victim drops. Stuck detection self-guards on GetVictim.
            MaybeRecover(diff);

            if (!UpdateVictim())
            {
                MaybeEngagePveMob(diff);
                return;
            }

            // ESCAPE_STORM priority (C19): while running back inside the safe radius, the
            // rival neither casts nor dodges — escaping the burn outranks every other
            // in-combat behaviour, exactly as the pure priority seam ranks it.
            if (!escaping)
                MaybeCastAbility(diff);

            // C21 (AC-09): the warden's telegraphed pulse advances only while in combat —
            // self-guarded to WardenEntry, so bots and normals never run it.
            MaybeWardenPulse(diff);

            if (dodgeTimer <= diff)
            {
                // Never dodge while running to a mote or escaping the storm — the sidestep
                // would cancel the recovery point movement mid-route.
                if (!disengaging && !escaping)
                {
                    float angle = me->GetAngle(me->GetVictim()) + static_cast<float>(M_PI / 2.0);
                    me->GetMotionMaster()->MovePoint(1, me->GetPositionX() + DodgeDistance * std::cos(angle),
                        me->GetPositionY() + DodgeDistance * std::sin(angle), me->GetPositionZ());
                    // AC-10 mobility observation, bounded to ONE record per bot per match so a
                    // long fight never floods the stream: the first sidestep proves the
                    // capability; later dodges are the same code path.
                    if (!dodgeReported)
                    {
                        dodgeReported = true;
                        ObjectGuid const ownerGuid = OwningHumanOf(me);
                        if (Player* player = ObjectAccessor::FindPlayer(ownerGuid))
                        {
                            auto it = Sessions.find(ownerGuid);
                            if (it != Sessions.end() && !it->second.ended)
                            {
                                uint32 const slot = OwnerSlotOf(it->second, me->GetGUID());
                                if (slot != Ledger::InvalidSlot)
                                    ChatHandler(player->GetSession()).PSendSysMessage(
                                        "SBREC|v={}|phase=AIDODGE|slot={}", Protocol::ProtocolVersion, slot);
                            }
                        }
                    }
                }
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

// The generic per-cast seam (Phase 4 Gate C13): everything a Cast* helper needs regardless of whether
// the caster is the player or a rival bot, so the four abilities run one implementation for both actors.
//  - `caster`   : the Unit that deals the effect (player, or a rival Creature) — source of distance,
//                 damage attribution, position, and the closure host GUID.
//  - `reporter` : the owning player whose session receives every SBREC record; also the closure host
//                 (its m_Events / session / generation gate every scheduled tick) and the HUD sink.
//  - `handler`  : the player's chat sink — non-null ONLY for a player cast. It doubles as the
//                 "player-facing" flag: chat lines, the center-text HUD, and the ready cue are emitted
//                 iff `handler` is set, so a bot cast is silent to the human but still records SBREC.
//  - `state`    : the owning match session (bots, generation, botAbilities, ledger).
//  - `lastCast` : the CASTER'S own per-family cooldown timestamps (State's for the player, the bot's
//                 AbilityState for a rival) — both actors gate on their own timers, never a shared one.
//  - `shield`   : the caster's absorb pool (set by Dewguard, zeroed by its expiry closure).
//  - `level`    : the caster's effective level for the flat +2/level damage bonus.
//  - `botSlot`  : Ledger::PlayerSlot (0) for the player, or the rival's ledger slot (1..RivalCount) for
//                 record attribution (owner=bot|slot=N variants, mirroring the KILL bot record).
struct CastContext
{
    Unit* caster;
    Player* reporter;
    ChatHandler* handler;
    State* state;
    std::array<std::chrono::steady_clock::time_point, 4>* lastCast;
    uint32* shield;
    uint32 level;
    uint32 botSlot;
};

// True when this cast is the player's own — the only cast that emits chat, HUD center text, and the
// ready cue, and whose records use the original byte-identical (non-bot) form.
static bool IsPlayerCast(CastContext const& ctx)
{
    return ctx.botSlot == Ledger::PlayerSlot;
}

// The candidate targets for a cast, in a fixed, deterministic scan order so nearest-target tie-breaking
// is stable and the player path is byte-identical to C12. The player casts at the rival bots (in bots[]
// order); a rival bot casts at the player only — the same "nearest reachable enemy" loops, one target
// set flipped. Returns already-resolved, non-null Units; each Cast* still filters alive + in-range.
static std::vector<Unit*> CastTargets(CastContext const& ctx)
{
    std::vector<Unit*> targets;
    if (IsPlayerCast(ctx))
    {
        for (ObjectGuid botGuid : ctx.state->bots)
            if (Creature* bot = ObjectAccessor::GetCreature(*ctx.reporter, botGuid))
                targets.push_back(bot);
    }
    else if (ctx.reporter->IsInWorld())
    {
        targets.push_back(ctx.reporter);
    }
    return targets;
}

// Additive cast record (Phase 4 Gate C10): the Ember Bloom burst, at v=1 like KILL/CACHE/MOTE.
// `targets` is the count of enemies the burst actually hit; older parsers ignore unknown phases. The
// player form is byte-identical to C12; a rival AI cast (C13) carries owner=bot|slot=N, exactly as the
// KILL record already distinguishes a player kill from a bot kill.
static void SendEmberRecord(Player* reporter, State const& state, uint32 botSlot, uint32 rank, uint32 burst,
    uint32 targets)
{
    if (botSlot == Ledger::PlayerSlot)
        ChatHandler(reporter->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=EMBER|rank={}|burst={}|targets={}|radius={:.0f}", Protocol::ProtocolVersion,
            rank, burst, targets, state.radius);
    else
        ChatHandler(reporter->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=EMBER|owner=bot|slot={}|rank={}|burst={}|targets={}|radius={:.0f}",
            Protocol::ProtocolVersion, botSlot, rank, burst, targets, state.radius);
}

// Additive cast records (Phase 4 Gate C11), all v=1 like EMBER/KILL/CACHE/MOTE — unknown phases
// are ignored by older parsers. DEW reports the shield granted on a Dewguard cast; ROOT reports the
// Rootsnare strike, slow rate, and duration. The per-event ABSORB/DEWEND/ROOTEND records are emitted
// inline from the OnDamage hook and the two expiry closures (matching the inline KILL/CACHE/MOTE style).
static void SendDewRecord(Player* reporter, uint32 botSlot, uint32 rank, uint32 shield, uint32 durMs)
{
    if (botSlot == Ledger::PlayerSlot)
        ChatHandler(reporter->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=DEW|rank={}|shield={}|dur_ms={}", Protocol::ProtocolVersion, rank, shield, durMs);
    else
        ChatHandler(reporter->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=DEW|owner=bot|slot={}|rank={}|shield={}|dur_ms={}", Protocol::ProtocolVersion,
            botSlot, rank, shield, durMs);
}

static void SendRootRecord(Player* reporter, uint32 botSlot, uint32 rank, uint32 dmg, float slowRate,
    uint32 durMs, uint32 targets)
{
    if (botSlot == Ledger::PlayerSlot)
        ChatHandler(reporter->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=ROOT|rank={}|dmg={}|slow_rate={:.2f}|dur_ms={}|targets={}", Protocol::ProtocolVersion,
            rank, dmg, slowRate, durMs, targets);
    else
        ChatHandler(reporter->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=ROOT|owner=bot|slot={}|rank={}|dmg={}|slow_rate={:.2f}|dur_ms={}|targets={}",
            Protocol::ProtocolVersion, botSlot, rank, dmg, slowRate, durMs, targets);
}

// One Ember Bloom burn tick, following StormTick's guarded-closure idiom verbatim: it resolves the
// caster (closure host) and session, bails when the player is gone, the session is missing, the match
// generation has moved on (a replay/leave silently drops the chain), or the match has ended. It stores
// GUIDs only — never a raw Creature*/Player* across the tick — and self-reschedules until the last tick.
// C13: caster-generic. `hostGuid` is the owning player (closure host + session/generation gate + BURN
// record sink); `casterGuid` is who kindled the burn (the player, or a rival bot) — resolved so the burn
// damage is attributed to it and the BURN record carries owner=bot|slot=N for an AI cast. `victimGuid` is
// resolved as a Unit (a rival Creature for a player cast, the player for a bot cast). Player output is
// byte-identical to C12 (casterGuid == hostGuid, botSlot == PlayerSlot).
static void EmberBurnTick(ObjectGuid hostGuid, uint32 generation, ObjectGuid casterGuid, ObjectGuid victimGuid,
    uint32 botSlot, uint32 ticksLeft)
{
    Player* player = ObjectAccessor::FindPlayer(hostGuid);
    auto it = Sessions.find(hostGuid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    Unit* caster = (casterGuid == hostGuid) ? static_cast<Unit*>(player) : ObjectAccessor::GetUnit(*player, casterGuid);
    Unit* victim = ObjectAccessor::GetUnit(*player, victimGuid);
    if (caster && victim && victim->IsAlive())
    {
        Unit::DealDamage(caster, victim, AbilitySpec::EmberBloomBurnPerTick, nullptr, DIRECT_DAMAGE,
            SPELL_SCHOOL_MASK_NATURE);
        if (botSlot == Ledger::PlayerSlot)
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=BURN|dmg={}|ticks_left={}", Protocol::ProtocolVersion,
                AbilitySpec::EmberBloomBurnPerTick, ticksLeft - 1);
        else
            ChatHandler(player->GetSession()).PSendSysMessage(
                "SBREC|v={}|phase=BURN|owner=bot|slot={}|dmg={}|ticks_left={}", Protocol::ProtocolVersion,
                botSlot, AbilitySpec::EmberBloomBurnPerTick, ticksLeft - 1);
    }

    if (ticksLeft - 1 > 0)
        player->m_Events.AddEventAtOffset(
            [hostGuid, generation, casterGuid, victimGuid, botSlot, ticksLeft]
            { EmberBurnTick(hostGuid, generation, casterGuid, victimGuid, botSlot, ticksLeft - 1); },
            std::chrono::milliseconds(AbilitySpec::EmberBloomBurnTickMs));
}

// Gale Arc cast (Phase 4 Gate C10 extracted from HandleAbility, byte-frozen): single-target nearest-rival
// nature hit plus knockback. The only change from C9 is the cooldown authority — now AbilitySpec::CooldownMs
// (value-identical 5000 ms) against the per-family lastCast slot — so damage, knockback, records, and the
// message string are unchanged. Cooldown is checked first, then target selection, then the timestamp is
// consumed only once a rival is confirmed in range (no-target early-out spends nothing).
static bool CastGaleArc(CastContext const& ctx, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::GaleArc);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - (*ctx.lastCast)[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::GaleArc)))
    {
        if (ctx.handler)
        {
            ctx.handler->PSendSysMessage("Stormbreak: Gale Arc on cooldown.");
            SendHud(ctx.reporter, "Gale Arc — {:.1f}s", Protocol::CooldownRemainingMs(
                elapsed, AbilitySpec::CooldownMs(Loadout::Ability::GaleArc)) / 1000.0f);
        }
        return true;
    }

    Unit* target = nullptr;
    float distance = GaleArcRange;
    for (Unit* candidate : CastTargets(ctx))
    {
        float candidateDistance = ctx.caster->GetDistance(candidate);
        if (candidate->IsAlive() && candidateDistance <= distance)
        {
            target = candidate;
            distance = candidateDistance;
        }
    }
    if (!target)
    {
        if (ctx.handler)
        {
            ctx.handler->PSendSysMessage("Stormbreak: no rival in range.");
            SendHud(ctx.reporter, "Gale Arc — no target");
        }
        return true;
    }

    (*ctx.lastCast)[idx] = now;
    // Preserve level-1 balance, then add +2 damage for each earned level.
    uint32 damage = GaleArcDamageByRank[rank - 1] + LevelDamageBonus * (ctx.level - 1);
    Unit::DealDamage(ctx.caster, target, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE);
    float angle = ctx.caster->GetAngle(target);
    target->GetMotionMaster()->MovePoint(0, target->GetPositionX() + GaleArcKnockback * std::cos(angle),
        target->GetPositionY() + GaleArcKnockback * std::sin(angle), target->GetPositionZ());
    if (ctx.handler)
    {
        ctx.handler->PSendSysMessage("Stormbreak: Gale Arc (rank {}) hit for {}! Rival knocked back.",
            rank, damage);
        SendHud(ctx.reporter, "Gale Arc R{} — {}", rank, damage);
        ScheduleReadyCue(ctx.reporter, *ctx.state, Loadout::Ability::GaleArc);
    }
    return true;
}

// Ember Bloom cast (Phase 4 Gate C10): an instantaneous AoE burst to every living rival within
// EmberBloomRadius of the caster, then a three-tick burn kindled on each rival hit. The burst is the
// ranked primary effect (level-scaled exactly like Gale Arc); the burn is a flat AC-07 constant. Like
// Gale Arc, the cooldown is consumed only when at least one rival is struck. Caster-parameterised so a
// future rival AI reuses it unchanged.
static bool CastEmberBloom(CastContext const& ctx, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::EmberBloom);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - (*ctx.lastCast)[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::EmberBloom)))
    {
        if (ctx.handler)
        {
            ctx.handler->PSendSysMessage("Stormbreak: Ember Bloom on cooldown.");
            SendHud(ctx.reporter, "Ember Bloom — {:.1f}s", Protocol::CooldownRemainingMs(
                elapsed, AbilitySpec::CooldownMs(Loadout::Ability::EmberBloom)) / 1000.0f);
        }
        return true;
    }

    uint32 const burst = AbilitySpec::EmberBurstForRank(rank) + LevelDamageBonus * (ctx.level - 1);
    ObjectGuid const hostGuid = ctx.reporter->GetGUID();
    ObjectGuid const casterGuid = ctx.caster->GetGUID();
    uint32 const generation = ctx.state->generation;
    uint32 const botSlot = ctx.botSlot;
    uint32 targets = 0;
    for (Unit* target : CastTargets(ctx))
    {
        if (!target->IsAlive() || ctx.caster->GetDistance(target) > AbilitySpec::EmberBloomRadius)
            continue;

        Unit::DealDamage(ctx.caster, target, burst, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE);
        ObjectGuid const victimGuid = target->GetGUID();
        ctx.reporter->m_Events.AddEventAtOffset(
            [hostGuid, generation, casterGuid, victimGuid, botSlot]
            { EmberBurnTick(hostGuid, generation, casterGuid, victimGuid, botSlot, AbilitySpec::EmberBloomBurnTicks); },
            std::chrono::milliseconds(AbilitySpec::EmberBloomBurnTickMs));
        ++targets;
    }

    if (targets == 0)
    {
        if (ctx.handler)
        {
            ctx.handler->PSendSysMessage("Stormbreak: no rival in range.");
            SendHud(ctx.reporter, "Ember Bloom — no target");
        }
        return true;
    }

    (*ctx.lastCast)[idx] = now;
    SendEmberRecord(ctx.reporter, *ctx.state, ctx.botSlot, rank, burst, targets);
    if (ctx.handler)
    {
        ctx.handler->PSendSysMessage("Stormbreak: Ember Bloom (rank {}) burst {} rivals for {}! Burn kindled.",
            rank, targets, burst);
        SendHud(ctx.reporter, "Ember Bloom R{} — {}", rank, burst);
        ScheduleReadyCue(ctx.reporter, *ctx.state, Loadout::Ability::EmberBloom);
    }
    return true;
}

// Dewguard shield-window lapse, following EmberBurnTick's guarded-closure idiom: resolve the caster
// (closure host) and session, bail when the player is gone, the session is missing, the match
// generation has moved on (replay/leave silently drops it), or the match has ended. It emits the
// unspent shield as a clean lapse marker, then zeroes the pool. Stores GUIDs only; never reschedules.
// C13: caster-generic. `casterGuid`/`botSlot` select whose shield lapses — the player's State pool, or a
// rival bot's AbilityState pool (resolved by GUID; a vanished bot simply drops the closure). Player output
// is byte-identical to C11/C12 (botSlot == PlayerSlot -> the State shield, unattributed DEWEND line).
static void DewguardExpireTick(ObjectGuid hostGuid, uint32 generation, ObjectGuid casterGuid, uint32 botSlot)
{
    Player* player = ObjectAccessor::FindPlayer(hostGuid);
    auto it = Sessions.find(hostGuid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    uint32* shield = nullptr;
    if (botSlot == Ledger::PlayerSlot)
        shield = &it->second.shield;
    else if (auto botIt = it->second.botAbilities.find(casterGuid); botIt != it->second.botAbilities.end())
        shield = &botIt->second.shield;
    if (!shield)
        return;

    if (botSlot == Ledger::PlayerSlot)
        ChatHandler(player->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=DEWEND|shield_left={}", Protocol::ProtocolVersion, *shield);
    else
        ChatHandler(player->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=DEWEND|owner=bot|slot={}|shield_left={}", Protocol::ProtocolVersion, botSlot, *shield);
    *shield = 0;
}

// Dewguard cast (Phase 4 Gate C11): a self-buff absorb shield. There is no target, so the cast always
// lands and the cooldown is consumed unconditionally. The absorb is rank-only (no level bonus): leveling
// already grants survivability via progression HP, and level-scaling the shield on top would double-dip
// defense. Caster-parameterised so a future rival AI reuses it unchanged.
static bool CastDewguard(CastContext const& ctx, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::Dewguard);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - (*ctx.lastCast)[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Dewguard)))
    {
        if (ctx.handler)
        {
            ctx.handler->PSendSysMessage("Stormbreak: Dewguard on cooldown.");
            SendHud(ctx.reporter, "Dewguard — {:.1f}s", Protocol::CooldownRemainingMs(
                elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Dewguard)) / 1000.0f);
        }
        return true;
    }

    (*ctx.lastCast)[idx] = now;
    uint32 const absorb = AbilitySpec::DewguardAbsorbForRank(rank);
    *ctx.shield = absorb;

    ObjectGuid const hostGuid = ctx.reporter->GetGUID();
    ObjectGuid const casterGuid = ctx.caster->GetGUID();
    uint32 const generation = ctx.state->generation;
    uint32 const botSlot = ctx.botSlot;
    ctx.reporter->m_Events.AddEventAtOffset(
        [hostGuid, generation, casterGuid, botSlot] { DewguardExpireTick(hostGuid, generation, casterGuid, botSlot); },
        std::chrono::milliseconds(AbilitySpec::DewguardDurationMs));

    SendDewRecord(ctx.reporter, ctx.botSlot, rank, absorb, AbilitySpec::DewguardDurationMs);
    if (ctx.handler)
    {
        ctx.handler->PSendSysMessage("Stormbreak: Dewguard (rank {}) — {} shield for {} ms.",
            rank, absorb, AbilitySpec::DewguardDurationMs);
        SendHud(ctx.reporter, "Dewguard R{} — {} shield", rank, absorb);
        ScheduleReadyCue(ctx.reporter, *ctx.state, Loadout::Ability::Dewguard);
    }
    return true;
}

// Rootsnare slow-window cleanup, following EmberBurnTick's guarded-closure idiom: same host/session/
// generation/ended guard. If the snared rival is still alive its run speed is restored to normal and
// restored=1 is recorded; a dead/despawned rival records restored=0 and writes no speed to a corpse.
// Stores GUIDs only; never reschedules.
// C13: caster-generic. `victimGuid` is resolved as a Unit (a rival Creature for a player cast, the
// player for a bot cast), so the run-speed restore works for either snare target. Player output is
// byte-identical to C11/C12 (botSlot == PlayerSlot -> the unattributed ROOTEND line).
static void RootsnareRestoreTick(ObjectGuid hostGuid, uint32 matchId, uint32 generation,
    ObjectGuid victimGuid, uint32 botSlot)
{
    if (Roster::DecideDeferredAction(MatchDirectory.GuardHolds(matchId, generation)) ==
        Roster::DeferredAction::Drop)
        return;

    Player* player = ObjectAccessor::FindPlayer(hostGuid);
    auto it = Sessions.find(hostGuid);
    if (!player || it == Sessions.end() || it->second.generation != generation || it->second.ended)
        return;

    Unit* victim = ObjectAccessor::GetUnit(*player, victimGuid);
    uint32 const restored = (victim && victim->IsAlive()) ? 1 : 0;
    if (restored)
        victim->SetSpeed(MOVE_RUN, AbilitySpec::NormalRunSpeed, true);
    if (botSlot == Ledger::PlayerSlot)
        ChatHandler(player->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=ROOTEND|restored={}", Protocol::ProtocolVersion, restored);
    else
        ChatHandler(player->GetSession()).PSendSysMessage(
            "SBREC|v={}|phase=ROOTEND|owner=bot|slot={}|restored={}", Protocol::ProtocolVersion, botSlot, restored);
}

// Rootsnare cast (Phase 4 Gate C11): a 10-damage nature strike plus a 45% run-speed slow on the nearest
// living rival within RootsnareRadius. Target selection copies Gale Arc's nearest-rival loop; the strike
// is level-scaled exactly like Gale Arc/Ember offensive damage, the slow rate is flat, and rank scales the
// duration. Like Gale Arc, the cooldown is consumed only once a rival is confirmed in range. The slow is
// applied and broadcast via SetSpeed(forced=true) and cleaned up by a generation-guarded restore closure.
static bool CastRootsnare(CastContext const& ctx, uint32 rank)
{
    uint32 const idx = AbilitySpec::CooldownIndex(Loadout::Ability::Rootsnare);
    auto now = std::chrono::steady_clock::now();
    uint32 const elapsed = static_cast<uint32>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now - (*ctx.lastCast)[idx]).count());
    if (!AbilitySpec::OffCooldown(elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Rootsnare)))
    {
        if (ctx.handler)
        {
            ctx.handler->PSendSysMessage("Stormbreak: Rootsnare on cooldown.");
            SendHud(ctx.reporter, "Rootsnare — {:.1f}s", Protocol::CooldownRemainingMs(
                elapsed, AbilitySpec::CooldownMs(Loadout::Ability::Rootsnare)) / 1000.0f);
        }
        return true;
    }

    Unit* target = nullptr;
    float distance = AbilitySpec::RootsnareRadius;
    for (Unit* candidate : CastTargets(ctx))
    {
        float candidateDistance = ctx.caster->GetDistance(candidate);
        if (candidate->IsAlive() && candidateDistance <= distance)
        {
            target = candidate;
            distance = candidateDistance;
        }
    }
    if (!target)
    {
        if (ctx.handler)
        {
            ctx.handler->PSendSysMessage("Stormbreak: no rival in range.");
            SendHud(ctx.reporter, "Rootsnare — no target");
        }
        return true;
    }

    ObjectGuid const hostGuid = ctx.reporter->GetGUID();
    uint32 const generation = ctx.state->generation;
    Roster::Match const* match = MatchOf(hostGuid);
    if (!match || !MatchDirectory.GuardHolds(match->id, generation))
        return true;

    (*ctx.lastCast)[idx] = now;
    uint32 const dmg = AbilitySpec::RootsnareDamage + LevelDamageBonus * (ctx.level - 1);
    Unit::DealDamage(ctx.caster, target, dmg, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NATURE);
    target->SetSpeed(MOVE_RUN, AbilitySpec::RootsnareSlowRate, true);

    uint32 const dur = AbilitySpec::RootsnareDurationForRank(rank);
    ObjectGuid const victimGuid = target->GetGUID();
    uint32 const botSlot = ctx.botSlot;
    uint32 const matchId = match->id;
    MatchScheduler.Schedule(std::chrono::milliseconds(dur),
        [hostGuid, matchId, generation, victimGuid, botSlot](TaskContext /*context*/)
        { RootsnareRestoreTick(hostGuid, matchId, generation, victimGuid, botSlot); });

    SendRootRecord(ctx.reporter, ctx.botSlot, rank, dmg, AbilitySpec::RootsnareSlowRate, dur, 1);
    if (ctx.handler)
    {
        ctx.handler->PSendSysMessage("Stormbreak: Rootsnare (rank {}) snared a rival for {} ({} ms).",
            rank, dmg, dur);
        SendHud(ctx.reporter, "Rootsnare R{} — {}", rank, dmg);
        ScheduleReadyCue(ctx.reporter, *ctx.state, Loadout::Ability::Rootsnare);
    }
    return true;
}

// Shared ability dispatch (Phase 4 Gate C13): the single switch both the player command (HandleAbility)
// and the rival AI (RivalCastDecision) route through, so player and AI invoke the exact same validated
// Cast* implementation for a family — the AC-07 "player and AI invoke the same validated implementations".
static bool CastAbility(CastContext const& ctx, Loadout::Ability ability, uint32 rank)
{
    switch (ability)
    {
        case Loadout::Ability::GaleArc:    return CastGaleArc(ctx, rank);
        case Loadout::Ability::EmberBloom: return CastEmberBloom(ctx, rank);
        case Loadout::Ability::Dewguard:   return CastDewguard(ctx, rank);
        case Loadout::Ability::Rootsnare:  return CastRootsnare(ctx, rank);
        default:                           return false; // Ability::None — never dispatched
    }
}

// P1.2 shared player activation seam: the single validated body behind BOTH player routes — the
// `.stormbreak ability` QA command and the protocol-v1 action-bar activation (chat-hook consumer
// below). Byte-identical to the accepted C12/C13 HandleAbility body, extracted verbatim so the two
// entry points can never drift: session/phase/slot guards first, then the SAME CastContext +
// CastAbility seam the rival AI uses.
static bool ActivateAbilitySlot(ChatHandler* handler, Player* player, uint32 slotIndex)
{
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

    if (slotIndex >= Loadout::SlotCount)
    {
        handler->PSendSysMessage("Stormbreak: slot must be 0 or 1.");
        SendHud(player, "Slot must be 0 or 1");
        return true;
    }

    State& state = it->second;
    Loadout::Slot const& slot = Loadout::SlotAt(state.loadout, slotIndex);
    if (slot.ability == Loadout::Ability::None)
    {
        handler->PSendSysMessage("Stormbreak: that slot is empty.");
        SendHud(player, "Slot {} is empty", slotIndex);
        return true;
    }

    // The player casts through the SAME shared seam the rival AI uses (Phase 4 Gate C13): caster
    // and reporter are the player, `handler` is set so all the player-facing chat/HUD/ready-cue
    // feedback fires, and the ability state is the player's own State fields — byte-identical to C12.
    CastContext ctx{
        player, player, handler, &state, &state.lastCast, &state.shield, state.level, Ledger::PlayerSlot
    };
    return CastAbility(ctx, slot.ability, slot.rank);
}

// Definition of the forward-declared rival AI ability decision (Phase 4 Gate C13). Resolves the owning
// match and this rival's ledger slot + seeded AbilityState, applies the pure Protocol::ChooseCastSlot
// readiness rule, and — when a slot is ready — casts it through the SAME shared seam the player uses. A
// no-op whenever the match is not in its fight phase, the bot has no seeded state, or nothing is ready.
static void RivalCastDecision(Creature* bot)
{
    ObjectGuid const ownerGuid = OwningHumanOf(bot);
    Player* player = ObjectAccessor::FindPlayer(ownerGuid);
    if (!player)
        return;
    auto it = Sessions.find(ownerGuid);
    if (it == Sessions.end())
        return;
    State& state = it->second;
    if (state.ended || state.radius <= 0.0f)
        return;

    // This rival's ledger slot is its index in bots[] + 1 (the player is slot 0).
    uint32 const slot = OwnerSlotOf(state, bot->GetGUID());
    if (slot == Ledger::InvalidSlot)
        return;

    auto abilityIt = state.botAbilities.find(bot->GetGUID());
    if (abilityIt == state.botAbilities.end())
        return;
    AbilityState& ability = abilityIt->second;

    // Per-family elapsed-since-last-cast, in the CooldownIndex order the pure decision expects.
    auto now = std::chrono::steady_clock::now();
    std::array<uint32, 4> elapsed{};
    for (uint32 i = 0; i < elapsed.size(); ++i)
        elapsed[i] = static_cast<uint32>(
            std::chrono::duration_cast<std::chrono::milliseconds>(now - ability.lastCast[i]).count());

    uint32 const chosen = Protocol::ChooseCastSlot(ability.loadout, elapsed);
    if (chosen == Protocol::NoCastSlot)
        return;

    Loadout::Slot const& equipped = Loadout::SlotAt(ability.loadout, chosen);
    CastContext ctx{
        bot,                                   // caster
        player,                                // reporter — the owning player's session sinks the records
        nullptr,                               // handler — a bot cast is silent to the human (no chat/HUD/cue)
        &state,
        &ability.lastCast,                     // the bot's OWN per-family cooldown timers
        &ability.shield,                       // the bot's OWN absorb pool
        state.ledger.slots[slot].model.level,  // the bot's effective level for the damage bonus
        slot
    };
    CastAbility(ctx, equipped.ability, equipped.rank);
}

// P1.1 (Warden gate): the single enter transition every player route shares. The body is the
// accepted C1..C25 `.stormbreak enter` sequence, extracted verbatim — admission check via the
// pure Gate contract, then mint session -> ENTER LogMatch -> teleport -> countdown, in that
// exact order. Callers (gossip NPC, QA command) only translate the verdict into feedback.
static Gate::Verdict EnterStormbreak(Player* player)
{
    Gate::Verdict const verdict =
        Gate::Decide(Gate::Request::Enter, Sessions.contains(player->GetGUID()));
    if (!Gate::Admits(verdict))
        return verdict;

    uint32 generation = NextGeneration++;
    Sessions.emplace(player->GetGUID(), State{ player->GetMapId(), player->GetPositionX(),
        player->GetPositionY(), player->GetPositionZ(), player->GetOrientation(), {}, {}, {}, {}, {}, {}, 0.0f,
        generation, false, {}, {} });
    // Stage 2A bookkeeping: open this session's match in the directory and enroll
    // the human at the solo layout's slot 0. Same generation as the session, so
    // both guards answer identically.
    // Only the minted id is kept: Close (the unrecoverable branch below) erases the
    // Match record, so holding a reference across this block would dangle.
    uint32 const matchId = MatchDirectory.Open(generation).id;
    EnrollHumanOrRecover(matchId, player->GetGUID());
    LogMatch(player->GetGUID(), generation, Acore::StringFormat(
        "ENTER return_map={} return_pos=({:.1f},{:.1f},{:.1f})", player->GetMapId(),
        player->GetPositionX(), player->GetPositionY(), player->GetPositionZ()));
    player->TeleportTo(ArenaMap, ArenaX, ArenaY, ArenaZ, ArenaO);

    ScheduleCountdown(player->GetGUID(), matchId, generation);
    return verdict;
}

// P1.1 (Warden gate): the single leave transition — the accepted `.stormbreak leave` body
// (voluntary exit: full Cleanup with return-snapshot restore), gated by the same pure contract.
static Gate::Verdict LeaveStormbreak(Player* player)
{
    Gate::Verdict const verdict =
        Gate::Decide(Gate::Request::Leave, Sessions.contains(player->GetGUID()));
    if (Gate::Releases(verdict))
        Cleanup(player, true);
    return verdict;
}

// P1.1 (Warden gate): the single replay transition — the accepted `.stormbreak replay` body
// extracted verbatim (despawn the finished match's summons, reset the session in place, mint a
// fresh generation, re-teleport + countdown), gated by the same pure contract. Callers (gossip
// NPC, QA command) only translate the verdict into the frozen feedback line.
static Gate::Verdict ReplayStormbreak(Player* player)
{
    Gate::Verdict const verdict =
        Gate::Decide(Gate::Request::Replay, Sessions.contains(player->GetGUID()));
    if (!Gate::Replays(verdict))
        return verdict;

    auto it = Sessions.find(player->GetGUID());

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
    // P1.1: the arena-side gate Warden belongs to the finished match — despawn it too;
    // StartMatch summons a fresh one for the replayed match.
    if (Creature* gate = ObjectAccessor::GetCreature(*player, it->second.gateWarden))
        gate->DespawnOrUnsummon();
    ClearBoundary(player, it->second);
    // Clear any live Rootsnare slow from the finished match: the deferred restore is dropped by the
    // generation bump below, so force the player's run speed back to normal here — the same
    // unconditional teardown restore Cleanup performs (replay does not route through Cleanup).
    RestorePlayerRunSpeed(player);
    // Same reason the session's hp/level reset below is not enough: defeat is settled from the
    // REAL unit (`!player->IsAlive()`), so replaying after a loss would re-enter the fresh match
    // already dead and settle DEFEAT on the first tick — observed live as a match ending at
    // time_ms=1003. The replayed match starts from a living player, like a fresh Enter.
    RestorePlayerLife(player);
    // ...and at FULL health, for the same reason one step later: a player who survived the
    // finished match at low hp would otherwise be killed by the fresh match's first storm tick
    // (observed live: RESULT placement=6 time_ms=1002 through the Warden's Replay option).
    RestorePlayerHealth(player);
    it->second.bots.fill(ObjectGuid::Empty);
    it->second.wisps.clear();
    it->second.pveMobs.clear();
    it->second.pveKillers.clear();
    it->second.botAbilities.clear();
    it->second.caches.clear();
    it->second.motes.clear();
    it->second.gateWarden = ObjectGuid::Empty;
    it->second.radius = 0.0f;
    it->second.ended = false;
    it->second.stormPhase = Storm::GracePhase;
    it->second.breakTicks = 0;
    it->second.resolution = {};
    it->second.rivalKillers.clear();
    it->second.creaturesDefeated = 0;
    it->second.fightStart = {};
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
    uint32 const priorGeneration = it->second.generation;
    uint32 generation = NextGeneration++;
    it->second.generation = generation;
    // D-1: capture the FINISHED match's log key before the directory swap below.
    // MatchLogKey resolves the id by GUID, so after Replay mints the fresh id it
    // would pair the NEW id with the prior generation and emit a key belonging to
    // no real match. Same capture-before-mutate rule the CLEANUP line follows (N-1):
    // the REPLAY line is the finished match's last line and must carry its key.
    std::string const priorMatchKey = MatchLogKey(player->GetGUID(), priorGeneration);
    // D-1 (design §6.1/§9): practice Replay mints a fresh generation AND a fresh
    // MatchId. The finished match is closed and a successor opened, carrying the
    // human across at the same slot; the finished match's rivals are gone from the
    // index (their summons were despawned above). Because the id changes too, the
    // two matches never share a `match=M<id>:<gen>` key and each practice run greps
    // as its own match — the correlation promise §9 accepts.
    //
    // The guard contract is unchanged: any deferred work captured under the OLD
    // (id, generation) now mismatches on BOTH components, so stale callbacks still
    // only drop. A session with no directory match keeps id 0: no guard ever holds
    // for it, so the countdown stays silent and StartMatch hard-fails the desync
    // (stage-2A review NB(4) — replay on an unknown match is not a silent free pass).
    uint32 renewedMatchId = 0;
    if (Roster::Match const* match = MatchOf(player->GetGUID()))
        if (Roster::Match const* fresh = MatchDirectory.Replay(match->id, generation))
            renewedMatchId = fresh->id;
    LOG_INFO("morphdeck.stormbreak", "{} REPLAY next_generation={} next_match={}",
        priorMatchKey, generation, renewedMatchId);

    player->TeleportTo(ArenaMap, ArenaX, ArenaY, ArenaZ, ArenaO);
    ScheduleCountdown(player->GetGUID(), renewedMatchId, generation);
    return verdict;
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
            { "xp", HandleXp, rbac::RBAC_PERM_COMMAND_DEV, Console::No },
            { "wound", HandleWound, rbac::RBAC_PERM_COMMAND_DEV, Console::No },
            { "perf", HandlePerf, rbac::RBAC_PERM_COMMAND_DEV, Console::No }
        };
        static ChatCommandTable root = { { "stormbreak", sub } };
        return root;
    }

    // QA wrapper (P1.1): the command route now only calls the shared transition and echoes
    // the frozen Gate feedback line — behaviour and chat output are byte-identical to C1..C25.
    static bool HandleEnter(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        handler->PSendSysMessage(Gate::Feedback(EnterStormbreak(player)));
        return true;
    }

    // QA wrapper (P1.1): see HandleEnter.
    static bool HandleLeave(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        handler->PSendSysMessage(Gate::Feedback(LeaveStormbreak(player)));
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

    // QA wrapper (P1.1): the command route now only calls the shared ReplayStormbreak
    // transition and echoes the frozen Gate feedback line — behaviour and chat output are
    // byte-identical to the pre-extraction `.stormbreak replay`.
    static bool HandleReplay(ChatHandler* handler)
    {
        Player* player = handler->GetPlayer();
        if (!player)
            return false;
        handler->PSendSysMessage(Gate::Feedback(ReplayStormbreak(player)));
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
        return ActivateAbilitySlot(handler, player, slotArg.value_or(0));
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

        // C21 (AC-09): the payout rolls from the seeded cache table — pure in
        // (rewardSeed, token), so re-processing this open always rolls this exact reward.
        Ledger::Reward const rolled = RewardTable::Roll(RewardTable::Cache, state.rewardSeed, token);
        // Route the reward through the six-slot ledger keyed by the cache GUID so a
        // re-processed open can never pay out twice. The player (slot 0) owns caches;
        // only a fresh, valid claim credits the player and emits the CACHE record.
        if (!ClaimReward(state, token, Ledger::PlayerSlot, rolled.xp, rolled.stormglass))
        {
            handler->PSendSysMessage("Stormbreak: cache already credited.");
            return true;
        }
        // Apply Stormglass before GrantExperience can emit a LEVELUP record, so its
        // Stormglass field reflects this cache's full reward.
        GrantStormglass(state, rolled.stormglass);
        GrantExperience(player, state, rolled.xp);
        // remaining reflects the post-erase count so consumers can track the ring draining.
        // token (C21, additive) names the roll input, so the payout is recomputable
        // offline from the FIGHT record's reward_seed alone.
        ChatHandler(player->GetSession()).PSendSysMessage("SBREC|v={}|phase=CACHE|xp={}|sg={}|remaining={}|token={}",
            Protocol::ProtocolVersion, rolled.xp, rolled.stormglass, state.caches.size(), token);
        handler->PSendSysMessage("Stormbreak: cache opened — {} xp, {} sg.", rolled.xp, rolled.stormglass);
        return true;
    }

    // Dev diagnostic hook (Phase E C18), following HandleGrant/HandleXp's pattern: set a rival's
    // live health to a percentage of its max so the AC-10 disengage-to-heal decision — which keys
    // on the rival's REAL Unit health, far above any in-match damage source — is deterministically
    // reproducible at runtime. Dev-only (RBAC_PERM_COMMAND_DEV); it mutates nothing but the one
    // rival's current health and grants no reward, XP, or state.
    static bool HandleWound(ChatHandler* handler, uint32 slot, uint32 healthPct)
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
        if (slot < 1 || slot > RivalCount)
        {
            handler->PSendSysMessage("Stormbreak: wound expects a rival slot 1..{}.", RivalCount);
            return true;
        }
        if (healthPct == 0 || healthPct > 100)
        {
            handler->PSendSysMessage("Stormbreak: wound expects a health percentage 1..100.");
            return true;
        }

        Creature* bot = ObjectAccessor::GetCreature(*player, it->second.bots[slot - 1]);
        if (!bot || !bot->IsAlive())
        {
            handler->PSendSysMessage("Stormbreak: rival {} is not available.", slot);
            return true;
        }

        bot->SetHealth(std::max<uint32>(1, static_cast<uint32>(
            static_cast<uint64>(bot->GetMaxHealth()) * healthPct / 100)));
        handler->PSendSysMessage("Stormbreak: wounded rival {} to {}/{}.", slot, bot->GetHealth(),
            bot->GetMaxHealth());
        return true;
    }

    // Dev diagnostic (C24, AC-14 performance evidence), following HandleWound's pattern: report
    // the rival-AI update-cost window accumulated since the last read (count, average, max) next
    // to the world updater's own mean/last tick so one line correlates AI cost with tick cost,
    // then reset the window. Observation only — prints and clears, mutates no match state.
    static bool HandlePerf(ChatHandler* handler)
    {
        uint64 const avgUs = RivalAiPerf.updates ? RivalAiPerf.totalUs / RivalAiPerf.updates : 0;
        handler->PSendSysMessage(
            "Stormbreak perf: ai_updates={} ai_avg_us={} ai_max_us={} world_mean_ms={} world_last_ms={}",
            RivalAiPerf.updates, avgUs, RivalAiPerf.maxUs,
            sWorldUpdateTime.GetAverageUpdateTime(), sWorldUpdateTime.GetLastUpdateTime());
        RivalAiPerf = {};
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

// P1.4 stage 2B-2: the world-tick pump behind MatchScheduler — one Update per world
// tick, following the design's match-owned timer seam (§8 stage 2 "MatchScheduler
// with (matchId, generation) guards", new WorldScript OnUpdate). Scheduling stays
// cheap: with no live match the scheduler holds no tasks and Update is a no-op.
class MatchPump final : public WorldScript
{
public:
    MatchPump() : WorldScript("StormbreakMatchPump", { WORLDHOOK_ON_UPDATE }) { }

    void OnUpdate(uint32 diff) override
    {
        MatchScheduler.Update(diff);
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

        // Fresh snapshot, not a replay: the disconnected match's records are gone. The
        // session (and its generation) died with the logout, so the correlation line
        // carries generation 0 — "no live match" — alongside the stranded player's GUID.
        LogMatch(player->GetGUID(), 0, "FORFEIT reason=reconnect");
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

// P1.1: the Stormbreak Warden gatekeeper NPC — the first command-free player entry route.
// Pure presentation over the shared transitions: the gossip menu offers the one action the
// Gate contract would authorise for this player's current state (enter from outside, leave
// from inside), and selecting it runs the exact same EnterStormbreak/LeaveStormbreak bodies
// the QA commands use. No match logic lives here; the NPC template binds via ScriptName
// 'stormbreak_warden_gate' (module SQL, entry Gate::NpcEntry).
class WardenGate final : public CreatureScript
{
public:
    WardenGate() : CreatureScript("stormbreak_warden_gate") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        ClearGossipMenuFor(player);
        // A scripted OnGossipHello suppresses the core's default questgiver
        // menu; rebuild it here or the Warden's quest chain (900002+) is
        // invisible after the first quest.
        if (creature->IsQuestGiver())
            player->PrepareQuestMenu(creature->GetGUID());
        if (Sessions.contains(player->GetGUID()))
        {
            // P1.1: inside a session the arena-side Warden is the full command-free
            // surface — leave (restore + cleanup) or replay (fresh match, same
            // shared transition the QA command uses).
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, Gate::LeaveLabel,
                GOSSIP_SENDER_MAIN, Gate::GossipActionLeave);
            AddGossipItemFor(player, GOSSIP_ICON_BATTLE, Gate::ReplayLabel,
                GOSSIP_SENDER_MAIN, Gate::GossipActionReplay);
        }
        else
            AddGossipItemFor(player, GOSSIP_ICON_BATTLE, Gate::EnterLabel,
                GOSSIP_SENDER_MAIN, Gate::GossipActionEnter);
        SendGossipMenuFor(player, DEFAULT_GOSSIP_MESSAGE, creature->GetGUID());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 sender, uint32 action) override
    {
        CloseGossipMenuFor(player);
        if (sender != GOSSIP_SENDER_MAIN)
            return true;

        Gate::Verdict verdict;
        if (action == Gate::GossipActionEnter)
            verdict = EnterStormbreak(player);
        else if (action == Gate::GossipActionLeave)
            verdict = LeaveStormbreak(player);
        else if (action == Gate::GossipActionReplay)
            verdict = ReplayStormbreak(player);
        else
            return true;

        ChatHandler(player->GetSession()).PSendSysMessage(Gate::Feedback(verdict));
        return true;
    }
};

// P1.2 protocol-v1 action-bar transport consumer: the command-free player activation route.
// The WoWee client frames a MorphDeck::Protocol ActionBarActivate envelope as "MDP:..." text and
// sends it as a PRIVATE addon self-whisper (CHAT_MSG_WHISPER, LANG_ADDON, target = self). This
// private-chat hook fires inside Player::Whisper BEFORE any packet is built, so returning false
// consumes the frame with zero echo — no other player, log line, or chat window ever sees the
// payload. The ENTIRE decision — consume, transport enforcement (whisper + addon language +
// sender==receiver only), single Decode/IsValid gate, replay guard — lives in the pure, unit-tested
// Protocol::ClassifyActionBarFrame; this adapter only feeds inputs in and executes the verdict:
// activation dispatches through the SAME ActivateAbilitySlot seam as `.stormbreak ability`, so the
// server stays the sole combat authority. Normal chat (anything not "MDP:"-framed) is untouched.

// The pure rule mirrors these core enums by value; if core ever drifts, fail the build here —
// at the adapter — rather than silently changing the transport surface.
static_assert(MorphDeck::Protocol::WhisperChatType == CHAT_MSG_WHISPER,
    "morphdeck_protocol.h WhisperChatType must mirror CHAT_MSG_WHISPER");
static_assert(MorphDeck::Protocol::AddonLanguage == LANG_ADDON,
    "morphdeck_protocol.h AddonLanguage must mirror LANG_ADDON");

class ActionBar final : public PlayerScript
{
public:
    ActionBar() : PlayerScript("StormbreakActionBar", { PLAYERHOOK_CAN_PLAYER_USE_PRIVATE_CHAT }) { }

    bool OnPlayerCanUseChat(Player* player, uint32 type, uint32 language, std::string& msg, Player* receiver) override
    {
        auto it = Sessions.find(player->GetGUID());
        bool const inSession = it != Sessions.end();

        auto const verdict = MorphDeck::Protocol::ClassifyActionBarFrame(
            type, language, receiver == player, msg,
            inSession, inSession ? it->second.lastActivationRequest : 0u);

        if (verdict.remember)
            it->second.lastActivationRequest = verdict.requestId;
        if (verdict.activate)
        {
            ChatHandler handler(player->GetSession());
            ActivateAbilitySlot(&handler, player, verdict.slot);
        }
        return !verdict.consume; // wire lines are transport — never echoed as speech
    }
};
}

void AddStormbreakPhaseAScripts()
{
    new Stormbreak::Rival();
    new Stormbreak::Commands();
    new Stormbreak::MatchPump();
    new Stormbreak::Lifecycle();
    new Stormbreak::Shield();
    new Stormbreak::WardenGate();
    new Stormbreak::ActionBar();
}
