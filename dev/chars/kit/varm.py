import bpy, sys, math, cv2, numpy as np
from mathutils import Vector
R=[]
for n in sys.argv[2:]:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'/tmp/sol/out/{n}.glb'); sc=bpy.context.scene
    for o in list(sc.objects):
        if o.name.startswith('Icosphere'): bpy.data.objects.remove(o)
    l=bpy.data.lights.new('s','SUN'); l.energy=3.6; l.angle=.03; s=bpy.data.objects.new('s',l); s.rotation_euler=(.8,.25,.55); sc.collection.objects.link(s); w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.55,.62,.75,1); w.node_tree.nodes['Background'].inputs[1].default_value=.9
    T=[]
    c=Vector((.55,-.27,1.10))
    for v,d,lens,at in ((Vector((.9,-.25,.45)),.85,60,c),(Vector((-.9,-.5,-.1)),.85,60,c),(Vector((.7,-.2,.9)),.42,60,c),(Vector((.6,-1,.5)),1.7,60,Vector((.42,-.12,1.25)))):
        cam=bpy.data.cameras.new('c'); cam.lens=lens; cam.clip_start=.01; q=bpy.data.objects.new('c',cam); sc.collection.objects.link(q); v=v.normalized(); q.location=at+v*d; q.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler(); sc.camera=q; sc.render.engine='CYCLES'; sc.cycles.samples=16; sc.cycles.use_denoising=False; sc.render.resolution_x=640; sc.render.resolution_y=640; sc.view_settings.view_transform='Standard'; sc.render.filepath='/tmp/sol/_v.png'; bpy.ops.render.render(write_still=True); T.append(cv2.imread('/tmp/sol/_v.png'))
    R.append(np.vstack([np.hstack(T[:2]),np.hstack(T[2:])]))
cv2.imwrite(sys.argv[1],np.vstack(R),[1,90])
