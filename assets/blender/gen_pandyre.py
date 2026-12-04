import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Pandyre — ember red panda. Ref: rusty-red/brown red panda concepts, ringed ember tail.
body=getmat('panda_rust',(0.72,0.28,0.10,1)); cream=getmat('panda_cream',(0.94,0.86,0.70,1))
dark_fur=getmat('panda_dark',(0.20,0.12,0.08,1))
ember=getmat('amber', emission=(1,.45,.08,1), strength=1.5); dark=getmat('dark')
# --- body: chubby, sitting upright on haunches ---
uv_sphere('pandyre_body',(0,0,.58),(.42,.38,.46),body,32,16)
uv_sphere('pandyre_belly',(0.24,0,.52),(.26,.28,.32),dark_fur,24,12)
# --- head: round, white cheeks + ear patches ---
uv_sphere('pandyre_head',(0.10,0,1.14),(.34,.32,.28),body,32,16)
for y in (-.20,.20): uv_sphere('cheek_floof',(0.28,y,1.06),(.11,.10,.10),cream,12,6)
uv_sphere('pandyre_muzzle',(0.40,0,1.06),(.12,.10,.09),cream,14,7)
uv_sphere('pandyre_nose',(0.50,0,1.10),(.032,.03,.025),dark,8,4)
for y in (-.13,.13):
    uv_sphere('bright_eye',(0.36,y,1.22),(.05,.04,.06),dark,12,6)
    uv_sphere('eye_glint',(0.395,y-.012,1.25),(.013,.011,.016),getmat('mint'),8,4)
    # tear marks
    o=uv_sphere('tear_mark',(0.38,y*1.5,1.10),(.03,.045,.08),dark_fur,10,5); o.rotation_euler=(math.radians(-y*40),0,0)
for y,ang in [(-.22,-30),(.22,30)]:
    o=uv_sphere('round_ear',(0.0,y,1.42),(.10,.06,.11),body,12,6); o.rotation_euler=(0,0,math.radians(ang))
    o=uv_sphere('ear_patch',(0.03,y*.98,1.42),(.06,.04,.07),cream,10,5); o.rotation_euler=(0,0,math.radians(ang))
# --- arms: dark, hugging pose ---
for y in (-.30,.30):
    limb('dark_arm',(0.12,y,.78),(0.30,y*1.2,.44),.08,.06,dark_fur)
    uv_sphere('paw',(0.32,y*1.22,.42),(.085,.075,.06),dark_fur,10,5)
# --- back legs folded ---
for y in (-.24,.24):
    uv_sphere('folded_leg',(-.06,y,.30),(.16,.13,.14),dark_fur,14,7)
    uv_sphere('foot_pad',(0.14,y*1.1,.14),(.12,.09,.06),dark_fur,12,6)
# --- tail: thick ringed tail curling around, ember-lit rings ---
for i in range(16):
    t=i/15; a=-.7+t*2.6
    x=-.36-.42*math.cos(a)*t*1.4; y=.10+.30*math.sin(a)*t
    r=.13-.05*t
    ring = ember if i%4==2 else (cream if i%4==0 else body)
    uv_sphere('ring_tail',(x,y,.30+.10*math.sin(t*2.2)),(r,r,r),ring,12,6)
# --- ember tail-tip mote ---
uv_sphere('ember_tip',(-.36-.42*math.cos(1.9)*1.4,.10+.30*math.sin(1.9),.30+.10*math.sin(2.2)),(.07,.07,.08),ember,10,5)
arm=add_armature('pandyre_armature',[('root',(0,0,.15),(0,0,.95)),('head',(0.05,0,.9),(0.12,0,1.35),'root'),('tail',(-.35,.05,.4),(-1.1,.35,.35),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.04)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,-.02)),(24,(0,0,.02)),(48,(0,0,-.02))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(0,0,.08)),(24,(0,0,0)),(36,(0,0,.08)),(48,(0,0,0))],'rotation_euler':[(1,(0.02,0,.03)),(24,(-0.02,0,-.03)),(48,(0.02,0,.03))]})
export_asset('pandyre',['MD_IDLE_LOOP','MD_WALK_LOOP'])
