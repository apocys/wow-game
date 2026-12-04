import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Lilypad — sky frog. Green, lily pad hat, big feet, sky-hop mote.
body=getmat('frog_green',(0.30,0.66,0.30,1)); belly=getmat('frog_belly',(0.85,0.94,0.66,1))
pad=getmat('leaf2'); bloom=getmat('bloom_pink',(0.96,0.55,0.70,1), emission=(1,.5,.7,1), strength=0.8)
sky=getmat('mystic', emission=(.1,1,1,1), strength=1.5); dark=getmat('dark')
# --- body: squat crouched blob ---
uv_sphere('lilypad_body',(0,0,.42),(.46,.42,.36),body,32,16)
uv_sphere('lilypad_belly',(0.24,0,.34),(.30,.32,.24),belly,24,12)
# --- head merged into body, bulge eyes on top ---
for y in (-.20,.20):
    uv_sphere('eye_bulge',(0.26,y,.72),(.13,.11,.13),body,16,8)
    uv_sphere('bulge_eye',(0.35,y,.76),(.07,.06,.08),dark,12,6)
    uv_sphere('eye_glint',(0.40,y-.015,.80),(.018,.015,.022),getmat('mint'),8,4)
# wide smile crease
o=torus('smile',(0.42,0,.40),.16,.018,dark,seg=20,minseg=6,rot=(math.radians(90),math.radians(20),0))
o.scale=(1,.6,.5)
# --- lily pad hat with a small bloom ---
o=cyl('lily_pad_hat',(0.02,0,.94),.30,.03,pad,vertices=24); o.rotation_euler=(0,math.radians(-6),0)
cone('pad_notch',(0.28,0,.945),.09,.001,.05,body,3,rot=(0,math.radians(90),0))
uv_sphere('pad_bloom',(-.10,.12,1.00),(.06,.06,.05),bloom,10,5)
# --- front arms: short, splayed ---
for y in (-.28,.28):
    limb('front_arm',(0.24,y,.30),(0.40,y*1.25,.06),.05,.035,body)
    uv_sphere('sticky_hand',(0.44,y*1.3,.05),(.09,.075,.03),belly,10,5)
# --- back legs: big folded Z-legs, huge feet ---
for y in (-.34,.34):
    uv_sphere('folded_thigh',(-.24,y,.32),(.20,.13,.16),body,14,7)
    limb('shin',(-.34,y*1.15,.22),(-.10,y*1.35,.06),.06,.045,body)
    uv_sphere('huge_foot',(0.10,y*1.4,.05),(.22,.10,.04),belly,12,6)
# --- sky-hop motes drifting above the pad ---
for i,(x,y,z,s) in enumerate([(.10,-.18,1.16,.035),(-.16,.10,1.24,.03),(.22,.14,1.10,.025)]):
    uv_sphere('sky_mote_'+str(i),(x,y,z),(s,s,s),sky,10,5)
arm=add_armature('lilypad_armature',[('root',(0,0,.1),(0,0,.7)),('head',(0.15,0,.55),(0.3,0,.85),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.03)),(48,(0,0,0))],'scale':[(1,(1,1,1)),(24,(1.02,1.02,.97)),(48,(1,1,1))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(10,(0,0,.16)),(20,(0,0,0)),(34,(0,0,.16)),(48,(0,0,0))],'rotation_euler':[(1,(0,-.05,0)),(24,(0,.05,0)),(48,(0,-.05,0))]})
export_asset('lilypad',['MD_IDLE_LOOP','MD_WALK_LOOP'])
