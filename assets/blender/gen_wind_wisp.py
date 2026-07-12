import math, os, sys
sys.path.append(os.path.dirname(__file__))
from common import *
reset(); myst=getmat('mystic', emission=(.1,1,1,1), strength=1.6); teal=getmat('teal', emission=(.0,.5,.55,1), strength=.5); gold=getmat('gold', emission=(1,.7,.1,1), strength=.8)
# bright core with inner glow shell
uv_sphere('glowing_wisp_core',(0,0,1.15),(.26,.26,.26),myst,32,16)
uv_sphere('core_halo',(0,0,1.15),(.34,.34,.34),teal,20,10)
# ONE clean helix ribbon sweeping around the core (overlapping scales = continuous look)
for i in range(34):
    t=i/33; a=t*math.tau*1.6-.8; rad=.62-.26*t
    s=.10-.055*t
    o=uv_sphere('helix_ribbon',(math.cos(a)*rad,math.sin(a)*rad,.42+t*1.35),(s*2.1,s*.55,s*.8),teal,8,4)
    o.rotation_euler=(0,0,a+math.pi/2)  # align flat side along the flow
# sparse golden motes trailing the ribbon
for i in range(6):
    t=i/5; a=t*math.tau*1.6-.8+2.2; rad=.70-.28*t
    uv_sphere('air_mote',(math.cos(a)*rad,math.sin(a)*rad,.5+t*1.25),(.04,.04,.04),gold if i%2 else myst,8,4)
# small dissolving tail below the core
for i in range(4):
    uv_sphere('dissolve_puff',(0.05*math.sin(i*2.2),0.05*math.cos(i*1.8),.32-i*.09),(.09-.02*i,.09-.02*i,.06-.012*i),teal,8,4)
root=bpy.data.objects.new('wind_wisp_motion_root', None); bpy.context.collection.objects.link(root); parent_meshes_to(root)
action(root,'MD_HOVER_LOOP',{'location':[(1,(0,0,0)),(24,(0,0,.18)),(48,(0,0,0))],'rotation_euler':[(1,(0,0,0)),(24,(0,0,math.pi)),(48,(0,0,math.tau))]})
export_asset('wind_wisp',['MD_HOVER_LOOP'])
