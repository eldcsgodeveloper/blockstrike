from gunlib import *
def build():
    # collapsible stock on its buffer tube: a thin web between a heel and a strut, sling slots, a stiffening rib all round
    P = [[8, 33], [20, 35.5], ['q', 60, 34, 92, 27], [172, 24], ['q', 186, 22, 186, 8], ['q', 187, -10, 176, -12.5], [150, -15], ['q', 128, -19, 116, -28], [58, -69], ['q', 44, -81, 28, -83], [8, -83]]
    st = plate(P, 38, n=10); cut(st, plate([[67, -13], [120, -13], ['q', 119, -20, 108, -26], [68, -53], ['q', 62, -56, 62, -48], [62, -18], ['q', 62, -13, 67, -13]], 80)); bevel(st, 5.2, 5, 30)
    both(lambda s: cut(st, bevel(plate([[17, 14], [56, 14], [56, -58], ['q', 44, -72, 30, -74], [17, -74]], 3.4, s*19.6), 1.3, 3)))
    both(lambda s: cut(st, bevel(slot(66, 158, 15.5, 7, 3, s*19.6), 1, 2)))
    cut(st, bevel(slot(24, 50, 26, 5.4, 90), .6, 2), bevel(plate([[23, -66], [28.5, -66], [28.5, -44], [23, -44]], 90), 1.6, 3)); tag(st, 'poly', 'skin', 44)
    for k in range(6): both(lambda s: tag(bevel(box(21+k*5.7, 23.8+k*5.7, -64+max(0, k-2)*3.4, 8, 2.2, s*17.6), .8, 2), 'poly', 'skin'))
    pd = plate([[-1, 34], [8, 35], [8, -84], [-1, -81], ['q', -4, -20, -1, 34]], 40); bevel(pd, 3, 4)
    for k in range(15): cut(pd, box(-9, -.8, -75+k*7.2, -72.4+k*7.2, 33))
    tag(pd, 'rubber'); tag(bevel(plate([[104, -14], [152, -11], [153, -17], ['q', 126, -21, 112, -29], [106, -24]], 15), 1.8, 3), 'poly')   # release lever
    bt = ring([[160, 14.4], [254, 14.6]], 4, 0, 40); 
    for k in range(4): cut(bt, rod(-30, -11, 3, 0, 0, 16, 'v', 192+k*14))
    [both(lambda s: engrave(bt, str(k+1), 199+k*14, 4, 4, s, 14.5, .3)) for k in range(4)] if 0 else None; tag(bt, 'anod'); nt_ = knurl(240, 247, 19, 9, 4, 0, 'u', 0, 1.6); tag(nt_, 'steel'); tag(bevel(plate([[247, 24], [252, 24], [252, -20], [247, -16]], 30), 1), 'anod')
    # lower receiver
    lo = plate([[252, 1], [420, 1], [427, -4], [427, -14], [421, -66], [349, -66], [345, -42], [330, -37], [300, -37], [262, -31], [252, -15]], 22.5); bevel(lo, 2.6, 3); mw = plate([[344, -2], [427, -2], [427, -14], [421, -67], [348, -67], [344, -40]], 27); bevel(mw, 3, 3); add(lo, mw)
    both(lambda s: cut(lo, bevel(plate([[356, -14], [414, -14], [411, -56], [360, -56]], 2, s*14), .8)))
    cut(lo, box(355, 415, -80, -20, 21)); bevel(lo, .5, 2, 45)
    # what is written on it: on the left the maker's lines and the selector's three words, on the right the calibre
    engrave(lo, 'BLOCK STRIKE ARMS', 386, -24, 3.6, -1, 12.6); engrave(lo, 'MOD BS4-S', 386, -30.5, 4.2, -1, 12.6); engrave(lo, 'CAL 5.56 MM', 386, -37, 3.6, -1, 12.6); engrave(lo, 'S 041187', 386, -46, 4.2, -1, 12.6)
    engrave(lo, 'SAFE', 274, -4.2, 2.7, -1, 11.25); engrave(lo, 'SEMI', 298, -5, 2.7, -1, 11.25); engrave(lo, 'AUTO', 320, -26, 2.7, -1, 11.25) if 0 else None
    engrave(lo, 'BS4-S', 386, -26, 6, 1, 12.6); engrave(lo, '5.56 X 45', 386, -36, 4, 1, 12.6); tag(lo, 'anod', 'skin', 40)
    fl = plate([[347.5, -70], [422.6, -70], [421.6, -64.4], [348, -64.4]], 28.4); cut(fl, box(354, 416, -90, 0, 21.6)); bevel(fl, 1.5, 3); tag(fl, 'anod', 'skin')   # flared well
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
    mb = ring([[10, 6], [14.4, 6], [15.2, 5.2]], -24, 0, 32, 'x', 339.6); [cut(mb, box(330, 350, -24+q*2.2-.4, -24+q*2.2+.4, 1.2, 15.2)) for q in (-1.5, -.5, .5, 1.5)]
    tag(mb, 'steel'); fn = plate([[318, -13], [346, -13], ['q', 352, -14, 352, -22], [351, -33], ['q', 349, -37, 342, -36], ['q', 330, -35, 326, -26], ['q', 323, -19, 318, -18]], 3.4, 12.2, 8); cut(fn, bevel(plate([[330, -16.5], [347, -16.5], ['q', 348.6, -17, 348.6, -22], [347.6, -31], ['q', 345, -33.6, 340, -32], ['q', 332, -30, 330, -24]], 40, 0, 8), .3, 1)); bevel(fn, 1.1, 3, 30); tag(fn, 'anod', 'skin', 44)   # the fence that keeps a knee off the button
    # grip and trigger
    # A2 grip: raked back, a nub under the middle finger, fine ribs down the front and back, a stippled panel on each side
    gr = plate([[258, -28], [306, -33], ['q', 306, -44, 300, -52], ['q', 296, -58, 297, -64], ['q', 304, -68, 302, -74], ['q', 296, -78, 295, -84], [287, -131], ['q', 284, -143, 266, -141], [252, -138], ['q', 246, -136, 247, -127], [260, -78], ['q', 264, -56, 256, -42], ['q', 252, -34, 258, -28]], 29, n=12); bevel(gr, 9.5, 6, 30)
    both(lambda s: cut(gr, bevel(plate([[272, -62], [289, -62], [288, -86], [281, -127], [260, -124], [269, -84]], 2.0, s*14.7), .7, 2)))
    for k in range(15): cut(gr, move(box(290, 312, -86.6-k*2.9, -85.2-k*2.9, 12), u=-k*.5)); cut(gr, move(box(240, 261.6-k*.78, -76.6-k*3.1, -75.2-k*3.1, 12)))
    tag(gr, 'poly', '', 44)
    for a in range(13):
        for b in range(5): both(lambda s: tag(ring([[0, .95], [.5, .5]] if s > 0 else [[-.5, .5], [0, .95]], -67-a*4.4, s*13.72, 6, 'x', 285.6-b*3.6-a*.86+(a % 2)*1.8), 'poly', '', 60)) if a < 13 else None
    tg = plate([[302, -35], [350, -37], [350, -45], ['q', 332, -58, 304, -50]], 9); cut(tg, plate([[307, -33], [346, -33], [346, -43], ['q', 330, -54, 307, -47]], 20)); bevel(tg, .9); tag(tg, 'anod')
    tr = plate([[316, -35], [324, -35], ['q', 323, -46, 317, -53], ['q', 314, -55, 311, -53], ['q', 318, -45, 316, -35]], 6.5); bevel(tr, 1.4, 3); tag(tr, 'steel')
    # aluminium magazine with pressed ribs
    # straight at the top, curving forward from the middle; two long pressed ribs each side, a stop shoulder, a seam down the back
    fw = lambda t: 24*max(0, t-.28)**1.75/.56; top, bot = -26, -208
    F = [(416+fw(t), top+(bot-top)*t) for t in np.linspace(0, 1, 26)]; B = [(354+fw(t)*1.04, top+(bot-top)*t-(6*t*t)) for t in np.linspace(0, 1, 26)]
    mg = plate(F+B[::-1], 20.4); bevel(mg, 2.4, 4)
    def strip(a, b, t0, t1, x, w): L = [(354+fw(t)+a, top+(bot-top)*t-4*t*t*(1-a/62)) for t in np.linspace(t0, t1, 18)]; R = [(354+fw(t)+b, top+(bot-top)*t-4*t*t*(1-b/62)) for t in np.linspace(t1, t0, 18)]; return plate(L+R, w, x)
    both(lambda s: cut(mg, bevel(strip(7, 25, .3, .93, s*10.6, 1.6), .5, 2), bevel(strip(33, 51, .3, .93, s*10.6, 1.6), .5, 2)))
    both(lambda s: [cut(mg, rod(-3, 3, .9, -92-k*22.5, s*10.4, 12, 'x', 383+fw((92+k*22.5-26)/182))) for k in range(5)])
    engrave(mg, '30', 383+fw(.98)+1, -199, 5, 1, 10.25, .3); engrave(mg, 'CAL 5.56', 383+fw(.24), -80, 3.4, -1, 10.25, .3); tag(mg, 'anod', 'skin mag', 36)
    both(lambda s: [tag(bevel(strip(a, a+4.4, .33, .9, s*10.2, 1.7), .7, 2), 'anod', 'skin mag', 44) for a in (13.8, 39.8)])
    fp = plate([[375.5, -215.6], [438.4, -209.2], [439, -204.6], [376, -211]], 23.6); bevel(fp, 1.3, 3); tag(fp, 'steel', 'mag'); tag(rod(358, 396, 4.7, -22, 0, 18), 'brass', 'mag'); tag(rod(396, 414, 2.9, -22, 0, 18, ch=2), 'copper', 'mag')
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
