import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset()
# Terrapin — root turtle. Mossy shell dome, stubby legs, root-shell fragment.
shell=getmat('shell_moss',(0.24,0.42,0.22,1)); shell2=getmat('shell_rim',(0.45,0.32,0.16,1))
skin=getmat('turtle_skin',(0.55,0.68,0.40,1)); leaf=getmat('leaf'); dark=getmat('dark')
# --- shell: big dome + rim + scute bumps ---
uv_sphere('terrapin_shell',(0,0,.62),(.62,.54,.42),shell,32,16)
torus('shell_rim',(0,0,.44),.56,.09,shell2,seg=28,minseg=8)
for i in range(7):
    a=i/7*2*math.pi
    ico('scute_bump',(math.cos(a)*.30,math.sin(a)*.28,.88),(.11,.11,.06),shell2,1)
ico('crown_scute',(0,0,.98),(.13,.13,.07),shell2,1)
# moss patches + tiny sprout on top
for i,(x,y,s) in enumerate([(-.2,.25,.10),(.25,-.15,.08),(.05,.38,.07)]):
    ico('moss_patch_'+str(i),(x,y,.92),(s,s,.03),leaf,1)
limb('shell_sprout',(0,0,1.02),(0.06,0,1.22),.02,.008,leaf,5)
ico('sprout_leaf',(0.10,0,1.24),(.06,.03,.02),leaf,1)
# --- head: friendly, out front ---
uv_sphere('terrapin_neck',(0.58,0,.50),(.16,.13,.13),skin,16,8)
uv_sphere('terrapin_head',(0.80,0,.56),(.20,.17,.16),skin,24,12)
for y in (-.09,.09):
    uv_sphere('kind_eye',(0.92,y,.62),(.04,.035,.05),dark,10,5)
    uv_sphere('eye_glint',(0.945,y-.01,.64),(.012,.01,.015),getmat('mint'),8,4)
uv_sphere('beak_smile',(0.98,0,.50),(.07,.06,.04),shell2,10,5)
# --- four stubby legs ---
for x,y in ((.36,-.42),(.36,.42),(-.36,-.42),(-.36,.42)):
    limb('stub_leg',(x,y,.42),(x,y*1.05,.10),.11,.09,skin)
    uv_sphere('flat_foot',(x+.03,y*1.05,.08),(.13,.11,.06),skin,12,6)
# --- tail nub ---
uv_sphere('tail_nub',(-.62,0,.42),(.09,.06,.06),skin,10,5)
arm=add_armature('terrapin_armature',[('root',(0,0,.15),(0,0,.85)),('head',(0.45,0,.5),(0.9,0,.6),'root')])
parent_meshes_to(arm)
action(arm,'MD_IDLE_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.02)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,0)),(24,(0.012,0,0.015)),(48,(0,0,0))]})
action(arm,'MD_WALK_LOOP',{'location':[(1,(0,0,0)),(12,(.03,0,.015)),(24,(0,0,0)),(36,(-.03,0,.015)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,.03)),(24,(0,0,-.03)),(48,(0,0,.03))]})
export_asset('terrapin',['MD_IDLE_LOOP','MD_WALK_LOOP'])
