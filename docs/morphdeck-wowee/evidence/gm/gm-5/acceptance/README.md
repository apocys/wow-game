# GM-5 Runtime Acceptance Run — 2026-07-22

Live client run: WoWee (`--auto-login`, `WOWEE_AUTO_DECK=1`) as WOWEEPROBE / Morphhero
against ac-worldserver. Nest states staged server-side, then reverted; wilt marker
placed via `gm_actuate.py` (action 73) and reverted live (audit row 74).

| AC | Evidence | Result |
|----|----------|--------|
| AC1 dead → tombstone | `ac1-deck-panel.png` — fam_fox dead: card #2 Faylix shows RIP overlay | PASS |
| AC1 fading → grey+wilt | `ac1b-fading-wolf.png` — fam_wolf fading: #13 Moontail greyed w/ `~` wilt glyph (visible in zoom crop; subtle at 1280×720) | PASS |
| AC2 feed separation | `ac2-chat-clean.png` — chat log clean, zero `MDC\|` lines rendered | PASS |
| AC3 in-world marker | `ac3b-marker-close.png` — "Fading Nest" nameplate at fam_bat anchor (-8947,-107), spawn 9000300 | PASS |
| AC4 restoration lifts | `ac4-restored.png` — nests set healthy, next sync: RIP overlay gone, no special-case code | PASS |
| AC5 whisper cadence | SQL: 18 whispers in last 7 days (2026-07-21 → 2026-07-22); window still accruing — recheck after 7 full live days | PARTIAL (on track) |

Cleanup verified: 0 non-healthy nests, spawn 9000300 deleted (reverted live, audit row 74),
audit trail symmetric. `client-run.log` = client session log for the AC1 run.
