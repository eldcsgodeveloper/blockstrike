# a laced combat boot, modelled round the foot: sole with lugs, toe cap, heel counter, ankle panel, tongue, laces and a padded collar
from soldiers import *
def lerpT(T, z):
    for (a, *p), (b, *q) in zip(T, T[1:]):
        if z <= b: k = max(0, min(1, (z-a)/(b-a))); k = k*k*(3-2*k); return [x+(y-x)*k for x, y in zip(p, q)]
    return list(T[-1][1:])
#      height, front, back, half width at the ankle, half width at the ball
SL = [(1.6, 21.2, 6.6, 3.9, 5.2), (3.4, 21.4, 6.9, 4.0, 5.3), (5.0, 20.6, 6.8, 4.0, 5.1), (6.4, 18.0, 6.5, 3.95, 4.8), (7.8, 14.2, 6.2, 3.9, 4.4), (9.4, 11.2, 5.9, 3.9, 4.1), (12, 8.7, 5.6, 4.2, 4.3), (16, 7.6, 5.9, 4.7, 4.7), (20, 7.5, 6.7, 5.3, 5.3), (24.5, 7.7, 7.3, 5.8, 5.8)]
def outline(z, q, grow=0):
    """a level slice through the boot at height z: q goes round from the toe"""
    F, B, wa, wb = lerpT(SL, z); c, s = math.cos(q), math.sin(q); f = (F if c > 0 else B)*(abs(c)**.92)*(1 if c > 0 else -1); t_ = max(0, min(1, f/12.0)); w = wa+(wb-wa)*(t_*t_*(3-2*t_)); return (w+grow)*(1 if s > 0 else -1)*abs(s)**(.80 if c > 0 else .9), f+grow*c
def boot(side, m, sole, lace, FT):
    ax, ay, yaw = FT; S_ = 1 if side > 0 else -1
    def W(x, f, z): return (ax+x*math.cos(yaw)+f*math.sin(yaw)*1.0, ay-f*math.cos(yaw)+x*math.sin(yaw), z)
    n, mm = 72, 34; Z = [1.6+22.9*(j/(mm-1))**1.12 for j in range(mm)]
    def up(i, j):
        q = i*2*math.pi; z = Z[int(round(j*(mm-1)))]; x, f = outline(z, q); L = math.hypot(x, f) or 1; d = 0
        toe = (f > 13.5+.05*x*x) and z < 7.6; heel = f < -1.2-.35*(z-3) and z < 9.4; d += .16 if toe else 0; d += .16 if heel else 0; pan = 10.5 < z < 14.5 and f < 4.2; d += .28*math.sin((z-10.5)/4*math.pi) if pan else 0
        cr = math.exp(-((f-10.4)/2.3)**2)*max(0, math.sin((f-7)*2.4+.5*x))*.16*(z > 4.5); d -= cr*1.0; d += .35*max(0, (z-22.6)/1.9)
        d -= .10*max(0, math.sin(z*1.55+.6*math.sin(q*2)))*(9 < z < 21)*(abs(x) > 2)          # it creases where the ankle bends
        return W(x*(1+d/L), f*(1+d/L), z)
    o = mesh(*grid(n+1, mm, up)); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.03); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free(); mod(o, 'SOLIDIFY', thickness=.35, offset=-1); t(o, m, 50)
    # sole: midsole, then lugs cut into its edge and a raised heel
    V, F = [], []; rows = [(0, -.35), (.25, .12), (1.0, .22), (1.05, .10), (1.35, .10), (1.4, .42), (2.25, .40), (2.5, .05)]; N = 120
    for r, (z, g) in enumerate(rows):
        for i in range(N): 
            q = 2*math.pi*i/N; x, f = outline(2.4, q, g); lug = (z < 1.03) and (i//3) % 2 == 0; arch = max(0, 1-abs(f-3.2)/3.4); k = 1-(.05 if lug else 0); zz = z+(.75*arch if z < .3 else 0); V.append(W(x*k, f*k, zz))
    for r in range(len(rows)-1): F += [[r*N+i, r*N+(i+1) % N, (r+1)*N+(i+1) % N, (r+1)*N+i] for i in range(N)]
    F += [list(range(N))[::-1], [(len(rows)-1)*N+i for i in range(N)]]; o = mesh(V, F); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free(); t(o, sole, 40)
    # tongue and lacing up the front
    front = lambda z, x, h: (lambda F_: W(x, F_*(1-(abs(x)/6.2)**2.2*.5)+h, z))(lerpT(SL, z)[0])
    ZL = [7.2+i*1.75 for i in range(9)]
    for i, z in enumerate(ZL):
        a = 1.75 if i < 4 else 1.95; L = [front(z+dz, x, .34+.18*(1-(x/a)**2)) for x, dz in ((-a, 0), (-a*.5, .1), (0, .18), (a*.5, .1), (a, 0))]; tube([(p[0], p[2], -p[1]) for p in L], .17, lace, 6)
        if i < len(ZL)-1:
            for k in (-1, 1): L = [front(z+(ZL[i+1]-z)*w, k*(-a+2*a*w), .38+.2*math.sin(w*math.pi)) for w in (0, .25, .5, .75, 1)]; tube([(p[0], p[2], -p[1]) for p in L], .15, lace, 5)
        for k in (-1, 1): p = front(z, k*(a+.12), .16); o = box(-.34, .34, -.34, .34, .3, .15); bevel(o, .12, 2); o.data.transform(Matrix.Translation(p) @ Matrix.Rotation(yaw+k*.5, 4, 'Z')); t(o, 'gun', 40)
    for k in (-1, 1):   # a bow, tucked
        p = front(ZL[-1]+.4, 0, .6); tube([(p[0]+k*x*math.cos(yaw), p[2]+dz, -p[1]+dy) for x, dz, dy in ((0, 0, 0), (1.2, .7, .25), (2.1, .2, .1), (1.3, -.5, .3), (.1, -.05, .1))], .14, lace, 5)
def boots_on(g, m, sole='sole', lace='webK'):
    ib = g.acc(g.j['skins'][0]['inverseBindMatrices']).reshape(-1, 4, 4).transpose(0, 2, 1); bp = dict(zip(g.bones, toB(np.linalg.inv(ib)[:, :3, 3])))
    P = toB(g.get('Shoes')['P'])
    for s, nm in ((1, 'Left'), (-1, 'Right')):
        Q = P[P[:, 0]*s > 0]; a = bp[nm+'Foot']; b = bp[nm+'Toe_End']; yaw = math.atan2(b[0]-a[0], -(b[1]-a[1])); L = Q[:, 1].max()-Q[:, 1].min(); yh = Q[:, 1].max()
        heel = Q[Q[:, 1] > yh-5][:, 0]; toe = Q[Q[:, 1] < Q[:, 1].min()+5][:, 0]; hx, tx = (heel.min()+heel.max())/2, (toe.min()+toe.max())/2; yaw = math.atan2(tx-hx, L-5)
        ax, ay = hx+math.sin(yaw)*4.4, yh-6.9
        with Rec() as r: boot(s, m, sole, lace, (float(ax), float(ay), float(yaw)))
        add(r, 'near')
