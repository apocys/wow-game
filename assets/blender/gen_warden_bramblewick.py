import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); bark=getmat('bark'); bark2=getmat('bark2'); leaf=getmat('leaf'); leaf2=getmat('leaf2'); gold=getmat('gold', emission=(1,.6,.12,1), strength=1.4)
# --- body: broad stump torso, all limbs joint-connected via limb() ---
cone('gnarled_trunk_body',(0,0,1.0),.46,.30,1.3,bark,12)
uv_sphere('trunk_shoulders',(0,0,1.6),(.40,.34,.22),bark,16,8)
# face: recessed hollow with glowing eyes
uv_sphere('kind_wood_brow',(0,-.33,1.38),(.30,.10,.20),bark2,16,8)
for x in (-.10,.10): uv_sphere('amber_eye',(x,-.41,1.40),(.045,.03,.05),gold,10,5)
uv_sphere('mossy_beard',(0,-.36,1.14),(.20,.10,.22),leaf2,12,6)
# arms: shoulder->elbow->hand chains, drooping like old branches
for s in (-1,1):
    sh=(s*.34,0,1.55); el=(s*.72,-.10,1.30); ha=(s*.92,-.22,.86)
    uv_sphere('shoulder_burl',sh,(.14,.13,.13),bark,12,6)
    limb('upper_branch_arm',sh,el,.09,.065,bark)
    uv_sphere('elbow_burl',el,(.085,.08,.08),bark2,10,5)
    limb('fore_branch_arm',el,ha,.06,.04,bark2)
    uv_sphere('hand_burl',ha,(.07,.065,.065),bark2,8,4)
    for j,off in enumerate(((.08,-.06),(0,-.10),(-.08,-.06))):
        tip=(ha[0]+s*.10+off[0]*.6, ha[1]+off[1], ha[2]-.24)
        limb('twig_finger',ha,tip,.022,.008,bark2,6)
# legs: two stout root legs, trunk->knee->foot
for s in (-1,1):
    hip=(s*.17,0,.55); foot=(s*.24,-.10,.10)
    limb('root_leg',hip,foot,.15,.11,bark2)
    uv_sphere('root_foot',(s*.26,-.14,.09),(.17,.24,.09),bark2,12,6)
    limb('root_toe',(s*.26,-.2,.08),(s*.28,-.42,.05),.06,.02,bark2,6)
# leafy crown: overlapping clumps sitting on the shoulders
for i,(x,y,z,sc) in enumerate([(0,0,1.95,.44),(-.30,.06,1.80,.30),(.30,0,1.82,.32),(0,-.16,1.78,.26),(.05,.24,1.85,.28)]):
    o=ico('leaf_crown_'+str(i),(x,y,z),(sc,sc*.85,sc*.5),leaf if i%2 else leaf2,2); o.rotation_euler=(0,0,i*.8)
# a few hanging vines from the crown
for a in (-.5,.7,2.6):
    limb('crown_vine',(math.cos(a)*.34,math.sin(a)*.30,1.80),(math.cos(a)*.42,math.sin(a)*.38,1.48),.03,.01,leaf2,5)
arm=add_armature('warden_bramblewick_armature',[('root',(0,0,.15),(0,0,1.45)),('crown',(0,0,1.35),(0,0,2.0),'root'),('arm_L',(0,0,1.35),(-.9,0,1.1),'root'),('arm_R',(0,0,1.35),(.9,0,1.1),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.035)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,-.025)),(24,(0,0,.025)),(48,(0,0,-.025))]})
export_asset('warden_bramblewick',['MD_IDLE_LOOP'])
