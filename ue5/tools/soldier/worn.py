# The soldiers of the Unreal game: `python3 worn.py ct_a t_a`. Same bodies, drape and fitting as the browser's (soldiers.py), then more of the
# shape kept, real boots, pockets, and pictures at 4096 painted by paint.py. Writes /tmp/sol2/out/<name>.glb and the pictures beside it.
import sys; ARGV = sys.argv[1:]; sys.argv = ['x']
from soldiers import *
import boots as BT, paint as PT, cv2, time, pickle
PX = 4096
def simple_mat():
    m = bpy.data.materials.new('ao'); m.use_nodes = True; nt = m.node_tree; nt.nodes.clear(); N, L = nt.nodes.new, nt.links.new; cc = N('ShaderNodeCombineColor')
    for i, (d, ins, s) in enumerate(((6, False, 8), (.32, True, 6), (1.1, False, 6))): n = N('ShaderNodeAmbientOcclusion'); n.samples = s; n.inputs['Distance'].default_value = d; n.inside = ins; L(n.outputs['AO'], cc.inputs[i])
    em, bs, out, im = N('ShaderNodeEmission'), N('ShaderNodeBsdfPrincipled'), N('ShaderNodeOutputMaterial'), N('ShaderNodeTexImage'); L(cc.outputs[0], em.inputs[0]); nt.nodes.active = im; return m, nt, em, bs, out, im
def finish_ue(g, name, cloth, drop, kit_tris=52000):
    sc = bpy.context.scene; bones = g.bones; t0 = time.time(); names = []
    AOM, nt, em, bs, out, im = simple_mat(); slots = {}
    def mat(m):
        if m not in slots: slots[m] = bpy.data.materials.new('W_'+m); names.append(m)
        return slots[m]
    PP, JJ, WW = [], [], []
    for k in g.prims: d = g.get(k); PP.append(toB(d['P'])); JJ.append(d['J']); WW.append(d['W'])
    PP, JJ, WW = np.concatenate(PP), np.concatenate(JJ), np.concatenate(WW); D = np.zeros((len(PP), len(bones)))
    for c in range(4): D[np.arange(len(PP)), JJ[:, c]] += WW[:, c]
    from scipy.spatial import cKDTree
    T0 = [i for i, b in enumerate(bones) if b in ('Hips', 'Spine', 'Spine1', 'Spine2')]; tor = np.where(D[:, T0].sum(1) > .6)[0]; kt = cKDTree(PP[tor]); ka = cKDTree(PP)
    def torso(p, k=30): d, i = kt.query(p, k); w = np.zeros(len(bones)); w[T0] = (D[tor[i]][:, T0]/(d+3)[:, None]).sum(0); return w/w.sum()
    def near(p, k=8): d, i = ka.query(p, k); w = (D[i]/(d+.15)[:, None]).sum(0); return w/w.sum()
    lows, highs = [], []; FOLD.clear()
    def flag(o, v): a = o.data.attributes.new('cloth', 'INT', 'FACE'); a.data.foreach_set('value', [v]*len(o.data.polygons))
    ib = g.acc(g.j['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1); bp = toB(np.linalg.inv(ib)[:, :3, 3]); hem = []
    for h, n, m in cloth:
        bm = bmesh.new(); bm.from_mesh(h.data); hem += [tuple(v.co*(1-k)+w.co*k) for e in bm.edges if len(e.link_faces) == 1 for v, w in [e.verts] for k in (0, .25, .5, .75)]; bm.free()
        lo = copyo(h); mod(lo, 'SUBSURF', levels=1); apply_all(lo); full = sum(len(p.vertices)-2 for p in lo.data.polygons); mod(lo, 'TRIANGULATE'); mod(lo, 'DECIMATE', ratio=min(1, n/full)); apply_all(lo); lo.data.materials.clear(); lo.data.materials.append(mat(m)); lo.data.shade_smooth(); flag(lo, 1); lows.append(lo)
        mod(h, 'SUBSURF', levels=3); apply_all(h); folds(h, bones, bp, 1+len(highs)); h.data.materials.clear(); h.data.materials.append(AOM); h.data.shade_smooth(); highs.append(h)
    glv = obj(g, ['Gloves']); KL = [(glv, GLOVE[name], 60, None)]
    total = sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o, *_ in KIT); 
    def smooth(o, ang): act(o); bpy.ops.object.shade_auto_smooth(angle=math.radians(ang)); apply_all(o)
    for o, m, ang, w in KIT+KL:
        o.data.materials.clear(); o.data.materials.append(mat(m)); apply_all(o)
        if w is not None:
            n_ = sum(len(p.vertices)-2 for p in o.data.polygons)
            if total > kit_tris and n_ > 60: mod(o, 'TRIANGULATE'); mod(o, 'DECIMATE', ratio=.75 if m[:5] in ('scarf', 'knitD') else max(.12, kit_tris/total)); apply_all(o)
            smooth(o, ang)
            for b in bones: o.vertex_groups.new(name=b)
            P = co(o)
            if w == 'rigid': c = torso(P.mean(0), 40); L = [(i, c) for i in range(len(P))]
            elif w == 'near': L = [(i, near(p)) for i, p in enumerate(P)]
            elif w == 'torso': L = [(i, torso(p)) for i, p in enumerate(P)]
            else: c = np.zeros(len(bones)); [c.__setitem__(bones.index(b), v) for b, v in w.items()]; L = [(i, c) for i in range(len(P))]
            for i, c in L:
                for b in np.nonzero(c > .01)[0]: o.vertex_groups[bones[b]].add([i], float(c[b]), 'REPLACE')
        else: smooth(o, ang)
        flag(o, 0); lows.append(o)
    for z in bpy.context.selected_objects: z.select_set(False)
    for o in lows: o.select_set(True)
    bpy.context.view_layer.objects.active = lows[0]; bpy.ops.object.join(); J = bpy.context.view_layer.objects.active; mod(J, 'TRIANGULATE'); apply_all(J)
    while J.data.uv_layers: J.data.uv_layers.remove(J.data.uv_layers[0])
    J.data.uv_layers.new(name='UV'); act(J); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=.001, area_weight=.4, margin_method='FRACTION'); bpy.ops.object.mode_set(mode='OBJECT'); roomy(J); print(name, 'laid out', len(J.data.polygons), 'of', total, round(time.time()-t0), 's', flush=True)
    me = J.data; nf = len(me.polygons); mi = np.empty(nf, int); me.polygons.foreach_get('material_index', mi); sl = [names.index(m.name.split('.')[0][2:]) for m in me.materials]; mi = np.array(sl)[mi]; cf = np.empty(nf, int); me.attributes['cloth'].data.foreach_get('value', cf)
    li = np.empty(nf*3, int); me.loops.foreach_get('vertex_index', li); uv = np.empty(nf*6); me.uv_layers[0].data.foreach_get('uv', uv); uv = uv.reshape(-1, 3, 2).copy(); uv[..., 1] = 1-uv[..., 1]; V = co(J); LN = np.empty(nf*9); me.corner_normals.foreach_get('vector', LN)
    # corners that share a point and its place in the picture belong to one flat piece
    _, tv = np.unique(np.concatenate([li[:, None], np.round(uv.reshape(-1, 2)*65536).astype(int)], 1), axis=0, return_inverse=True); bn = {b: bp[bones.index('Left'+b)] for b in ('UpLeg', 'Leg', 'Foot', 'Arm', 'ForeArm', 'Hand')}
    DD = dict(uv=uv, P=V[li].reshape(-1, 3, 3), N=LN.reshape(-1, 3, 3), mat=mi, names=names, cloth=cf, tv=tv.reshape(-1, 3), hem=np.array(hem), joints=bn)
    for i in range(len(me.materials)): me.materials[i] = AOM
    def part(v):
        o = copyo(J); bm = bmesh.new(); bm.from_mesh(o.data); L = bm.faces.layers.int['cloth']; bmesh.ops.delete(bm, geom=[f for f in bm.faces if f[L] != v], context='FACES'); bm.to_mesh(o.data); bm.free(); return o
    C, K = part(1), part(0); J.hide_render = True; sc.render.engine = 'CYCLES'; sc.cycles.use_denoising = False; sc.cycles.device = 'CPU'; sc.render.bake.margin = 6
    def pic(kind, px): im.image = bpy.data.images.new(kind, px, px, is_data=True); nt.nodes.active = im; [nt.links.remove(l) for l in list(out.inputs[0].links)]; nt.links.new((bs if kind == 'nor' else em).outputs[0], out.inputs[0]); return im.image
    get = lambda i, px: (np.array(i.pixels[:], np.float32).reshape(px, px, 4)[::-1, :, :3]*255+.5).clip(0, 255).astype(np.uint8)
    img = pic('ao', PX//2); sc.cycles.samples = 4
    for h in highs: h.hide_render = True
    C.hide_render = False; act(K); bpy.ops.object.bake(type='EMIT', use_clear=True)
    for h in highs: h.hide_render = False
    C.hide_render = True
    def onto(ty):
        for z in bpy.context.selected_objects: z.select_set(False)
        for h in highs: h.select_set(True)
        C.hide_render = False; C.select_set(True); bpy.context.view_layer.objects.active = C; bpy.ops.object.bake(type=ty, use_clear=False, use_selected_to_active=True, cage_extrusion=1.0, max_ray_distance=2.4)
    onto('EMIT'); ao = get(img, PX//2); ao = cv2.bilateralFilter(ao, 5, 25, 2); print(name, 'shade', round(time.time()-t0), 's', flush=True)
    img = pic('nor', PX); sc.cycles.samples = 1
    img.pixels.foreach_set(np.tile(np.array([.5, .5, 1, 1], np.float32), PX*PX))
    for h, P0, P1 in FOLD: setco(h, P1)
    onto('NORMAL'); nr = get(img, PX); print(name, 'folds', round(time.time()-t0), 's', flush=True)
    pickle.dump((DD, nr, ao), open(f'/tmp/sol2/out/{name}.pkl', 'wb'))
    del nr, ao, img
    for i in list(bpy.data.images): bpy.data.images.remove(i)
    for h in highs: bpy.data.objects.remove(h)
    bpy.data.orphans_purge(do_recursive=True); import subprocess; subprocess.run([sys.executable, 'paint.py', name], check=True, cwd=os.path.dirname(os.path.abspath(__file__))); tex = {k: f'/tmp/sol2/out/{name}_{k}.webp' for k in ('col', 'nor', 'orm')}
    write_glb(g, name, J, drop, ['Gloves'], tex, None); print('SOLDIER', name, 'worn tris', nf, 'kit before', total, round(time.time()-t0), 's', flush=True)
GLOVE = dict(ct_a='glovT', t_a='glovK')
def cargo(PN, s, m, v=73, back=0):
    """a bellows pocket on the outside of the thigh, with a buttoned flap"""
    LS = leg(PN, s); c = s*LS.rho*(math.pi/2+back)
    def pc(w, h_, d, v0, x0, r, sub=3, bulge=0):
        o = box(c-w/2, c+w/2, v0-h_/2, v0+h_/2, d, x0+d/2); mod(o, 'SUBSURF', levels=sub, subdivision_type='SIMPLE'); bevel(o, r, 2)
        for p in o.data.vertices: a, b = (p.co.x-c)/w*2, (p.co.z-v0)/h_*2; p.co.y -= bulge*max(0, 1-a*a)*max(0, 1-b*b)*(-p.co.y > x0+d*.5)*(1+.35*math.sin(p.co.x*1.3+p.co.z*.7))
        LS.wrap(o, .1); return o
    with Rec() as r:
        t(pc(15.5, 18, 1.5, v, -.3, .35, 3, .8), m, 60); t(pc(16.3, 6.2, .5, v+7.6, 1.35, .2, 3, .35), m, 60)
        for k in (-1, 1): b = ring([[0, .75], [.25, .75], [.3, .55]], 0, 0, 12, 'x', 0); LS.mount([b], c+k*5, v+5.7, 2.15); t(b, 'pol', 40)
    add(r, 'near')
def placket(TS, m):
    with Rec() as r: o = box(-2.3, 2.3, 111, 152, .5, .2); mod(o, 'SUBSURF', levels=4, subdivision_type='SIMPLE'); bevel(o, .15, 2); TS.wrap(o, .1); t(o, m, 60)
    add(r, 'torso')
def patch(SH, s, m, sz=(7, 5), v=138, lift=.35):
    """a badge on the upper arm, laid on the sleeve"""
    from mathutils.bvhtree import BVHTree
    me = SH.data; me.calc_loop_triangles(); bv = BVHTree.FromPolygons([v_.co.copy() for v_ in me.vertices], [tuple(t_.vertices) for t_ in me.loop_triangles]); A = Vector((s*20.2, -1.7, 145.8)); B = Vector((s*37.4, -1.8, 126.1)); d = (B-A).normalized(); out = Vector((s*-d.z*s, 0, d.x*s)) if 0 else Vector((s*abs(d.z), 0, abs(d.x))); f = d.cross(out).normalized(); c = A+d*8.5
    def at(a, b):
        p = c+f*((a-.5)*sz[0])-d*((b-.5)*sz[1]); h_ = bv.ray_cast(p+out*16, -out); q = h_[0]+h_[1]*lift if h_[0] else p+out*7; return tuple(q)
    with Rec() as r: o = mesh(*grid(14, 10, at)); mod(o, 'SOLIDIFY', thickness=.3, offset=0); t(o, m, 60)
    add(r, 'near')
def run(name):
    KIT.clear(); reset(); pl.T.clear(); g = Glb(name); ks = list(g.prims); cfg = SOLDIERS[name]
    top = [k for k in ks if k in ('Fatigue shirt', 'Techwear jacket')]; bot = [k for k in ks if k in ('Fatigue pants', 'Cargo pants')]; stay = ('Skin', 'Eyes')
    sh, pn = obj(g, top), obj(g, bot); SH = drape(sh, lambda p: 1.0, .08); PN = drape(pn, lambda p: 1.35+.25*max(0, 1-abs(p[2]-34)/14), .10); bpy.data.objects.remove(sh); bpy.data.objects.remove(pn)
    a = co(PN); s = np.sign(a[:, 0]); ax = s*(15.2+(55-a[:, 2]).clip(0)*.102); ay = -2.7+(55-a[:, 2]).clip(0)*.033; k = 1-.13*np.clip((46-a[:, 2])/16, 0, 1); a[:, 0] = ax+(a[:, 0]-ax)*np.where(a[:, 2] < 46, k, 1); a[:, 1] = ay+(a[:, 1]-ay)*np.where(a[:, 2] < 46, k, 1); setco(PN, a)   # straighter below the knee
    TS = torso_surf([SH]); HS = headgeo(g); cfg['kit'](g, TS, HS, SH, PN); BT.boots_on(g, 'bootT', 'sole', 'webK')
    if name == 'ct_a': cargo(PN, 1, cfg['bot']); patch(SH, 1, 'badge'); patch(SH, -1, 'badge')
    else: cargo(PN, 1, cfg['bot']); cargo(PN, -1, cfg['bot']); placket(TS, cfg['top'])
    finish_ue(g, name, [(SH, 15000, cfg['top']), (PN, 11000, cfg['bot'])], [k for k in ks if k not in stay])
if __name__ == '__main__':
    for n in ARGV: run(n)
