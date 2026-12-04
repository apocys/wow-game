--[[ Stormbreak Arena HUD ------------------------------------------------------

Persistent, non-chat heads-up display for the server-authoritative Stormbreak
Arena mode. It is a pure OBSERVER: it never decides an outcome, it only renders
the `SBREC|v=1|...` records the server already emits over the system channel
(SMSG_MESSAGECHAT -> CHAT_MSG_SYSTEM) plus the human-facing area-trigger cues
(SMSG_AREA_TRIGGER_MESSAGE -> UI_INFO_MESSAGE). Both channels already exist and
are consumed by the WoWee client; this widget adds no new protocol.

Design split:
  * The PARSE/STATE half (ParseFields / ApplyRecord / ApplyInfo / NewState) is
    pure Lua: no frame, no clock, `now` is passed in. It is exercised by
    Data/interface/framexml/tests/test_stormbreakhud.lua under a stock Lua 5.1
    interpreter, so the wire contract is regression-tested off the client.
  * The RENDER half reads the module state table and drives the frame widgets.
    It runs only in-game.

Version safety (deliverable #2): every record carries `v=`. A record whose
version differs from STORMBREAK_HUD_PROTO flips a sticky mismatch flag, the HUD
paints a visible red "incompatible" banner, and gameplay fields stop updating.
Because the whole HUD lives on one isolated UIParent child frame, a mismatch
can never affect any non-Stormbreak client flow. ---------------------------- ]]

-- The wire version this client understands. Bump only in lockstep with the
-- server's Stormbreak::Protocol::ProtocolVersion.
STORMBREAK_HUD_PROTO = 1;

-- The four Stormbreak ability families, in fixed display order. Tags match the
-- server's AbilityTag() lowercase machine tags (galearc/ember/dew/root).
STORMBREAK_HUD_FAMILIES = { "galearc", "ember", "dew", "root" };

-- Human labels + a short glyph for each family tile.
STORMBREAK_HUD_LABEL = {
	galearc = "Gale Arc",
	ember   = "Ember Bloom",
	dew     = "Dewguard",
	root    = "Rootsnare",
};
STORMBREAK_HUD_GLYPH = { galearc = "G", ember = "E", dew = "D", root = "R" };

-- Family tile tint (r,g,b), chosen for high contrast against the dark backdrop.
STORMBREAK_HUD_COLOR = {
	galearc = { 0.35, 0.92, 0.72 },
	ember   = { 1.00, 0.47, 0.16 },
	dew     = { 0.36, 0.62, 1.00 },
	root    = { 0.62, 0.83, 0.30 },
};

-- Client-side MIRROR of the server per-family cooldowns (AbilitySpec::CooldownMs),
-- in seconds. Presentation only: it drives the cooldown swipe/countdown, never a
-- gate (the server remains the sole authority on whether a cast is allowed). Keep
-- these in step with the server constants; a drift only mis-times the visual.
STORMBREAK_HUD_COOLDOWN = { galearc = 5, ember = 7, dew = 10, root = 8 };

-- How long the transient "OUTSIDE THE STORM" warning stays lit after a burn tick.
local OUTSIDE_WARN_SECONDS = 2.5;

-- ---------------------------------------------------------------------------
-- Pure state
-- ---------------------------------------------------------------------------

function StormbreakHUD_NewState()
	local state = {
		proto = nil,             -- last wire version seen
		versionMismatch = false, -- sticky: a record disagreed with STORMBREAK_HUD_PROTO
		active = false,          -- a match is live (FIGHT .. result)
		result = nil,            -- "VICTORY" / "DEFEAT" / "FORFEIT"
		hp = 100, maxHp = 100,   -- Stormbreak effective HP (documented 100/100 start)
		level = 1,
		stormglass = 0,
		shield = 0,              -- Dewguard absorb remaining
		remaining = nil,         -- contestants still standing (nil = unknown)
		storm = "idle",          -- "idle" / "holding" / "closing"
		radius = nil,
		outsideUntil = 0,        -- GetTime() until which the outside warning shows
		countdown = nil,         -- last pre-match countdown number
		slots = {},
	};
	local i;
	for i = 1, 4 do
		local fam = STORMBREAK_HUD_FAMILIES[i];
		state.slots[fam] = { equipped = false, rank = 0, cdStart = 0, cdDur = 0 };
	end
	return state;
end

-- Split "SBREC|k=v|k=v|flag" into a field table. Robust to any prefix the client
-- may prepend: it locates the "SBREC|" marker rather than assuming position 1.
-- A bare token (no '=') is stored as a boolean flag. Returns nil for non-records.
function StormbreakHUD_ParseFields(line)
	if not line then
		return nil;
	end
	local start = strfind(line, "SBREC|", 1, true);
	if not start then
		return nil;
	end
	line = strsub(line, start);
	local fields = {};
	local pos = 1;
	local len = strlen(line);
	while pos <= len do
		local bar = strfind(line, "|", pos, true);
		local token;
		if bar then
			token = strsub(line, pos, bar - 1);
			pos = bar + 1;
		else
			token = strsub(line, pos, len);
			pos = len + 1;
		end
		if token ~= "" and token ~= "SBREC" then
			local eq = strfind(token, "=", 1, true);
			if eq then
				fields[strsub(token, 1, eq - 1)] = strsub(token, eq + 1);
			else
				fields[token] = true;
			end
		end
	end
	return fields;
end

-- Begin a family cooldown swipe (player casts only; bot casts never touch it).
local function StormbreakHUD_StartCooldown(state, fam, now)
	local slot = state.slots[fam];
	if slot then
		slot.cdStart = now;
		slot.cdDur = STORMBREAK_HUD_COOLDOWN[fam] or 0;
	end
end

-- Reset all per-match progression to the documented match-start baseline. Called
-- on FIGHT so a replay never shows stale HP / shield / ranks.
local function StormbreakHUD_ResetMatch(state)
	state.result = nil;
	state.hp = 100;
	state.maxHp = 100;
	state.level = 1;
	state.stormglass = 0;
	state.shield = 0;
	state.remaining = nil;
	state.storm = "holding";
	local i;
	for i = 1, 4 do
		local slot = state.slots[STORMBREAK_HUD_FAMILIES[i]];
		slot.equipped = false;
		slot.rank = 0;
		slot.cdStart = 0;
		slot.cdDur = 0;
	end
end

-- Parse "tag:rank" (LOADOUT slot value) into family, rank.
local function StormbreakHUD_SplitSlot(value)
	if not value then
		return nil, 0;
	end
	local colon = strfind(value, ":", 1, true);
	if not colon then
		return value, 0;
	end
	return strsub(value, 1, colon - 1), tonumber(strsub(value, colon + 1)) or 0;
end

-- Apply one SBREC record to `state`. `now` is the current time in seconds
-- (GetTime() in game, a fixed value in tests). Returns the parsed field table,
-- or nil if `line` was not an SBREC record.
function StormbreakHUD_ApplyRecord(state, line, now)
	local f = StormbreakHUD_ParseFields(line);
	if not f or not f.phase then
		return nil;
	end

	-- Version gate: a disagreeing record is refused (no gameplay fields change)
	-- and latches the visible mismatch banner. A matching record clears it.
	local wire = tonumber(f.v);
	if wire then
		state.proto = wire;
		if wire ~= STORMBREAK_HUD_PROTO then
			state.versionMismatch = true;
			return f;
		end
		state.versionMismatch = false;
	end

	local phase = f.phase;
	local fromBot = (f.owner == "bot");

	if phase == "HELLO" then
		state.active = true;
		state.result = nil;
	elseif phase == "FIGHT" then
		state.active = true;
		StormbreakHUD_ResetMatch(state);
		state.radius = tonumber(f.radius);
	elseif phase == "LOADOUT" then
		local i;
		for i = 1, 4 do
			local slot = state.slots[STORMBREAK_HUD_FAMILIES[i]];
			slot.equipped = false;
			slot.rank = 0;
		end
		local fam0, rank0 = StormbreakHUD_SplitSlot(f.slot0);
		local fam1, rank1 = StormbreakHUD_SplitSlot(f.slot1);
		if fam0 and state.slots[fam0] then
			state.slots[fam0].equipped = true;
			state.slots[fam0].rank = rank0;
		end
		if fam1 and state.slots[fam1] then
			state.slots[fam1].equipped = true;
			state.slots[fam1].rank = rank1;
		end
	elseif phase == "LEVELUP" then
		state.level = tonumber(f.level) or state.level;
		state.hp = tonumber(f.hp) or state.hp;
		state.maxHp = tonumber(f.maxhp) or state.maxHp;
		state.stormglass = tonumber(f.sg) or state.stormglass;
	elseif phase == "KILL" or phase == "CACHE" then
		-- `sg` is per-contestant: a bot kill (owner=bot) reports the RIVAL's
		-- Stormglass ("the player's mirror ... untouched" server-side), so it must
		-- not clobber the player's total. `remaining` is the shared contestants-left
		-- count (identical on both emitters), so either owner may refresh it.
		if f.sg and not fromBot then state.stormglass = tonumber(f.sg) or state.stormglass; end
		if f.remaining then state.remaining = tonumber(f.remaining); end
	elseif phase == "MOTE" then
		if f.target == "player" then
			state.hp = tonumber(f.real_hp) or state.hp;
			state.maxHp = tonumber(f.real_maxhp) or state.maxHp;
		end
	elseif phase == "EMBER" then
		if not fromBot then StormbreakHUD_StartCooldown(state, "ember", now); end
	elseif phase == "DEW" then
		if not fromBot then
			state.shield = tonumber(f.shield) or state.shield;
			StormbreakHUD_StartCooldown(state, "dew", now);
		end
	elseif phase == "DEWEND" then
		if not fromBot then state.shield = tonumber(f.shield_left) or 0; end
	elseif phase == "ROOT" then
		if not fromBot then StormbreakHUD_StartCooldown(state, "root", now); end
	elseif phase == "ABSORB" then
		-- Player's Dewguard soaked a hit; shield_left is authoritative.
		state.shield = tonumber(f.shield_left) or state.shield;
	elseif phase == "SHRINK" then
		state.storm = "closing";
		state.radius = tonumber(f.radius);
	elseif phase == "VICTORY" or phase == "DEFEAT" then
		state.result = phase;
	elseif phase == "FORFEIT" then
		state.result = "FORFEIT";
		state.active = false;
	end
	-- RANKUP / BURN / ROOTEND carry nothing the HUD needs directly (LOADOUT
	-- follows RANKUP with fresh ranks; BURN/ROOTEND are rival-side effects).

	return f;
end

-- Apply a human-facing area-trigger cue (UI_INFO_MESSAGE). This channel is the
-- ONLY place a *player* Gale Arc cast is observable (Gale Arc predates the SBREC
-- cast records), so it drives that one cooldown swipe; it also lights the
-- transient outside-the-storm warning and the pre-match countdown. Everything
-- here is best-effort polish — the core HUD works from SBREC alone even if this
-- channel is unavailable. Returns true if the message was recognised.
function StormbreakHUD_ApplyInfo(state, message, now)
	if not message then
		return false;
	end
	if strfind(message, "Gale Arc R", 1, true) == 1 then
		StormbreakHUD_StartCooldown(state, "galearc", now);
		return true;
	end
	if strfind(message, "The storm burns", 1, true) == 1 then
		state.outsideUntil = now + OUTSIDE_WARN_SECONDS;
		return true;
	end
	if strfind(message, "FIGHT!", 1, true) == 1 then
		state.countdown = 0;
		return true;
	end
	-- "Stormbreak — 3/2/1": show the pre-match countdown number.
	local marker = strfind(message, "Stormbreak", 1, true);
	if marker == 1 then
		local tail = strsub(message, strlen(message));
		local n = tonumber(tail);
		if n then
			state.countdown = n;
			state.active = true;
			return true;
		end
	end
	return false;
end

-- Seconds of cooldown left on a family (0 = ready), given the current time.
function StormbreakHUD_CooldownLeft(state, fam, now)
	local slot = state.slots[fam];
	if not slot or slot.cdDur <= 0 then
		return 0;
	end
	local left = slot.cdStart + slot.cdDur - now;
	if left < 0 then
		return 0;
	end
	return left;
end

-- ---------------------------------------------------------------------------
-- Client rendering (in-game only; not exercised by the pure test harness)
-- ---------------------------------------------------------------------------

StormbreakHUD = { state = nil, elapsed = 0 };

function StormbreakHUD_OnLoad()
	StormbreakHUD.state = StormbreakHUD_NewState();
	-- Paint the static per-tile glyph labels once.
	local i;
	for i = 1, 4 do
		local fam = STORMBREAK_HUD_FAMILIES[i];
		getglobal("StormbreakHUDTile"..i.."Glyph"):SetText(STORMBREAK_HUD_GLYPH[fam]);
	end
	this:RegisterEvent("CHAT_MSG_SYSTEM");
	this:RegisterEvent("UI_INFO_MESSAGE");
	this:RegisterEvent("PLAYER_ENTERING_WORLD");
	this:Hide();
end

function StormbreakHUD_OnEvent()
	local now = GetTime();
	if event == "CHAT_MSG_SYSTEM" then
		StormbreakHUD_ApplyRecord(StormbreakHUD.state, arg1, now);
	elseif event == "UI_INFO_MESSAGE" then
		StormbreakHUD_ApplyInfo(StormbreakHUD.state, arg1, now);
	end
	StormbreakHUD_Render();
end

function StormbreakHUD_OnUpdate(elapsed)
	StormbreakHUD.elapsed = StormbreakHUD.elapsed + elapsed;
	if StormbreakHUD.elapsed < 0.1 then
		return;
	end
	StormbreakHUD.elapsed = 0;
	StormbreakHUD_Render();
end

-- Should the HUD be on screen at all?
local function StormbreakHUD_ShouldShow(state)
	return state.versionMismatch or state.active or (state.result ~= nil);
end

function StormbreakHUD_Render()
	local state = StormbreakHUD.state;
	if not state then
		return;
	end
	if not StormbreakHUD_ShouldShow(state) then
		StormbreakHUDFrame:Hide();
		return;
	end
	StormbreakHUDFrame:Show();

	-- Version mismatch: paint a single red banner and blank the rest.
	if state.versionMismatch then
		StormbreakHUDError:Show();
		StormbreakHUDErrorText:SetText("Stormbreak HUD incompatible\nserver v"
			..(state.proto or "?").." / client v"..STORMBREAK_HUD_PROTO);
		StormbreakHUDBody:Hide();
		return;
	end
	StormbreakHUDError:Hide();
	StormbreakHUDBody:Show();

	local now = GetTime();

	-- Ability tiles.
	local i;
	for i = 1, 4 do
		local fam = STORMBREAK_HUD_FAMILIES[i];
		local slot = state.slots[fam];
		local tile = getglobal("StormbreakHUDTile"..i);
		local swatch = getglobal("StormbreakHUDTile"..i.."Swatch");
		local cd = getglobal("StormbreakHUDTile"..i.."Cooldown");
		local cdText = getglobal("StormbreakHUDTile"..i.."CooldownText");
		local color = STORMBREAK_HUD_COLOR[fam];
		if slot.equipped then
			swatch:SetVertexColor(color[1], color[2], color[3], 1.0);
		else
			swatch:SetVertexColor(color[1] * 0.4, color[2] * 0.4, color[3] * 0.4, 0.45);
		end

		-- Rank pips (3), filled up to rank.
		local p;
		for p = 1, 3 do
			local pip = getglobal("StormbreakHUDTile"..i.."Pip"..p);
			if slot.equipped and slot.rank >= p then
				pip:SetVertexColor(1.0, 0.92, 0.4, 1.0);
			else
				pip:SetVertexColor(0.25, 0.25, 0.25, 0.8);
			end
		end

		-- Cooldown swipe (a top-anchored dark overlay whose height tracks the
		-- fraction remaining) plus a legible whole-second countdown.
		local left = StormbreakHUD_CooldownLeft(state, fam, now);
		if slot.equipped and left > 0 and slot.cdDur > 0 then
			local frac = left / slot.cdDur;
			if frac > 1 then frac = 1; end
			cd:SetHeight(34 * frac);
			cd:Show();
			cdText:SetText(format("%d", ceil(left)));
			cdText:Show();
		else
			cd:Hide();
			cdText:Hide();
		end
	end

	-- HP bar (with shield overlay) — the "stamina" pool.
	local maxHp = state.maxHp;
	if maxHp <= 0 then maxHp = 1; end
	local hpFrac = state.hp / maxHp;
	if hpFrac < 0 then hpFrac = 0; elseif hpFrac > 1 then hpFrac = 1; end
	StormbreakHUDHealthFill:SetWidth(1 + 158 * hpFrac);
	local shieldFrac = state.shield / maxHp;
	if shieldFrac > 1 then shieldFrac = 1; end
	if state.shield > 0 then
		StormbreakHUDHealthShield:SetWidth(1 + 158 * shieldFrac);
		StormbreakHUDHealthShield:Show();
		StormbreakHUDHealthText:SetText(format("HP %d/%d  +%d", state.hp, state.maxHp, state.shield));
	else
		StormbreakHUDHealthShield:Hide();
		StormbreakHUDHealthText:SetText(format("HP %d/%d", state.hp, state.maxHp));
	end

	-- Level + Stormglass line.
	StormbreakHUDStatsText:SetText(format("Lv %d    Stormglass %d", state.level, state.stormglass));

	-- Storm / contestants / result status line, colour + text redundant.
	local status, r, g, b;
	if state.result == "VICTORY" then
		status = "VICTORY"; r, g, b = 0.4, 1.0, 0.4;
	elseif state.result == "DEFEAT" then
		status = "DEFEAT"; r, g, b = 1.0, 0.35, 0.35;
	elseif state.result == "FORFEIT" then
		status = "FORFEIT"; r, g, b = 1.0, 0.6, 0.3;
	elseif now < state.outsideUntil then
		status = "OUTSIDE THE STORM - RETURN!"; r, g, b = 1.0, 0.3, 0.3;
	elseif state.storm == "closing" then
		status = "Storm closing"; r, g, b = 1.0, 0.65, 0.2;
	elseif state.active then
		status = "Storm holding"; r, g, b = 0.6, 0.85, 1.0;
	else
		status = ""; r, g, b = 1, 1, 1;
	end
	if state.remaining and state.result == nil then
		status = status.."    Rivals "..state.remaining;
	end
	StormbreakHUDStatusText:SetText(status);
	StormbreakHUDStatusText:SetTextColor(r, g, b);
end
