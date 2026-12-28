from proplib import *
S2 = (-1, 1)
def corr(L, h0, h1, x, side, mat, per=27.8, d=3.6, th=1.2, axis='u', mid=0):
    """corrugated sheet standing upright, L long"""
    n = max(2, round(L/per)); per = L/n; P = []
    for i in range(n): a = -L/2+i*per; P += [(a, 0), (a+per*.25, 0), (a+per*.37, d), (a+per*.75, d), (a+per*.87, 0)]
    P.append((L/2, 0)); V, F = [], []
    for z in (h0, h1):
        for a, b in P: V.append((mid+a, -(x+side*b), z) if axis == 'u' else (x+side*b, mid+a, z))
    m = len(P)
    for i in range(m-1): F.append([i, i+1, m+i+1, m+i])
    o = mesh(V, F); mod(o, 'SOLIDIFY', thickness=th, offset=0); return t(o, mat, 25)
def container(L, W=244, Hh=250):
    a, b = L/2, W/2
    for s in S2: corr(L-24, 16, Hh-12, s*(b-6), s, 'paintW'); bx(-a+2, a-2, 0, 16, s*(b-3)-5, s*(b-3)+5, 'paintW', 1); bx(-a+2, a-2, Hh-12, Hh-1, s*(b-3)-4, s*(b-3)+4, 'paintW', 1)
    corr(W-24, 16, Hh-12, a-6, 1, 'paintW', axis='x'); r = corr(L-10, -b+6, b-6, 0, 1, 'paintW', 40, 2); r.data.transform(Matrix.Translation((0, 0, Hh-5)) @ Matrix.Rotation(math.pi/2, 4, 'X'))
    for e in S2:
        bx(e*(a-3)-5, e*(a-3)+5, 0, 15, -b+4, b-4, 'paintW', 1); bx(e*(a-3)-5, e*(a-3)+5, Hh-13, Hh-1, -b+4, b-4, 'paintW', 1)
        for s in S2:
            bx(e*(a-7)-7, e*(a-7)+7, 8, Hh-8, s*(b-7)-7, s*(b-7)+7, 'paintW', 1.4)
            for z in (0, Hh-12):
                c = bx(e*(a-8.5)-9, e*(a-8.5)+9, z, z+12, s*(b-8)-8.5, s*(b-8)+8.5); bevel(c, 1.2, 2); cut(c, slot(e*(a-8.5)-4.5, e*(a-8.5)+4.5, z+6, 6, 8, s*b)); t(c, 'dark')
    for s in S2: # doors: framed leaves, gaskets, locking bars with cams and handles, hinges
        w = b-15; m = s*(w/2+.6); d = bx(-a+3, -a+8, 17, Hh-14, m-w/2+.6, m+w/2-.6); 
        for k in range(4): z = 26+k*(Hh-52)/4; cut(d, bx(-a, -a+4.6, z, z+(Hh-52)/4-7, m-w/2+9, m+w/2-9))
        bevel(d, .8, 2); t(d, 'paintW'); bx(-a+4, -a+7, 17, Hh-14, s*.2-.7, s*.2+.7, 'rubber')
        for q in (.27, .74):
            x = s*(w*q+.6); t(rod(9, Hh-8, 1.7, 0, x, 14, 'v', -a+.6), 'steel')
            for z in (12, Hh-11, Hh*.36, Hh*.7): bx(-a-1.6, -a+3.4, z-3, z+3, x-3.6, x+3.6, 'steel', .6)
            hz = Hh*.45 if q < .5 else Hh*.38; bx(-a-2.6, -a-.8, hz-1.6, hz+1.6, x-(24 if s > 0 else 2), x+(2 if s > 0 else 24), 'steel', .5)
        for z in (30, Hh*.4, Hh*.62, Hh-30): bx(-a-.5, -a+4, z-5, z+5, s*(b-13)-4, s*(b-13)+4, 'dark', .8)
    bx(-a+8, a-8, 8, 14, -b+8, b-8, 'dark')
def tank():
    t(ring([[-95, 6], [-93, 34], [-86, 55], [-74, 67], [-66, 70], [66, 70], [74, 67], [86, 55], [93, 34], [95, 6]], 112, 0, 40), 'paintG', 40)
    for u in (-66, -22, 22, 66): t(ring([[u-1.2, 70.6], [u, 71.2], [u+1.2, 70.6]], 112, 0, 40), 'paintG')
    for u in (-58, 58):
        s = plate([(u-7, 0), (u+7, 0), (u+7, 80), (u-7, 80)], 128); cut(s, ring([[-200, 71], [200, 71]], 112, 0, 40)); bevel(s, 1); t(s, 'dark'); bx(u-11, u+11, 0, 3, -72, 72, 'dark', .8); t(ring([[u-4, 71.4], [u+4, 71.4]], 112, 0, 40), 'dark')
    t(ring([[176, 20], [184, 20], [185, 25], [188, 25], [188.4, 22]], 0, 0, 28, 'v', -10), 'paintG'); [t(ring([[188, 1.6], [190, 1.6]], 0, 22*math.sin(k*.785), 6, 'v', -10+22*math.cos(k*.785)), 'steel', 20) for k in range(8)]
    tube([(38, 180, 0), (38, 194, 0), (44, 200, 0), (60, 200, 0), (66, 194, 0), (66, 150, 66), (66, 60, 74), (66, 22, 74)], 3, 'steel'); t(ring([[-4, 9], [4, 9]], 60, 78, 18, 'x', 66), 'paintR'); bx(60, 72, 18, 30, 68, 80, 'dark', 1.5)
    bx(-30, 14, 104, 128, 69.4, 71.8, 'paintY', .3)
def coil():
    R = random.Random(4); prof = [[-60, 31]]
    for k in range(17): r = 32+k*3.1; prof += [[-60+R.uniform(-1.6, 1.2), r], [-60+R.uniform(-1.6, 1.2), r+2.9]]
    prof += [[-59, 85], [59, 85]]; prof += [[-a, b] for a, b in prof[1:-2][::-1]]; prof += [[60, 31]]
    o = ring(prof, 91, 0, 48); cut(o, ring([[-90, 30], [90, 30]], 91, 0, 30)); t(o, 'steel', 30); t(ring([[-61, 30.6], [61, 30.6], [61, 29], [-61, 29]], 91, 0, 30), 'steel')
    for u in (-34, 34): t(ring([[u-2.4, 85.7], [u+2.4, 85.7]], 91, 0, 48), 'dark')
    for s in S2: w = plate([(s*8, 0), (s*74, 0), (s*74, 34), (s*62, 34), (s*36, 13), (s*8, 6)], 150); w.data.transform(Matrix.Rotation(math.pi/2, 4, 'Z')); bevel(w, 1.5); t(w, 'wood')
    for u in (-55, 55): bx(u-9, u+9, 0, 6, -80, 80, 'wood', 1)
def ladle():
    o = ring([[8, 62], [12, 66], [100, 76], [178, 84], [184, 88], [190, 88], [191, 78], [176, 74], [60, 62], [40, 0.1]], 0, 0, 44, 'v'); cut(o, move(ring([[-60, 15], [60, 22]], 192, 0, 20, 'x', 0), x=90)); t(o, 'scale', 40)
    for v, r in ((34, 69), (96, 76.5), (150, 82)): t(ring([[v-6, r], [v-5, r+4], [v+5, r+4.6], [v+6, r+.6]], 0, 0, 44, 'v'), 'dark', 30)
    for s in S2:
        t(bevel(box(s*76-10, s*76+10, 78, 136, 46), 2.5), 'dark'); t(ring([[74, 13], [80, 13], [98, 11], [100, 14], [104, 14]] if s > 0 else [[-104, 14], [-100, 14], [-98, 11], [-80, 13], [-74, 13]], 108, 0, 24), 'steel')
        for k in range(10): a = k*.628; 
        bx(s*84-9, s*84+9, 0, 96, -34, -24, 'rust', 1); bx(s*84-9, s*84+9, 0, 96, 24, 34, 'rust', 1); bx(s*84-14, s*84+14, 0, 5, -46, 46, 'rust', 1); bx(s*84-9, s*84+9, 88, 97, -34, 34, 'rust', 1.2)
    R = random.Random(2); lp = plate([(-18, 176), (18, 176), (26, 194), (-26, 194)], 26, 88); cut(lp, plate([(-10, 184), (10, 184), (19, 200), (-19, 200)], 40, 90)); t(bevel(lp, 1.5), 'scale')
    for k in range(9): a = R.uniform(-22, 22); l = R.uniform(20, 95); t(sweep([(a, 186, 90, 4, 5, 2), (a+R.uniform(-3, 3), 186-l*.5, 90, 3, 4, 2), (a+R.uniform(-4, 4), 186-l, 90, 1.5, 1.5, 2)], 8, 3), 'slag', 60).data.transform(Matrix.Translation((0, -100-0*k, 0)))
    s = ring([[150, 73], [153, 60], [151, 30], [154, .1]], 0, 0, 30, 'v'); 
    for p in s.data.vertices: p.co.z += R.uniform(-2, 3)
    t(s, 'slag', 60)
def beams():
    def I(u0, u1, x, v, h=20, w=19, f=2.2, g=1.6, mat='rust'): 
        P = [(-w/2, 0), (w/2, 0), (w/2, f), (g/2, f+1), (g/2, h-f-1), (w/2, h-f), (w/2, h), (-w/2, h), (-w/2, h-f), (-g/2, h-f-1), (-g/2, f+1), (-w/2, f)]
        V = [(u, -(x+a), v+b) for u in (u0, u1) for a, b in P]; n = len(P); t(mesh(V, [list(range(n))[::-1], list(range(n, 2*n))]+[[i, (i+1) % n, n+(i+1) % n, n+i] for i in range(n)]), mat, 25)
    R = random.Random(5)
    for u in (-62, 62): bx(u-6, u+6, 0, 9, -70, 70, 'wood', 1)
    for r, n in enumerate((6, 6, 5, 4)):
        for k in range(n): I(-95+R.uniform(0, 8), 95-R.uniform(0, 8), (k-(n-1)/2)*21+R.uniform(-.7, .7), 9+r*21.4, mat=['rust', 'rust', 'dark'][R.randrange(3)])
        if r < 3 and r == 1: pass
    for u in (-40, 44): tube([(u, 8, -66), (u, 52, -66), (u, 95.4, -44), (u, 96, 44), (u, 52, 66), (u, 8, 66)], .7, 'dark', 6)
def sandwall():
    R = random.Random(9)
    def bag(u, v, x, L, W, h, ry):
        me = bpy.ops.mesh.primitive_cube_add(size=2); o = bpy.context.view_layer.objects.active; mod(o, 'SUBSURF', levels=3)
        for p in o.data.vertices:
            a, b, c = p.co; f = lambda z, n: math.copysign(abs(z)**n, z); n = max(abs(a), abs(b), abs(c), 1e-6)
            e = 1-.30*abs(a)**5; p.co = (a*L/2*1.12*(1-.06*b*b), b*W/2*1.16*e, c*h/2*1.22*(1-.45*abs(a)**4)*(1-.12*b*b))
            p.co.z += math.sin(a*5+u)*1.0+R.uniform(-.25, .25); p.co.y += math.sin(a*3+v)*1.2
        place(o, u, v+h/2, x, 0, R.uniform(-.04, .04), ry+R.uniform(-.06, .06)); mod(o, 'DECIMATE', ratio=.42); t(o, 'burlap', 70)
    for r in range(5):
        for d, x in enumerate((-19, 19)) if r < 4 else ((0, 0),):
            if r % 2 == 0: [bag((k-1)*62+R.uniform(-2, 2), r*18.4, x, 62, 37, 20, 0) for k in range(3)]
            else: [bag((k-1.5)*48+R.uniform(-1, 1), r*18.4, x*1.0, 47, 37, 20, 0) for k in range(4)] if r != 4 else 0
def rubble():
    R = random.Random(12)
    base = ring([[0, 96], [8, 90], [16, 80], [26, 68], [36, 54], [46, 40], [54, 24], [58, .1]], 0, 0, 44, 'v')
    for p in base.data.vertices: p.co += Vector((R.uniform(-5, 5), R.uniform(-5, 5), R.uniform(-5, 7) if p.co.z > 1 else 0))
    t(base, 'gravel', 8)
    for k in range(120):
        a, r = R.uniform(0, 6.28), 88*math.sqrt(R.random()); z = 60*max(0, 1-(r/95)**1.3); s = R.uniform(7, 15) if k > 34 else R.uniform(16, 34); m = ['conc', 'gravel', 'redbrick', 'conc', 'redbrick'][R.randrange(5)]
        o = chunk(R, s*R.uniform(.8, 1.5), s, s*R.uniform(.45, .9)); t(place(o, r*math.cos(a)*.95, z+s*.12, r*math.sin(a)*.95, R.uniform(-.6, .6), R.uniform(-.6, .6), a), m, 12)
    for u, v, x, q, w in ((-20, 48, 6, (.35, -.25, .4), 86), (34, 34, -26, (-.3, .42, 1.3), 70), (-44, 24, 40, (.5, .1, 2.2), 62)):
        o = bx(-w/2, w/2, -8, 8, -w*.33, w*.33); mod(o, 'SUBSURF', levels=2, subdivision_type='SIMPLE'); 
        for p in o.data.vertices: p.co += Vector((R.uniform(-1.6, 1.6), R.uniform(-1.6, 1.6), R.uniform(-.8, .8)))
        t(place(o, u, v, x, *q), 'conc', 20)
        for k in range(4): e = w/2-2; p0 = Vector((e, -w*.25+k*w*.17, 0)); from mathutils import Euler; M = Matrix.Translation((u, -x, v)) @ Euler(q).to_matrix().to_4x4(); L = [M @ (p0+Vector((j*9, math.sin(j+k)*2.5*j*.5, j*j*(.5+.2*k)))) for j in range(5)]; tube([(c.x, c.z, -c.y) for c in L], .9, 'rust', 6)
    for k in range(46): a, r = R.uniform(0, 6.28), R.uniform(30, 96); o = bx(-10, 10, -3, 3, -5, 5); bevel(o, .6, 1); t(place(o, r*math.cos(a), 4+60*max(0, 1-(r/95)**1.3), r*math.sin(a), R.uniform(-.7, .7), R.uniform(-.6, .6), R.uniform(0, 3)), 'redbrick')
def skip():
    b = plate([(-92, 14), (92, 14), (95, 118), (95, 128), (-95, 128), (-95, 118)], 118); i = plate([(-89, 18), (89, 18), (91.6, 140), (-91.6, 140)], 112); cut(b, i); bevel(b, 1.2); t(b, 'paintG')
    for u in (-70, -35, 0, 35, 70): [bx(u-3.5, u+3.5, 16, 120, s*59-2.6, s*59+2.6, 'paintG', 1) for s in S2]
    for s in S2:
        bx(-97, 97, 121, 129, s*60-3.5, s*60+3.5, 'paintG', 1.4); bx(s*95-3, s*95+3, 121, 129, -60, 60, 'paintG', 1.4); bx(s*98-4, s*98+4, 84, 98, -44, 44, 'dark', 1.5); 
        for w in (-42, 42): t(ring([[-4, 8], [4, 8]], 8, w, 20, 'x', s*74), 'rubber'); bx(s*74-6, s*74+6, 8, 16, w-6, w+6, 'dark', 1)
    for k, (tilt, u) in enumerate(((-4, -47), (-62, 47))):
        o = bx(u-45, u+45, 0, 3.4, 0, 118); bevel(o, 1.2); [bx(u-45+w, u-45+w+4, 3, 5, 4, 114, 'rubber', .6).data.transform(Matrix.Translation((0, 58, 129)) @ Matrix.Rotation(math.radians(tilt), 4, 'X')) for w in (14, 43, 72)]; o.data.transform(Matrix.Translation((0, 58, 129)) @ Matrix.Rotation(math.radians(tilt), 4, 'X')); t(o, 'rubber')
def carburnt():
    # an invented small saloon, burnt out: body shell with cut arches, bare window frames, sprung bonnet, rims without tyres
    side = [(-208, 34), (-210, 62), ('q'), ]
    B = plate([[-208, 32], [-211, 60], ['q', -210, 82, -196, 86], [-150, 91], [150, 92], ['q', 196, 88, 208, 70], [212, 48], [208, 32]], 166, n=8); bevel(B, 9, 4, 30)
    for u in (-132, 130): cut(B, ring([[-200, 38], [200, 38]], 34, 0, 26, 'x', u))
    cut(B, bx(-100, 86, 44, 130, -72, 72), bx(100, 196, 50, 130, -66, 66)); t(B, 'burnt', 35)
    R = random.Random(3)
    roof = plate([[-104, 134], ['q', -96, 141, -80, 142], [22, 143], ['q', 38, 142, 46, 136], [44, 132], [-100, 130]], 128, n=6); bevel(roof, 3, 3); mod(roof, 'SUBSURF', levels=2, subdivision_type='SIMPLE'); 
    for p in roof.data.vertices: p.co.z -= 9*math.exp(-((p.co.x+20)**2+(p.co.y-10)**2)/1800)
    t(roof, 'burnt', 50)
    for s in S2:
        tube([(98, 90, s*76), (46, 136, s*62)], 3.4, 'burnt', 8); tube([(-10, 90, s*79), (-8, 137, s*63)], 3.6, 'burnt', 8); tube([(-150, 90, s*74), (-100, 134, s*61)], 4.4, 'burnt', 8)
        for a, b in ((-100, -14), (-6, 88)): d = bx(a, b, 40, 88, s*83-2, s*83+2); bevel(d, 1.4); t(d, 'burnt'); bx(b-26, b-10, 72, 76, s*86-1.5, s*86+1.5, 'burnt', 1)
        for u in (-132, 130): t(ring([[-9, 22], [-8, 25], [-3, 23], [3, 23], [8, 25], [9, 22]], 25, s*72, 24, 'x', u), 'rust'); w = ring([[-2, 21], [2, 21]], 25, s*74, 24, 'x', u); [cut(w, ring([[-9, 4.6], [9, 4.6]], 25+12*math.sin(k*1.257), s*74, 10, 'x', u+12*math.cos(k*1.257))) for k in range(5)]; t(w, 'rust')
        for u in (208, -207): t(ring([[-3, 9], [3, 9]], 66, s*58, 16, 'u'), 'dark').data.transform(Matrix.Translation((u, 0, 0)))
    bn = bx(-48, 48, 0, 2.6, -68, 68); bevel(bn, 1); mod(bn, 'SUBSURF', levels=2, subdivision_type='SIMPLE')
    for p in bn.data.vertices: p.co.z += 6*math.sin(p.co.x*.04)+3*math.sin(p.co.y*.05)
    t(place(bn, 146, 104, 0, .03, -.22, .05), 'burnt', 50); t(bevel(box(112, 172, 48, 78, 56), 5, 2), 'rust'); [t(rod(116+k*16, 126+k*16, 9, 80, -8), 'rust') for k in range(3)]
    for x in (-34, 34):
        for u in (-30, 34) if x else (): t(bevel(plate([(u-22, 44), (u+20, 44), (u+20, 56), (u-12, 58), (u-28, 108), (u-38, 106)], 44, x), 2), 'rust')
    t(ring([[-1.4, 17], [1.4, 17], [1.4, 14.6], [-1.4, 14.6]], 0, 0, 22), 'dark').data.transform(Matrix.Translation((64, 36, 94)) @ Matrix.Rotation(-.5, 4, 'Y')); bx(-206, 206, 26, 33, -60, 60, 'dark')
def tram():
    # an invented city tram, 13.6 m, thrown off its rails
    L, W = 680, 122; body = plate([[-L+30, 40], [L-30, 40], ['q', L-6, 60, L-2, 120], ['q', L-6, 250, L-54, 292], [-L+54, 292], ['q', -L+6, 250, -L+2, 120], ['q', -L+6, 60, -L+30, 40]], W*2, n=8); bevel(body, 9, 4, 40)
    I = plate([[-L+34, 62], [L-34, 62], [L-24, 120], ['q', L-28, 240, L-66, 280], [-L+66, 280], ['q', -L+28, 240, -L+24, 120]], W*2-16, n=8); cut(body, I)
    win = [(-560+k*140, -560+k*140+112) for k in range(9)]; doors = (2, 6)
    for k, (a, b) in enumerate(win):
        for s in S2:
            lo = 62 if k in doors and s > 0 else 138; h = plate([[a+5, lo], [b-5, lo], [b, lo+5], [b, 233], [b-5, 238], [a+5, 238], [a, 233], [a, lo+5]], 40, s*W); cut(body, h)
    for e in S2: cut(body, plate([[e*(L-90), 146], [e*(L+40), 146], [e*(L+40), 240], [e*(L-90), 240]], W*2-54))
    t(body, 'cream', 35)
    for s in S2:
        for u0, u1 in ((-L+30, -302), (-158, 262), (400, L-30)) if s > 0 else ((-L+30, L-30),): bx(u0, u1, 64, 126, s*W-1.4, s*W+1.6, 'paintR', .8); bx(u0, u1, 129, 133, s*W-1, s*W+2.6, 'steel', .6)
        bx(-L+60, L-60, 246, 252, s*W-1, s*W+3, 'dark', .8)
    R = random.Random(8)
    for k, (a, b) in enumerate(win):
        for s in S2:
            lo = 62 if k in doors and s > 0 else 138
            for z in (lo+1, 236): bx(a, b, z-2, z+2, s*W-5, s*W+.8, 'dark', .6)
            for u in (a+1, b-1): bx(u-2, u+2, lo, 238, s*W-5, s*W+.8, 'dark', .6)
            if k in doors and s > 0: bx(a+4, a+20, 64, 234, s*W-26, s*W-22, 'dark', 1); bx(b-20, b-4, 64, 234, s*W-26, s*W-22, 'dark', 1); continue
            bx(a, b, 208, 211, s*W-4, s*W-.4, 'dark', .5)
            for q in range(R.randrange(3, 6)): # what is left of the glass
                c = [(a, lo), (b, lo), (b, 238), (a, 238)][R.randrange(4)]; du, dv = (1 if c[0] == a else -1), (1 if c[1] == lo else -1); sz = R.uniform(18, 46); g = plate([c, (c[0]+du*sz, c[1]), (c[0]+du*sz*.35, c[1]+dv*sz*.3), (c[0], c[1]+dv*sz*R.uniform(.5, 1.1))], .8, s*W-2.6); t(g, 'glass', 10)
    for e in S2:
        t(ring([[-3, 13], [3, 13], [4, 11]], 104, 0, 22, 'u'), 'steel').data.transform(Matrix.Translation((e*(L-2), 0, 0))); [t(ring([[-3, 9], [4, 9]], 92, x, 18, 'u'), 'glass').data.transform(Matrix.Translation((e*(L-6), 0, 0))) for x in (-78, 78)]; bx(e*(L+4)-9, e*(L+4)+9, 48, 60, -84, 84, 'dark', 3); bx(e*(L-30)-10, e*(L-30)+10, 256, 276, -62, 62, 'dark', 2)
        for u in (e*430,): # bogies
            bx(u-110, u+110, 14, 38, -70, 70, 'dark', 3)
            for w in (-62, 62):
                for x in (-72, 72): t(ring([[-6, 33], [-3, 36], [-1, 33], [6, 32], [7, 24]], 30, x, 30, 'x', u+w), 'steel'); t(rod(-14, 14, 9, 30, x*1.12, 14, 'x', u+w), 'dark')
            for x in (-86, 86): bx(u-96, u+96, 26, 40, x-5, x+5, 'rust', 2); [t(ring([[8, 9], [30, 9]], 0, x, 14, 'v', u+w), 'rust') for w in (-22, 22)]
    for k in range(8): u = -500+k*142; [t(bevel(plate([(u-18, 62), (u+22, 62), (u+22, 104), (u-12, 106), (u-22, 158), (u-28, 158), (u-24, 100), (u-24, 62)], 78, x), 2), 'vinyl') for x in (-66,)+((66,) if k not in (2, 3, 6) else ())]
    for x in (-32, 32): tube([(-560, 262, x), (560, 262, x)], 1.7, 'steel', 8)
    for k in range(7): [tube([(-480+k*160, 64, x), (-480+k*160, 262, x)], 1.7, 'steel', 8) for x in (32,)]
    bx(-400, -190, 292, 316, -64, 64, 'dark', 5); bx(230, 420, 292, 312, -58, 58, 'dark', 5); bx(-L+80, L-80, 40, 62, -W+20, W-20, 'dark')
    for s in S2: tube([(-40, 296, s*40), (110, 330, s*36), (-10, 372, s*32)], 2, 'steel', 8)   # the folded current collector
    bx(-14, -4, 370, 376, -62, 62, 'steel', 1.5)
def kiosk():
    bx(-94, 94, 0, 12, -94, 94, 'conc', 2); b = bx(-88, 88, 12, 220, -86, 86); cut(b, bx(-66, 66, 104, 192, 60, 120), bx(-81, 81, 18, 214, -79, 79), bx(-120, -60, 106, 190, -58, 58)); bevel(b, 1.6); t(b, 'paintB')
    for s in S2: [bx(s*88-3, s*88+3, 12, 222, w-4, w+4, 'dark', 1) for w in (-82, 82)]
    r = plate([(-104, 220), (104, 220), (108, 232), (90, 250), (-90, 250), (-108, 232)], 208); bevel(r, 3); t(r, 'dark'); bx(-106, 106, 226, 230, -106, 106, 'steel', 1)
    a = bx(-68, 68, 0, 3, 0, 64); a.data.transform(Matrix.Translation((0, -88, 192)) @ Matrix.Rotation(.34, 4, 'X')); t(a, 'paintB'); bx(-70, 70, 98, 103, 72, 104, 'steel', 1.4); [bx(-60+k*17, -46+k*17, 103, 105+k % 3, 76, 100, ['paintR', 'white', 'paintY', 'blue'][k % 4], .4) for k in range(7)]
    for k in range(4): bx(-78, 78, 30+k*18, 33+k*18, 86, 88.4, 'dark', .6)
    bx(-40, 40, 14, 206, -88.5, -84, 'dark', 1); bx(28, 32, 100, 116, -92, -88, 'steel', .8); bx(-79, 79, 100, 103, -40, 78, 'wood'); bx(-79, 79, 150, 153, -78, -40, 'wood')
def fountain():
    P = [math.pi*2*k/8+math.pi/8 for k in range(8)]
    def octo(r, z0, z1, mat='stone', b=2, cutr=None, zc=None):
        o = mesh([(r*math.cos(a), r*math.sin(a), z) for z in (z0, z1) for a in P], [list(range(8))[::-1], list(range(8, 16))]+[[i, (i+1) % 8, 8+(i+1) % 8, 8+i] for i in range(8)])
        if cutr: c = mesh([(cutr*math.cos(a), cutr*math.sin(a), z) for z in (zc, z1+20) for a in P], [list(range(8))[::-1], list(range(8, 16))]+[[i, (i+1) % 8, 8+(i+1) % 8, 8+i] for i in range(8)]); cut(o, c)
        bevel(o, b, 3); return t(o, mat)
    octo(104, 0, 9); octo(97, 9, 16); octo(94, 16, 50, cutr=80, zc=26); octo(100, 50, 60, b=3, cutr=80, zc=20); octo(80.5, 27, 46, 'water', 0)
    for a in [math.pi*2*k/8 for k in range(8)]: p = bx(-16, 16, 21, 45, -1.6, 1.6); bevel(p, 1); p.data.transform(Matrix.Rotation(a, 4, 'Z') @ Matrix.Translation((87.5, 0, 0)) @ Matrix.Rotation(math.pi/2, 4, 'Z')); t(p, 'stone')
    t(ring([[24, 27], [36, 27], [40, 21], [50, 13], [70, 11], [90, 13], [98, 18], [101, 23], [104, 16]], 0, 0, 24, 'v'), 'stone', 50)
    b = ring([[98, 10], [104, 22], [110, 40], [116, 52], [121, 55], [124, 55], [124, 50], [118, 40], [115, 8]], 0, 0, 36, 'v'); t(b, 'stone', 50); t(ring([[120, 47], [120.6, 47]], 0, 0, 36, 'v'), 'water'); t(ring([[114, 12], [122, 11], [134, 7], [148, 8], [153, 13], [156, 20], [160, 24], [163, 24], [163, 20], [159, 5]], 0, 0, 24, 'v'), 'stone', 50)
    t(ring([[158, 6], [166, 8], [172, 11], [180, 11], [186, 7], [190, 3], [196, .1]], 0, 0, 18, 'v'), 'stone', 60)
def mill():
    for s in S2:
        h = plate([(-60, 0), (60, 0), (60, 14), (48, 20), (48, 176), (34, 190), (-34, 190), (-48, 176), (-48, 20), (-60, 14)], 26, s*64); cut(h, bevel(plate([(-22, 40), (22, 40), (22, 158), (-22, 158)], 60, s*64), 4)); bevel(h, 2.4, 3); t(h, 'paintG'); t(ring([[186, 16], [202, 16], [204, 12], [214, 12]], 0, s*64, 20, 'v'), 'dark')
        for v in (70, 118): bx(-20, 20, v-19, v+19, s*64-15, s*64+15, 'dark', 2); t(ring([[-17, 11], [17, 11], [18, 8]] , v, s*64+s*4, 20, 'x', 0), 'steel')
    for v in (70, 118): t(ring([[-78, 9], [-50, 9], [-49, 23.6], [49, 23.6], [50, 9], [78, 9]], v, 0, 36, 'x', 0), 'steel', 30)
    bx(-46, 46, 176, 188, -52, 52, 'paintG', 2); bx(-60, 60, 0, 16, -90, 90, 'dark', 2); [bx(e*72-22, e*72+22, 52, 60, -50, 50, 'rust', 1.5) for e in S2]; [t(ring([[-50, 6], [50, 6]], 56, 0, 16, 'x', e*(58+k*15)), 'steel') for e in S2 for k in range(2)]
    for e in S2: [bx(e*84-4, e*84+4, 0, 54, w-4, w+4, 'rust', 1) for w in (-40, 40)]
    tube([(-46, 150, 80), (-46, 100, 84), (-20, 60, 86), (-20, 16, 86)], 3, 'dark'); t(ring([[-5, 14], [5, 14], [5, 11.4], [-5, 11.4]], 150, 92, 22, 'x', 30), 'paintR'); bx(-36, 36, 26, 38, 77, 80, 'paintY', .6)
def genset():
    b = bx(-90, 90, 20, 86, -44, 44); cut(b, *[bx(-74+k*7, -70+k*7, 34, 72, 40, 60) for k in range(9)], bx(20, 78, 34, 74, 42.4, 60)); bevel(b, 3, 3); t(b, 'paintY'); bx(-92, 92, 8, 21, -42, 42, 'dark', 2); bx(-86, 86, 86, 90, -40, 40, 'dark', 1.5)
    bx(22, 76, 36, 72, 42.4, 44, 'dark'); [t(ring([[0, 5], [1.6, 5]], 60, 44, 14, 'x', 34+k*15), 'glass') for k in range(3)]; [t(ring([[0, 2.4], [2.4, 2.4]], 45, 44, 10, 'x', 32+k*9), ['paintR', 'green', 'dark'][k % 3]) for k in range(5)]
    for s in S2: [t(ring([[-7, 13], [7, 13]], 13, s*46, 22, 'x', u), 'rubber') for u in (-52, 52)]; [t(ring([[-8, 6], [8, 6]], 13, s*46, 12, 'x', u), 'steel') for u in (-52, 52)]
    t(ring([[90, 4], [94, 4]], 0, -22, 12, 'v', -60), 'rust'); tube([(-60, 88, -22), (-60, 95, -22), (-48, 95, -22)], 3, 'rust', 10); [tube([(e*58, 90, w), (e*58, 95, w), (e*30, 95, w), (e*30, 90, w)], 1.3, 'dark', 8) for e in (1,) for w in (0,)]
def smoke():
    t(ring([[-5, 2.7], [-4.7, 3], [-4.2, 3.06], [-4, 2.95], [4, 2.95], [4.2, 3.06], [4.7, 3.0], [5, 2.6]], 0, 0, 36, 'v'), 'green', 40); t(ring([[.9, 3.0], [2.9, 3.0]], 0, 0, 36, 'v'), 'white', 60)
    fuze(5, .9)
def fuze(z, k=1, L=7.2):
    t(ring([[z-.2, 1.5*k], [z+.5, 1.5*k], [z+.7, 1.1*k], [z+2.2, 1.05*k], [z+2.4, .8*k]], 0, 0, 22, 'v'), 'steel', 30); b = box(-.8, .8, z+1.2, z+2.6, 1.5); t(bevel(b, .2, 2), 'steel')
    sp = plate([(-.2, z+2.4), (1.4, z+2.7), (2.4, z+2.4), (3.15, z+1.4), (3.5, z-1), (3.45, z-L), (3.2, z-L), (3.2, z-1), (2.85, z+1.2), (2.2, z+2.1), (1.3, z+2.35), (-.2, z+2.1)], .95); t(bevel(sp, .08, 1), 'steel', 30)
    tube([(1.35*math.cos(a), z+1.6+1.35*math.sin(a), -1.9) for a in np.linspace(0, 6.3, 25)], .12, 'steel', 7); tube([(0, z+1.7, .9), (0, z+1.7, -1.3)], .13, 'steel', 8)
def flash():
    o = ring([[-5.7, 2.2], [-5.5, 2.45], [-4.7, 2.5], [-4.5, 2.2], [4.3, 2.2], [4.5, 2.5], [5.4, 2.45], [5.6, 2.1]], 0, 0, 36, 'v')
    for row, zz in ((0, -2.4), (1, 0), (0, 2.6)):
        for k in range(6): a = (k+row*.5)*math.pi/3; c = ring([[-1.2, .52], [1.2, .52]], 0, 0, 14); c.data.transform(Matrix.Translation((2.2*math.cos(a), 2.2*math.sin(a), zz)) @ Matrix.Rotation(a, 4, 'Z')); cut(o, c)
    t(o, 'alu', 30); t(ring([[-5, 1.75], [5, 1.75]], 0, 0, 24, 'v'), 'dark'); t(ring([[-4.4, 2.24], [-3.6, 2.24]], 0, 0, 36, 'v'), 'blue', 60); fuze(5.6, .8)
def he():
    # fragmentation grenade: a round steel body in two pressed halves with a raised seam, a stencilled band and a hooked fuze
    t(ring([[-3.25, .2], [-3.2, 1.0], [-2.85, 1.75], [-2.2, 2.45], [-1.3, 2.98], [-.35, 3.2], [-.3, 3.34], [.3, 3.34], [.35, 3.2], [1.3, 2.98], [2.2, 2.45], [2.85, 1.75], [3.2, 1.3], [3.6, 1.25], [3.7, 1.0]], 0, 0, 40, 'v'), 'green', 45)
    t(ring([[1.45, 2.93], [1.75, 2.8]], 0, 0, 40, 'v'), 'paintY', 60)
    fuze(3.4, .92, 5.2)
def charge():
    # demolition charge: four wrapped blocks on a tray, strapped, with a timer board, battery and leads
    bx(-18, 18, 0, 1.2, -12, 12, 'dark', .5)
    for k in range(4): o = bx(-16+k*8.1, -8.4+k*8.1, 1.2, 9.2, -11, 11); bevel(o, 1, 3); mod(o, 'SUBSURF', levels=1); t(o, 'putty', 60)
    for x in (-7, 7): t(bevel(cut(box(-17.4, 17.4, .4, 9.9, 2.6, x), box(-16.4, 16.4, 1, 9.3, 9, x)), .3), 'tape')
    bx(-14.5, 6.5, 9.4, 10.6, -5.5, 5.5, 'pcb', .3); bx(-13.4, 3, 10.6, 12, -4.8, 1.6, 'dark', .4); 
    for i in range(3):
        for j in range(3): bx(-12.8+i*2.6, -10.8+i*2.6, 10.6, 11.6, 2+j*1.15, 2.95+j*1.15, 'white' if i+j else 'redw', .25)
    for k in range(5): t(ring([[10.6, .45], [11.8, .45]], 0, 2.6, 12, 'v', -3+k*1.7), ['copper', 'dark'][k % 2])
    bx(9, 14.6, 9.4, 12.6, -5, 1.5, 'blue', .6); t(ring([[12.4, .7], [13, .7]], 0, -3.4, 14, 'v', 11.8), 'steel')
    for k, (c, z) in enumerate((('redw', 0), ('dark', 1.3), ('paintY', -1.2), ('redw', 2.4))): tube([(9, 11, -3+z), (7.4, 13+k*.3, -3+z), (4+k, 13.4, 2+z*.5), (1+k*2, 12, 5.5), (-6+k*7, 10, 7.5+k*.3), (-12+k*8, 8.8, 9)], .24, c, 7)
    for k in range(4): t(ring([[8.6, .5], [11, .5], [11.4, .3]], 0, 9, 12, 'v', -12+k*8.1), 'alu')
JOBS = dict(container=(lambda: container(600), 1024, 5200, 60), container_s=(lambda: container(200, 196, 243), 1024, 3600, 60), tank=(tank, 1024, 4200, 45), coil=(coil, 1024, 3200, 40), ladle=(ladle, 1024, 5200, 45), beams=(beams, 1024, 1500, 30), sandwall=(sandwall, 1024, 4200, 22), rubble=(rubble, 1024, 5200, 26),
    skip=(skip, 1024, 3200, 40), carburnt=(carburnt, 1024, 7000, 50), tram=(tram, 2048, 15000, 70), kiosk=(kiosk, 1024, 2600, 50), fountain=(fountain, 1024, 5200, 40), mill=(mill, 1024, 5200, 45), genset=(genset, 1024, 4200, 40), smoke=(smoke, 512, 2600, 3), flash=(flash, 512, 3600, 3), he=(he, 512, 3000, 3), charge=(charge, 1024, 7000, 6))
# ---------- Tube and Office (1.23.0) ----------
def swivel(u, x, ry, tilt=0):
    n0 = len(T); s = bx(-23, 23, 44, 51, -22, 22); bevel(s, 3, 3); t(s, 'cloth', 50)
    b = plate([[-20, 58], ['q', -23, 78, -19, 98], ['q', 0, 102, 19, 98], ['q', 23, 78, 20, 58], ['q', 0, 55, -20, 58]], 6, 23, n=6); bevel(b, 2, 2); t(b, 'cloth', 50)
    bx(-4, 4, 40, 72, 25, 28, 'dark', 1); bx(-8, 8, 40, 44, -10, 26, 'dark', 1); t(rod(16, 41, 2.4, 0, 0, 12, 'v'), 'steel'); t(rod(10, 24, 3.6, 0, 0, 12, 'v'), 'dark')
    for s in S2: bx(s*27-2.5, s*27+2.5, 65, 68, -14, 12, 'dark', 1.2); bx(s*27-1.4, s*27+1.4, 46, 66, -2, 3, 'dark', .6)
    for k in range(5): a = k*1.2566; tube([(0, 13, 0), (15*math.cos(a), 10, 15*math.sin(a)), (28*math.cos(a), 7, 28*math.sin(a))], 2, 'dark', 6); t(ring([[-2.4, 3.2], [2.4, 3.2]], 3.3, 28*math.sin(a), 10, 'x', 28*math.cos(a)), 'rubber')
    from mathutils import Euler
    M = Matrix.Translation((u, -x, 0)) @ Euler((0, tilt, ry)).to_matrix().to_4x4()
    for o, _, _ in T[n0:]: o.data.transform(M)
def screen(u, v, x, side, ry=0):
    n0 = len(T); s = bx(-27, 27, 14, 46, -1.6, 1.6); cut(s, bx(-25.6, 25.6, 16.6, 44.6, 1, 3)); bevel(s, .5); t(s, 'dark'); bx(-25.6, 25.6, 16.6, 44.6, .6, 1, 'glass'); bx(-14, 14, 20, 40, -4, -1.4, 'dark', 1.4)
    bx(-2.6, 2.6, 1, 26, -5, -3, 'dark', .5); t(bevel(bx(-12, 12, 0, 1.4, -10, 7), .6), 'dark')
    M = Matrix.Translation((u, -x, v)) @ Matrix.Rotation((0 if side > 0 else math.pi)+ry, 4, 'Z')
    for o, _, _ in T[n0:]: o.data.transform(M)
def keys(u, v, x, side):
    bx(u-21, u+21, v, v+1.8, x-6.5, x+6.5, 'dark', .5)
    for r in range(4): bx(u-20, u+(12 if r < 3 else 20), v+1.8, v+2.5, x-5.4+r*2.8, x-3.2+r*2.8, 'putty2', .15)
    t(bevel(bx(u+26*side-3, u+26*side+3, v, v+3, x-5, x+5), 1.3, 2), 'dark', 50)
def deskpod():
    R = random.Random(7); bx(-97, 97, 62, 118, -2, 2, 'cloth', .8); bx(-98, 98, 117, 120, -2.6, 2.6, 'alu', .6); [bx(e*97-1.5, e*97+1.5, 2, 120, -2.8, 2.8, 'alu', .5) for e in S2]
    for s in S2:
        bx(-97, 97, 71.5, 75, min(s*3, s*80), max(s*3, s*80), 'oak', .7); bx(-90, 90, 34, 70, s*8-1, s*8+1, 'putty2')
        for e in S2: bx(e*92-2, e*92+2, 4, 71, min(s*8, s*14), max(s*8, s*14), 'alu', .5); bx(e*92-2, e*92+2, 0, 4, min(s*6, s*76), max(s*6, s*76), 'alu', .6); bx(e*92-2, e*92+2, 67, 71, min(s*6, s*74), max(s*6, s*74), 'alu', .5)
        a, b = sorted((s*20, s*74)); p = bx(-20, 20, 3, 60, a, b); bevel(p, .8); t(p, 'putty2')
        for k in range(3): z = 5+k*18.4; bx(-19, 19, z, z+17.4, s*74-.4, s*74+1.6, 'putty2', .5); bx(-6, 6, z+12, z+13.6, s*75.4-.4, s*75.4+1.8, 'steel', .3)
        for e in S2:
            u = e*50+R.uniform(-4, 4); screen(u, 75, s*26, s, R.uniform(-.22, .22)); keys(u, 75, s*54, s*e)
        for k in range(6): o = bx(-10.5, 10.5, 0, .35, -14.8, 14.8, 'paper'); place(o, R.uniform(-30, 30), 75.1+k*.35, s*R.uniform(40, 62), 0, 0, R.uniform(-.7, .7))
        for k in range(4): bx(-13+k*5.2, -8.4+k*5.2, 75, 75+R.uniform(26, 31), min(s*8, s*34), max(s*8, s*34), ['blue', 'dark', 'paintR', 'putty2'][(k+(s > 0)) % 4], .3) if s > 0 else None
        t(ring([[75, 3.6], [84, 4.1], [84, 3.6], [77, 3.2]], 0, s*66, 18, 'v', -78 if s > 0 else 80), 'white', 50)
        swivel(-48+R.uniform(-5, 5), s*74, (0 if s > 0 else math.pi)+R.uniform(-.3, .3)); swivel(50+R.uniform(-5, 5), s*73, (0 if s > 0 else math.pi)+R.uniform(-.5, .5))
def srvrack():
    R = random.Random(5)
    for s in S2:
        for k in (-1, 0, 1):
            u = k*65; a, b = sorted((s*2, s*94)); o = bx(u-32, u+32, 4, 190, a, b); cut(o, bx(u-26, u+26, 12, 184, min(s*84, s*120), max(s*84, s*120))); bevel(o, 1); t(o, 'dark'); bx(u-30, u+30, 0, 4, min(s*6, s*90), max(s*6, s*90), 'dark')
            z = 13
            while z < 178:
                h = [4.4, 8.9, 8.9, 13.3, 17.8][R.randrange(5)]
                if z+h > 184: break
                kd = R.randrange(5); x0 = s*84; x1 = s*(88+R.uniform(0, 2.2)); a, b = sorted((x0, x1))
                if kd: bx(u-25.5, u+25.5, z+.3, z+h-.3, a, b, ['dark', 'black', 'steel', 'black'][kd-1])
                if kd and h > 8: 
                    n = 7 if h > 12 else 9
                    for q in range(n): w = 44/n; bx(u-23+q*w, u-23+q*w+w*.8, z+1.4, z+h-1.4, *sorted((x1, x1+s*.9)), 'steel' if kd == 1 else 'black')
                elif kd: [bx(u-22+q*3.4, u-20+q*3.4, z+1.2, z+3.2, *sorted((x1, x1+s*.5)), 'black') for q in range(9)]
                for e in S2:
                    if kd: bx(u+e*25-1, u+e*25+1, z+.8, z+h-.8, *sorted((x1, x1+s*1.4)), 'steel')
                z += h
            fuse()
            if k != 0: tube([(u-20, 150, s*88), (u-22, 130, s*96), (u-18, 90, s*95), (u-21, 40, s*96), (u-20, 20, s*89)], .7, 'blue', 6); tube([(u-22, 160, s*88), (u-23.5, 120, s*95.5), (u-20, 70, s*96), (u-22, 32, s*89)], .7, 'paintY', 6)
def cabinets():
    R = random.Random(3)
    for s in S2:
        for k in S2:
            u = k*49; o = bx(u-47.5, u+47.5, 4, 188, *sorted((s*1, s*92))); bevel(o, .8); t(o, 'putty2'); bx(u-46, u+46, 0, 4, *sorted((s*4, s*88)), 'dark')
            if (k > 0) == (s > 0): # drawers
                for q in range(4): z = 7+q*45; pull = 9 if q == 2 and s > 0 else 0; bx(u-45, u+45, z, z+43, *sorted((s*88, s*(94+pull))), 'putty2', .7); bx(u-12, u+12, z+32, z+35, *sorted((s*(94+pull), s*(97+pull))), 'steel', .6); bx(u-8, u+8, z+22, z+28, *sorted((s*(94+pull), s*(94.8+pull))), 'paper', .2)
            else:
                for d in S2: bx(u+d*23-22, u+d*23+22, 8, 184, *sorted((s*91, s*94)), 'putty2', .7); bx(u+d*3-1, u+d*3+1, 88, 108, *sorted((s*94, s*97)), 'steel', .5); [bx(u+d*23-12, u+d*23+12, 168+j*3, 169.4+j*3, *sorted((s*93.6, s*94.5)), 'dark') for j in range(4)]
    pass
def boardtable():
    o = plate([[-255, 0], ['q', -262, 0, -262, 0], [262, 0], [262, 4], [-262, 4]], 150); 
    for p in o.data.vertices: pass
    bpy.data.objects.remove(o)
    o = bx(-262, 262, 71, 75.5, -72, 72); 
    bevel(o, 1.2, 3); t(o, 'oak'); bx(-250, 250, 66, 71, -60, 60, 'dark', 1)
    for u in (-170, 0, 170): bx(u-32, u+32, 4, 66, -9, 9, 'dark', 2); bx(u-38, u+38, 0, 5, -46, 46, 'steel', 1.6)
    R = random.Random(11)
    for k in range(5):
        for s in S2:
            if (k, s) == (3, 1): continue
            swivel(-208+k*104+R.uniform(-8, 8), s*(92+R.uniform(-4, 14)), (0 if s > 0 else math.pi)+R.uniform(-.5, .5))
    for k in range(12): o = bx(-10.5, 10.5, 0, .4, -14.8, 14.8, 'paper'); place(o, R.uniform(-230, 230), 75.6, R.uniform(-50, 50), 0, 0, R.uniform(-1.5, 1.5))
    for u, x in ((-150, 30), (60, -34), (190, 26)): bx(u-17, u+17, 75.5, 77.4, x-12, x+12, 'dark', .5); o = bx(-17, 17, 0, 1.2, 0, 23, 'dark', .4); place(o, u, 77.2, x-12*(1 if x > 0 else -1), -1.25 if x > 0 else 1.25, 0, 0 if x > 0 else math.pi)
    t(ring([[75.5, 9], [77, 16], [79, 17], [81, 9], [81.5, 0.1]], 0, 0, 3, 'v'), 'dark', 40); [t(ring([[75.5, 3.6], [84, 4.1], [84, 3.6], [77, 3.2]], 0, x, 18, 'v', u), 'white', 50) for u, x in ((-100, 45), (20, -50), (120, 48), (-220, -40))]
def counter():
    b = bx(-98, 98, 10, 86, -84, 84); bevel(b, .6); t(b, 'white'); bx(-94, 94, 0, 10, -78, 78, 'dark'); w = bx(-99, 99, 86, 90, -92, 92); cut(w, bx(-70, -14, 80, 100, -30, 18)); bevel(w, .9, 3); t(w, 'graphite')
    k = bx(-71, -13, 72, 90.6, -31, 19); cut(k, bx(-68, -16, 74, 100, -28, 16)); bevel(k, 1); t(k, 'steel'); tube([(-42, 90, -36), (-42, 122, -36), (-42, 128, -30), (-42, 126, -14), (-42, 118, -12)], 1.5, 'steel', 10); bx(-50, -46, 90, 95, -38, -34, 'steel', .8)
    for s in S2:
        for q in range(4): u = -73+q*48.6; bx(u-23.4, u+23.4, 12, 84, *sorted((s*83, s*86)), 'white', .6); bx(u-9, u+9, 77, 79, *sorted((s*86, s*88.6)), 'steel', .5)
    m = bx(20, 74, 90, 121, -34, 8); cut(m, bx(24, 60, 95, 117, 5, 12)); bevel(m, 1.4); t(m, 'dark'); bx(24, 60, 95, 117, 4, 5.4, 'glass'); bx(62, 72, 94, 118, 7.6, 9, 'black', .4); t(ring([[90, 6.4], [94, 8.4], [108, 8], [112, 6], [113, 4]], 0, 44, 22, 'v', 60), 'steel', 50); [t(ring([[90, 3.6], [99, 4.1], [99, 3.6], [92, 3.2]], 0, 40+k*9, 16, 'v', 10+k*7), ['white', 'blue', 'paintR'][k], 50) for k in range(3)]
def vending():
    for s in S2:
        a, b = sorted((s*2, s*90)); o = bx(-92, 92, 8, 188, a, b); cut(o, bx(-84, 40, 40, 178, *sorted((s*40, s*120)))); cut(o, bx(-70, 26, 14, 30, *sorted((s*70, s*120)))); bevel(o, 2, 2); t(o, 'blue' if s > 0 else 'paintR'); bx(-88, 88, 0, 8, *sorted((s*6, s*84)), 'dark')
        bx(-84, 40, 40, 178, *sorted((s*88, s*88.8)), 'glass'); [bx(-84, 40, 54+q*25, 55.6+q*25, *sorted((s*42, s*86)), 'steel') for q in range(5)]; R = random.Random(int(s)+3)
        bx(48, 86, 60, 170, *sorted((s*90, s*92.5)), 'dark', .8); bx(54, 80, 136, 158, *sorted((s*92.4, s*93.2)), 'glass'); [bx(55+i*8, 61+i*8, 100+j*8, 106+j*8, *sorted((s*92.4, s*93.6)), 'steel', .3) for i in range(3) for j in range(4)]; bx(58, 76, 70, 80, *sorted((s*92.4, s*94)), 'steel', .5); bx(-68, 24, 15, 29, *sorted((s*71, s*73)), 'black')
        bx(-86, 86, 178.6, 187, *sorted((s*89.6, s*91)), 'white', .3)
        for e in S2:   # what the sides of such a machine are: a riveted sheet, vents, a plate, a pipe
            q = e*92; m = 'blue' if s > 0 else 'paintR'
            bx(*sorted((q, q+e*.9)), 14, 182, *sorted((s*7, s*85)), m, .3)
            for j in range(9): bx(*sorted((q+e*.6, q+e*2.1)), 22+j*4.2, 24.4+j*4.2, *sorted((s*18, s*74)), 'dark', .25)
            for j in range(6): bx(*sorted((q+e*.6, q+e*1.8)), 150+j*4, 152.2+j*4, *sorted((s*24, s*68)), 'dark', .25)
            bx(*sorted((q+e*.8, q+e*1.3)), 96, 112, *sorted((s*56, s*76)), 'steel', .2); bx(*sorted((q+e*.8, q+e*1.2)), 74, 84, *sorted((s*12, s*30)), 'white', .1)
            for z in (17, 60, 98, 138, 179): bolts([], 1, 'steel'); [t(rod(q+e*.4, q+e*1.7, .9, z, s*x_, 8, 'x') if False else bx(*sorted((q+e*.6, q+e*1.5)), z-.8, z+.8, s*x_-.8, s*x_+.8), 'steel', 30) for x_ in (10, 82)]
            bx(*sorted((q-e*1, q+e*1.4)), 8, 188, *sorted((s*86, s*90.4)), 'steel', .4)
def bench():
    for e in S2: bx(e*94-3, e*94+3, 0, 104, -4, 4, 'steel', 1)
    o = bx(-91, 91, 12, 98, -5, 5); cut(o, bx(-86, 86, 17, 93, 3.6, 9), bx(-86, 86, 17, 93, -9, -3.6)); bevel(o, .8); t(o, 'dark'); bx(-96, 96, 99, 104, -6, 6, 'steel', 1.4)
    for s in S2:
        for k in range(4):
            u = -69+k*46; p = plate([[2, 45], ['q', 4, 42, 10, 42], [42, 42.6], ['q', 47, 43, 48, 40], [48, 38.4], ['q', 46, 41, 42, 41], [10, 40.4], ['q', 2, 40, 0, 46], [-7, 76], [-5, 76.6]], 42, 0, n=5)
            p.data.transform(Matrix.Translation((u, -s*18, 0)) @ Matrix.Rotation(-s*math.pi/2, 4, 'Z')); mod(p, 'SOLIDIFY', thickness=.1); bevel(p, .3, 1); t(p, 'seatblue', 40)
        bx(-94, 94, 34, 39, *sorted((s*34, s*40)), 'steel', 1)
        for u in (-80, 0, 80): bx(u-3, u+3, 0, 35, *sorted((s*33, s*40)), 'steel', .8); bx(u-6, u+6, 0, 1.6, *sorted((s*24, s*52)), 'steel', .4)
        for u in (-46, 0, 46): tube([(u, 42, s*24), (u, 62, s*26), (u, 63, s*50), (u, 42, s*56)], 1.3, 'steel', 8)
def ticketgate():
    for s in S2:
        x = s*82; o = plate([[-88, 0], [88, 0], [88, 80], ['q', 88, 98, 70, 98], [-70, 98], ['q', -88, 98, -88, 80]], 30, x, n=8); bevel(o, 2, 3); t(o, 'steel'); bx(-86, 86, 0, 6, x-16, x+16, 'dark', .6); bx(-66, 66, 98, 100.4, x-13, x+13, 'black', .8)
        for e in S2: q = bx(-13, 13, 0, 1.6, -9, 9); bevel(q, .5); t(place(q, e*56, 100.2, x, 0, 0, 0), 'paintY'); bx(e*87.8-.6, e*87.8+.9, 56, 78, x-10, x+10, 'glass', .3)
        for y in S2: bx(-60, 60, 30, 84, x+y*15-.6, x+y*15+.6, 'dark', .3)
        p = plate([[-1, 14], [1, 14], [1, 90], ['q', 1, 96, -1, 96]], 58, s*36); 
        p.data.transform(Matrix.Identity(4)); bevel(p, .4); t(p, 'redw'); bx(-3, 3, 10, 96, s*66-2.5, s*66+2.5, 'steel', .8)
def ticketmachine():
    for s in S2:
        for k in S2:
            u = k*49; o = plate([[0, 0], [92, 0], [92, 96], [80, 150], [80, 188], [0, 188]], 94, 0); o.data.transform(Matrix.Translation((u, 0, 0)) @ Matrix.Rotation(-s*math.pi/2, 4, 'Z')); bevel(o, 1.6); t(o, 'blue')
            def face(a, b, c, d, h, m, r=.4): q = bx(a, b, 0, h, c, d); bevel(q, r) if r else 0; q.data.transform(Matrix.Translation((u, -s*92, 96)) @ Matrix.Rotation(0 if s > 0 else math.pi, 4, 'Z') @ Matrix.Rotation(math.radians(90-12.5), 4, 'X')); t(q, m)
            face(-42, 42, -53, -2, .8, 'steel'); face(-38, 16, -50, -14, 1.6, 'glass'); face(22, 38, -48, -40, 1.8, 'dark'); [face(22+i*5.6, 26.6+i*5.6, -35+j*5.4, -31+j*5.4, 1.6, 'steel', .2) for i in range(3) for j in range(4)]; face(-36, -10, -10, -5, 1.8, 'black'); face(20, 38, -10, -5, 1.8, 'paintY')
            z = s*92; bx(u-42, u+42, 8, 88, *sorted((z, z+s*1.2)), 'steel', .4); bx(u-26, u+26, 30, 46, *sorted((z+s*.4, z+s*2.6)), 'dark', .8); bx(u-22, u+22, 33, 43, *sorted((z+s*2, z+s*3)), 'black'); bx(u-44, u+44, 156, 182, *sorted((s*79, s*81.4)), 'white', .4); bx(u-46, u+46, 0, 6, *sorted((s*4, s*94)), 'dark')
def helppoint():
    t(ring([[0, 27], [4, 28], [6, 25], [84, 27], [88, 30], [92, 30], [94, 26], [90, 22]], 0, 0, 28, 'v', -48), 'dark', 35); [bx(-48+27*math.cos(a)-1.4, -48+27*math.cos(a)+1.4, 10, 82, 27*math.sin(a)-1.4, 27*math.sin(a)+1.4, 'steel', .4) for a in [q*.5236 for q in range(12)]]
    o = bx(10, 80, 0, 100, -20, 20); bevel(o, 2.4, 3); t(o, 'white'); [bx(12, 78, 6, 42, *sorted((s*19.6, s*20.8)), 'blue', .4) for s in S2]
    for s in S2: bx(16, 74, 47, 96, *sorted((s*19.6, s*21.4)), 'steel', .8); t(ring([[0, 6], [2.4, 6], [3, 4]] if s > 0 else [[-3, 4], [-2.4, 6], [0, 6]], 76, s*21.4, 20, 'x', 32), 'paintR'); t(ring([[0, 6], [2.4, 6], [3, 4]] if s > 0 else [[-3, 4], [-2.4, 6], [0, 6]], 76, s*21.4, 20, 'x', 56), 'blue'); [bx(26+j*5, 28+j*5, 84, 93, *sorted((s*21, s*21.8)), 'black') for j in range(7)]
def carside():
    # one two-metre bay of an underground train: +x is the outside, seats and glass at -x
    P = [[100, 32], ['q', 101, 60, 101, 120], ['q', 101, 210, 84, 262], ['q', 74, 284, 50, 292], [-100, 292], [-100, 262], [-50, 262], [-50, 46], [-100, 46], [-100, 8], [40, 8], [60, 20], [90, 26]]
    o = plate(P, 200, n=8); o.data.transform(Matrix.Rotation(-math.pi/2, 4, 'Z')); w = plate([[-76, 118], [76, 118], [84, 126], [84, 206], [76, 214], [-76, 214], [-84, 206], [-84, 126]], 70, 100); cut(o, w); cut(o, plate([[-80, 112], [80, 112], [84, 118], [84, 200], [80, 204], [-80, 204], [-84, 200], [-84, 118]], 30, -50)); t(o, 'white', 30)
    g = bx(-84, 84, 118, 214, 90, 91, 'glass'); g2 = bx(-84, 84, 112, 204, -44, -43, 'glass'); [bx(-86, 86, z-1.4, z+1.4, 91, 100-(3 if z > 150 else 0), 'black', .5) for z in (118, 213)]; [bx(e*85-1.4, e*85+1.4, 118, 214, 91, 99, 'black', .5) for e in S2]; [bx(-86, 86, z-1.4, z+1.4, -53, -45, 'steel', .5) for z in (112, 203)]
    bx(-100, 100, 36, 92, 100.2, 102, 'redw', .3); bx(-100, 100, 95, 101, 100.4, 102, 'blue', .3); bx(-100, 100, 224, 230, 97, 100, 'dark', .6); bx(-1, 1, 34, 260, 96, 101.6, 'dark')
    for k in range(4):
        u = -75+k*50; c = bx(u-23, u+23, 45, 53, -99, -52); bevel(c, 3, 3); t(c, 'moquette', 50); b = bx(u-23, u+23, 54, 104, -60, -51); bevel(b, 3, 3); t(b, 'moquette', 50)
        if k: bx(u-26.5, u-23.5, 62, 66, -96, -56, 'handY', 1.2)
    bx(-100, 100, 10, 44, -100.6, -99.6, 'dark'); tube([(-100, 224, -92), (100, 224, -92)], 1.7, 'handY', 10); [tube([(e*50, 224, -92), (e*50, 260, -92)], 1.3, 'handY', 8) for e in S2]; bx(-98, 98, 214, 250, -53, -51.6, 'adcard', .4)
    bx(-92, 92, 0, 30, -30, 70, 'dark', 3); [t(ring([[-8, 26], [8, 26]], 27, 74, 26, 'x', e*46), 'steel') for e in S2]
def cab():
    # the driving end, six metres wide: +u is forward
    P = [[-100, 8], [70, 8], ['q', 98, 20, 99, 60], ['q', 100, 120, 92, 170], ['q', 80, 250, 40, 280], ['q', 20, 292, -20, 292], [-100, 292]]
    o = plate(P, 600, n=9); bevel(o, 26, 5, 50); cut(o, bx(40, 140, 124, 232, -268, -84), bx(40, 140, 124, 232, 84, 268), bx(66, 140, 40, 240, -64, 64)); t(o, 'white', 40)
    for x0, x1 in ((-268, -84), (84, 268)): bx(64, 66, 122, 234, x0, x1, 'glass'); [bx(58, 96-(z > 150)*22, z-2, z+2, x0, x1, 'black', .8) for z in (124, 232)]; [bx(58, 84, 124, 232, x-2, x+2, 'black', .8) for x in (x0, x1)]; tube([(98, 128, (x0+x1)/2+20), (84, 190, (x0+x1)/2-30)], 1.3, 'black', 7)
    bx(66, 70, 42, 238, -62, 62, 'redw', 1); bx(69.6, 71, 126, 226, -44, 44, 'glass', .4); bx(70, 75, 96, 100, 34, 52, 'steel', .8); [bx(66, 97, 40, 238, x-2, x+2, 'steel', .8) for x in (-64, 64)]
    bx(80, 100.6, 46, 104, -296, -68, 'redw', 1); bx(80, 100.6, 46, 104, 68, 296, 'redw', 1)
    for x in (-236, -200, 200, 236): t(ring([[90, 14], [102, 14], [104, 12], [101, 10]], 74, x, 22, 'u'), 'steel', 40); t(ring([[98, 10.6], [101.6, 10.6]], 74, x, 22, 'u'), 'cream' if abs(x) < 210 else 'redw')
    o = bx(56, 72, 242, 270, -110, 110); bevel(o, 1.5); t(o, 'black'); bx(80, 122, 20, 40, -16, 16, 'dark', 4); bx(60, 92, 6, 34, -250, 250, 'dark', 4); [tube([(90, 30, x), (108, 22, x+4), (104, 4, x+14)], 2.4, 'rubber', 8) for x in (-60, -44, 46)]
    bx(-98, 60, 0, 10, -200, 200, 'dark')
def wallkit():
    # a two-metre length of wall services: cable tray, bundled cables, conduit and a junction box; -x is the wall
    [bx(-100, 100, 30+z, 32+z, -14, 8, 'steel', .4) for z in (0, 26)]; [bx(u-2, u+2, 20, 66, -14, -11, 'steel', .5) for u in (-70, 0, 70)]
    R = random.Random(6); 
    for z in (33.6, 59.6):
        for k in range(5): r = R.uniform(1.2, 1.9); x = -9+k*3.7; tube([(-100+q*25, z+r*.6+(0 if q in (0, 8) else R.uniform(-.2, .5)), x+(0 if q in (0, 8) else R.uniform(-.6, .6))) for q in range(9)], r, ['black', 'dark', 'black', 'redw', 'blue'][(k+int(z)) % 5], 7)
    for z, r, m in ((8, 3.2, 'dark'), (0, 2, 'steel')): tube([(-100, z, -9), (100, z, -9)], r, m, 10); [t(ring([[-2, r+1], [2, r+1]], z, -9, 12, 'u', ), 'steel').data.transform(Matrix.Translation((u, 0, 0))) for u in (-60, 60)]
MAT.update(handY=('c79a1e', 'b88d1a', .4, .1, 0, 'd8c070', .4, .3, .3, .04), adcard=('8f9c9a', 'c0a684', .6, 0, 0, 'd0ccc0', .2, .4, .08, .02), cloth=('3c4654', '343d4a', .96, 0, 0, '5a6472', .1, .35, 2, .3), oak=('a5835c', '94744f', .5, 0, 0, 'b99a74', .3, .4, .3, .08), putty2=('b4b5b0', 'a5a6a1', .5, .0, .08, '77736b', .5, .45, .3, .06), paper=('dcdad2', 'cfccc2', .9, 0, 0, 'dcdad2', 0, .3, .5, .02), black=('121315', '191a1c', .5, .1, 0, '3a3b3d', .3, .3, .3, .05),
    card=('9a7a54', '8a6c48', .95, 0, 0, 'ab8c66', .3, .4, .6, .1), graphite=('3a3b3e', '47484b', .3, 0, 0, '5a5b5e', .2, .3, 1.5, .03), seatblue=('2c4a6e', '27425f', .42, .3, .1, '8a9098', .7, .5, .3, .06), moquette=('33405e', '6a3038', .97, 0, 0, '58607a', .1, .5, 1.6, .3))
JOBS.update(deskpod=(deskpod, 1024, 9000, 40), srvrack=(srvrack, 1024, 5200, 30), cabinets=(cabinets, 1024, 1800, 40), boardtable=(boardtable, 1024, 9000, 40), counter=(counter, 1024, 3400, 40), vending=(vending, 2048, 12900, 30), bench=(bench, 1024, 4200, 40), ticketgate=(ticketgate, 1024, 2200, 40), ticketmachine=(ticketmachine, 1024, 3400, 40), helppoint=(helppoint, 512, 2200, 40),
    carside=(carside, 1024, 3200, 50), cab=(cab, 1024, 6000, 60), wallkit=(wallkit, 512, 1500, 30))
# ---------- 1.29.0: the Korean quarter and the castle ----------
MAT.update(granite=('a7a49c', '8f8c84', .92, 0, 0, 'c4c1b8', .5, .7, .35, .35), onggi=('4a2e20', '2f1d15', .28, .05, 0, '7a5238', .3, .35, .3, .05), redlac=('8a2f22', '74261c', .5, 0, 0, 'a85a44', .5, .4, .4, .06), jade=('3f6f62', '34604f', .55, 0, 0, '7a9a8c', .4, .4, .4, .06), canvasR=('9a3b30', '86332a', .95, 0, 0, 'b06050', .1, .5, 1.4, .3), canvasB=('d8cfb8', 'c8bfa6', .95, 0, 0, 'e0d8c4', .1, .5, 1.4, .3), oldwood=('6b513a', '513c2a', .85, 0, 0, '917458', .6, .5, .5, .3), straw=('b99a55', '96783c', .97, 0, 0, 'd2b878', .4, .4, 2.2, .9), blackiron=('2a2b2d', '35332f', .6, .5, .5, '6a655f', .5, .5, .3, .15), bronze=('6f5a34', '4f5a44', .5, .7, 0, 'a08a56', .5, .5, .3, .1), ember=('1c1512', '3a1a0c', .95, 0, 0, '6a2a10', .3, .3, .2, .8), limest=('b8ab90', 'a0947a', .92, 0, 0, 'd2c7ae', .5, .75, .4, .35), fish=('8b9aa2', '6f7d86', .35, .2, 0, 'c0ccd0', .2, .3, .2, .05), cabbage=('7f9a52', 'b9c88a', .8, 0, 0, 'd8dfb8', .3, .3, .2, .5), orange=('c8641e', 'b2541a', .5, 0, 0, 'd88a4a', .1, .3, .1, .05))
def ngon(r, z0, z1, n=6, mat='granite', b=2, r1=None, rot=0, seg=3):
    P = [math.pi*2*k/n+rot for k in range(n)]; r1 = r if r1 is None else r1
    o = mesh([(r*math.cos(a), r*math.sin(a), z0) for a in P]+[(r1*math.cos(a), r1*math.sin(a), z1) for a in P], [list(range(n))[::-1], list(range(n, 2*n))]+[[i, (i+1) % n, n+(i+1) % n, n+i] for i in range(n)]); bevel(o, b, seg); return t(o, mat) if mat else o
def eave(r, z, h, n=8, mat='granite', lift=7, th=7):
    """a stone roof with corners that turn up"""
    V, F = [], []; m = n*6; R = [1, .8, .58, .36, .18]
    for j, q in enumerate(R):
        for k in range(m):
            a = 2*math.pi*k/m; c = (k % 6)/6; e = abs(c-.5)*2; rr = r*q*math.cos(math.pi/n)/math.cos((a % (2*math.pi/n))-math.pi/n); V.append((rr*math.cos(a), rr*math.sin(a), z+th+h*(1-q)**.75+lift*e**3*q**3))
    b = len(V)
    for k in range(m): a = 2*math.pi*k/m; e = abs((k % 6)/6-.5)*2; rr = r*math.cos(math.pi/n)/math.cos((a % (2*math.pi/n))-math.pi/n); V.append((rr*.985*math.cos(a), rr*.985*math.sin(a), z+lift*.8*e**3))
    for j in range(len(R)-1):
        for k in range(m): F.append([j*m+k, j*m+(k+1) % m, (j+1)*m+(k+1) % m, (j+1)*m+k])
    F += [[b+k, b+(k+1) % m, (k+1) % m, k] for k in range(m)]+[list(range((len(R)-1)*m, len(R)*m)), list(range(b, b+m))[::-1]]
    return t(mesh(V, F), mat, 42)
def lantern():
    ngon(58, 0, 14, 4, rot=math.pi/4); ngon(50, 14, 22, 8, b=3, r1=44); lathe_ = t(ring([[22, 40], [30, 42], [38, 30], [42, 17], [70, 15], [74, 19], [80, 19], [84, 15], [104, 16], [110, 26], [118, 40], [122, 41]], 0, 0, 40, 'v'), 'granite', 40)
    b = ngon(34, 122, 160, 8, None, 2, rot=math.pi/8); 
    for k in range(4): a = k*math.pi/2; c = box(20, 60, 128, 154, 17); c.data.transform(Matrix.Rotation(a, 4, 'Z')); cut(b, c)
    cut(b, ngon(22, 126, 157, 8, None, 0, rot=math.pi/8)); t(b, 'granite'); eave(62, 160, 16, 8, lift=8, th=6); t(ring([[180, 14], [184, 18], [190, 10], [197, 13], [205, 9], [211, 2]], 0, 0, 24, 'v'), 'granite', 50)
def pagoda():
    ngon(66, 0, 12, 4, rot=math.pi/4); ngon(56, 12, 20, 4, rot=math.pi/4)
    z = 20
    for k in range(3): r = 46-k*9; h = 34-k*8; ngon(r, z, z+h, 4, rot=math.pi/4, b=1.4); [bx(-r*.707+1, r*.707-1, z+3, z+h-3, s*(r*.707)-1, s*(r*.707)+1.2, 'granite', .5) for s in ()]; eave(r+26-k*3, z+h, 11, 4, lift=6, th=8) if 0 else None; q = ngon((r+24-k*3), z+h, z+h+7, 4, 'granite', 1.4, rot=math.pi/4); ngon((r+24-k*3), z+h+7, z+h+17, 4, 'granite', 1, r1=r-4, rot=math.pi/4); z += h+17
    t(ring([[z, 13], [z+6, 15], [z+9, 7], [z+16, 10], [z+22, 6], [z+34, 2]], 0, 0, 20, 'v'), 'granite', 50)
def onggi():
    R = random.Random(4)
    def jar(u, x, h, w):
        p = [[0, w*.52], [h*.06, w*.6], [h*.3, w*.9], [h*.55, w], [h*.78, w*.88], [h*.9, w*.66], [h*.94, w*.62], [h*.96, w*.7], [h, w*.7], [h, w*.58]]; o = ring(p, 0, 0, 40, 'v'); move(o, u=u, x=x); t(o, 'onggi', 60)
        l = ring([[h-.5, w*.6], [h, w*.8], [h+3.4, w*.8], [h+6, w*.66], [h+7.4, w*.2], [h+9, w*.16], [h+11, w*.12]], 0, 0, 36, 'v'); move(l, u=u, x=x); t(l, 'onggi', 50)
        for z in (.62, .67): b = ring([[h*z-1, w*.985], [h*z, w*1.015], [h*z+1, w*.985]], 0, 0, 40, 'v'); move(b, u=u, x=x); t(b, 'onggi', 60)
    for u, x, h, w in ((-46, -42, 84, 42), (44, -46, 78, 40), (0, 40, 86, 44), (-62, 46, 50, 27), (64, 38, 56, 29), (0, -20, 40, 20)): jar(u, x, h, w)
    [ (lambda o: (move(o, u=a, x=b), t(o, 'granite', 40)))(ring([[0, 30], [4, 32], [6, 30]], 0, 0, 14, 'v')) for a, b in () ]
def stall():
    # a street market stall two metres square: counter, crates of produce, striped awning on poles
    for u in (-90, 90):
        for x in (-86, 86): bx(u-3, u+3, 0, 214 if x < 0 else 192, x-3, x+3, 'oldwood', .8)
    bx(-94, 94, 72, 77, -60, 92, 'oldwood', 1); bx(-92, 92, 8, 72, 86, 89, 'canvasR', .6); [bx(-92+k*23, -91+k*23, 8, 72, 88.6, 90, 'oldwood', .3) for k in range(9)]; bx(-92, 92, 20, 23, -58, 86, 'oldwood', .6)
    for k in range(8):
        a = bx(-98+k*24.5, -74+k*24.5, 0, 3, -100, 104, None, 0); a.data.transform(Matrix.Translation((0, 0, 203)) @ Matrix.Rotation(.13, 4, 'X')); t(a, 'canvasR' if k % 2 else 'canvasB')
        f = bx(-98+k*24.5, -74+k*24.5, -17, 0, 0, 2.6, None, 0); f.data.transform(Matrix.Translation((0, -104, 190.5))); t(f, 'canvasR' if k % 2 else 'canvasB')
    R = random.Random(9)
    for k, m in enumerate(('orange', 'cabbage', 'fish', 'orange')):
        u0 = -88+k*45; c = bx(u0, u0+41, 77, 90, 26, 88, None); cut(c, bx(u0+2.4, u0+38.6, 79.4, 100, 28.4, 85.6)); bevel(c, .8); t(c, 'oldwood')
        for i in range(4):
            for j in range(6):
                u, x = u0+7+i*9, 34+j*9.6
                if m == 'fish': o = sweep([(-9, 0, 0, .6, .5, 2), (-5, 0, 0, 2.6, 1.7, 2), (3, 0, 0, 2.9, 1.9, 2), (7, 0, 0, 1.2, .8, 2), (10, 0, 0, 2.6, .4, 2)], 10, 2); place(o, u, 87+R.uniform(0, 3), x, R.uniform(-.2, .2), 0, R.uniform(-.3, .3))
                else: r = 5.4 if m == 'cabbage' else 4.3; o = ring([[-r*.95, r*.3], [-r*.6, r*.8], [0, r], [r*.6, r*.8], [r*.95, r*.3]], 0, 0, 12, 'v'); place(o, u+R.uniform(-.6, .6), 87+R.uniform(0, 4), x, R.uniform(0, 3), R.uniform(0, 3))
                t(o, m, 70)
    [t(ring([[150-q*0, 1], [176, 1]], u, 0, 6, 'v', 0) if 0 else rod(150, 184, .6, 0, 30, 6, 'v', u), 'black') for u in (-45, 45)]; [t(ring([[128, 4], [131, 10], [140, 12], [149, 10], [152, 4]], 0, 30, 20, 'v', u), 'canvasB', 60) for u in (-45, 45)]
    bx(-60, -20, 0, 44, -40, 0, 'oldwood', 1); bx(10, 60, 0, 30, -50, -6, 'card', .8)
def well():
    # a roofed castle well, three and a half metres across with its steps
    ngon(172, 0, 14, 8, 'limest', 3, rot=math.pi/8); ngon(140, 14, 26, 8, 'limest', 3, rot=math.pi/8)
    R = random.Random(2)
    for j in range(5):
        for k in range(18):
            a = (k+.5*(j % 2))*math.pi*2/18; b = bx(-15.6, 15.6, 0, 15.4, 78, 104+R.uniform(-1.5, 1.5), None); bevel(b, 2.2, 2); b.data.transform(Matrix.Rotation(a, 4, 'Z') @ Matrix.Translation((0, 0, 26+j*15.8))); t(b, 'limest')
    t(ring([[104, 74], [105, 107], [112, 109], [116, 106], [116, 78], [104, 74]], 0, 0, 40, 'v'), 'limest', 40); t(rod(30, 60, 80, 0, 0, 30, 'v'), 'dark')
    for u in (-92, 92): bx(u-8, u+8, 110, 262, -8, 8, 'oldwood', 1.6); [ (lambda o: (o.data.transform(Matrix.Translation((u, 0, 232)) @ Matrix.Rotation(s*.8, 4, 'X')), t(o, 'oldwood')))(bx(-5, 5, -34, 34, -5, 5, None)) for s in (-1, 1)]
    t(rod(-104, 104, 8, 176, 0, 20, 'u'), 'oldwood'); t(ring([[-22, 8], [-22, 12], [22, 12], [22, 8]], 176, 0, 20, 'u'), 'burlap', 40); tube([(104, 176, 0), (116, 176, 0), (116, 150, 0), (134, 150, 0)], 2, 'blackiron', 8); tube([(6, 166, 12), (6, 132, 12)], 1.4, 'burlap', 7); t(ring([[108, 11], [131, 15], [131, 13.4], [112, 9]], 0, 12, 20, 'v', 6), 'oldwood', 40)
    bx(-128, 128, 258, 270, -6, 6, 'oldwood', 1.6)
    for s in (-1, 1):
        for j in range(8):
            for k in range(11): q = bx(-137+k*25, -114+k*25, 0, 2.4, 0, 21, None); bevel(q, .5, 1); q.data.transform(Matrix.Translation((R.uniform(-.8, .8), s*(2+j*13.6), 290-j*9.7+(k % 2)*.5)) @ Matrix.Rotation(-s*.62, 4, 'X') @ Matrix.Scale(-s, 4, (0, 1, 0))); (q.data.flip_normals() if s > 0 else 0); t(q, 'oldwood')
        for u in (-126, 126): r = bx(u-5, u+5, 0, 10, 0, 136, None); r.data.transform(Matrix.Translation((0, 0, 284)) @ Matrix.Rotation(-s*.62, 4, 'X') @ Matrix.Scale(-s, 4, (0, 1, 0))); (r.data.flip_normals() if s > 0 else 0); t(r, 'oldwood')
def haycart():
    bx(-90, 78, 58, 64, -56, 56, 'oldwood', 1); [bx(-90+k*24, -84+k*24, 50, 58, -58, 58, 'oldwood', .8) for k in range(8)]; [bx(-90, 78, 66+j*13, 76+j*13, s*58-2, s*58+2, 'oldwood', .8) for s in (-1, 1) for j in range(3)]; [bx(u-3, u+3, 58, 108, s*62-3, s*62+3, 'oldwood', .8) for s in (-1, 1) for u in (-84, -6, 72)]
    [bx(78, 94, 52, 60, s*30-4, s*30+4, 'oldwood', 1) for s in (-1, 1)]
    for s in (-1, 1):
        w = ring([[-4, 46], [-4, 54], [4, 54], [4, 46], [-4, 46]], 54, s*76, 40, 'x', -6); t(w, 'oldwood', 40); t(ring([[-3.4, 53.4], [-3.4, 55.6], [3.4, 55.6], [3.4, 53.4], [-3.4, 53.4]], 54, s*76, 40, 'x', -6), 'blackiron', 40); t(ring([[-9, 9], [-9, 12], [9, 12], [9, 9]], 54, s*76, 20, 'x', -6), 'oldwood', 40)
        for k in range(10): b = bx(-2.6, 2.6, 10, 47, -2.4, 2.4, None); bevel(b, .8); b.data.transform(Matrix.Translation((-6, -s*76, 54)) @ Matrix.Rotation(k*math.pi/5, 4, 'Y')); t(b, 'oldwood')
    t(rod(-88, 88, 4, 54, 0, 16, 'x', -6), 'blackiron')
    R = random.Random(3); o = sweep([(-88, 84, 0, 16, 40, 2.4), (-70, 104, 0, 38, 56, 2.6), (-20, 122, 0, 56, 60, 2.4), (30, 118, 0, 52, 58, 2.4), (66, 100, 0, 36, 52, 2.6), (78, 86, 0, 18, 40, 2.4)], 60, 10)
    for p in o.data.vertices: p.co += p.normal*R.uniform(-4, 5)
    t(o, 'straw', 180)
    for k in range(260): a, l = R.uniform(0, 6.28), R.uniform(8, 20); u, x = R.uniform(-80, 70), R.uniform(-54, 54); z = 122+math.sqrt(max(0, 1-(x/62)**2))*50*(1-((u+5)/110)**2)-2; q = bx(-l, l, -.4, .4, -.7, .7, None); place(q, u, min(z, 172), x, 0, R.uniform(-.5, .5), a); t(q, 'straw')
def cannon():
    t(ring([[-78, 3], [-76, 7], [-70, 7.6], [-66, 4.5], [-62, 9], [-60, 20], [-54, 21], [-52, 18.6], [-20, 17], [-18, 19], [-13, 19], [-11, 16.4], [34, 13.6], [36, 15.4], [40, 15.4], [42, 13.4], [72, 12], [76, 14.6], [82, 16.4], [88, 15.6], [89, 8], [60, 7.4]], 66, 0, 44, 'u'), 'bronze', 40); t(rod(-26, 26, 5, 64, 0, 20, 'x', -4), 'bronze')
    for s in (-1, 1): p = plate([(-104, 6), (-92, 24), (-40, 62), (30, 70), (36, 58), (10, 40), (-60, 12), (-80, 4)], 9, s*24); bevel(p, 1.6); t(p, 'oldwood'); [t(ring([[s*28-.6, 3], [s*28+1.2 if s > 0 else s*28-1.2, 2.4]] if s > 0 else [[s*28-1.2, 2.4], [s*28+.6, 3]], v, 0, 10, 'x', u), 'blackiron') for u, v in ((-70, 26), (-30, 52), (18, 60))]
    [bx(u-5, u+5, v-5, v+5, -22, 22, 'oldwood', 1) for u, v in ((-86, 16), (-46, 42), (20, 54))]
    for s in (-1, 1):
        t(ring([[-4.6, 34], [-4.6, 43], [4.6, 43], [4.6, 34], [-4.6, 34]], 46, s*42, 40, 'x', 0), 'oldwood', 40); t(ring([[-4.8, 42.4], [-4.8, 45], [4.8, 45], [4.8, 42.4], [-4.8, 42.4]], 46, s*42, 40, 'x', 0), 'blackiron', 40); t(ring([[-9, 6], [-9, 10], [9, 10], [9, 6]], 46, s*42, 18, 'x', 0), 'oldwood', 40)
        for k in range(10): b = bx(-2.8, 2.8, 8, 36, -2.6, 2.6, None); bevel(b, .8); b.data.transform(Matrix.Translation((0, -s*42, 46)) @ Matrix.Rotation(k*math.pi/5, 4, 'Y')); t(b, 'oldwood')
    t(rod(-52, 52, 4.4, 46, 0, 16, 'x', 0), 'blackiron')
    for i, (a, b) in enumerate(((58, -34), (72, -34), (65, -46), (65, -38))): o = ring([[-6.6, 2], [-4.6, 5], [0, 7], [4.6, 5], [6.6, 2]], 0, 0, 16, 'v'); place(o, a, 7 if i < 3 else 18, b); t(o, 'blackiron', 60)
def mantlet():
    # a wheeled siege shield, head high
    for k in range(8): R = 188+((k*7) % 5)*2; bx(-94+k*23.6, -71+k*23.6, 14, R, 6, 13, 'oldwood', 1.2)
    for z in (40, 100, 160): bx(-94, 94, z-5, z+5, 13, 17, 'blackiron', .8); [t(ring([[17, 2.4], [18.6, 1.6]], z, 0, 8, 'x', u), 'blackiron') for u in range(-84, 95, 23)]
    for u in (-70, 70): bx(u-5, u+5, 10, 20, -80, 14, 'oldwood', 1); b = bx(-5, 5, 0, 172, -5, 5, None); b.data.transform(Matrix.Translation((u, 74, 16)) @ Matrix.Rotation(.46, 4, 'X')); t(b, 'oldwood')
    bx(-76, 76, 8, 18, -82, -72, 'oldwood', 1); R = random.Random(8)
    for u in (-86, 86): t(ring([[-4, 3], [-4, 17], [4, 17], [4, 3]], 17, -10, 26, 'x', u), 'oldwood') if 0 else (lambda o: (o.data.transform(Matrix.Translation((u, 20, 17)) @ Matrix.Rotation(math.pi/2, 4, 'Z')), t(o, 'oldwood', 40)))(ring([[-4, 3], [-4, 17], [4, 17], [4, 3]], 0, 0, 26, 'x', 0))
    for k in range(5): u, z = R.uniform(-80, 80), R.uniform(60, 170); s = rod(0, 46, .7, 0, 0, 7); place(s, u, z, 16, 0, R.uniform(-.3, .2), -math.pi/2+R.uniform(-.3, .3)); t(s, 'wood')
    c = bx(-60, 30, 100, 176, 17.4, 18.6, 'canvasR', .4)
def hcolumn():
    # a pillar of the great hall, floor to vault
    ngon(62, 0, 16, 4, 'limest', 3, rot=math.pi/4); ngon(52, 16, 30, 8, 'limest', 3, rot=math.pi/8); t(ring([[30, 48], [36, 50], [42, 44], [46, 40]], 0, 0, 48, 'v'), 'limest', 40)
    for j in range(9): z0 = 46+j*48; o = ring([[z0+.6, 37.6], [z0+2, 39], [z0+46, 39], [z0+47.4, 37.6]], 0, 0, 48, 'v'); t(o, 'limest', 30)
    for k in range(4): a = k*math.pi/2; o = ring([[46, 9], [478, 9]], 0, 0, 16, 'v'); o.data.transform(Matrix.Translation((38*math.cos(a), 38*math.sin(a), 0))); t(o, 'limest', 60)
    t(ring([[478, 40], [484, 48], [490, 46], [506, 56], [516, 62]], 0, 0, 48, 'v'), 'limest', 40); ngon(84, 516, 530, 4, 'limest', 2, rot=math.pi/4)
def tomb():
    # a knight's tomb: panelled chest and a carved lid
    bx(-96, 96, 0, 12, -54, 54, 'limest', 2.4); b = bx(-84, 84, 12, 74, -42, 42); [cut(b, bx(-80+k*41, -44+k*41, 20, 66, s*42-3, s*42+3)) for k in range(4) for s in (-1, 1)]; bevel(b, 1.2); t(b, 'limest'); [ (lambda o: t(o, 'limest', 60))(ring([[s*38.6, 11], [s*41.4, 8]] if s > 0 else [[s*41.4, 8], [s*38.6, 11]], 43, 0, 24, 'x', -62+k*41)) for k in range(4) for s in (-1, 1)]
    bx(-92, 92, 74, 84, -50, 50, 'limest', 3)
    t(sweep([(-70, 90, 0, 6, 15, 2.2), (-40, 92, 0, 9, 14, 2.2), (0, 93, 0, 10, 17, 2.2), (34, 94, 0, 12, 24, 2.2), (46, 92, 0, 7, 12, 2.2), (52, 93, 0, 9, 9, 2), (66, 93, 0, 10, 10, 2), (72, 90, 0, 5, 7, 2)], 26, 4), 'limest', 60); s = plate([(-52, -3), (22, -3), (22, 3), (-52, 3)], 3); s.data.transform(Matrix.Translation((0, 0, 104)) @ Matrix.Rotation(math.pi/2, 4, 'X')); t(s, 'limest'); bx(18, 21, 100, 106, -11, 11, 'limest', .6)
def brazier():
    for k in range(3): a = k*2*math.pi/3; tube([(26*math.cos(a), 0, 26*math.sin(a)), (12*math.cos(a), 44, 12*math.sin(a)), (22*math.cos(a), 84, 22*math.sin(a))], 1.8, 'blackiron', 8)
    t(ring([[42, 12.6], [44, 14], [46, 12.6]], 0, 0, 24, 'v'), 'blackiron'); t(ring([[70, 8], [74, 20], [92, 27], [96, 28.6], [96, 26.6], [76, 17], [72, 6]], 0, 0, 30, 'v'), 'blackiron', 40)
    for k in range(10): a = k*math.pi/5; tube([(27*math.cos(a), 94, 27*math.sin(a)), (29*math.cos(a), 104, 29*math.sin(a))], 1.2, 'blackiron', 6)
    R = random.Random(5); [t(place(chunk(R, 13, 13, 9), R.uniform(-15, 15), R.uniform(88, 97), R.uniform(-15, 15), R.uniform(0, 3), R.uniform(0, 3)), 'ember', 30) for _ in range(26)]
JOBS.update(lantern=(lantern, 512, 2600, 50), pagoda=(pagoda, 512, 1400, 50), onggi=(onggi, 1024, 3600, 40), stall=(stall, 1024, 6400, 40), well=(well, 1024, 5600, 60), haycart=(haycart, 1024, 5200, 50), cannon=(cannon, 1024, 4200, 40), mantlet=(mantlet, 1024, 2600, 50), hcolumn=(hcolumn, 512, 1800, 60), tomb=(tomb, 1024, 2600, 50), brazier=(brazier, 512, 2200, 30))
# ---------- 1.30.0: fittings for the desert towns. Backs stand on x = 0 and they reach out towards +x ----------
MAT.update(sandst=('c3ad86', 'ab946e', .93, 0, 0, 'd8c6a2', .5, .7, .4, .3), cedar=('6e4a2f', '573a25', .82, 0, 0, '9a7350', .7, .6, .3, .25), shutG=('4f7468', '456659', .7, 0, 0, 'a89a7c', .9, .6, .3, .15), forged=('2f2c2a', '3a322c', .7, .4, .35, '6a6058', .5, .4, .3, .15), clothS=('d9cbb0', 'c9b996', .97, 0, 0, 'e4dac4', .1, .6, 1.4, .3), plate_=('c2beb2', 'aca89c', .5, .1, .4, '7a6e62', .6, .6, .3, .1))
def lat(u1, u2, v1, v2, x, gap=9, w=1.5):
    """a turned lattice screen: crossing slats with a bead at every crossing, clipped to the panel"""
    W, Hh = u2-u1, v2-v1
    for s in (1, -1):
        c = -Hh
        while c < W:
            a, b = max(0, c), min(W, c+Hh)
            if b-a > 3:
                y0, y1 = a-c, b-c; p, q = (a, y0), (b, y1)
                if s < 0: p, q = (W-p[0], p[1]), (W-q[0], q[1])
                L = math.hypot(q[0]-p[0], q[1]-p[1]); o = bx(-L/2, L/2, -w/2, w/2, -.6, .6, None); place(o, u1+(p[0]+q[0])/2, v1+(p[1]+q[1])/2, x+s*.5, 0, -math.atan2(q[1]-p[1], q[0]-p[0])); t(o, 'cedar')
            c += gap*1.41
def mashra():
    # a closed wooden bay with lattice screens, carried on carved brackets
    for u in (-70, 0, 70): p = plate([(0, 0), (56, 40), (56, 48), (0, 48)], 9, 0); p.data.transform(Matrix.Rotation(-math.pi/2, 4, 'Z')); move(p, u=u); bevel(p, 1.2); t(p, 'cedar')
    bx(-88, 88, 46, 55, 0, 66, 'cedar', 1.2); bx(-84, 84, 55, 92, 0, 60, 'cedar', .8); [bx(-78+k*40, -44+k*40, 60, 87, 59, 62, 'cedar', 1) for k in range(4)]
    for u in (-84, -28, 28, 84): bx(u-4, u+4, 92, 214, 53, 61, 'cedar', 1)
    for s in (-1, 1): bx(min(s*80, s*88), max(s*80, s*88), 92, 214, 0, 7, 'cedar', 1); bx(min(s*80, s*88), max(s*80, s*88), 55, 92, 0, 60, 'cedar', .6)
    for v in (92, 150, 208): bx(-88.4, 88.4, v-3, v+4, 54, 63, 'cedar', .8); [bx(min(s*81, s*89), max(s*81, s*89), v-3, v+4, 0, 60, 'cedar', .6) for s in (-1, 1)]
    bx(-80, 80, 92, 210, 44, 46, 'dark')
    for k in range(3): lat(-80+k*56, -32+k*56, 96, 147, 57); lat(-80+k*56, -32+k*56, 154, 205, 57)
    for s in (-1, 1):
        bx(min(s*74, s*76), max(s*74, s*76), 92, 210, 4, 46, 'dark')
        for v0 in (96, 154):
            n = len(T); lat(-27, 27, v0, v0+51, 0)
            for o, m, a in T[n:]: o.data.transform(Matrix.Translation((s*84, -30, 0)) @ Matrix.Rotation(math.pi/2, 4, 'Z'))
    bx(-92, 92, 212, 222, 0, 70, 'cedar', 1.4); r = plate([(0, 0), (78, 0), (78, 5), (0, 26)], 190, 0); r.data.transform(Matrix.Rotation(-math.pi/2, 4, 'Z')); move(r, v=222); t(r, 'cedar')
    for k in range(16): p = plate([(-5, 0), (5, 0), (5, -8), (0, -15), (-5, -8)], 1.6, 70); move(p, u=-86.5+k*11.5, v=216); t(p, 'cedar')
def adoor():
    # double doors, studded and banded, in a pointed stone arch; the boards run up to the arch itself
    def pt(r, h, s): return [(-r, 0), (r, 0), (r, s), ['q', r, s+(h-s)*.62, 0, h], ['q', -r, s+(h-s)*.62, -r, s]]
    o = plate(pt(88, 262, 168), 14, 7); cut(o, plate([(-62, -5), (62, -5), (62, 160), ['q', 62, 212, 0, 232], ['q', -62, 212, -62, 160]], 60, 7)); bevel(o, 1.4); t(o, 'sandst')
    for s in (-1, 1): bx(min(s*60, s*92), max(s*60, s*92), 0, 26, 0, 18, 'sandst', 1.6); bx(min(s*60, s*92), max(s*60, s*92), 152, 162, 0, 17, 'sandst', 1.4)
    bx(-66, 66, 0, 4, 0, 30, 'sandst', 1.4)
    d = plate([(-62, 3), (62, 3), (62, 160), ['q', 62, 212, 0, 232], ['q', -62, 212, -62, 160]], 3, 2); t(d, 'cedar')
    def top(x):   # the arch above x
        x = min(abs(x), 61.9); T0 = 1-math.sqrt(max(0, 1-(62-x)/62)) if x < 62 else 0; k = math.sqrt(max(0, 1-x/62)); return (1-k)**2*160+2*(1-k)*k*212+k*k*232
    R = random.Random(5)
    for s in (-1, 1):
        W = [11.5, 9.6, 12.4, 10.2, 13.6]; a = 1.6
        for k, w in enumerate(W):
            b = a+w; n = 5; P = [(s*a, 4.2), (s*(b-.35), 4.2)] + [(s*(b-.35-(b-.35-a)*i/n), top(b-.35-(b-.35-a)*i/n)-.8) for i in range(n+1)]
            if s < 0: P = P[::-1]
            z = 2.1+R.uniform(-.25, .35); p = plate(P, z, 3+z/2); bevel(p, .22, 1); t(p, 'cedar', 25); a = b
        for v in (24, 92, 158): bx(min(s*2.4, s*59), max(s*2.4, s*59), v-3.2, v+3.2, 5.2, 6.1, 'forged', .25); bolts([(s*(7+j*9.4), v) for j in range(6)], 1.5, 'forged', 1.1, x=6.1)
        t(ring([[-1.2, 7], [0, 8], [1.2, 7], [0, 6], [-1.2, 7]], 104, 8, 20, 'x', s*11), 'forged', 50); bx(min(s*7, s*15), max(s*7, s*15), 108, 118, 5.2, 6.4, 'forged', .4)
    bx(-1.7, 1.7, 4, 228, 4, 6.8, 'cedar', .4)
def wframe(w=50, h=130, mat='cedar'):
    for s in (-1, 1): bx(min(s*(w-5), s*(w+3)), max(s*(w-5), s*(w+3)), -2, h+3, 0, 9, mat, .8)
    bx(-w+5, w-5, h-5, h+3, 0, 8.6, mat, .8); bx(-w+5, w-5, -2, 5, 0, 8.6, mat, .8); bx(-3, 3, 5, h-5, 1.5, 7, mat, .7); [bx(-w+5, w-5, v-1.6, v+1.6, 2.4, 6, mat, .5) for v in (h*.36, h*.68)]
    o = bx(-w-15, w+15, -10, -2, 0, 20, None); bevel(o, 1.4); t(o, 'sandst'); o = bx(-w-14, w+14, h+3, h+16, 0, 12, None); bevel(o, 1.4); t(o, 'sandst')
def louvwin():
    # a window with its shutters folded back against the wall; one has lost some slats
    wframe(); R = random.Random(4)
    for s in (-1, 1):
        a, b = sorted((s*54, s*104)); bx(a, a+6, 0, 130, 1, 5.5, 'shutG', .5); bx(b-6, b, 0, 130, 1, 5.5, 'shutG', .5); [bx(a+6, b-6, v, v+7, 1, 5.5, 'shutG', .5) for v in (0, 61, 123)]
        for k in range(17):
            v = 11+k*6.6
            if 58 < v < 68 or s > 0 and k in (12, 13): continue
            q = bx(a+6, b-6, -3.4, 3.4, -.5, .5, None); place(q, 0, v, 3.2, .75+R.uniform(-.06, .06), 0 if s < 0 or k != 3 else .09); t(q, 'shutG')
        for v in (18, 112): bx(min(s*48, s*62), max(s*48, s*62), v-1.6, v+1.6, 5.4, 6.6, 'forged', .2)
def grilwin():
    # a barred window: the ironwork swells out at the bottom, the way it leaves room for flower pots
    wframe(); pf = lambda v: 10+(14*math.sin(min(1, max(0, (62-v)/62))*math.pi*.62) if v < 62 else 0)
    for k in range(9): u = -48+k*12; tube([(u, v, pf(v)) for v in (-4, 6, 16, 28, 40, 52, 62, 90, 132)], .85, 'forged', 7)
    for v in (0, 30, 62, 98, 130): x = pf(v); bx(-52, 52, v-1.1, v+1.1, x-.6, x+.9, 'forged', .2); [bx(min(s*50, s*52), max(s*50, s*52), v-1.1, v+1.1, 0, x, 'forged', .2) for s in (-1, 1)]
    for k in range(4): t(ring([[-.6, 5], [0, 5.9], [.6, 5], [0, 4.2], [-.6, 5]], 80, 10, 18, 'x', -36+k*24), 'forged', 50)
def balc():
    # a two metre balcony: worn slab on brackets, wrought iron rail
    o = bx(-98, 98, -12, 0, 0, 84, None); bevel(o, 1.6); t(o, 'conc'); bx(-100, 100, -5, -1, 80, 87, 'conc', 1)
    for u in (-76, 76): p = plate([(0, 0), (52, 30), (52, 38), (0, 38)], 14, 0); p.data.transform(Matrix.Rotation(-math.pi/2, 4, 'Z')); move(p, u=u, v=-50); bevel(p, 1.4); t(p, 'conc')
    bx(-97, 97, 93, 96.5, 78, 82.5, 'forged', .8); bx(-97, 97, 8, 10, 79, 81.4, 'forged', .3)
    for s in (-1, 1): bx(min(s*93, s*97), max(s*93, s*97), 0, 98, 78.5, 82, 'forged', .5); bx(min(s*93.5, s*96.5), max(s*93.5, s*96.5), 93, 96.5, 0, 80, 'forged', .6); bx(min(s*94, s*96), max(s*94, s*96), 8, 10, 0, 80, 'forged', .3); [tube([(s*95, 9, 10+k*11.6), (s*95, 94, 10+k*11.6)], .7, 'forged', 6) for k in range(6)]
    for k in range(17): u = -85+k*10.6; tube([(u, 9, 80), (u, 30, 80+6*(k % 2)), (u, 52, 80+7*(k % 2)), (u, 74, 80), (u, 94, 80)], .75, 'forged', 6)
def dish():
    p = [[-9+18*((r/42)**2)*.9, r] for r in (0, 8, 16, 24, 32, 38, 42)]; o = ring(p+[[q[0]+1, q[1]] for q in p[::-1]], 0, 0, 36, 'x'); place(o, 0, 62, 26, -.5); t(o, 'plate_', 50)
    tube([(0, 30, 28), (0, 34, 52), (0, 66, 66)], 1.1, 'forged', 8); o = rod(-6, 5, 3.4, 0, 0, 14, 'x'); place(o, 0, 67, 64, -.5); t(o, 'plate_', 40); tube([(0, 0, 0), (0, 40, 2), (0, 58, 16)], 1.9, 'forged', 10); bx(-7, 7, 4, 22, 0, 2, 'forged', .4)
def cawn():
    # a patched cloth awning sagging on an iron frame
    n, m = 18, 10; V, F = [], []
    for k in (0, 1):
        for j in range(m+1):
            for i in range(n+1): a, b = i/n, j/m; sag = 7*math.sin(math.pi*((a*2) % 1))*math.sin(math.pi*b)+3*math.sin(a*19)*b*(1-b); V.append((-95+190*a, -(110*b), 46*(1-b)-sag-(.7 if k else 0)))
    N = (n+1)*(m+1); q = lambda i, j: j*(n+1)+i
    for j in range(m):
        for i in range(n): F += [[q(i, j), q(i+1, j), q(i+1, j+1), q(i, j+1)], [N+q(i, j+1), N+q(i+1, j+1), N+q(i+1, j), N+q(i, j)]]
    o = mesh(V, F); t(o, 'clothS', 80); V, F = [], []
    for i in range(n*2+1): a = i/n/2; V += [(-95+190*a, -110-1.5*math.sin(a*40), 0), (-95+190*a, -111-3*math.sin(a*40), -18-3*abs(math.sin(a*math.pi*9)))]
    for i in range(n*2): F.append([2*i, 2*i+2, 2*i+3, 2*i+1])
    f = mesh(V, F); mod(f, 'SOLIDIFY', thickness=.6); t(f, 'clothS', 80)
    for u in (-93, 0, 93): tube([(u, 45, 0), (u, -1, 110)], 1.2, 'forged', 8); tube([(u, -20, 0), (u, 12, 80)], 1, 'forged', 7)
    tube([(-96, -1, 110), (96, -1, 110)], 1.3, 'forged', 8)
JOBS.update(mashra=(mashra, 1024, 3600, 40), adoor=(adoor, 2048, 4500, 30), louvwin=(louvwin, 1024, 1500, 40), grilwin=(grilwin, 512, 1500, 40), balc=(balc, 512, 1900, 50), dish=(dish, 512, 900, 40), cawn=(cawn, 512, 2200, 60))
# ---------- the training house (1.31.0) ----------
MAT.update(plyD=('b08d5e', '9a784c', .82, 0, 0, 'cfae7c', .5, .55, .35, .08), stud=('b9965f', 'a5834e', .88, 0, 0, 'd0b07c', .4, .5, .3, .12), papT=('cdbf9c', 'c2b38e', .92, 0, 0, 'd8ccb0', .1, .35, .5, .02), papB=('1b1c1d', '232425', .9, 0, 0, '3a3a38', .3, .3, .5, .02), sofaG=('4f4a3c', '433f34', .95, 0, 0, '6d6650', .35, .7, 1.4, .3), plateW=('d2d0c8', 'c6c4bb', .5, .2, .2, '83868a', .9, .4, .3, .05), orangeP=('b4511c', 'a04615', .6, .1, .2, '7d7a74', .8, .4, .3, .05))
def khdoor():
    # one leaf of a breaching door, hinge edge at u=0: ply on a batten frame, kicked and patched
    bx(0, 94, 2, 214, -1.1, 1.1, 'plyD', .25)
    for s in S2:
        for u1, u2, v1, v2 in ((0, 9, 2, 214), (85, 94, 2, 214), (9, 85, 2, 13), (9, 85, 203, 214), (9, 85, 100, 111)): bx(u1, u2, v1, v2, min(s*1.1, s*3.4), max(s*1.1, s*3.4), 'stud', .35)
        q = bx(-59, 59, -4.5, 4.5, min(s*1.1, s*3.2), max(s*1.1, s*3.2)); bevel(q, .3); q.data.transform(Matrix.Translation((47, 0, 56)) @ Matrix.Rotation(-math.atan2(86, 76)*s, 4, 'Y')); t(q, 'stud')
        bx(14, 80, 14, 34, min(s*1.1, s*1.5), max(s*1.1, s*1.5), 'steel', .1); bx(78, 92, 92, 120, min(s*3.4, s*3.8), max(s*3.4, s*3.8), 'steel', .15)
        tube([(85, 98, s*3.6), (85, 99, s*7.4), (85, 113, s*7.4), (85, 114, s*3.6)], .9, 'dark', 9); bolts([(80, 94), (90, 94), (80, 118), (90, 118), (17, 17), (77, 17), (17, 31), (77, 31)], .6, 'dark', .5, x=s*3.9 if s > 0 else -4.4)
    for v in (26, 108, 190): bx(-1.5, 16, v-3.2, v+3.2, -3.9, 3.9, 'dark', .3); t(rod(v-5, v+5, 1.4, 0, 0, 12, 'v', -1), 'steel')
def khframe():
    # the opening a pair of leaves hangs in: 2 m wide, posts, header and a sill strip
    for s in S2: bx(s*96-4 if s > 0 else -100, 100 if s > 0 else -92, 0, 290, -6, 6, 'stud', .5)
    bx(-96, 96, 217, 226, -6, 6, 'stud', .5); bx(-96, 96, 281, 290, -6, 6, 'stud', .5)
    for x in S2: bx(-95, 95, 220, 288, min(x*4, x*5.8), max(x*4, x*5.8), 'plyD', .2)
    bx(-96, 96, 0, 1.2, -7, 7, 'steel', .3)
def target():
    # a paper silhouette stapled to battens in a timber stand
    for s in S2: bx(s*17-1.9, s*17+1.9, 4, 168, -1, 1, 'stud', .3); bx(s*17-2.2, s*17+2.2, 0, 4.4, -26, 26, 'stud', .4); q = bx(-1.6, 1.6, -19, 19, -.9, .9); bevel(q, .3); t(place(q, s*17, 15, 11, .75), 'stud'); q = bx(-1.6, 1.6, -19, 19, -.9, .9); bevel(q, .3); t(place(q, s*17, 15, -11, -.75), 'stud')
    bx(-26, 26, 2.2, 6, -1.9, 1.9, 'stud', .3); bx(-23, 23, 70, 166, 1, 1.5, 'papT')
    P = [(-20, 72), (20, 72), (20, 112), ['q', 20, 128, 8, 131], (6, 134), ['q', 13, 140, 11, 150], ['q', 9, 161, 0, 161], ['q', -9, 161, -11, 150], ['q', -13, 140, -6, 134], (-8, 131), ['q', -20, 128, -20, 112]]
    t(plate(P, .16, 1.62), 'papB')
    for r in (14, 9, 4): t(ring([[1.7, r], [1.86, r], [1.86, r-.7], [1.7, r-.7], [1.7, r]], 104, 0, 34, 'x'), 'papT', 30)
    t(ring([[1.7, 4.6], [1.86, 4.6], [1.86, 4.1], [1.7, 4.1], [1.7, 4.6]], 148, 0, 24, 'x'), 'papT', 30)
def popper():
    # a steel plate rack: five plates on a beam
    for s in S2: bx(s*78-3, s*78+3, 0, 96, -3, 3, 'dark', .5); bx(s*78-4, s*78+4, 0, 3, -28, 28, 'dark', .5); tube([(s*78, 58, -2), (s*78, 3, -24)], 1.6, 'dark', 8)
    bx(-82, 82, 92, 98, -4, 4, 'orangeP', .6); bx(-82, 82, 98, 99, 3, 16, 'orangeP', .2)
    for k in range(5): u = -62+k*31; t(ring([[-.6, 10], [-.4, 10.2], [.4, 10.2], [.6, 10]], 116, -1, 30, 'x', u), 'plateW' if k % 2 else 'orangeP', 30); bx(u-3, u+3, 97, 108, -1.5, -.4, 'steel', .2); t(rod(u-5, u+5, 1.3, 99.6, -1, 10), 'steel')
def barric():
    # a barricade to shoot from: ply with ports at three heights, on a braced frame
    o = bx(-98, 98, 4, 190, -1, 1); cut(o, plate([(-70, 58), (-34, 58), (-34, 84), (-70, 84)], 12), plate([(30, 100), (66, 100), (66, 136), (30, 136)], 12), plate([(-76, 128), (-22, 144), (-22, 164), (-76, 148)], 12), plate([(34, 22), (74, 22), (74, 44), (34, 44)], 12)); t(o, 'plyD', 20)
    for s in S2: bx(s*93-4.5, s*93+4.5, 4, 190, 1, 9.5, 'stud', .4)
    for v1, v2 in ((4, 13), (181, 190), (88, 97)): bx(-88, 88, v1, v2, 1, 5, 'stud', .4)
    bx(-4.5, 4.5, 13, 88, 1, 9, 'stud', .4); bx(-4.5, 4.5, 97, 181, 1, 9, 'stud', .4)
    for s in (-88, 0, 88): bx(s-4.5, s+4.5, 0, 4.4, -58, 58, 'stud', .4); q = bx(-4, 4, -44, 44, -1.9, 1.9); bevel(q, .4); t(place(q, s, 40, 31, .74), 'stud')
    for u in range(-90, 91, 30): bolts([(u, 9), (u, 186)], .8, 'dark', .3, x=-1.4)
    for u, v in ((-60, 20), (10, 60), (70, 160)): bx(u-10, u+10, v-6, v+6, -1.5, -1, 'papT')
def tyrewall():
    # tyres stacked and sand filled, two by two, four high
    R = random.Random(9)
    for i in S2:
        for k in S2:
            for z in range(4):
                u, x = i*46+R.uniform(-2, 2), k*46+R.uniform(-2, 2); r = R.uniform(43, 46); h = 23; v = z*h+h/2+.5
                prof = [[-h/2+2, 26], [-h/2, 33], [-h/2+1.5, r-5], [-h/2+5, r-.8], [-3, r], [3, r], [h/2-5, r-.8], [h/2-1.5, r-5], [h/2, 33], [h/2-2, 26], [0, 24], [-h/2+2, 26]]
                o = ring(prof, 0, 0, 34, 'v'); o.data.transform(Matrix.Translation((u, -x, v)) @ Matrix.Rotation(R.uniform(0, 6), 4, 'Z')); t(o, 'rubber', 40)
                for a in range(17): q = bx(-1.5, 1.5, -7.5, 7.5, -.6, 1.1); q.data.transform(Matrix.Translation((u, -x, v)) @ Matrix.Rotation(a*math.pi*2/17, 4, 'Z') @ Matrix.Translation((0, -r, 0)) @ Matrix.Rotation(.35 if a % 2 else -.35, 4, 'Y')); t(q, 'rubber')
            t(ring([[0, 25], [84, 25], [87, 14], [88, 1]], 0, k*46, 20, 'v', i*46), 'gravel', 60)
def khsofa():
    bx(-96, 96, 10, 34, -40, 40, 'sofaG', 4, 3); bx(-96, 96, 30, 90, 18, 42, 'sofaG', 7, 3)
    for s in S2: bx(s*88-10, s*88+10, 12, 64, -42, 40, 'sofaG', 6, 3); bx(min(s*2, s*76), max(s*2, s*76), 33, 50, -40, 20, 'sofaG', 5, 3); q = bx(-35, 35, -20, 20, -7, 7); bevel(q, 6, 3); t(place(q, s*39, 68, 12, -.22), 'sofaG'); [bx(s*84-3, s*84+3, 0, 11, x-3, x+3, 'dark', .5) for x in (-34, 34)]
    q = bx(-22, 22, -14, 14, -4, 4); bevel(q, 3, 3); t(place(q, -58, 58, -6, -.9, .2, .3), 'canvasR')
def khtable():
    # a heavy table thrown on its side for cover, with an ammo box and a lamp cord round it
    bx(-94, 94, 2, 92, -3, 3, 'oak', .8); bx(-84, 84, 12, 82, 3, 11, 'stud', .5)
    for s in S2:
        for v in (14, 80): bx(s*78-4, s*78+4, v-4, v+4, 3, 74, 'stud', .8)
        bx(s*78-2, s*78+2, 18, 76, 40, 44, 'stud', .4)
    bx(-30, 22, 0, 24, 18, 44, 'green', 1); bx(-31, 23, 20, 26, 17, 45, 'green', .8); tube([(-10, 27, 30), (-10, 31, 26), (4, 31, 26), (4, 27, 30)], .7, 'dark', 7)
JOBS.update(khdoor=(khdoor, 1024, 1500, 40), khframe=(khframe, 512, 500, 60), target=(target, 1024, 1900, 40), popper=(popper, 512, 2200, 40), barric=(barric, 1024, 1800, 60), tyrewall=(tyrewall, 1024, 5200, 60), khsofa=(khsofa, 1024, 2200, 50), khtable=(khtable, 1024, 1500, 50))
for n in sys.argv[1:]:
    clear(); f, px, tr, sz = JOBS[n]
    try: f(); finish(n, px, tr, sz)
    except Exception as e: import traceback; print('FAIL', n); traceback.print_exc()
