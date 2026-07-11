# Clean/original Blender source script for MorphDeck WoWee sample Purrli.
# No proprietary references or extracted game assets.
import bpy, math
from mathutils import Vector
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
def mat(name, color):
    m=bpy.data.materials.new(name); m.diffuse_color=color; return m
body_mat=mat('purrli_clean_body_teal',(0.12,0.62,0.58,1)); belly_mat=mat('purrli_clean_belly_mint',(0.72,0.96,0.86,1)); eye_mat=mat('purrli_clean_eye_gold',(1,0.82,0.18,1))
def sphere(name, loc, scale, material):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32, ring_count=16, location=loc)
    o=bpy.context.object; o.name=name; o.scale=scale; o.data.materials.append(material); return o
body=sphere('purrli_body',(0,0,0.75),(0.75,0.42,0.45),body_mat)
head=sphere('purrli_head',(0.62,0,1.08),(0.38,0.32,0.32),body_mat)
belly=sphere('purrli_belly',(0.15,-0.01,0.64),(0.45,0.19,0.28),belly_mat)
for y in [-0.18,0.18]:
    sphere('purrli_eye_L' if y>0 else 'purrli_eye_R',(0.9,y,1.16),(0.055,0.04,0.055),eye_mat)
for x in [-0.35,0.35]:
    for y in [-0.23,0.23]: sphere('purrli_paw',(x,y,0.32),(0.15,0.09,0.08),body_mat)
for y in [-0.2,0.2]:
    bpy.ops.mesh.primitive_cone_add(vertices=3, radius1=0.16, radius2=0, depth=0.28, location=(0.58,y,1.38), rotation=(0,0,math.radians(30 if y>0 else -30)))
    bpy.context.object.name='purrli_ear'; bpy.context.object.data.materials.append(body_mat)
bpy.ops.mesh.primitive_torus_add(major_radius=0.29, minor_radius=0.035, location=(-0.72,0,0.92), rotation=(0,math.radians(80),0))
bpy.context.object.name='purrli_curled_tail'; bpy.context.object.data.materials.append(body_mat)
# Armature-like empty motion root for animation tracks.
root=bpy.data.objects.new('MD_ROOT', None); bpy.context.collection.objects.link(root)
for obj in bpy.context.scene.objects:
    if obj.type == 'MESH': obj.parent=root
for action_name, zamp in [('MD_IDLE_LOOP',0.025),('MD_WALK_LOOP',0.06),('MD_POUNCE_START',0.18),('MD_POUNCE_LAND',0.09)]:
    action=bpy.data.actions.new(action_name); root.animation_data_create(); root.animation_data.action=action
    for frame, z in [(1,0),(12,zamp),(24,0)]:
        bpy.context.scene.frame_set(frame); root.location=(0,0,z); root.keyframe_insert(data_path='location', frame=frame)
    root.animation_data.action=None
bpy.ops.object.light_add(type='AREA', location=(2,-3,4)); bpy.context.object.name='preview_key_light'; bpy.context.object.data.energy=350; bpy.context.object.data.size=5
bpy.ops.object.camera_add(location=(3,-4,2.1), rotation=(math.radians(63),0,math.radians(39)))
bpy.context.scene.camera=bpy.context.object
bpy.context.scene.render.engine='BLENDER_EEVEE_NEXT' if 'BLENDER_EEVEE_NEXT' in [i.identifier for i in bpy.types.RenderSettings.bl_rna.properties['engine'].enum_items] else 'BLENDER_EEVEE'
bpy.context.scene.frame_start=1; bpy.context.scene.frame_end=24
