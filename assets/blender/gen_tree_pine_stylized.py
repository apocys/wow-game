import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); bark=getmat('bark'); bark2=getmat('bark2'); leaf=getmat('leaf2'); leaf2=getmat('leaf')
cone('pine_trunk',(0,0,.9),.22,.09,1.8,bark,9)
for a in range(3):
    ang=a*math.tau/3+.9
    cone('root_flare',(math.cos(ang)*.18,math.sin(ang)*.18,.12),.10,.04,.32,bark2,6,rot=(math.radians(-15*math.sin(ang)),math.radians(15*math.cos(ang)),0))
# stacked chunky tiers, slightly offset for character
TIERS=[(0.02,-0.02,1.05,.95,.75),(-.04,.03,1.62,.78,.66),(.03,.02,2.12,.60,.58),(-.02,-.03,2.55,.44,.5),(0,0,2.92,.28,.42)]
for i,(x,y,z,r,h) in enumerate(TIERS):
    c=cone('pine_tier_'+str(i),(x,y,z),r,.02,h,leaf if i%2 else leaf2,9)
    c.rotation_euler=(math.radians(2*math.sin(i*3)),math.radians(2*math.cos(i*2)),i*.5)
cone('pine_tip',(0,0,3.2),.12,.0,.3,leaf,7)
export_asset('tree_pine_stylized',[])
