from gunlib import *
def build():
    # green moulded chassis skins, bolted through, with the thumbhole
    P = [[8, 34], [20, 37], [118, 35.5], ['q', 130, 32, 150, 31.5], [222, 31], ['q', 250, 29, 268, 10], ['q', 284, -10, 312, -18], [340, -19], [700, -14], ['q', 717, -15, 716, -30], ['q', 714, -46, 690, -49.5], [382, -60], [346, -48], ['q', 336, -46, 334, -58], ['q', 325, -118, 334, -150], ['q', 306, -166, 282, -151], ['q', 268, -112, 254, -84], ['q', 246, -67, 226, -70], [120, -87], ['q', 60, -106, 24, -119], [8, -121]]
    # two moulded shells: slim at the wrist and the grip, full at the forend and the butt, with a joint along the middle
    st = plate(P, 47, n=16); hole = plate([[202, -8], ['q', 232, -5, 250, -26], ['q', 256, -40, 247, -54], ['q', 226, -61, 202, -59], ['q', 190, -34, 202, -8]], 90, n=16); cut(st, hole); bevel(st, 10, 7, 34)
    dice(st, list(range(120, 380, 10))+[60, 420, 500, 600, 680]); diceV(st, range(-140, 30, 12))
    grip = lambda u, v: ease(228, 262, u)*(1-ease(336, 372, u))
    wide = lambda u, v: (1-.10*math.exp(-((u-80)/70)**2)*ease(-110, -40, v))*(1-grip(u, v)*(.20+.10*ease(-60, -140, v)))*(1-.06*ease(600, 716, u))
    narrow(st, wide); half = lambda u, v: 23.5*wide(u, v)
    cut(st, box(296, 562, -16, 60, 37), rod(540, 760, 17.4, -1, 0, 40, ch=.1)); cut(st, box(414, 494, -90, -10, 32))
    cut(st, box(-20, 292, 24, 60, .9), box(-20, 420, -190, -44, .9), box(495, 760, -70, -40, .9)) # the joint
    both(lambda s: [cut(st, bevel(slot(398, 522, -36, 14, 6, s*24.4), 2, 3)), cut(st, bevel(slot(546, 692, -32.5, 14, 6, s*23.6), 2, 3))])
    both(lambda s: [cut(st, bevel(plate([[22, 22], [104, 22], [112, 14], [112, -62], [100, -72], [22, -96]], 2.4, s*22.6), 1, 2))])
    both(lambda s: cut(st, *[bevel(slot(30, 96, 8-k*13, 5, 4, s*21.6), .8, 2) for k in range(5)]))
    both(lambda s: cut(st, bevel(plate([[283, -78], [322, -78], ['q', 318, -112, 322, -141], ['q', 306, -148, 291, -142], ['q', 284, -110, 283, -78]], 2.2, s*half(300, -110)), .8, 2)))
    cut(st, bevel(slot(116, 140, -74, 7, 90), 1.2, 2)); tag(st, 'green', 'skin', 46)
    for a in range(11):
        for b in range(6):
            u, v = 290+b*5.4+(a % 2)*2.7, -84-a*5.2
            if u < 319: both(lambda s: tag(ring([[0, 1.5], [.5, 1.2], [.9, .5]] if s > 0 else [[-.9, .5], [-.5, 1.2], [0, 1.5]], v, s*(half(u, v)-1.3), 6, 'x', u), 'green', 'skin', 60))
    sp = plate([[4, 34], [9, 34], [9, -121], [4, -121]], 47); bevel(sp, 1.4); tag(sp, 'poly'); pd = plate([[-15, 32], [5, 34], [5, -121], [-13, -118], ['q', -17, -40, -15, 32]], 47); bevel(pd, 6, 4)
    for k in range(9): both(lambda s: cut(pd, box(-9, 1, -100+k*14.4, -94+k*14.4, 3, s*23.4)))
    tag(pd, 'rubber', '', 50)
    for u, v in ((40, 16), (40, -96), (180, 14), (296, -134), (372, -50), (536, -52), (690, -40), (352, -28), (250, -6 if 0 else 14)): both(lambda s: [screw(u, v, s, 4.6, s*(half(u, v)-(2.2 if u < 60 else 2.0 if u == 296 else .9)), 'hex', 'steel', 1)])
    ck = plate([[58, 31], [198, 31], ['q', 199, 42, 188, 45], ['q', 176, 49.5, 158, 49.5], [92, 49.5], ['q', 66, 49, 58, 40]], 39, n=10); bevel(ck, 9, 7)
    both(lambda s: [cut(ck, bevel(slot(80+q*22, 92+q*22, 39, 3, 3, s*19.6), .5, 1)) for q in range(5)]); tag(ck, 'green', 'skin', 50); both(lambda s: tag(knurl(*sorted((s*18, s*25)), 7.4, 16, 20, 0, 'x', 128, .6), 'steel'))
    both(lambda s: tag(rod(*sorted((s*24.6, s*25.6)), 4.4, 20, 0, 24, 'x', 128, .3), 'worn'))
    for u, v in ((62, -101), (704, -45)): sw = ring([[-1.6, 8], [1.6, 8]], v-7, 0, 32, 'x', u); cut(sw, ring([[-4, 5.4], [4, 5.4]], v-7, 0, 28, 'x', u)); tag(sw, 'steel'); tag(rod(v-2, v+6, 3, 0, 0, 16, 'v', u), 'steel')
    # action: flat-sided receiver, ejection port, bolt
    ac = plate([[300, -20], [560, -20], [560, 18], ['q', 558, 27, 550, 28], [312, 28], ['q', 302, 27, 300, 18]], 34); bevel(ac, 6.5, 4, 40)
    engrave(ac, 'BLOCK STRIKE  LR-338', 430, 6, 4.4, -1, 17, .4); engrave(ac, 'CAL .338 MAG   SER 0715', 430, -2.4, 3.4, -1, 17, .4); cut(ac, rod(280, 520, 11, 0, 0, 32, ch=.1), box(404, 486, 2, 22, 30, 16), box(326, 341, -14, 40, 30, 20)); bevel(ac, .5, 2, 45); tag(ac, 'steel', '', 40)
    tag(rod(296, 496, 10.4), 'stainless', 'bolt'); sh = ring([[264, 7], [266, 11], [276, 13], [298, 13.4], [301, 12.6]], 0, 0, 36); tag(sh, 'steel', 'bolt'); tag(rod(259, 267, 4), 'steel', 'bolt')
    arm = rod(8, 48, 4.8, 0, 0, 20, 'x', 333); move(arm, rot=(0, 0, 28), at=(0, 0, 0)); tag(arm, 'steel', 'bolt')
    kn = ring([[42, 4.8], [46, 8], [50, 10.6], [51, 10.2], [52, 11.2], [53.4, 10.8], [54.4, 11.8], [55.8, 11.3], [56.8, 12.2], [62, 12.4], [70, 10.6], [75, 5.8], [76, .5]], 0, 0, 40, 'x', 333); move(kn, rot=(0, 0, 28), at=(0, 0, 0)); tag(kn, 'poly', 'bolt', 60)
    sf = plate([[300, 8], [318, 8], [320, 14], [302, 16]], 4, -18.4); bevel(sf, 1.2); tag(sf, 'steel')
    rl = box(312, 556, 26, 35, 21.2)
    for k in range(24): cut(rl, box(318+k*10, 323.2+k*10, 32, 60, 40))
    both(lambda s: cut(rl, plate([[300, 29], [570, 29], [570, 32], [300, 32]], 3, s*11.4))); bevel(rl, .5, 1, 40); tag(rl, 'anod')
    # magazine, guard, trigger
    mg = plate([[419, -20], [489, -20], [489, -94], ['q', 488, -99, 484, -99], [424, -99], ['q', 419, -99, 419, -94]], 29); bevel(mg, 3, 3); both(lambda s: [cut(mg, bevel(slot(430+0, 478, -66-k*9, 3, 2, s*14.8), .5, 1)) for k in range(3)]); tag(mg, 'steel', 'mag'); tag(rod(424, 466, 5.9, -15, 0, 18), 'brass', 'mag'); tag(rod(466, 487, 4, -15, 0, 18, ch=2), 'copper', 'mag'); tag(bevel(box(416, 492, -104, -97, 31), 2, 3), 'poly', 'mag')
    tg = plate([[342, -46], [408, -50], [408, -56], ['q', 384, -80, 350, -69], ['q', 343, -64, 342, -46]], 11, n=10); cut(tg, plate([[348, -40], [402, -40], [402, -55], ['q', 380, -75, 352, -65], ['q', 348, -62, 348, -40]], 30, n=10)); bevel(tg, 1.2); tag(tg, 'steel'); tag(bevel(box(407, 415, -74, -48, 12), 1.6), 'steel')
    tr = plate([[368, -44], [377, -44], ['q', 376, -58, 369, -67], ['q', 366, -69, 362, -67], ['q', 370, -56, 368, -44]], 7); bevel(tr, 1.5, 3); tag(tr, 'steel')
    # heavy barrel with its three-port brake
    ba = ring([[556, 15], [558, 16.4], [604, 16.4], [640, 15.2], [700, 14.2], [1172, 11.4], [1180, 11.4]], 0, 0, 72)
    for k in range(6): # fluted: lighter and quicker to cool
        a = k*math.pi/3+math.pi/6; f = rod(742, 1128, 4.6, 0, 0, 20, 'u', 0, 3); f.data.transform(Matrix.Rotation(math.radians(-.32), 4, 'Y')); f.data.transform(Matrix.Translation((0, 0, 16.7-(935*math.sin(math.radians(.32)))*1+0))); f.data.transform(Matrix.Rotation(a, 4, 'X')); cut(ba, f)
    engrave(ba, '.338', 640, 0, 4, -1, 14.6, 1.0); tag(ba, 'blued', '', 30)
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
