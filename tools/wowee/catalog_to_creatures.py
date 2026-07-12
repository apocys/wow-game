#!/usr/bin/env python3
"""Convert our WCRT creatures[] catalog into WoWee zone creatures.json spawn entries."""
import argparse,json,pathlib
ap=argparse.ArgumentParser(); ap.add_argument('catalog'); ap.add_argument('output'); ap.add_argument('--model',required=True); ap.add_argument('--x',type=float,default=0); ap.add_argument('--y',type=float,default=-120); ap.add_argument('--z',type=float,default=100); a=ap.parse_args()
s=json.load(open(a.catalog)); out=[]
for i,c in enumerate(s.get('creatures',[]),1):
 out.append({'id':c.get('id',c.get('displayId',i)),'displayId':c.get('displayId',c.get('id',0)),'name':c.get('name','Creature'),'level':c.get('level',c.get('minLevel',1)),'health':c.get('health',c.get('baseHealth',100)),'mana':c.get('mana',0),'armor':c.get('armor',0),'faction':c.get('faction',35),'model':a.model,'position':[a.x,a.y,a.z],'orientation':0.0,'scale':c.get('scale',1.0),'behavior':0,'hostile':False,'aggroRadius':20.0,'leashRadius':40.0,'wanderRadius':0.0,'respawnTimeMs':300000,'minDamage':5,'maxDamage':10,'patrol':[],'questgiver':False,'vendor':False,'trainer':False,'flightmaster':False,'innkeeper':False,'banker':False,'auctioneer':False,'repair':False})
p=pathlib.Path(a.output); p.parent.mkdir(parents=True,exist_ok=True); p.write_text(json.dumps(out,indent=2)+'\n'); print(f'{p}: {len(out)} creature entries')
