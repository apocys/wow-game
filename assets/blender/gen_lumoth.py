import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Lumoth — glow moth. Dusty violet fuzz body, big glowing wings, lantern antennae.
fuzz=getmat('moth_fuzz',(0.48,0.40,0.58,1)); fuzz2=getmat('moth_fuzz2',(0.66,0.58,0.76,1))
wing=getmat('wing_glow',(0.80,0.75,0.95,1), emission=(.7,.6,1,1), strength=1.0)
wing2=getmat('wing_spot',(0.30,0.90,0.85,1), emission=(.2,1,.9,1), strength=1.6)
dust=getmat('glow_dust',(1.0,0.9,0.5,1), emission=(1,.85,.4,1), strength=1.8); dark=getmat('dark')
# --- body: fuzzy segmented tube, slightly upright ---
o=uv_sphere('lumoth_thorax',(0,0,.78),(.26,.24,.32),fuzz,24,12)
uv_sphere('lumoth_collar',(0.04,0,.98),(.30,.27,.16),fuzz2,20,10)
o=uv_sphere('lumoth_abdomen',(-.16,0,.48),(.22,.20,.34),fuzz,24,12); o.rotation_euler=(0,math.radians(24),0)
uv_sphere('abdomen_tip_glow',(-.30,0,.22),(.10,.09,.12),dust,12,6)
# --- head: round with huge dark eyes ---
uv_sphere('lumoth_head',(0.16,0,1.16),(.18,.17,.16),fuzz2,24,12)
for y in (-.10,.10):
    uv_sphere('compound_eye',(0.26,y,1.18),(.07,.06,.08),dark,12,6)
    uv_sphere('eye_glint',(0.31,y-.012,1.22),(.016,.014,.02),wing2,8,4)
# --- feathered antennae with lantern tips ---
for s in (-1,1):
    a0=(0.14,s*.06,1.30); a1=(0.06,s*.20,1.62); a2=(-.02,s*.30,1.80)
    limb('antenna',a0,a1,.018,.010,fuzz2,5)
    limb('antenna_tip',a1,a2,.010,.004,fuzz2,4)
    uv_sphere('lantern_tip',a2,(.045,.04,.05),dust,10,5)
    for i in range(3):
        t=(i+1)/4
        p=(a0[0]+(a1[0]-a0[0])*t, s*(.06+.14*t), a0[2]+(a1[2]-a0[2])*t)
        limb('feather_barb',p,(p[0]-.06,p[1]+s*.06,p[2]+.03),.008,.002,fuzz2,4)
# --- wings: two big rounded fore + two small hind, glowing spots ---
for s in (-1,1):
    o=uv_sphere('fore_wing',(-.10,s*.52,1.00),(.46,.30,.045),wing,24,12)
    o.rotation_euler=(math.radians(s*14),math.radians(-8),math.radians(s*24))
    uv_sphere('wing_spot',(-.06,s*.58,1.05),(.10,.08,.05),wing2,12,6)
    o=uv_sphere('hind_wing',(-.34,s*.38,.72),(.28,.20,.04),wing,20,10)
    o.rotation_euler=(math.radians(s*20),math.radians(6),math.radians(s*38))
# --- six tiny legs tucked under thorax ---
for s in (-1,1):
    for i,dx in enumerate((.10,0,-.10)):
        limb('tuck_leg',(dx,s*.16,.58),(dx+.06,s*.26,.38),.02,.008,dark,4)
# --- glow dust motes falling below wings ---
for i,(x,y,z,s) in enumerate([(-.20,-.30,.40,.03),(-.05,.35,.34,.025),(-.40,.10,.52,.022),(.10,-.20,.28,.02)]):
    uv_sphere('dust_mote_'+str(i),(x,y,z),(s,s,s),dust,8,4)
arm=add_armature('lumoth_armature',[('root',(0,0,.3),(0,0,1.0)),('wing_L',(0,-.3,.95),(-.3,-.85,1.1),'root'),('wing_R',(0,.3,.95),(-.3,.85,1.1),'root'),('head',(0.1,0,1.0),(0.2,0,1.3),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.07)),(48,(0,0,0))],'rotation_euler':[(1,(0,-.03,0)),(24,(0,.03,0)),(48,(0,-.03,0))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(0,0,.10)),(24,(0,0,.04)),(36,(0,0,.12)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,.03)),(24,(0,0,-.03)),(48,(0,0,.03))]})
export_asset('lumoth',['MD_IDLE_LOOP','MD_WALK_LOOP'])
