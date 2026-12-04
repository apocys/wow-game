import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Faylix — ember fox. Ref: orange/red fox concepts, glowing ember wisp accents.
body=getmat('fox_orange',(0.85,0.33,0.08,1)); cream=getmat('fox_cream',(0.96,0.85,0.62,1))
ember=getmat('amber', emission=(1,.45,.08,1), strength=1.6); dark=getmat('dark')
# --- torso: lean fox arch, chest high ---
o=uv_sphere('faylix_body',(-.05,0,.72),(.66,.32,.36),body,32,16); o.rotation_euler=(0,math.radians(-8),0)
uv_sphere('faylix_chest',(0.36,0,.74),(.30,.26,.30),cream,24,12)
uv_sphere('faylix_haunch_L',(-.42,-.22,.62),(.26,.14,.26),body,20,10)
uv_sphere('faylix_haunch_R',(-.42,.22,.62),(.26,.14,.26),body,20,10)
# --- head: narrow muzzle, big triangular ears ---
uv_sphere('faylix_head',(0.72,0,1.12),(.30,.27,.26),body,32,16)
uv_sphere('faylix_muzzle',(1.00,0,1.00),(.18,.11,.10),cream,16,8)
uv_sphere('faylix_nose',(1.16,0,1.02),(.035,.03,.025),dark,8,4)
for y in (-.12,.12):
    uv_sphere('ember_eye',(0.97,y,1.18),(.05,.04,.065),ember,12,6)
    uv_sphere('eye_pupil',(1.015,y,1.18),(.016,.02,.035),dark,8,4)
for y,ang in [(-.16,-20),(.16,20)]:
    cone('fox_ear',(0.64,y,1.44),.15,.012,.36,body,3,rot=(math.radians(-8),math.radians(8),math.radians(ang)))
    cone('inner_ear',(0.65,y*.96,1.42),.08,.008,.22,cream,3,rot=(math.radians(-8),math.radians(8),math.radians(ang)))
# --- legs: slender, dark socks ---
for x,y in ((.32,-.18),(.32,.18)):
    limb('front_leg',(x,y,.66),(x+.02,y,.10),.07,.05,body)
    uv_sphere('sock_paw',(x+.07,y,.075),(.12,.085,.06),dark,12,6)
for x,y in ((-.42,-.22),(-.42,.22)):
    limb('back_leg',(x,y,.48),(x+.04,y,.09),.085,.055,body)
    uv_sphere('sock_paw',(x+.09,y,.07),(.13,.09,.065),dark,12,6)
# --- tail: huge brush, sweeping S-curve, ember tip ---
for i in range(18):
    t=i/17; ang=-.35+t*2.2
    x=-.66-.46*math.sin(t*1.9); z=.70+.50*math.sin(ang)*t
    r=.09+.10*math.sin(t*math.pi)
    uv_sphere('brush_tail',(x,0,z),(r,r*.9,r),body if t<.7 else cream,12,6)
uv_sphere('ember_tail_tip',(-.66-.46*math.sin(1.9),0,.70+.50*math.sin(1.85)),(.09,.08,.09),ember,12,6)
# --- ember wisps floating over the back ---
for i,(x,z,s) in enumerate([(-.15,1.22,.045),(.10,1.30,.035),(-.38,1.14,.03)]):
    uv_sphere('ember_wisp_'+str(i),(x,0,z),(s,s,s*1.3),ember,10,5)
arm=add_armature('faylix_armature',[('root',(0,0,.22),(0,0,1.0)),('head',(0.42,0,.95),(0.95,0,1.2),'root'),('tail',(-.30,0,.75),(-1.15,0,1.05),'root'),('leg_fl',(.32,-.18,.66),(.32,-.18,.1),'root'),('leg_fr',(.32,.18,.66),(.32,.18,.1),'root'),('leg_bl',(-.42,-.22,.55),(-.42,-.22,.09),'root'),('leg_br',(-.42,.22,.55),(-.42,.22,.09),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.04)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,0)),(24,(0.02,0,0.04)),(48,(0,0,0))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(.05,0,.04)),(24,(0,0,0)),(36,(-.05,0,.04)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,.045)),(24,(0,0,-.045)),(48,(0,0,.045))]})
export_asset('faylix',['MD_IDLE_LOOP','MD_WALK_LOOP'])
