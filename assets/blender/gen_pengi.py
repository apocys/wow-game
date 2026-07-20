import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Pengi — frost penguin. Slate-blue back, white front, tiny flippers, frost crystals.
back=getmat('pengi_slate',(0.16,0.24,0.38,1)); front=getmat('pengi_white',(0.94,0.96,0.98,1))
beak=getmat('pengi_beak',(1.0,0.62,0.18,1)); frost=getmat('frost_ice',(0.70,0.90,1.0,1), emission=(.5,.8,1,1), strength=1.2)
dark=getmat('dark')
# --- body: bowling-pin upright ---
uv_sphere('pengi_body',(0,0,.66),(.44,.42,.62),back,32,16)
o=uv_sphere('pengi_front',(0.16,0,.60),(.34,.34,.50),front,24,12)
# --- head merged on top ---
uv_sphere('pengi_head',(0.02,0,1.30),(.30,.29,.27),back,32,16)
uv_sphere('face_patch',(0.20,0,1.28),(.18,.20,.19),front,20,10)
for y in (-.12,.12):
    uv_sphere('dot_eye',(0.26,y,1.36),(.045,.04,.055),dark,12,6)
    uv_sphere('eye_glint',(0.295,y-.01,1.39),(.012,.01,.014),frost,8,4)
cone('pengi_beak',(0.36,0,1.24),.055,.008,.16,beak,4,rot=(0,math.radians(96),0))
# --- flippers ---
for s in (-1,1):
    o=uv_sphere('flipper',(-.04,s*.44,.78),(.10,.05,.30),back,14,7)
    o.rotation_euler=(math.radians(s*16),0,math.radians(s*-8))
# --- feet ---
for y in (-.14,.14):
    uv_sphere('waddle_foot',(0.20,y,.06),(.16,.10,.045),beak,12,6)
# --- tail nub ---
o=uv_sphere('tail_nub',(-.40,0,.24),(.14,.10,.06),back,10,5); o.rotation_euler=(0,math.radians(30),0)
# --- frost crystals: small ice shards orbiting the belly + one crown shard ---
for i,a in enumerate((0.6,2.2,3.9,5.2)):
    x=math.cos(a)*.52; y=math.sin(a)*.52
    cone('frost_shard_'+str(i),(x,y,.50+.12*math.sin(a*2)),.035,.004,.16,frost,4,rot=(math.radians(math.sin(a)*20),math.radians(10),0))
cone('crown_shard',(0.0,0,1.62),.04,.004,.14,frost,4)
# --- snow puff base hint ---
ico('snow_puff',(0.30,-.30,.04),(.10,.08,.03),front,1)
ico('snow_puff',(-.24,.30,.04),(.08,.07,.025),front,1)
arm=add_armature('pengi_armature',[('root',(0,0,.1),(0,0,1.0)),('head',(0,0,1.05),(0.05,0,1.5),'root'),('flip_L',(0,-.4,.9),(-.05,-.55,.5),'root'),('flip_R',(0,.4,.9),(-.05,.55,.5),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.03)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,-.04)),(24,(0,0,.04)),(48,(0,0,-.04))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(.03,0,.05)),(24,(0,0,0)),(36,(-.03,0,.05)),(48,(0,0,0))],'rotation_euler':[(1,(.06,0,.05)),(24,(-.06,0,-.05)),(48,(.06,0,.05))]})
export_asset('pengi',['MD_IDLE_LOOP','MD_WALK_LOOP'])
