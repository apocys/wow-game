#!/usr/bin/env python3
from __future__ import annotations
import json, re, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
SRC=ROOT/'content/creatures/purrli.yaml'; OUT=ROOT/'dist/wowee/catalogs/purrli.wcrt.json'; EVID=ROOT/'docs/morphdeck-wowee/evidence/P5/catalog-build.log'

def tiny_yaml(text:str):
    root={}; stack=[(0,root)]
    for raw in text.splitlines():
        if not raw.strip() or raw.lstrip().startswith('#'): continue
        indent=len(raw)-len(raw.lstrip()); key,val=raw.strip().split(':',1); val=val.strip()
        while stack and indent < stack[-1][0]: stack.pop()
        parent=stack[-1][1]
        if val=='':
            d={}; parent[key]=d; stack.append((indent+2,d))
        else:
            if re.fullmatch(r'-?\d+',val): v=int(val)
            else:
                try: v=float(val)
                except ValueError: v=val.strip('"\'')
            parent[key]=v
    return root

def main():
    data=tiny_yaml(SRC.read_text())
    OUT.parent.mkdir(parents=True,exist_ok=True); EVID.parent.mkdir(parents=True,exist_ok=True)
    wcrt={
      'format':'wowee-clean-catalog-candidate', 'format_version':'0.1.0',
      'no_playability_claim': True,
      'creatures':[{
        'id':data['id'], 'entry':data['entry'], 'display_ids':[int(x) for x in str(data['display_ids']).strip('[]').split(',')], 'name':data['name'], 'subname':data['subname'],
        'provenance':data['provenance'], 'asset':data['asset'], 'stats':data['stats'], 'spawn':data['spawn'], 'animations':data['animations']
      }]
    }
    OUT.write_text(json.dumps(wcrt,indent=2,sort_keys=True)+'\n')
    EVID.write_text(f'Generated WoWee-compatible catalog candidate from {SRC}. This is a WCRT/open catalog candidate only; no playability/runtime compatibility claim.\nOutput: {OUT}\n')
    print(OUT)
if __name__=='__main__': main()
