import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Oteri — river otter. Sleek brown, cream chin, playful upright pose, river curl.
body=getmat('otter_brown',(0.40,0.26,0.14,1)); cream=getmat('otter_cream',(0.88,0.78,0.58,1))
river=getmat('teal', emission=(.1,.7,.7,1), strength=1.1); dark=getmat('dark')
# --- body: long tube standing upright on hind legs ---
o=uv_sphere('oteri_body',(0,0,.72),(.34,.32,.62),body,32,16); o.rotation_euler=(0,math.radians(6),0)
uv_sphere('oteri_belly',(0.20,0,.66),(.22,.24,.44),cream,24,12)
# --- head: rounded, small ears, whisker muzzle ---
uv_sphere('oteri_head',(0.10,0,1.44),(.26,.24,.22),body,32,16)
uv_sphere('oteri_muzzle',(0.32,0,1.38),(.13,.12,.09),cream,14,7)
uv_sphere('oteri_nose',(0.43,0,1.42),(.035,.032,.026),dark,8,4)
for y in (-.11,.11):
    uv_sphere('bright_eye',(0.28,y,1.52),(.045,.038,.055),dark,12,6)
    uv_sphere('eye_glint',(0.315,y-.01,1.55),(.012,.01,.015),getmat('mint'),8,4)
for y in (-.18,.18):
    uv_sphere('small_ear',(0.02,y,1.62),(.055,.035,.06),body,10,5)
# whiskers
for y in (-1,1):
    for i,dz in enumerate((-.02,.02)):
        limb('whisker',(0.38,y*.08,1.38+dz),(0.52,y*.24,1.40+dz*2),.006,.002,cream,4)
# --- arms held to chest ---
for y in (-.22,.22):
    limb('short_arm',(0.14,y,1.06),(0.28,y*.8,.90),.06,.045,body)
    uv_sphere('hand_paw',(0.30,y*.78,.88),(.07,.06,.05),body,10,5)
# --- hind legs: webbed feet out front ---
for y in (-.16,.16):
    uv_sphere('haunch',(-.08,y,.28),(.16,.13,.16),body,14,7)
    uv_sphere('webbed_foot',(0.16,y*1.3,.10),(.16,.10,.05),cream,12,6)
# --- thick rudder tail sweeping behind ---
for i in range(12):
    t=i/11
    x=-.30-.52*t; z=.34-.20*t+.10*math.sin(t*2.8)
    r=.12-.07*t
    uv_sphere('rudder_tail',(x,0,z),(r*1.1,r,r*.8),body,12,6)
# --- river curl: water swirl around the feet ---
for i in range(10):
    a=i/10*2*math.pi
    uv_sphere('river_curl',(math.cos(a)*.44,math.sin(a)*.44,.08+.03*math.sin(a*2)),(.06,.06,.03),river,10,5)
arm=add_armature('oteri_armature',[('root',(0,0,.15),(0,0,1.1)),('head',(0.05,0,1.15),(0.12,0,1.6),'root'),('tail',(-.25,0,.35),(-.9,0,.15),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.045)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,-.03)),(24,(0,0,.03)),(48,(0,0,-.03))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(0,0,.09)),(24,(0,0,0)),(36,(0,0,.09)),(48,(0,0,0))],'rotation_euler':[(1,(0.03,0,.02)),(24,(-0.03,0,-.02)),(48,(0.03,0,.02))]})
export_asset('oteri',['MD_IDLE_LOOP','MD_WALK_LOOP'])
