import bpy, math, os, json
ROOT=os.path.abspath(os.path.join(os.path.dirname(__file__), '../..'))
ASSET_DIR=os.path.join(ROOT,'dist','assets')
PREVIEW_DIR=os.path.join(ROOT,'dist','previews')
os.makedirs(ASSET_DIR, exist_ok=True); os.makedirs(PREVIEW_DIR, exist_ok=True)

def reset():
    bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete()
    bpy.context.scene.frame_start=1; bpy.context.scene.frame_end=48; bpy.context.scene.render.fps=24

def mat(name, color, rough=0.85, emission=None, strength=0):
    m=bpy.data.materials.new(name); m.diffuse_color=color
    m.use_nodes=True
    bsdf=m.node_tree.nodes.get('Principled BSDF')
    if bsdf:
        if 'Base Color' in bsdf.inputs: bsdf.inputs['Base Color'].default_value=color
        if 'Roughness' in bsdf.inputs: bsdf.inputs['Roughness'].default_value=rough
        if emission:
            if 'Emission Color' in bsdf.inputs: bsdf.inputs['Emission Color'].default_value=emission
            if 'Emission Strength' in bsdf.inputs: bsdf.inputs['Emission Strength'].default_value=strength
    return m
PALETTE={'bark':(0.36,0.20,0.10,1),'bark2':(0.52,0.31,0.15,1),'leaf':(0.18,0.50,0.22,1),'leaf2':(0.08,0.36,0.20,1),'teal':(0.10,0.62,0.62,1),'mint':(0.55,0.96,0.82,1),'gold':(1.0,0.72,0.16,1),'amber':(1.0,0.50,0.10,1),'stone':(0.42,0.47,0.50,1),'stone2':(0.28,0.34,0.38,1),'mystic':(0.16,0.92,0.92,1),'purple':(0.40,0.25,0.76,1),'mush':(0.78,0.20,0.17,1),'cream':(0.86,0.72,0.48,1),'dark':(0.04,0.08,0.09,1)}
M={}
def getmat(k, color=None, **kw):
    if k not in M: M[k]=mat('md_'+k, color or PALETTE.get(k,(1,1,1,1)), **kw)
    return M[k]
def uv_sphere(name, loc, scale, material, seg=24, rings=12):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg, ring_count=rings, location=loc)
    o=bpy.context.object; o.name=name; o.scale=scale; o.data.materials.append(material); bpy.ops.object.shade_smooth(); return o
def ico(name, loc, scale, material, sub=2):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=sub, radius=1, location=loc)
    o=bpy.context.object; o.name=name; o.scale=scale; o.data.materials.append(material); return o
def cube(name, loc, scale, material, rot=(0,0,0)):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc, rotation=rot)
    o=bpy.context.object; o.name=name; o.dimensions=scale; bpy.ops.object.transform_apply(location=False, rotation=False, scale=True); o.data.materials.append(material)
    be=o.modifiers.new('soft_bevel','BEVEL'); be.width=0.035; be.segments=1; o.modifiers.new('chunky_weighted_normals','WEIGHTED_NORMAL'); return o
def cyl(name, loc, radius, depth, material, vertices=12, rot=(0,0,0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=loc, rotation=rot)
    o=bpy.context.object; o.name=name; o.data.materials.append(material); o.modifiers.new('weighted_normals','WEIGHTED_NORMAL'); return o
def cone(name, loc, r1, r2, depth, material, vertices=12, rot=(0,0,0)):
    bpy.ops.mesh.primitive_cone_add(vertices=vertices, radius1=r1, radius2=r2, depth=depth, location=loc, rotation=rot)
    o=bpy.context.object; o.name=name; o.data.materials.append(material); o.modifiers.new('weighted_normals','WEIGHTED_NORMAL'); return o
def torus(name, loc, major, minor, material, seg=32, minseg=8, rot=(0,0,0)):
    bpy.ops.mesh.primitive_torus_add(major_segments=seg, minor_segments=minseg, major_radius=major, minor_radius=minor, location=loc, rotation=rot)
    o=bpy.context.object; o.name=name; o.data.materials.append(material); return o
def limb(name, p1, p2, r1, r2, material, vertices=8):
    """Tapered segment exactly spanning p1->p2 (guaranteed connected joints)."""
    import mathutils
    v1=mathutils.Vector(p1); v2=mathutils.Vector(p2); d=v2-v1; L=d.length
    mid=(v1+v2)/2
    bpy.ops.mesh.primitive_cone_add(vertices=vertices, radius1=r1, radius2=r2, depth=L, location=mid)
    o=bpy.context.object; o.name=name
    o.rotation_euler=d.to_track_quat('Z','Y').to_euler()
    o.data.materials.append(material); o.modifiers.new('weighted_normals','WEIGHTED_NORMAL'); return o

def add_armature(name, bones):
    bpy.ops.object.armature_add(enter_editmode=True, location=(0,0,0)); arm=bpy.context.object; arm.name=name; arm.data.name=name+'_data'
    eb=arm.data.edit_bones; base=eb[0]; base.name=bones[0][0]; base.head=bones[0][1]; base.tail=bones[0][2]
    for spec in bones[1:]:
        bname, head, tail, parent=spec; b=eb.new(bname); b.head=head; b.tail=tail
        if parent: b.parent=eb[parent]
    bpy.ops.object.mode_set(mode='OBJECT'); return arm
def parent_meshes_to(obj):
    for o in list(bpy.context.scene.objects):
        if o.type=='MESH': o.parent=obj
def action(obj, name, tracks):
    obj.animation_data_create(); act=bpy.data.actions.new(name); obj.animation_data.action=act
    for data, frames in tracks.items():
        for f,v in frames:
            bpy.context.scene.frame_set(f); setattr(obj, data, v); obj.keyframe_insert(data_path=data, frame=f)
    # Blender 5.x slotted actions: fcurves live in layer strips' channelbags
    fcurves=[]
    if hasattr(act,'fcurves') and len(getattr(act,'fcurves',[]))>0:
        fcurves=list(act.fcurves)
    else:
        for layer in act.layers:
            for strip in layer.strips:
                for cb in strip.channelbags: fcurves.extend(cb.fcurves)
    for fc in fcurves:
        fc.modifiers.new(type='CYCLES')
        for kp in fc.keyframe_points: kp.interpolation='SINE'
    obj.animation_data.action=None; return act
def scene_bounds():
    import mathutils
    lo=[1e9]*3; hi=[-1e9]*3
    for o in bpy.context.scene.objects:
        if o.type!='MESH' or o.name.startswith('preview_'): continue
        for c in o.bound_box:
            w=o.matrix_world @ mathutils.Vector(c)
            for i in range(3): lo[i]=min(lo[i],w[i]); hi[i]=max(hi[i],w[i])
    return lo,hi

def setup_preview(name):
    import mathutils
    lo,hi=scene_bounds()
    cx,cy,cz=[(lo[i]+hi[i])/2 for i in range(3)]
    radius=math.sqrt((hi[0]-lo[0])**2+(hi[1]-lo[1])**2+(hi[2]-lo[2])**2)/2 or 1
    dist=radius*2.75
    bpy.ops.object.light_add(type='SUN', location=(0,0,10), rotation=(math.radians(50),math.radians(15),math.radians(35)))
    l=bpy.context.object; l.name='preview_key_sun'; l.data.energy=3.2; l.data.angle=math.radians(20)
    bpy.ops.object.light_add(type='AREA', location=(cx-radius*2.2,cy-radius*2.6,cz+radius*2.4)); lf=bpy.context.object; lf.name='preview_fill'; lf.data.energy=280*radius*radius; lf.data.size=radius*3.2
    bpy.ops.object.light_add(type='POINT', location=(cx+radius*1.8,cy+radius*1.6,cz+radius*1.4)); l2=bpy.context.object; l2.name='preview_rim'; l2.data.energy=90*radius*radius; l2.data.color=(0.3,1,0.95)
    cam_loc=mathutils.Vector((cx+dist*0.72,cy-dist*0.72,cz+dist*0.42))
    direction=mathutils.Vector((cx,cy,cz))-cam_loc
    rot=direction.to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.camera_add(location=cam_loc, rotation=rot); cam=bpy.context.object; cam.name='preview_cam'
    cam.data.lens=42; bpy.context.scene.camera=cam
    bpy.context.scene.render.engine='BLENDER_EEVEE'
    try: bpy.context.scene.eevee.taa_render_samples=64
    except Exception: pass
    bpy.context.scene.render.resolution_x=1200; bpy.context.scene.render.resolution_y=900
    bpy.context.scene.view_settings.view_transform='Filmic'; bpy.context.scene.view_settings.look='Medium High Contrast'
    if bpy.context.scene.world is None: bpy.context.scene.world=bpy.data.worlds.new('preview_world')
    bpy.context.scene.world.use_nodes=True
    bg=bpy.context.scene.world.node_tree.nodes.get('Background')
    if bg: bg.inputs[0].default_value=(0.045,0.06,0.07,1); bg.inputs[1].default_value=1.0
    cyl('preview_plinth',(cx,cy,lo[2]-0.05),radius*1.5,0.08,getmat('dark'),vertices=48)
def tris():
    deps=bpy.context.evaluated_depsgraph_get(); total=0
    for o in bpy.context.scene.objects:
        if o.type=='MESH' and not o.name.startswith('preview_'):
            eo=o.evaluated_get(deps); me=eo.to_mesh(); total += sum(max(1,len(p.vertices)-2) for p in me.polygons); eo.to_mesh_clear()
    return total
def export_asset(name, anims=()):
    setup_preview(name); preview=os.path.join(PREVIEW_DIR,name+'.png'); bpy.context.scene.render.filepath=preview; bpy.ops.render.render(write_still=True)
    for o in list(bpy.context.scene.objects):
        if o.name.startswith('preview_plinth') or o.name.startswith('preview_key') or o.name=='mystic_rim' or o.type in {'CAMERA','LIGHT'}: bpy.data.objects.remove(o, do_unlink=True)
    out=os.path.join(ASSET_DIR,name+'.glb'); bpy.ops.export_scene.gltf(filepath=out, export_format='GLB', export_animations=True, export_apply=True)
    meta={'asset':name,'tris':tris(),'animations':list(anims),'preview':'dist/previews/'+name+'.png','glb':'dist/assets/'+name+'.glb'}
    with open(os.path.join(ASSET_DIR,name+'.meta.json'),'w') as f: json.dump(meta,f,indent=2)
    print(json.dumps(meta))
