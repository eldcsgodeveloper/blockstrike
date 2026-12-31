import bpy,json,sys,os,math,numpy as np
from mathutils import Matrix,Quaternion,Vector
id=sys.argv[1]; cams=json.loads(sys.argv[2]); bpy.ops.wm.read_factory_settings(use_empty=True); X='/home/claude/ue/'
M=json.load(open(X+'Import6/maps.json'))['materials']; T={}
for d in ('Import2','Import3','Import6','BlockStrikeUE/Import'):
    p=X+d+'/Textures'
    if os.path.isdir(p):
        for f in os.listdir(p): T[f.rsplit('.',1)[0]]=p+'/'+f
def mat(name):
    n=name.split('.')[0]; d=M.get(n); m=bpy.data.materials.new('R_'+n); m.use_nodes=True; nt=m.node_tree; b=nt.nodes['Principled BSDF']; c=d['color'] if d else (.5,.5,.5); b.inputs['Roughness'].default_value=.85
    a=nt.nodes.new('ShaderNodeVertexColor'); mx=nt.nodes.new('ShaderNodeMix'); mx.data_type='RGBA'; mx.blend_type='MULTIPLY'; mx.inputs[0].default_value=1; mx.clamp_result=False
    k=nt.nodes.new('ShaderNodeMix'); k.data_type='RGBA'; k.blend_type='MULTIPLY'; k.inputs[0].default_value=1; k.clamp_result=False; k.inputs[7].default_value=(*c,1)
    if d and d.get('map') in T: t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(T[d['map']],check_existing=True); nt.links.new(t.outputs[0],k.inputs[6])
    else: k.inputs[6].default_value=(1,1,1,1)
    nt.links.new(k.outputs[2],mx.inputs[6]); 
    if d and d['vc']: nt.links.new(a.outputs[0],mx.inputs[7])
    else: mx.inputs[7].default_value=(1,1,1,1)
    o=nt.nodes.new('ShaderNodeObjectInfo'); m2=nt.nodes.new('ShaderNodeMix'); m2.data_type='RGBA'; m2.blend_type='MULTIPLY'; m2.inputs[0].default_value=1; m2.clamp_result=False; nt.links.new(mx.outputs[2],m2.inputs[6]); nt.links.new(o.outputs['Color'],m2.inputs[7]); nt.links.new(m2.outputs[2],b.inputs['Base Color'])
    if d and d['mode']=='translucent': b.inputs['Alpha'].default_value=0.0
    if d and d['mode']=='masked' and d.get('map') in T: nt.links.new(t.outputs[1],b.inputs['Alpha'])
    return m
cache={}
def fix(o):
    for s in o.material_slots:
        if s.material: s.material=cache.setdefault(s.material.name.split('.')[0],None) or cache.__setitem__(s.material.name.split('.')[0],mat(s.material.name)) or cache[s.material.name.split('.')[0]]
def imp(f): b=set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=f); return [o for o in bpy.data.objects if o not in b]
SH=dict(souk=['Import6/Meshes/W_souk_0.glb'],storm=['Import6/Meshes/W_storm_0.glb'],foundry=['fin/out/W_foundry_0.glb'],hanok=['Import2/Meshes/W_hanok_0.glb','Import2/Meshes/W_hanok_1.glb'])[id]+[f'maps17/out/X17_{id}.glb']
J=json.load(open(X+f'BlockStrikeUE/Content/Data/Maps/{id}.json')); S={}
NEED={n for n,_ in J['shell']}
for f in SH:
    for o in imp(X+f):
        if o.type=='MESH':
            if o.name.split('.')[0] in NEED: fix(o)
            else: bpy.data.objects.remove(o)
S={}
for f in ['Kit_0.glb','Props_0.glb','Props_1.glb','Props_2.glb']:
    for o in imp(X+('Import6' if f[0]=='K' else 'Import2')+'/Meshes/'+f):
        if o.type=='MESH': fix(o); S[o.name]=o.data; bpy.data.objects.remove(o)
sw=Matrix(((1,0,0),(0,0,1),(0,1,0))); toB=Matrix(((1,0,0),(0,0,-1),(0,1,0)))   # UE->browser, browser->blender
for n,p in J['props'].items():
    if n not in S: continue
    i=p['i']
    for k in range(0,len(i),13):
        q=Quaternion((i[k+6],i[k+3],i[k+4],i[k+5])).to_matrix(); R=toB@(sw@q@sw)@toB.transposed(); t=toB@(sw@Vector(i[k:k+3])/100); s=i[k+7:k+10]; sc=Matrix.Diagonal((s[0],s[1],s[2]))   # blender axes: x, -z(ue y), y(ue z)
        o=bpy.data.objects.new(n,S[n]); o.matrix_world=Matrix.Translation(t)@(R@sc).to_4x4(); o.color=(*i[k+10:k+13],1); bpy.context.collection.objects.link(o)
sc=bpy.context.scene; sc.render.engine='CYCLES'; sc.cycles.samples=12; sc.cycles.use_denoising=True; sc.cycles.max_bounces=3; sc.render.resolution_x=960; sc.render.resolution_y=540; sc.view_settings.view_transform='AgX'
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.45,.62,.9,1); w.node_tree.nodes['Background'].inputs[1].default_value=.9
l=bpy.data.lights.new('s','SUN'); l.energy=4.2; l.color=(1,.9,.76); l.angle=.01; lo=bpy.data.objects.new('s',l); lo.rotation_euler=(math.radians(48),0,math.radians(40)); bpy.context.collection.objects.link(lo)
cd=bpy.data.cameras.new('c'); cd.lens_unit='FOV'; cd.angle=math.radians(90); c=bpy.data.objects.new('c',cd); bpy.context.collection.objects.link(c); sc.camera=c
for n,(x,y,z,yaw,pitch) in enumerate(cams):   # browser position; yaw 0 looks along -z
    c.location=toB@Vector((x,y,z)); c.rotation_euler=(math.radians(90+pitch),0,math.radians(yaw)); sc.render.filepath=f'{sys.argv[3]}_{n}.png'; bpy.ops.render.render(write_still=True)
