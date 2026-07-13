# MorphDeck Laptop Test Guide

This guide is for a short, operator-approved test window from a laptop while the AzerothCore stack runs on `sycopa-us`.

## What this test can prove

- A legally obtained **World of Warcraft 3.3.5a build 12340** client can authenticate to AzerothCore.
- The client can enter the realm/world through an SSH tunnel.
- The server-side MorphDeck module loads and exposes `.morphdeck status` / `.morphdeck grant purrli`.
- The generated clean Purrli DB candidate (`entry 910001`) exists near Northshire at `-8949.95, -132.493, 83.5312` using a verified existing client display (`5555`).

It does **not** prove a distributable clean WoW/WoWee client. Do not download or redistribute proprietary client data through this repository.

## Current verified server facts

- SSH host/public IP: `178.156.151.61`; SSH port `22` is listening.
- Realm build: `12340` (WotLK 3.3.5a).
- Realm DB address is deliberately `127.0.0.1`, suitable for private SSH forwarding.
- Auth/world ports: `3724` and `8085`.
- `ac-worldserver` is intentionally stopped between tests to protect RAM.
- `ac-authserver` and `ac-database` may stay running.
- At guide creation, no test account existed. Create one during the approved server window; do not commit credentials.

## Before the test

You need:

1. A laptop with an SSH client.
2. Your existing SSH username/key for `178.156.151.61`.
3. A legally usable WoW 3.3.5a build 12340 client. The server does not provide this.
4. A chosen temporary test username/password. Send or enter it privately; never add it to Git or screenshots.
5. Explicit approval to start the RAM-heavy worldserver for the test window.

Recommended test duration: 15–30 minutes. Stop the worldserver immediately afterward.

## Part A — Server preparation

Run these commands over SSH on the server.

### 1. Connect and inspect without starting the worldserver

```bash
ssh apocyz_runner@178.156.151.61
cd /home/apocyz_runner/wow-game
scripts/morphdeck-wowee/test-server-status.sh
```

Expected before the test:

- `ac-worldserver status=exited running=false`
- `ac-authserver` and `ac-database` running
- realm `AzerothCore`, address `127.0.0.1`, port `8085`, build `12340`

### 2. Start the bounded test runtime

```bash
cd /home/apocyz_runner/wow-game
MORPHDECK_ALLOW_WORLD_START=YES scripts/morphdeck-wowee/test-server-start.sh
```

The helper refuses to start if:

- explicit approval is missing;
- available RAM is below 4 GiB;
- world readiness is not reached within 90 seconds;
- ports `3724` or `8085` are not listening.

On failed readiness it stops the worldserver automatically.

### 3. Create the temporary account if none exists

Attach to the live worldserver console:

```bash
cd /home/apocyz_runner/wow-game
docker attach ac-worldserver
```

At the `AC>` prompt:

```text
account create TESTUSERNAME STRONGTEMPORARYPASSWORD
```

For a GM test account, create it first and then grant GM level in a separate command:

```text
account create TESTUSERNAME STRONGTEMPORARYPASSWORD
account set gmlevel TESTUSERNAME 3 -1
```

In this checkout, `account create` parses a third argument as **email**, not GM level. The older combined example `account create USER PASS 3 -1` is misleading here and must not be used. Usernames are limited to 17 characters and passwords to 16 characters.

**Detach without stopping the server:** press `Ctrl-P`, then `Ctrl-Q`. Do **not** press `Ctrl-C`.

Recheck:

```bash
scripts/morphdeck-wowee/test-server-status.sh
```

## Part B — Keep the private SSH tunnel open

Use a second laptop terminal and leave it open during the entire game session.

### Windows 10/11 PowerShell

```powershell
ssh -N -T -o ExitOnForwardFailure=yes `
  -o ServerAliveInterval=30 -o ServerAliveCountMax=3 `
  -L 127.0.0.1:3724:127.0.0.1:3724 `
  -L 127.0.0.1:8085:127.0.0.1:8085 `
  apocyz_runner@178.156.151.61
```

Single-line equivalent:

```powershell
ssh -N -T -o ExitOnForwardFailure=yes -o ServerAliveInterval=30 -o ServerAliveCountMax=3 -L 127.0.0.1:3724:127.0.0.1:3724 -L 127.0.0.1:8085:127.0.0.1:8085 apocyz_runner@178.156.151.61
```

### macOS/Linux Terminal

```bash
ssh -N -T -o ExitOnForwardFailure=yes \
  -o ServerAliveInterval=30 -o ServerAliveCountMax=3 \
  -L 127.0.0.1:3724:127.0.0.1:3724 \
  -L 127.0.0.1:8085:127.0.0.1:8085 \
  apocyz_runner@178.156.151.61
```

If your SSH username/alias differs, replace only the final SSH target. Do not expose ports `3724`/`8085` publicly as a shortcut.

### Verify the tunnel from the laptop

Windows PowerShell:

```powershell
Test-NetConnection 127.0.0.1 -Port 3724
Test-NetConnection 127.0.0.1 -Port 8085
```

macOS/Linux:

```bash
nc -vz 127.0.0.1 3724
nc -vz 127.0.0.1 8085
```

Both must succeed before launching the client.

## Part C — Configure the 3.3.5a client

1. Back up the client's existing realm configuration.
2. Locate `Data/<locale>/realmlist.wtf`, where `<locale>` is commonly `enUS`, `enGB`, `frFR`, or `deDE`.
3. Set:

```text
set realmlist 127.0.0.1
```

4. Launch the 3.3.5a executable directly. Avoid a modern launcher that may overwrite or upgrade the client.
5. Log in with the temporary account.
6. Select the `AzerothCore` realm if a realm-selection screen appears.

Because the realm advertises `127.0.0.1:8085`, both auth and world traffic stay inside the SSH tunnel.

## Part D — In-game validation

### Minimum connection proof

Record each stage separately:

1. Login accepted.
2. Realm list displayed.
3. Character creation/list displayed.
4. Character enters world.

A failure at one stage does not prove the later stages.

### MorphDeck module proof

After entering the world, run:

```text
.morphdeck status
```

Expected first-login shape:

```text
MorphDeck: Deck 0/12, fragments 0, Wind Curl energy 100, Purrli missing.
```

Then either:

```text
.morphdeck grant purrli
.morphdeck status
```

Expected:

```text
MorphDeck: Purrli granted. Deck 1/12. Wind Curl fragment unlocked.
MorphDeck: Deck 1/12, fragments 1, Wind Curl energy 100, Purrli owned.
```

Or test the generated DB candidate by moving a GM character to the Northshire coordinates:

```text
.go xyz -8949.95 -132.493 83.5312 0
```

Look for `Purrli — MorphDeck Clean Sample` (`entry 910001`). This generated candidate uses display `5555` and scale `0.7`. The laptop guide was initially written while the module still referenced the older `900001` entry; the continuation work unifies this to `910001`. Until that commit is verified in the running image, use `.morphdeck grant purrli` as the reliable module-state test rather than relying on the kill hook.

## Part E — Capture evidence

Capture timestamps and outcomes, not credentials:

- client build/version screen showing `3.3.5a (12340)`;
- successful tunnel checks for `3724` and `8085`;
- login/realm/character/world stage reached;
- `.morphdeck status` before and after grant;
- Purrli screenshot if entry `910001` renders;
- any client error text;
- server log tail without passwords.

Server log command:

```bash
cd /home/apocyz_runner/wow-game
timeout 10s docker logs --tail 250 ac-authserver > /tmp/morphdeck-auth-test.log 2>&1
timeout 10s docker logs --tail 350 ac-worldserver > /tmp/morphdeck-world-test.log 2>&1
```

Review/redact account names or IPs before sharing publicly.

## Part F — Mandatory shutdown

Immediately after testing:

```bash
cd /home/apocyz_runner/wow-game
scripts/morphdeck-wowee/test-server-stop.sh
```

Expected:

- `ac-worldserver status=exited running=false`
- no `worldserver` process;
- authserver/database remain running;
- RAM is released.

Close the SSH tunnel terminal with `Ctrl-C` only after the game client is closed.

## Troubleshooting decision tree

### Tunnel fails on both ports

- Confirm ordinary SSH access works.
- Confirm the tunnel command is still running.
- Check for local port conflicts:
  - Windows: `Get-NetTCPConnection -LocalPort 3724,8085 -ErrorAction SilentlyContinue`
  - macOS/Linux: `lsof -nP -iTCP:3724 -iTCP:8085`

### Port 3724 works; 8085 fails

Worldserver is stopped, booting, or failed readiness. On the server:

```bash
scripts/morphdeck-wowee/test-server-status.sh
```

Do not repeatedly restart it. Capture the readiness/log failure and stop it.

### Login rejected

- Verify the temporary account exists using the status helper's account count.
- Recreate the account at the worldserver console if needed.
- Confirm the client is build `12340`.
- Do not paste credentials into chat/logs.

### Realm list appears but world connection fails

- Confirm the `8085` tunnel succeeds.
- Confirm DB realm remains `127.0.0.1:8085`.
- Confirm worldserver is ready, not merely running.
- Capture both client error and server log tail.

### Client immediately patches or changes files

Close it. Launch the 3.3.5a executable directly, not a modern launcher, and restore the backed-up `realmlist.wtf`.

### Purrli is invisible or looks wrong

That is a client-display/content issue, not proof the DB row is missing. First run `.morphdeck status` and verify the DB candidate separately. Display `5555` was proven present in the server DB, but visual rendering is still a laptop acceptance test.

## Pass/fail matrix

| Gate | PASS | FAIL/BLOCKED |
|---|---|---|
| Private transport | Both forwarded ports reachable | Either tunnel port unavailable |
| Authentication | Login accepted | Auth rejection/timeout |
| Realm handoff | Realm shown and world port reached | Realm missing or 8085 failure |
| World entry | Character enters world | Disconnect/loading failure |
| Module | `.morphdeck status` returns state | Command missing/error |
| State mutation | Grant changes Deck 0/12 to 1/12 | No DB/state change |
| Purrli candidate | Entry 910001 appears/renders | Missing or client display failure |
| Resource cleanup | Worldserver stopped after test | Process remains alive |

Report partial success precisely. Only successful character world entry proves end-to-end AzerothCore client connectivity; only visible entry `910001` proves this generated Purrli candidate renders in that client.
