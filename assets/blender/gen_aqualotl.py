import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Aqualotl — dew axolotl. Ref: pink/white axolotl concepts, feathery gills.
body=getmat('axo_pink',(0.96,0.66,0.70,1)); belly=getmat('axo_cream',(0.98,0.88,0.86,1))
gill=getmat('gill_coral',(0.98,0.42,0.48,1), emission=(1,.35,.4,1), strength=0.9)
dew=getmat('dew_blue',(0.55,0.85,0.95,1), emission=(.4,.8,1,1), strength=1.4); dark=getmat('dark')
# --- body: long low salamander, belly on ground ---
o=uv_sphere('aqualotl_body',(-.10,0,.38),(.72,.34,.30),body,32,16)
uv_sphere('aqualotl_belly',(0,0,.30),(.58,.30,.22),belly,24,12)
# --- head: wide flat, smiling ---
uv_sphere('aqualotl_head',(0.62,0,.44),(.36,.34,.24),body,32,16)
uv_sphere('wide_smile',(0.88,0,.36),(.16,.20,.08),belly,16,8)
for y in (-.16,.16):
    uv_sphere('bead_eye',(0.82,y,.56),(.05,.045,.055),dark,12,6)
    uv_sphere('eye_glint',(0.855,y-.012,.585),(.014,.012,.016),getmat('mint'),8,4)
# --- external gills: three feathery stalks per side ---
for s in (-1,1):
    for i,(dx,dz,ang) in enumerate([(-.05,.16,55),(0.02,.10,25),(0.08,.02,-5)]):
        base=(0.52+dx,s*.30,.52+dz)
        tip=(0.42+dx-.10,s*(.52+i*.04),.62+dz+.10)
        limb('gill_stalk',base,tip,.035,.012,gill,6)
        ico('gill_frill',tip,(.07,.045,.03),gill,1)
# --- four splayed little legs ---
for x,y in ((.30,-.26),(.30,.26),(-.42,-.26),(-.42,.26)):
    limb('splay_leg',(x,y,.30),(x+.04,y*1.25,.06),.06,.045,body)
    uv_sphere('web_foot',(x+.08,y*1.3,.05),(.09,.08,.04),belly,10,5)
# --- fin tail: tall flat ribbon curling up ---
for i in range(14):
    t=i/13
    x=-.72-.42*t; z=.38+.30*t*t
    o=uv_sphere('fin_tail',(x,0,z),(.10-.05*t,.045,.16-.06*t),body,12,6)
    o.rotation_euler=(0,math.radians(-20*t),0)
# --- dew drops on the back ---
for i,(x,z,s) in enumerate([(-.05,.62,.04),(.22,.58,.032),(-.32,.60,.028)]):
    uv_sphere('dew_drop_'+str(i),(x,0,z),(s,s,s*1.25),dew,10,5)
arm=add_armature('aqualotl_armature',[('root',(0,0,.1),(0,0,.6)),('head',(0.3,0,.45),(0.85,0,.45),'root'),('tail',(-.5,0,.4),(-1.2,0,.65),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.03)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,-.02)),(24,(0,0,.02)),(48,(0,0,-.02))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(.04,0,.02)),(24,(0,0,0)),(36,(-.04,0,.02)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,.05)),(24,(0,0,-.05)),(48,(0,0,.05))]})
export_asset('aqualotl',['MD_IDLE_LOOP','MD_WALK_LOOP'])
