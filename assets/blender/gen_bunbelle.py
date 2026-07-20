import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Bunbelle — pollen rabbit. Soft cream/pink, huge ears, pollen puffs.
body=getmat('bun_cream',(0.93,0.87,0.78,1)); pink=getmat('bun_pink',(0.95,0.62,0.68,1))
pollen=getmat('pollen_gold',(1.0,0.85,0.35,1), emission=(1,.8,.3,1), strength=1.2); dark=getmat('dark')
# --- body: plump egg sitting upright ---
uv_sphere('bunbelle_body',(0,0,.60),(.44,.40,.52),body,32,16)
uv_sphere('bunbelle_belly',(0.28,0,.52),(.26,.28,.34),pink,24,12)
# --- head: big round, cheeks ---
uv_sphere('bunbelle_head',(0.10,0,1.22),(.38,.34,.32),body,32,16)
for y in (-.20,.20): uv_sphere('cheek_puff',(0.30,y,1.12),(.10,.09,.08),pink,12,6)
uv_sphere('bun_nose',(0.46,0,1.20),(.035,.04,.03),pink,8,4)
for y in (-.14,.14):
    uv_sphere('big_eye',(0.38,y,1.30),(.055,.045,.07),dark,12,6)
    uv_sphere('eye_glint',(0.425,y-.015,1.33),(.014,.012,.018),getmat('mint'),8,4)
# --- ears: two tall lop ears with pink inner ---
for y,ang in [(-.13,-10),(.13,10)]:
    o=uv_sphere('tall_ear',(0.0,y,1.78),(.10,.05,.36),body,16,8); o.rotation_euler=(math.radians(ang*.6),math.radians(-6),math.radians(ang))
    o=uv_sphere('inner_ear',(0.04,y*.96,1.76),(.055,.03,.26),pink,12,6); o.rotation_euler=(math.radians(ang*.6),math.radians(-6),math.radians(ang))
# --- arms + feet ---
for y in (-.30,.30):
    limb('stub_arm',(0.18,y,.78),(0.34,y*1.15,.58),.07,.05,body)
    uv_sphere('paw',(0.36,y*1.18,.56),(.075,.065,.06),body,10,5)
for y in (-.20,.20):
    uv_sphere('big_foot',(0.30,y,.14),(.24,.13,.09),body,14,7)
    for i,dy in enumerate((-.05,0,.05)):
        uv_sphere('toe_bean',(0.50,y+dy,.13),(.035,.03,.025),pink,8,4)
# --- puff tail + pollen motes ---
ico('puff_tail',(-.42,0,.62),(.14,.14,.14),body,2)
for i,(x,y,z,s) in enumerate([(.05,-.32,1.62,.04),(-.12,.30,1.70,.035),(.25,.05,1.85,.03)]):
    uv_sphere('pollen_puff_'+str(i),(x,y,z),(s,s,s),pollen,10,5)
uv_sphere('forehead_bloom',(0.18,0,1.52),(.05,.04,.035),pollen,10,5)
arm=add_armature('bunbelle_armature',[('root',(0,0,.15),(0,0,.95)),('head',(0.05,0,.95),(0.1,0,1.45),'root'),('ear_L',(0,-.13,1.5),(0,-.18,1.95),'head'),('ear_R',(0,.13,1.5),(0,.18,1.95),'head')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.05)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,0)),(24,(0.03,0,0.02)),(48,(0,0,0))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(0,0,.12)),(24,(0,0,0)),(36,(0,0,.12)),(48,(0,0,0))],'rotation_euler':[(1,(0.03,0,0)),(24,(-0.03,0,0)),(48,(0.03,0,0))]})
export_asset('bunbelle',['MD_IDLE_LOOP','MD_WALK_LOOP'])
