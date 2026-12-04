import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Dewfawn — dew deer fawn. Tan coat, white spots, sprout antlers, dew motes.
body=getmat('fawn_tan',(0.72,0.50,0.28,1)); cream=getmat('fawn_cream',(0.95,0.88,0.72,1))
sprout=getmat('leaf'); dew=getmat('dew_blue',(0.55,0.85,0.95,1), emission=(.4,.8,1,1), strength=1.4)
dark=getmat('dark')
# --- torso: slim, high on legs ---
o=uv_sphere('dewfawn_body',(-.02,0,.92),(.52,.28,.32),body,32,16); o.rotation_euler=(0,math.radians(-4),0)
uv_sphere('dewfawn_rump',(-.38,0,.94),(.26,.24,.26),body,20,10)
uv_sphere('dewfawn_chest',(0.30,0,.88),(.22,.22,.26),cream,20,10)
# --- white back spots ---
for i,(x,y) in enumerate([(-.15,.16),(-.30,-.12),(.05,-.18),(-.05,.22),(-.42,.10)]):
    uv_sphere('back_spot_'+str(i),(x,y,1.16),(.035,.035,.015),cream,8,4)
# --- neck + head: doe eyes, small muzzle ---
limb('slim_neck',(0.40,0,1.05),(0.62,0,1.42),.13,.10,body)
uv_sphere('dewfawn_head',(0.68,0,1.52),(.24,.21,.20),body,28,14)
uv_sphere('soft_muzzle',(0.89,0,1.44),(.11,.08,.08),cream,14,7)
uv_sphere('button_nose',(0.99,0,1.46),(.028,.026,.022),dark,8,4)
for y in (-.10,.10):
    uv_sphere('doe_eye',(0.84,y,1.60),(.05,.04,.06),dark,12,6)
    uv_sphere('eye_glint',(0.875,y-.012,1.63),(.013,.011,.016),getmat('mint'),8,4)
# --- big soft ears ---
for y,ang in [(-.18,-48),(.18,48)]:
    o=uv_sphere('soft_ear',(0.56,y,1.70),(.05,.13,.09),body,12,6); o.rotation_euler=(math.radians(ang),0,math.radians(-12))
# --- sprout antlers: forked twigs with leaf buds ---
for s in (-1,1):
    b0=(0.60,s*.09,1.70); b1=(0.56,s*.15,1.92); b2=(0.50,s*.10,2.06); b3=(0.62,s*.22,2.02)
    limb('antler_main',b0,b1,.028,.02,sprout,6)
    limb('antler_tip',b1,b2,.018,.007,sprout,5)
    limb('antler_fork',b1,b3,.016,.006,sprout,5)
    ico('leaf_bud',b2,(.035,.02,.015),sprout,1)
    ico('leaf_bud',b3,(.035,.02,.015),sprout,1)
# --- four slender legs, dark hooves ---
for x,y in ((.30,-.15),(.30,.15),(-.38,-.15),(-.38,.15)):
    limb('slender_leg',(x,y,.85),(x+.01,y,.10),.06,.04,body)
    uv_sphere('hoof',(x+.03,y,.06),(.06,.05,.05),dark,10,5)
# --- tail tuft + dew motes ---
uv_sphere('tail_tuft',(-.62,0,1.00),(.07,.05,.08),cream,10,5)
for i,(x,z,s) in enumerate([(.15,1.90,.035),(-.20,1.35,.03),(.55,1.85,.028)]):
    uv_sphere('dew_mote_'+str(i),(x,0,z),(s,s,s*1.3),dew,10,5)
arm=add_armature('dewfawn_armature',[('root',(0,0,.3),(0,0,1.2)),('head',(0.45,0,1.2),(0.75,0,1.65),'root'),('leg_fl',(.30,-.15,.85),(.30,-.15,.1),'root'),('leg_fr',(.30,.15,.85),(.30,.15,.1),'root'),('leg_bl',(-.38,-.15,.85),(-.38,-.15,.1),'root'),('leg_br',(-.38,.15,.85),(-.38,.15,.1),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.035)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,0)),(24,(0.02,0,0.025)),(48,(0,0,0))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(.04,0,.05)),(24,(0,0,0)),(36,(-.04,0,.05)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,.035)),(24,(0,0,-.035)),(48,(0,0,.035))]})
export_asset('dewfawn',['MD_IDLE_LOOP','MD_WALK_LOOP'])
