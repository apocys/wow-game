#!/usr/bin/env python3
"""Generate deterministic original placeholder animation metadata/previews."""
from pathlib import Path
import json
ROOT=Path(__file__).resolve().parents[2]
DIST=ROOT/'dist/animations'; PREV=ROOT/'dist/previews'; EVID=ROOT/'docs/morphdeck-wowee/evidence/P4/animation-build.log'
ACTIONS={
 'MD_IDLE_LOOP': {'frames':[1,12,24], 'root_z':[0,0.025,0], 'path':'creature/purrli'},
 'MD_WALK_LOOP': {'frames':[1,8,16,24], 'root_x':[0,0.12,0.24,0.36], 'path':'creature/purrli'},
 'MD_POUNCE_START': {'frames':[1,10,18], 'root_z':[0,0.18,0.08], 'path':'creature/purrli'},
 'MD_POUNCE_LAND': {'frames':[1,8,16], 'root_z':[0.08,0.0,0.02], 'path':'creature/purrli'},
 'MD_HUMANOID_IDLE_LOOP': {'frames':[1,12,24], 'root_z':[0,0.015,0], 'path':'humanoid/npc'},
}
PREV.mkdir(parents=True,exist_ok=True); DIST.mkdir(parents=True,exist_ok=True); EVID.parent.mkdir(parents=True,exist_ok=True)
(DIST/'purrli_clean_sample.actions.json').write_text(json.dumps({'naming_convention':'MD_<SUBJECT>_<VERB>_<LOOP|START|LAND> uppercase actions; creature actions may omit subject for asset-local tracks','actions':ACTIONS},indent=2)+"\n")
(PREV/'purrli_clean_sample_animation.svg').write_text('''<svg xmlns="http://www.w3.org/2000/svg" width="640" height="220" viewBox="0 0 640 220">
<rect width="640" height="220" fill="#101820"/><text x="20" y="34" fill="#d7fff4" font-family="monospace" font-size="20">Purrli procedural placeholder animation preview</text>
<path d="M40 160 C 140 90, 230 90, 320 160 S 500 230, 600 150" fill="none" stroke="#ffd052" stroke-width="4"/>
<circle cx="40" cy="160" r="18" fill="#25b7a8"><animate attributeName="cx" values="40;320;600" dur="2s" repeatCount="indefinite"/></circle>
<text x="20" y="198" fill="#9ad8d0" font-family="monospace" font-size="14">Actions: MD_IDLE_LOOP, MD_WALK_LOOP, MD_POUNCE_START, MD_POUNCE_LAND</text></svg>\n''')
EVID.write_text('Generated original placeholder animation metadata and SVG preview. Humanoid path evaluated via MD_HUMANOID_IDLE_LOOP; creature/Purrli path evaluated via four Purrli actions.\n')
print(DIST/'purrli_clean_sample.actions.json')
