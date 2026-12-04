# Phase 0 procedures and release boundary

Evidence date: 2026-07-17  
Server revision: `62115d0594d4224df98f2a1fcde266dad903f1e4` (`apomac/stormbreak-arena`)  
Client revision: `9ffd254d36b69576c6a584ded597ffcb6f313544` (`master`, 31 commits ahead of `origin/master` at inventory time)

## Safety and ownership

1. Never read, print, copy or package `~/.wowee/login.cfg`, environment secret values, database passwords, auth hashes or account credentials.
2. Preserve every modified/untracked path listed in `repository-inventory.txt` until ownership is explicitly classified.
3. Create clean release and campaign worktrees from committed revisions; do not use the dirty client checkout as a release source.
4. Release work may package only committed, reviewed client code plus explicitly licensed assets. Campaign work belongs on a separate branch/worktree and must not absorb unrelated local changes.

Suggested separation after ownership is resolved:

```bash
# Run from each repository; choose new sibling directories that do not exist.
git worktree add ../wow-game-morphdeck-p0 <server-release-branch-or-commit>
git worktree add ../WoWee-release-p0 <client-release-branch-or-commit>
```

Do not run these commands over an existing directory, and do not delete or clean the current worktrees.

## Server/database startup — Docker on macOS

Prerequisites: Docker Desktop running; WotLK client data volume available; module config copied from its `.dist` template without embedding secrets in Git.

```bash
cd /Users/apocys/.openclaw/workspace/tmp/wow-game
mkdir -p env/dist/etc
cp -n modules/mod-morphdeck/conf/morphdeck.conf.dist env/dist/etc/morphdeck.conf

# Supply secrets via a local ignored environment/override file; never echo them into evidence.
docker compose up -d --build ac-database ac-db-import ac-client-data-init ac-authserver ac-worldserver
docker compose ps
docker compose logs --tail=200 ac-db-import ac-authserver ac-worldserver
```

Expected dependency order is database healthy → DB import complete → client-data initialization complete → auth/world servers. Default exposed ports are MySQL `3306`, auth `3724`, world `8085`, and SOAP `7878` unless overridden locally.

The compose file may contain development fallback defaults. A release/repro run must use locally supplied non-default secrets and must not record their values.

## Native WoWee arm64 build

Use a clean worktree with recursive submodules. Build output from the current dirty client tree is not Phase 0 release evidence.

```bash
brew install cmake pkg-config sdl2 glm openssl@3 zlib ffmpeg unicorn \
  stormlib vulkan-loader vulkan-headers shaderc

cd /path/to/clean/WoWee-release-p0
git submodule update --init --recursive
BREW="$(brew --prefix)"
export PKG_CONFIG_PATH="$BREW/lib/pkgconfig:$(brew --prefix ffmpeg)/lib/pkgconfig:$(brew --prefix openssl@3)/lib/pkgconfig:$(brew --prefix vulkan-loader)/lib/pkgconfig:$(brew --prefix shaderc)/lib/pkgconfig"
cmake -S . -B build-p0 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$BREW" \
  -DOPENSSL_ROOT_DIR="$(brew --prefix openssl@3)"
cmake --build build-p0 --target wowee wowee_editor world_entry_probe \
  -j"$(sysctl -n hw.logicalcpu)"
file build-p0/bin/wowee build-p0/bin/wowee_editor build-p0/bin/world_entry_probe
```

Capture configure/build logs and `file` output. A fresh build PASS requires exit 0 and Mach-O arm64 binaries at the pinned client revision.

## AzerothCore/module build and tests

Use a clean server worktree. Docker is the recommended macOS build route. For a native build, follow `docs/morphdeck/macos-launch.md` and build the test target explicitly.

```bash
cd /path/to/clean/wow-game-morphdeck-p0
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DTOOLS=0 -DSCRIPTS=static -DMODULES=static -DWITH_WARNINGS=0
cmake --build build --target worldserver authserver unit_tests \
  -j"$(sysctl -n hw.logicalcpu)"
test -x build/src/test/unit_tests
```

`stormbreak_acceptance.py` does **not** build tests. It must fail rather than claim acceptance when `build/src/test/unit_tests` is absent.

## Acceptance ordering

Assertions read committed HEAD blobs and verified implementation files must be clean. Preserve this order:

1. implement and review;
2. build/tests/lint;
3. commit implementation;
4. confirm implementation paths are clean and record HEAD;
5. run acceptance against that HEAD and the prebuilt `unit_tests` binary;
6. commit the generated evidence log separately.

Do not edit implementation between steps 3 and 5. Existing C25 details are in `docs/morphdeck-wowee/evidence/stormbreak-phase-f/c25-release/README.md`.

If AzerothCore SQL codestyle still expects a missing remote-tracking branch, create only the documented local remote-reference shim after inspecting the script's expected ref. Record the exact ref and source commit; never fetch/execute untrusted code or alter SQL merely to silence the check. Until that ref is proven, report SQL codestyle as BLOCKED and perform a documented manual convention review.

## Runtime verification

One-client Phase 0 proof must traverse auth → realm list → encrypted world auth → character enumeration → player login → `SMSG_LOGIN_VERIFY_WORLD`, then show a real framebuffer with the player spawned. Credentials are passed interactively or through a local ignored secret mechanism and are redacted from commands/logs.

Two-client proof requires two accounts and two simultaneously running real WoWee clients. Both must reach `SMSG_LOGIN_VERIFY_WORLD` in a normal-world zone and each client must observe the other player's GUID/name through the actual update/render path. Protocol-only probes may diagnose transport but cannot replace the two rendered-client acceptance claim.

## Private artifact and scan

Before P0.6 closes, create a versioned local/private artifact plus SHA-256, release notes and a compatibility manifest containing client/server revisions and protocol-contract version. Do not upload or push it externally.

Run a named scan over the staged artifact, release notes and manifest—not the whole private home directory. At minimum reject:

- `login.cfg`, `.env`, private keys and credential filenames;
- `password`, `passwd`, `token`, `secret`, auth/session hash patterns;
- `/Users/`, `/home/`, `127.0.0.1` and machine-specific absolute paths unless explicitly allowlisted in local-only docs;
- known account names or email addresses.

Record the scan command, pattern file, allowlist and zero-match result without recording secret values.

## Licensing/publication boundary

- AzerothCore/server repository: GNU GPL v2; redistribution must satisfy its license and corresponding-source obligations.
- WoWee software/source: MIT according to the client `LICENSE`.
- Original music, sound compositions and audio assets by Kelsi Davis: all rights reserved, explicitly excluded from MIT; no copying, redistribution, modification, sampling or derivative use without written permission.
- Asset provenance outside that explicit text remains unclassified until audited.

Therefore WoWee artifacts are internal/private only. External client publication, public release attachments, third-party pushes and asset redistribution remain blocked pending explicit ownership and licensing clearance.
