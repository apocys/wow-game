import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); bark=getmat('bark'); bark2=getmat('bark2'); leaf=getmat('leaf'); leaf2=getmat('leaf2')
# chunky tapered trunk with root flare
cone('tapered_oak_trunk',(0,0,.8),.30,.16,1.6,bark,10)
for a in range(4):
    ang=a*math.tau/4+.4
    cone('root_flare',(math.cos(ang)*.24,math.sin(ang)*.24,.14),.13,.05,.4,bark2,7,rot=(math.radians(-18*math.sin(ang)),math.radians(18*math.cos(ang)),0))
# exposed branches reaching wide (oak spread)
for side,tilt in [(-1,58),(1,62)]:
    cyl('chunky_branch',(side*.32,0,1.42),.08,.9,bark,8,rot=(0,math.radians(tilt),math.radians(side*20)))
cyl('back_branch',(0,.3,1.5),.06,.7,bark2,8,rot=(math.radians(-60),0,math.radians(12)))
# broad asymmetric crown — wide lateral spread, distinct clumps
CLUMPS=[(0,0,2.05,.80,1.0),(-.78,.12,1.72,.55,.9),(.72,-.10,1.78,.58,.85),(.10,.62,1.82,.48,.8),(-.14,-.60,1.85,.50,.82),(.42,.38,2.22,.40,.75),(-.48,-.28,2.18,.42,.78)]
for i,(x,y,z,s,sq) in enumerate(CLUMPS):
    o=ico('oak_leaf_clump_'+str(i),(x,y,z),(s,s*.9,s*.58*sq),leaf if i%2 else leaf2,2)
    o.rotation_euler=(0.1*math.sin(i*2.1),0.1*math.cos(i*1.7),i*.6)
export_asset('tree_oak_stylized',[])
