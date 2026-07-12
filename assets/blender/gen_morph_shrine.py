import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); stone=getmat('stone'); stone2=getmat('stone2'); moss=getmat('leaf2'); myst=getmat('mystic', emission=(.1,1,1,1), strength=1.6); purple=getmat('purple'); gold=getmat('gold', emission=(1,.65,.12,1), strength=.5)
# stepped stone base
cyl('shrine_base_wide',(0,0,.1),1.3,.2,stone2,16)
cyl('shrine_base_mid',(0,0,.3),1.0,.2,stone,16)
cyl('shrine_base_top',(0,0,.5),.72,.2,stone2,16)
# central altar pillar
cone('altar_pillar',(0,0,.95),.4,.34,.7,stone,10)
cyl('altar_slab',(0,0,1.35),.55,.14,purple,12)
# floating morph crystal
o=ico('morph_crystal',(0,0,1.95),(.22,.22,.42),myst,1); o.rotation_euler=(0,0,.6)
o2=ico('crystal_shard_orbit1',(0.45,0.1,1.8),(.06,.06,.13),myst,1)
o3=ico('crystal_shard_orbit2',(-0.4,-0.2,2.05),(.05,.05,.11),myst,1)
# ring of standing stones
for i in range(5):
    a=i*math.tau/5+.3
    s=cube('standing_stone_'+str(i),(math.cos(a)*1.55,math.sin(a)*1.55,.55),(.28,.2,1.1),stone if i%2 else stone2)
    s.rotation_euler=(math.radians(4*math.sin(i)),math.radians(4*math.cos(i)),a+math.pi/2)
    uv_sphere('stone_rune',(math.cos(a)*1.42,math.sin(a)*1.42,.75),(.05,.02,.09),gold,8,4)
# moss accents
for a in (0.9,2.8,4.6):
    ico('moss_patch',(math.cos(a)*1.05,math.sin(a)*1.05,.58),(.2,.16,.05),moss,1)
export_asset('morph_shrine',[])
