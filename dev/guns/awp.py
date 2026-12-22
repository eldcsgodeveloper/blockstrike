from gunlib import *
def build():
    # green moulded chassis skins, bolted through, with the thumbhole
    P = [[8, 34], [20, 37], [118, 35], [122, 31], [226, 31], ['q', 250, 28, 262, 12], [330, -20], [700, -14], ['q', 716, -14, 714, -30], [698, -50], [382, -60], [346, -48], [336, -44], ['q', 322, -120, 331, -152], ['q', 304, -165, 284, -152], ['q', 262, -92, 248, -66], [120, -86], [24, -120], [8, -121]]
    st = plate(P, 46, n=14); cut(st, plate([[204, -6], ['q', 238, -4, 251, -28], [252, -52], ['q', 230, -64, 200, -62], ['q', 188, -32, 204, -6]], 90, n=14)); bevel(st, 9, 5, 34)
    cut(st, box(296, 562, -16, 60, 37), rod(540, 760, 17.4, -1, 0, 40, ch=.1))
    both(lambda s: [cut(st, bevel(slot(400, 520, -36, 13, 4, s*23.4), 1.4, 2)), cut(st, bevel(slot(545, 690, -33, 13, 4, s*23.4), 1.4, 2)), cut(st, box(22, 342, -72.4, -71, 2, s*23.4)) if 0 else None])
    for k in range(9): both(lambda s: cut(st, box(272+k*.6, 322-k*.6, -84-k*7, -82-k*7, 2, s*23.4)))
    cut(st, box(414, 494, -90, -10, 32)); tag(st, 'green', 'skin', 50)
    sp = plate([[4, 34], [9, 34], [9, -121], [4, -121]], 47); bevel(sp, 1.4); tag(sp, 'poly'); pd = plate([[-15, 32], [5, 34], [5, -121], [-13, -118], ['q', -17, -40, -15, 32]], 47); bevel(pd, 6, 4)
    for k in range(9): both(lambda s: cut(pd, box(-9, 1, -100+k*14.4, -94+k*14.4, 3, s*23.4)))
    tag(pd, 'rubber', '', 50)
    for u, v in ((40, 10), (40, -96), (180, 14), (296, -134), (372, -50), (536, -52), (690, -40), (352, -28), (250, -6 if 0 else 14)): both(lambda s: [screw(u, v, s, 4.6, s*22.6, 'hex', 'steel', 1)])
    ck = plate([[60, 30], [196, 30], [192, 44], ['q', 180, 49, 160, 49], [90, 49], ['q', 66, 48, 60, 42]], 38, n=8); bevel(ck, 8, 5); tag(ck, 'green', 'skin', 50); both(lambda s: tag(knurl(*sorted((s*19, s*25)), 7, 12, 20, 0, 'x', 128, .6), 'steel'))
    # action: flat-sided receiver, ejection port, bolt
    ac = plate([[300, -20], [560, -20], [560, 18], ['q', 558, 27, 550, 28], [312, 28], ['q', 302, 27, 300, 18]], 34); bevel(ac, 6.5, 4, 40)
    cut(ac, rod(280, 520, 11, 0, 0, 32, ch=.1), box(404, 486, 2, 22, 30, 16), box(326, 341, -14, 40, 30, 20)); bevel(ac, .5, 2, 45); tag(ac, 'steel', '', 40)
    tag(rod(296, 496, 10.4), 'stainless', 'bolt'); sh = ring([[264, 7], [266, 11], [276, 13], [298, 13.4], [301, 12.6]], 0, 0, 36); tag(sh, 'steel', 'bolt'); tag(rod(259, 267, 4), 'steel', 'bolt')
    arm = rod(8, 48, 4.8, 0, 0, 20, 'x', 333); move(arm, rot=(0, 0, 28), at=(0, 0, 0)); tag(arm, 'steel', 'bolt')
    kn = ring([[42, 4.8], [46, 8], [53, 11.4], [62, 12.2], [70, 10.4], [75, 5.6], [76, .5]], 0, 0, 32, 'x', 333); move(kn, rot=(0, 0, 28), at=(0, 0, 0)); tag(kn, 'poly', 'bolt', 60)
    sf = plate([[300, 8], [318, 8], [320, 14], [302, 16]], 4, -18.4); bevel(sf, 1.2); tag(sf, 'steel')
    rl = box(312, 556, 26, 35, 21.2)
    for k in range(24): cut(rl, box(318+k*10, 323.2+k*10, 32, 60, 40))
    both(lambda s: cut(rl, plate([[300, 29], [570, 29], [570, 32], [300, 32]], 3, s*11.4))); bevel(rl, .5, 1, 40); tag(rl, 'anod')
    # magazine, guard, trigger
    mg = plate([[419, -20], [489, -20], [489, -94], ['q', 488, -99, 484, -99], [424, -99], ['q', 419, -99, 419, -94]], 29); bevel(mg, 3, 3); both(lambda s: [cut(mg, bevel(slot(430+0, 478, -66-k*9, 3, 2, s*14.8), .5, 1)) for k in range(3)]); tag(mg, 'steel', 'mag'); tag(rod(424, 466, 5.9, -15, 0, 18), 'brass', 'mag'); tag(rod(466, 487, 4, -15, 0, 18, ch=2), 'copper', 'mag'); tag(bevel(box(416, 492, -104, -97, 31), 2, 3), 'poly', 'mag')
    tg = plate([[342, -46], [408, -50], [408, -56], ['q', 384, -80, 350, -69], ['q', 343, -64, 342, -46]], 11, n=10); cut(tg, plate([[348, -40], [402, -40], [402, -55], ['q', 380, -75, 352, -65], ['q', 348, -62, 348, -40]], 30, n=10)); bevel(tg, 1.2); tag(tg, 'steel'); tag(bevel(box(407, 415, -74, -48, 12), 1.6), 'steel')
    tr = plate([[368, -44], [377, -44], ['q', 376, -58, 369, -67], ['q', 366, -69, 362, -67], ['q', 370, -56, 368, -44]], 7); bevel(tr, 1.5, 3); tag(tr, 'steel')
    # heavy barrel with its three-port brake
    tag(ring([[556, 15], [558, 16.4], [600, 16.4], [700, 13.6], [1170, 11], [1180, 11]], 0, 0, 48), 'blued', '', 30)
    bk = ring([[1176, 11], [1178, 14], [1182, 15.4], [1236, 15.4], [1241, 13], [1241, 6], [1230, 6]], 0, 0, 44)
    for k in range(3): cut(bk, move(box(1190+k*15, 1198+k*15, -9, 9, 60), rot=(0, 0, 0)))
    bevel(bk, .6, 2, 45); tag(bk, 'steel'); tag(rod(1184, 1232, 5.6), 'hole'); tag(rod(1160, 1180, 13), 'steel')
    # scope: same place and size as before, now with real glass seats, diopter ring, turrets and split rings
    C = 85; sc = ring([[270, 18], [270.6, 21.6], [273, 22.6], [300, 23.2], [303, 22.4], [330, 21], [340, 17.4], [346, 15.2], [560, 15.2], [582, 19], [604, 28], [610, 29], [662, 29.4], [664.4, 28.6], [665, 27], [660, 25.6]], C, 0, 56); tag(sc, 'blued', 'skin', 28)
    tag(knurl(306, 318, 23.4, 36, C, 0, 'u', 0, .6), 'rubber'); tag(ring([[271.6, 18], [271.7, .1]], C, 0, 40), 'glass', 'back'); tag(ring([[659, 25.6], [660.6, 14], [661, .1]], C, 0, 44), 'glass')
    tb = sweep([(422, C, 0, 15.2, 15.2, 2), (427, C, 0, 20.5, 20.5, 2.8), (447, C, 0, 21.5, 21.5, 3.2), (467, C, 0, 20.5, 20.5, 2.8), (472, C, 0, 15.2, 15.2, 2)], 44, 4); tag(tb, 'blued', 'skin', 40)
    for ax, s, t in (('v', 1, 26), ('x', 1, 22), ('x', -1, 16)):
        a0 = C+19 if ax == 'v' else 19*s
        def K(a, b, r, n=0, mat='steel', d=.7):
            a, b = sorted((a0+s*a, a0+s*b)); v = 0 if ax == 'v' else C; tag(knurl(a, b, r, n, v, 0, ax, 447, d) if n else rod(a, b, r, v, 0, 40, ax, 447, .6), mat, '', 30)
        K(0, 5, 13); K(5, 9, 14.6); K(9, 9.6, 13.6, 0, 'stainless'); K(9.6, t, 14.2, 30); K(t, t+2, 11.8); K(t+2, t+2.8, 4)
    for u in (372, 530):
        q = ring([[u-12, 21], [u+12, 21]], C, 0, 44); add(q, box(u-12, u+12, 33, C-6, 26)); cut(q, rod(u-20, u+20, 14.9, C, 0, 44, ch=.1), box(u-6, u+6, 42, 58, 50)); both(lambda s: cut(q, box(u-20, u+20, C-.6, C+.6, 12, s*20)))
        both(lambda s: add(q, box(u-11, u+11, C-8, C-.9, 6, s*20.8), box(u-11, u+11, C+.9, C+8, 6, s*20.8))); bevel(q, .8, 2, 40); tag(q, 'anod')
        for s in (-1, 1):
            for d in (-6, 6): tag(rod(C+7, C+10, 2.5, 0, s*21, 14, 'v', u+d), 'steel')
        tag(knurl(12, 20, 7, 6, 32, 0, 'x', u, .5), 'steel'); tag(bevel(box(u-11, u+11, 27, 39, 4, -12.8), 1), 'anod')
    # folded bipod under the forend
    tag(bevel(box(676, 706, -62, -48, 26), 2, 3), 'steel')
    both(lambda s: [tag(rod(560, 690, 4.6, -61, s*13, 20), 'steel'), tag(rod(545, 610, 6, -61, s*13, 24), 'blued'), tag(rod(532, 547, 7.4, -61, s*13, 24, ch=2), 'rubber')])
SPEC = dict(u0=420, muzzle=1240)
