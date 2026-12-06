#!/usr/bin/env python3
from __future__ import annotations
import hashlib, json, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
REQUIRED=[
 'assets/morphdeck-wowee/manifest/schema.json','assets/morphdeck-wowee/manifest/assets.json','dist/assets/purrli_clean_sample.glb','dist/previews/purrli_clean_sample.svg','dist/animations/purrli_clean_sample.actions.json','dist/previews/purrli_clean_sample_animation.svg','content/creatures/purrli.yaml','dist/wowee/catalogs/purrli.wcrt.json']
report=[]
ok=True
for rel in REQUIRED:
    p=ROOT/rel
    exists=p.exists(); ok=ok and exists
    item={'path':rel,'exists':exists}
    if exists:
        b=p.read_bytes(); item.update({'bytes':len(b),'sha256':hashlib.sha256(b).hexdigest()})
    report.append(item)
# semantic checks
catalog=json.loads((ROOT/'dist/wowee/catalogs/purrli.wcrt.json').read_text())
checks={
 'catalog_no_playability_claim': catalog.get('no_playability_claim') is True,
 'catalog_entry_900001': catalog['creatures'][0]['entry']==900001,
}
ok = ok and all(checks.values())
out={'ok':ok,'files':report,'checks':checks}
outpath=ROOT/'dist/reports/morphdeck_wowee_verify.json'; outpath.parent.mkdir(parents=True,exist_ok=True); outpath.write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps(out,indent=2))
sys.exit(0 if ok else 1)
