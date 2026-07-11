# P1 Claim-Level Verdict Prep — 2026-07-11

## Verification commands run
```bash
git rev-parse HEAD
c7618d325a6c05ee48ded73775b35ff123e43cbf
git status --short
?? .openclaw/
?? AGENTS.md
?? HEARTBEAT.md
?? IDENTITY.md
?? SOUL.md
?? TOOLS.md
?? USER.md
?? docs/morphdeck-wowee/evidence/P1/2026-07-11-p1-claim-verdict-prep.md
find docs/morphdeck-wowee/evidence/P1 -maxdepth 1 -type f | sort
docs/morphdeck-wowee/evidence/P1/2026-07-10-contained-runtime-probe.md
docs/morphdeck-wowee/evidence/P1/2026-07-10-host-toolchain-inventory.md
docs/morphdeck-wowee/evidence/P1/2026-07-10-ubuntu-vulkan-probe.log
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-cli-data-source-audit.md
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-contained-release-probe.log
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-data-path-contained-probe.log
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ls-remote.log
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-metadata.json
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-sha256.txt
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-tar-listing.txt
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-source-excerpts.md
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-contained-runtime-probe.log
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-lvp-contained-runtime-probe.log
docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-mesa-contained-runtime-probe.log
docs/morphdeck-wowee/evidence/P1/2026-07-11-p1-claim-verdict-prep.md
grep source for AzerothCore/connectivity/catalog/SQL hooks
```

## Existing P1 evidence artifacts inspected
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-contained-runtime-probe.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-host-toolchain-inventory.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-ubuntu-vulkan-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-cli-data-source-audit.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-contained-release-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-data-path-contained-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ls-remote.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-metadata.json`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-sha256.txt`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-release-tar-listing.txt`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-source-excerpts.md`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-contained-runtime-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-lvp-contained-runtime-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-10-wowee-ubuntu-mesa-contained-runtime-probe.log`
- `docs/morphdeck-wowee/evidence/P1/2026-07-11-p1-claim-verdict-prep.md`

## Source evidence excerpts: catalog/open-format surface
```text
/tmp/wowee-audit/include/pipeline/wowee_creature_difficulties.hpp:10:// Wowee Open Creature Difficulty catalog (.wcdf) — novel
/tmp/wowee-audit/include/pipeline/wowee_crafting_recipes.hpp:10:// Wowee Open Crafting Recipe catalog (.wcra) —
/tmp/wowee-audit/include/pipeline/wowee_unit_movement.hpp:10:// Wowee Open Unit Movement Type catalog (.wumv) — novel
/tmp/wowee-audit/include/pipeline/wowee_events.hpp:10:// Wowee Open Seasonal Event catalog (.wsea) — novel
/tmp/wowee-audit/include/pipeline/wowee_events.hpp:12:// AzerothCore-style game_event / game_event_creature /
/tmp/wowee-audit/include/pipeline/wowee_spell_mechanics.hpp:10:// Wowee Open Spell Mechanic catalog (.wsmc) — novel
/tmp/wowee-audit/include/pipeline/wowee_spell_mechanics.hpp:12:// AzerothCore-style diminishing-returns (DR) tables. Defines
/tmp/wowee-audit/include/pipeline/wowee_runes.hpp:10:// Wowee Open Death Knight Rune Cost catalog (.wrun) — novel
/tmp/wowee-audit/include/pipeline/wowee_token_rewards.hpp:10:// Wowee Open Token Reward catalog (.wtbr) — novel
/tmp/wowee-audit/include/pipeline/wowee_pvp.hpp:10:// Wowee Open PvP Honor / Rank catalog (.wpvp) — novel
/tmp/wowee-audit/include/pipeline/wowee_pvp.hpp:11:// replacement for the AzerothCore-style PvP rank /
/tmp/wowee-audit/include/pipeline/wowee_server_broadcasts.hpp:10:// Wowee Open Server Channel Broadcast catalog (.wscb) —
/tmp/wowee-audit/include/pipeline/wowee_trainers.hpp:10:// Wowee Open Trainer / Vendor catalog (.wtrn) — novel
/tmp/wowee-audit/include/pipeline/wowee_trainers.hpp:11:// replacement for AzerothCore-style npc_trainer + npc_vendor
/tmp/wowee-audit/include/pipeline/wowee_tokens.hpp:10:// Wowee Open Token / Currency catalog (.wtkn) — novel
/tmp/wowee-audit/include/pipeline/wowee_tokens.hpp:13:// AzerothCore-style player_currency SQL tables. The 28th
/tmp/wowee-audit/include/pipeline/wowee_spell_power_costs.hpp:10:// Wowee Open Spell Power Cost catalog (.wspc) — novel
/tmp/wowee-audit/include/pipeline/wowee_spell_proc_rules.hpp:10:// Wowee Open Spell Proc Rules catalog (.wprc) —
/tmp/wowee-audit/include/pipeline/wowee_conditions.hpp:10:// Wowee Open Player Condition catalog (.wpcd) — novel
/tmp/wowee-audit/include/pipeline/wowee_conditions.hpp:12:// AzerothCore-style condition_template SQL tables. The
/tmp/wowee-audit/include/pipeline/wowee_game_tips.hpp:10:// Wowee Open Game Tips catalog (.wgtp) — novel replacement
/tmp/wowee-audit/include/pipeline/wowee_heroic_scaling.hpp:10:// Wowee Open Heroic Loot Scaling catalog (.whrd) —
/tmp/wowee-audit/include/pipeline/wowee_bags.hpp:10:// Wowee Open Bag / Bank Slot catalog (.wbnk) — novel
/tmp/wowee-audit/include/pipeline/wowee_skills.hpp:12:// AzerothCore-style player_classlevelstats / skill base
/tmp/wowee-audit/include/pipeline/wowee_factions.hpp:12:// AzerothCore-style reputation_reward / reputation_spillover
/tmp/wowee-audit/include/pipeline/wowee_sky_params.hpp:10:// Wowee Open Sky Parameters catalog (.wskp) — novel
/tmp/wowee-audit/include/pipeline/wowee_mounts.hpp:10:// Wowee Open Mount catalog (.wmou) — novel replacement for
/tmp/wowee-audit/include/pipeline/wowee_creature_patrols.hpp:10:// Wowee Open Creature Patrol Path catalog (.wcmr) —
/tmp/wowee-audit/include/pipeline/wowee_boss_encounters.hpp:10:// Wowee Open Boss Encounter catalog (.wbos) — novel
/tmp/wowee-audit/include/pipeline/wowee_spell_visuals.hpp:10:// Wowee Open Spell Visual Kit catalog (.wsvk) — novel
/tmp/wowee-audit/include/pipeline/wowee_spell_visuals.hpp:12:// SpellVisualEffectName.dbc + the AzerothCore-style spell
/tmp/wowee-audit/include/pipeline/wowee_stat_curves.hpp:10:// Wowee Open Stat Modifier Curve catalog (.wstm) —
/tmp/wowee-audit/include/pipeline/wowee_global_channels.hpp:10:// Wowee Open Global Chat Channel catalog (.wgch) —
/tmp/wowee-audit/include/pipeline/wowee_glyph_slots.hpp:10:// Wowee Open Glyph Slot catalog (.wgfs) — novel
/tmp/wowee-audit/include/pipeline/wowee_hearth_binds.hpp:10:// Wowee Open Hearth Bind Point catalog (.whrt) — novel
/tmp/wowee-audit/include/pipeline/wowee_cinematics.hpp:10:// Wowee Open Cinematic catalog (.wcms) — novel replacement
/tmp/wowee-audit/include/pipeline/wowee_cinematics.hpp:12:// CinematicSequences.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_achievements.hpp:12:// AchievementCategory.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_spell_reagents.hpp:10:// Wowee Open Spell Reagent catalog (.wspr) — novel
/tmp/wowee-audit/include/pipeline/wowee_creature_families.hpp:10:// Wowee Open Creature Family catalog (.wcef) — novel
/tmp/wowee-audit/include/pipeline/wowee_tabards.hpp:10:// Wowee Open Tabard Design catalog (.wtbd) — novel
/tmp/wowee-audit/include/pipeline/wowee_instance_lockouts.hpp:10:// Wowee Open Instance Lockout Schedule catalog (.whld)
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:10:// Wowee Open Server Config catalog (.wcfg) — novel
/tmp/wowee-audit/include/pipeline/wowee_items.hpp:12:// item_template tables that AzerothCore-style servers store
/tmp/wowee-audit/include/pipeline/wowee_guilds.hpp:10:// Wowee Open Guild catalog (.wgld) — novel replacement for
/tmp/wowee-audit/include/pipeline/wowee_guilds.hpp:11:// AzerothCore-style guild + guild_member + guild_rank +
/tmp/wowee-audit/include/pipeline/wowee_random_property.hpp:10:// Wowee Open Item Random Property Pool catalog
/tmp/wowee-audit/include/pipeline/wowee_anniversary_events.hpp:10:// Wowee Open Anniversary & Recurring Event catalog
/tmp/wowee-audit/include/pipeline/wowee_battlegrounds.hpp:11:// Wowee Open Battleground Definition catalog (.wbgd) —
/tmp/wowee-audit/include/pipeline/wowee_battlegrounds.hpp:13:// PvpDifficulty.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_spell_cast_times.hpp:10:// Wowee Open Spell Cast Time Index catalog (.wsct) — novel
/tmp/wowee-audit/include/pipeline/wowee_item_flags.hpp:10:// Wowee Open Item Flag Set catalog (.wifs) — novel
/tmp/wowee-audit/include/pipeline/wowee_item_materials.hpp:10:// Wowee Open Item Material catalog (.wmat) — novel
/tmp/wowee-audit/include/pipeline/wowee_reputation_rewards.hpp:10:// Wowee Open Reputation Reward Tier catalog (.wrpr) —
/tmp/wowee-audit/include/pipeline/wowee_world_state_ui.hpp:10:// Wowee Open World State UI catalog (.wwui) — novel
/tmp/wowee-audit/include/pipeline/wowee_world_state_ui.hpp:12:// AzerothCore-style world_state SQL data. The 48th open
/tmp/wowee-audit/include/pipeline/wowee_trade_skills.hpp:10:// Wowee Open Trade Skill / Recipe catalog (.wtsk) — novel
/tmp/wowee-audit/include/pipeline/wowee_npc_services.hpp:10:// Wowee Open NPC Service Definition catalog (.wbkd) —
/tmp/wowee-audit/include/pipeline/wowee_learning_notifications.hpp:10:// Wowee Open Learning Notification catalog (.wldn) —
/tmp/wowee-audit/include/pipeline/wowee_combat_formulas.hpp:10:// Wowee Open Combat Formula catalog (.wcfr) —
/tmp/wowee-audit/include/pipeline/wowee_transit_schedule.hpp:10:// Wowee Open Transit Schedule catalog (.wtsc) —
/tmp/wowee-audit/include/pipeline/wowee_combat_maneuvers.hpp:10:// Wowee Open Combat Maneuver Group catalog (.wcmg) —
/tmp/wowee-audit/include/pipeline/wowee_raid_markers.hpp:10:// Wowee Open Raid Marker Set catalog (.wmar) — novel
/tmp/wowee-audit/include/pipeline/wowee_objects.hpp:11:// for AzerothCore-style gameobject_template SQL tables PLUS
/tmp/wowee-audit/include/pipeline/wowee_spawns.hpp:13:// AzerothCore-style servers use, plus the static doodad
/tmp/wowee-audit/include/pipeline/wowee_chars.hpp:10:// Wowee Open Character Classes/Races catalog (.wchc) —
/tmp/wowee-audit/include/pipeline/wowee_voiceovers.hpp:10:// Wowee Open Voiceover Audio catalog (.wvox) — novel
/tmp/wowee-audit/include/pipeline/wowee_pet_care.hpp:10:// Wowee Open Pet Care & Action catalog (.wpcr) — novel
/tmp/wowee-audit/include/pipeline/wowee_titles.hpp:10:// Wowee Open Title catalog (.wtit) — novel replacement for
/tmp/wowee-audit/include/pipeline/wowee_titles.hpp:11:// Blizzard's CharTitles.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_minimap_levels.hpp:10:// Wowee Open Minimap Multi-Level catalog (.wmnl) —
/tmp/wowee-audit/include/pipeline/wowee_loot_modes.hpp:10:// Wowee Open Loot Mode Policy catalog (.wlma) — novel
/tmp/wowee-audit/include/pipeline/wowee_spell_cooldowns.hpp:10:// Wowee Open Spell Cooldown Category catalog (.wscd) —
/tmp/wowee-audit/include/pipeline/wowee_skill_costs.hpp:10:// Wowee Open Skill Cost catalog (.wscs) — novel
/tmp/wowee-audit/include/pipeline/wowee_lfg.hpp:10:// Wowee Open Looking-For-Group Dungeon catalog (.wlfg) —
/tmp/wowee-audit/include/pipeline/wowee_lfg.hpp:12:// the AzerothCore-style dungeon-finder reward tables.
/tmp/wowee-audit/include/pipeline/wowee_guild_bank.hpp:10:// Wowee Open Guild Bank Tabs catalog (.wgbk) —
/tmp/wowee-audit/include/pipeline/wowee_companions.hpp:10:// Wowee Open Companion Pet catalog (.wcmp) — novel
/tmp/wowee-audit/include/pipeline/wowee_companions.hpp:12:// .dbc plus the AzerothCore-style critter / vanity-pet SQL
/tmp/wowee-audit/include/pipeline/wowee_chat_commands.hpp:10:// Wowee Open Chat Slash Commands catalog (.wcmd)
/tmp/wowee-audit/include/pipeline/wowee_mail.hpp:10:// Wowee Open Mail Template catalog (.wmal) — novel
/tmp/wowee-audit/include/pipeline/wowee_mail.hpp:11:// replacement for AzerothCore-style mail_loot_template SQL
/tmp/wowee-audit/include/pipeline/wowee_spell_variants.hpp:10:// Wowee Open Spell Variant catalog (.wspv) — novel
/tmp/wowee-audit/include/pipeline/wowee_emotes.hpp:10:// Wowee Open Emote Definition catalog (.wemo) — novel
/tmp/wowee-audit/include/pipeline/asset_manager.hpp:25: * Use the asset_extract tool to extract MPQ archives first.
/tmp/wowee-audit/include/pipeline/wowee_localization.hpp:10:// Wowee Open Localization catalog (.wlan) — novel
/tmp/wowee-audit/include/pipeline/wowee_stable_slots.hpp:10:// Wowee Open Hunter Stable Slot catalog (.wstc) — novel
/tmp/wowee-audit/include/pipeline/wowee_quest_graph.hpp:10:// Wowee Open Quest Graph catalog (.wqgr) — novel
/tmp/wowee-audit/include/pipeline/wowee_creature_equipment.hpp:10:// Wowee Open Creature Equipment catalog (.wceq) — novel
/tmp/wowee-audit/include/pipeline/wowee_creature_equipment.hpp:11:// replacement for the AzerothCore-style creature_equip_template
/tmp/wowee-audit/include/pipeline/wowee_creatures.hpp:11:// for AzerothCore-style creature_template SQL tables PLUS
/tmp/wowee-audit/include/pipeline/wowee_pet_talents.hpp:10:// Wowee Open Pet Talent Tree catalog (.wptt) — novel
/tmp/wowee-audit/include/pipeline/wowee_vehicles.hpp:10:// Wowee Open Vehicle catalog (.wvhc) — novel replacement for
/tmp/wowee-audit/include/pipeline/wowee_vehicles.hpp:12:// AzerothCore-style vehicle_template SQL tables. The 43rd
/tmp/wowee-audit/include/pipeline/wowee_combat_stats.hpp:10:// Wowee Open Combat Stats Baseline catalog (.wcst)
/tmp/wowee-audit/include/pipeline/wowee_animations.hpp:10:// Wowee Open Animation Data catalog (.wani) — novel
/tmp/wowee-audit/include/pipeline/wowee_liquids.hpp:10:// Wowee Open Liquid Type catalog (.wliq) — novel replacement
/tmp/wowee-audit/include/pipeline/wowee_liquids.hpp:11:// for Blizzard's LiquidType.dbc plus the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_battleground_rewards.hpp:10:// Wowee Open Battleground Reward Stages catalog
/tmp/wowee-audit/include/pipeline/wowee_model.hpp:15:// WOM1: static geometry | WOM2: + bones + animations | WOM3: + multi-batch materials
/tmp/wowee-audit/include/pipeline/wowee_model.hpp:46:    // WOM3: a contiguous slice of indices that draws with one material/texture.
/tmp/wowee-audit/include/pipeline/wowee_model.hpp:48:    // becomes one Batch in WOM3.
/tmp/wowee-audit/include/pipeline/wowee_model.hpp:63:    std::vector<Batch> batches;        // empty in WOM1/WOM2, populated in WOM3
/tmp/wowee-audit/include/pipeline/wowee_model.hpp:66:    uint32_t version = 1; // 1=WOM1(static), 2=WOM2(animated), 3=WOM3(multi-batch)
/tmp/wowee-audit/include/pipeline/wowee_currency_types.hpp:10:// Wowee Open Currency Type catalog (.wctr) — novel
/tmp/wowee-audit/include/pipeline/wowee_spell_schools.hpp:10:// Wowee Open Spell School catalog (.wsch) — novel
/tmp/wowee-audit/include/pipeline/wowee_spell_durations.hpp:10:// Wowee Open Spell Duration Index catalog (.wsdr) — novel
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:10:// Wowee Open Master Server Profile catalog (.wmsp) —
/tmp/wowee-audit/include/pipeline/wowee_auction.hpp:10:// Wowee Open Auction House catalog (.wauc) — novel
/tmp/wowee-audit/include/pipeline/wowee_auction.hpp:12:// AzerothCore-style auctionhouse / auctionhousebot SQL
/tmp/wowee-audit/include/pipeline/wowee_spell_procs.hpp:10:// Wowee Open Spell Proc Trigger catalog (.wsps) — novel
/tmp/wowee-audit/include/pipeline/wowee_loot.hpp:12:// tables AzerothCore-style servers use to drive what drops
/tmp/wowee-audit/include/pipeline/wowee_word_filters.hpp:10:// Wowee Open Word Filter catalog (.wwfl) — novel
/tmp/wowee-audit/include/pipeline/wowee_item_suffixes.hpp:10:// Wowee Open Item Random Suffix catalog (.wsuf) — novel
/tmp/wowee-audit/include/pipeline/wowee_item_suffixes.hpp:12:// ItemRandomSuffix.dbc plus the AzerothCore-style suffix-
/tmp/wowee-audit/include/pipeline/wowee_item_sets.hpp:10:// Wowee Open Item Set catalog (.wset) — novel replacement
/tmp/wowee-audit/include/pipeline/wowee_item_sets.hpp:12:// AzerothCore-style item_set_spell SQL data. New open
/tmp/wowee-audit/include/pipeline/wowee_mage_portals.hpp:10:// Wowee Open Mage Portal Destinations catalog
/tmp/wowee-audit/include/pipeline/wowee_macros.hpp:10:// Wowee Open Macro / Slash Command catalog (.wmac) — novel
/tmp/wowee-audit/include/pipeline/wowee_player_conditions.hpp:10:// Wowee Open Player Condition catalog (.wpcn) — novel
```

## Source evidence excerpts: connectivity surface
```text
/tmp/wowee-audit/include/pipeline/wowee_events.hpp:12:// AzerothCore-style game_event / game_event_creature /
/tmp/wowee-audit/include/pipeline/wowee_spell_mechanics.hpp:12:// AzerothCore-style diminishing-returns (DR) tables. Defines
/tmp/wowee-audit/include/pipeline/wowee_pvp.hpp:11:// replacement for the AzerothCore-style PvP rank /
/tmp/wowee-audit/include/pipeline/wowee_server_broadcasts.hpp:39://     channelKind (uint8)        — Login / SystemChannel /
/tmp/wowee-audit/include/pipeline/wowee_server_broadcasts.hpp:50:        Login          = 0,    // shown once on character
/tmp/wowee-audit/include/pipeline/wowee_trainers.hpp:11:// replacement for AzerothCore-style npc_trainer + npc_vendor
/tmp/wowee-audit/include/pipeline/wowee_tokens.hpp:13:// AzerothCore-style player_currency SQL tables. The 28th
/tmp/wowee-audit/include/pipeline/wowee_conditions.hpp:12:// AzerothCore-style condition_template SQL tables. The
/tmp/wowee-audit/include/pipeline/wowee_skills.hpp:12:// AzerothCore-style player_classlevelstats / skill base
/tmp/wowee-audit/include/pipeline/wowee_factions.hpp:12:// AzerothCore-style reputation_reward / reputation_spillover
/tmp/wowee-audit/include/pipeline/wowee_creature_patrols.hpp:11:// novel replacement for AzerothCore's creature_movement /
/tmp/wowee-audit/include/pipeline/wowee_boss_encounters.hpp:11:// replacement for AzerothCore's instance_encounter SQL
/tmp/wowee-audit/include/pipeline/wowee_spell_visuals.hpp:12:// SpellVisualEffectName.dbc + the AzerothCore-style spell
/tmp/wowee-audit/include/pipeline/wowee_global_channels.hpp:37://     channelKind (uint8)        — Global / RealmZone /
/tmp/wowee-audit/include/pipeline/wowee_global_channels.hpp:56:        RealmZone = 1,    // realm-wide zone-default
/tmp/wowee-audit/include/pipeline/wowee_cinematics.hpp:12:// CinematicSequences.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_cinematics.hpp:63:        Login             = 6,    // every login
/tmp/wowee-audit/include/pipeline/wowee_achievements.hpp:12:// AchievementCategory.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_achievements.hpp:77:        RealmFirst        = 0x04,
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:11:// replacement for the worldserver.conf / mangosd.conf
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:42://                                   / RealmType / World-
/tmp/wowee-audit/include/pipeline/wowee_server_config.hpp:63:        RealmType    = 4,    // Normal / PvP / RP /
/tmp/wowee-audit/include/pipeline/wowee_items.hpp:12:// item_template tables that AzerothCore-style servers store
/tmp/wowee-audit/include/pipeline/wowee_guilds.hpp:11:// AzerothCore-style guild + guild_member + guild_rank +
/tmp/wowee-audit/include/pipeline/wowee_battlegrounds.hpp:13:// PvpDifficulty.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_world_state_ui.hpp:12:// AzerothCore-style world_state SQL data. The 48th open
/tmp/wowee-audit/include/pipeline/wowee_trade_skills.hpp:12:// recipe portions of SkillLine.dbc plus the AzerothCore
/tmp/wowee-audit/include/pipeline/wowee_npc_services.hpp:11:// novel replacement for AzerothCore's npc_vendor /
/tmp/wowee-audit/include/pipeline/wowee_objects.hpp:11:// for AzerothCore-style gameobject_template SQL tables PLUS
/tmp/wowee-audit/include/pipeline/wowee_spawns.hpp:13:// AzerothCore-style servers use, plus the static doodad
/tmp/wowee-audit/include/pipeline/wowee_titles.hpp:11:// Blizzard's CharTitles.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_lfg.hpp:12:// the AzerothCore-style dungeon-finder reward tables.
/tmp/wowee-audit/include/pipeline/wowee_companions.hpp:12:// .dbc plus the AzerothCore-style critter / vanity-pet SQL
/tmp/wowee-audit/include/pipeline/wowee_mail.hpp:11:// replacement for AzerothCore-style mail_loot_template SQL
/tmp/wowee-audit/include/pipeline/wowee_creature_equipment.hpp:11:// replacement for the AzerothCore-style creature_equip_template
/tmp/wowee-audit/include/pipeline/wowee_creatures.hpp:11:// for AzerothCore-style creature_template SQL tables PLUS
/tmp/wowee-audit/include/pipeline/wowee_vehicles.hpp:12:// AzerothCore-style vehicle_template SQL tables. The 43rd
/tmp/wowee-audit/include/pipeline/wowee_liquids.hpp:11:// for Blizzard's LiquidType.dbc plus the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:11:// novel replacement for the hardcoded realmlist that the
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:21:// the hardcoded `realmlist.wtf` lookup that vanilla
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:27://   The realmlist is consumed by the login server before
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:57:struct WoweeRealmList {
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:58:    enum RealmType : uint8_t {
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:66:    enum RealmCategory : uint8_t {
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:127:class WoweeRealmListLoader {
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:129:    static bool save(const WoweeRealmList& cat,
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:131:    static WoweeRealmList load(const std::string& basePath);
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:136:    //   makeSingleRealm    — 1 entry: WoweeMain (WotLK
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:149:    static WoweeRealmList makeSingleRealm(const std::string& catalogName);
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:150:    static WoweeRealmList makePvPCluster(const std::string& catalogName);
/tmp/wowee-audit/include/pipeline/wowee_realm_list.hpp:151:    static WoweeRealmList makeMultiExpansion(const std::string& catalogName);
/tmp/wowee-audit/include/pipeline/wowee_auction.hpp:12:// AzerothCore-style auctionhouse / auctionhousebot SQL
/tmp/wowee-audit/include/pipeline/wowee_spell_procs.hpp:11:// replacement for AzerothCore's spell_proc_event SQL
/tmp/wowee-audit/include/pipeline/wowee_loot.hpp:12:// tables AzerothCore-style servers use to drive what drops
/tmp/wowee-audit/include/pipeline/wowee_item_suffixes.hpp:12:// ItemRandomSuffix.dbc plus the AzerothCore-style suffix-
/tmp/wowee-audit/include/pipeline/wowee_item_sets.hpp:12:// AzerothCore-style item_set_spell SQL data. New open
/tmp/wowee-audit/include/pipeline/wowee_player_conditions.hpp:12:// AzerothCore-style condition resolver. The 49th open
/tmp/wowee-audit/include/pipeline/wowee_triggers.hpp:13:// AreaTriggerTeleport.dbc + the AzerothCore-style
/tmp/wowee-audit/include/pipeline/wowee_talents.hpp:11:// Blizzard's TalentTab.dbc + Talent.dbc + the AzerothCore-
/tmp/wowee-audit/include/pipeline/wowee_player_spawn_profiles.hpp:11:// novel replacement for AzerothCore's playercreateinfo
/tmp/wowee-audit/include/pipeline/wowee_trade_rules.hpp:43://                                    SameRealmOnly /
/tmp/wowee-audit/include/pipeline/wowee_trade_rules.hpp:80:        SameRealmOnly    = 1,
/tmp/wowee-audit/include/pipeline/wowee_quests.hpp:11:// AzerothCore-style quest_template SQL tables PLUS the
/tmp/wowee-audit/include/pipeline/wowee_maps.hpp:11:// for Blizzard's Map.dbc + AreaTable.dbc + the AzerothCore-
/tmp/wowee-audit/include/pipeline/wowee_spells.hpp:11:// Blizzard's Spell.dbc + SpellEffect.dbc + the AzerothCore-
/tmp/wowee-audit/include/pipeline/wowee_pets.hpp:11:// for AzerothCore-style pet_template + pet_levelstats SQL
/tmp/wowee-audit/include/pipeline/wowee_channels.hpp:12:// AzerothCore-style chat_channel SQL tables. The 40th
/tmp/wowee-audit/include/pipeline/wowee_gossip.hpp:11:// for AzerothCore-style gossip_menu + gossip_menu_option +
/tmp/wowee-audit/include/pipeline/wowee_glyphs.hpp:12:// AzerothCore-style glyph_properties SQL tables. The 42nd
/tmp/wowee-audit/include/pipeline/wowee_tutorial_steps.hpp:15:// (Login / ZoneEnter / LevelUp / ItemPickup /
/tmp/wowee-audit/include/pipeline/wowee_tutorial_steps.hpp:40://     triggerEvent (uint8)         — 0=Login /
/tmp/wowee-audit/include/pipeline/wowee_tutorial_steps.hpp:51://                                     for Login)
/tmp/wowee-audit/include/pipeline/wowee_tutorial_steps.hpp:66:        Login        = 0,
/tmp/wowee-audit/include/pipeline/wowee_tutorial_steps.hpp:77:        uint8_t triggerEvent = Login;
/tmp/wowee-audit/include/pipeline/wowee_tutorial_steps.hpp:109:    //   makeNewbieFlow   — 5 Login-trigger steps for
/tmp/wowee-audit/include/pipeline/wowee_holidays.hpp:12:// HolidayNames.dbc plus the AzerothCore-style game_event SQL
/tmp/wowee-audit/include/pipeline/wowee_keybindings.hpp:11:// for Blizzard's KeyBinding.dbc plus the AzerothCore-style
/tmp/wowee-audit/include/auth/auth_handler.hpp:15:struct Realm;
/tmp/wowee-audit/include/auth/auth_handler.hpp:35:using RealmListCallback = std::function<void(const std::vector<Realm>& realms)>;
/tmp/wowee-audit/include/auth/auth_handler.hpp:62:    // Realm list
/tmp/wowee-audit/include/auth/auth_handler.hpp:63:    void requestRealmList();
/tmp/wowee-audit/include/auth/auth_handler.hpp:64:    const std::vector<Realm>& getRealms() const { return realms; }
/tmp/wowee-audit/include/auth/auth_handler.hpp:74:    void setOnRealmList(RealmListCallback callback) { onRealmList = callback; }
/tmp/wowee-audit/include/auth/auth_handler.hpp:84:    void sendRealmListRequest();
/tmp/wowee-audit/include/auth/auth_handler.hpp:85:    void handleRealmListResponse(network::Packet& packet);
/tmp/wowee-audit/include/auth/auth_handler.hpp:100:    std::vector<Realm> realms;
/tmp/wowee-audit/include/auth/auth_handler.hpp:105:    RealmListCallback onRealmList;
/tmp/wowee-audit/include/auth/auth_opcodes.hpp:14:    AUTHENTICATOR = 0x04,  // TrinityCore-style Google Authenticator token
/tmp/wowee-audit/include/auth/auth_opcodes.hpp:43:    IGR_WITHOUT_BNET = 0x17,
/tmp/wowee-audit/include/auth/auth_packets.hpp:78:// AUTHENTICATOR token packet builder (opcode 0x04 on many TrinityCore-derived servers)
/tmp/wowee-audit/include/auth/auth_packets.hpp:98:// Realm data structure
/tmp/wowee-audit/include/auth/auth_packets.hpp:99:struct Realm {
/tmp/wowee-audit/include/auth/auth_packets.hpp:120:class RealmListPacket {
/tmp/wowee-audit/include/auth/auth_packets.hpp:126:struct RealmListResponse {
/tmp/wowee-audit/include/auth/auth_packets.hpp:127:    std::vector<Realm> realms;
/tmp/wowee-audit/include/auth/auth_packets.hpp:131:class RealmListResponseParser {
/tmp/wowee-audit/include/auth/auth_packets.hpp:135:    [[nodiscard]] static bool parse(network::Packet& packet, RealmListResponse& response, uint8_t protocolVersion = 8);
/tmp/wowee-audit/include/ui/auth_screen.hpp:43:    void stopLoginMusic();
/tmp/wowee-audit/include/ui/auth_screen.hpp:104:    void saveLoginInfo(bool includePasswordHash);
/tmp/wowee-audit/include/ui/auth_screen.hpp:105:    void loadLoginInfo();
/tmp/wowee-audit/include/ui/auth_screen.hpp:135:    // ----- Login-screen graphics settings popup -----
/tmp/wowee-audit/include/ui/auth_screen.hpp:136:    bool showLoginSettings_ = false;
/tmp/wowee-audit/include/ui/auth_screen.hpp:140:    struct LoginGraphicsState {
/tmp/wowee-audit/include/ui/auth_screen.hpp:156:    LoginGraphicsState loginGfx_;
/tmp/wowee-audit/include/ui/auth_screen.hpp:159:    void renderLoginSettingsWindow();
/tmp/wowee-audit/include/ui/auth_screen.hpp:160:    void loadLoginGraphicsState();
/tmp/wowee-audit/include/ui/auth_screen.hpp:161:    void saveLoginGraphicsState();
/tmp/wowee-audit/include/ui/auth_screen.hpp:162:    static void applyPresetToState(LoginGraphicsState& s, int preset);
/tmp/wowee-audit/include/ui/ui_manager.hpp:68:    RealmScreen& getRealmScreen() { return *realmScreen; }
/tmp/wowee-audit/include/ui/ui_manager.hpp:93:    std::unique_ptr<RealmScreen> realmScreen;
/tmp/wowee-audit/include/ui/realm_screen.hpp:11: * Realm selection screen UI
/tmp/wowee-audit/include/ui/realm_screen.hpp:15:class RealmScreen {
/tmp/wowee-audit/include/ui/realm_screen.hpp:17:    RealmScreen();
/tmp/wowee-audit/include/ui/realm_screen.hpp:29:    void setOnRealmSelected(std::function<void(const std::string&, const std::string&)> callback) {
/tmp/wowee-audit/include/ui/realm_screen.hpp:30:        onRealmSelected = callback;
/tmp/wowee-audit/include/ui/realm_screen.hpp:39:        selectedRealmIndex = -1;
/tmp/wowee-audit/include/ui/realm_screen.hpp:42:        selectedRealmName.clear();
/tmp/wowee-audit/include/ui/realm_screen.hpp:43:        selectedRealmAddress.clear();
/tmp/wowee-audit/include/ui/realm_screen.hpp:52:        selectedRealmIndex = -1;
/tmp/wowee-audit/include/ui/realm_screen.hpp:54:        selectedRealmName.clear();
/tmp/wowee-audit/include/ui/realm_screen.hpp:55:        selectedRealmAddress.clear();
/tmp/wowee-audit/include/ui/realm_screen.hpp:67:    const std::string& getSelectedName() const { return selectedRealmName; }
/tmp/wowee-audit/include/ui/realm_screen.hpp:68:    const std::string& getSelectedAddress() const { return selectedRealmAddress; }
/tmp/wowee-audit/include/ui/realm_screen.hpp:72:    int selectedRealmIndex = -1;
/tmp/wowee-audit/include/ui/realm_screen.hpp:75:    std::string selectedRealmName;
/tmp/wowee-audit/include/ui/realm_screen.hpp:76:    std::string selectedRealmAddress;
/tmp/wowee-audit/include/ui/realm_screen.hpp:82:    std::function<void(const std::string&, const std::string&)> onRealmSelected;
/tmp/wowee-audit/include/ui/realm_screen.hpp:93:    const char* getRealmStatus(uint8_t flags) const;
/tmp/wowee-audit/include/ui/chat/gm_command_data.hpp:2:// Sourced from AzerothCore GM commands wiki.
/tmp/wowee-audit/include/ui/chat/gm_command_data.hpp:21:// The full AzerothCore list has 500+ commands — this table covers the
/tmp/wowee-audit/include/core/coordinates.hpp:30://   WoW emulators (TrinityCore, MaNGOS, AzerothCore, CMaNGOS) send positions
/tmp/wowee-audit/include/core/entity_spawner.hpp:71:    // Used by logoutToLogin() and loadOnlineWorldTerrain() for clean slate.
/tmp/wowee-audit/include/core/application.hpp:92:    void logoutToLogin();
/tmp/wowee-audit/include/core/application.hpp:122:    void performLogoutToLogin();
/tmp/wowee-audit/include/core/application.hpp:123:    void processDeferredLogoutToLogin();
/tmp/wowee-audit/include/core/application.hpp:160:    bool logoutToLoginPending_ = false;
/tmp/wowee-audit/include/game/world_packets.hpp:92:    // TrinityCore/AzerothCore auth response codes (3.3.5a)
/tmp/wowee-audit/include/game/world_packets.hpp:107:    LOGIN_SERVER_NOT_FOUND = 0x1A,  // Login server not found
/tmp/wowee-audit/include/game/world_packets.hpp:272:class PlayerLoginPacket {
/tmp/wowee-audit/include/game/world_packets.hpp:287:struct LoginVerifyWorldData {
/tmp/wowee-audit/include/game/world_packets.hpp:298:class LoginVerifyWorldParser {
/tmp/wowee-audit/include/game/world_packets.hpp:300:    static bool parse(network::Packet& packet, LoginVerifyWorldData& data);
/tmp/wowee-audit/include/game/world_packets.hpp:2083:    // Order matches AzerothCore handler: destBag, destSlot, srcBag, srcSlot.
/tmp/wowee-audit/include/game/quest_handler.hpp:136:    bool& pendingLoginQuestResyncRef() { return pendingLoginQuestResync_; }
/tmp/wowee-audit/include/game/quest_handler.hpp:137:    float& pendingLoginQuestResyncTimeoutRef() { return pendingLoginQuestResyncTimeout_; }
/tmp/wowee-audit/include/game/quest_handler.hpp:185:    bool pendingLoginQuestResync_ = false;
/tmp/wowee-audit/include/game/quest_handler.hpp:186:    float pendingLoginQuestResyncTimeout_ = 0.0f;
/tmp/wowee-audit/include/game/game_handler.hpp:206:    using CharLoginFailCallback = std::function<void(const std::string& reason)>;
/tmp/wowee-audit/include/game/game_handler.hpp:207:    void setCharLoginFailCallback(CharLoginFailCallback cb) { charLoginFailCallback_ = std::move(cb); }
/tmp/wowee-audit/include/game/game_handler.hpp:391:    // Returns -1 if not yet received. Indices match AzerothCore CombatRating enum.
/tmp/wowee-audit/include/game/game_handler.hpp:2575:    void handleCharLoginFailed(network::Packet& packet);
/tmp/wowee-audit/include/game/game_handler.hpp:2580:    void handleLoginVerifyWorld(network::Packet& packet);
/tmp/wowee-audit/include/game/game_handler.hpp:2745:    uint32_t realmId_ = 0;               // Realm ID from auth REALM_LIST (used in WotLK AUTH_SESSION)
/tmp/wowee-audit/include/game/game_handler.hpp:2887:    // WotLK 3.3.5a (AzerothCore/ChromieCraft): visible item entries appear at field
/tmp/wowee-audit/include/game/game_handler.hpp:3212:    bool pendingLoginQuestResync_ = false;
/tmp/wowee-audit/include/game/game_handler.hpp:3213:    float pendingLoginQuestResyncTimeout_ = 0.0f;
/tmp/wowee-audit/include/game/game_handler.hpp:3369:    CharLoginFailCallback charLoginFailCallback_;
/tmp/wowee-audit/include/game/game_handler.hpp:3434:    void handleLoginSetTimeSpeed(network::Packet& packet);
/tmp/wowee-audit/include/game/spell_defines.hpp:101:    // AzerothCore 3.3.5a SpellCastResult enum (SharedDefines.h)
/tmp/wowee-audit/include/game/expansion_profile.hpp:22:    uint16_t build = 0;           // Realm build (sent in LOGON_CHALLENGE)
```

## Preliminary claim verdicts before Sentinel

| P1 claim | Verdict | Evidence | Caveat / next gate |
|---|---|---|---|
| Buildability/runtime of WoWee release tools | GO-WITH-RISKS | Prior contained Ubuntu probes show release binary can initialize with Xvfb/Lavapipe path and asset_extract help works after dependencies; Alpine probe was invalid representative base due musl/glibc mismatch. | Native source build remains incomplete until SDL2 dev/CMake dependency path is tested. |
| Local AzerothCore connectivity | NO-GO for now / unproven | Source grep found AzerothCore-style data/catalog references but no verified local auth/world login path from contained probes. | Needs explicit local server connection attempt or code-level network path proof. Do not claim playable client connectivity. |
| Custom catalog ingestion | GO-WITH-RISKS | Source contains many Wowee Open catalog formats and tests for open formats/DBC JSON/WOM; asset_extract exposes emit-json-dbc/emit-wom/emit-wob/emit-terrain. | Need minimal generated catalog loaded by WoWee/editor, not only source existence. |
| Clean-data/distribution viability | GO-WITH-RISKS | Evidence supports open formats and extraction/conversion tooling; no proprietary data mounted in probes. | Must avoid shipping extracted Blizzard/proprietary assets; viable route requires original/clean assets only plus generated catalogs/SQL. |

## Sentinel-ready recommendation
P1 should not be promoted as a broad “WoWee viable” pass. Recommended P1 outcome: proceed to P2/P3 only under claim-specific gates: use WoWee open-format/catalog tooling as a candidate bridge, but treat AzerothCore live connectivity as unproven and keep a fallback path for clean asset preview/runtime.
