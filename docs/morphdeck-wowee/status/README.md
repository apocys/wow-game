# MorphDeck Status Watchdog

Operationalizes the 30-minute silence rule for active MorphDeck WoWee work.

- Script: `scripts/morphdeck-status-watchdog.sh`
- State: `docs/morphdeck-wowee/status/last_status_utc.txt`
- Log: `docs/morphdeck-wowee/status/watchdog.log`
- Fallback outbox artifact: `docs/morphdeck-wowee/status/pending_status.md`

Expected scheduler entry while mission is active:

```cron
*/5 * * * * /home/apocyz_runner/wow-game/scripts/morphdeck-status-watchdog.sh
```
