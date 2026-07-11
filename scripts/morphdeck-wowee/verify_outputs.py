#!/usr/bin/env python3
from __future__ import annotations
import hashlib, json, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
REQUIRED=[
 'assets/morphdeck-wowee/manifest/schema.json','assets/morphdeck-wowee/manifest/assets.json','dist/assets/purrli_clean_sample.glb','dist/previews/purrli_clean_sample.svg','dist/animations/purrli_clean_sample.actions.json','dist/previews/purrli_clean_sample_animation.svg','content/creatures/purrli.yaml','dist/wowee/catalogs/purrli.wcrt.json','dist/sql/world/2026_07_11_00_morphdeck_purrli.sql','dist/sql/world/verify_morphdeck_purrli.sql']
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
sql=(ROOT/'dist/sql/world/2026_07_11_00_morphdeck_purrli.sql').read_text()
checks={
 'catalog_no_playability_claim': catalog.get('no_playability_claim') is True,
 'catalog_entry_910001': catalog['creatures'][0]['entry']==910001,
 'sql_delete_before_insert': sql.find('DELETE FROM `creature_template`') < sql.find('INSERT INTO `creature_template`'),
 'sql_schema_drift_columns': 'COLUMN_NAME=\'id1\'' in sql and "'id1' ELSE 'id'" in sql,
 'sql_uses_prepare': 'PREPARE stmt' in sql and 'EXECUTE stmt' in sql,
}
ok = ok and all(checks.values())
out={'ok':ok,'files':report,'checks':checks}
outpath=ROOT/'dist/reports/morphdeck_wowee_verify.json'; outpath.parent.mkdir(parents=True,exist_ok=True); outpath.write_text(json.dumps(out,indent=2)+'\n')
print(json.dumps(out,indent=2))
sys.exit(0 if ok else 1)
