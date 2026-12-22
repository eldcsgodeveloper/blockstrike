# rank insignia: eight medals, each with more on it than the last. python3 ranks.py [names]   (uses the gun workshop's shape tools)
import sys; sys.path.insert(0, '/tmp/props')
from proplib import *
import bpy, math, random
H2 = H
def metal(name, col, rough=.28, met=1., dark=.35, scale=.06, coat=0):
    m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; b = nt.nodes['Principled BSDF']; N, L = nt.nodes.new, nt.links.new
    g = N('ShaderNodeNewGeometry'); n = N('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = 9; n.inputs['Roughness'].default_value = .65; L(g.outputs['Position'], n.inputs['Vector'])
    ao = N('ShaderNodeAmbientOcclusion'); ao.inputs['Distance'].default_value = 9; ao.samples = 8
    r = N('ShaderNodeMapRange'); r.inputs[1].default_value = .35; r.inputs[2].default_value = .7; r.inputs[3].default_value = rough*.75; r.inputs[4].default_value = rough*1.7; L(n.outputs[0], r.inputs[0]); L(r.outputs[0], b.inputs['Roughness'])
    c1 = N('ShaderNodeMix'); c1.data_type = 'RGBA'; c1.inputs[6].default_value = (*[x*dark*.35 for x in H(col)], 1); c1.inputs[7].default_value = (*H(col), 1); p = N('ShaderNodeMapRange'); p.inputs[1].default_value = .35; p.inputs[2].default_value = .95; L(ao.outputs['AO'], p.inputs[0]); L(p.outputs[0], c1.inputs[0]); L(c1.outputs[2], b.inputs['Base Color'])
    b.inputs['Metallic'].default_value = met; b.inputs['Coat Weight'].default_value = coat; b.inputs['Coat Roughness'].default_value = .06
    bu = N('ShaderNodeBump'); bu.inputs['Strength'].default_value = .12; bu.inputs['Distance'].default_value = .6; n2 = N('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value = scale*9; n2.inputs['Detail'].default_value = 6; L(g.outputs['Position'], n2.inputs['Vector']); L(n2.outputs[0], bu.inputs['Height']); L(bu.outputs[0], b.inputs['Normal']); return m
def gem(name, col):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (*H(col), 1); b.inputs['Roughness'].default_value = .12; b.inputs['Metallic'].default_value = .75; b.inputs['Coat Weight'].default_value = .5; b.inputs['Coat Roughness'].default_value = .02; b.inputs['Emission Color'].default_value = (*H(col), 1); b.inputs['Emission Strength'].default_value = .3; return m
P = []
def put(o, m, ang=35): P.append((o, m, ang)); o.data.shade_smooth(); return o
def slab(pts, x0, x1, m, bev=2.4, n=10, seg=3): o = plate(pts, x1-x0, (x0+x1)/2, n); bevel(o, bev, seg, 25); return put(o, m)
def ins(pts, k, dy=0): return [[p[0], p[1]*k, p[2]*k+dy, p[3]*k, p[4]*k+dy] if p[0] == 'q' else [p[0]*k, p[1]*k+dy] for p in pts]
SH = [[-62, 62], ['q', -30, 58, 0, 74], ['q', 30, 58, 62, 62], ['q', 66, -20, 0, -86], ['q', -66, -20, -62, 62]]
CR = [[-58, 50], [-34, 66], [-16, 56], [0, 82], [16, 56], [34, 66], [58, 50], ['q', 62, -24, 0, -96], ['q', -62, -24, -58, 50]]
HX = [[0, 74], [64, 38], [64, -38], [0, -74], [-64, -38], [-64, 38]]
def framed(shape, frame, field, x=0, bev=3.4):
    slab(shape, x-8, x+4, frame, bev); o = plate(ins(shape, .93), 12, x+6); i = plate(ins(shape, .80), 40, x+6); cut(o, i); bevel(o, 1.8, 3, 25); put(o, frame); slab(ins(shape, .81), x-2, x+5, field, .6)
def chev(y, w, th, x, m):
    slab([[-w, y-w*.42], [0, y+w*.18], [w, y-w*.42], [w, y-w*.42-th], [0, y+w*.18-th], [-w, y-w*.42-th]], x, x+6, m, 1.6)
def star(r, x, m, y=0, k=.42, n=5, d=9):
    V = [(0, -(x+d), y)]; F = []
    for i in range(2*n): a = math.pi/2+i*math.pi/n; q = r if i % 2 == 0 else r*k; V.append((q*math.cos(a), -x, y+q*math.sin(a)))
    V.append((0, -(x-1), y))
    for i in range(2*n): F += [[0, 1+i, 1+(i+1) % (2*n)], [2*n+1, 1+(i+1) % (2*n), 1+i]]
    o = mesh(V, F); bevel(o, .5, 2, 10); return P.append((o, m, 12)) or o
def wing(s, n, m, x=-8, L0=60, L1=118, y0=36, a0=8, a1=58, base=40):
    for row, (k, dx, lk) in enumerate(((n, 0, 1), (max(2, n-1), 5, .62))):
        for i in range(k):
            f = i/max(1, k-1); a = math.radians(a0+(a1-a0)*(1-f)); L = (L0+(L1-L0)*(1-f)**.8)*lk; w = 11-2.5*f
            pts = [[0, -w*.55], ['q', L*.6, -w*1.15, L, w*.1], ['q', L*.72, w*.95, L*.3, w*.8], ['q', L*.1, w*.7, 0, w*.5]]
            o = plate(pts, 5, 0, 6); bevel(o, 1.5, 2, 25); ridge = plate([[4, -1], [L*.86, .4], [4, 1.2]], 7.4, 0); bevel(ridge, .5, 1)
            for q in (o, ridge):
                q.data.transform(Matrix.Rotation(-.16, 4, 'X')); q.data.transform(Matrix.Rotation(-a, 4, 'Y')); q.data.transform(Matrix.Translation((base-12, -(x+dx+i*.7), y0-f*46-row*3)))
                if s < 0: q.data.transform(Matrix.Scale(-1, 4, (1, 0, 0))); q.data.flip_normals()
                put(q, m)
def laurel(s, m, R=92, x=-6, n=11, a0=-78, a1=48):
    for i in range(n):
        a = math.radians(a0+(a1-a0)*i/(n-1)); c = Vector((R*math.cos(a), 0, R*math.sin(a)*1.02-4))
        for side in (-1, 1):
            L = 30-i*.7; o = plate([[0, 0], ['q', L*.45, 8.5, L, 0], ['q', L*.45, -8.5, 0, 0]], 4, 0, 6); bevel(o, 1.3, 2, 25); rot = a+math.pi/2+side*.62
            o.data.transform(Matrix.Rotation(.25*side, 4, 'X')); o.data.transform(Matrix.Rotation(-rot, 4, 'Y')); o.data.transform(Matrix.Translation((c.x, -(x+side*1.4), c.z)))
            if s < 0: o.data.transform(Matrix.Scale(-1, 4, (1, 0, 0))); o.data.flip_normals()
            put(o, m)
def rays(n, r0, r1, x, m, w=5, alt=.8):
    for i in range(n):
        a = 2*math.pi*i/n+math.pi/2; q = r1 if i % 2 == 0 else r1*alt; o = plate([[r0, -w], [q, 0], [r0, w]], 6, x); bevel(o, 1.2, 2); o.data.transform(Matrix.Rotation(-a, 4, 'Y')); put(o, m)
def dagger(ang, m, hm, x=8, L=150, y=0):
    n0 = len(P); V = [(0, -(x+5), -L*.52), (0, -(x+6), L*.2), (-9, -x, L*.2), (9, -x, L*.2), (-7.5, -x, -L*.36), (7.5, -x, -L*.36), (0, -(x-4), 0)]
    o = mesh(V, [[1, 2, 4, 0], [1, 0, 5, 3], [2, 6, 4], [3, 5, 6], [4, 6, 0], [5, 0, 6], [2, 1, 6], [1, 3, 6]]); bevel(o, .3, 1); P.append((o, m, 12))
    slab([[-24, L*.2], [24, L*.2], [28, L*.2+5], [22, L*.2+10], [-22, L*.2+10], [-28, L*.2+5]], x-3, x+8, hm, 1.8); t0 = ring([[L*.2+9, 6], [L*.2+20, 7], [L*.2+34, 6], [L*.2+46, 7]], 0, 0, 16, 'v'); t0.data.transform(Matrix.Translation((0, -(x+2), 0))); put(t0, hm)
    for k in range(5): q = ring([[L*.2+13+k*6.5, 7.8], [L*.2+15+k*6.5, 7.8]], 0, 0, 16, 'v'); q.data.transform(Matrix.Translation((0, -(x+2), 0))); put(q, m)
    s0 = ring([[-7, 3], [-5, 8], [0, 10], [5, 8], [7, 3]], 0, 0, 18, 'v'); s0.data.transform(Matrix.Translation((0, -(x+2), L*.2+51))); put(s0, hm)
    for q, _, _ in P[n0:]: q.data.transform(Matrix.Translation((0, 0, y)) @ Matrix.Rotation(math.radians(ang), 4, 'Y'))
def jewel(pts, x, h, m, k=.55):
    n = len(pts); cx, cy = sum(a for a, _ in pts)/n, sum(b for _, b in pts)/n; S = lambda q, z: [(cx+(a-cx)*q, -(x+z), cy+(b-cy)*q) for a, b in pts]; V = S(1, 0)+S(k, h)+S(.9, h*.45)
    F = [[n+i for i in range(n)][::-1]]
    for i in range(n): j = (i+1) % n; F += [[i, j, 2*n+j, 2*n+i], [2*n+i, 2*n+j, n+j], [2*n+i, n+j, n+i]]
    o = mesh(V, F); P.append((o, m, 5)); return o
def rivets(L, r, x, m): [put(ring([[0, r], [r*.5, r*.9], [r*.8, r*.5], [r*.9, .1]], b, x, 14, 'x', a), m, 60) for a, b in L]
def unranked():
    A, B = metal('a', '5c6064', .5), metal('b', '2c2f33', .6); framed(HX, A, B); slab([[-20, -4], [20, -4], [20, 4], [-20, 4]], 4, 9, A, 1.6)
def iron():
    A, B, C = metal('a', '83878c', .46, dark=.5), metal('b', '33363a', .62), metal('c', 'a9adb2', .34); framed(HX, A, B); chev(14, 30, 13, 4, C); rivets([(56*math.sin(k*math.pi/3), 65*math.cos(k*math.pi/3)) for k in range(6)], 4.4, 11, C)
def bronze():
    A, B, C = metal('a', 'b0713c', .32), metal('b', '3a2417', .5), metal('c', 'e0a064', .24); framed(SH, A, B); chev(30, 33, 12, 4, C); chev(4, 33, 12, 4, C); rivets([(-50, 52), (50, 52), (0, -74)], 4.4, 11, C)
def silver():
    A, B, C = metal('a', 'c3cad2', .22), metal('b', '2b3440', .45), metal('c', 'f0f3f6', .16); [wing(s, 4, A, L0=46, L1=84, a1=44) for s in (-1, 1)]; framed(SH, A, B); [chev(38-k*21, 33, 10.5, 4, C) for k in range(3)]; rivets([(-50, 52), (50, 52)], 4.4, 11, C)
def gold():
    A, B, C = metal('a', 'e2ab35', .2), metal('b', '3b2a10', .4), metal('c', 'ffd873', .13); [laurel(s, A) for s in (-1, 1)]; framed(SH, A, B); star(41, 5, C, 2); chev(-38, 26, 8, 4, C)
    slab([[-30, 74], [-22, 98], [-9, 84], [0, 106], [9, 84], [22, 98], [30, 74], ['q', 0, 82, -30, 74]], -6, 4, A, 1.8)
def platinum():
    A, B, C, G = metal('a', 'd3e4e2', .14), metal('b', '0d5a58', .25, .85, coat=.35), metal('c', 'f4fffd', .1), gem('g', '20c9b4'); [wing(s, 6, A, L0=54, L1=112, a1=56) for s in (-1, 1)]; framed(CR, A, B); star(45, 5, C, -2); jewel([(11*math.cos(k*math.pi/3), 11*math.sin(k*math.pi/3)-2) for k in range(6)], 13, 7, G); jewel([(7, 93), (0, 104), (-7, 93), (0, 82)], 2, 6, G); chev(-52, 20, 7, 4, C)
def diamond():
    A, B, C, G = metal('a', 'c9d6e8', .13), metal('b', '10388a', .22, .85, coat=.35), metal('c', 'f5f9ff', .1), gem('g', '2f86ff'); rays(24, 60, 112, -20, A, 5, .84); [wing(s, 7, A, L0=58, L1=128, a1=62) for s in (-1, 1)]; framed(CR, A, B)
    slab([[-37, 24], [-21, 44], [21, 44], [37, 24], [0, -50]], 3, 8, C, 1.4); jewel([(-32, 23), (-19, 39), (19, 39), (32, 23), (0, -42)], 8, 15, G, .58); jewel([(8, 93), (0, 106), (-8, 93), (0, 80)], 2, 7, G); [jewel([(s*50+4, 38), (s*50, 46), (s*50-4, 38), (s*50, 30)], 10, 4, G) for s in (-1, 1)]
def master():
    A, B, C, G, D = metal('a', 'caa75a', .17), metal('b', '4a1690', .2, .85, coat=.35), metal('c', 'f2e9ff', .1), gem('g', 'a44cff'), metal('d', 'b9a8dc', .15); rays(32, 60, 122, -24, A, 4.4, .8); [wing(s, 8, D, L0=60, L1=140, a1=66) for s in (-1, 1)]; [laurel(s, A, 84, -2, 8, -80, -4) for s in (-1, 1)]; framed(CR, A, B); dagger(0, C, A, 8, 142, -6); jewel([(12*math.cos(k*math.pi/4), 12*math.sin(k*math.pi/4)+27) for k in range(8)], 16, 9, G)
    slab([[-40, 78], [-34, 108], [-19, 90], [0, 120], [19, 90], [34, 108], [40, 78], ['q', 0, 90, -40, 78]], -8, 2, A, 1.8); [jewel([(u+5, v), (u, v+7), (u-5, v), (u, v-7)], 2, 5, G) for u, v in ((0, 99), (-28, 93), (28, 93))]
def elite():
    A, B, C, G, D = metal('a', 'ffbd3d', .14), metal('b', '8a0c10', .18, .85, coat=.35), metal('c', 'fff4e0', .08), gem('g', 'ff2a1c'), metal('d', '2b2626', .2); rays(40, 60, 138, -30, A, 4.2, .82); [wing(s, 9, D, -14, 64, 150, a1=70) for s in (-1, 1)]; [wing(s, 6, A, -4, 44, 92, 26, 0, 50, 42) for s in (-1, 1)]; [laurel(s, A, 88, 2, 9, -84, -2) for s in (-1, 1)]
    framed(CR, A, B); dagger(38, C, A, 9, 168, -4); dagger(-38, C, A, 12, 168, -4); star(37, 23, A, -4); jewel([(13*math.cos(k*math.pi/5), 13*math.sin(k*math.pi/5)-4) for k in range(10)], 31, 9, G)
    slab([[-46, 78], [-42, 112], [-24, 92], [0, 130], [24, 92], [42, 112], [46, 78], ['q', 0, 92, -46, 78]], -8, 3, A, 2); [jewel([(u+6, v), (u, v+9), (u-6, v), (u, v-9)], 3, 6, G) for u, v in ((0, 104), (-33, 95), (33, 95))]
def shoot(name, px=512):
    sc = bpy.context.scene; mats = {}
    for o, m, ang in P: o.data.materials.clear(); o.data.materials.append(m); act(o); bpy.ops.object.shade_auto_smooth(angle=math.radians(ang))
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; nt = w.node_tree; b = nt.nodes['Background']; b.inputs[1].default_value = .55; b.inputs[0].default_value = (.35, .4, .5, 1)
    def area(loc, size, e, col=(1, 1, 1)): l = bpy.data.lights.new('a', 'AREA'); l.energy = e; l.size = size; l.color = col; o = bpy.data.objects.new('a', l); o.location = loc; o.rotation_euler = (Vector((0, 0, 0))-Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(o)
    area((-220, -260, 330), 150, 9.0e6, (1, .95, .88)); area((320, -200, 60), 60, 3.0e6, (.7, .82, 1)); area((0, -420, -300), 120, .9e6); area((-60, 200, 260), 200, 5e6, (1, .85, .7)); area((160, -330, 260), 24, 1.6e6)
    cam = bpy.data.cameras.new('c'); cam.type = 'ORTHO'; cam.ortho_scale = 318; cam.clip_end = 5000; co = bpy.data.objects.new('c', cam); co.location = (0, -900, 60); co.rotation_euler = (Vector((0, 0, 20))-Vector((0, -900, 60))).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(co); sc.camera = co
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 48; sc.cycles.use_denoising = False; sc.render.film_transparent = True; sc.render.resolution_x = sc.render.resolution_y = px; sc.view_settings.view_transform = 'Standard'; sc.view_settings.exposure = -.55; sc.render.image_settings.file_format = 'PNG'; sc.render.image_settings.color_mode = 'RGBA'; sc.render.filepath = f'/tmp/ranks/out/{name}.png'; bpy.ops.render.render(write_still=True); print('RANK', name, flush=True)
for n in sys.argv[1:] or 'unranked iron bronze silver gold platinum diamond master elite'.split():
    P.clear(); clear(); bpy.context.scene.world = None
    try: globals()[n](); shoot(n)
    except Exception: import traceback; traceback.print_exc()
