import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); stem=getmat('cream'); cap=getmat('mush'); spot=getmat('mint'); glow=getmat('mystic', emission=(.1,1,1,1), strength=.6)
# fat curved stem
cone('fat_mushroom_stem',(0,0,.7),.34,.22,1.4,stem,12)
uv_sphere('stem_skirt',(0,0,1.28),(.34,.34,.12),stem,16,8)
# big chunky cap
c=uv_sphere('giant_cap',(0,0,1.55),(1.05,1.05,.62),cap,24,12)
uv_sphere('cap_underside',(0,0,1.42),(.92,.92,.30),spot,20,10)
# spots on cap
import random; random.seed(5)
for i in range(9):
    a=random.uniform(0,math.tau); r=random.uniform(.3,.85); z=1.55+.52*math.cos(r*.9)
    uv_sphere('cap_spot_'+str(i),(math.cos(a)*r,math.sin(a)*r,1.55+.45*math.sqrt(max(0,1-(r/1.05)**2))),(.12,.12,.05),spot,10,5)
# tiny glowing sprouts at base
for a in (0.6,2.4,4.2):
    cone('glow_sprout',(math.cos(a)*.5,math.sin(a)*.5,.16),.06,.0,.3,glow,6)
export_asset('mushroom_giant',[])
