import math, os, sys, random
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); stone=getmat('stone'); stone2=getmat('stone2'); moss=getmat('leaf2')
random.seed(77)
def jitter_rock(o, amt=.16):
    me=o.data
    for v in me.vertices:
        v.co.x*=1+random.uniform(-amt,amt); v.co.y*=1+random.uniform(-amt,amt); v.co.z*=1+random.uniform(-amt,amt)
# tall leaning monolith style
main=ico('monolith_main',(0,0,.85),(0.5,0.42,0.95),stone,1); jitter_rock(main,.14); main.rotation_euler=(math.radians(8),math.radians(-12),.4)
base=ico('monolith_base',(0.15,-0.1,.25),(0.62,0.55,0.3),stone2,1); jitter_rock(base,.2)
shard=ico('rock_shard',(-0.55,0.35,.28),(0.22,0.18,0.42),stone2,1); jitter_rock(shard,.18); shard.rotation_euler=(math.radians(-6),math.radians(14),1.1)
mosscap=ico('moss_streak',(-.16,.04,1.52),(0.32,0.28,0.14),moss,1); jitter_rock(mosscap,.2); mosscap.rotation_euler=(math.radians(8),math.radians(-12),.4)
export_asset('rock_boulder_b',[])
