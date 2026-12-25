# AK-47, measured from the owner's reference pictures: P() turns a pixel of the exploded side view into millimetres
from gunlib import *
P = lambda x, y: ((x-18)*.4584+20, (765-y)*.4584)
Q = lambda cx, cy, x, y: ['q', *P(cx, cy), *P(x, y)]
def bez(C, n=26):
    t = np.linspace(0, 1, n)[:, None]; C = np.array(C, float); return (1-t)**2*C[0]+2*t*(1-t)*C[1]+t*t*C[2]
def strip(A, B, f0, f1, w, t0=0, t1=1, n=26):
    i0, i1 = int(t0*(n-1)), int(round(t1*(n-1)))+1; a, b = bez(A, n)[i0:i1], bez(B, n)[i0:i1]; L = a+(b-a)*f0; R = a+(b-a)*f1; return plate([tuple(q) for q in L]+[tuple(q) for q in R[::-1]], w)
def widen(o, K):
    for p in o.data.vertices: p.co.y *= np.interp(p.co.x, [a for a, _ in K], [b for _, b in K])
    return o
def build():
    both_ = lambda f: [f(s) for s in (1, -1)]
    # ---- stock: straight comb that dips behind the receiver, deep toe, oval section ----
    st = plate([P(34, 818), P(330, 779), Q(362, 775, 378, 787), Q(388, 797, 404, 795), P(566, 768), P(577, 855), P(330, 942), P(72, 1032), Q(48, 960, 34, 818)], 38, n=14); bevel(st, 13, 7, 30); sculpt(st, 1.5, 7)
    widen(st, [(20, 1.02), (120, .98), (200, .84), (278, .80)]); mod(st, 'DECIMATE', ratio=min(1, 4200/(len(st.data.polygons)*2))); tag(st, 'akwood', 'skin', 60)
    bp = plate([P(22, 812), P(38, 814), Q(50, 940, 76, 1034), P(64, 1042), Q(44, 1036, 36, 990), Q(16, 900, 15, 822), Q(16, 812, 22, 812)], 37, n=12); bevel(bp, 2.2, 3); tag(bp, 'steel')
    for x, y in ((25, 850), (52, 1000)): u, v = P(x, y); tag(rod(u-3.4, u+1, 3.2, v), 'worn')
    tg = plate([P(485, 776), P(570, 762), P(570, 771), P(487, 783)], 14); bevel(tg, 1.2); tag(tg, 'steel'); u, v = P(500, 778); tag(rod(v-2, v+1.8, 3, 0, 0, 18, 'v', u), 'worn')                 # upper tang and its screw
    lg = plate([P(480, 884), P(578, 850), P(580, 858), P(482, 893)], 14); bevel(lg, 1.2); tag(lg, 'steel')
    # ---- milled receiver: solid sides with the long lightening cut, raised front block ----
    rc = plate([P(570, 765), P(1096, 760), P(1096, 726), P(1140, 726), P(1150, 746), P(1150, 831), P(890, 843), P(580, 858)], 31); bevel(rc, 1.6, 3)
    a, b = P(952, 778), P(1131, 831); both_(lambda s: cut(rc, bevel(slot(a[0], b[0], (a[1]+b[1])/2-.2, 22, 4.4, s*15.7), 1.3, 3, 50)))
    cut(rc, box(P(612, 0)[0], P(1088, 0)[0], -4, 40, 24)); bevel(rc, .35, 1, 50); engrave(rc, 'BS 47047', 482, 2.6, 4.6, -1, 15.5, .4) if 0 else None; engrave(rc, '1956', 312, -9, 5, -1, 15.5, .45); engrave(rc, 'BS 47047', 352, -9, 5, -1, 15.5, .45); engrave(rc, '7.62 X 39', 402, -9, 4, -1, 15.5, .45); engrave(rc, 'AB', 445, -13, 3.6, 1, 15.5, .45); engrave(rc, 'OD', 445, -24, 3.6, 1, 15.5, .45); tag(rc, 'steel', 'skin', 40)
    both_(lambda s: tag(bevel(plate([P(890, 843), P(1150, 831), P(1150, 824), P(890, 836)], 1.4, s*15.8), .5), 'steel', 'skin'))
    for x, y, r in ((757, 836, 3.2), (826, 828, 3.2), (905, 826, 2.6), (606, 838, 2.6), (1118, 754, 3), (680, 838, 2.6)): u, v = P(x, y); both_(lambda s: screw(u, v, s, r, s*15.3, 'pin', 'worn', 1.2))
    # ---- dust cover: sloped back, stepped sides, front cut away over the bolt ----
    top, bot = [], P(0, 772)[1]
    prof = [(-15.2, bot), (-15.2, 9), (-14.4, 11.6), (-12.6, 14), (-12.2, 22), (-10.6, 27), (-7, 30.4), (-3, 31.8), (3, 31.8), (7, 30.4), (10.6, 27), (12.2, 22), (12.6, 14), (14.4, 11.6), (15.2, 9), (15.2, bot)]
    u0, u1 = P(567, 0)[0], P(1088, 0)[0]; n = len(prof); V = [(u, -x, v) for u in (u0, u1) for x, v in prof]
    dc = mesh(V, [list(range(n)), list(range(2*n-1, n-1, -1))]+[[i, (i+1) % n, n+(i+1) % n, n+i] for i in range(n)]); bevel(dc, .8, 2, 14)
    cut(dc, plate([(u0-9, bot-8), (u0-9, 60), (P(630, 0)[0], 60), (P(630, 0)[0], 32.4), P(600, 712), (u0, bot+2)], 60))
    port = plate([P(905, 790), Q(912, 722, 940, 720), P(1100, 720), P(1100, 790)], 20, 14.5); cut(dc, port); cut(dc, box(u0+20, u1+5, bot-3, 25, 17)); bevel(dc, .5, 2, 40); tag(dc, 'steel', 'skin', 34)
    u, v = P(585, 744); tag(rod(u-6, u+4, 4, v, 0, 20), 'worn')                                              # recoil spring catch poking through the back
    # bolt carrier: bright, in the open port, with the hooked charging handle
    bc = box(P(880, 0)[0], P(1090, 0)[0], 1, 19.6, 21, 1); bevel(bc, 4, 4); cut(bc, box(P(900, 0)[0], P(1000, 0)[0], -2, 6, 8, 12)); tag(bc, 'bright', 'slide'); tag(rod(P(1050, 0)[0], P(1150, 0)[0], 7.6, 20), 'worn')
    u, v = P(1046, 741); ch = sweep([(u, v, 0, 5.2, 4.6, 2.4), (u+.1, v, 0, 5.2, 4.6, 2.4)], 16, 1); bpy.data.objects.remove(ch)
    h = ring([[8, 5.6], [13, 4.8], [22, 4.2], [30, 4.6], [34, 5.8], [37.4, 5.6], [38.6, 3.6]], v, 0, 28, 'x', u); move(h, rot=(0, -9, 0), at=(u, v, 10)); tag(h, 'bright', 'slide', 60)
    # selector: round pivot boss, long tapering plate with its bent finger tab (right side)
    pu, pv = P(703, 797); sl = plate([P(690, 776), P(716, 777), P(812, 782), P(928, 822), P(932, 836), P(884, 838), P(728, 822), Q(708, 822, 694, 814), Q(680, 796, 690, 776)], 2.6, 17.2, n=8); bevel(sl, .8, 2); tag(sl, 'steel', '', 40)
    rb = plate([P(742, 790), P(806, 793), P(886, 822), P(872, 827), P(746, 812)], 1.6, 18.8); bevel(rb, .7, 2); tag(rb, 'steel', '', 40)
    tag(ring([[16, 8], [20.2, 7.6], [21.4, 6.2]], pv, 0, 32, 'x', pu), 'steel', '', 40); tag(ring([[21, 3.4], [22, 3]], pv, 0, 20, 'x', pu), 'worn'); f = plate([P(884, 838), P(932, 836), P(934, 844), P(886, 846)], 7, 19.4); bevel(f, 1.2, 2); tag(f, 'steel')
    # ---- grip: red bakelite with checkered panels, steel collar ----
    gr = plate([P(588, 856), P(730, 850), P(727, 908), Q(700, 914, 694, 930), P(658, 1040), Q(662, 1074, 640, 1077), P(614, 1080), P(580, 1067), P(561, 1036), P(606, 902), Q(596, 896, 594, 872)], 27, n=10); bevel(gr, 7, 5, 26)
    pn = [P(622, 906), P(692, 908), P(640, 1058), P(574, 1036)]; both_(lambda s: cut(gr, bevel(plate(pn, 1.6, s*13.6), .5, 1))); tag(gr, 'bake', 'skin', 50)
    for s in (1, -1):
        V = []
        for i in range(11):
            for j in range(26):
                fa, fb = (i+.5)/11, (j+.5)/26; e = lambda k: (pn[0][k]*(1-fa)+pn[1][k]*fa)*(1-fb)+(pn[3][k]*(1-fa)+pn[2][k]*fa)*fb; u, v = e(0), e(1); d = 1.12
                o = mesh([(u-d, -s*12.7, v), (u, -s*12.7, v+d), (u+d, -s*12.7, v), (u, -s*12.7, v-d), (u, -s*13.7, v)], [[0, 1, 4], [1, 2, 4], [2, 3, 4], [3, 0, 4], [3, 2, 1, 0]]); V.append(o)
        act(V[0]); [q.select_set(True) for q in V]; bpy.ops.object.join(); tag(V[0], 'bake', 'skin', 10)
        u, v = P(644, 944); screw(u, v, s, 3, s*13, 'slot', 'steel', 1.2)
    # ---- trigger guard, catch, trigger ----
    tgd = plate([P(724, 852), P(884, 846), P(886, 892), Q(886, 901, 874, 901), P(846, 900), Q(844, 916, 830, 917), P(744, 917), Q(728, 914, 726, 890)], 11, n=8); cut(tgd, plate([P(733, 846), P(838, 846), P(838, 902), Q(836, 909, 826, 910), P(750, 910), Q(735, 908, 733, 888)], 40, n=8)); bevel(tgd, .9, 2); tag(tgd, 'steel')
    mc = plate([P(850, 890), P(882, 884), P(884, 918), Q(880, 934, 866, 936), P(860, 934), Q(866, 914, 850, 906)], 9, n=6); bevel(mc, 1.4, 3); tag(mc, 'steel')
    tr = plate([P(766, 850), P(792, 850), Q(790, 872, 778, 884), Q(772, 896, 790, 904), P(786, 909), Q(752, 904, 760, 878), Q(766, 866, 766, 850)], 7, n=8); bevel(tr, 1.5, 3); tag(tr, 'steel')
    # ---- 30-round ribbed magazine ----
    A = [(416, -36), (430, -132), (527, -208)]; B = [(483, -30), (494, -104), (562, -163)]
    m = strip(A, B, 0, 1, 23.5); bevel(m, 3.4, 4); tag(m, 'steel', 'skin mag', 50)
    for f0, f1 in ((.12, .24), (.36, .48), (.60, .72)): r = strip(A, B, f0, f1, 26.6, .20, .92); bevel(r, 1.7, 3, 25); tag(r, 'steel', 'skin mag', 60)
    r = strip(A, B, .84, .97, 26, 0, .97); bevel(r, 1.4, 3, 25); tag(r, 'steel', 'skin mag', 60)
    r = strip(A, B, -.045, .05, 12, .16, .96); bevel(r, 1.8, 3); tag(r, 'steel', 'mag', 60)
    fp = plate([(523.5, -207.5), (563, -159.5), (567, -162.5), (527, -212.5)], 27.6); bevel(fp, 1.3, 2); tag(fp, 'steel', 'mag'); tag(bevel(strip(A, B, 0, 1, 25.4, .02, .16), 1, 2), 'steel', 'skin mag', 45)
    tag(rod(428, 462, 5.4, -30, 0, 18), 'brass', 'mag'); tag(rod(462, 482, 3.6, -30, 0, 18, ch=2), 'copper', 'mag')   # the top round, seen when the magazine is out
    # ---- handguards with the vent gap between them, and the retainer ----
    lh = plate([P(1153, 746), P(1478, 742), P(1478, 806), P(1440, 822), P(1262, 824), Q(1232, 826, 1212, 840), Q(1176, 856, 1160, 834), P(1153, 826)], 40, n=12); bevel(lh, 12, 6, 30); sculpt(lh, 1.4, 5)
    cut(lh, rod(500, 720, 9.4, 0), *[bevel(slot(P(a, 0)[0], P(b, 0)[0], P(0, 742)[1], 6.4, 90), 1.2, 2) for a, b in ((1268, 1332), (1362, 1436))]); mod(lh, 'DECIMATE', ratio=min(1, 3200/(len(lh.data.polygons)*2))); tag(lh, 'akwood', 'skin', 55)
    uh = plate([P(1250, 742), P(1470, 742), P(1470, 684), P(1254, 680), P(1250, 690)], 34); bevel(uh, 10, 5, 30); sculpt(uh, 1.3, 9); mod(uh, 'DECIMATE', ratio=min(1, 2600/(len(uh.data.polygons)*2)))
    cut(uh, *[bevel(slot(P(a, 0)[0], P(b, 0)[0], P(0, 742)[1], 6.4, 90), 1.2, 2) for a, b in ((1268, 1332), (1362, 1436))]); tag(uh, 'akwood', 'skin', 60)
    rt = plate([P(1466, 681), P(1482, 684), P(1484, 806), P(1466, 812)], 35); bevel(rt, 4.5, 4, 40); tag(rt, 'steel', '', 50); tag(ring([[P(1236, 0)[0], 14], [P(1252, 0)[0], 14]], P(0, 712)[1], 0, 36), 'steel')
    # ---- rear sight block with its tangent leaf ----
    rs = plate([P(1088, 748), P(1092, 686), P(1168, 684), P(1192, 672), P(1226, 672), Q(1236, 676, 1234, 700), P(1232, 748)], 24, n=6); bevel(rs, 2.4, 3); u, v = P(1216, 686); cut(rs, box(P(1092, 0)[0], P(1190, 0)[0], P(0, 694)[1], 60, 14)); tag(rs, 'steel', '', 40)
    both_(lambda s: screw(u, v, s, 4.2, s*11.8, 'pin', 'steel', 1.2)); lf = plate([P(1078, 662), P(1078, 676), P(1210, 682), P(1210, 674), P(1096, 668), P(1090, 661)], 13); cut(lf, box(P(1070, 0)[0], P(1086, 0)[0], P(0, 668)[1], 70, 2.6))
    for k in range(11): both_(lambda s: cut(lf, box(P(1112+k*7, 0)[0], P(1112+k*7, 0)[0]+1.3, 30, 60, 2.2, s*6.6)))
    bevel(lf, .4); tag(lf, 'worn'); sb = plate([P(1088, 662), P(1108, 662), P(1108, 682), P(1088, 682)], 18); bevel(sb, 1.6, 3); tag(sb, 'steel'); both_(lambda s: tag(knurl(*sorted((s*8.6, s*12)), 4, 10, P(0, 672)[1], 0, 'x', P(1098, 0)[0], .5), 'steel'))
    # ---- gas tube with vents, sloped gas block, barrel, cleaning rod ----
    gv = P(0, 712)[1]; gt = ring([[P(1480, 0)[0], 9.4], [P(1484, 0)[0], 10.2], [P(1604, 0)[0], 10.2], [P(1606, 0)[0], 9.4]], gv, 0, 36)
    for k in range(4): cut(gt, ring([[-20, 1.7], [20, 1.7]], P(0, 705)[1], 0, 14, 'x', P(1536+k*17, 0)[0]))
    tag(gt, 'steel', '', 40); both_(lambda s: tag(bevel(box(P(1486, 0)[0], P(1520, 0)[0], gv-3, gv+3, 2, s*10), .8), 'steel'))
    gb = plate([P(1598, 736), P(1600, 691), P(1652, 691), Q(1660, 734, 1704, 744), P(1704, 784), P(1628, 786), P(1628, 742)], 21, n=10); bevel(gb, 5, 5, 30); tag(gb, 'steel', '', 50); u, v = P(1666, 765); both_(lambda s: screw(u, v, s, 2.2, s*10, 'pin', 'worn', .9))
    tag(ring([[P(1150, 0)[0], 9.6], [P(1478, 0)[0], 9.4], [P(1700, 0)[0], 8.3], [P(1826, 0)[0], 8]], 0, 0, 40), 'blued', '', 40); tag(bevel(rod(P(1478, 0)[0], P(1496, 0)[0], 11.4), .8), 'steel')
    rv = P(0, 797)[1]; tag(rod(P(1480, 0)[0], P(1862, 0)[0], 2.5, rv, 0, 18), 'steel'); tag(rod(P(1852, 0)[0], P(1876, 0)[0], 3.7, rv, 0, 20), 'steel')
    for x in (1642, 1860): l = plate([P(x-10, 778), P(x+10, 778), P(x+8, 806), P(x-8, 806)], 8); cut(l, rod(500, 900, 2.6, rv, 0, 16)); bevel(l, .8, 2); tag(l, 'steel')
    # ---- front sight: collar, leaning triangle with its eye, two protective ears and the post ----
    tag(ring([[P(1826, 0)[0], 10.4], [P(1829, 0)[0], 11.4], [P(1884, 0)[0], 11.4], [P(1887, 0)[0], 10.4]], 0, 0, 40), 'steel', '', 40)
    fs = plate([P(1816, 752), P(1844, 676), P(1888, 676), P(1886, 752)], 13); cut(fs, plate([P(1838, 733), Q(1838, 727, 1848, 714), P(1866, 714), Q(1878, 716, 1876, 726), Q(1874, 736, 1860, 735)], 60, n=6)); bevel(fs, 1.8, 3); tag(fs, 'steel', '', 40)
    both_(lambda s: tag(bevel(plate([P(1842, 700), P(1850, 662), Q(1853, 655, 1862, 655), P(1880, 657), Q(1892, 659, 1890, 670), P(1886, 700)], 3.2, s*7.4, n=6), 1, 2), 'steel'))
    u = P(1868, 0)[0]; tag(rod(P(0, 690)[1], P(0, 662)[1], 1.5, 0, 0, 14, 'v', u), 'steel'); tag(rod(P(0, 690)[1], P(0, 676)[1], 3.4, 0, 0, 16, 'v', u), 'worn')
    tag(ring([[P(1884, 0)[0], 10], [P(1889, 0)[0], 10.6], [P(1896, 0)[0], 10.6], [P(1898, 0)[0], 9.4], [P(1902, 0)[0], 9.4], [P(1904, 0)[0], 10.6], [P(1914, 0)[0], 10.4], [P(1918, 0)[0], 8.6], [P(1918, 0)[0], 4.6], [P(1905, 0)[0], 4.2]], 0, 0, 40), 'steel', '', 34); tag(rod(P(1890, 0)[0], P(1912, 0)[0], 4.1), 'hole')
SPEC = dict(u0=400, muzzle=891)
