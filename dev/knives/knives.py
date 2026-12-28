# Knife workshop. Millimetres: u along the knife (tip positive), v towards the spine (edge negative), x the thickness.
# The outlines and the outside size of every handle match the old drawn knives, because the hands and animations are fitted to them.
import sys; from gunlib import *
import gunlib
GRIND = 8.5   # degrees: the shoulder where the grind begins stays a crisp line
smooth = lambda t: (lambda q: q*q*(3-2*q))(min(1, max(0, t)))
def outline(pts, n=24): P = np.array(curve(pts, n)); return lambda u: float(np.interp(u, P[:, 0], P[:, 1]))
def blade(us, spine, edge, T, grind=.62, plunge=None, sw=None, mp=None, fl='skin', bev=2.0, hollow=1.55, taper=12, mat='satin'):
    """a ground blade: flat, then a hollow grind down to a shoulder, then the sharpened bevel. sw(u) = height of the swedge on the spine"""
    mp = mp or (lambda u, v, x: (u, -x, v)); B, E = [], []; tip = us[-1]
    for u in us:
        vs, ve = spine(u), edge(u); H = max(.25, vs-ve); ve = vs-H; k = smooth((u-plunge[0])/(plunge[1]-plunge[0])) if plunge else 1
        t = T/2*min(1, .1+.9*(max(0, tip-u)/taper)**.6)*min(1, .25+H/7); tb = t*(.93*(1-k)+.2*k); vb = ve+min(bev, H*.28)*(.35+.65*k); vg = vb+(H-(vb-ve))*max(.02, grind*k+.02*(1-k)); hs = min(sw(u) if sw else .7, (vs-vg)*.9); tt = t*(.22 if sw and sw(u) > 1 else .8)
        if sw: tt = t*(.8-.58*smooth(sw(u)/4))
        R = [(vb, tb)]+[(vb+(vg-vb)*q, tb+(t-tb)*q**hollow) for q in (.25, .5, .75)]+[(vg, t), (vs-hs, t), (vs, tt)]
        B.append([mp(u, v, x) for v, x in R]+[mp(u, v, -x) for v, x in reversed(R)]); e = t*.8*(1-k)+.03; E.append([mp(u, vb, tb), mp(u, ve, e), mp(u, ve, -e), mp(u, vb, -tb)])
    def loft(S):
        n = len(S[0]); V = [p for s in S for p in s]; F = [[i*n+k, i*n+(k+1) % n, (i+1)*n+(k+1) % n, (i+1)*n+k] for i in range(len(S)-1) for k in range(n)]; return mesh(V, F+[list(range(n)), list(range((len(S)-1)*n, len(S)*n))])
    return loft(B), loft(E)
def crossplate(pts, u0, u1, n=12):
    """outline in the (x, v) plane, run along u"""
    P = curve(pts, n); N = len(P); return mesh([(u0, -x, v) for x, v in P]+[(u1, -x, v) for x, v in P], [list(range(N)), list(range(2*N-1, N-1, -1))]+[[i, (i+1) % N, N+(i+1) % N, N+i] for i in range(N)])
def scale(o, su=1, sx=1, sv=1): o.data.transform(Matrix.Diagonal((su, sx, sv, 1))); return o
def torx(u, v, s, r, x, mat='steel', fl='', h=1.2):
    o = ring([[0, r], [h-.45, r], [h, r-.45]], v, x, 28, 'x', u) if s > 0 else ring([[-h, r-.45], [-h+.45, r], [0, r]], v, x, 28, 'x', u)
    P = [(u+r*(.52 if k % 2 else .36)*math.cos(k*math.pi/6), v+r*(.52 if k % 2 else .36)*math.sin(k*math.pi/6)) for k in range(12)]; cut(o, plate(P, 2.0, x+s*h)); return tag(o, mat, fl)
def grooves(o, u0, u1, pitch, ang, w, depth, half, v=0, L=60):
    """milled slanting grooves on both faces of a scale"""
    T = []
    for s in (-1, 1):
        for u in np.arange(u0, u1, pitch):
            g = box(u-w/2, u+w/2, -L/2, L/2, depth*2, s*half); T.append(move(g, v=v, rot=(ang, 0, 0), at=(u, v, 0)))
    return cut(o, *T)
def m9():
    sp = outline([[132, 14], [252, 14], ['q', 282, 10, 305, -1]]); ed = outline([[132, -17], [140, -17], ['q', 146, -19, 160, -19], [214, -21], ['q', 268, -22, 305, -1]])
    us = list(np.linspace(133, 160, 14))+list(np.linspace(163, 250, 30))+list(np.linspace(252, 304.4, 34)); swd = lambda u: 6.5*smooth((u-246)/14)
    b, e = blade(us, sp, ed, 6.4, .5, (158, 170), swd, bev=2.4)
    T = [plate([[u, 15.5], [u+1.4, 9.8], [u+6.4, 15.5]], 9) for u in np.arange(176, 240, 8)]; cut(b, *T)
    cut(b, slot(236, 254, -2.6, 8.4, 12)); fu = [slot(156, 228, 1.6, 5.2, 2.2, s*3.4) for s in (-1, 1)]; cut(b, *fu); engrave(b, 'BS M9', 147.5, 6.5, 3.6, 1, 3.2, .3); engrave(b, 'BLOCK STRIKE', 205, 8.4, 2.6, -1, 3.2, .3); tag(b, 'satin', 'skin', GRIND); tag(e, 'edge', 'x', 24)
    g = crossplate([[-14, -24], ['q', -14, -27, -11, -27], [11, -27], ['q', 14, -27, 14, -24], [14, 20], ['q', 13, 30, 9, 33], [-9, 33], ['q', -13, 30, -14, 20]], 127.6, 138.4)
    r = ring([[127.6, 17], [138.4, 17]], 37, 0, 48); add(g, r); cut(g, rod(120, 146, 10.5, 37, 0, 40)); bevel(g, 1.3, 3, 40); tag(g, 'worn')
    tag(bevel(crossplate([[-9.5, -19], [9.5, -19], [9.5, 17], [-9.5, 17]], 138, 140.4), .6, 2), 'steel')
    prof = [[-1, 12.5], [3, 14]]
    for u in np.arange(8, 116, 5.4): prof += [[u, 15.3], [u+.7, 15.75], [u+3.2, 15.75], [u+3.9, 15.3], [u+4.3, 14.2], [u+5.0, 14.2]]
    prof += [[118, 15.2], [121, 15.2], [124, 14], [127.8, 14]]
    h = scale(ring(prof, seg=72), 1, .95, 1.08); T = []
    for a in np.linspace(0, 2*math.pi, 25)[:-1]: # the ribs are cut across into small blocks where the palm sits
        c = box(10, 112, -.5, .5, 3.2, 15.9); c.data.transform(Matrix.Rotation(a, 4, 'X')); T.append(scale(c, 1, .95, 1.08))
    cut(h, *T); tag(h, 'rubber', '', 30)
    p = scale(ring([[-16.4, 12], [-15.4, 13.6], [-13, 15.4], [-11, 16.5], [-3.2, 16.5], [-2, 15.6], [-1, 15.6]], seg=64), 1, .95, 1.08); cut(p, box(-17.5, -14.6, -30, 30, 3.4)); bevel(p, .5, 2); tag(p, 'worn')
    both(lambda s: tag(bevel(box(-12, -4, -5.5, 5.5, 5, s*15.2), 1.1, 3), 'steel')); tag(ring([[-19.6, 4.2], [-19, 5], [-16, 5]], 0, 0, 30, 'v', -8), 'steel'); PARTS[-1][0].data.transform(Matrix.Translation((0, 0, 36)))
    tag(ring([[-17.4, 5.4], [-17, 6], [-15, 6]], 0, 0, 6), 'dsteel')
def bowie():
    sp = outline([[128, 17], [140, 18], [300, 18], ['q', 345, 16, 395, 2]]); ed = outline([[128, -17], [140, -18], ['q', 146, -26, 160, -28], [240, -30], ['q', 300, -30, 345, -14], ['q', 372, -6, 395, 2]])
    us = list(np.linspace(129, 172, 22))+list(np.linspace(176, 296, 34))+list(np.linspace(300, 394.2, 44)); b, e = blade(us, sp, ed, 6.6, .56, (164, 180), lambda u: 9*smooth((u-292)/20), bev=2.6, taper=20)
    cut(b, *[slot(152, 292, 9.4, 6.4, 2.6, s*3.6) for s in (-1, 1)]); cut(b, rod(-9, 9, 3.4, -28.6, 0, 24, 'x', 158, .1)); engrave(b, 'BLOCK STRIKE', 150, -6, 3.4, 1, 3.3, .35, 90); engrave(b, 'BLOCK STRIKE', 150, -6, 3.4, -1, 3.3, .35, 90); tag(b, 'satin', 'skin', GRIND); tag(e, 'edge', 'x', 24)
    g = crossplate([[-6, -42], ['q', 2, -50, 8, -44], [6.6, -20], [7.4, 0], [6.6, 22], ['q', 8, 40, -2, 46], ['q', -8, 44, -4, 38], [-6.6, 22], [-7.4, 0], [-6.6, -20], ['q', -10, -36, -6, -42]], 126.4, 135.6); bevel(g, 1.8, 4, 35); tag(g, 'brass')
    both(lambda s: tag(scale(ring([[-6, 1], [-5, 4.4], [-2, 5.6], [2, 5.6], [5, 4.4], [6, 1]], 0, 0, 28), 1, 1, 1), 'brass') and PARTS[-1][0].data.transform(Matrix.Translation((131, s*(4 if s < 0 else -4)*0, 44 if s > 0 else -43))))
    tag(scale(ring([[122.6, 16], [123, 16.8], [126.2, 16.8], [126.4, 16]], seg=56), 1, .82, 1.12), 'brass')
    n = 24; w = (122.4-1.6)/n
    for k in range(n): # stacked leather washers, waisted in the middle, with thin brass and black spacers
        c = 1.6+(k+.5)*w; r = 16.1-abs((c-66)/62)**2*1.6 + .55*math.cos((c-66)/62*math.pi*2)*.6; thin = k in (3, 4, 19, 20); q = w/2-.06
        tag(scale(ring([[c-q, r-.75], [c-q+.55, r-.08], [c, r+.05], [c+q-.55, r-.08], [c+q, r-.75]], seg=48), 1, .82, 1.12), 'brass' if k in (3, 20) else 'rubber' if thin else 'leather' if k % 2 else 'leatherb', '', 50)
    p = scale(ring([[-22, 7], [-21.4, 9], [-16, 16.4], [-10, 18.6], [-4, 18.6], [-1, 16.6], [1.6, 16]], seg=56), 1, .85, 1.1); tag(p, 'brass'); tag(ring([[-24.6, 3.6], [-23.8, 5], [-21.4, 5]], seg=6), 'brass')
def flip():
    H = [[14, -11], ['q', 16, 0, 14, 11], [-20, 13], [-112, 12], ['q', -128, 11, -128, 0], ['q', -128, -11, -114, -12], [-40, -12], ['q', -30, -6, -20, -12], ['q', -6, -14, 14, -11]]
    for s in (-1, 1):
        o = plate(H, 3.2, s*3.4); bevel(o, 1.15, 3, 40); grooves(o, -108, -34, 5.2, 28, 1.5, .55, 5.0*1, 0, 70) if False else None
        T = [move(box(u-.75, u+.75, -40, 40, 1.3, s*5.0), rot=(28, 0, 0), at=(u, 0, 0)) for u in np.arange(-106, -30, 5.2)]; cut(o, *T); cut(o, rod(-9, 9, 5.6, 0, 0, 36, 'x', 0, .1), rod(-9, 9, 2.6, 5, 0, 24, 'x', -119, .1)); tag(o, 'g10', '', 32)
        l = plate(H, 1.0, s*1.75); cut(l, *[box(u, u+.9, 11.2, 15, 4, s*1.75) for u in np.arange(-20, -2, 2)]); cut(l, rod(-9, 9, 2.6, 5, 0, 24, 'x', -119, .1)); tag(bevel(l, .2, 1), 'stainless')
        tag(ring([[0, 6.4], [.7, 6.4], [1.1, 5.9]], 0, 5.0, 40, 'x', 0) if s > 0 else ring([[-1.1, 5.9], [-.7, 6.4], [0, 6.4]], 0, -5.0, 40, 'x', 0), 'dsteel'); torx(0, 0, s, 4.4, s*5.4, 'steel', '', 1.3)
        for u, v in ((-60, 7.6), (-26, -8.6) if s < 0 else (-60, -8), (-110, -7)): torx(u, v, s, 2.3, s*4.8, 'steel', '', .8)
    b = plate([[-70, 8], [-124, 8], ['q', -126, 11.6, -119, 11.6], [-70, 11.8]], 2.6); cut(b, *[box(u, u+1, 11, 14, 5) for u in np.arange(-116, -76, 2.4)]); tag(bevel(b, .35, 2), 'dsteel')
    c = sweep([(-116, 2, 0, 3.4, .55, 4), (-108, 2, 0, 3.6, .55, 4), (-70, 2, 0, 3.4, .55, 4), (-42, 2, 0, 3.2, .55, 4), (-36, 2, 0, 3.0, .55, 4), (-31, 2, 0, 2.6, .5, 4)], 24, 5); a = co_(c); q = a[:, 0]; a[:, 1] -= 6.6+np.where(q > -44, np.clip((q+44)/8, 0, 1)**2*1.5-np.clip(-(q+44)/22, 0, 1)*0, 0)-np.where(q > -40, np.clip((-36-q)/-4, 0, 1)*1.1, 0)-.9*np.exp(-((q+40)/3.2)**2); a[:, 1] = np.where(q < -108, a[:, 1]+.6, a[:, 1]); setco_(c, a); tag(c, 'steel')
    for u in (-113, -107): torx(u, 2, 1, 1.5, 6.9, 'dsteel', '', .5)
    sp = outline([[-9, 9], [0, 12], [40, 12], ['q', 74, 12, 100, 1]]); ed = outline([[-9, -9], [12, -12], [30, -12], ['q', 70, -13, 100, 1]])
    us = list(np.linspace(8, 34, 16))+list(np.linspace(36, 99.4, 44)); bl, e = blade(us, sp, ed, 3.6, .68, (24, 34), lambda u: 4.4*smooth((u-52)/12), bev=1.7, taper=12)
    tang = plate([[-9, -8], ['q', -12, -14, -6, -18], [2, -25], ['q', 8, -27, 10, -20], [12, -11.9], [12, 11.9], [10, 12], ['q', -12, 13, -12, 0], ['q', -12, -5, -9, -8]], 2.9); bevel(tang, .25, 2); add(bl, tang); cut(bl, rod(-9, 9, 4, 0, 0, 36, 'x', 0, .1)); cut(bl, slot(19, 40, 6.2, 5.2, 9)); engrave(bl, '154CM', 21, -2.5, 2.8, 1, 1.8, .25, 90); cut(bl, *[box(u, u+.9, 11.1, 15, 9) for u in np.arange(12, 32, 1.9)]); cut(bl, *[move(box(-.5, .5, -1.1, 1.1, 9), u=u, v=v, rot=(38, 0, 0), at=(u, v, 0)) for u, v in ((-3.4, -20.4), (-1.4, -22.1), (.6, -23.8))]) ; tag(bl, 'satin', 'skin blade', GRIND); tag(e, 'edge', 'blade', 24)
def co_(o): a = np.empty(len(o.data.vertices)*3); o.data.vertices.foreach_get('co', a); return a.reshape(-1, 3)
def setco_(o, a): o.data.vertices.foreach_set('co', a.ravel()); o.data.update()
def stiletto():
    H = lambda a, b: [[a, -9.2], [a, 9.2], [b, 9.2+(.3 if b < -20 else 0)], [b, -9.2-(.3 if b < -20 else 0)]]
    for s in (-1, 1):
        o = plate([[-14, -9.3], [-14, 9.3], [-76, 10.1], [-138, 9.6], [-138, -9.6], [-76, -10.1]], 3.2, s*3.0); bevel(o, 2.0, 5, 40); tag(o, 'horn', '', 60)
        b = plate([[-14.2, -9.8], ['q', -2, -10.4, 9, -9.2], ['q', 13.5, 0, 9, 9.2], ['q', -2, 10.4, -14.2, 9.8]], 3.6, s*3.1); bevel(b, 1.3, 4, 40); cut(b, *[box(u, u+.7, -14, 14, .7, s*4.95) for u in (-12.4, -10.6)]); tag(b, 'stainless', '', 40)
        b = plate([[-138, -10], [-152, -9.6], ['q', -161, -8, -161, 0], ['q', -161, 8, -152, 9.6], [-138, 10]], 3.6, s*3.1); bevel(b, 1.5, 4, 40); cut(b, *[box(u, u+.7, -14, 14, .7, s*4.95) for u in (-141.4, -143.2)]); tag(b, 'stainless', '', 40)
        tag(plate([[8, -8], [8, 8], [-156, 8.2], [-156, -8.2]], .8, s*1.9), 'stainless')
        for u in (-24, -128): tag(ring([[0, 1.5], [.35, 1.5], [.6, 1]], 0, s*4.5, 20, 'x', u) if s > 0 else ring([[-.6, 1], [-.35, 1.5], [0, 1.5]], 0, -4.5, 20, 'x', u), 'brass')
        tag(ring([[0, 3.4], [.3, 3.4], [.8, 2.6]], 0, s*4.85, 28, 'x', 0) if s > 0 else ring([[-.8, 2.6], [-.3, 3.4], [0, 3.4]], 0, -4.85, 28, 'x', 0), 'bright')
    tag(ring([[0, 3.6], [1.2, 3.6], [1.7, 3]], 0, 4.5, 28, 'x', -33), 'brass'); tag(ring([[0, 4.6], [.35, 4.6], [.6, 4.2]], 0, 4.5, 32, 'x', -33), 'stainless'); sl = box(-52, -44, -1.7, 1.7, 1.2, 4.9); cut(sl, *[box(u, u+.5, -4, 4, .8, 5.6) for u in (-50.6, -49.2, -47.8, -46.2)]); tag(bevel(sl, .2, 1), 'brass'); tag(plate([[-58, -2.4], [-41, -2.4], [-41, 2.4], [-58, 2.4]], .3, 4.55), 'stainless')
    for q in (-1, 1): # swing guard: two slim quillons ending in balls
        g = sweep([(-13, q*8, 0, 2.6, 3.0, 2.5), (-11.4, q*14, 0, 1.9, 2.5, 2.3), (-9.6, q*20, 0, 1.6, 2.2, 2.2), (-8.6, q*25, 0, 1.5, 2.0, 2)], 20, 5) if False else plate([[-15, q*8.5], [-9, q*8.5], ['q', -8.6, q*18, -6.8, q*25], [-10.4, q*25.6], ['q', -13.2, q*18, -15, q*8.5]], 4.6); bevel(g, 1.1, 3, 35); tag(g, 'stainless'); 
        o = ring([[-3.4, .4], [-2.6, 2.2], [-1, 3.3], [1, 3.3], [2.6, 2.2], [3.4, .4]], 0, 0, 28); o.data.transform(Matrix.Translation((-8.4, 0, q*26.4))); tag(o, 'stainless')
    sp = outline([[-8, 8], [0, 8.5], [20, 8], ['q', 90, 7, 128, 0]]); ed = outline([[-8, -8], [0, -8.5], [20, -8.5], ['q', 90, -8, 128, 0]])
    us = list(np.linspace(-8, 26, 18))+list(np.linspace(28, 127.4, 56)); bl, e = blade(us, sp, ed, 3.3, .46, (14, 26), lambda u: 6.5*smooth((u-22)/22)*(1-.0*u), bev=1.3, taper=26, hollow=1.3)
    cut(bl, rod(-9, 9, 3.5, 0, 0, 32, 'x', 0, .1)); engrave(bl, 'INOX', 14.5, 0, 3, 1, 1.65, .25, 90); tag(bl, 'satin', 'skin blade', GRIND); tag(e, 'edge', 'blade', 24); tag(bevel(plate([[-4, -7.5], [4, -7.5], [2, -13.4], [-3, -13.4]], 2.4), .4, 2), 'brass', 'blade')
def butterfly():
    def handle(x, fl):
        o = plate([[12, 0], ['q', 12, 14, 0, 14], [-40, 13.2], [-100, 14], [-168, 14], ['q', -188, 14, -188, 0], ['q', -188, -14, -168, -14], [-100, -14], [-40, -13.2], [0, -14], ['q', 12, -14, 12, 0]], 6.6, x); bevel(o, 1.5, 3, 50)
        s = 1 if x > 0 else -1
        cut(o, *[slot(b, a, 0, 13, 20, x) for a, b in ((-28, -58), (-68, -98), (-108, -138))], rod(-9+x, 9+x, 4.6, 0, 0, 32, 'x', -152, .1), rod(-9+x, 9+x, 3.2, 0, 0, 28, 'x', -164, .1), rod(-20, 20, 3.4, 0, 0, 32, 'x', 0, .1))
        T = [box(u, u+1.1, q*15.2-1.9, q*15.2+1.9, 12, x) for u in np.arange(-150, -122, 2.8) for q in (-1, 1)]; cut(o, *T); tag(o, 'stainless', fl, 32)
        for a, b in ((-28, -58), (-68, -98), (-108, -138)): # a dark inset ledge inside every window
            w = slot(b-.4, a+.4, 0, 13.8, 2.6, x-s*.6); cut(w, slot(b+2.2, a-2.2, 0, 8.6, 9, x)); tag(w, 'dsteel', fl)
    handle(5.5, ''); handle(-5.5, 'safe')
    for s, fl in ((1, ''), (-1, 'safe')):
        tag(ring([[0, 6.8], [.5, 6.8], [.9, 6.2]], 0, 8.8, 40, 'x', 0) if s > 0 else ring([[-.9, 6.2], [-.5, 6.8], [0, 6.8]], 0, -8.8, 40, 'x', 0), 'dsteel', fl); torx(0, 0, s, 5.2, s*9.4, 'steel', fl, 1.4)
    l = plate([[-160, -4], [-186, -4], ['q', -191, -4, -191, 0], ['q', -191, 4, -186, 4], [-160, 4], ['q', -157, 0, -160, -4]], 2.4, -9.9); bevel(l, .6, 2); cut(l, slot(-184, -170, 0, 2.6, 8, -9.9)); tag(l, 'steel', 'safe'); torx(-163, 0, -1, 2.2, -11, 'dsteel', 'safe', .6)
    sp = outline([[10, 12], [30, 13], [110, 13], ['q', 130, 12, 152, 1]]); ed = outline([[10, -11], [30, -14], [85, -14], ['q', 120, -12, 152, 1]])
    us = list(np.linspace(11, 40, 18))+list(np.linspace(42, 151.4, 56)); b, e = blade(us, sp, ed, 4.0, .6, (28, 40), lambda u: 6*smooth((u-94)/16), bev=1.8, taper=14)
    tang = plate([[-12, -12], ['q', -16, 0, -12, 12], [14, 12.2], [14, -11.2], [12, -11.2], [4, -11.6], ['q', 0, -15, -5, -14.4], ['q', -9, -14, -12, -12]], 3.6); bevel(tang, .3, 2); add(b, tang)
    cut(b, rod(-9, 9, 3.5, 0, 0, 32, 'x', 0, .1)); cut(b, *[rod(-9, 9, r, 3.2, 0, 36, 'x', u, .1) for u, r in ((48, 4.4), (61, 3.7), (72.5, 3.1), (82.5, 2.5))]); cut(b, *[box(u, u+1, 12, 16, 9) for u in np.arange(22, 40, 2.1)]); engrave(b, '440C', 24, 0, 3, 1, 2, .25, 90); tag(b, 'satin', 'skin blade', GRIND); tag(e, 'edge', 'blade', 24)
    for v in (-8.4, 8.4): tag(rod(-4.6, 4.6, 1.7, v, 0, 20, 'x', -8.6, .4), 'bright', 'blade')
def karambit():
    cu, R, a0, a1, Wd = 128, 120, -math.pi/2, -.2, 35.5; W = lambda t: Wd*max(0, 1-t)**.8*(1+.3*math.sin(math.pi*max(0, t)*.9))
    def mp(t, off, x): a = a0+(a1-a0)*t; r = R+off; return (cu+r*math.cos(a), -x, R+r*math.sin(a))
    ts = list(np.linspace(-.09, .12, 16))+list(np.linspace(.135, .995, 64)); swd = lambda t: 5.5*smooth((t-.3)/.2)
    # the outside of the curve is the spine, the inside the edge
    b, e = blade(ts, lambda t: W(t)*.55, lambda t: -W(t)*.45, 6.6, .56, (.06, .16), swd, mp, bev=2.4, taper=.24, hollow=1.5)
    cut(b, *[rod(-9, 9, r, z, 0, 36, 'x', u, .1) for u, z, r in ((150, .6, 3.8), (165, 5.4, 3.1), (178, 12.2, 2.5))]); 
    T = []
    for k in range(9): a = a0+(a1-a0)*(.03+.021*k); r = R+W(.03+.021*k)*.55; c = box(-.55, .55, -1.5, 1.5, 14); c.data.transform(Matrix.Rotation(-(a+math.pi/2), 4, 'Y')); c.data.transform(Matrix.Translation((cu+r*math.cos(a), 0, R+r*math.sin(a)))); T.append(c)
    cut(b, *T); tang = plate([[10, 12.4], [23, 12.6], [60, 14.4], [100, 17.4], [128, 16.6], [128, -17], [118, -15], [100, -9.6], [10, -9.6]], 5.6); r = ring([[-6.4, 25], [-5.2, 26], [5.2, 26], [6.4, 25]], 0, 0, 72, 'x', 0); add(r, tang); cut(r, rod(-20, 20, 16.5, 0, 0, 64, 'x', 0, .1)); c = ring([[-9, 19], [-6.4, 16.4], [6.4, 16.4], [9, 19]], 0, 0, 64, 'x', 0); cut(r, c); add(b, r); [cut(b, move(box(u-.5, u+.5, 23, 30, 16), rot=(q, 0, 0), at=(0, 0, 0), u=0)) for q in range(-60, 61, 12) for u in (0,)] if 0 else None; engrave(b, 'BS', 139, -5, 5.2, -1, 3.05, .35); engrave(b, '154CM', 140, -5, 3.4, 1, 3.05, .35); tag(b, 'satin', 'skin', GRIND); tag(e, 'edge', 'x', 24)
    HO = [[23, 13.5], [60, 15.3], ['q', 100, 18.9, 120, 18.0], [120, -18.0], ['q', 108, -21.6, 100, -15.3], ['q', 90, -10.8, 80, -17.1], ['q', 68, -22.5, 58, -16.2], ['q', 48, -10.8, 38, -16.2], ['q', 30, -19.44, 23, -14.4], ['q', 27.6, -7.2, 28.6, 0.0], ['q', 27.6, 7.2, 23, 13.5]]
    for s in (-1, 1):
        # contoured G10 on a thin steel liner: the swell of the palm, a checkered middle, polished flutes for the fingers
        tag(bevel(plate(HO, 1.3, s*3.1, 14), .2, 1), 'bright')
        o = plate([[u, v] if len(p) == 2 else p for p in HO for u, v in [(p[0], p[1])]] if 0 else HO, 9.2, s*7.9, 18); bevel(o, 4.6, 8, 45)
        for k_, (a_, b_) in enumerate([(36, 56), (60, 78), (82, 111)]) if 0 else []: pass
        T = []
        for u in np.arange(33, 116, 3.4): T.append(move(box(u-.42, u+.42, -40, 40, 1.5, s*12.55), rot=(-32, 0, 0), at=(u, 0, 0)))
        for u in np.arange(33, 116, 3.4): T.append(move(box(u-.42, u+.42, -40, 40, 1.5, s*12.55), rot=(32, 0, 0), at=(u, 0, 0)))
        fr = plate([[37, 8], [58, 9.4], [104, 12], [112, 10], [112, -8], ['q', 104, -11, 98, -7], ['q', 88, -3, 80, -8], ['q', 68, -13, 58, -7.6], ['q', 48, -3, 40, -7], [36, -4]], 30, s*14, 10)
        for t in T: m = t.modifiers.new('b', 'BOOLEAN'); m.operation = 'INTERSECT'; m.object = fr; m.solver = 'EXACT'; act(t); bpy.ops.object.modifier_apply(modifier='b')
        bpy.data.objects.remove(fr); T = [t for t in T if len(t.data.polygons)]; cut(o, *T); tag(o, 'g10', '', 34)
        for u, v in ((45, 1), (92, 2)):
            tag(ring([[0, 6.0], [.5, 6.0], [.9, 5.5]] if s > 0 else [[-.9, 5.5], [-.5, 6.0], [0, 6.0]], v, s*12.1, 40, 'x', u), 'bright'); torx(u, v, s, 4.2, s*12.3, 'steel', '', 1.1)
        bo = plate([[118.6, 17.6], [125.4, 18.2], ['q', 127, 0, 125.4, -19.2], [118.6, -19]], 9.2, s*7.0, 8); bevel(bo, 1.8, 4); [cut(bo, box(u, u+.7, -30, 30, .7, s*11.6)) for u in (120.6, 122.8)]; tag(bo, 'worn')
def kestrel():
    """a talon held with the blade towards the floor: hooked like a claw, three windows, a waisted handle and a spike for a pommel"""
    sp = outline([[126, 13.5], [150, 15], [176, 16.5], ['q', 285, 19, 342, -39]], 40); ed = outline([[126, -13.5], [143, -14], ['q', 149, -21, 162, -21], ['q', 268, -6, 342, -39]], 40)
    us = list(np.linspace(136, 164, 18))+list(np.linspace(166, 262, 40))+list(np.linspace(264, 341.4, 50)); b, e = blade(us, sp, ed, 6.0, .55, (160, 176), lambda u: 7*smooth((u-226)/34), bev=2.3, taper=26)
    for u0, u1, v, h in ((170, 187, 7.2, 6.4), (193, 207, 8.0, 5.4), (212.6, 224, 8.2, 4.4)): # windows, leaning with the blade
        w = plate([[u0+2, v-h/2], [u1-3.4, v-h/2], ['q', u1-1, v-h/2+.2, u1, v+h/2], [u0+3.4, v+h/2], ['q', u0-1.2, v+h/2, u0+2, v-h/2]], 20); cut(b, bevel(w, .3, 1))
    cut(b, *[box(u, u+1.1, sp(u)-1.5, sp(u)+4, 12) for u in np.arange(142, 166, 2.6)]); cut(b, *[slot(150, 158, -3, 3.2, 2, s*3.4) for s in (-1, 1)])
    engrave(b, 'KESTREL', 178, -4.4, 3.4, 1, 3.0, .3); engrave(b, 'KESTREL', 178, -4.4, 3.4, -1, 3.0, .3); tag(b, 'satin', 'skin', GRIND); tag(e, 'edge', 'x', 24)
    # the guard: two swept beaks round the blade's root
    g = plate([[125, -15], ['q', 127, -24, 139, -30], ['q', 137, -21, 141, -13], [141, 13], ['q', 138, 19, 142, 26], ['q', 129, 22, 125, 15]], 15); bevel(g, 2.6, 4, 40); cut(g, *[box(u, u+.9, -40, 40, 1.6, s*7.6) for u in (128.6, 131.6) for s in (-1, 1)]); tag(g, 'worn')
    H = [[4, -13], ['q', 14, -18, 26, -13.4], ['q', 40, -11.2, 54, -14.8], ['q', 72, -18.4, 90, -14], ['q', 104, -11, 125.4, -15.6], [125.4, 15.6], ['q', 104, 12.6, 88, 15.6], ['q', 62, 18.6, 36, 15], ['q', 20, 12.6, 4, 14]]
    t = plate(H, 5.0, 0, 16); bevel(t, .7, 2); cut(t, *[box(u, u+1.2, 11, 30, 9) for u in np.arange(98, 122, 2.8)]); tag(t, 'bright')
    for s in (-1, 1): # contoured scales, milled in slanting scales like feathers
        o = plate(H, 8.6, s*6.9, 16); bevel(o, 4.4, 8, 45); T = slot(8.4, 120.3, .13, 2.0, 1.9, s*11.31)
        for i, u in enumerate(np.arange(16.3, 112, 7.05)): # all the grooves melted into one tool first: cut one by one they leave holes
            for d in (-1, 1): add(T, move(box(u-.6, u+.6, -.2 if d > 0 else -30, 30 if d > 0 else .2, 2.2, s*(11.2+.004*i+.002*d)), rot=(d*34, 0, 0), at=(u, 0, 0)))
        cut(o, T); tag(o, 'g10', '', 34)
        for u in (28, 64, 100): tag(ring([[0, 4.9], [.5, 4.9], [.9, 4.4]] if s > 0 else [[-.9, 4.4], [-.5, 4.9], [0, 4.9]], 0, s*11.0, 36, 'x', u), 'brass'); torx(u, 0, s, 3.4, s*11.2, 'steel', '', 1.0)
    p = plate([[5.4, -14], ['q', -2, -16, -8, -12], ['q', -18, -8, -31, 3], ['q', -16, 7, -10, 13], ['q', -3, 16.6, 5.4, 15]], 15.4, 0, 14); bevel(p, 3.4, 4, 40); cut(p, rod(-20, 20, 4.4, 0, 0, 36, 'x', -5.4, .4)); cut(p, *[box(u, u+.9, -40, 40, 1.6, s*7.7) for u in (1.2, 3.4) for s in (-1, 1)]); tag(p, 'worn')
    both(lambda s: tag(ring([[0, 6.6], [.6, 6.6], [1.2, 5.4], [.6, 4.5], [0, 4.5]] if s > 0 else [[0, 4.5], [-.6, 4.5], [-1.2, 5.4], [-.6, 6.6], [0, 6.6]], 0, s*7.4, 36, 'x', -5.4), 'brass'))
if __name__ == '__main__':
    COL.update(satin=(.5, .51, .52), edge=(.8, .81, .82), g10=(.03, .03, .033), leather=(.2, .085, .035), leatherb=(.13, .055, .025), horn=(.16, .07, .03))
    W0, W1 = '/tmp/guns', '/tmp/knv/out'; os.makedirs(W0, exist_ok=True); mode, names = sys.argv[1], sys.argv[2:]
    for n in names:
        reset(); globals()[n]()
        if mode == 'pic':
            P = np.concatenate([co_(q[0]) for q in PARTS]); a, b = P.min(0), P.max(0); c = (a+b)/2; w = max(b[0]-a[0], 60)*1.08
            gunlib.LIGHT = 1; render(f'/tmp/knv/{n}.jpg', [((c[0], -900, c[2]), tuple(c), w), ((c[0]+w*.9, -w*1.5, c[2]+w*.9), tuple(c), None)], 1300, 560, 24)
        else: finish('k_'+n, W1, 1024, 32, 900)
