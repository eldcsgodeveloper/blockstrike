# Soldier workshop. Reads a base body (skeleton, skin, tight clothes), drapes real cloth over it, fits kit to the measured body,
# bakes everything worn into one texture set and writes the GLB back with the skeleton and animations untouched.
# Centimetres; u = the soldier's left, v = up, x = forward (Blender X, Z, -Y), as in the prop workshop.
import proplib as pl
from proplib import *
from mathutils import kdtree, Euler, Quaternion
from mathutils.bvhtree import BVHTree
SRC = '/tmp/sol/orig/'
CT = {5126: ('f', 4), 5123: ('H', 2), 5125: ('I', 4), 5121: ('B', 1)}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4, 'MAT4': 16}
class Glb:
    def __init__(s, name):
        b = open(SRC+name+'.glb', 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; s.j = json.loads(b[20:20+n]); s.bin = b[28+n:]; s.prims = {}
        for p in s.j['meshes'][0]['primitives']:
            m = s.j['materials'][p['material']]['name']; k = m
            while k in s.prims: k += '+'
            s.prims[k] = p
        s.bones = [s.j['nodes'][i]['name'] for i in s.j['skins'][0]['joints']]
    def acc(s, i):
        a = s.j['accessors'][i]; v = s.j['bufferViews'][a['bufferView']]; t = np.dtype(CT[a['componentType']][0]).newbyteorder('<'); c = NC[a['type']]; o = v.get('byteOffset', 0)+a.get('byteOffset', 0); st = v.get('byteStride', 0)
        if st and st != t.itemsize*c: return np.stack([np.frombuffer(s.bin, t, c, o+k*st) for k in range(a['count'])])
        r = np.frombuffer(s.bin, t, a['count']*c, o); return r.reshape(-1, c) if c > 1 else r
    def get(s, k):
        p = s.prims[k]; A = p['attributes']; I = s.acc(p['indices']).ravel(); us, iv = np.unique(I, return_inverse=True)   # the source shares one big vertex list: keep only this part's
        return dict(P=s.acc(A['POSITION'])[us], N=s.acc(A['NORMAL'])[us], UV=s.acc(A['TEXCOORD_0'])[us], J=s.acc(A['JOINTS_0'])[us].astype(int), W=s.acc(A['WEIGHTS_0'])[us].astype(float), I=iv.reshape(-1, 3))
def toB(P): return np.stack([P[:, 0], -P[:, 2], P[:, 1]], 1)*100
def toG(P): return np.stack([P[:, 0], P[:, 2], -P[:, 1]], 1)/100
def obj(g, ks):
    """tight garment as a Blender mesh with its skin weights"""
    P, F, WG, o0 = [], [], [], 0
    for k in ks: d = g.get(k); P.append(toB(d['P'])); F.append(d['I']+o0); WG.append((d['J'], d['W'])); o0 += len(d['P'])
    # built directly: mesh() merges and renumbers vertices, which would hand every weight to the wrong one
    me = bpy.data.meshes.new('garment'); me.from_pydata([tuple(p) for p in np.concatenate(P)], [], [list(map(int, f)) for f in np.concatenate(F)]); me.update(); assert len(me.vertices) == o0
    o = bpy.data.objects.new('garment', me); bpy.context.scene.collection.objects.link(o)
    gs = {b: o.vertex_groups.new(name=b) for b in g.bones}; i = 0
    for J, W in WG:
        for a, b in zip(J, W):
            for c, d in zip(a, b):
                if d > 0: gs[g.bones[c]].add([i], float(d), 'ADD')
            i += 1
    bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.02); bm.to_mesh(o.data); bm.free(); return o
def apply_all(o):
    act(o)
    for m in list(o.modifiers): bpy.ops.object.modifier_apply(modifier=m.name)
def co(o): a = np.empty(len(o.data.vertices)*3); o.data.vertices.foreach_get('co', a); return a.reshape(-1, 3)
def setco(o, a): o.data.vertices.foreach_set('co', np.asarray(a, float).ravel()); o.data.update()
def nor(o): a = np.empty(len(o.data.vertices)*3); o.data.vertices.foreach_get('normal', a); return a.reshape(-1, 3)
def copyo(o): n = o.copy(); n.data = o.data.copy(); bpy.context.scene.collection.objects.link(n); return n
def drape(tight, puff, grow, frames=38, pin=None, levels=1, keep=0.35):
    """loose cloth over the tight garment: puffed out, cut bigger than the body, then left to hang and crease"""
    body = copyo(tight); b = copyo(tight); mod(b, 'SUBSURF', levels=levels); apply_all(b); bmesh_ = bmesh.new(); bmesh_.from_mesh(b.data)
    edge = {v.index for e in bmesh_.edges if len(e.link_faces) == 1 for v in e.verts}; bmesh_.free(); P, N = co(b), nor(b); K = kdtree.KDTree(max(1, len(edge)))
    for i in edge: K.insert(P[i], i)
    K.balance(); d = np.array([min(12, K.find(p)[2]) if edge else 12 for p in P]); f = np.clip(d/6, 0, 1); f = f*f*(3-2*f); amt = np.array([puff(p) for p in P]); setco(b, P+N*(amt*(.12+.88*f)+.25)[:, None])
    vg = b.vertex_groups.new(name='PIN'); 
    for i in range(len(P)): 
        w = max(0, 1-d[i]/2.2); w = max(w, pin(P[i]) if pin else 0)
        if w > 0: vg.add([i], float(w), 'REPLACE')
    for o in (body, b): setco(o, co(o)/100)
    body.modifiers.new('co', 'COLLISION'); body.collision.thickness_outer = .004; body.collision.cloth_friction = 12
    c = b.modifiers.new('cl', 'CLOTH'); s = c.settings; s.quality = 7; s.mass = .35; s.tension_stiffness = s.compression_stiffness = 18; s.shear_stiffness = 6; s.bending_stiffness = .9; s.air_damping = 2.5; s.vertex_group_mass = 'PIN'; s.shrink_min = -grow; s.shrink_max = -grow; c.collision_settings.distance_min = .004; c.collision_settings.collision_quality = 3; c.collision_settings.use_self_collision = False; c.point_cache.frame_start = 1; c.point_cache.frame_end = frames
    sc = bpy.context.scene; sc.render.fps = 24
    for i in range(1, frames+1): sc.frame_set(i)
    dg = bpy.context.evaluated_depsgraph_get(); ev = b.evaluated_get(dg); me = ev.to_mesh(); a = np.empty(len(me.vertices)*3); me.vertices.foreach_get('co', a); a = a.reshape(-1, 3)*100; ev.to_mesh_clear(); w0 = np.clip(1-d/2.4, 0, 1)[:, None]; a = a*(1-w0)+(P+N*.45)*w0
    b.modifiers.clear(); setco(b, a); b.vertex_groups.remove(b.vertex_groups['PIN']); bpy.data.objects.remove(body); sc.frame_set(1); return b
class Surf:
    """a limb or torso measured as a radius around an upright axis, so flat patterns can be wrapped on to it"""
    def __init__(s, P, axis, v0, v1, bins=72, step=1.5):
        s.axis, s.v0, s.step, s.n = axis, v0, step, bins; m = int((v1-v0)/step)+1; R = np.full((m, bins), np.nan)
        for u, y, z in P:
            if not v0-step <= z <= v1+step: continue
            ax, ay = axis(z); dx, dy = u-ax, -(y-ay); r = math.hypot(dx, dy); b = int(round((math.atan2(dx, dy)/(2*math.pi)+1)*bins)) % bins; i = min(m-1, max(0, int(round((z-v0)/step)))); R[i, b] = r if np.isnan(R[i, b]) else max(R[i, b], r)
        for _ in range(40):
            if not np.isnan(R).any(): break
            Q = np.stack([np.roll(R, 1, 1), np.roll(R, -1, 1), np.vstack([R[1:], R[-1:]]), np.vstack([R[:1], R[:-1]])]); import warnings; warnings.simplefilter('ignore'); R = np.where(np.isnan(R), np.nanmean(Q, 0), R)
        for _ in range(3): R = (R*2+np.roll(R, 1, 1)+np.roll(R, -1, 1)+np.vstack([R[1:], R[-1:]])+np.vstack([R[:1], R[:-1]]))/6
        s.R = R; s.rho = float(R.mean())
    def r(s, v, th):
        i = min(max((v-s.v0)/s.step, 0), len(s.R)-1.001); b = (th/(2*math.pi) % 1)*s.n; i0, b0 = int(i), int(b); fi, fb = i-i0, b-b0; g = lambda a, c: s.R[a, c % s.n]
        return (g(i0, b0)*(1-fb)+g(i0, b0+1)*fb)*(1-fi)+(g(i0+1, b0)*(1-fb)+g(i0+1, b0+1)*fb)*fi
    def at(s, u, v, x=0): th = u/s.rho; r = s.r(v, th)+x; ax, ay = s.axis(v); return Vector((ax+r*math.sin(th), ay-r*math.cos(th), v))
    def wrap(s, o, off=0):
        for p in o.data.vertices: p.co = s.at(p.co.x, p.co.z, -p.co.y+off)
        return o
    def mount(s, L, u, v, off=0, tilt=0):
        """carry rigid pieces (built round 0,0 with their back at x=0) to a spot, square to the surface"""
        p = s.at(u, v, off); U = (s.at(u+2, v, off)-s.at(u-2, v, off)).normalized(); V = (s.at(u, v+3, off)-s.at(u, v-3, off)).normalized(); n = U.cross(V).normalized(); V = n.cross(U)
        M = Matrix.Translation(p) @ Matrix(((U.x, -n.x, V.x), (U.y, -n.y, V.y), (U.z, -n.z, V.z))).to_4x4() @ Matrix.Rotation(tilt, 4, 'Y')
        for o in L: o.data.transform(M)
        return L
# ---- kit bookkeeping: each piece knows what it is made of and what it moves with ----
KIT = []
class Rec:
    """collects the pieces proplib makes inside a with-block"""
    def __enter__(s): s.n = len(pl.T); return s
    def __exit__(s, *a): s.L = pl.T[s.n:]; del pl.T[s.n:]; s.o = [q[0] for q in s.L]
def add(rec, w):
    for o, m, a in (rec.L if isinstance(rec, Rec) else rec): KIT.append((o, m, a, w))
def strip(pts, width, th, mat, side=(1, 0, 0)):
    """flat strap through world points; side: direction of its width"""
    P = [Vector(p) for p in pts]; V, F = [], []; w = Vector(side).normalized()
    for i, p in enumerate(P):
        d = (P[min(i+1, len(P)-1)]-P[max(i-1, 0)]).normalized(); s = (w-d*w.dot(d)).normalized(); n = s.cross(d)
        V += [tuple(p+s*width/2+n*th/2), tuple(p-s*width/2+n*th/2), tuple(p-s*width/2-n*th/2), tuple(p+s*width/2-n*th/2)]
    n = len(P)
    for i in range(n-1):
        for k in range(4): F.append([i*4+k, i*4+(k+1) % 4, (i+1)*4+(k+1) % 4, (i+1)*4+k])
    return t(mesh(V, F+[[0, 1, 2, 3], [n*4-4, n*4-3, n*4-2, n*4-1]]), mat, 40)
def spline(P, n=14):
    P = [Vector(p) for p in P]; Q = [P[0]*2-P[1]]+P+[P[-1]*2-P[-2]]; R = []
    for i in range(1, len(Q)-2):
        for k in range(n): a = k/n; p0, p1, p2, p3 = Q[i-1:i+3]; R.append(.5*((2*p1)+(p2-p0)*a+(2*p0-5*p1+4*p2-p3)*a*a+(3*p1-p0-3*p2+p3)*a**3))
    return R+[P[-1]]
from proplib import CAMO, WEAVE, MAT
def roomy(J):
    """cloth is what you see: give it more of the picture than buckles and webbing, then pack again"""
    me = J.data; uv = np.empty(len(me.loops)*2); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 2); fl = np.empty(len(me.polygons), int); me.attributes['cloth'].data.foreach_get('value', fl); ls = np.empty(len(me.polygons), int); me.polygons.foreach_get('loop_start', ls); n = np.empty(len(me.polygons), int); me.polygons.foreach_get('loop_total', n)
    for a, c, f in zip(ls, n, fl): uv[a:a+c] = uv[a:a+c]*(1.0 if f else .62)+(0 if f else 3)
    me.uv_layers[0].data.foreach_set('uv', uv.ravel()); act(J); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(margin=.0016, margin_method='FRACTION', rotate=True, shape_method='CONCAVE'); bpy.ops.object.mode_set(mode='OBJECT')
FOLD = []
def folds(h, bones, bp, seed=1, k=1.0):
    """creases the simulation is too coarse for: tight stacks at elbows, knees, wrists and ankles, long drag lines between them"""
    from mathutils import noise as mn
    P, N = co(h), nor(h); B = {b: p for b, p in zip(bones, bp)}; L = []
    for s in ('Left', 'Right'): L += [(B[s+'Arm'], B[s+'ForeArm'], B[s+'Hand'], .9), (B[s+'UpLeg'], B[s+'Leg'], B[s+'Foot'], 1.15)]
    D = np.zeros(len(P))
    for i, p in enumerate(P):
        best = None
        for a, m, e, sc in L:
            for j, (q0, q1) in enumerate(((a, m), (m, e))):
                d = q1-q0; l = np.linalg.norm(d); d = d/l; t_ = float((p-q0)@d); r = p-q0-d*t_; rr = float(np.linalg.norm(r)); c = rr+max(0, -t_)+max(0, t_-l)
                if best is None or c < best[0]: best = (c, t_, l, d, r/max(rr, 1e-6), j, sc)
        c, t_, l, d, r, j, sc = best
        if c > 16: tw = Vector((p[0]*.16+seed, p[1]*.16, p[2]*.05)); v_ = 1-abs(mn.noise(tw*1.3+Vector((mn.noise(tw*2.1), 0, mn.noise(tw*1.7+Vector((5, 1, 0)))))*.8))*3.2; D[i] = .15*max(-.3, v_)*max(0, .3+mn.noise(tw*.9+Vector((2, 7, 3)))*1.6)*k; continue
        arc = r[0]*d[2]-r[2]*d[0]; dj = abs(l-t_) if j == 0 else t_; end = l-t_ if j == 1 else 99; joint = math.exp(-(dj/(7.5*sc))**2); cuff = math.exp(-(end/(8*sc))**2); top = math.exp(-(t_/(9*sc))**2) if j == 0 else 0
        q = Vector((p[0]*.11+seed*3, p[1]*.11, p[2]*.11)); w = mn.noise(q)*3.4+mn.noise(q*2.3+Vector((1, 4, 8)))*1.5+1.5*arc; f1 = 1-abs(math.sin((t_*.62/sc+w)*1.1)); f1 = f1**1.25; f2 = 1-abs(mn.noise(Vector((p[0]*.2, p[1]*.2, p[2]*.2))-Vector(d)*(t_*.15)+Vector((7+seed, 0, 0))))*2.6
        gate = min(1.1, max(0, .42+mn.noise(q*1.7+Vector((3, 9, 1)))*2.3)); g2 = max(0, .35+mn.noise(q*1.1+Vector((6, 2, 5)))*1.8); D[i] = k*(sc*(1.0*joint+.7*cuff+.5*top)*(f1-.4)*gate+.17*max(-.3, f2)*g2)
    D *= .9; FOLD.append((h, P, P+N*D[:, None]))
def finish_soldier(g, name, cloth, drop, keep, px=2048, kit_tris=13000, skinfix=None):
    """cloth: [(high mesh, low triangles, material)]; drop: old parts to remove; keep: old parts to re-surface {part: (material, triangles)}"""
    import cv2; sc = bpy.context.scene; mats = {}; bones = g.bones
    def mat(m):
        if m not in mats: mats[m] = material(m, MSIZE.get(m, 20))
        return mats[m][0]
    # weights to copy from: all the original clothes and skin
    PP, JJ, WW = [], [], []
    for k in g.prims: d = g.get(k); PP.append(toB(d['P'])); JJ.append(d['J']); WW.append(d['W'])
    PP, JJ, WW = np.concatenate(PP), np.concatenate(JJ), np.concatenate(WW); D = np.zeros((len(PP), len(bones)))
    for c in range(4): D[np.arange(len(PP)), JJ[:, c]] += WW[:, c]
    T0 = [i for i, b in enumerate(bones) if b in ('Hips', 'Spine', 'Spine1', 'Spine2')]; tor = np.where(D[:, T0].sum(1) > .6)[0]; kt = kdtree.KDTree(len(tor)); [kt.insert(PP[i], int(i)) for i in tor]; kt.balance()
    def torso(p, k=30): 
        w = np.zeros(len(bones)); 
        for _, i, d in kt.find_n(p, k): w[T0] += D[i][T0]/(d+3)
        return w/w.sum()
    ka = kdtree.KDTree(len(PP)); [ka.insert(p, i) for i, p in enumerate(PP)]; ka.balance()
    def near(p, k=8):
        w = np.zeros(len(bones)); 
        for _, i, d in ka.find_n(p, k): w += D[i]/(d+.15)
        return w/w.sum()
    lows, highs, ngear = [], [], 0; FOLD.clear()
    def flag(o, v): a = o.data.attributes.new('cloth', 'INT', 'FACE'); a.data.foreach_set('value', [v]*len(o.data.polygons))
    for h, n, m, *own in cloth:
        lo = own[0] if own else copyo(h); full = sum(len(p.vertices)-2 for p in lo.data.polygons); mod(lo, 'TRIANGULATE'); mod(lo, 'DECIMATE', ratio=min(1, n/full)); apply_all(lo); lo.data.materials.clear(); lo.data.materials.append(mat(m if isinstance(m, str) else m[0][0])); lo.data.shade_smooth(); flag(lo, 1); lows.append(lo)
        (mod(h, 'SUBSURF', levels=2) if not own else None); apply_all(h); (folds(h, g.bones, toB(np.linalg.inv(g.acc(g.j['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1))[:, :3, 3]), 1+len(highs)) if not own else None); h.data.materials.clear()
        if isinstance(m, str): h.data.materials.append(mat(m))
        else: [h.data.materials.append(mat(q)) for q in m[0]]; h.data.polygons.foreach_set('material_index', m[1])   # several materials: names, and which one each face has
        h.data.shade_smooth(); highs.append(h)
    KL = []
    for k, (m, n) in keep.items(): o = obj(g, [k]); full = len(o.data.polygons); (mod(o, 'DECIMATE', ratio=n/full) if n < full else None); apply_all(o); KL.append((o, m, 60, None))
    # kit: join by how it moves, weights first
    total = sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o, *_ in KIT)
    for o, m, ang, w in KIT+KL:
        o.data.materials.clear(); o.data.materials.append(mat(m)); act(o); bpy.ops.object.shade_auto_smooth(angle=math.radians(ang)); apply_all(o)
        if w is not None:
            nt = sum(len(p.vertices)-2 for p in o.data.polygons)
            if total > kit_tris and nt > 60: mod(o, 'TRIANGULATE'); mod(o, 'DECIMATE', ratio=max(.12, kit_tris/total)); apply_all(o)
            for b in bones: o.vertex_groups.new(name=b)
            P = co(o); 
            if w == 'rigid': c = torso(P.mean(0), 40); L = [(i, c) for i in range(len(P))]
            elif w == 'near': L = [(i, near(p)) for i, p in enumerate(P)]
            elif w == 'torso': L = [(i, torso(p)) for i, p in enumerate(P)]
            else: c = np.zeros(len(bones)); [c.__setitem__(bones.index(b), v) for b, v in w.items()]; L = [(i, c) for i in range(len(P))]
            for i, c in L:
                for b in np.nonzero(c > .01)[0]: o.vertex_groups[bones[b]].add([i], float(c[b]), 'REPLACE')
        flag(o, 0); lows.append(o)
    for z in bpy.context.selected_objects: z.select_set(False)
    for o in lows: o.select_set(True)
    bpy.context.view_layer.objects.active = lows[0]; bpy.ops.object.join(); J = bpy.context.view_layer.objects.active; mod(J, 'TRIANGULATE'); apply_all(J)
    while J.data.uv_layers: J.data.uv_layers.remove(J.data.uv_layers[0])
    J.data.uv_layers.new(name='UV'); act(J); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(62), island_margin=.0016, area_weight=.4, margin_method='FRACTION'); bpy.ops.object.mode_set(mode='OBJECT'); roomy(J)
    # split for baking: cloth from the detailed drape, kit from itself
    fl = np.empty(len(J.data.polygons), int); J.data.attributes['cloth'].data.foreach_get('value', fl)
    def part(v):
        o = copyo(J); bm = bmesh.new(); bm.from_mesh(o.data); L = bm.faces.layers.int['cloth']; bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[L] != v], context='FACES'); bm.to_mesh(o.data); bm.free(); return o
    C, K = part(1), part(0); J.hide_render = True
    sc.render.engine = 'CYCLES'; sc.cycles.samples = 5; sc.cycles.use_denoising = False; sc.cycles.device = 'CPU'; sc.render.bake.margin = 6; out = {}
    # skin and head stand by only to cast contact shade
    for kind in ('col', 'orm', 'nor'):
        img = bpy.data.images.new(kind, px, px, is_data=kind != 'col')
        for m, d in mats.values():
            nt = d['nt']; d['im'].image = img; nt.nodes.active = d['im']
            for l in list(d['out'].inputs[0].links): nt.links.remove(l)
            if kind == 'nor': nt.links.new(d['bsdf'].outputs[0], d['out'].inputs[0])
            else:
                for l in list(d['em'].inputs[0].links): nt.links.remove(l)
                nt.links.new(d[kind], d['em'].inputs[0]); nt.links.new(d['em'].outputs[0], d['out'].inputs[0])
        ty = 'NORMAL' if kind == 'nor' else 'EMIT'
        for h in highs: h.hide_render = True
        act(K); bpy.ops.object.bake(type=ty, use_clear=True)
        for h in highs: h.hide_render = False
        for h, P0, P1 in FOLD: setco(h, P1 if kind == 'nor' else P0)   # folds are relief, never dye
        for z in bpy.context.selected_objects: z.select_set(False)
        for h in highs: h.select_set(True)
        C.select_set(True); bpy.context.view_layer.objects.active = C; bpy.ops.object.bake(type=ty, use_clear=False, use_selected_to_active=True, cage_extrusion=1.0, max_ray_distance=2.4)
        a = (np.array(img.pixels[:], np.float32).reshape(px, px, 4)[::-1, :, :3]*255+.5).clip(0, 255).astype(np.uint8)
        if kind != 'nor': a = cv2.bilateralFilter(a, 5, 12, 2)
        if kind == 'orm': a = cv2.resize(a, (px//2, px//2), interpolation=cv2.INTER_AREA)
        p = f'/tmp/sol2/out/{name}_{kind}.webp'; cv2.imwrite(p, a[..., ::-1], [cv2.IMWRITE_WEBP_QUALITY, 84 if kind != 'orm' else 80]); out[kind] = p
    n = cv2.imread(out['nor']).astype(np.float32)/127.5-1; c = cv2.imread(out['col']).astype(np.float32); hx = cv2.GaussianBlur(cv2.Sobel(n[..., 2], cv2.CV_32F, 1, 0, ksize=3)-cv2.Sobel(n[..., 1], cv2.CV_32F, 0, 1, ksize=3), (0, 0), 1.6); bad = cv2.dilate((n[..., 0] < .15).astype(np.uint8), np.ones((3, 3), np.uint8)) > 0
    cv = np.where(bad, 0, np.clip(hx*.42, -.30, .10)); c *= (1+cv)[..., None]; cv2.imwrite(out['col'], c.clip(0, 255).astype(np.uint8), [cv2.IMWRITE_WEBP_QUALITY, 86]); n[bad] = (1, 0, 0); cv2.imwrite(out['nor'], ((n+1)*127.5).clip(0, 255).astype(np.uint8), [cv2.IMWRITE_WEBP_QUALITY, 86])
    write_glb(g, name, J, drop, list(keep), out, skinfix); print('SOLDIER', name, 'worn tris', len(J.data.polygons), 'kit before', total, flush=True)
def write_glb(g, name, J, drop, keep, tex, skinfix):
    import faces, cv2
    j = json.loads(json.dumps(g.j)); B = bytearray(); V, A = [], []
    def view(b, tgt=None):
        while len(B) % 4: B.append(0)
        v = dict(buffer=0, byteOffset=len(B), byteLength=len(b)); (v.update(target=tgt) if tgt else None); B.extend(b); V.append(v); return len(V)-1
    def acc(a, ct, ty, tgt=None, mm=False):
        a = np.ascontiguousarray(a); d = dict(bufferView=view(a.tobytes(), tgt), componentType=ct, count=len(a), type=ty); 
        if mm: d.update(min=np.atleast_1d(a.min(0)).tolist(), max=np.atleast_1d(a.max(0)).tolist())
        A.append(d); return len(A)-1
    me = J.data; me.calc_loop_triangles(); nl = len(me.loops); P = np.empty(len(me.vertices)*3, np.float32); me.vertices.foreach_get('co', P); P = P.reshape(-1, 3); li = np.empty(nl, int); me.loops.foreach_get('vertex_index', li); N = np.empty(nl*3, np.float32); me.corner_normals.foreach_get('vector', N); N = N.reshape(-1, 3); UV = np.empty(nl*2, np.float32); me.uv_layers[0].data.foreach_get('uv', UV); UV = UV.reshape(-1, 2)
    gi = {v.index: g.bones.index(v.name) for v in J.vertex_groups if v.name in g.bones}; JW = []
    for v in me.vertices:
        L = sorted([(e.weight, gi[e.group]) for e in v.groups if e.group in gi and e.weight > 0], reverse=True)[:4] or [(1, g.bones.index('Spine1'))]; s = sum(a for a, _ in L); L += [(0, 0)]*(4-len(L)); JW.append([b for _, b in L]+[a/s for a, _ in L])
    JW = np.array(JW); key = np.concatenate([li[:, None], np.round(N*200), np.round(UV*8192)], 1).astype(np.int64); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); inv = inv.ravel(); vi = li[first]
    tri = np.empty(len(me.loop_triangles)*3, int); me.loop_triangles.foreach_get('loops', tri); I = inv[tri].astype(np.uint16 if len(first) < 65535 else np.uint32); uv = UV[first].copy(); uv[:, 1] = 1-uv[:, 1]; Ng = np.stack([N[first, 0], N[first, 2], -N[first, 1]], 1); W = JW[vi, 4:].astype(np.float32); W /= W.sum(1, keepdims=True)
    ib = g.acc(g.j['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1); bp = np.linalg.inv(ib)[:, :3, 3]; far = (np.linalg.norm(toG(P[vi])[:, None]-bp[JW[vi, :4].astype(int)], axis=2) > .5) & (W > .15)
    print('WEIGHTS', name, 'far from their bone:', int(far.sum()), 'of', len(vi), sorted({g.bones[int(q)] for q in JW[vi, :4][far]}), flush=True)
    prims, mats, imgs, texs = [], [], [], []; j['extensionsUsed'] = ['EXT_texture_webp']
    def image(b, mt): imgs.append(dict(bufferView=view(b), mimeType=mt)); texs.append(dict(source=len(imgs)-1) if 'webp' not in mt else dict(extensions=dict(EXT_texture_webp=dict(source=len(imgs)-1)))); return dict(index=len(texs)-1)
    w = {k: image(open(v, 'rb').read(), 'image/webp') for k, v in tex.items()}
    mats.append(dict(name='Kit', pbrMetallicRoughness=dict(baseColorTexture=w['col'], metallicRoughnessTexture=w['orm'], metallicFactor=1, roughnessFactor=1), normalTexture=dict(**w['nor'], scale=1.0), doubleSided=True))
    prims.append(dict(attributes=dict(POSITION=acc(toG(P[vi]).astype(np.float32), 5126, 'VEC3', 34962, True), NORMAL=acc(Ng.astype(np.float32), 5126, 'VEC3', 34962), TEXCOORD_0=acc(uv.astype(np.float32), 5126, 'VEC2', 34962), JOINTS_0=acc(JW[vi, :4].astype(np.uint8), 5121, 'VEC4', 34962), WEIGHTS_0=acc(W, 5126, 'VEC4', 34962)), indices=acc(I, 5123 if I.dtype == np.uint16 else 5125, 'SCALAR', 34963), material=0))
    import cv2; done = {}
    for k, p in g.prims.items():
        if k in drop or k in keep or k in ('Skin details', 'Beard'): continue
        d = g.get(k)
        if k == 'Skin':
            si = g.j['textures'][g.j['materials'][p['material']]['pbrMetallicRoughness']['baseColorTexture']['index']]['source']; v = g.j['bufferViews'][g.j['images'][si]['bufferView']]; o = v.get('byteOffset', 0); a = cv2.imdecode(np.frombuffer(bytes(g.bin[o:o+v['byteLength']]), np.uint8), cv2.IMREAD_UNCHANGED); d['I'], d['UV'] = faces.head(g, name, a, faces.FACE[name])
        us, iv = np.unique(d['I'].ravel(), return_inverse=True); d = {q: (d[q][us] if q != 'I' else iv.reshape(-1, 3)) for q in d}; m = json.loads(json.dumps(g.j['materials'][p['material']])); pb = m['pbrMetallicRoughness']
        for q in ('baseColorTexture', 'metallicRoughnessTexture'):
            if q in pb and k != 'Skin':
                si = g.j['textures'][pb[q]['index']]['source']; key2 = (si, k == 'Skin')
                if key2 not in done:
                    im = g.j['images'][si]; v = g.j['bufferViews'][im['bufferView']]; o = v.get('byteOffset', 0); raw = bytes(g.bin[o:o+v['byteLength']]); a = cv2.imdecode(np.frombuffer(raw, np.uint8), cv2.IMREAD_UNCHANGED)
                    if k == 'Skin' and q == 'baseColorTexture' and skinfix: a = skinfix(a)
                    h = min(1024, a.shape[0]); a = cv2.resize(a, (h, h), interpolation=cv2.INTER_AREA) if a.shape[0] > h else a; ok, e = cv2.imencode('.webp', a, [cv2.IMWRITE_WEBP_QUALITY, 86]); done[key2] = image(e.tobytes(), 'image/webp')
                pb[q] = done[key2]
        if k == 'Skin': h = {q: image(open(f'/tmp/sol2/out/{name}_h{q}.webp', 'rb').read(), 'image/webp') for q in ('col', 'nor', 'orm')}; m['pbrMetallicRoughness'] = dict(baseColorTexture=h['col'], metallicRoughnessTexture=h['orm'], metallicFactor=0, roughnessFactor=1); m['normalTexture'] = dict(**h['nor'], scale=1.0)
        mats.append(m); prims.append(dict(attributes=dict(POSITION=acc(d['P'].astype(np.float32), 5126, 'VEC3', 34962, True), NORMAL=acc(d['N'].astype(np.float32), 5126, 'VEC3', 34962), TEXCOORD_0=acc(d['UV'].astype(np.float32), 5126, 'VEC2', 34962), JOINTS_0=acc(d['J'].astype(np.uint8), 5121, 'VEC4', 34962), WEIGHTS_0=acc(d['W'].astype(np.float32), 5126, 'VEC4', 34962)), indices=acc(d['I'].ravel().astype(np.uint16 if len(d['P']) < 65535 else np.uint32), 5123 if len(d['P']) < 65535 else 5125, 'SCALAR', 34963), material=len(mats)-1))
    def carry(i): a = json.loads(json.dumps(g.j['accessors'][i])); x = np.ascontiguousarray(g.acc(i)); a['bufferView'] = view(x.tobytes()); a.pop('byteOffset', None); A.append(a); return len(A)-1
    j['skins'][0]['inverseBindMatrices'] = carry(g.j['skins'][0]['inverseBindMatrices']); memo = {}
    for an in j.get('animations', []):
        for s in an['samplers']:
            for q in ('input', 'output'): s[q] = memo.setdefault(s[q], None) or memo.__setitem__(s[q], carry(s[q])) or memo[s[q]]
    j['meshes'] = [dict(name=name, primitives=prims)]; j['materials'] = mats; j['images'] = imgs; j['textures'] = texs; j.pop('samplers', None); j['accessors'] = A; j['bufferViews'] = V
    while len(B) % 4: B.append(0)
    j['buffers'] = [dict(byteLength=len(B))]; s = json.dumps(j, separators=(',', ':')).encode(); s += b' '*(-len(s) % 4)
    open(f'/tmp/sol2/out/{name}.glb', 'wb').write(struct.pack('<III', 0x46546C67, 2, 28+len(s)+len(B))+struct.pack('<II', len(s), 0x4E4F534A)+s+struct.pack('<II', len(B), 0x004E4942)+bytes(B))
    print('GLB', name, (28+len(s)+len(B))//1024, 'KB prims', len(prims), 'tris', sum(A[p['indices']]['count']//3 for p in prims), flush=True)
MSIZE = {}
