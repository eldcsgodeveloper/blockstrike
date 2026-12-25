# Desert Eagle Mark XIX, traced from the maker's side-on photo: 273 mm long, 159 mm tall, 32 mm wide. Q(px, py) turns photo pixels into gun millimetres
from gunlib import *
import random
K = .455; B = 95
def U(px): return 272-(1020-px)*K
def V(py): return B-(py-100)*K
def Q(*pts):
    r = []
    for p in pts: r.append(['q', U(p[1]), V(p[2]), U(p[3]), V(p[4])] if p[0] == 'q' else [U(p[0]), V(p[1])])
    return r
def exsec(half, u1, u2):
    """cross-section [(half width, v) from top to bottom] drawn out along the gun"""
    P = [(-x, v) for x, v in half]+[(x, v) for x, v in half[::-1]]; n = len(P)
    return mesh([(u1, -x, v) for x, v in P]+[(u2, -x, v) for x, v in P], [list(range(n)), list(range(2*n-1, n-1, -1))]+[[i, (i+1) % n, n+(i+1) % n, n+i] for i in range(n)])
def inter(a, b): return cut(a, b, op='INTERSECT')
def pebble(poly, x, side, step=1.2, h=.95):
    """moulded rubber grain: a fine net of random bumps inside an outline"""
    from mathutils.geometry import intersect_point_tri_2d
    P = curve(poly, 10); us = [p[0] for p in P]; vs = [p[1] for p in P]; rnd = random.Random(7)
    def ins(u, v):
        c = False; j = len(P)-1
        for i in range(len(P)):
            if (P[i][1] > v) != (P[j][1] > v) and u < (P[j][0]-P[i][0])*(v-P[i][1])/(P[j][1]-P[i][1])+P[i][0]: c = not c
            j = i
        return c
    nu, nv = int((max(us)-min(us))/step)+1, int((max(vs)-min(vs))/step)+1; Vv, F, ix = [], [], {}
    for i in range(nu):
        for j in range(nv):
            u, v = min(us)+i*step+(j % 2)*step/2, min(vs)+j*step
            if ins(u, v): ix[i, j] = len(Vv); e = min(ins(u+a, v+b) for a, b in ((step*1.6, 0), (-step*1.6, 0), (0, step*1.6), (0, -step*1.6))); Vv.append((u+rnd.uniform(-.4, .4), -(x+side*((h*rnd.random()**.6+.1) if e else -.05)), v+rnd.uniform(-.4, .4)))
    for (i, j) in ix:
        o = j % 2
        for t in (((i, j), (i+1, j), (i+o, j+1)), ((i, j), (i+o, j+1), (i+o-1, j+1))):
            if all(q in ix for q in t): F.append([ix[q] for q in t][::1 if side < 0 else -1])
    o = mesh(Vv, F); return o
def chequer(poly, x, side, step=1.75, h=.75):
    """cut diamonds inside an outline: rows of small sharp pyramids"""
    P = curve(poly, 10); us = [p[0] for p in P]; vs = [p[1] for p in P]
    def ins(u, v):
        c = False; j = len(P)-1
        for i in range(len(P)):
            if (P[i][1] > v) != (P[j][1] > v) and u < (P[j][0]-P[i][0])*(v-P[i][1])/(P[j][1]-P[i][1])+P[i][0]: c = not c
            j = i
        return c
    Vv, F = [], []; du, dv = step, step*1.5; j = 0; v = min(vs)
    while v < max(vs):
        u = min(us)+(j % 2)*du/2
        while u < max(us):
            C = [(u-du/2, v), (u, v+dv/2), (u+du/2, v), (u, v-dv/2)]
            if all(ins(*c) for c in C): n = len(Vv); Vv += [(a, -(x-side*.12), b) for a, b in C]+[(u+(a-u)*.24, -(x+side*h), v+(b-v)*.24) for a, b in C]; F += [[n+q, n+(q+1) % 4, n+4+(q+1) % 4, n+4+q][::1 if side < 0 else -1] for q in range(4)]+[[n+4, n+5, n+6, n+7][::1 if side < 0 else -1]]
            u += du
        v += dv/2; j += 1
    me = bpy.data.meshes.new('ch'); me.from_pydata(Vv, [], F); return link(me, 'ch')
def build():
    # ---- slide: slab-sided rear with the raised chamber hood, and the long low arms that run forward beside the barrel ----
    rear = plate(Q((482, 161), (512, 83), (576, 83), ('q', 582, 82, 588, 71), ('q', 590, 69, 594, 69), (672, 69), (672, 161)), 32, n=8)
    both(lambda s: cut(rear, move(box(U(470), U(700), V(68), V(40), 14, s*19.5), rot=(0, 0, s*-42), at=(0, V(74), s*13.4))))
    bevel(rear, 1.3, 3, 30)
    for k in range(13):
        u = U(506+k*11.3); both(lambda s: cut(rear, move(box(u-1.35, u+1.35, V(159), V(92), 1.9, s*16.2), rot=(0, 0, 0)) if False else plate([[u-1.5, V(158.5)], [u+1.5, V(158.5)], [u+1.5+9.5, V(97)], [u-1.5+9.5, V(97)]], 2.6, s*16.2)))
    # flats milled for the safety levers
    both(lambda s: cut(rear, plate(Q((500, 81), (588, 81), (590, 112), ('q', 584, 129, 566, 129), (546, 128), ('q', 508, 126, 494, 112)), 3, s*16.6)))
    cut(rear, rod(U(596), U(700), 12.6, B, 0, 48))                                       # the hood is hollow over the barrel
    cut(rear, bevel(box(U(606), U(700), V(98), V(50), 26, 13.5), 1.6, 3))                 # ejection port, open to the right and top
    tag(rear, 'stainless', 'skin slide', 34)
    arm = inter(plate(Q((668, 100), (676, 108), ('q', 684, 114, 696, 114.5), (952, 114.5), (952, 157.5), (668, 161)), 40, n=8), exsec([(15.9, V(90)), (15.9, V(134)), (11.6, V(158)), (11.6, V(170))], U(660), U(960)))
    cut(arm, exsec([(11.9, V(80)), (11.9, V(150))], U(664), U(960))); bevel(arm, .7, 2, 28); engrave(arm, 'BLOCK STRIKE  .50 AE', U(810), V(124.3), 5.2, -1, 15.9, .5); engrave(arm, 'BS-50   SER 38146', U(830), V(124.3), 4.4, 1, 15.9, .5); tag(arm, 'stainless', 'skin slide', 30)
    tag(exsec([(11.6, V(118)), (11.6, V(156))], U(600), U(948)), 'hole')
    # ---- barrel: round chamber, scooped shoulders, ventilated rail, slab flanks that lean in towards the top, slanted muzzle ----
    ch = rod(U(604), U(800), 11.7, B, 0, 56, ch=.8); tag(ch, 'stainless', 'skin', 50)
    sec = [(7.2, V(76)), (7.2, V(82.5)), (9.6, V(84.5)), (15.9, V(114.5)), (15.9, V(134)), (9.4, V(166.5))]
    up = inter(plate(Q(('q', 742, 88, 742, 88)) if False else Q((786, 114.4), ('q', 762, 112, 748, 101), ('q', 742, 95, 752, 89), ('q', 764, 82, 790, 80), (1019, 80), (1021, 112), (1021, 114.4)), 40, n=8), exsec(sec, U(735), U(1030)))
    # the scoops where the flanks run out into the round chamber
    bevel(up, .55, 2, 24)
    nose = inter(plate(Q((953.5, 113), (1021, 113), ('q', 1021, 122, 1018, 129), (1003, 166), (953.5, 166)), 40, n=8), exsec(sec, U(950), U(1030))); bevel(nose, .6, 2, 24)
    for p in (up, nose): cut(p, rod(U(985), U(1030), 6.35, B, 0, 40)); tag(p, 'stainless', 'skin', 30)
    tag(rod(U(960), U(1016), 6.3, B), 'hole'); crown = ring([[U(1012), 7.9], [U(1020.4), 7.9], [U(1021.6), 7.3], [U(1021.6), 6.5], [U(1019), 6.1], [U(1012), 6.1]], B, 0, 44); tag(crown, 'stainless', 'skin')
    rib = plate(Q((752, 90), (770, 79.4), (1006, 79.4), (1006, 84)), 14.4); tag(rib, 'stainless', 'skin')
    for k in range(1, 9):
        a = 779+k*20.8; b = 13.2 if k < 8 else 26; t = plate(Q((a, 82), (a+1.2, 75), (a+b-1.2, 75), (a+b, 82)), 14.6); bevel(t, .55, 2); tag(t, 'stainless', 'skin', 30)
        if k < 8: tag(box(U(a+b), U(a+20.8), V(80.4), V(79.2), 14.5), 'dsteel')
    tag(box(U(772), U(800), V(80.4), V(79.2), 14.5), 'dsteel')
    # gas block and guide rod under the muzzle
    tag(rod(U(938), U(992), 3.6, V(160)), 'dsteel'); tag(ring([[U(988), 2.2], [U(990.4), 2.2]], V(160), 0, 20), 'hole')
    # ---- sights ----
    fb = plate(Q((968, 80), (968, 74.5), (1013, 74.5), (1013, 80)), 9.4); bevel(fb, .5); tag(fb, 'dsteel')
    fs = plate(Q((973, 75), (990, 57), ('q', 992, 55, 995, 55), (1002, 55.5), ('q', 1005, 56, 1005, 60), (1007, 75)), 3.5); bevel(fs, .4); tag(fs, 'dsteel')
    rb = plate(Q((516, 84), (514, 62), ('q', 514, 59, 518, 59.5), (527, 62), (541, 77), (543, 84)), 23); bevel(rb, 1.1, 2); cut(rb, box(U(505), U(560), V(66), V(50), 3.6)); tag(rb, 'dsteel', 'slide')
    # ---- frame: beavertail, slab upper, square trigger guard, straight front strap, flared magazine well, all one piece of steel ----
    fr = plate(Q((420, 171), ('q', 424, 168, 440, 170), ('q', 466, 172, 482, 162), (980, 162), (980, 167.5), (764, 168.5), ('q', 742, 170, 735, 186), ('q', 727, 200, 729, 214), (732, 243), ('q', 733, 249, 726, 249.5), (662, 249), ('q', 634, 250, 627, 268), ('q', 620, 300, 612, 356), ('q', 610, 372, 617, 382), ('q', 622, 389, 621, 393.5), (500, 393.5), (468, 388), ('q', 461, 385, 461.5, 372), ('q', 464, 345, 480, 316), ('q', 508, 268, 511.5, 238), ('q', 513, 200, 494, 189), ('q', 478, 182, 456, 182), ('q', 430, 181, 420, 175)), 25.5, n=12)
    bevel(fr, 3.4, 4, 34)
    cut(fr, bevel(plate(Q((648, 189), ('q', 662, 181, 684, 181), ('q', 704, 181, 712, 192), ('q', 716, 199, 717, 212), (718.5, 232), ('q', 719, 240, 711, 240), (662, 240), ('q', 640, 240, 639, 220), ('q', 638, 198, 648, 189)), 60, n=12), .1, 1))
    up2 = inter(plate(Q((484, 158), (740, 158), (752, 172), ('q', 738, 182, 730, 192), (640, 188), ('q', 620, 190, 610, 182), (560, 182), (520, 182), (500, 176)), 40, n=8), exsec([(14.9, V(150)), (14.9, V(178)), (13.4, V(194))], U(470), U(760))); bevel(up2, .9, 2, 28)
    for p in (fr, up2):
        tag(p, 'stainless', 'skin', 36)
    # trigger guard: a fine line of chequering on its flat front
    for k in range(9): tag(box(U(727+k*.12), U(730.9+k*.12), V(212+k*3.4), V(210.4+k*3.4), 11), 'dsteel')
    # ---- trigger, hammer ----
    tr = plate(Q((646, 186), (662, 186), ('q', 654, 214, 667, 236), ('q', 667, 240, 662, 240), ('q', 640, 226, 641, 200)), 9.6, n=12); bevel(tr, 1.5, 3); tag(tr, 'dsteel')
    for k in range(4): tag(plate(Q((657.6+k*.2, 196), (658.6, 196), ('q', 655, 214, 664, 232), ('q', 654, 214, 657, 196)), .7, -3+k*2, n=10), 'worn')
    hm = plate(Q((498, 158), (478, 158), ('q', 485, 128, 480, 112), ('q', 474, 104, 461, 98), ('q', 457, 92, 464, 90), ('q', 480, 92, 497, 98), (508, 104)), 8.4, n=10); bevel(hm, 1.1, 2)
    for k in range(5): cut(hm, box(U(462+k*4.4), U(464+k*4.4), V(93.4+k*.7), V(80), 20))
    tag(hm, 'dsteel')
    # ---- safety levers: teardrop plate, slotted pivot, raised thumb pad, red and white dots ----
    def saf(s):
        p = plate(Q((512, 104), ('q', 512, 88, 529, 86.5), (572, 85.5), ('q', 583, 86, 583, 96), ('q', 583, 107, 574, 109), (560, 112), (540, 120), ('q', 512, 122, 512, 104)), 3, s*16.6); bevel(p, .9, 2); tag(p, 'dsteel', 'slide')
        t = plate(Q((556, 102), ('q', 552, 98, 558, 93), ('q', 562, 90, 568, 90), (577, 90), ('q', 581, 92, 580, 98), ('q', 579, 104, 573, 104.5)), 4, s*19.2); bevel(t, 1.2, 3); tag(t, 'dsteel', 'slide')
        screw(U(530.5), V(104), s, 3.9, s*17.6, 'slot', 'worn', 1.2)
        for i, m in ((556, 'red'), (572, 'worn')): tag(ring([[14.6, 1.5], [15.6, 1.4]] if s > 0 else [[-15.6, 1.4], [-14.6, 1.5]], V(121), 0, 14, 'x', U(i)), 'copper' if m == 'red' else m, 'slide')
    both(saf)
    # ---- barrel latch, pins, magazine catch, slide stop ----
    la = plate(Q((690, 164), (726, 162), (736, 168), (736, 174), (692, 176)), 2.6, 15.4); bevel(la, .5); 
    for k in range(5): cut(la, box(U(694), U(724), V(165.8+k*2.1), V(165+k*2.1), 1, 16.7))
    tag(la, 'dsteel'); tag(plate(Q((718, 176), (734, 170), (739, 178), (727, 190)), 2, 15), 'dsteel')
    screw(U(725), V(185), 1, 3.1, 14.4, 'slot', 'dsteel', 1.4); tag(ring([[-17.2, 3.6], [-16.6, 4.1], [-13, 4.1]], V(184), 0, 26, 'x', U(725)), 'dsteel'); tag(ring([[-15.1, 4.9], [-13, 4.9]], V(166), 0, 26, 'x', U(724)), 'dsteel')
    screw(U(650), V(177), 1, 1.8, 14.7, 'pin', 'dsteel', .6); screw(U(650), V(177), -1, 1.8, -14.7, 'pin', 'dsteel', .6)
    tag(ring([[-16.4, 2.9], [-15.6, 3.7], [-12, 3.7]], V(234), 0, 26, 'x', U(632)), 'dsteel'); screw(U(632), V(234), 1, 2.9, 12.8, 'slot', 'dsteel', 1.6); lb = plate(Q((612, 226), (628, 229), (628, 239), (612, 236)), 1.6, 13.4); bevel(lb, .4); tag(lb, 'dsteel')
    ss = plate(Q((562, 180), (562, 163), (585, 163), (585, 169), (640, 169), ('q', 652, 169, 654, 176), ('q', 652, 183, 642, 183), (580, 184)), 3.2, -16.2); bevel(ss, .7, 2)
    for k in range(4): cut(ss, box(U(585), U(636), V(173.4+k*2.6), V(172.2+k*2.6), 1.2, -17.8))
    tag(ss, 'dsteel')
    # ---- rubber grips: two moulded panels with a smooth border and band, pebbled fields, screw ----
    G = Q((519, 166), (561, 166), (565, 184), (604, 186), ('q', 611, 188, 611, 200), ('q', 610, 214, 606, 226), ('q', 602, 300, 598, 370), ('q', 540, 361, 471, 373), ('q', 463, 372, 466, 356), ('q', 468, 338, 484, 314), ('q', 512, 266, 517, 236), ('q', 520, 200, 519, 166))
    for s in (-1, 1):
        g = plate(G, 5.2, s*14.6, n=12); bevel(g, 2.1, 4, 26); tag(g, 'rubber', '', 60)
        chequer(Q((529, 212), ('q', 560, 200, 598, 206), ('q', 600, 230, 597, 262), (584, 262), ('q', 570, 252, 556, 258), (536, 280), (506, 304), ('q', 528, 260, 529, 212)), s*17.15, s); tag(bpy.context.view_layer.objects.active if False else bpy.context.scene.collection.objects[-1], 'rubber', '', 180)
        chequer(Q((596, 268), ('q', 593, 320, 590, 362), ('q', 540, 353, 478, 364), ('q', 474, 354, 482, 342), (512, 326), (566, 292), ('q', 580, 284, 582, 270)), s*17.15, s); tag(bpy.context.scene.collection.objects[-1], 'rubber', '', 180)
        md = ring([[16, 8.4], [17.4, 8.4], [17.9, 7.8]] if s > 0 else [[-17.9, 7.8], [-17.4, 8.4], [-16, 8.4]], V(280), 0, 36, 'x', U(560)); tag(md, 'rubber', '', 30); lt = letters('BS', U(560), V(280), 7.4, s, 17.7, .55); tag(lt, 'dsteel', '', 30); tag(ring([[17.6, 7.6], [18.3, 7.6], [18.3, 6.9], [17.6, 6.9]] if s > 0 else [[-17.6, 7.6], [-18.3, 7.6], [-18.3, 6.9], [-17.6, 6.9]], V(280), 0, 44, 'x', U(560)), 'dsteel', '', 30)
        screw(U(489), V(321), s, 2.6, s*16.9, 'slot', 'dsteel', .9)
    # ---- magazine ----
    mb = plate(Q((501, 394), (621, 393), (624, 400), ('q', 622, 404, 616, 404), (504, 404), ('q', 499, 402, 501, 394)), 23); bevel(mb, 1.3, 2); tag(mb, 'dsteel', 'mag')
    tag(bevel(plate(Q((502, 394), (606, 394), (614, 200), (546, 200)), 18.5), 2, 3), 'dsteel', 'mag'); tag(rod(U(560), U(612), 6.4, V(184), 0, 18), 'brass', 'mag'); tag(rod(U(612), U(638), 5.6, V(184), 0, 18, ch=3), 'copper', 'mag')
SPEC = dict(u0=100, v0=95, muzzle=272)
