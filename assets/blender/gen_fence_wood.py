import math, os, sys, random
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); bark=getmat('bark'); bark2=getmat('bark2')
random.seed(11)
# two chunky posts
for x in (-1.0,1.0):
    p=cyl('fence_post',(x,0,.55),.09,1.1,bark,8)
    p.rotation_euler=(math.radians(random.uniform(-3,3)),math.radians(random.uniform(-3,3)),0)
    uv_sphere('post_cap',(x,0,1.12),(.11,.11,.07),bark2,10,5)
# two crossed rails, slightly sagging/rotated for rustic feel
for z,rot in [(0.85,2.5),(0.45,-3.0)]:
    r=cyl('fence_rail',(0,0,z),.055,2.35,bark2,7,rot=(0,math.radians(90),0))
    r.rotation_euler=(0,math.radians(90+rot),math.radians(random.uniform(-1.5,1.5)))
export_asset('fence_wood',[])
