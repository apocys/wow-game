#!/usr/bin/env bash
# Cut a private macOS arm64 artifact from the current WoWee build + server HEAD.
set -euo pipefail
WOWEE=~/.openclaw/workspace/tmp/wowee-mac/WoWee
SERVER=~/Projects/wow-game
OUT=~/Documents/WoWee-private-releases
CLI=$(git -C $WOWEE rev-parse --short HEAD); SRV=$(git -C $SERVER rev-parse --short HEAD)
NAME="wowee-macos-arm64-a4-$(date +%Y%m%d)-client-$CLI-server-$SRV"
DIR=$OUT/$NAME; rm -rf "$DIR"; mkdir -p "$DIR/bin"
OLD=$(ls -d $OUT/wowee-macos-arm64-p0-*/ | head -1)

cp $WOWEE/build/bin/wowee "$DIR/bin/"
cp $WOWEE/build/bin/wowee_editor "$DIR/bin/" 2>/dev/null || true
rsync -a --exclude 'logs' "$WOWEE/build/bin/assets/" "$DIR/assets/"
rsync -a "$OLD/resources/" "$DIR/resources/"
rsync -a "$OLD/custom_zones/" "$DIR/custom_zones/" 2>/dev/null || true
cp "$OLD/COMPATIBILITY.txt" "$DIR/"
# Data: same rule as before — release ships NO game data; point at the local tree like the p0 release does.
mkdir -p "$DIR/Data.release-stub"; echo '{"version":1,"basePath":"assets","entries":{}}' > "$DIR/Data.release-stub/manifest.json"
ln -s "$WOWEE/Data" "$DIR/Data"
( cd "$DIR/bin" && ln -sfn ../assets assets && ln -sfn ../Data Data && ln -sfn ../resources resources )

cat > "$DIR/RELEASE_NOTES.md" <<EOF
# WoWee MorphDeck private build A4 — $(date +%F)

Private macOS arm64 artifact. Not cleared for external publication.

- Client revision: \`$(git -C $WOWEE rev-parse HEAD)\` (local fork; upstream Kelsidavis/WoWee has no push access — history lives in this checkout only)
- Server revision: \`$(git -C $SERVER rev-parse HEAD)\` (github.com/apocys/wow-game, branch $(git -C $SERVER branch --show-current))
- Since p0 (9ffd254): Deck Collection panel (U), MDC feed, server-driven player morph, creature preview, MORPHBEAST audio, rare glow, loading-screen mute, deferred cinematic, GM banners, **terrain streaming no longer starves under memory pressure** (WOWEE_FAKE_MEMORY_PRESSURE=1 test hook).
- Data: not included. \`Data\` symlinks to the local extracted tree; \`Data.release-stub\` is the empty manifest.
- Launch: \`scripts/qa-login.sh\` in the server repo (resets QA password, checks RAM, launches).
EOF
( cd "$DIR" && find bin assets resources -type f -exec shasum -a 256 {} \; | sort -k2 > SHA256SUMS.txt )
( cd "$OUT" && zip -qry "$NAME.zip" "$NAME" -x '*/Data/*' && shasum -a 256 "$NAME.zip" > "$NAME.zip.sha256" )
echo "ARTIFACT=$DIR"; du -sh "$DIR" "$OUT/$NAME.zip" | cut -f1 | tr '\n' ' '; echo; cat "$OUT/$NAME.zip.sha256"
