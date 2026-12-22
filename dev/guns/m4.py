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
    # handguard with heat-shield vents and ribs, delta ring, front sight, barrel, suppressor
    dr = ring([[466, 17], [468, 27], [477, 27], [484, 31], [487, 31], [488, 27]], 4, 0, 48); tag(dr, 'anod', '', 30)
    P = [[487, 27]]
    for k in range(15): u = 491+k*13.6; P += [[u, 28.4], [u+2, 30], [u+9, 30], [u+11, 28.4]]
    P += [[699, 27], [701, 24]]; hg = ring(P, 4, 0, 56)
    for k in range(7):
        for s in (-1, 1): cut(hg, move(rod(20, 40, 3.6, 0, 0, 18, 'v', 511.5+k*27.2), v=4, rot=(0, 0, s*24), at=(0, 4, 0)))
    tag(hg, 'poly', 'skin', 34); tag(rod(490, 698, 21, 4), 'hole')
    fs = plate([[700, -16], [728, -16], [728, 12], ['q', 722, 40, 718, 52], [706, 52], ['q', 703, 36, 700, 12]], 15, n=8); cut(fs, plate([[708, 14], [721, 14], ['q', 717, 34, 714.5, 45], [710, 45], ['q', 708, 32, 708, 14]], 40)); bevel(fs, 2, 3); tag(fs, 'steel')
    both(lambda s: tag(bevel(plate([[706, 50], [719, 50], ['q', 721, 62, 716, 66], [709, 66], ['q', 704, 62, 706, 50]], 3, s*6.2), .8), 'steel'))
    tag(rod(48, 62, 1.6, 0, 0, 14, 'v', 712.5), 'steel'); both(lambda s: [screw(706, -10, s, 2, s*7.4, 'pin', 'worn', .8), screw(722, -10, s, 2, s*7.4, 'pin', 'worn', .8)])
    tag(ring([[699, 12.6], [700, 13.4], [729, 13.4], [730, 12.4]]), 'steel'); tag(rod(700, 790, 8.6), 'blued')
    bl = ring([[-2.2, 6.4], [2.2, 6.4]], -24, 0, 24, 'x', 712); cut(bl, ring([[-4, 3.4], [4, 3.4]], -24, 0, 20, 'x', 712)); tag(bl, 'steel')
    tag(knurl(784, 802, 14.4, 22, 0, 0, 'u', 0, .6), 'steel')
    sp = ring([[800, 14], [804, 18], [838, 18], [839.5, 17.2], [842.5, 17.2], [844, 18], [952, 18], [953.5, 17.2], [956.5, 17.2], [958, 18], [990, 18], [998, 16.2], [1000, 14.6], [1000, 6], [992, 5]], 0, 0, 52); tag(sp, 'anod', 'skin', 28); tag(rod(980, 996, 4.8), 'hole')
    for k in range(6): a = k*math.pi/3; tag(ring([[999, 2], [1000.5, 1.8]], 10.6*math.sin(a), 10.6*math.cos(a), 12), 'hole')
    # folded-down back-up rear sight
    tag(bevel(box(266, 290, 28, 34, 23), 1.4), 'anod'); tag(bevel(box(270, 300, 33, 37.4, 13), 1.4), 'steel'); both(lambda s: screw(274, 32, s, 4, s*11, 'slot', 'steel', 2))
SPEC = dict(u0=380, muzzle=1000)
