# Heckler & Koch G3A3, traced from the two halves of a side-on photo (1023 mm overall). f() takes pixels of the front half, r() of the rear half
from gunlib import *
K = .3412
f = lambda x, y: [1023-(x-22)*K, (232-y)*K]
r = lambda x, y: [(1535-x)*K, (232-y)*K]
def T(fn, *pts): return [['q', *fn(p[1], p[2]), *fn(p[3], p[4])] if p[0] == 'q' else fn(*p) for p in pts]
def exsec(half, u1, u2):
    P = [(-x, v) for x, v in half]+[(x, v) for x, v in half[::-1] if x > .01]; n = len(P)
    return mesh([(u1, -x, v) for x, v in P]+[(u2, -x, v) for x, v in P], [list(range(n)), list(range(2*n-1, n-1, -1))]+[[i, (i+1) % n, n+(i+1) % n, n+i] for i in range(n)])
def tube(pts, rad, seg=14, x=0):
    """bent rod through (u, v) points"""
    C = curve(pts, 10); V, F = [], []
    for i, (u, v) in enumerate(C):
        a, b = C[max(0, i-1)], C[min(len(C)-1, i+1)]; d = math.atan2(b[1]-a[1], b[0]-a[0])
        for k in range(seg): t = 2*math.pi*k/seg; V.append((u-math.sin(d)*rad*math.cos(t), -x+rad*1.9*math.sin(t), v+math.cos(d)*rad*math.cos(t)))
    n = len(C)
    for i in range(n-1):
        for k in range(seg): F.append([i*seg+k, i*seg+(k+1) % seg, (i+1)*seg+(k+1) % seg, (i+1)*seg+k])
    return mesh(V, F+[list(range(seg)), list(range((n-1)*seg, n*seg))])
def build():
    # ---- receiver: one long pressing with its rolled grooves, the cocking tube riding on top of the bolt channel ----
    sec = [(2.6, 38.2), (6.4, 36.4), (8.6, 32.6), (8.6, 28.4), (7, 24.6), (6.6, 22.6), (9.4, 21.4), (14.4, 18.4), (17.4, 13), (18, 7.8), (16.6, 5.6), (16.6, 1.6), (18, -.4), (18, -9), (16.4, -12.5), (15, -18.5)]
    rc = exsec(sec, 236, 527); cut(rc, box(446, 512, .5, 17, 14, 14))
    both(lambda s: cut(rc, bevel(slot(262, 408, 3.6, 4.4, 2.4, s*17.6), .5, 1))); both(lambda s: cut(rc, bevel(slot(420, 520, -5, 3, 1.6, s*18), .4, 1)))
    bevel(rc, .55, 2, 50); engrave(rc, 'BS G3A3   CAL 7.62 X 51', 342, -4.6, 4.4, -1, 18, .45); engrave(rc, 'FMP 0412', 342, -4.6, 4.4, 1, 18, .45); tag(rc, 'steel', 'skin', 34)
    tag(rod(440, 516, 11.5, 7, 3), 'bright'); tag(bevel(box(446, 470, 3, 13, 4, 13.6), 1), 'worn')                               # bolt head in the port
    for u in (300, 352, 404): both(lambda s: tag(ring([[-s*8.2 if s < 0 else 8.2, 1.7], [s*9.1, 1.5]] if s > 0 else [[-9.1, 1.5], [-8.2, 1.7]], 30, 0, 14, 'x', u), 'steel'))  # spot welds
    # cocking tube, its slot and the folding handle on the left, end cap under the front sight
    tag(ring([[520, 8.2], [524, 8.9], [532, 8.9], [534, 7.6], [844, 7.6], [845, 8.4], [862, 8.4], [863, 7.4]], 30, 0, 40), 'steel', '', 30)
    sl = slot(560, 772, 30, 5.2, 4, -7.2); tag(bevel(sl, .3, 1), 'hole')
    hd = plate([[735, 34.5], [758, 34.5], ['q', 761, 34, 761, 30], [761, 22], ['q', 760, 18, 755, 18], [738, 18], ['q', 733, 19, 733, 24], [733, 31]], 6, -13.4, n=6); bevel(hd, 1.6, 3); tag(hd, 'steel', 'slide'); tag(rod(-24, -9, 4.3, 30, 0, 22, 'x', 748), 'steel', 'slide'); tag(knurl(-34, -23, 5.6, 12, 30, 0, 'x', 748, .6), 'poly', 'slide')
    # ---- barrel, triple frame, front sight hood ----
    tag(ring([[846, 8.6], [872, 8.6], [873, 7.4], [884, 7.4], [886, 8.8], [893, 8.8], [895, 7.4], [966, 7.4]], 0, 0, 44), 'blued', '', 30)
    fh = ring([[962, 9.6], [964, 11], [1021, 11], [1023, 9.8], [1023, 5], [1008, 4.6]], 0, 0, 48)
    for k in range(6): a = k*math.pi/3; cut(fh, bevel(move(slot(978, 1012, 0, 4.4, 9, 11), rot=(0, 0, 0)), .1, 1) if False else move(slot(978, 1012, 0, 4.4, 9, 11), rot=(0, 0, k*60), at=(0, 0, 0)))
    for k in range(3): cut(fh, ring([[966+k*3, 12], [966.4+k*3, 10.3], [967.4+k*3, 10.3], [967.8+k*3, 12]], 0, 0, 40)) if False else None
    tag(fh, 'blued', '', 34); tag(rod(970, 1010, 4.4), 'hole')
    tf = plate(T(f, (452, 124), (500, 122), (520, 126), (545, 128), (545, 166), ('q', 522, 170, 520, 192), (520, 250), ('q', 518, 264, 500, 264), (464, 264), ('q', 444, 262, 444, 246), (446, 206), ('q', 450, 170, 452, 124)), 18); bevel(tf, 3, 3); cut(tf, rod(800, 900, 7.4, 0)); tag(tf, 'steel')
    pl = plate(T(f, (455, 60), (500, 60), (498, 124), (450, 124)), 9); bevel(pl, 1.6, 3); tag(pl, 'steel')
    ho = ring([[f(503, 0)[0], 9.4], [f(503, 0)[0]+.8, 10.4], [f(453, 0)[0]-.8, 10.4], [f(453, 0)[0], 9.4]], 58, 0, 40); cut(ho, rod(840, 900, 8.2, 58, 0, 36, ch=.1)); tag(ho, 'steel')
    tag(bevel(box(866, 870, 48, 58.6, 2), .4), 'steel')
    # ---- slim handguard: slab sides that taper to the muzzle, a raised spine at the rear, green plastic ----
    hg = plate(T(f, (538, 164), (1150, 164), (1300, 168), (1545, 170), (1548, 322), (1500, 327), (1290, 322), ('q', 1265, 318, 1240, 314), (900, 304), (545, 293), ('q', 536, 291, 537, 283)), 45, n=8)
    hs = exsec([(15, 24), (19.5, 20), (22.2, 12), (22.6, -2), (21.4, -13), (17.5, -21), (12.5, -30), (12.5, -36)], 480, 860); cut(hg, hs, op='INTERSECT'); bevel(hg, 1.8, 3, 28)
    both(lambda s: cut(hg, bevel(plate(T(f, (560, 288), (1240, 308), (1240, 260), (560, 244)), 4, s*22.4), 1.2, 2)))
    cut(hg, rod(480, 870, 8.8, 30, 0, 32, ch=.1), rod(500, 870, 12, 0, 0, 32, ch=.1)); tag(hg, 'green', 'skin', 40)
    both(lambda s: screw(1023-(1330-22)*K, (232-228)*K, s, 4.6, s*22, 'pin', 'steel', 1.6)); tag(rod(-26, 26, 2.4, (232-228)*K, 0, 18, 'x', 1023-(1330-22)*K), 'steel')
    # ---- magazine well, magazine with its pressed ribs ----
    mw = plate(T(r, (58, 268), (294, 268), (292, 300), (266, 412), (252, 416), (42, 362), (42, 330)), 30, n=6); bevel(mw, 2.6, 3); cut(mw, plate(T(r, (52, 300), (250, 340), (240, 480), (36, 440)), 25)); bevel(mw, .5, 1, 50)
    both(lambda s: cut(mw, bevel(plate(T(r, (100, 292), (238, 290), ('q', 258, 292, 252, 312), (240, 366), ('q', 232, 384, 214, 374), (100, 316), ('q', 82, 300, 100, 292)), 2, s*15.2, n=6), .5, 1))); tag(mw, 'steel', 'skin', 40)
    mg = plate(T(r, (52, 300), (256, 330), (238, 722), (14, 690)), 24.4); bevel(mg, 2.4, 3)
    both(lambda s: cut(mg, bevel(plate(T(r, (92, 380), (104, 382), (84, 680), (72, 678)), 2, s*12.4), .7, 2), bevel(plate(T(r, (164, 420), (196, 426), (182, 640), (150, 634)), 2, s*12.4), .7, 2))); tag(mg, 'anod', 'skin mag', 40)
    both(lambda s: tag(bevel(plate(T(r, (112, 392), (152, 400), (132, 690), (92, 684)), 1.6, s*12.6), .6, 2), 'anod', 'skin mag', 50))
    fp = plate(T(r, (10, 686), (240, 718), (239, 738), (12, 706)), 27); bevel(fp, 1.2, 2); tag(fp, 'steel', 'mag'); tag(rod(446, 492, 5.9, -20, 0, 20), 'brass', 'mag'); tag(rod(492, 512, 3.9, -20, 0, 18, ch=2.4), 'copper', 'mag')
    # magazine catch lever and button
    tag(bevel(plate(T(r, (262, 280), (300, 280), (300, 408), (264, 404)), 21), 1), 'steel')
    ml = plate(T(r, (270, 400), (288, 404), (288, 474), (278, 478), (274, 440)), 16); bevel(ml, 1.2, 2); tag(ml, 'steel'); tag(rod(14, 18.6, 4, (232-352)*K, 0, 22, 'x', r(290, 0)[0]), 'steel')
    # ---- trigger housing, selector, guard, trigger ----
    th = plate(T(r, (276, 276), (832, 276), (832, 346), (704, 346), (690, 344), (650, 346), ('q', 616, 356, 610, 400), ('q', 606, 420, 588, 424), (300, 424), (290, 410), (296, 330)), 27, n=8); bevel(th, 2, 3); tag(th, 'steel', 'skin', 36)
    both(lambda s: [screw(r(725, 0)[0], (232-312)*K, s, 4.4, s*13.4, 'pin', 'worn', 1.2), screw(r(798, 0)[0], (232-312)*K, s, 4.4, s*13.4, 'pin', 'worn', 1.2), screw(r(340, 0)[0], (232-300)*K, s, 2.4, s*13.4, 'pin', 'steel', .8)])
    both(lambda s: tag(ring([[13, 5.6], [15.6, 5.2]] if s > 0 else [[-15.6, 5.2], [-13, 5.6]], (232-352)*K, 0, 26, 'x', r(496, 0)[0]), 'steel')); se = plate(T(r, (486, 344), (506, 344), (534, 424), (528, 440), (516, 436), (488, 366)), 3, -16); bevel(se, .9, 2); tag(se, 'steel')
    for x, y, c in ((586, 304, 'bright'), (596, 350, 'copper'), (596, 402, 'copper')): tag(ring([[-14.1, 2.2], [-13.2, 2.2]], (232-y)*K, 0, 16, 'x', r(x, 0)[0]), c)
    tag(tube(T(r, (336, 422), (352, 480), ('q', 366, 540, 392, 541), (476, 541), ('q', 494, 540, 510, 522), (548, 492)), 1.7), 'steel', '', 60)
    tr = plate(T(r, (430, 420), (472, 420), ('q', 476, 470, 452, 516), ('q', 446, 526, 436, 519), ('q', 452, 480, 442, 446)), 8); bevel(tr, 1.5, 3); tag(tr, 'steel')
    # ---- pistol grip with its finger swells ----
    gr = plate(T(r, (560, 414), ('q', 606, 420, 614, 392), ('q', 622, 344, 664, 338), (706, 342), ('q', 660, 372, 658, 424), ('q', 664, 480, 716, 520), ('q', 744, 552, 756, 592), ('q', 768, 618, 764, 630), ('q', 744, 652, 650, 700), ('q', 632, 712, 624, 696), ('q', 618, 650, 606, 630), ('q', 590, 618, 594, 596), ('q', 580, 572, 570, 564), ('q', 552, 540, 548, 498), (532, 440)), 32, n=9)
    bevel(gr, 9.5, 6, 26); 
    for p in gr.data.vertices: p.co.y *= np.interp(p.co.z, [-165, -120, -80, -40], [1.06, 1.08, .92, .8])
    tag(gr, 'green', '', 55)
    # ---- butt: green plastic shell with moulded recess, ribbed rubber pad ----
    st = plate(T(r, (826, 122), (846, 124), (884, 146), ('q', 930, 206, 990, 212), (1490, 207), ('q', 1524, 206, 1522, 230), (1514, 300), (1508, 385), (1520, 485), ('q', 1524, 545, 1506, 546), (1452, 545), ('q', 1430, 545, 1416, 536), (980, 356), ('q', 952, 345, 930, 346), (826, 346)), 43, n=10); bevel(st, 10, 6, 28)
    for p in st.data.vertices: p.co.y *= np.interp(p.co.x, [0, 60, 170, 215, 245], [1, 1, .9, .84, .86])
    both(lambda s: cut(st, bevel(plate(T(r, (1176, 300), (1262, 296), ('q', 1276, 298, 1274, 320), (1268, 384), ('q', 1262, 398, 1246, 398), (1186, 392), ('q', 1172, 388, 1172, 372)), 8, s*21.6, n=6), 1.4, 3))); tag(st, 'green', 'skin', 46)
    both(lambda s: tag(rod(r(1240, 0)[0]-1.8, r(1240, 0)[0]+1.8, 1.8, (232-346)*K, s*17.6, 12) if False else bevel(box(r(1246, 0)[0], r(1238, 0)[0], (232-392)*K, (232-304)*K, 2.4, s*18.2), .6), 'steel'))
    for y in (318, 424): both(lambda s: tag(ring([[17.6, 6.2], [20.8, 6.2], [20.8, 4], [19, 4]] if s > 0 else [[-19, 4], [-20.8, 4], [-20.8, 6.2], [-17.6, 6.2]], (232-y)*K, 0, 28, 'x', r(1420, 0)[0]), 'steel'))
    pd = plate(T(r, (1512, 214), ('q', 1540, 210, 1538, 236), (1530, 300), (1524, 385), (1536, 485), ('q', 1540, 548, 1520, 548), (1500, 548), (1508, 485), (1498, 385), (1506, 300)), 41, n=8); bevel(pd, 5, 4, 28); tag(pd, 'rubber', '', 50)
    # ---- rotary rear sight on its base ----
    bs = plate(T(r, (566, 126), (570, 116), (612, 112), (724, 112), (732, 126)), 15); bevel(bs, 1.4, 2); tag(bs, 'steel')
    dr = ring([[-10, 10], [-9, 11.4], [9, 11.4], [10, 10]], 0, 0, 40, 'u'); 
    for k in range(4): cut(dr, move(rod(-20, 20, 2.2 if k else 0.1, 7.4, 0, 16), rot=(0, 0, k*90))) if k else cut(dr, box(-20, 20, 7.8, 20, 5))
    move(dr, r(668, 0)[0], (232-92)*K); move(dr, rot=(24, 0, 0), at=(r(668, 0)[0], (232-92)*K, 0)); tag(dr, 'steel', '', 30)
    both(lambda s: tag(bevel(plate(T(r, (628, 76), (700, 72), ('q', 716, 80, 716, 114), (640, 114)), 2.6, s*12.6), .9, 2), 'steel')); screw(r(690, 0)[0], (232-96)*K, 1, 3, 13.8, 'slot', 'worn', 1.4)
    for u in (r(566, 0)[0]+30, r(566, 0)[0]+78): both(lambda s: tag(bevel(box(u-5, u+5, 34, 38.4, 4, s*7.4), .8), 'steel', 'skin'))                                                    # claw mount lugs
SPEC = dict(u0=400, muzzle=1023)
