import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); bark=getmat('bark'); iron=getmat('dark'); gold=getmat('gold', emission=(1,.62,.12,1), strength=2.2); amber=getmat('amber')
# post with base
cyl('lantern_post_pole',(0,0,1.1),.075,2.2,bark,9)
cone('post_base',(0,0,.12),.2,.1,.24,iron,8)
# curved arm
cyl('lantern_arm',(0.3,0,2.15),.045,.65,bark,7,rot=(0,math.radians(78),0))
uv_sphere('arm_joint',(0,0,2.18),(.09,.09,.09),iron,10,5)
# hanging lantern cage
cyl('lantern_hook',(0.6,0,2.06),.015,.2,iron,6)
cone('lantern_top',(0.6,0,1.92),.16,.04,.14,iron,6)
# open cage: 4 corner bars so the glow reads
for dx,dy in ((-.09,-.09),(-.09,.09),(.09,-.09),(.09,.09)):
    cyl('cage_bar',(0.6+dx,dy,1.74),.014,.26,iron,6)
cyl('cage_top_plate',(0.6,0,1.87),.12,.03,iron,8)
cyl('cage_bottom_plate',(0.6,0,1.61),.12,.04,iron,8)
uv_sphere('lantern_glow',(0.6,0,1.74),(.10,.10,.12),gold,14,7)
cone('lantern_bottom',(0.6,0,1.55),.04,.11,.09,iron,6)
uv_sphere('lantern_finial',(0.6,0,1.49),(.03,.03,.045),amber,8,4)
export_asset('lantern_post',[])
