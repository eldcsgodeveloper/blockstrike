from gunlib import *
def build():
    # collapsible stock on its buffer tube
    st = plate([[7, 32], [18, 35], [172, 21], [182, 14], [180, -10], [150, -17], [128, -25], [60, -66], [42, -78], [18, -82], [7, -82]], 38, n=10); cut(st, plate([[64, -12], [122, -12], [112, -22], [62, -52]], 80)); bevel(st, 6.5, 4, 30); tag(st, 'poly', 'skin', 50)
    tag(ring([[60, 20.4], [64, 22], [168, 21.4], [180, 18.4], [184, 17]], 4, 0, 40), 'poly', 'skin', 40)
    for k in range(5): both(lambda s: tag(bevel(box(20+k*7, 23.4+k*7, -66+k*5, 22-k*1, 2, s*19), .7), 'poly', 'skin'))
    pd = plate([[-1, 33], [7, 34], [7, -83], [-1, -80], ['q', -3, -20, -1, 33]], 40); bevel(pd, 3, 3)
    for k in range(14): cut(pd, box(-8, -.6, -74+k*7.6, -71.6+k*7.6, 60))
    tag(pd, 'rubber'); tag(bevel(plate([[96, -22], [146, -14], [146, -20], [100, -30]], 14), 1.5), 'poly')   # release lever
    bt = ring([[160, 14.4], [254, 14.6]], 4, 0, 40); 
    for k in range(4): cut(bt, rod(-30, -11, 3, 0, 0, 16, 'v', 192+k*14))
    tag(bt, 'anod'); nt_ = knurl(240, 247, 19, 9, 4, 0, 'u', 0, 1.6); tag(nt_, 'steel'); tag(bevel(plate([[247, 24], [252, 24], [252, -20], [247, -16]], 30), 1), 'anod')
    # lower receiver
    lo = plate([[252, 1], [420, 1], [427, -4], [427, -14], [421, -66], [349, -66], [345, -42], [330, -37], [300, -37], [262, -31], [252, -15]], 22.5); bevel(lo, 2.6, 3); mw = plate([[344, -2], [427, -2], [427, -14], [421, -67], [348, -67], [344, -40]], 27); bevel(mw, 3, 3); add(lo, mw)
    both(lambda s: cut(lo, bevel(plate([[356, -14], [414, -14], [411, -56], [360, -56]], 2, s*14), .8)))
    cut(lo, box(355, 415, -80, -20, 21)); bevel(lo, .5, 2, 45); tag(lo, 'anod', 'skin', 40)
    fl = plate([[346, -70], [424, -70], [422, -63], [347, -63]], 30); cut(fl, box(354, 416, -90, 0, 22)); bevel(fl, 1.8, 3); tag(fl, 'anod', 'skin')   # flared well
    # upper receiver: round forging on flat sides, ejection port, brass deflector, forward assist
    up = box(251, 470, 1.4, 14, 23); bevel(up, 1.5, 2); add(up, rod(250, 469, 12.4, 10.6, 0, 44, ch=1.2), box(262, 466, 14, 22.6, 17))
    cut(up, box(352, 424, 3.5, 16.5, 12, 11)); bevel(up, .5, 2, 45); tag(up, 'anod', 'skin', 45)
    df = plate([[334, 3], [350, 3], [350, 18], ['q', 338, 16, 334, 3]], 7, 13.5); bevel(df, 2.4, 3); tag(df, 'anod', 'skin')
    tag(rod(350, 426, 7.4, 9.5, 3.4), 'stainless', 'slide'); tag(bevel(box(404, 422, 5, 14, 3, 10.2), 1), 'worn', 'slide')     # bolt carrier
    cv = box(353, 423, -10.5, 2.6, 1.6, 14); bevel(cv, .5); tag(cv, 'steel'); tag(rod(350, 427, 1.7, 2.6, 14), 'steel'); tag(bevel(box(366, 410, -7, -1, 1, 15), .4), 'steel')   # dust cover hanging open
    fa = rod(276, 304, 6.6, 8, 15.5, 28); tag(fa, 'anod'); tag(knurl(268, 276, 7.6, 14, 8, 15.5, 'u', 0, .6), 'steel')
    tag(bevel(plate([[290, 1.5], [312, 1.5], [308, 15], [292, 15]], 9, 12), 2.5, 3), 'anod', 'skin')
    rl = box(258, 468, 21.5, 29, 21.2)
    for k in range(20): cut(rl, box(264+k*10, 269.2+k*10, 26, 40, 40))
    both(lambda s: cut(rl, plate([[250, 23.2], [480, 23.2], [480, 26], [250, 26]], 3, s*11.4))); bevel(rl, .5, 1, 40); tag(rl, 'anod')
    ck = plate([[240, 13], [262, 13], [262, 22], [240, 22]], 15); add(ck, box(240, 250, 14, 21.5, 38)); 
    for k in range(4): both(lambda s: cut(ck, box(239, 240.8, 10, 30, 1.2, s*(12+k*2))))
    bevel(ck, 1.4, 3); tag(ck, 'steel'); tag(bevel(box(242, 256, 15, 21, 5, -20.5), 1.2), 'steel')
    # controls and pins on both sides
    both(lambda s: [screw(268, -8, s, 4.2, s*11, 'pin', 'steel', 1.5), screw(428-6, -8, s, 4.2, s*13, 'pin', 'steel', 1.5), screw(318, -18, s, 2.7, s*11.2, 'pin', 'steel', .8), screw(332, -12, s, 2.7, s*11.2, 'pin', 'steel', .8), screw(289, -15, s, 5, s*11.2, 'pin', 'steel', 1.6)])
    sl = plate([[285, -11.5], [289, -10], [310, -13], [311, -17], [290, -20], [285, -18]], 3, -14); bevel(sl, 1); tag(sl, 'steel')
    bc = plate([[338, -2], [350, -2], [351, -14], [346, -31], [338, -31], [340, -14]], 3, -14); bevel(bc, .9); tag(bc, 'steel')       # bolt catch
    mb = ring([[13, 6], [17, 5.6]], -24, 0, 24, 'x', 340); 
    tag(mb, 'steel'); fn = plate([[326, -14], [352, -14], [352, -36], [326, -33]], 3, 12.4); cut(fn, rod(0, 40, 7, -24, 0, 24, 'x', 340)); bevel(fn, .8); tag(fn, 'anod', 'skin')
    # grip and trigger
    gr = plate([[268, -31], [308, -35], ['q', 301, -62, 304, -72], [300, -76], ['q', 298, -110, 296, -134], ['q', 290, -145, 268, -143], ['q', 257, -140, 255, -128], ['q', 262, -84, 260, -46]], 29, n=12); bevel(gr, 8.5, 5, 30)
    for k in range(10): both(lambda s: cut(gr, box(262-k*.7, 294-k*.4, -72-k*5.6, -70.4-k*5.6, 1.6, s*14.8)))
    tag(gr, 'poly', '', 50)
    tg = plate([[302, -35], [350, -37], [350, -45], ['q', 332, -58, 304, -50]], 9); cut(tg, plate([[307, -33], [346, -33], [346, -43], ['q', 330, -54, 307, -47]], 20)); bevel(tg, .9); tag(tg, 'anod')
    tr = plate([[316, -35], [324, -35], ['q', 323, -46, 317, -53], ['q', 314, -55, 311, -53], ['q', 318, -45, 316, -35]], 6.5); bevel(tr, 1.4, 3); tag(tr, 'steel')
    # aluminium magazine with pressed ribs
    mg = plate([[354, -26], [416, -26], [416, -50], ['q', 423, -140, 437, -204], [383, -212], ['q', 369, -130, 354, -50]], 20.8, n=14); bevel(mg, 2.6, 3); tag(mg, 'anod', 'skin mag', 40)
    for f in (.22, .5, .78):
        a = lambda y: 354+(y*y*29)*.9+y*2; L = [(a(t)+f*(62-t*7)-2.6, -72-t*122-(1-f)*t*4) for t in np.linspace(0, 1, 12)]; r = plate(L+[(p+5.2, q) for p, q in L[::-1]], 22.4); bevel(r, 1.1, 2, 25); tag(r, 'anod', 'skin mag', 50)
    fp = plate([[380, -210], [440, -202], [441.5, -207], [381, -216]], 25); bevel(fp, 1.4); tag(fp, 'steel', 'mag'); tag(rod(358, 396, 4.7, -22, 0, 18), 'brass', 'mag'); tag(rod(396, 414, 2.9, -22, 0, 18, ch=2), 'copper', 'mag')
    # front end, to the real carbine's proportions: welded spring and slip ring, two-piece ribbed handguard with a seam along each side,
    # steel cap, forged sight tower with its two clamps, stepped barrel, and a quick-detach suppressor on its flash hider
    tag(ring([[462, 17.5], [463, 20], [470, 20], [471, 17.5]], 4, 0, 48), 'steel')
    for k in range(3): tag(ring([[471+k*3.1, 18.5], [472.3+k*3.1, 20.4], [473.6+k*3.1, 18.5]], 4, 0, 40), 'steel')
    tag(ring([[480, 19], [481, 23], [486, 29.4], [488, 30.6], [493, 30.6], [494.5, 29.6], [494.5, 22]], 4, 0, 56), 'anod', '', 30)
    R = lambda u: 28.6-2.6*(u-493)/178                                    # it tapers towards the muzzle
    P = [[493, 26.0]]
    for k in range(10):
        u = 497+k*16.6; P += [[u, R(u)-1.5], [u+1.6, R(u)-.35], [u+3.2, R(u)], [u+9.6, R(u)], [u+11.2, R(u)-.35], [u+12.8, R(u)-1.5]]
    P += [[664, 24.6], [668, 25.4], [671, 25], [671, 20]]; hg = ring(P, 4, 0, 72); hg.data.transform(Matrix.Translation((0, 0, 4)) @ Matrix.Diagonal((1, .93, 1.03, 1)) @ Matrix.Translation((0, 0, -4)))
    for k in range(8):
        for q in (0, 180): cut(hg, move(rod(18, 40, 3.3, 0, 0, 20, 'v', 512+k*18.6), v=4, rot=(q, 0, 0), at=(0, 4, 0)))
    both(lambda s: cut(hg, box(490, 673, 3.45, 4.55, 5, s*27)))            # where the two halves meet
    tag(hg, 'poly', 'skin', 34); tag(rod(492, 670, 20.5, 4), 'hole'); tag(rod(494, 668, 22.6, 4, 0, 40), 'alu' if 'alu' in COL else 'stainless')
    tag(bevel(ring([[671, 19], [671, 25.6], [673.6, 25.6], [673.6, 19]], 4, 0, 56), .5, 2), 'steel')
    # sight tower: a tapered A-frame with a protected post, on two clamp rings pinned from the side
    fs = plate([[676, 6], [712, 6], ['q', 706, 34, 702.5, 50], [702, 55], [688.5, 55], [688, 50], ['q', 683, 30, 676, 12]], 13.5, n=10); cut(fs, plate([[686, 15], [704, 15], ['q', 699.5, 34, 698, 46], [692, 46], ['q', 689.5, 32, 686, 15]], 40)); bevel(fs, 2.2, 3)
    add(fs, ring([[675, 11], [676, 13.2], [685, 13.2], [686, 11.6], [701, 11.6], [702, 13.2], [711, 13.2], [712, 11]], 0, 0, 44)); tag(fs, 'steel', '', 40)
    both(lambda s: tag(bevel(plate([[687.5, 52], [703, 52], ['q', 705.5, 62, 701, 67.5], [697, 68.5], [692, 67], ['q', 686, 61, 687.5, 52]], 2.6, s*5.6), .8, 2), 'steel'))
    tag(rod(48, 63, 1.35, 0, 0, 14, 'v', 695.2), 'steel'); tag(knurl(50, 53.4, 3.4, 10, 0, 0, 'v', 695.2, .5), 'steel')
    both(lambda s: [screw(680.5, -9.4, s, 1.9, s*7.4, 'pin', 'worn', .7), screw(706.5, -9.4, s, 1.9, s*7.4, 'pin', 'worn', .7)])
    lg = plate([[684, -11], [704, -11], [704, -21], [699, -21], [697.5, -17], [690, -17], [688.5, -21], [684, -21]], 11.5); bevel(lg, .9, 2); tag(lg, 'steel')                      # bayonet lug
    sw = ring([[-2, 7], [2, 7]], -26, 0, 26, 'x', 678); cut(sw, ring([[-4, 4.6], [4, 4.6]], -26, 0, 22, 'x', 678)); tag(sw, 'steel'); tag(rod(660, 678, 2.5, 21, 0, 16), 'stainless')
    # barrel: heavy, then turned down where the grenade launcher clamps, then heavy again
    tag(ring([[671, 9], [724, 9.5], [725, 9.5], [727.5, 7.7], [763, 7.7], [765.5, 9.5], [795, 9.5], [797, 8.6], [812, 8.6]], 0, 0, 44), 'blued', '', 34)
    tag(ring([[789, 10.2], [789.8, 11.2], [797, 11.2], [797.8, 10.2]], 0, 0, 40), 'steel'); tag(ring([[798, 10], [799, 11], [814, 11], [815, 10]], 0, 0, 6), 'steel')
    # suppressor: rear mount with its locking gate, body, front cap with wrench cuts
    rm = ring([[810, 12], [811.5, 15.4], [829, 15.4], [830, 14.6], [831.4, 14.6], [832.4, 18.4], [833, 19]], 0, 0, 60)
    for k in range(12): cut(rm, rod(809, 826, 1.5, 15.9*math.sin(k*math.pi/6), 15.9*math.cos(k*math.pi/6), 12))
    tag(rm, 'steel', '', 34); gt = plate([[812, 13], [830, 13], [833, 17], [833, 20.6], [826, 20.6], [812, 17]], 9); bevel(gt, 1.1, 2); tag(gt, 'steel'); tag(rod(-7, 7, 1.6, 17, 0, 14, 'x', 829), 'worn')
    sp = ring([[832.5, 17], [834, 19], [838, 19], [838.8, 18.3], [841, 18.3], [841.8, 19], [979, 19], [979.8, 18.3], [982, 18.3], [982.8, 19], [994, 19], [998.6, 17], [1000, 15], [1000, 6.4], [994, 5]], 0, 0, 72)
    for k in range(6): a = k*math.pi/3+.5; cut(sp, rod(985.5, 1003, 3, 20*math.sin(a), 20*math.cos(a), 18))
    tag(sp, 'anod', 'skin', 28); tag(rod(975, 996, 4.6), 'hole')
    for k in range(6): a = k*math.pi/3; tag(ring([[999, 1.9], [1000.5, 1.7]], 10.8*math.sin(a), 10.8*math.cos(a), 12), 'hole')
    # folded-down back-up rear sight
    tag(bevel(box(266, 290, 28, 34, 23), 1.4), 'anod'); tag(bevel(box(270, 300, 33, 37.4, 13), 1.4), 'steel'); both(lambda s: screw(274, 32, s, 4, s*11, 'slot', 'steel', 2))
SPEC = dict(u0=380, muzzle=1000)
