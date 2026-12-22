import bpy, sys, math, cv2, numpy as np
from mathutils import Vector
names = sys.argv[2:]; T = []
for n in names:
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'/tmp/props/out/{n}.glb'); sc = bpy.context.scene
    ob = [o for o in sc.objects if o.type == 'MESH']; P = [o.matrix_world @ v.co for o in ob for v in o.data.vertices]; lo = Vector([min(p[i] for p in P) for i in range(3)]); hi = Vector([max(p[i] for p in P) for i in range(3)]); c = (lo+hi)/2; r = (hi-lo).length/2
    bpy.ops.mesh.primitive_plane_add(size=r*30, location=(c.x, c.y, lo.z)); m = bpy.data.materials.new('g'); m.use_nodes = True; m.node_tree.nodes['Principled BSDF'].inputs[0].default_value = (.3, .28, .25, 1); bpy.context.object.data.materials.append(m)
    l = bpy.data.lights.new('s', 'SUN'); l.energy = 4; l.angle = .03; s = bpy.data.objects.new('s', l); s.rotation_euler = (.75, .2, .6); sc.collection.objects.link(s); w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.5, .6, .75, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .8
    for a in (.7, 3.6):
        cam = bpy.data.cameras.new('c'); cam.lens = 60; cam.clip_start = .001; co = bpy.data.objects.new('c', cam); sc.collection.objects.link(co); d = Vector((math.sin(a)*.95, -math.cos(a)*.95, .5)).normalized(); co.location = c+d*r*3.9; co.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); sc.camera = co
        sc.render.engine = 'CYCLES'; sc.cycles.samples = 14; sc.cycles.use_denoising = False; sc.render.resolution_x = 460; sc.render.resolution_y = 340; sc.view_settings.view_transform = 'Standard'; sc.render.filepath = '/tmp/props/_v.png'; bpy.ops.render.render(write_still=True); im = cv2.imread('/tmp/props/_v.png'); cv2.putText(im, n, (6, 330), 0, .6, (255, 255, 255), 2); T.append(im)
while len(T) % 4: T.append(T[0]*0)
cv2.imwrite(sys.argv[1], np.vstack([np.hstack(T[i:i+4]) for i in range(0, len(T), 4)]), [1, 90])
