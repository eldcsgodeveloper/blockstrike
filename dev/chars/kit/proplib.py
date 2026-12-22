# Prop workshop: shapes in centimetres with the gun workshop's tools (u along, v up, x across); worn paint, rust, concrete and
# cloth are procedural and get baked to a colour, a surface and a bump picture per prop.
from gunlib import *
import random
T = []
def t(o, mat, ang=35):
    o.data.shade_smooth(); T.append((o, mat, ang)); return o
def clear(): T.clear(); reset()
def bx(u1, u2, v1, v2, x1, x2, mat=None, r=0, seg=2, ang=35):
    o = box(u1, u2, v1, v2, x2-x1, (x1+x2)/2); bevel(o, r, seg)
    return t(o, mat, ang) if mat else o
def dup(o, **k):
    n = o.copy(); n.data = o.data.copy(); bpy.context.scene.collection.objects.link(n); move(n, **k); return n
def tube(pts, r, mat, seg=12):
    """pipe through points (u, v, x)"""
    P = [Vector((a, -c, b)) for a, b, c in pts]; V, F = [], []; up = Vector((.13, .21, 1)).normalized()
    for i, p in enumerate(P):
        d = ((P[min(i+1, len(P)-1)]-p).normalized()+(p-P[max(i-1, 0)]).normalized()).normalized(); a = d.cross(up).normalized(); b = d.cross(a).normalized()
        for k in range(seg): q = 2*math.pi*k/seg; V.append(tuple(p+a*r*math.cos(q)+b*r*math.sin(q)))
    n = len(P)
    for i in range(n-1):
        for k in range(seg): F.append([i*seg+k, i*seg+(k+1) % seg, (i+1)*seg+(k+1) % seg, (i+1)*seg+k])
    return t(mesh(V, F+[list(range(seg)), list(range((n-1)*seg, n*seg))]), mat, 50)
def bolts(L, r, mat, h=1.2, side='x', x=0):
    for a, b in L: t(ring([[0, r], [h, r], [h+.3, r*.7]], b, x, 6, 'x', a), mat, 20)
def chunk(R, sx, sy, sz, n=14):
    me = bpy.data.meshes.new('c'); bm = bmesh.new()
    for _ in range(n): bm.verts.new((R.uniform(-1, 1)*sx/2, R.uniform(-1, 1)*sy/2, R.uniform(-1, 1)*sz/2))
    bmesh.ops.convex_hull(bm, input=bm.verts); 
    for v in [v for v in bm.verts if not v.link_faces]: bm.verts.remove(v)
    bm.to_mesh(me); bm.free(); return link(me, 'c')
def place(o, u, v, x, rx=0, ry=0, rz=0):
    from mathutils import Euler
    o.data.transform(Matrix.Translation((u, -x, v)) @ Euler((rx, ry, rz)).to_matrix().to_4x4()); return o
# ---------- materials: (base, second tone, roughness, metalness, rust, chip colour, chip amount, dirt, bump scale, bump) ----------
H = lambda s: tuple(((int(s[i:i+2], 16)/255+.055)/1.055)**2.4 if int(s[i:i+2], 16) > 10 else int(s[i:i+2], 16)/255/12.92 for i in (0, 2, 4))
MAT = dict(
    paintW=('c9c9c4', 'b4b5b0', .55, .0, .42, '6d6258', .7, .5, .25, .12), paintG=('5c6a52', '4d5945', .6, 0, .45, '6b6256', .7, .5, .25, .12), paintB=('48606f', '3c5160', .55, 0, .42, '76706a', .7, .5, .25, .12),
    paintY=('b8862c', 'a57723', .55, 0, .4, '6a6056', .8, .55, .25, .12), paintR=('7c3428', '6b2b21', .6, 0, .45, '6b6058', .7, .5, .25, .12), cream=('c8bea2', 'b9ae90', .5, 0, .4, '6d6258', .6, .6, .25, .1),
    dark=('34363a', '2b2d30', .55, .5, .3, '77777a', .6, .45, .3, .1), steel=('83868a', '727579', .42, .9, .22, 'b4b6b8', .5, .4, .3, .08), rust=('6e4630', '54331f', .9, .15, .8, '8a5a3c', .3, .5, .35, .3),
    burnt=('2e2a28', '4a3a30', .92, .1, .75, '7b6f66', .35, .4, .3, .3), scale=('4c484a', '5e5552', .75, .5, .5, '7d7a7a', .4, .5, .2, .25), brick=('8a6a52', '6d5140', .95, 0, 0, 'a58a74', .5, .6, .4, .3),
    conc=('9a968c', '86827a', .93, 0, 0, 'b4b0a6', .6, .6, .5, .25), stone=('b9ae98', 'a1967f', .9, 0, 0, 'cfc6b2', .6, .75, .4, .3), redbrick=('8a4a38', '74402f', .95, 0, 0, 'a86a54', .5, .5, .5, .3),
    gravel=('6e675d', '57483f', .97, 0, 0, '8f8a80', .6, .9, .9, .8), burlap=('9a8a66', '85754f', .97, 0, 0, 'a89a78', .3, .8, 1.6, .5), rubber=('1c1c1d', '262626', .92, 0, 0, '3a3a3a', .4, .5, .6, .15), glass=('20282c', '2a3438', .12, .3, 0, '30383c', 0, .3, .1, 0), wood=('6b5138', '55402c', .9, 0, 0, '8a7050', .5, .6, .2, .3),
    slag=('3c3532', '5a4438', .95, .1, .4, '6a5a50', .3, .5, .12, .8), green=('4e5a3a', '46523a', .5, 0, .06, '8a8a80', .6, .4, .4, .05), white=('cfcfc8', 'c0c0b8', .5, 0, .06, '8a8a80', .5, .4, .4, .05), blue=('2f5f96', '2a5588', .5, 0, .04, '8a8a80', .4, .4, .4, .05), alu=('a3a6a8', '94979a', .35, .9, .03, 'c8cacc', .5, .4, .5, .04),
    putty=('b9ab84', 'ad9f78', .8, 0, 0, 'c4b892', .2, .5, .5, .2), tape=('2a2b2c', '333435', .6, 0, 0, '505050', .3, .5, .5, .1), pcb=('24402c', '1e3626', .45, .1, 0, '4a6a50', .3, .4, .5, .05), copper=('9a5a34', '86502f', .4, .8, 0, 'b87850', .4, .3, .5, .05), redw=('8f2a22', '8f2a22', .5, 0, 0, 'a04038', .2, .3, .5, 0), vinyl=('4a3b30', '3f3229', .7, 0, .0, '6a5a4c', .5, .6, .5, .15), water=('3a5a5e', '33524f', .05, 0, 0, '3a5a5e', 0, 0, .1, 0))
CAMO = {}
WEAVE = {}
def material(name, size):
    a, b, ro, me, ru, cc, ch, di, bs, bu = MAT[name]; m = bpy.data.materials.new(name); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); N, L = nt.nodes.new, nt.links.new; k = 1/size  # size: how many cm a pattern step covers
    geo = N('ShaderNodeNewGeometry').outputs['Position']
    def noise(s, d=6, r=.6, vec=None, st=None):
        n = N('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = s; n.inputs['Detail'].default_value = d; n.inputs['Roughness'].default_value = r; v = vec or geo
        if st: q = N('ShaderNodeMapping'); q.inputs['Scale'].default_value = st; L(v, q.inputs['Vector']); v = q.outputs[0]
        L(v, n.inputs['Vector']); return n.outputs[0]
    def mth(op, x, y=0., cl=False):
        n = N('ShaderNodeMath'); n.operation = op; n.use_clamp = cl
        for i, z in ((0, x), (1, y)):
            if isinstance(z, (int, float)): n.inputs[i].default_value = z
            else: L(z, n.inputs[i])
        return n.outputs[0]
    def step(x, lo, hi):
        n = N('ShaderNodeMapRange'); n.interpolation_type = 'SMOOTHSTEP'; L(x, n.inputs[0]); n.inputs[1].default_value = lo; n.inputs[2].default_value = hi; return n.outputs[0]
    def mix(f, x, y):
        n = N('ShaderNodeMix'); n.data_type = 'RGBA'; 
        for i, z in ((0, f), (6, x), (7, y)):
            if isinstance(z, tuple): n.inputs[i].default_value = (*z, 1)
            elif isinstance(z, (int, float)): n.inputs[i].default_value = z
            else: L(z, n.inputs[i])
        return n.outputs[2]
    def ao(d, ins=False): n = N('ShaderNodeAmbientOcclusion'); n.samples = 8; n.inputs['Distance'].default_value = d; n.inside = ins; return n.outputs['AO']
    A, E = ao(size*1.6), ao(size*.09, True); big, fine = noise(.9*k, 8), noise(9*k, 8, .7); drip = noise(1.6*k, 7, .7, None, (3.4, 3.4, .2))
    edge = mth('MULTIPLY', step(mth('ADD', mth('SUBTRACT', 1., E), mth('MULTIPLY', mth('SUBTRACT', fine, .5), .7)), .17, .27), ch, True)
    rf = mth('ADD', mth('ADD', mth('MULTIPLY', big, .45), mth('MULTIPLY', drip, .55)), mth('ADD', mth('MULTIPLY', mth('SUBTRACT', 1., A), .28), mth('MULTIPLY', mth('SUBTRACT', fine, .5), .3)))
    rm = step(rf, .80-ru*.5, .86-ru*.5) if ru else 0.
    col = mix(step(big, .35, .65), H(a), H(b))
    for q, (c, sc_, th, st_) in enumerate(CAMO.get(name, ())):   # layered blotches, broken up at the edges
        z = N('ShaderNodeMapping'); z.inputs['Location'].default_value = (q*37.1, q*11.3, q*23.7); L(geo, z.inputs['Vector']); w = noise(1/sc_, 5, .62, z.outputs[0], st_); col = mix(step(w, th, th+.018), col, H(c))
    col = mix(edge, col, H(cc)); 
    
    if ru: col = mix(rm, col, mix(step(fine, .35, .68), H('4a2616'), H('9a5a30')))
    dm = mth('MULTIPLY', step(mth('ADD', A, mth('MULTIPLY', mth('SUBTRACT', big, .5), .5)), 1.02, .5), di, True); col = mix(dm, col, mix(.25, H('2c261f'), H('6a5c48')))
    sep = mix(mth('ADD', mth('MULTIPLY', mth('SUBTRACT', 1., A), .55), 0.), col, (0.02, 0.018, 0.015))          # some contact shade stays in the colour
    rgh = mth('ADD', mth('ADD', ro, mth('MULTIPLY', mth('SUBTRACT', fine, .5), .25)), mth('ADD', mth('MULTIPLY', rm, .35 if ru else 0.), mth('MULTIPLY', dm, .25)), True)
    met = mth('MULTIPLY', me, mth('SUBTRACT', 1., mth('MAXIMUM', rm, dm)), True)
    orm = N('ShaderNodeCombineColor'); L(A, orm.inputs[0]); L(rgh, orm.inputs[1]); L(met, orm.inputs[2])
    em, out, bs_ = N('ShaderNodeEmission'), N('ShaderNodeOutputMaterial'), N('ShaderNodeBsdfPrincipled'); bp = N('ShaderNodeBump'); bp.inputs['Strength'].default_value = min(1, bu*1.6); bp.inputs['Distance'].default_value = size*.02
    hgt = noise(9*k*max(1, bs*2), 6, .7); L(mth('SUBTRACT', mth('ADD', hgt, 0.), mth('MULTIPLY', rm, -.35 if ru else 0.)), bp.inputs['Height']); L(bp.outputs[0], bs_.inputs['Normal'])
    if name in WEAVE:
        bp.inputs['Distance'].default_value = .035; bp.inputs['Strength'].default_value = 1.0
    im = N('ShaderNodeTexImage'); nt.nodes.active = im; m['x'] = 1
    return m, dict(nt=nt, em=em, out=out, bsdf=bs_, col=sep, orm=orm.outputs[0], im=im)
def finish(name, px=1024, tris=4000, size=60, samples=5, q=84, ground=True):
    import cv2; objs, mats = [], {}
    for o, mat, ang in T:
        if mat not in mats: mats[mat] = material(mat, size)
        o.data.materials.clear(); o.data.materials.append(mats[mat][0]); act(o); bpy.ops.object.shade_auto_smooth(angle=math.radians(ang))
        for md in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=md.name)
        objs.append(o)
    for z in bpy.context.selected_objects: z.select_set(False)
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]; bpy.ops.object.join(); J = bpy.context.view_layer.objects.active; J.name = name; full = sum(len(p.vertices)-2 for p in J.data.polygons)
    if full > tris*1.1: mod(J, 'TRIANGULATE'); mod(J, 'DECIMATE', ratio=tris/full)
    act(J); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.003, area_weight=.3, margin_method='FRACTION'); bpy.ops.object.mode_set(mode='OBJECT')
    if ground: bpy.ops.mesh.primitive_plane_add(size=5000, location=(0, 0, min(v.co.z for v in J.data.vertices)-.5))
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = samples; sc.cycles.use_denoising = False; sc.render.bake.margin = 8; sc.cycles.device = 'CPU'; res = {}
    for kind in ('col', 'orm', 'nor'):
        img = bpy.data.images.new(kind, px, px, float_buffer=False, is_data=kind != 'col')
        for m, d in mats.values():
            nt = d['nt']; d['im'].image = img; nt.nodes.active = d['im']
            for l in list(d['out'].inputs[0].links): nt.links.remove(l)
            if kind == 'nor': nt.links.new(d['bsdf'].outputs[0], d['out'].inputs[0])
            else: 
                for l in list(d['em'].inputs[0].links): nt.links.remove(l)
                nt.links.new(d[kind], d['em'].inputs[0]); nt.links.new(d['em'].outputs[0], d['out'].inputs[0])
        act(J); bpy.ops.object.bake(type='NORMAL' if kind == 'nor' else 'EMIT'); a = (np.array(img.pixels[:], np.float32).reshape(px, px, 4)[::-1, :, :3]*255+.5).clip(0, 255).astype(np.uint8)
        if kind != 'nor': a = cv2.bilateralFilter(a, 5, 14, 2)
        p = f'/tmp/props/out/{name}_{kind}.png'; cv2.imwrite(p, a[..., ::-1]); res[kind] = p
    F = bpy.data.materials.new(name); F.use_nodes = True; nt = F.node_tree; b = nt.nodes['Principled BSDF']; J.data.materials.clear(); J.data.materials.append(F)
    for p in J.data.polygons: p.material_index = 0
    def tex(k): n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(res[k]); n.image.colorspace_settings.name = 'sRGB' if k == 'col' else 'Non-Color'; return n.outputs[0]
    nt.links.new(tex('col'), b.inputs['Base Color']); s = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(tex('orm'), s.inputs[0]); nt.links.new(s.outputs[1], b.inputs['Roughness']); nt.links.new(s.outputs[2], b.inputs['Metallic']); nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(tex('nor'), nm.inputs[1]); nt.links.new(nm.outputs[0], b.inputs['Normal'])
    J.data.transform(Matrix.Scale(.01, 4)); act(J)
    bpy.ops.export_scene.gltf(filepath=f'/tmp/props/out/{name}.glb', use_selection=True, export_format='GLB', export_image_format='WEBP', export_image_quality=q, export_tangents=False, export_animations=False, export_yup=True)
    d = [max(v.co[i] for v in J.data.vertices)-min(v.co[i] for v in J.data.vertices) for i in range(3)]
    print('PROP', name, 'tris', sum(len(p.vertices)-2 for p in J.data.polygons), 'of', full, 'size', [round(z, 2) for z in d], os.path.getsize(f'/tmp/props/out/{name}.glb')//1024, 'KB', flush=True)
