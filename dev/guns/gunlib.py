# Gun workshop: parts are built in millimetres, u along the gun from the butt, v up from the bore, x to the shooter's right.
# In Blender X = u, Y = -x, Z = v. Every part carries a material name and flags (skin / mag / bolt) for the game.
import bpy, bmesh, math, json, struct, os, sys
import numpy as np
from mathutils import Vector, Matrix
PARTS = []
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True); PARTS.clear()
def link(me, name):
    o = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(o); return o
def act(o):
    for q in bpy.context.selected_objects: q.select_set(False)
    o.select_set(True); bpy.context.view_layer.objects.active = o
def mod(o, t, **k):
    m = o.modifiers.new(t, t)
    for a, b in k.items(): setattr(m, a, b)
    act(o); bpy.ops.object.modifier_apply(modifier=m.name); return o
def mesh(verts, faces, name='p'):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.validate(); o = link(me, name)
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); return o
def curve(pts, n=10):
    """outline: [u,v] corners and ['q', cu, cv, u, v] quadratic curves"""
    out = []
    for p in pts:
        if p[0] == 'q':
            a = out[-1]; c = (p[1], p[2]); b = (p[3], p[4])
            for i in range(1, n + 1): t = i / n; out.append(((1-t)**2*a[0]+2*t*(1-t)*c[0]+t*t*b[0], (1-t)**2*a[1]+2*t*(1-t)*c[1]+t*t*b[1]))
        else: out.append(tuple(p))
    r = [out[0]]
    for p in out[1:]:
        if math.dist(p, r[-1]) > .02: r.append(p)
    if math.dist(r[0], r[-1]) < .02: r.pop()
    return r
def plate(pts, w, x=0, n=10):
    P = curve(pts, n); N = len(P); y = -x
    v = [(a, y - w/2, b) for a, b in P] + [(a, y + w/2, b) for a, b in P]
    return mesh(v, [list(range(N)), list(range(2*N-1, N-1, -1))] + [[i, (i+1) % N, N + (i+1) % N, N + i] for i in range(N)])
def bevel(o, r, seg=2, ang=32):
    if r <= 0: return o
    return mod(o, 'BEVEL', width=r, segments=seg, limit_method='ANGLE', angle_limit=math.radians(ang), use_clamp_overlap=True, miter_outer='MITER_ARC')
def cut(o, *tools, op='DIFFERENCE'):
    for t in tools:
        m = o.modifiers.new('b', 'BOOLEAN'); m.operation = op; m.object = t; m.solver = 'EXACT'; act(o); bpy.ops.object.modifier_apply(modifier='b'); bpy.data.objects.remove(t)
    return o
def add(o, *t): return cut(o, *t, op='UNION')
def ring(prof, v=0, x=0, seg=40, axis='u', at=0):
    """turned part: prof [[along, radius], ...]. axis u: along the bore; axis x: across; axis v: upright at u=at"""
    V, F = [], []; n = len(prof)
    for a, r in prof:
        for k in range(seg):
            t = 2*math.pi*k/seg; c, s = max(r, .01)*math.cos(t), max(r, .01)*math.sin(t)
            V.append((a, -x + c, v + s) if axis == 'u' else (at + c, -(x + a), v + s) if axis == 'x' else (at + c, -x + s, v + a))
    for i in range(n-1):
        for k in range(seg): F.append([i*seg+k, i*seg+(k+1) % seg, (i+1)*seg+(k+1) % seg, (i+1)*seg+k])
    if prof[0] != prof[-1]: F += [list(range(seg)), list(range((n-1)*seg, n*seg))]
    return mesh(V, F)
def rod(a, b, r, v=0, x=0, seg=32, axis='u', at=0, ch=.6):
    ch = min(ch, r*.4, abs(b-a)*.3); return ring([[a, r-ch], [a+ch, r], [b-ch, r], [b, r-ch]], v, x, seg, axis, at)
def box(u1, u2, v1, v2, w, x=0): return plate([[u1, v1], [u2, v1], [u2, v2], [u1, v2]], w, x)
def slot(u1, u2, v, h, w, x=0):
    r = h/2; P = [(u1+r+r*math.cos(a), v+r*math.sin(a)) for a in np.linspace(math.pi/2, 3*math.pi/2, 9)] + [(u2-r+r*math.cos(a), v+r*math.sin(a)) for a in np.linspace(-math.pi/2, math.pi/2, 9)]; return plate(P, w, x)
def sweep(sec, seg=40, steps=6):
    """organic part: sections (u, v, tilt deg, half height, half width, squareness[, bottom squareness]) joined smoothly"""
    S = np.array([list(s) + ([s[5]] if len(s) == 6 else []) for s in sec], float); R = []
    for i in range(len(S)-1):
        p0, p1, p2, p3 = S[max(i-1, 0)], S[i], S[i+1], S[min(i+2, len(S)-1)]
        for k in range(steps):
            t = k/steps; R.append(.5*((2*p1)+(-p0+p2)*t+(2*p0-5*p1+4*p2-p3)*t*t+(-p0+3*p1-3*p2+p3)*t**3))
    R.append(S[-1]); V, F = [], []
    for u, v, tl, h, w, nt, nb in R:
        a = math.radians(tl); du, dv = -math.sin(a), math.cos(a)
        for k in range(seg):
            t = 2*math.pi*k/seg; c, s = math.cos(t), math.sin(t); n = nt if s > 0 else nb; q = lambda z: math.copysign(abs(z)**(2/n), z); V.append((u+du*h*q(s), w*q(c), v+dv*h*q(s)))
    m = len(R)
    for i in range(m-1):
        for k in range(seg): F.append([i*seg+k, i*seg+(k+1) % seg, (i+1)*seg+(k+1) % seg, (i+1)*seg+k])
    return mesh(V, F + [list(range(seg)), list(range((m-1)*seg, m*seg))])
def sculpt(o, voxel=1.6, smooth=8, keep=None):
    """melt joined shapes into one moulded piece"""
    o.data.remesh_voxel_size = voxel; act(o); bpy.ops.object.voxel_remesh(); mod(o, 'SMOOTH', factor=.5, iterations=smooth)
    if keep: n = len(o.data.polygons)*2; mod(o, 'DECIMATE', ratio=min(1, keep/n))
    return o
def pillow(pts, w, r, n=2.4, vox=1.0, keep=7000, x=0, q=10, scale=None):
    """a moulded part: full w wide inside, rounding away over the last r mm to its outline. n: 2 is a true round, more is flatter in the middle. scale(u, v): how much of the width is left there"""
    import cv2; from skimage.measure import marching_cubes
    P = np.array(curve(pts, q), float); lo = P.min(0)-3; hi = P.max(0)+3; U = np.arange(lo[0], hi[0]+vox, vox); Vv = np.arange(lo[1], hi[1]+vox, vox); X = np.arange(-w/2-3, w/2+3+vox, vox)
    A, B = P, np.roll(P, -1, 0); g = np.stack(np.meshgrid(U, Vv, indexing='ij'), -1); d = np.full(g.shape[:2], 1e9); inside = np.zeros(g.shape[:2], bool)
    for a, b in zip(A, B):
        e = b-a; t = np.clip(((g-a)@e)/max(1e-9, e@e), 0, 1); d = np.minimum(d, np.linalg.norm(g-a-t[..., None]*e, axis=-1)); c = (a[1] > g[..., 1]) != (b[1] > g[..., 1])
        if a[1] != b[1]: inside ^= c & (g[..., 0] < (b[0]-a[0])*(g[..., 1]-a[1])/(b[1]-a[1])+a[0])
    d = np.where(inside, d, -d); d = cv2.GaussianBlur(d.astype(np.float32), (0, 0), 1.1/vox); e = np.clip((r-d)/r, 0, None); hw = w/2*(scale(g[..., 0], g[..., 1]) if scale else np.ones(d.shape))
    f = 1-(e[..., None]**n+(np.abs(X)/hw[..., None])**n)**(1/n)
    v, F, *_ = marching_cubes(f, 0); o = mesh([(lo[0]+p[0]*vox, -(X[0]+p[2]*vox)-x, lo[1]+p[1]*vox) for p in v], [list(map(int, t)) for t in F]); mod(o, 'SMOOTH', factor=.5, iterations=3)
    k = len(o.data.polygons); return mod(o, 'DECIMATE', ratio=keep/k) if k > keep else o
def move(o, u=0, v=0, x=0, rot=None, at=(0, 0, 0)):
    if rot: # degrees about the x (across), v, u axes through point at=(u,v,x)
        c = Vector((at[0], -at[2], at[1])); M = Matrix.Translation(c) @ Matrix.Rotation(math.radians(-rot[0]), 4, 'Y') @ Matrix.Rotation(math.radians(rot[1]), 4, 'Z') @ Matrix.Rotation(math.radians(rot[2]), 4, 'X') @ Matrix.Translation(-c); o.data.transform(M)
    o.data.transform(Matrix.Translation((u, -x, v))); return o
def tag(o, mat, flags='', ang=38):
    o.data.shade_smooth(); mod(o, 'TRIANGULATE', quad_method='BEAUTY'); PARTS.append((o, mat, flags, ang)); return o
def both(f, *a, **k):
    for s in (-1, 1): f(s, *a, **k)
def narrow(o, f):
    """thins a part across: f(u, v) = how much of its width is left there"""
    for p in o.data.vertices: p.co.y *= f(p.co.x, p.co.z)
    return o
ease = lambda a, b, t: (lambda q: q*q*(3-2*q))(min(1., max(0., (t-a)/(b-a))))
def dice(o, u):
    """splits long faces at each u, so a part can be bent or thinned"""
    bm = bmesh.new(); bm.from_mesh(o.data)
    for c in u: bmesh.ops.bisect_plane(bm, geom=bm.verts[:]+bm.edges[:]+bm.faces[:], plane_co=(c, 0, 0), plane_no=(1, 0, 0))
    bm.to_mesh(o.data); bm.free(); return o
def diceV(o, v):
    bm = bmesh.new(); bm.from_mesh(o.data)
    for c in v: bmesh.ops.bisect_plane(bm, geom=bm.verts[:]+bm.edges[:]+bm.faces[:], plane_co=(0, 0, c), plane_no=(0, 0, 1))
    bm.to_mesh(o.data); bm.free(); return o
def screw(u, v, side, r=3.5, x=0, kind='slot', mat='steel', h=1.4, axis='x'):
    o = ring([[0, r], [h-.4, r], [h, r-.4]], v, x, 20, 'x', u) if side > 0 else ring([[-h, r-.4], [-h+.4, r], [0, r]], v, x, 20, 'x', u)
    t = plate([[u-r*1.2, v-.45], [u+r*1.2, v-.45], [u+r*1.2, v+.45], [u-r*1.2, v+.45]], 1.6, x+side*h) if kind == 'slot' else ring([[-1, r*.55], [1, r*.55]], v, x+side*h, 6, 'x', u)
    if kind == 'pin': bpy.data.objects.remove(t)
    else:
        if kind == 'slot': move(t, rot=((u*37) % 180, 0, 0), at=(u, v, 0))
        cut(o, t)
    return tag(o, mat)
def knurl(a, b, r, n, v=0, x=0, axis='u', at=0, d=.7):
    """grooved knob: seg teeth round the edge"""
    seg = n*4; o = ring([[a, r-1.2], [a+1, r], [b-1, r], [b, r-1.2]], v, x, seg, axis, at)
    c = Vector((0, -x, v)) if axis == 'u' else Vector((at, 0, v)) if axis == 'x' else Vector((at, -x, 0))
    for i, p in enumerate(o.data.vertices):
        q = p.co - c; ax = 0 if axis == 'u' else 1 if axis == 'x' else 2; q[ax] = 0; L = q.length
        if L > r-.4 and L > .1:
            t = math.atan2(*[q[k] for k in range(3) if k != ax]); p.co -= q/L*(d if math.cos(t*n) < 0 else 0)
    return o
FONT = '/home/claude/ue/BlockStrikeUE/Content/Data/Fonts/Barlow_600SemiBold.ttf'
def letters(txt, u, v, size, side, face, depth=.35, out=False, rot=0):
    """raised letters as a solid, standing across the side of a part at x = side*face; read along the gun from the side they are on. u, v: the middle"""
    c = bpy.data.curves.new('t', 'FONT'); c.body = txt; c.size = size*1.42; c.align_x = 'CENTER'; c.align_y = 'CENTER'; c.extrude = depth; c.resolution_u = 2
    if os.path.exists(FONT): c.font = bpy.data.fonts.load(FONT, check_existing=True)
    o = link(c, 't'); bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); bpy.data.objects.remove(o); q = link(me, 't')
    a = math.radians(rot); M = Matrix(((side, 0, 0, 0), (0, 0, -side, 0), (0, 1, 0, 0), (0, 0, 0, 1))) @ Matrix.Rotation(a, 4, 'Z'); me.transform(Matrix.Translation((u, -side*(face-(0 if out else 0)), v)) @ M)
    bm = bmesh.new(); bm.from_mesh(me); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); return q
def engrave(o, txt, u, v, size, side, face, depth=.35, rot=0):
    n = len(o.data.polygons); b = o.copy(); b.data = o.data.copy(); cut(o, letters(txt, u, v, size, side, face, depth, rot=rot))
    if len(o.data.polygons) < n*.7: print('engraving failed', txt); o.data = b.data
    bpy.data.objects.remove(b); return o
# ---------- finishing: shared layout, baked masks and export ----------
def finish(name, out, px=1024, samples=48, lod=3500):
    objs = []
    for i, (o, mat, fl, ang) in enumerate(PARTS):
        o.name = f'{mat}|{fl}|{i}'; me = o.data
        at = me.attributes.new('pid', 'INT', 'FACE'); at.data.foreach_set('value', [i]*len(me.polygons))
        me.materials.clear(); act(o); bpy.ops.object.shade_auto_smooth(angle=math.radians(ang)); 
        for m in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=m.name)
        mod(o, 'WEIGHTED_NORMAL', keep_sharp=True, weight=80); objs.append(o)
    for q in bpy.context.selected_objects: q.select_set(False)
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]; bpy.ops.object.join(); J = bpy.context.view_layer.objects.active; J.name = name
    act(J); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
    J.data.uv_layers.new(name='mask') if not J.data.uv_layers else None
    bpy.ops.uv.smart_project(angle_limit=math.radians(60), island_margin=.0025, area_weight=.2, margin_method='FRACTION'); bpy.ops.object.mode_set(mode='OBJECT')
    # masks: R contact shadow, G worn edges, B grime in the corners
    m = bpy.data.materials.new('bake'); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); N = nt.nodes.new; L = nt.links.new
    def ao(d, inside=False): a = N('ShaderNodeAmbientOcclusion'); a.samples = 16; a.inputs['Distance'].default_value = d; a.inside = inside; return a.outputs['AO']
    comb, em, om, im = N('ShaderNodeCombineColor'), N('ShaderNodeEmission'), N('ShaderNodeOutputMaterial'), N('ShaderNodeTexImage')
    L(ao(45), comb.inputs[0]); L(ao(5), comb.inputs[2]); L(comb.outputs[0], em.inputs[0]); L(em.outputs[0], om.inputs[0])
    img = bpy.data.images.new('mask', px, px, float_buffer=True, is_data=True); im.image = img; nt.nodes.active = im; J.data.materials.append(m)
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = samples; sc.cycles.use_denoising = False; sc.render.bake.margin = 6; sc.cycles.device = 'CPU'
    grab = lambda: np.array(img.pixels[:], np.float32).reshape(px, px, 4)[::-1].copy()
    act(J); bpy.ops.object.bake(type='EMIT'); a = grab()
    # worn edges are judged on each part by itself, so pull the parts away from each other first
    me = J.data; pid = np.empty(len(me.polygons), np.int32); me.attributes['pid'].data.foreach_get('value', pid); vp = np.zeros(len(me.vertices)); lv = np.empty(len(me.loops), np.int32); me.loops.foreach_get('vertex_index', lv); lt = np.empty(len(me.polygons), np.int32); me.polygons.foreach_get('loop_total', lt); vp[lv] = np.repeat(pid, lt)
    co = np.empty(len(me.vertices)*3, np.float32); me.vertices.foreach_get('co', co); far = co.reshape(-1, 3).copy(); far[:, 1] += vp*300; me.vertices.foreach_set('co', far.ravel().astype(np.float32)); me.update()
    for l in list(nt.links):
        if l.to_node == comb: nt.links.remove(l)
    L(ao(1.7, True), comb.inputs[1]); act(J); bpy.ops.object.bake(type='EMIT'); e = grab(); a[..., 1] = np.where(e[..., 3] > .5, 1-e[..., 1], 0); a = a[..., :3]
    me.vertices.foreach_set('co', co); me.update()
    import cv2; os.makedirs(out, exist_ok=True); b = (np.clip(a, 0, 1)*255).astype(np.uint8); b = cv2.bilateralFilter(b, 5, 18, 2); cv2.imwrite(f'{out}/{name}.webp', b[..., ::-1], [cv2.IMWRITE_WEBP_QUALITY, 90])
    write(J, name, f'{out}/{name}.glb'); full = len(J.data.polygons)
    if lod: mod(J, 'DECIMATE', ratio=min(1, lod/full), use_collapse_triangulate=True); write(J, name, f'{out}/{name}_far.glb')
    print(name, 'triangles', full, 'far', len(J.data.polygons), [os.path.getsize(f'{out}/{name}{s}')//1024 for s in ('.glb', '_far.glb', '.webp') if os.path.exists(f'{out}/{name}{s}')], 'KB'); return J
def write(J, name, path):
    me = J.data; n = len(me.loops); me.calc_loop_triangles()
    co = np.empty(len(me.vertices)*3, np.float32); me.vertices.foreach_get('co', co); co = co.reshape(-1, 3)
    li = np.empty(n, np.int32); me.loops.foreach_get('vertex_index', li); nr = np.empty(n*3, np.float32); me.corner_normals.foreach_get('vector', nr); nr = nr.reshape(-1, 3)
    uv = np.empty(n*2, np.float32); me.uv_layers.active.data.foreach_get('uv', uv); uv = uv.reshape(-1, 2); pid = np.empty(len(me.polygons), np.int32); me.attributes['pid'].data.foreach_get('value', pid)
    tl = np.empty(len(me.loop_triangles)*3, np.int32); me.loop_triangles.foreach_get('loops', tl); tp = np.empty(len(me.loop_triangles), np.int32); me.loop_triangles.foreach_get('polygon_index', tp); tl = tl.reshape(-1, 3)
    P = co[li]; groups = {}
    for i, (_, mat, fl, _a) in enumerate([(None,)+tuple(q[1:]) for q in PARTS]): groups.setdefault((mat, fl), []).append(i)
    bin_, views, acc, meshes, nodes = b'', [], [], [], []
    def put(a, t, ct, target):
        nonlocal bin_; views.append(dict(buffer=0, byteOffset=len(bin_), byteLength=a.nbytes, target=target)); d = dict(bufferView=len(views)-1, componentType=ct, count=len(a) if t != 'SCALAR' else a.size, type=t)
        if t == 'VEC3': d['min'] = a.min(0).tolist(); d['max'] = a.max(0).tolist()
        acc.append(d); bin_ += a.tobytes(); bin_ += b'\0'*((-len(bin_)) % 4); return len(acc)-1
    for (mat, fl), ids in groups.items():
        T = tl[np.isin(pid[tp], ids)].ravel()
        if not len(T): continue
        p = P[T]; q = nr[T]; tri = p.reshape(-1, 3, 3); fn = np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0]); fn = np.repeat(fn, 3, 0); top = (np.abs(fn[:, 2]) > np.abs(fn[:, 1])*1.15); front = (np.abs(fn[:, 0]) > np.maximum(np.abs(fn[:, 1]), np.abs(fn[:, 2]))*1.6)
        u0 = np.where(front, p[:, 1], p[:, 0]); v0 = np.where(top & ~front, p[:, 1], p[:, 2]); D = np.stack([u0/250, v0/250], 1)
        g = np.stack([-p[:, 1], p[:, 2], -p[:, 0]], 1); gn = np.stack([-q[:, 1], q[:, 2], -q[:, 0]], 1); m = np.stack([uv[T, 0], 1-uv[T, 1]], 1)
        A = np.hstack([g, gn, D, m]).astype(np.float32); K, inv = np.unique(np.round(A, 4), axis=0, return_inverse=True); K = K.astype(np.float32); inv = inv.ravel(); K[:, 3:6] /= np.maximum(1e-6, np.linalg.norm(K[:, 3:6], axis=1, keepdims=True))
        ix = inv.astype(np.uint32 if len(K) > 65535 else np.uint16)
        at = dict(POSITION=put(K[:, :3].copy(), 'VEC3', 5126, 34962), NORMAL=put(K[:, 3:6].copy(), 'VEC3', 5126, 34962), TEXCOORD_0=put(K[:, 6:8].copy(), 'VEC2', 5126, 34962), TEXCOORD_1=put(K[:, 8:].copy(), 'VEC2', 5126, 34962))
        meshes.append(dict(primitives=[dict(attributes=at, indices=put(ix, 'SCALAR', 5125 if ix.dtype == np.uint32 else 5123, 34963))])); nodes.append(dict(name=f'{mat}__{fl or "x"}', mesh=len(meshes)-1, extras=dict(mat=mat, fl=fl)))
    j = json.dumps(dict(asset=dict(version='2.0', generator='Block Strike gun workshop'), scene=0, scenes=[dict(nodes=list(range(len(nodes))))], nodes=nodes, meshes=meshes, accessors=acc, bufferViews=views, buffers=[dict(byteLength=len(bin_))]), separators=(',', ':')).encode(); j += b' '*((-len(j)) % 4)
    open(path, 'wb').write(struct.pack('<4sIIII', b'glTF', 2, 28+len(j)+len(bin_), len(j), 0x4E4F534A)+j+struct.pack('<II', len(bin_), 0x004E4942)+bin_)
COL = dict(steel=(.045, .047, .05), blued=(.018, .019, .022), worn=(.09, .092, .095), poly=(.035, .035, .033), rubber=(.012, .012, .012), anod=(.05, .05, .047), wood=(.16, .06, .025), bake=(.13, .05, .03), green=(.075, .10, .045), glass=(.02, .06, .14), hole=(.002, .002, .002), stainless=(.5, .5, .48), dsteel=(.05, .052, .058), akblack=(.015, .015, .017), akwood=(.32, .12, .035), brass=(.5, .33, .12), kevlar=(.028, .029, .029), scopeb=(.012, .012, .013), bright=(.42, .41, .39))
def render(path, views, W=1700, H=560, spp=20, focus=None):
    """workshop photo of the parts as they are now"""
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.samples = spp; sc.cycles.use_denoising = True; sc.render.resolution_x = W; sc.render.resolution_y = H; sc.view_settings.view_transform = 'Standard'
    for i, (o, mat, fl, a) in enumerate(PARTS):
        m = bpy.data.materials.get(mat) or bpy.data.materials.new(mat); m.use_nodes = True; b = m.node_tree.nodes['Principled BSDF']; b.inputs['Base Color'].default_value = (*COL.get(mat, (.2, .2, .2)), 1); b.inputs['Metallic'].default_value = 1 if mat in ('stainless', 'bright') else .55 if mat in ('steel', 'blued', 'worn', 'dsteel') else 0; b.inputs['Roughness'].default_value = .3 if mat in ('stainless', 'blued') else .5
        o.data.materials.clear(); o.data.materials.append(m); act(o); 
        if not o.get('sm'): bpy.ops.object.shade_auto_smooth(angle=math.radians(a)); o['sm'] = 1
    w = bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .58, .62, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .9
    for loc, e, s in (((300, -900, 900), 2.6e7, 500), ((1100, 900, 700), 1.6e7, 400), ((-200, -500, -500), 5e6, 400)):
        l = bpy.data.lights.new('l', 'AREA'); l.energy = e; l.size = s; q = link(l, 'l'); q.location = loc; q.rotation_euler = (Vector((500, 0, -20))-Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    import cv2; T = []
    for k, (eye, tgt, scale) in enumerate(views):
        c = bpy.data.cameras.new('c'); c.type = 'ORTHO' if scale else 'PERSP'; c.clip_end = 1e5; c.clip_start = 1
        if scale: c.ortho_scale = scale
        else: c.lens = 60
        q = link(c, 'c'); q.location = eye; q.rotation_euler = (Vector(tgt)-Vector(eye)).to_track_quat('-Z', 'Y').to_euler(); sc.camera = q; sc.render.filepath = f'/tmp/guns/_v{k}.png'; bpy.ops.render.render(write_still=True); T.append(cv2.imread(sc.render.filepath))
    cv2.imwrite(path, np.vstack(T), [1, 92])
