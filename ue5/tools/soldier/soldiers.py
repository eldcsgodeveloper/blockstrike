from bodylib import *
MAT.update(
 # cloth: base, second tone, roughness, metal, rust, faded edge, how much, dirt, bump size, bump
 cloA=('8d8468', '7f775d', .96, 0, 0, 'a89f82', .13, .55, 7, .9), cloB=('7a7560', '6d6854', .96, 0, 0, '968f78', .13, .55, 7, .9), panB=('6f6a55', '625d49', .96, 0, 0, '8c866e', .13, .6, 7, .9),
 cloC=('5a5a48', '4c4c3c', .97, 0, 0, '7a7862', .13, .65, 6, 1), panC=('4b463d', '3f3b33', .97, 0, 0, '6c665a', .13, .7, 6, 1), cloD=('45484a', '393c3e', .95, 0, 0, '66696a', .13, .6, 7, .9), panD=('5b5346', '4e473b', .97, 0, 0, '7a7162', .13, .7, 6, 1),
 ny=('5b5a47', '504f3e', .9, 0, 0, '7d7b66', .55, .55, 9, .9), nyT=('83765a', '75694f', .9, 0, 0, 'a3967a', .55, .55, 9, .9), nyB=('5a4a36', '4c3e2d', .92, 0, 0, '7c6a50', .55, .6, 9, .9), nyK=('2b2d2e', '232526', .88, 0, 0, '4a4d4e', .55, .5, 9, .9), web=('4a4938', '403f30', .92, 0, 0, '6b6a55', .5, .5, 12, .9), webK=('202223', '1a1b1c', .9, 0, 0, '3c3e3f', .5, .4, 12, .9),
 helm=('6d6a54', '605d49', .85, 0, 0, '8b8870', .6, .6, 3, .6), pol=('27292a', '1f2122', .5, 0, 0, '4a4d4e', .6, .35, 2, .3), polT=('6a5f49', '5d533f', .55, 0, 0, '8a7f66', .6, .4, 2, .3), foam=('17181a', '1d1e20', .98, 0, 0, '2a2b2d', .2, .4, 6, .6), lens=('0e1213', '141a1b', .08, .1, 0, '141a1b', 0, .08, 1, 0), lensA=('3a2a12', '463316', .08, .1, 0, '3a2a12', 0, .08, 1, 0),
 scarfA=('8a7b5c', '7a6c50', .98, 0, 0, 'a5977a', .3, .5, 7, 1), scarfC=('6f3f34', '61362c', .98, 0, 0, '8c5a4c', .3, .55, 7, 1), knitD=('33363a', '2b2e31', .98, 0, 0, '4b4f54', .3, .4, 5, 1.2), boot=('6a5840', '5a4a35', .9, 0, 0, '8a765a', .7, .8, 3, .7), bootK=('262422', '1e1c1b', .75, 0, 0, '4c4640', .7, .75, 3, .7), sole=('1c1b1a', '232120', .95, 0, 0, '3a3632', .4, .7, 3, .5),
 glovT=('6f6248', '60553e', .92, 0, 0, '8c7e62', .6, .6, 5, .8), glovK=('242526', '1d1e1f', .85, 0, 0, '464849', .6, .5, 5, .8), gun=('2c2e30', '242628', .42, .7, 0, '6c6f72', .7, .3, 2, .1), magK=('3a2c22', '32261d', .6, .1, 0, '5e4a3a', .6, .4, 2, .2))
CAMO.update(cloA=[('6b6a4c', 11, .53, (1, 1, 2.0)), ('55462f', 8, .575, (1, 1, 2.2)), ('a99e7e', 6, .60, (1, 1, 2.4))], helm=[('6b6a4c', 8, .53, (1, 1, 1.6)), ('55462f', 6, .575, (1, 1, 1.8))], panB=[('565a43', 10, .53, (1, 1, 1.8)), ('4b3f2c', 7, .58, (1, 1, 2)), ('92896c', 5, .61, (1, 1, 2.2))],
 scarfC=[('b8a488', .9, .6, (1, 1, .35)), ('2e2a28', .9, .6, (.35, .35, 1))], scarfA=[('4f4a38', 2, .59, (1, 1, 1))])
for k in ('cloA', 'cloB', 'panB', 'cloC', 'panC', 'cloD', 'panD', 'ny', 'nyT', 'nyB', 'nyK', 'web', 'webK', 'scarfA', 'scarfC', 'knitD', 'glovT', 'glovK'): WEAVE[k] = 1; MSIZE[k] = 16 if k[:2] in ('cl', 'pa') else 8
for k in ('helm', 'pol', 'polT', 'gun', 'magK', 'boot', 'bootK', 'sole', 'lens', 'lensA', 'foam'): MSIZE[k] = 9
S = (-1, 1)
# ---------- pieces, built with their back at x = 0 and centred on 0, 0 ----------
def rb(u1, u2, v1, v2, x1, x2, m, r=.6, seg=2): return bx(u1, u2, v1, v2, x1, x2, m, r, seg, 40)
def pouch(w, h, d, m, wb, mag=None, flap=True, n=1):
    b = box(-w/2, w/2, -h/2, h/2, d, d/2); mod(b, 'SUBSURF', levels=2, subdivision_type='SIMPLE')
    for p in b.data.vertices: q = -p.co.y/d; p.co.y -= .35*math.cos(p.co.x/w*math.pi)*math.cos(p.co.z/h*math.pi)*(q > .9); p.co.x *= 1-.05*(q > .9)
    bevel(b, .5, 2); t(b, m, 45)
    if mag:
        for k in range(n): u = (k-(n-1)/2)*(w/n); o = plate([(u-w/n*.4, h*.2), (u+w/n*.4, h*.2), (u+w/n*.4, h/2+3.2), (u-w/n*.4, h/2+3.9)], d*.62, d*.5); bevel(o, .3, 2); t(o, mag)
    if flap: f = rb(-w/2-.1, w/2+.1, h/2-h*.34, h/2+.25, -.1, d+.55, m, .5); rb(-1.3, 1.3, h/2-h*.52, h/2-h*.02, d+.3, d+.75, wb, .15)
    else: rb(-w/2-.15, w/2+.15, -h*.08, h*.08, .2, d+.45, wb, .2)
    if not flap and mag: [rb(-.35+(k-(n-1)/2)*(w/n), .35+(k-(n-1)/2)*(w/n), -h*.3, h/2+1.5, d+.2, d+.5, wb, .12) for k in range(n)]
def molle(w, v0, rows, wb, x=0, gap=3.8):
    for k in range(rows): v = v0-k*gap; o = box(-w/2, w/2, v-1.25, v+1.25, .3, x+.1); mod(o, 'SUBSURF', levels=3, subdivision_type='SIMPLE'); [setattr(p.co, 'y', p.co.y-.12*abs(math.sin(p.co.x*.82))) for p in o.data.vertices]; t(o, wb, 60)
def radio(m, wb):
    pouch(6.6, 12, 4, m, wb, None, False); rb(-2.7, 2.7, 2, 10.4, .8, 3.6, 'pol', .5); t(ring([[10.2, 1], [11.6, 1], [11.8, .7]], 0, 2.2, 12, 'v', 1.3), 'pol'); tube([(-1.6, 10, 2.2), (-1.6, 14, 2.2), (-1.7, 22, 2.0), (-2.2, 33, 1.2)], .36, 'pol', 7); tube([(-1.6, 10, 2.2), (-1.6, 14.4, 2.2)], .65, 'pol', 9)
def ifak(m, wb): pouch(11, 13, 6, m, wb, None, True); rb(-2.6, 2.6, -4.6, -1.6, 6.1, 6.5, 'white', .15); rb(-.45, .45, -4.2, -2, 6.4, 6.62, 'paintR', .05); rb(-1.6, 1.6, -3.5, -2.7, 6.4, 6.62, 'paintR', .05)
def nadeP(m, wb): t(ring([[-5, 2.4], [-4.6, 2.9], [4, 2.9], [4.6, 2.5]], 0, 2.9, 18, 'v'), m, 50); t(ring([[4.4, 1.2], [6, 1.2], [6.6, .8]], 0, 2.9, 12, 'v'), 'gun'); rb(-.9, .9, -4, 6.8, 5.4, 5.9, wb, .15)
def holster(wb):
    p = plate([(-4.2, 9), (4.4, 9), (4.8, 2), (3.4, -10), (-2.2, -10), (-4.4, -2)], 3.4, 2.4); bevel(p, .8, 3); t(p, 'pol'); g = plate([(-3.4, 8), (3.6, 8), (4.8, 15.4), (.2, 16.4), (-3.2, 11)], 2.6, 2.4); bevel(g, .5, 2); t(g, 'gun'); g2 = rb(-3.6, 3.2, 8.6, 11.4, 1.3, 3.5, 'gun', .3); rb(-5, 5, 1, 4, 0, .8, 'pol', .3)
def kneepad(m, wb):
    o = mesh(*grid(18, 20, lambda a, b: ((a-.5)*15*(1-.24*abs(2*b-1)**3), -(1.0+3.2*math.cos((a-.5)*2.5)*math.cos((b-.5)*2.4)), (b-.5)*19))); mod(o, 'SOLIDIFY', thickness=1.3, offset=0); t(o, m, 60)
    c = mesh(*grid(14, 14, lambda a, b: ((a-.5)*9.6*(1-.2*abs(2*b-1)**2), -(2.0+3.1*math.cos((a-.5)*1.7)*math.cos((b-.5)*1.5)), (b-.5)*12))); mod(c, 'SOLIDIFY', thickness=.8, offset=0); t(c, 'pol' if wb == 'webK' else 'polT', 60)
    for k in (-1, 0, 1): rb(-3.2, 3.2, k*3-.5, k*3+.5, 4.9, 5.55, 'pol' if wb == 'webK' else 'polT', .25)
def grid(n, m, f): return [f(i/(n-1), j/(m-1)) for i in range(n) for j in range(m)], [[i*m+j, (i+1)*m+j, (i+1)*m+j+1, i*m+j+1] for i in range(n-1) for j in range(m-1)]
def pack(w, h, d, m, wb):
    o = box(-w/2, w/2, -h/2, h/2, d, d/2); mod(o, 'SUBSURF', levels=3, subdivision_type='SIMPLE'); R = random.Random(3)
    for p in o.data.vertices:
        a, b, q = p.co.x/w*2, p.co.z/h*2, -p.co.y/d; p.co.x *= 1-.13*max(0, b)**2-.06*q; p.co.y -= (1.6*math.cos(a*1.45)*math.cos(b*1.45)+.35*math.sin(b*9+a*2)*math.cos(a))*(q > .5); p.co.z += .5*math.sin(a*4)*(b > .9)
    bevel(o, 1.6, 3); t(o, m, 55); pouch_at(w*.82, h*.42, 4.6, m, wb, 0, -h*.2, d+.9); rb(-w*.36, w*.36, h*.16, h*.38, d+.9, d+2.2, m, .6); molle(w*.7, h*.35, 2, wb, d+2.3, 3.2)
    for s in S: rb(s*w*.36-1.2, s*w*.36+1.2, -h*.46, h*.5, d+.5, d+1.5, wb, .15); [rb(s*w*.5-.4, s*w*.5+.7, v-1.3, v+1.3, 1, d-1, wb, .2) for v in (-h*.25, h*.2)]
    rb(-3.4, 3.4, h/2-.4, h/2+1.6, 1, 2, wb, .4)
def pouch_at(w, h, d, m, wb, u, v, x):
    with Rec() as r: pouch(w, h, d, m, wb)
    for q in r.L: q[0].data.transform(Matrix.Translation((u, -x, v))); pl.T.append(q)
def scarf(cx, cy, z0, m, seed=1, r=(8.4, 9.6), h=9, drape_=True, up=0):
    """a loosely wound neck cloth: folded rolls round the neck and a point hanging on the chest"""
    R = random.Random(seed); ph = [R.uniform(0, 6) for _ in range(9)]
    for k, (dz, gr, fat) in enumerate(((0, 1.35, 3.1), (3.3+up*.3, .9, 2.9), (6.0+up, .25, 2.4))):
        def f(a, b, k=k, dz=dz, gr=gr, fat=fat):
            q = a*2*math.pi; e = b*2*math.pi; wv = 1.1*math.sin(2*q+ph[k])+.7*math.sin(5*q+ph[k+4]); fold = .62*(1-2*abs(math.sin(2.5*e+1.5*q+wv+ph[k])))+.42*(1-2*abs(math.sin(4.5*e-2*q+1.4*wv+ph[k+3])))+.25*math.sin(3*q+ph[k+5]); sec = fat*(1+.24*math.sin(2*q+ph[k])+.17*fold); rad = gr+sec*.72*math.cos(e)+.28*fold; front = -math.cos(q)
            z = z0+dz+sec*.70*math.sin(e)+1.3*math.sin(q+ph[k])-(1.6 if k < 2 else .9)*max(0, math.cos(q))+.25*fold; return (cx+(r[0]+rad)*math.sin(q), cy-(r[1]+rad)*math.cos(q), z)
        o = mesh(*grid(121, 41, f)); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.02); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free(); t(o, m, 70)
def headgeo(g):
    H = np.concatenate([toB(g.get(k)['P']) for k in ('Skin',)]); return Surf(H, lambda v: (0, -5.6), 160, 184, 60, 1)
def shell(cx, cy, cz, a, bf, bb, h, rim, n=52, m=15, th=1.0, bump=None):
    """helmet or cap crown; rim(q) is the height of its edge going round from the front"""
    def f(i, j):
        q = i*2*math.pi; c, s = math.cos(q), math.sin(q); e = j*math.pi/2*1.18; zr = rim(q); b = bf if c > 0 else bb; z = cz+h*math.cos(e); rr = math.sin(min(e, math.pi/2)); 
        if z < zr or e > math.pi/2: z = max(zr, z if e <= math.pi/2 else cz-(e-math.pi/2)*h*1.1)
        k = 1+(bump(q, j) if bump else 0); return (cx+a*s*rr*k, cy-b*c*rr*k, z)
    o = mesh(*grid(n+1, m, f)); bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.03); bmesh.ops.dissolve_degenerate(bm, dist=.02, edges=bm.edges); bmesh.ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(o.data); bm.free(); mod(o, 'SOLIDIFY', thickness=th, offset=0); return o
def helmet(m, wb, goggles=None, rails=True, nvg=True):
    cy, cz = -5.2, 175.6; A, BF, BB, HH = 10.0, 12.0, 11.9, 11.7; rim = lambda q: 178.4-1.1*math.sin(q)**2-(1-math.cos(q))*.5*7.2*(1-.42*math.sin(q)**2)+2.6*math.exp(-((abs(((q+math.pi) % (2*math.pi))-math.pi)-1.62)/.5)**2)
    t(shell(0, cy, cz, A, BF, BB, HH, rim, 56, 18, 1.0, lambda q, j: .006*math.sin(7*q+j*9)*math.sin(j*3)), m, 50)
    e = [(A*math.sin(q)*1.01, cy-(BF if math.cos(q) > 0 else BB)*math.cos(q)*1.01, rim(q)) for q in np.linspace(0, 2*math.pi, 49)]; tube([(a, c, -b) for a, b, c in e], .62, 'foam', 7)
    if nvg: s = plate([(-2.7, 181), (2.7, 181), (2.2, 185.2), (-2.2, 185.2)], 1.3); [setattr(p.co, 'y', p.co.y+cy-BF*.985+(p.co.z-181)*.62) for p in s.data.vertices]; bevel(s, .3, 2); t(s, 'pol'); rb(-1.1, 1.1, 182.2, 184.2, BF-cy-1.2, BF-cy+.4, 'gun', .3)
    if rails:
        for k in S:
            for i in range(5): q = 1.1+i*.23; b = box(-1.25, 1.25, -.9, .9, 1.1, .3); bevel(b, .25, 2); z = 180.6-.5*i; rr = math.sin(math.acos(min(1, (z-cz)/HH))); b.data.transform(Matrix.Translation((k*A*1.03*rr*math.sin(q), cy-(BF if math.cos(q) > 0 else BB)*1.03*rr*math.cos(q), z)) @ Matrix.Rotation(k*q, 4, 'Z')); t(b, 'pol')
    for (u, z, w, h_) in ((0, 184.6, 7, 4),): pass
    for k in S:
        tube([(k*9.6, 177, 9), (k*9.2, 171, 9.6), (k*7.6, 165.4, 11.0), (k*3.2, 162.4, 13.6), (0, 162, 14.2)], .42, wb, 6); tube([(k*9.8, 176, -1), (k*9.4, 171, 5), (k*8.8, 168.6, 9.4)], .42, wb, 6)
    if goggles:
        gz = 182.2; f = mesh(*grid(24, 9, lambda a, b: ((lambda q, z: ((A+1.8)*math.sin(q)*.98, cy-(BF+1.25-(z-gz)*.55)*math.cos(q), z))((a-.5)*1.75, gz+(b-.5)*6.6*(1-.35*abs(2*a-1)**4))))); mod(f, 'SOLIDIFY', thickness=1.6, offset=-1); t(f, 'pol', 45)
        l = mesh(*grid(24, 7, lambda a, b: ((lambda q, z: ((A+2.2)*math.sin(q)*.98, cy-(BF+1.75-(z-gz)*.55)*math.cos(q), z))((a-.5)*1.5, gz+(b-.5)*4.6*(1-.3*abs(2*a-1)**4))))); mod(l, 'SOLIDIFY', thickness=.5, offset=0); t(l, goggles, 60)
        o = mesh(*grid(50, 3, lambda a, b: ((lambda q, z: ((A+.75)*math.sin(q), cy-(BF if math.cos(q) > 0 else BB)*1.055*math.cos(q), z))(.75+a*(2*math.pi-1.5), 180.2-2.2*math.sin(a*math.pi)+(b-.5)*3)))); mod(o, 'SOLIDIFY', thickness=.4, offset=0); t(o, wb, 60)
def headset(m='pol', z=172.6, top=False):
    for k in S:
        b = box(-3.4, 3.4, -4.4, 4.4, 3.4, 0); mod(b, 'SUBSURF', levels=2); b.data.transform(Matrix.Translation((k*9.8, 3.6-5.2, z)) @ Matrix.Rotation(k*math.pi/2, 4, 'Z')); t(b, m, 60); c = box(-2.2, 2.2, -2.9, 2.9, .8, 1.5); bevel(c, .3, 2); c.data.transform(Matrix.Translation((k*9.8, 3.6-5.2, z)) @ Matrix.Rotation(k*math.pi/2, 4, 'Z')); t(c, m); tube([(k*9.9, z+3.6, 1.4), (k*10.2, z+7.6, 2)], .4, 'pol', 7)
    tube([(10.4, z-2.6, 3.4), (9.8, z-6.4, 8), (6.2, z-7.4, 12.4), (3.4, z-7.2, 13.8)], .22, 'pol', 6); rb(1.8, 4, z-7.9, z-6.5, 13.2, 14.4, 'foam', .4)
def gaiter(HS, m, z0, z1, off=.6):
    o = mesh(*grid(60, 16, lambda a, b: tuple(HS.at(0, 0) if 0 else (lambda q, z: HS.at(q*HS.rho, z, off+.75*math.exp(-(q/.42)**2)+.18*math.sin(z*2.1+3*math.sin(q*2))+.12*math.sin(9*q+z)+max(0, (z0+4-z))*.22))((a-.5)*2*math.pi*.9999, z0+(z1-z0-(.5-.5*math.cos((a-.5)*2*math.pi))*3.2)*b)))); mod(o, 'SOLIDIFY', thickness=.4, offset=0); t(o, m, 70)
# ---------- shared kit fitting ----------
def torso_surf(cloth):
    P = co(cloth[0]); return Surf(P[np.abs(P[:, 0]) < 19.5], lambda v: (0, -1.5-(v-110)*.012), 104, 150, 60, 1.5)
def leg(cloth, s):
    P = co(cloth); return Surf(P[P[:, 0]*s > 1.5], lambda v: (s*(11.3+(100.6-v)*.0925), .4-(100.6-v)*.078 if v > 56 else -3+(56-v)*.032), 28, 92, 48, 1.5)
def carrier(TS, m, wb, side=True, h=(116, 148), w=29, deep=2.6):
    v0, v1 = h
    for a0 in (0, math.pi):
        W2 = w/2; pts = [(-W2, v0), (W2, v0), (W2, v1-10), (W2-5.4, v1), (-W2+5.4, v1), (-W2, v1-10)]; o = plate(pts, deep, deep/2); mod(o, 'TRIANGULATE'); mod(o, 'SUBSURF', levels=3, subdivision_type='SIMPLE'); bevel(o, .7, 2)
        for p in o.data.vertices: p.co.x += a0*TS.rho
        TS.wrap(o, .5); t(o, m, 45)
        with Rec() as r: molle(w-5, v1-13 if a0 == 0 else v1-6, 5 if a0 == 0 else 6, wb, deep+.25)
        for q in r.L:
            for p in q[0].data.vertices: p.co.x += a0*TS.rho
            TS.wrap(q[0], .5); pl.T.append(q)
    for s in S:
        u = s*(w/2-8.2); f = TS.at(u, v1-1.5, 2.2); b = TS.at(math.pi*TS.rho-u*1, v1-1.5, 2.2); top = 160.2-abs(f.x)*.52
        strip(spline([f, f+Vector((0, .6, 5)), (f.x*1.06, -5.5, top+.6), (f.x*1.08, -.5, top+1.5), (b.x*1.06, 4.2, top+.4), b+Vector((0, -.4, 5)), b], 8), 5.6, 1.5, m)
        rb(f.x-2.4, f.x+2.4, v1+1.4, v1+4.6, -f.y+.2, -f.y+1.6, wb, .3)
    if side:
        for s in S:
            L = (math.pi*TS.rho-w+3); o = box(0, L, v0+1.5, v0+14.5, 1.6, .8); mod(o, 'SUBSURF', levels=3, subdivision_type='SIMPLE'); bevel(o, .4, 2); [setattr(p.co, 'x', s*(p.co.x+w/2-1.5)) for p in o.data.vertices]; o.data.flip_normals() if s < 0 else 0; TS.wrap(o, .4); t(o, m, 45)
            for k in range(3): q = box(0, L, v0+3.2+k*4, v0+5.6+k*4, .3, 1.85); mod(q, 'SUBSURF', levels=3, subdivision_type='SIMPLE'); [setattr(p.co, 'x', s*(p.co.x+w/2-1.5)) for p in q.data.vertices]; q.data.flip_normals() if s < 0 else 0; TS.wrap(q, .4); t(q, wb, 60)
def rig(TS, m, wb, mag, v=126, n=4):
    """chest rig: a wide band of magazine pouches on an H harness"""
    o = box(-21, 21, v-9, v+8, 1.2, .6); mod(o, 'SUBSURF', levels=4, subdivision_type='SIMPLE'); TS.wrap(o, .4); t(o, m, 45); add_m(TS, [((k-(n-1)/2)*8.4, v-.5, 1.4) for k in range(n)], lambda k: pouch(7.6, 16, 3.8, m, wb, mag, k % 2 == 0, 1))
    for s in S:
        f = TS.at(s*10.5, v+8, 1.2); strip(spline([f, TS.at(s*10.2, v+17, 1.4), (s*11.6, -6.5, 154.6), (s*11.8, -.4, 155.8), (s*10, 5.4, 151.5), TS.at(s*(math.pi*TS.rho-5), 138, 1.2), TS.at(s*(math.pi*TS.rho-.6), 129, 1.2)], 8), 4.6, .9, m)
        strip([TS.at(s*(21+k*(math.pi*TS.rho-21)/8), v-1+k*.3, .8) for k in range(9)], 3.2, .5, wb, (0, 0, 1))
def add_m(TS, L, make, tilt=0):
    for k, (u, v, off) in enumerate(L):
        with Rec() as r: make(k)
        TS.mount(r.o, u, v, off, tilt); add(r, 'rigid')
def belt(TS, m, wb, v=107.5):
    n = 60; o = box(-math.pi*TS.rho*.9999, math.pi*TS.rho*.9999, v-2.6, v+2.6, 1.1, .55); mod(o, 'SUBSURF', levels=6, subdivision_type='SIMPLE'); TS.wrap(o, .3); t(o, m, 50); q = box(-math.pi*TS.rho*.9999, math.pi*TS.rho*.9999, v-1.3, v+1.3, .3, 1.3); mod(q, 'SUBSURF', levels=6, subdivision_type='SIMPLE'); TS.wrap(q, .3); t(q, wb, 60)
def legkit(PN, m, wb, knees=True, hol=True):
    for s, nm in ((1, 'Left'), (-1, 'Right')):
        LS = leg(PN, s); 
        if knees:
            with Rec() as r: kneepad(m, wb)
            LS.mount(r.o, 0, 54.5, .2); add(r, {nm+'Leg': .72, nm+'UpLeg': .28})
            with Rec() as r: [strip([LS.at(u*LS.rho*2*math.pi/24, z, .35) for u in range(25)], 2.6, .45, wb, (0, 0, 1)) for z in (49.6, )]
            add(r, {nm+'Leg': 1})
            with Rec() as r: strip([LS.at(u*LS.rho*2*math.pi/24, 60.5, .35) for u in range(25)], 2.6, .45, wb, (0, 0, 1))
            add(r, {nm+'Leg': .45, nm+'UpLeg': .55})
        if hol and s < 0:
            u = -LS.rho*math.pi/2
            with Rec() as r: holster(wb)
            LS.mount(r.o, u, 81, .5); add(r, {'RightUpLeg': 1})
            with Rec() as r: [strip([LS.at(k*LS.rho*2*math.pi/24, z, .35) for k in range(25)], 2.6, .45, wb, (0, 0, 1)) for z in (83, 75)]
            add(r, {'RightUpLeg': 1})
def boots(m): return {'Shoes': (m, 2300), 'Boot shafts': (m, 420)}
def fit_head(g, rec):
    """headgear is drawn for the first man's head; move and scale it to this one's"""
    e = toB(g.get('Eyes')['P']); z = float(e[:, 2].mean()); S_ = toB(g.get('Skin')['P']); hw = np.abs(S_[(S_[:, 2] > z+3.5) & (S_[:, 2] < z+7)][:, 0]); k = 1.0 if not len(hw) else min(1.08, max(.96, float(hw.max())/7.35))
    for o in rec.o: o.data.transform(Matrix.Translation((0, -5.2, z)) @ Matrix.Diagonal((k, k, 1+(k-1)*.7, 1)) @ Matrix.Translation((0, 5.2, -173.0)))
def tone(mult, dirt, seed):
    """skin: less pink and glossy, with pores, sun and field dirt"""
    def f(a):
        import cv2; R = np.random.default_rng(seed); h = a.shape[0]; n = lambda s: cv2.resize(R.random((max(2, h//s), max(2, h//s)), np.float32), (h, h), interpolation=cv2.INTER_CUBIC); b = a[..., :3].astype(np.float32); g = b.mean(2, keepdims=True); b = g+(b-g)*.8; b *= np.array(mult[::-1], np.float32); b *= (.965+.07*cv2.GaussianBlur(R.random((h, h), np.float32), (0, 0), 1.1)[..., None]*2-.035); d = np.clip((n(34)*.5+n(9)*.35+n(120)*.4-.62)*2.2, 0, 1)[..., None]*dirt; b = b*(1-d)+np.array([38, 52, 66], np.float32)*d; o = a.copy(); o[..., :3] = b.clip(0, 255); return o
    return f
def run(name):
    KIT.clear(); reset(); pl.T.clear(); g = Glb(name); ks = list(g.prims)
    top = [k for k in ks if k in ('Fatigue shirt', 'Techwear jacket')]; bot = [k for k in ks if k in ('Fatigue pants', 'Cargo pants')]; worn = [k for k in ks if re.match(r'Tactical vest|Helmet|Chin strap|Utility belt|Buckle|Pouches|Watch|Crossed straps|Keffiyeh|Agal|Knitted balaclava|Hair|Fatigue pants\+|Cargo pants\+|Mouth|Sleek', k)]
    sh = obj(Glb('t_a'), ['Fatigue shirt']) if name == 't_b' else obj(g, top); pn = obj(g, bot); cfg = SOLDIERS[name]; SH = drape(sh, lambda p: 1.0 if name != 't_b' else 1.7, cfg.get('grow', .08)); PN = drape(pn, lambda p: 1.5+.6*max(0, 1-abs(p[2]-34)/14), .12); bpy.data.objects.remove(sh); bpy.data.objects.remove(pn)
    TS = torso_surf([SH]); HS = headgeo(g) if name != 't_b' else Surf(np.concatenate([toB(g.get('Knitted balaclava')['P'])]), lambda v: (0, -5.6), 160, 184, 60, 1); cfg['kit'](g, TS, HS, SH, PN)
    keep = {**boots(cfg['boot']), 'Gloves': (cfg['glove'], 3400)}; 
    if name == 't_b': keep['Knitted balaclava'] = ('knitD', 2600)
    drop = [k for k in worn if k not in keep]+top+bot; finish_soldier(g, name, [(SH, 9500, cfg['top']), (PN, 6500, cfg['bot'])], drop, keep, 2048, cfg.get('tris', 10500), cfg['skin'])
def k_ct_a(g, TS, HS, SH, PN): # point man: plate carrier, camouflaged uniform and helmet cover, goggles, face covered
    with Rec() as r: carrier(TS, 'ny', 'web')
    add(r, 'torso'); add_m(TS, [(-8.6, 124, 3.4), (0, 124, 3.4), (8.6, 124, 3.4)], lambda k: pouch(8, 14.5, 3.6, 'ny', 'web', 'pol', False)); add_m(TS, [(0, 139.5, 3.2)], lambda k: pouch(13, 7.4, 2.4, 'ny', 'web')); add_m(TS, [(17.5, 129, 2)], lambda k: radio('ny', 'web')); add_m(TS, [(-17.5, 126, 2)], lambda k: pouch(9.5, 12, 4.5, 'ny', 'web'))
    add_m(TS, [(math.pi*TS.rho, 134, 3.2)], lambda k: pack(25, 33, 10, 'ny', 'web'))
    with Rec() as r: belt(TS, 'ny', 'web')
    add(r, 'torso'); add_m(TS, [(12.5, 104.5, 1.2), (19.5, 104.5, 1.2), (-12, 104.5, 1.2), (28, 103, 1.2), (-27, 103, 1.2)], lambda k: [lambda: pouch(4.6, 10, 3, 'ny', 'web', 'pol', False), lambda: pouch(4.6, 10, 3, 'ny', 'web', 'pol', False), lambda: nadeP('ny', 'web'), lambda: pouch(13, 14, 5, 'ny', 'web'), lambda: ifak('ny', 'web')][k]())
    with Rec() as r: helmet('helm', 'web', 'lensA'); headset(); gaiter(HS, 'scarfA', 160.5, 172)
    fit_head(g, r); add(r, {'Head': 1}); legkit(PN, 'ny', 'web')
def k_ct_b(g, TS, HS, SH, PN): # rifleman: tan plates, plain shirt, camouflage trousers, dark glasses and a beard, scarf
    with Rec() as r: carrier(TS, 'nyT', 'nyT', w=27)
    add(r, 'torso'); add_m(TS, [(-6.6, 123.5, 3.4), (6.6, 123.5, 3.4)], lambda k: pouch(12, 14, 4.2, 'nyT', 'web', 'pol', True, 1)); add_m(TS, [(-7, 138.5, 3.2)], lambda k: nadeP('nyT', 'web')); add_m(TS, [(6.4, 138.5, 3.2)], lambda k: pouch(8.6, 8, 2.8, 'nyT', 'web')); add_m(TS, [(-17.3, 129, 2)], lambda k: radio('nyT', 'web')); add_m(TS, [(math.pi*TS.rho, 135, 3)], lambda k: pack(21, 25, 7.5, 'nyT', 'web'))
    with Rec() as r: belt(TS, 'nyT', 'web')
    add(r, 'torso'); add_m(TS, [(13, 104.5, 1.2), (-13, 104.5, 1.2), (27, 103, 1.2)], lambda k: [lambda: pouch(9, 11, 4, 'nyT', 'web', 'pol', False, 2), lambda: ifak('nyT', 'web'), lambda: pouch(14, 15, 4.5, 'nyT', 'web')][k]())
    with Rec() as r: helmet('polT', 'web', None); headset('polT'); glasses(HS)
    fit_head(g, r); add(r, {'Head': 1})
    with Rec() as r: scarf(0, -2.6, 156.6, 'scarfA', 4)
    add(r, {'Neck': .35, 'Spine2': .65}); legkit(PN, 'nyT', 'web', True, True)
def glasses(HS):
    F = lambda q, x=0: (8.0+x*.5)*math.sin(q)
    D = lambda q, v, x=0: 16.4+x-(1-math.cos(q))*8.6-(v-173)*-.12
    for s in S:
        o = mesh(*grid(16, 9, lambda a, b: (lambda q, v: (s*F(q), -D(q, v), v))(.17+a*.98, 173.1+(b-.5)*4.6*(1-.42*a**3)*(1-.35*(1-a)**4)-.5*a))); mod(o, 'SOLIDIFY', thickness=.25, offset=0); t(o, 'lens', 60)
        tube([(s*F(q, .2), 175.3-.6*q*q, D(q, 175, .25)) for q in np.linspace(.12, 1.15, 8)]+[(s*8.3, 174.2, 7), (s*8.8, 173.8, 1.5)], .3, 'pol', 6)
    tube([(F(q), 174.3, D(q, 174, .2)) for q in (-.2, -.1, 0, .1, .2)], .32, 'pol', 6)
def HSx(HS, u, v, x): p = HS.at(u, v, x); return (p.x, p.z, -p.y)
def k_t_a(g, TS, HS, SH, PN): # irregular: chest rig over a faded work jacket, wool cap, patterned scarf, beard
    with Rec() as r: rig(TS, 'nyB', 'webK', 'magK', 126, 4)
    add(r, 'torso')
    with Rec() as r: belt(TS, 'nyB', 'webK')
    add(r, 'torso'); add_m(TS, [(17, 103.5, 1.2), (-19, 103.5, 1.2), (30, 104, 1.2)], lambda k: [lambda: pouch(11, 13, 5, 'nyB', 'webK'), lambda: pouch(9, 11, 4.5, 'nyB', 'webK'), lambda: pouch(13, 13, 6, 'cloC', 'webK')][k]())
    with Rec() as r: # knitted cap, rolled at the edge
        cy = -5.2; rim = lambda q: 176.0-2.6*(1-math.cos(q))*.5; o = shell(0, cy, 175.0, 8.5, 10.9, 10.7, 11.2, rim, 60, 18, .7, lambda q, j: .022*math.sin(4*q+j*5)*j+.012*math.sin(60*q)); t(o, 'knitD', 70)
        t(mesh(*grid(73, 12, lambda a, b: ((lambda q, e: ((8.55+.55*math.cos(e)+.10*math.sin(48*q))*math.sin(q), cy-(10.95+.55*math.cos(e)+.10*math.sin(48*q))*math.cos(q), rim(q)+1.9+2.3*math.sin(e)))(a*2*math.pi, b*2*math.pi)))), 'knitD', 70)
    fit_head(g, r); add(r, {'Head': 1})
    with Rec() as r: scarf(0, -2.8, 150.4, 'scarfC', 7, up=.9)
    add(r, {'Neck': .4, 'Spine2': .6}); legkit(PN, 'nyB', 'webK', False, False)
def k_t_b(g, TS, HS, SH, PN): # raider: black carrier over a grey jacket, knitted face cover, clear-framed goggles, pack
    with Rec() as r: carrier(TS, 'nyK', 'webK', True, (117, 147), 27)
    add(r, 'torso'); add_m(TS, [(-8.4, 124, 3.4), (0, 124, 3.4), (8.4, 124, 3.4)], lambda k: pouch(7.8, 15, 3.8, 'nyK', 'webK', 'magK', k == 1)); add_m(TS, [(5, 139.5, 3.2)], lambda k: radio('nyK', 'webK')); add_m(TS, [(-18, 126, 2)], lambda k: pouch(10, 13, 5, 'nyB', 'webK')); add_m(TS, [(math.pi*TS.rho, 132, 3.2)], lambda k: pack(27, 36, 11, 'nyB', 'webK'))
    with Rec() as r: belt(TS, 'nyB', 'webK')
    add(r, 'torso'); add_m(TS, [(15, 104, 1.2), (-26, 103.5, 1.2)], lambda k: [lambda: pouch(10, 12, 4.6, 'nyB', 'webK'), lambda: pouch(12, 14, 5, 'nyK', 'webK')][k]())
    ez = float(toB(g.get('Eyes')['P'])[:, 2].mean())
    with Rec() as r: # ski-type goggles over the eyes
        f = mesh(*grid(30, 9, lambda a, b: tuple(HS.at((a-.5)*17, ez+.5+(b-.5)*8.4*(1-.3*abs(2*a-1)**4)-1.1*math.exp(-((a-.5)/.09)**2)*(b < .5)*(1-2*b), 1.9)))); mod(f, 'SOLIDIFY', thickness=2.4, offset=0); t(f, 'pol', 45); l = mesh(*grid(26, 7, lambda a, b: tuple(HS.at((a-.5)*14.6, ez+.6+(b-.5)*5.9*(1-.25*abs(2*a-1)**4), 3.2)))); mod(l, 'SOLIDIFY', thickness=.4, offset=0); t(l, 'lensA', 60); n = HS.rho*math.pi
        o = mesh(*grid(50, 3, lambda a, b: tuple(HS.at(8+a*(2*n-16), ez+1.1+1.6*math.sin(a*math.pi)+(b-.5)*3.2, .7)))); mod(o, 'SOLIDIFY', thickness=.35, offset=0); t(o, 'webK', 60)
    add(r, {'Head': 1}); legkit(PN, 'nyK', 'webK', True, True)
    with Rec() as r: gaiter(HS, 'knitD', ez-12.6, ez-2.2, 1.0)   # the knitted cover comes up over the mouth and nose
    add(r, {'Head': 1})
SOLDIERS = dict(ct_a=dict(kit=k_ct_a, top='cloA', bot='cloA', boot='boot', glove='glovT', skin=tone((.86, .8, .74), .5, 1)), ct_b=dict(kit=k_ct_b, top='cloB', bot='panB', boot='boot', glove='glovT', skin=tone((.84, .78, .71), .4, 2)),
    t_a=dict(kit=k_t_a, top='cloC', bot='panC', boot='bootK', glove='glovK', skin=tone((.8, .74, .67), .45, 3), grow=.12), t_b=dict(kit=k_t_b, top='cloD', bot='panD', boot='bootK', glove='glovK', skin=tone((.86, .8, .74), .4, 4), grow=.12))
import re
for n in (sys.argv[1:] if __name__ == '__main__' else []):
    try: run(n)
    except Exception: import traceback; print('FAIL', n); traceback.print_exc()
