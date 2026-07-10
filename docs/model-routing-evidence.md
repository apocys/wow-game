# GPT-5.6 Routing Evidence — OpenClaw / Jarvis / WatchTower

Date: 2026-07-10 UTC

## Result

`gpt-5.6-sol` and `gpt-5.6-terra` are available through the local CLIProxyAPI endpoint and are now exposed in OpenClaw and Jarvis config.

`gpt-5.6-luna` appeared in model listing but failed live completion checks (`503` on `:8316`, `404` on `:18802`), so it was removed from advertised config to avoid a broken selectable route.

## Live API checks

Endpoint checks against local proxy:

- `http://127.0.0.1:8316/v1/models` listed:
  - `gpt-5.6-sol`
  - `gpt-5.6-terra`
  - `gpt-5.6-luna`
- `http://127.0.0.1:8316/v1/chat/completions`:
  - `gpt-5.6-sol` → OK: `OK-gpt-5.6-sol`
  - `gpt-5.6-terra` → OK: `OK-gpt-5.6-terra`
  - `gpt-5.6-luna` → failed, removed from config

## OpenClaw config changes

Updated both active config paths:

- `/home/apocyz_runner/.openclaw/openclaw.json`
- `/home/apocyz_runner/clawd/config/openclaw.json`

Added configured models:

- `openai/gpt-5.6-sol` alias `gpt56sol`
- `openai/gpt-5.6-terra` alias `gpt56terra`

Verification after config edit:

```text
openai/gpt-5.6-sol    configured,alias:gpt56sol
openai/gpt-5.6-terra  configured,alias:gpt56terra
```

JSON validation passed for both config files.

## Jarvis config changes

Updated:

- `/home/apocyz_runner/.hermes/profiles/jarvis/config.yaml`

Added to Jarvis model list:

- `gpt-5.6-sol`
- `gpt-5.6-terra`

Added fallback route:

- `gpt-56-sol-fallback` via `custom:cliproxyapi`, model `gpt-5.6-sol`, base URL `http://127.0.0.1:8316/v1`

Set Jarvis `custom_providers.cliproxyapi.model` to `gpt-5.6-sol`.

YAML validation passed.

## WatchTower

WatchTower is represented as a fleet/agent entity, not a local OpenClaw profile with an editable model config on this host:

- `/home/apocyz_runner/jarvis-state/state/entities/agent/watchtower.json`
- status verified around `2026-07-10T06:44:01.733Z`

Because WatchTower appears to consume fleet/Jarvis/OpenClaw routing rather than a local profile file here, the safe action taken was:

1. expose GPT-5.6 in the shared OpenClaw config,
2. expose GPT-5.6 in Jarvis's Hermes profile,
3. document that WatchTower should inherit/target `gpt-5.6-sol` through fleet/Jarvis routing once its runtime is reachable.

If WatchTower has its own remote profile, next step is to sync equivalent entries there:

```yaml
- gpt-5.6-sol
- gpt-5.6-terra
```

and prefer `gpt-5.6-sol` as first GPT-5.6 route.
