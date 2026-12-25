import bpy, sys, math, cv2, numpy as np
from mathutils import Vector
R=[]
for n in sys.argv[2:]:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'/tmp/sol2/out/{n}.glb'); sc=bpy.context.scene
    for o in list(sc.objects):
        if o.name.startswith('Icosphere'): bpy.data.objects.remove(o)
    l=bpy.data.lights.new('s','SUN'); l.energy=3.6; l.angle=.03; s=bpy.data.objects.new('s',l); s.rotation_euler=(.8,.25,.55); sc.collection.objects.link(s); w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.55,.62,.75,1); w.node_tree.nodes['Background'].inputs[1].default_value=.9
    T=[]
    for a,z,d,lens in ((.35,.95,4.2,72),(3.6,.95,4.2,72),(.45,1.5,1.9,62),(.3,1.68,1.15,75)):
        cam=bpy.data.cameras.new('c'); cam.lens=lens; q=bpy.data.objects.new('c',cam); sc.collection.objects.link(q); v=Vector((math.sin(a),-math.cos(a),.08)).normalized(); q.location=Vector((0,-.03,z))+v*d; q.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler(); sc.camera=q; sc.render.engine='CYCLES'; sc.cycles.samples=14; sc.cycles.use_denoising=False; sc.render.resolution_x=460; sc.render.resolution_y=700; sc.view_settings.view_transform='Standard'; sc.render.filepath='/tmp/sol2/_v.png'; bpy.ops.render.render(write_still=True); T.append(cv2.imread('/tmp/sol2/_v.png'))
    R.append(np.hstack(T))
cv2.imwrite(sys.argv[1],np.vstack(R),[1,90])
