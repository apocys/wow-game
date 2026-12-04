import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Hootor — dusk owl. Brown/cream, huge amber eyes, folded wings.
body=getmat('owl_brown',(0.42,0.28,0.16,1)); cream=getmat('owl_cream',(0.90,0.80,0.60,1))
dusk=getmat('dusk_violet',(0.45,0.30,0.70,1), emission=(.5,.3,.9,1), strength=0.9)
gold=getmat('gold', emission=(1,.7,.2,1), strength=1.3); dark=getmat('dark')
# --- body: single plump teardrop, no neck ---
uv_sphere('hootor_body',(0,0,.80),(.46,.42,.62),body,32,16)
uv_sphere('hootor_breast',(0.30,0,.68),(.28,.30,.44),cream,24,12)
# --- facial disc: two joined discs + giant eyes ---
for y in (-.15,.15):
    o=uv_sphere('face_disc',(0.32,y,1.18),(.16,.17,.17),cream,16,8); o.rotation_euler=(0,math.radians(90),0)
    uv_sphere('giant_eye',(0.42,y,1.18),(.09,.085,.095),gold,16,8)
    uv_sphere('eye_pupil',(0.49,y,1.18),(.035,.04,.05),dark,10,5)
cone('hooked_beak',(0.48,0,1.05),.05,.008,.14,dark,4,rot=(0,math.radians(105),0))
# --- ear tufts ---
for y,ang in [(-.24,-28),(.24,28)]:
    cone('ear_tuft',(0.05,y,1.52),.09,.01,.24,body,3,rot=(math.radians(-12),math.radians(12),math.radians(ang)))
# --- folded wings hugging the sides, dusk-tipped ---
for s in (-1,1):
    o=uv_sphere('folded_wing',(-.10,s*.42,.82),(.34,.10,.50),body,20,10); o.rotation_euler=(math.radians(s*8),math.radians(10),0)
    o=uv_sphere('wing_tip',(-.34,s*.44,.48),(.14,.06,.22),dusk,12,6); o.rotation_euler=(math.radians(s*8),math.radians(18),0)
# --- tail feathers fan ---
for i,a in enumerate((-22,0,22)):
    o=uv_sphere('tail_feather_'+str(i),(-.48,math.sin(math.radians(a))*.14,.42),(.20,.06,.09),body,12,6)
    o.rotation_euler=(0,math.radians(-30),math.radians(a))
# --- talons ---
for y in (-.16,.16):
    limb('owl_leg',(0.08,y,.30),(0.10,y,.10),.05,.04,cream,6)
    for dy in (-.05,0,.05):
        limb('talon',(0.10,y+dy*.5,.10),(0.24,y+dy,.05),.025,.008,dark,5)
# --- dusk feather mark on forehead ---
uv_sphere('dusk_mark',(0.24,0,1.44),(.05,.035,.06),dusk,10,5)
arm=add_armature('hootor_armature',[('root',(0,0,.15),(0,0,1.0)),('head',(0,0,1.0),(0.3,0,1.4),'root'),('wing_L',(0,-.35,.95),(-.3,-.55,.45),'root'),('wing_R',(0,.35,.95),(-.3,.55,.45),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.035)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,-.03)),(24,(0,0,.03)),(48,(0,0,-.03))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(0,0,.10)),(24,(0,0,.02)),(36,(0,0,.10)),(48,(0,0,0))],'rotation_euler':[(1,(0,-.04,0)),(24,(0,.04,0)),(48,(0,-.04,0))]})
export_asset('hootor',['MD_IDLE_LOOP','MD_WALK_LOOP'])
