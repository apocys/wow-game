# MorphDeck — 5-Minute Demo Script

One command to get ready:

```bash
./demo/run-demo.sh
```

It brings up the Docker stack (if needed), waits for `World Initialized`, prints the Purrli DB proof, and serves the showcase at **http://localhost:8088/demo/showcase/**.

---

## Walkthrough (≈5 min)

### 0:00 — Open the showcase
Open http://localhost:8088/demo/showcase/ in a browser.

> "MorphDeck is our own collect-and-evolve game built on AzerothCore — a WoW-like world with 100% original assets. You start as a Mote, absorb creatures into a 12-card deck. The first creature is Purrli, who carries the Wind Curl fragment."

### 0:45 — 3D Purrli
Scroll to **Meet Purrli**. Drag the model, let it auto-rotate.

> "This isn't a mockup — the browser loads the exact GLB our asset pipeline produced (`dist/assets/purrli_clean_sample.glb`), next to the pipeline's own 2D and animation-curve previews. Four animation clips are mapped in the catalog: idle, walk, pounce start/land."

### 1:30 — Pipeline story
Scroll to **From clean Blender assets to a live server**.

> "One command drives the whole chain: clean assets → GLB → a typed WCRT creature catalog → an idempotent, schema-drift-aware SQL generator → the AzerothCore module. Both code panels show live excerpts of the real files in the repo."

### 2:15 — WoWee native client
Scroll to **WoWee — native Mac client**.

> "We also have a client lane: the open-source WoWee engine builds natively on Apple Silicon. These screenshots are real — the editor window at 100.9 FPS via MoltenVK, and a fully procedural clean zone rendering 65k triangles with our NPCs and objects. It imports our Purrli catalog and GLB with zero errors, and its SRP6 auth probe passes against *our* AzerothCore server. World entry is the honest next gate — not claimed yet."

### 2:45 — Live console grant
Switch to a terminal:

```bash
docker attach ac-worldserver
```

(Press Enter once to get the `AC>` prompt.) Then run **exactly**:

```
morphdeck status
morphdeck grant purrli Morphhero
```

Expected: `morphdeck status` confirms the module is loaded; the grant returns
**`MorphDeck: Morphhero already owns Purrli.`** — the card was granted in the recorded evidence run, and the command is idempotent. That's a feature: show it twice, same answer.

**Detach without killing the server: `Ctrl-p` then `Ctrl-q`.** (Do NOT Ctrl-C — that stops the worldserver.)

### 3:45 — DB proof
```bash
docker exec ac-database mysql -uroot -ppassword acore_characters \
  -e "SELECT * FROM character_morphdeck_cards; SELECT * FROM character_morphdeck_fragments; SELECT * FROM character_morphdeck_state;"
```

> "Persisted server-side: Purrli card (creature entry 900001), the Wind Curl fragment, and the Mote's evolution state — deck capacity 12. Same rows you see in the 'Verified live' panel of the showcase."

### 4:30 — Close
Scroll to **Proof, honestly labeled**.

> "Everything green ran live on this machine; everything gold is a verified pipeline artifact. The P7 adversarial review approved the artifact factory; the runtime blocker it flagged was cleared by the live grant you just reproduced."

---

## Reset / recovery

| Situation | Command |
|---|---|
| Restart the whole stack | `docker compose restart ac-database ac-authserver ac-worldserver` |
| Worldserver stuck / killed by Ctrl-C | `docker compose up -d ac-worldserver && docker logs -f ac-worldserver` (wait for `World Initialized`) |
| Re-grant after a DB wipe | `docker attach ac-worldserver` → `morphdeck grant purrli Morphhero` → detach `Ctrl-p Ctrl-q` |
| Re-seed Purrli world SQL | `docker exec -i ac-database mysql -uroot -ppassword acore_world < dist/sql/world/2026_07_11_00_morphdeck_purrli.sql` |
| Verify world seed | `docker exec -i ac-database mysql -uroot -ppassword acore_world < dist/sql/world/verify_morphdeck_purrli.sql` |
| Web server died | re-run `./demo/run-demo.sh` (idempotent) |
| Check web server log | `tail /tmp/morphdeck-demo-http.log` |

## Fallback: server down (showcase-only mode)

If Docker or the worldserver won't come up in time:

1. `./demo/run-demo.sh` still serves the showcase (it degrades gracefully).
2. Present the **Verified live** panels as the recorded evidence they are — the transcript and DB rows in the showcase are from the documented run (`docs/morphdeck/evidence-client-grant.md`, 2026-07-12).
3. Skip the terminal segment; spend the extra minute on the 3D viewer and pipeline panels.
4. If even the web server fails: `open demo/showcase/index.html` works for everything except the fetched code excerpts (the page shows a clear hint instead of breaking).
