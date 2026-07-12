import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
body=getmat('teal'); belly=getmat('mint'); gold=getmat('gold', emission=(1,.55,.12,1), strength=1.2); myst=getmat('mystic', emission=(.1,1,1,1), strength=1.8); dark=getmat('dark')
# --- torso: sleek cat arch — chest up, low belly, big back haunches ---
o=uv_sphere('spirit_cat_body',(-.05,0,.78),(.72,.38,.40),body,32,16); o.rotation_euler=(0,math.radians(-6),0)
uv_sphere('cat_haunch_L',(-.48,-.26,.66),(.30,.16,.30),body,20,10)
uv_sphere('cat_haunch_R',(-.48,.26,.66),(.30,.16,.30),body,20,10)
uv_sphere('spirit_cat_chest',(0.38,0,.78),(.36,.30,.34),belly,24,12)
# --- head: round with strong muzzle + big triangular ears (cat read) ---
uv_sphere('spirit_cat_neck',(0.55,0,1.0),(.24,.22,.26),body,20,10)
uv_sphere('spirit_cat_head',(0.78,0,1.22),(.36,.32,.30),body,32,16)
uv_sphere('spirit_cat_muzzle',(1.05,0,1.12),(.17,.15,.12),belly,16,8)
uv_sphere('cat_nose',(1.20,0,1.16),(.035,.035,.025),dark,8,4)
for y in (-.145,.145):
    uv_sphere('gold_eye',(1.05,y,1.28),(.06,.045,.075),gold,12,6)
    uv_sphere('eye_pupil',(1.105,y,1.28),(.018,.022,.04),dark,8,4)
for y,ang in [(-.20,-24),(.20,24)]:
    cone('big_cat_ear',(0.70,y,1.55),.16,.015,.34,body,3,rot=(math.radians(-10),math.radians(10),math.radians(ang)))
    cone('inner_ear',(0.71,y*.98,1.53),.09,.01,.2,belly,3,rot=(math.radians(-10),math.radians(10),math.radians(ang)))
# --- legs: front straight, back under haunches; paws forward ---
for x,y in ((.34,-.22),(.34,.22)):
    limb('front_leg',(x,y,.70),(x+.02,y,.12),.085,.065,body)
    uv_sphere('soft_paw',(x+.09,y,.09),(.15,.10,.075),belly,12,6)
for x,y in ((-.48,-.26),(-.48,.26)):
    limb('back_leg',(x,y,.50),(x+.04,y,.10),.10,.07,body)
    uv_sphere('soft_paw',(x+.11,y,.08),(.16,.11,.08),belly,12,6)
# --- tail: smooth question-mark curl, dense overlap for continuity ---
for i in range(20):
    t=i/19; angle=-.5+t*2.9
    x=-.78+.40*math.cos(angle); z=.74+.55*math.sin(angle)
    r=.10-.055*t
    uv_sphere('tail_curl',(x,0,z),(r,r,r),body,12,6)
uv_sphere('tail_mote',(-.78+.40*math.cos(2.4),0,.74+.55*math.sin(2.4)),(.075,.075,.075),myst,12,6)
# --- spirit stripes along spine ---
for i,x in enumerate([-.32,-.06,.20]):
    o=uv_sphere('spirit_stripe_'+str(i),(x,0,1.10),(.05,.17,.035),myst,12,4); o.rotation_euler=(0,math.radians(-8),0)
uv_sphere('forehead_mark',(0.82,0,1.48),(.045,.03,.06),myst,10,5)
# --- armature + loops ---
arm=add_armature('purrli_v2_armature',[('root',(0,0,.25),(0,0,1.1)),('head',(0.45,0,1.05),(1.02,0,1.3),'root'),('tail',(-.35,0,.82),(-1.05,0,1.0),'root'),('leg_fl',(.34,-.22,.7),(.34,-.22,.1),'root'),('leg_fr',(.34,.22,.7),(.34,.22,.1),'root'),('leg_bl',(-.48,-.26,.6),(-.48,-.26,.1),'root'),('leg_br',(-.48,.26,.6),(-.48,.26,.1),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.045)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,0)),(24,(0.025,0,0.035)),(48,(0,0,0))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(.05,0,.035)),(24,(0,0,0)),(36,(-.05,0,.035)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,.04)),(24,(0,0,-.04)),(48,(0,0,.04))]})
export_asset('purrli_v2',['MD_IDLE_LOOP','MD_WALK_LOOP'])
