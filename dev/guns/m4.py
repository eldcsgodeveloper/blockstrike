from gunlib import *
def build():
    # the slim telescoping stock of the short carbines: a sleeve on the buffer tube, a thin web down to the toe, a lever under it
    sl_ = ring([[6, 15], [7.5, 17.4], [150, 17.4], [151, 19], [157, 19], [158.5, 17.2], [158.5, 13]], 3, 0, 56)
    rl_ = plate([[10, -6], [214, -6], [214, -9], [196, -18.5], [150, -20.5], [10, -20.5]], 13); bevel(rl_, 2, 3); add(sl_, rl_)
    wb = plate([[6, 0], [128, 0], [128, -22], [104, -22], ['q', 90, -24, 74, -36], [20, -72], [6, -76]], 9.5); bevel(wb, 1.6, 3); add(sl_, wb)
    cut(sl_, bevel(slot(22, 54, -25.5, 5, 60), .5, 2)); both(lambda s: cut(sl_, bevel(plate([[20, -33], [62, -33], [58, -38.5], [20, -62]], 1.8, s*4.9), .7, 2)))
    bevel(sl_, .5, 2, 45); tag(sl_, 'poly', 'skin', 40)
    lp = plate([[12, 14], [48, 14], [48, 21], ['q', 48, 25.4, 44, 25.4], [12, 25.4]], 15); cut(lp, box(16, 44, 10, 22.4, 40)); bevel(lp, 1.1, 3); tag(lp, 'poly', 'skin', 40)           # sling loop on the heel
    pd = plate([[-1, 25], [7.5, 26], [9.5, 20], [9.5, -70], [7, -78], [1, -77], ['q', -4.5, -24, -1, 25]], 33); bevel(pd, 3, 5)
    for k in range(12): cut(pd, box(-9, -1.4, -70+k*7.6, -67.6+k*7.6, 26))
    tag(pd, 'rubber'); lv = plate([[50, -51], [52, -56.5], [58, -57.5], [84, -41], [120, -37], [123, -31], [120, -17], [94, -17], ['q', 84, -20, 74, -29]], 15); bevel(lv, 2.4, 4); tag(lv, 'poly', 'skin', 40)   # release lever
    tag(bevel(box(118, 129, -30, -21, 11), 1, 2), 'steel'); tag(rod(-43, -34, 3.4, 0, 0, 20, 'v', 104), 'steel'); tag(rod(-8.6, 8.6, 2.1, -26, 0, 18, 'x', 112), 'worn')
    bt = ring([[150, 14.4], [254, 14.6]], 3, 0, 48); 
    for k in range(4): cut(bt, rod(-30, -11, 3, 0, 0, 16, 'v', 192+k*14))
    [both(lambda s: engrave(bt, str(k+1), 199+k*14, 4, 4, s, 14.5, .3)) for k in range(4)] if 0 else None; tag(bt, 'anod'); nt_ = knurl(240, 247, 19, 9, 4, 0, 'u', 0, 1.6); tag(nt_, 'steel'); tag(bevel(plate([[247, 24], [252, 24], [252, -20], [247, -16]], 30), 1), 'anod')
    # lower receiver
    lo = plate([[252, 1], [420, 1], [427, -4], [427, -14], [421, -66], [349, -66], [345, -42], [330, -37], [300, -37], [262, -31], [252, -15]], 22.5); bevel(lo, 3.4, 5); mw = plate([[344, -2], [427, -2], [427, -14], [421, -67], [348, -67], [344, -40]], 27); bevel(mw, 5, 6); add(lo, mw)
    both(lambda s: cut(lo, bevel(plate([[358, -16], [413, -16], [410, -54], [361, -54]], 1.4, s*13.9), .6, 3)))
    cut(lo, box(355, 415, -80, -20, 21)); bevel(lo, .5, 2, 45)
    # what is written on it: on the left the maker's lines and the selector's three words, on the right the calibre
    engrave(lo, 'BLOCK STRIKE ARMS', 386, -24, 3.6, -1, 12.6); engrave(lo, 'MOD BS4-S', 386, -30.5, 4.2, -1, 12.6); engrave(lo, 'CAL 5.56 MM', 386, -37, 3.6, -1, 12.6); engrave(lo, 'S 041187', 386, -46, 4.2, -1, 12.6)
    engrave(lo, 'SAFE', 274, -4.2, 2.7, -1, 11.25); engrave(lo, 'SEMI', 298, -5, 2.7, -1, 11.25); engrave(lo, 'AUTO', 320, -26, 2.7, -1, 11.25) if 0 else None
    engrave(lo, 'BS4-S', 386, -26, 6, 1, 12.6); engrave(lo, '5.56 X 45', 386, -36, 4, 1, 12.6); tag(lo, 'anod', 'skin', 40)
    fl = plate([[347.6, -69], [421.8, -69], [421.2, -65], [347.8, -65]], 27.8); cut(fl, box(354, 416, -90, 0, 21.6)); bevel(fl, 1.5, 3); tag(fl, 'anod', 'skin')   # flared well
    # upper receiver: round forging on flat sides, ejection port, brass deflector, forward assist
    up = box(251, 470, 1.4, 12, 22.6); bevel(up, 3, 5); add(up, rod(250, 469, 12.9, 10.4, 0, 56, ch=1.2), box(262, 466, 14, 22.6, 17))
    cut(up, box(352, 424, 3.5, 16.5, 12, 11)); bevel(up, .5, 2, 45); tag(up, 'anod', 'skin', 45)
    df = plate([[334, 3], [350, 3], [350, 18], ['q', 338, 16, 334, 3]], 7, 13.5); bevel(df, 2.4, 3); tag(df, 'anod', 'skin')
    tag(rod(350, 426, 7.4, 9.5, 3.4), 'stainless', 'slide'); tag(bevel(box(404, 422, 5, 14, 3, 10.2), 1), 'worn', 'slide')     # bolt carrier
    cv = box(353, 423, -10.5, 2.6, 1.6, 14); bevel(cv, .5); tag(cv, 'steel'); tag(rod(350, 427, 1.7, 2.6, 14), 'steel'); tag(bevel(box(366, 410, -7, -1, 1, 15), .4), 'steel')   # dust cover hanging open
    fa = rod(276, 304, 6.6, 8, 15.5, 28); tag(fa, 'anod'); tag(knurl(268, 276, 7.6, 14, 8, 15.5, 'u', 0, .6), 'steel')
    tag(bevel(plate([[290, 1.5], [312, 1.5], [308, 15], [292, 15]], 9, 12), 2.5, 3), 'anod', 'skin')
    # carrying handle, one forging with the receiver: hollow along the top, the rear sight in its back leg
    hd = plate([[262, 17], [469, 17], [469, 24], ['q', 468, 30, 462, 32], ['q', 459.5, 34, 459, 40], [458, 56], ['q', 457, 67, 444, 68.5], [322, 77.5], ['q', 306, 78.5, 300, 70], [279, 36], ['q', 276, 31, 268, 29.5], [262, 28]], 21, n=12)
    cut(hd, bevel(plate([[318, 35], [438, 35], ['q', 449.5, 36, 449.5, 46.5], ['q', 449, 56.5, 438, 57.5], [334, 62], ['q', 326, 62, 322.5, 56], [313.5, 41.5], ['q', 311.5, 35.5, 318, 35]], 60, n=12), 1.2, 2)); bevel(hd, 3.2, 5, 34)
    cut(hd, bevel(plate([[312, 69.5], [452, 61.5], [462, 90], [312, 90]], 10.6), .8, 2))
    for p in hd.data.vertices: p.co.y *= 1-.2*ease(33, 60, p.co.z)*ease(330, 440, p.co.x)
    tag(hd, 'anod', 'skin', 40)
    tag(rod(8.6, 13.4, 11.2, 62, 0, 48, 'x', 309, ch=1.2), 'anod', 'skin'); tag(rod(12.8, 16.2, 5.2, 62, 0, 28, 'x', 309, ch=1), 'steel')                       # windage drum
    for k in range(5): a = k*2*math.pi/5+.3; tag(ring([[12.9, 1.3], [13.6, 1.2]], 62+8.1*math.sin(a), 0, 12, 'x', 309+8.1*math.cos(a)), 'hole')
    tag(rod(-14, -8.6, 4.4, 62, 0, 24, 'x', 309, ch=1), 'steel')
    ap = plate([[321, 66], [324.4, 66], [324.4, 81], [321, 81]], 9.4); cut(ap, rod(300, 340, 1.5, 76.5)); bevel(ap, .8, 2); tag(ap, 'steel'); tag(rod(-8, 8, 2, 69.5, 0, 16, 'x', 322.7), 'steel')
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
    # the plain early grip: raked back, no finger rest, checkered on the sides, a flat heel with its screw boss
    gr = pillow([[258, -28], [306, -33], ['q', 307, -42, 303, -52], [282, -133], ['q', 280, -141, 272, -140.5], [240, -133.5], ['q', 232, -131, 235.5, -124], [257, -80], ['q', 263, -62, 256, -46], ['q', 252, -34, 258, -28]], 28.6, 13, 2.3)
    both(lambda s: cut(gr, bevel(plate([[270, -60], [292, -60], [276, -126], [247, -122], [264, -86]], 1.7, s*14.3), .6, 2))); tag(gr, 'poly', '', 44)
    for a in range(15):
        for b in range(6): both(lambda s: tag(ring([[0, .9], [.5, .45]] if s > 0 else [[-.5, .45], [0, .9]], -64-a*4.1, s*13.44, 5, 'x', 289.5-b*3.5-a*1.06+(a % 2)*1.7), 'poly', '', 60))
    tag(rod(-7, 7, 4.2, -135.5, 0, 24, 'x', 277), 'poly')
    tg = plate([[302, -35], [350, -37], [350, -45], ['q', 332, -58, 304, -50]], 9); cut(tg, plate([[307, -33], [346, -33], [346, -43], ['q', 330, -54, 307, -47]], 20)); bevel(tg, .9); tag(tg, 'anod')
    tr = plate([[316, -35], [324, -35], ['q', 323, -46, 317, -53], ['q', 314, -55, 311, -53], ['q', 318, -45, 316, -35]], 6.5); bevel(tr, 1.4, 3); tag(tr, 'steel')
    # aluminium magazine with pressed ribs
    # straight at the top, curving forward from the middle; two long pressed ribs each side, a stop shoulder, a seam down the back
    fw = lambda t: 21*max(0, t-.2)**1.6/.7; top, bot = -26, -182
    F = [(416+fw(t), top+(bot-top)*t) for t in np.linspace(0, 1, 26)]; B = [(354+fw(t)*1.04, top+(bot-top)*t-(6*t*t)) for t in np.linspace(0, 1, 26)]
    mg = plate(F+B[::-1], 20.6); bevel(mg, 5, 7)
    def strip(a, b, t0, t1, x, w): L = [(354+fw(t)+a, top+(bot-top)*t-4*t*t*(1-a/62)) for t in np.linspace(t0, t1, 18)]; R = [(354+fw(t)+b, top+(bot-top)*t-4*t*t*(1-b/62)) for t in np.linspace(t1, t0, 18)]; return plate(L+R, w, x)
    both(lambda s: cut(mg, bevel(strip(7, 25, .3, .93, s*10.6, 1.6), .5, 2), bevel(strip(33, 51, .3, .93, s*10.6, 1.6), .5, 2)))
    engrave(mg, '30', 383+fw(.98)+1, -174, 5, 1, 10.25, .3); engrave(mg, 'CAL 5.56', 383+fw(.3), -78, 3.4, -1, 10.25, .3); tag(mg, 'anod', 'skin mag', 36)
    both(lambda s: [tag(bevel(strip(a, a+4.4, .33, .9, s*10.2, 1.7), .7, 2), 'anod', 'skin mag', 44) for a in (13.8, 39.8)])
    e = fw(1); fp = plate([[351+e*1.04, -190.6], [418.5+e, -184.4], [419+e, -179.6], [351.4+e*1.04, -185.8]], 23.4); bevel(fp, 1.3, 3); tag(fp, 'steel', 'mag'); tag(rod(358, 396, 4.7, -22, 0, 18), 'brass', 'mag'); tag(rod(396, 414, 2.9, -22, 0, 18, ch=2), 'copper', 'mag')
    # front end, to the real carbine's proportions: welded spring and slip ring, two-piece ribbed handguard with a seam along each side,
    # steel cap, forged sight tower with its two clamps, stepped barrel, and a quick-detach suppressor on its flash hider
    tag(ring([[462, 17.5], [463, 20], [470, 20], [471, 17.5]], 4, 0, 48), 'steel')
    for k in range(3): tag(ring([[471+k*3.1, 18.5], [472.3+k*3.1, 20.4], [473.6+k*3.1, 18.5]], 4, 0, 40), 'steel')
    tag(ring([[472, 20], [473, 23.4], [476, 24.2], [488, 29.4], [490.5, 29.6], [492.5, 28.8], [492.5, 20]], 4, 0, 64), 'anod', '', 30)
    P = [[493, 24.5], [494, 27.4], [497, 28], [499, 27.6], [500, 26.4]]                         # a plain round tube with thin raised hoops
    for k in range(12): u = 507+k*13.4; P += [[u-1.9, 26.4], [u-1.1, 27.0], [u-.7, 28.1], [u, 28.5], [u+.7, 28.1], [u+1.1, 27.0], [u+1.9, 26.4]]
    P += [[664, 26.4], [665, 27.6], [668, 28], [670.4, 27], [671, 25], [671, 20]]; hg = ring(P, 4, 0, 80)
    for k in range(8):
        for q in (0, 180): cut(hg, move(rod(18, 40, 2.7, 0, 0, 20, 'v', 513.7+k*20.1), v=4, rot=(q, 0, 0), at=(0, 4, 0)))
    both(lambda s: cut(hg, box(490, 673, 3.4, 4.6, 5, s*28)))            # where the two halves meet
    tag(hg, 'poly', 'skin', 34); tag(rod(492, 670, 20.5, 4), 'hole'); tag(rod(494, 668, 22.6, 4, 0, 40), 'stainless')
    tag(bevel(ring([[671, 19], [671, 25.6], [673.6, 25.6], [673.6, 19]], 4, 0, 56), .5, 2), 'steel')
    # sight tower: a tapered A-frame with a protected post, on two clamp rings pinned from the side
    fs = plate([[675, 8], [712, 8], [711.5, 56], [697.5, 56], ['q', 694, 53, 691, 47], [675, 17]], 12.5, n=10); cut(fs, bevel(plate([[684, 16.5], [705, 16.5], [704.6, 46], [700, 46], ['q', 697.5, 45, 696, 42]], 40), .6, 2)); bevel(fs, 1.9, 3)
    add(fs, ring([[675, 11], [676, 13.2], [685, 13.2], [686, 11.6], [701, 11.6], [702, 13.2], [711, 13.2], [712, 11]], 0, 0, 44)); tag(fs, 'steel', '', 40)
    both(lambda s: tag(bevel(plate([[694.4, 50], [711.4, 50], [711, 64], ['q', 710.6, 69, 706, 69], ['q', 701.5, 69, 699, 64]], 2.9, s*5.3), .8, 2), 'steel'))
    tag(rod(48, 63, 1.35, 0, 0, 14, 'v', 705), 'steel'); tag(knurl(50, 53.4, 3.4, 10, 0, 0, 'v', 705, .5), 'steel')
    both(lambda s: [screw(680.5, -9.4, s, 1.9, s*7.4, 'pin', 'worn', .7), screw(706.5, -9.4, s, 1.9, s*7.4, 'pin', 'worn', .7)])
    lg = plate([[684, -11], [704, -11], [704, -21], [699, -21], [697.5, -17], [690, -17], [688.5, -21], [684, -21]], 11.5); bevel(lg, .9, 2); tag(lg, 'steel')                      # bayonet lug
    sw = ring([[-2, 7], [2, 7]], -26, 0, 26, 'x', 678); cut(sw, ring([[-4, 4.6], [4, 4.6]], -26, 0, 22, 'x', 678)); tag(sw, 'steel'); tag(rod(660, 678, 2.5, 21, 0, 16), 'stainless')
    # barrel: heavy, then turned down where the grenade launcher clamps, then heavy again
    tag(ring([[671, 9], [724, 9.5], [725, 9.5], [727.5, 7.7], [763, 7.7], [765.5, 9.5], [795, 9.5], [797, 8.6], [812, 8.6]], 0, 0, 44), 'blued', '', 34)
    tag(ring([[789, 10.2], [789.8, 11.2], [797, 11.2], [797.8, 10.2]], 0, 0, 40), 'steel'); tag(ring([[798, 10], [799, 11], [814, 11], [815, 10]], 0, 0, 6), 'steel')
    # suppressor: rear mount with its locking gate, body, front cap with wrench cuts
    rm = ring([[812, 11.5], [813, 14], [818, 14], [819, 12.6], [821, 12.6], [822, 15.6], [826, 16.4], [827, 15.4], [829, 15.4], [830, 16.4]], 0, 0, 64)
    tag(rm, 'steel', '', 34); lt = plate([[816, -11], [830, -11], [833, -15], [833, -19.6], [826, -19.6], [816, -16.4]], 8); bevel(lt, 1, 2); tag(lt, 'steel')
    sp = ring([[829.5, 14], [830, 16.6], [832, 18.3], [834.5, 18.8], [990, 18.8], [995.5, 18], [998.8, 15.6], [1000, 12.6], [1000, 7], [998, 5.4], [992, 5]], 0, 0, 88)
    tag(sp, 'anod', 'skin', 40); tag(rod(975, 994, 4.8), 'hole')
    both(lambda s: tag(ring([[999.4, 1.5], [1000.4, 1.3]], 0, s*10, 14), 'hole'))
SPEC = dict(u0=380, muzzle=1000)
