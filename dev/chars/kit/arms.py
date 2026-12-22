# First-person arms: gloves and sleeves to match the soldiers. Same skeleton and glove fit as before, so every grip still holds.
from soldiers import *
import soldiers as so
MAT.update(palmT=('4e4433', '443b2c', .78, 0, 0, '7a6c52', .7, .6, 3, .7), palmK=('1f1e1d', '191817', .7, 0, 0, '45423e', .7, .5, 3, .7), padT=('4b4334', '40392c', .8, 0, 0, '6a5f49', .3, .5, 4, .5), padK=('232425', '1c1d1e', .6, 0, 0, '3e4041', .35, .45, 3, .4))
WEAVE['padT'] = 1; MSIZE.update(palmT=6, palmK=6, padT=6, padK=6, glovT=6, glovK=6)
FN = ['Index', 'Middle', 'Ring', 'Pinky']; U = lambda v: v/np.linalg.norm(v)
def binds(g): ib = g.acc(g.j['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1); return np.linalg.inv(ib), ib
def sleeve(g):
    """the camouflage shirt's sleeves, carried over to this body's slightly different skeleton"""
    c = Glb('vm_ct'); d = c.get('Fatigue shirt'); M = binds(g)[0] @ binds(c)[1]; P = np.c_[d['P'], np.ones(len(d['P']))]; Q = np.einsum('vk,vkij,vj->vi', d['W'], M[d['J']], P)[:, :3]; d['P'] = Q
    keep = (np.abs(Q[d['I']][:, :, 0]).mean(1) > .165) & (Q[d['I']][:, :, 1].mean(1) < 1.56); d['I'] = d['I'][keep]; us, iv = np.unique(d['I'], return_inverse=True); d = dict(P=Q[us], J=d['J'][us], W=d['W'][us], I=iv.reshape(-1, 3))
    class F: bones = g.bones; get = staticmethod(lambda k: d)
    return obj(F, ['x'])
class Hand:
    def __init__(s, g, glove, sd):
        B = {n: toB(m[None, :3, 3])[0] for n, m in zip(g.bones, binds(g)[0])}; b = lambda n: B[sd+'Hand'+n]; s.sd, s.b, s.s = sd, b, 1 if sd == 'Left' else -1
        s.O = b('Middle1'); s.F = U(sum(b(f+'1') for f in FN)/4-b('')); a = b('Pinky1')-b('Index1'); s.A = U(a-s.F*a.dot(s.F)); s.D = np.cross(s.A, s.F); s.D = s.D if s.D[0]*s.s > 0 else -s.D; s.w = b(''); s.el = B[sd+'ForeArm']
        bm = bmesh.new(); bm.from_mesh(glove.data); s.T = BVHTree.FromBMesh(bm); bm.free()
        s.seg = [(b(f+str(i)), b(f+str(i+1)), f, i) for f in FN+['Thumb'] for i in (1, 2, 3)]
    def hit(s, o, d, far=8): r = s.T.ray_cast(Vector(o+d*far), Vector(-d), far*1.6); return np.array(r[0]) if r[0] else None
    def pad(s, O, F, D, wid, l0, l1, h, m, wt, n=13, k=11, bump=None, taper=0, ang=50):
        """a moulded pad: a rounded sheet laid on the glove from above, its rim sunk into the cloth"""
        A = U(np.cross(F, D)); G = []; last = None
        for i in range(n):
            for j in range(k):
                a, f = i/(n-1)*2-1, j/(k-1)*2-1; q = max(abs(a), abs(f)); e = (abs(a)**5+abs(f)**5)**.2; sc_ = q/e if e > 1e-6 else 1; ww = wid/2*(1-taper*(f*.5+.5)); p = O+A*a*sc_*ww+F*(l0+(l1-l0)*(f*sc_*.5+.5)); c = s.hit(p, D); c = last if c is None else c; last = c
                rim = min(1, (1-q)/.24); hh = -.12+(h+.12)*math.sin(rim*math.pi/2)**.7+(bump(a*sc_, f*sc_)*rim if bump else 0); G.append((p+D*(np.dot(c-p, D)))+D*hh)
        H_ = np.array(G).reshape(n, k, 3)
        for _ in range(2): Z = H_.copy(); Z[1:-1, 1:-1] = (H_[1:-1, 1:-1]*4+H_[2:, 1:-1]+H_[:-2, 1:-1]+H_[1:-1, 2:]+H_[1:-1, :-2])/8; H_ = Z
        o = mesh([tuple(p) for p in H_.reshape(-1, 3)], [[i*k+j, i*k+j+1, (i+1)*k+j+1, (i+1)*k+j] for i in range(n-1) for j in range(k-1)]); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.normal_update()
        if sum((f.normal.dot(Vector(D)) for f in bm.faces)) < 0: bmesh.ops.reverse_faces(bm, faces=bm.faces)
        bm.to_mesh(o.data); bm.free(); KIT.append((o, m, ang, wt))
    def ring(s, at, wid, th, m, off=.12, wt='near', T=None, n=30, gap=0):
        ax = U(s.w-s.el); c = s.w+ax*at; e1 = U(np.cross(ax, s.F+s.D*.3)); e2 = np.cross(ax, e1); pts = []
        for i in range(n+1):
            q = 2*math.pi*(i/n)*(1-gap); d = e1*math.cos(q)+e2*math.sin(q); r = (T or s.T).ray_cast(Vector(c+d*9), Vector(-d), 9); p = np.array(r[0]) if r[0] else c+d*3.2; pts.append(p+d*off)
        pts = np.array(pts); 
        if not gap: pts[-1] = pts[0]
        with Rec() as r: strip(pts, wid, th, m, tuple(ax))
        add(r, wt)
def detail(o, hs):
    """the fine glove: seams between palm and back, stretch ridges behind each joint, small wrinkles; and which part is leather"""
    from mathutils import noise as nz
    mod(o, 'SUBSURF', levels=2); apply_all(o); P, N = co(o), nor(o); L = np.zeros(len(P)); X = np.zeros(len(P))
    for i, (p, n) in enumerate(zip(P, N)):
        h = hs[0] if p[0]*hs[0].s > 0 else hs[1]; best = None
        for a, b, f, k in h.seg:
            t_ = (p-a).dot(b-a)/(b-a).dot(b-a); c = a+(b-a)*min(1, max(0, t_)); q = np.linalg.norm(p-c)
            if best is None or q < best[0]: best = (q, f, k, t_, np.linalg.norm(b-a), b-a)
        q, f, k, t_, ln, v = best; D = h.D
        if f == 'Thumb': D = U(h.D*.75-h.A*.65)
        v = U(v); D = U(D-v*D.dot(v)); palm = n.dot(D); hand = (p-h.O).dot(h.F) < -.2 and f != 'Thumb'; tip = (k == 3 and t_ > .35)
        edge = palm+.18; L[i] = 1 if edge < 0 or tip else 0; e2 = abs(edge)
        if tip: e2 = min(e2, abs(t_-.35)*ln/.9)
        g = -.11*math.exp(-(e2/.07)**2)
        if not hand and palm > .15:                                    # ridges over the finger joints
            for jt, jl in ((0, k > 1), (1, k < 3)):
                d = (t_-jt)*ln
                if jl and abs(d) < .85: g += .055*math.cos(d*2*math.pi/.42)*(1-(d/.85)**2)*min(1, (palm-.15)*3)
        w = nz.fractal(Vector(p)*.9, .8, 2.1, 4)*.05+nz.fractal(Vector((p.dot(h.F)*1.6, p.dot(h.A)*.5, p.dot(h.D)*.5)), .8, 2, 3)*.05; X[i] = g+w
    setco(o, P+N*X[:, None]); return L
def build(name, top, glv, palm, pad, web, seed):
    KIT.clear(); reset(); pl.T.clear(); g = Glb(name); gl = obj(g, ['Gloves']); hs = [Hand(g, gl, 'Left'), Hand(g, gl, 'Right')]; hi = copyo(gl); L = detail(hi, hs); fm = [int(L[list(p.vertices)].mean() > .5) for p in hi.data.polygons]
    sl = sleeve(g); SL = drape(sl, lambda p: .75, .09, 44); bm = bmesh.new(); bm.from_mesh(sl.data); TT = BVHTree.FromBMesh(bm); bm.free(); bpy.data.objects.remove(sl); from mathutils import noise as nz
    mod(SL, 'SUBSURF', levels=1); apply_all(SL); P, N = co(SL), nor(SL)
    kill = np.zeros(len(P), bool)
    for h in hs:                                                    # the cuff: gathered in to the wrist, and the crumpled hem below it cut off
        ax = U(h.w-h.el); S_ = np.where((P[:, 0]*h.s > 0) & (P[:, 2] < 135))[0]
        for i in S_:
            q = P[i]-h.w; a = q.dot(ax)
            if a < -26: continue
            c = h.w+ax*a; d = P[i]-c; R = np.linalg.norm(d); d = d/max(R, 1e-6); hit = lambda T: (lambda e: np.linalg.norm(np.array(e[0])-c) if e[0] else None)(T.ray_cast(Vector(c+d*11), Vector(-d), 11)); g0, t0 = hit(h.T) or 3.2, hit(TT)
            s_ = lambda z: (lambda z: z*z*(3-2*z))(min(1, max(0, z))); k = s_((a+13)/8.5); base = (g0+.5)*k+((t0 or R)+.1)*(1-k); lim = .25+1.0*s_(-(a+3.5)/20); ex = max(R-base, -.5); lim2 = lim*(1-math.exp(-ex/lim)) if ex > 0 else ex*.5
            w = s_((a+26)/7); P[i] = c+d*(R*(1-w)+(base+lim2)*w); kill[i] = a > -3.7
    setco(SL, P); N = nor(SL); cu = lambda a: min(1, max(.15, (-a-6)/5))
    for i, p in enumerate(P):                                       # pressed-in creases that run round the arm, on top of the hanging folds
        h = hs[0] if p[0]*hs[0].s > 0 else hs[1]; ax = U(h.w-h.el); a = p.dot(ax); a_ = (p-h.w).dot(ax); q = Vector(p-ax*a); w = nz.noise(Vector((a*.33+nz.noise(q*.2*cu(a_))*2.2, q.x*.1, q.y*.1+q.z*.1+h.s*9))); w2 = nz.noise(Vector((a*.75, q.x*.16+5, (q.y+q.z)*.16))); P[i] = p+N[i]*((.5-abs(w)*1.9)*.55*cu(a_)+(.4-abs(w2)*1.8)*.2*cu(a_))
    setco(SL, P); bm = bmesh.new(); bm.from_mesh(SL.data); bm.verts.ensure_lookup_table(); bmesh.ops.delete(bm, geom=[bm.verts[i] for i in np.where(kill)[0]], context='VERTS'); bm.to_mesh(SL.data); ST = BVHTree.FromBMesh(bm); bm.free()
    for h in hs:
        H1 = {h.sd+'Hand': 1}; idx, pk = (h.b('Index1')-h.O).dot(h.A), (h.b('Pinky1')-h.O).dot(h.A); mid = (idx+pk)/2; kn = [(h.b(f+'1')-h.O).dot(h.A)-mid for f in FN]; wd = pk-idx+2.3; sg = np.sign(np.dot(np.cross(h.F, h.D), h.A))
        h.pad(h.O+h.A*mid, h.F, h.D, wd, -2.0, .75, .42, pad, H1, 33, 13, lambda a, f: .34*max(math.exp(-((a*sg*wd/2-q)/.62)**2) for q in kn)*math.exp(-((f-.15)/.6)**2))
        h.pad(h.O+h.A*mid, h.F, h.D, wd*.72, -5.6, -2.7, .2, glv, H1, 17, 13, lambda a, f: .07*math.cos(a*11))
        for f in FN:
            for i, (l0, l1, w_) in ((1, (.33, .80, 1.35)), (2, (.24, .78, 1.2))):
                a, b = h.b(f+str(i)), h.b(f+str(i+1)); v = b-a; ln = np.linalg.norm(v); v = v/ln; D = U(h.D-v*h.D.dot(v)); w2 = w_*(.86 if f == 'Pinky' else 1); h.pad(a, v, D, w2, ln*l0, ln*l1, .2 if i == 1 else .14, pad if i == 1 else palm, {h.sd+'Hand'+f+str(i): 1}, 9, 9)
        h.ring(-.6, 2.3, .22, web); ax = U(h.w-h.el)
        D = U(h.D-ax*h.D.dot(ax)); 
        with Rec() as r: h.ring(-.6, 1.9, .26, pad, .3, 'near', None, 9, .72)
        T0 = ST; c = -5.2; h.ring(c, 3.0, .3, top, .1, 'near', T0, 34); h.ring(c, 2.0, .3, web, .32, 'near', T0, 10, .74)
    cl = [(SL, 5200, top), (hi, 99999, ((glv, palm), fm), gl)]; drop = list(g.prims); finish_soldier(g, name, cl, drop, {}, 2048, 9000)
if __name__ == '__main__':
    A = dict(vm_ct=('cloA', 'glovT', 'palmT', 'padT', 'web', 3), vm_t=('cloC', 'glovK', 'palmK', 'padK', 'webK', 5))
    for n in sys.argv[1:]: build(n, *A[n])
