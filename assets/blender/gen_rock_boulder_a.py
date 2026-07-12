import math, os, sys, random
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); stone=getmat('stone'); stone2=getmat('stone2'); moss=getmat('leaf2')
random.seed(41)
def jitter_rock(o, amt=.16):
    me=o.data
    for v in me.vertices:
        v.co.x*=1+random.uniform(-amt,amt); v.co.y*=1+random.uniform(-amt,amt); v.co.z*=1+random.uniform(-amt,amt)
main=ico('boulder_main',(0,0,.55),(0.9,0.75,0.6),stone,1); jitter_rock(main)
side=ico('boulder_side',(0.75,0.3,.3),(0.42,0.38,0.32),stone2,1); jitter_rock(side,.2)
small=ico('boulder_small',(-0.6,-0.45,.18),(0.26,0.24,0.2),stone2,1); jitter_rock(small,.22)
mosscap=ico('moss_cap',(0,0.05,.98),(0.55,0.45,0.12),moss,1); jitter_rock(mosscap,.18)
export_asset('rock_boulder_a',[])
