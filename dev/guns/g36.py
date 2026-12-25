# Heckler & Koch G36C, traced from the two halves of the maker's side-on photo (720 mm overall), with a suppressor on its flash hider
from gunlib import *
from g3 import exsec, tube
K = .302
f = lambda x, y: [720-(x-36)*K, (322-y)*K]
r = lambda x, y: [(1195-x)*K, (322-y)*K]
def T(fn, *pts): return [['q', *fn(p[1], p[2]), *fn(p[3], p[4])] if p[0] == 'q' else fn(*p) for p in pts]
V = lambda y: (322-y)*K
def build():
    # ---- receiver: moulded polymer, flat sides under a rounded shoulder ----
    rc = plate(T(f, (787, 237), (782, 204), (1000, 203), (1010, 196), (1225, 196))+T(r, (0, 184), (394, 180), ('q', 402, 181, 402, 190), (402, 452), (350, 452), (268, 372), (128, 362), (124, 480), (0, 480))+T(f, (1220, 420), (880, 396), (866, 394), (848, 354)), 50, n=6)
    cut(rc, exsec([(11, 46), (13, 39.5), (17, 36), (22, 26), (24, 12), (24, -22), (21.5, -32), (17, -60)], 220, 520), op='INTERSECT'); cut(rc, box(400, 462, 6, 24, 14, 20)); bevel(rc, 1.5, 3, 30); engrave(rc, 'BS G36C', 372, 2, 6, -1, 24, .5); engrave(rc, 'CAL 5.56 MM X 45', 372, -6, 4, -1, 24, .5); engrave(rc, 'BS G36C', 340, -8, 6, 1, 24, .5); tag(rc, 'poly', 'skin', 40)
    tag(rod(396, 466, 9, 14, 11, 28), 'bright'); tag(bevel(box(404, 460, 3, 6, 5, 24), 1), 'poly')                          # bolt in the port, brass deflector ledge
    both(lambda s: tag(bevel(box(r(396, 0)[0], r(0, 0)[0], V(214), V(208), 1.4, s*17.4), .4), 'poly', 'skin'))
    # ---- handguard: ventilated top, side rails, overlapping the receiver on a slant ----
    hg = plate(T(f, (160, 398), (166, 342), (205, 214), ('q', 210, 198, 230, 197), (440, 196), (440, 232), (784, 236), (844, 352), (862, 392), (830, 424), (800, 418), (530, 420), (170, 412)), 52, n=8)
    cut(hg, exsec([(9, 39), (15.5, 34), (21, 26), (25.5, 13), (25.5, -9), (22, -18), (16.5, -29), (16.5, -36)], 440, 700), op='INTERSECT'); bevel(hg, 1.8, 3, 26)
    for x1, x2 in ((238, 305), (338, 404), (468, 535), (570, 637)): both(lambda s: cut(hg, move(slot(f(x2, 0)[0], f(x1, 0)[0], 0, 6, 14, 0), v=V(232), x=s*20)))
    for k in range(3): both(lambda s: cut(hg, bevel(slot(f(600+k*80, 0)[0], f(545+k*80, 0)[0], V(408), 4, 6, s*19), .3, 1)))
    cut(hg, rod(440, 700, 11.6, 0, 0, 32, ch=.1)); tag(hg, 'poly', 'skin', 40); tag(rod(460, 664, 14, 14, 0, 24), 'hole'); tag(rod(470, 668, 11.4, 0, 0, 28), 'steel')
    def rail(s):
        a, b = f(514, 0)[0], f(206, 0)[0]; o = plate([[a, V(346)], [b, V(346)], [b, V(278)], [a, V(278)]], 5, s*27.4); bevel(o, 1, 2)
        for k in range(7): cut(o, box(a+15+k*10, a+20.2+k*10, -40, 40, 3.4, s*30))
        tag(o, 'anod'); 
        for q in (a+6, b-6): screw(q, 1, s, 3.2, s*29.6, 'slot', 'steel', .9)
    both(rail)
    # front cap with the gas plug showing, barrel, suppressor with a stepped mount
    fc = plate(T(f, (158, 404), (164, 344), (196, 236), (214, 236), (210, 410)), 34, n=4); bevel(fc, 3, 3); tag(fc, 'poly'); tag(rod(664, 680, 3.6, V(248), 0, 20), 'steel')
    tag(ring([[660, 8.4], [694, 8.4], [695, 9.6], [704, 9.6]], 0, 0, 40), 'blued')
    tag(ring([[690, 12], [691.5, 15], [706, 15], [707, 13.6], [709, 13.6], [711, 17.6]], 0, 0, 56), 'steel', '', 34)
    sp = ring([[709, 15], [711, 17.6], [716, 17.6], [716.8, 16.8], [719, 16.8], [719.8, 17.6], [852, 17.6], [852.8, 16.8], [855, 16.8], [855.8, 17.6], [866, 17.6], [870, 15.6], [871, 13.8], [871, 6], [866, 4.8]], 0, 0, 72)
    for k in range(8): a = k*math.pi/4; cut(sp, rod(860, 874, 2.2, 18.4*math.sin(a), 18.4*math.cos(a), 16))
    tag(sp, 'anod', 'skin', 28); tag(rod(850, 867.5, 4.5), 'hole')
    # sling loop under the front
    lp = plate(T(f, (168, 402), (214, 402), (222, 470), (222, 502), (182, 502), (176, 470)), 9, n=4); cut(lp, rod(-10, 10, 4, V(468), 0, 20, 'x', f(200, 0)[0])); bevel(lp, 1.6, 3); tag(lp, 'poly')
    # ---- carrying handle with its long rail, two sights ----
    ch = plate(T(f, (446, 236), (446, 186), (456, 176), (508, 108), (1225, 108))+T(r, (0, 108), (330, 108), (330, 186), (0, 186))+T(f, (1086, 194), (1006, 150), (866, 150), (828, 178), (786, 178), (742, 148), (602, 148), (546, 196), (546, 236)), 19, n=4)
    bevel(ch, 1.6, 3, 28); both(lambda s: cut(ch, bevel(plate(T(f, (620, 116), (1200, 116), (1200, 138), (620, 138)), 2, s*9.6), .5, 1))); tag(ch, 'poly', 'skin', 40)
    both(lambda s: tag(bevel(plate(T(f, (440, 278), (440, 190), (536, 186), (540, 232), (520, 236), (512, 278)), 6, s*14), 1.4, 3), 'poly', 'skin'))
    a, b = r(168, 0)[0], f(606, 0)[0]; rl = box(a, b, V(112), V(97), 21.2)
    for k in range(int((b-a-4)//10)): cut(rl, box(a+4+k*10, a+9.2+k*10, V(104.5), 90, 40))
    both(lambda s: cut(rl, plate([[a-9, V(108)], [b+9, V(108)], [b+9, V(104)], [a-9, V(104)]], 3, s*11.4))); bevel(rl, .45, 1, 40); tag(rl, 'anod')
    for x, y in ((468, 206), (518, 150)): both(lambda s: screw(f(x, 0)[0], V(y), s, 3.8, s*(17 if y > 180 else 9.5), 'slot', 'steel', 1.4))
    for x, y in ((18, 152), (264, 152)): both(lambda s: screw(r(x, 0)[0], V(y), s, 4.6, s*9.5, 'slot', 'steel', 1.8)); both(lambda s: tag(bevel(box(r(x+18, 0)[0], r(x-18, 0)[0], V(186), V(150), 3, s*10.6), .8), 'poly'))
    fs = plate(T(f, (510, 104), (536, 44), (580, 44), (598, 104)), 15); bevel(fs, 1.6, 3); cut(fs, box(500, 620, V(74), 100, 7.4)); tag(fs, 'steel'); tag(rod(V(98), V(56), 1.3, 0, 0, 12, 'v', f(560, 0)[0]), 'steel')
    rs = plate(T(r, (168, 132), (168, 92), (178, 58), (240, 58), (326, 104), (328, 132)), 25, n=4); bevel(rs, 2, 3); cut(rs, box(r(400, 0)[0], r(100, 0)[0], V(84), 100, 9)); tag(rs, 'steel'); tag(ring([[r(214, 0)[0]-1, 4.4], [r(214, 0)[0]+1, 4.4]], V(74), 0, 24), 'steel'); tag(ring([[r(214, 0)[0]-1.3, 1.6], [r(214, 0)[0]+1.3, 1.6]], V(74), 0, 16), 'hole')
    # ---- cocking lever lying on top of the bolt under the handle ----
    lv = plate(T(f, (640, 228), (640, 208), ('q', 642, 200, 652, 200), (764, 204), (806, 214), (806, 228)), 9); bevel(lv, 1.4, 3); tag(lv, 'poly', 'slide'); both(lambda s: tag(rod(12, 20, 2, V(216), s*0, 12, 'x', f(790, 0)[0]), 'steel', 'slide') if s > 0 else None)
    tag(box(r(20, 0)[0], f(640, 0)[0], V(236), V(216), 13), 'poly')
    # ---- magazine well and the see-through magazine with its rounds ----
    mw = plate(T(f, (878, 396), (1186, 394), (1226, 408), (1224, 582), (926, 518), (862, 432)), 37); bevel(mw, 2.4, 3); cut(mw, plate(T(f, (948, 470), (1160, 520), (1130, 700), (900, 640)), 27.5)); tag(mw, 'poly', 'skin', 40)
    both(lambda s: [screw(f(836, 0)[0], V(386), s, 3.8, s*19, 'pin', 'steel', 1.4), screw(f(896, 0)[0], V(434), s, 3.8, s*18.4, 'pin', 'steel', 1.4), screw(f(1200, 0)[0], V(454), s, 2.8, s*21, 'slot', 'steel', 1)]); both(lambda s: tag(bevel(box(f(1218, 0)[0], f(1124, 0)[0], V(480), V(432), 4, s*19.4), 1.2, 2), 'poly'))
    m = plate(T(f, (944, 460), (1156, 510), (1148, 580), ('q', 1118, 780, 1064, 946), (846, 866), ('q', 910, 690, 928, 524)), 23, n=12); bevel(m, 2.6, 3)
    W1 = lambda s: plate(T(f, (944, 548), (990, 560), ('q', 976, 700, 930, 862), (874, 842), ('q', 926, 690, 944, 548)), 40, 0, n=10); W2 = lambda s: plate(T(f, (1008, 566), (1122, 592), ('q', 1092, 760, 1048, 906), (948, 868), ('q', 992, 700, 1008, 566)), 40, 0, n=10)
    cut(m, W1(0), W2(0)); bevel(m, .5, 1, 50); tag(m, 'poly', 'mag', 40)
    tag(plate(T(f, (944, 548), (1130, 592), ('q', 1096, 770, 1052, 916), (870, 846), ('q', 926, 690, 944, 548)), 2, 0, n=10), 'hole', 'mag')
    for k in range(11):                                                                    # two columns of rounds lying across the magazine
        t = k/10; cx = 1062-t*52-t*t*18; cy = 588+t*212; u1, v1 = f(cx+54, cy+8); u2, v2 = f(cx-58, cy-18); ang = math.degrees(math.atan2(v2-v1, u2-u1))
        for s in (-1, 1):
            o = rod(0, 34, 4.5, 0, 0, 14, ch=.8); add_ = [o, ring([[34, 4.5], [37.5, 3], [42, 2.9]], 0, 0, 14)]; c = ring([[41, 2.8], [47, 2.2], [53, .5]], 0, 0, 12)
            for q, mt in ((add_[0], 'brass'), (add_[1], 'brass'), (c, 'copper')): move(q, rot=(ang, 0, 0)); move(q, u1, v1-(1.9 if s > 0 else 0), s*5.6); tag(q, mt, 'mag')
    fl = plate(T(f, (842, 866), (1068, 948), (1066, 966), (838, 884)), 28); bevel(fl, 1.8, 3); tag(fl, 'poly', 'mag')
    rp = plate(T(f, (1180, 570), (1206, 576), (1208, 622), (1196, 626)), 12); bevel(rp, 1.2, 2); tag(rp, 'poly')
    # ---- trigger group and grip in one moulding ----
    tg = plate(T(r, (124, 366), (240, 362), ('q', 262, 364, 272, 378), (346, 436), ('q', 316, 448, 318, 486), (452, 726), ('q', 440, 742, 306, 808), ('q', 292, 806, 298, 790), ('q', 290, 740, 206, 560), ('q', 188, 494, 160, 486), (124, 484)), 34, n=8); bevel(tg, 4, 5, 30)
    for p in tg.data.vertices: p.co.y *= np.interp(p.co.z, [-150, -90, -55, -30, -10], [.94, .9, .98, 1.26, 1.3])
    tag(tg, 'poly', 'skin', 46)
    tag(tube(T(f, (1212, 588))+T(r, (0, 590), (106, 602), ('q', 128, 604, 150, 588), (200, 558)), 1.9), 'poly', '', 60); tag(tube(T(f, (1224, 480), (1216, 540), (1214, 588)), 1.9), 'poly', '', 60)
    tr = plate(T(r, (106, 470), (134, 470), ('q', 150, 540, 112, 588), ('q', 100, 594, 96, 586), ('q', 124, 548, 106, 484)), 8, n=10); bevel(tr, 1.5, 3); tag(tr, 'poly')
    def sel(s):
        tag(ring([[20, 8.4], [23.4, 7.8]] if s > 0 else [[-23.4, 7.8], [-20, 8.4]], V(394), 0, 30, 'x', r(176, 0)[0]), 'poly'); a = plate(T(r, (172, 404), (190, 384), (254, 404), (252, 420), (200, 422)), 3.4, s*23.4); bevel(a, 1, 2); tag(a, 'poly')
        for x, y, c in ((232, 378, 'bright'), (232, 436, 'copper'), (262, 436, 'copper')): tag(ring([[20.8, 2], [21.6, 1.8]] if s > 0 else [[-21.6, 1.8], [-20.8, 2]], V(y), 0, 12, 'x', r(x, 0)[0]), c)
        screw(r(334, 0)[0], V(380), s, 5, s*23.6, 'slot', 'steel', 1.6)
    both(sel)
    # ---- folding skeleton stock on its hinge ----
    hi = box(r(440, 0)[0], r(378, 0)[0], V(426), V(262), 42); bevel(hi, 3, 3); both(lambda s: cut(hi, bevel(box(r(436, 0)[0], r(414, 0)[0], V(380), V(320), 6, s*21), .6, 1))); tag(hi, 'poly'); tag(rod(V(440), V(256), 3.6, 0, 22.6, 20, 'v', r(372, 0)[0]), 'steel'); tag(bevel(box(r(406, 0)[0], r(318, 0)[0], V(284), V(262), 10, -21), 1.6, 3), 'poly')
    st = plate(T(r, (404, 188), ('q', 436, 192, 470, 220), ('q', 540, 260, 640, 264), (1128, 266), (1128, 734), (1096, 733), ('q', 1086, 726, 1082, 690), ('q', 1052, 566, 950, 512), ('q', 820, 446, 690, 442), (470, 446), (404, 450)), 31, n=12); bevel(st, 4.6, 5, 28)
    cut(st, bevel(plate(T(r, (540, 326), (676, 324), ('q', 692, 326, 692, 340), (690, 396), ('q', 690, 408, 676, 408), (544, 404), ('q', 530, 404, 530, 392), (530, 340)), 60, n=6), .1, 1), plate(T(r, (728, 298), (1078, 294), (1084, 346), (1058, 396), (1058, 448), (1030, 462), (1022, 492), (1004, 494), (740, 418), ('q', 728, 412, 728, 400)), 60, n=6)); bevel(st, 1.4, 2, 50)
    for p in st.data.vertices: p.co.y *= np.interp(p.co.x, [0, 150, 215, 245], [.86, .8, 1, 1.2])
    tag(st, 'poly', 'skin', 46); both(lambda s: tag(bevel(plate(T(r, (462, 306), ('q', 516, 324, 514, 360), ('q', 508, 392, 474, 398)), 2.4, s*15.6), .7, 2), 'poly')); screw(r(1050, 0)[0], V(478), -1, 4.6, -10, 'pin', 'steel', 1.4)
    pd = plate(T(r, (1130, 266), (1160, 265), ('q', 1184, 268, 1182, 296), ('q', 1172, 420, 1182, 560), (1194, 690), ('q', 1196, 730, 1174, 732), (1130, 733)), 30, n=10); bevel(pd, 5, 4, 28)
    for k in range(9): cut(pd, box(-10, r(1178, 0)[0]+1.2, V(690-k*46), V(682-k*46), 60))
    tag(pd, 'rubber', '', 46)
SPEC = dict(u0=360, muzzle=871)
