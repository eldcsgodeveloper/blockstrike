from gunlib import *
B = 95
def build():
    # slide: square shoulders, cut serrations; barrel block with its flat top rib and trapezoid flanks
    sl = plate([[0, 73], [0, 104], ['q', 1, 114, 12, 114], [111, 114], [111, 73]], 31, n=8); bevel(sl, 2.4, 4)
    for k in range(9): both(lambda s: cut(sl, move(box(12+k*5.4, 14.6+k*5.4, 70, 109, 3, s*16), rot=(-6, 0, 0), at=(13+k*5.4, 90, 0))))
    cut(sl, box(76, 113, 96, 130, 20, 8)); bevel(sl, .35, 1, 45); tag(sl, 'stainless', 'skin slide', 40)
    tag(rod(72, 112, 8, 102, 1.5), 'dsteel'); 
    bk = plate([[110.6, 79], [110.6, 106], [118, 114], [262, 114], ['q', 271, 113, 271, 104], [271, 86], ['q', 268, 79, 258, 79]], 28.6, n=8); both(lambda s: cut(bk, move(box(100, 290, 104, 130, 12, s*18.6), rot=(0, 0, s*-30), at=(0, 106, s*14.3)))); bevel(bk, 1.6, 4, 30)
    cut(bk, rod(255, 290, 6.6, B)); tag(bk, 'stainless', 'skin', 40); tag(rod(240, 269, 6.4, B), 'hole'); tag(ring([[269.6, 8.4], [271.8, 8.2], [271.8, 6.4], [266, 6.2]], B, 0, 36), 'stainless')
    rb = box(120, 256, 113, 118.4, 10); 
    for k in range(13): cut(rb, box(126+k*10, 130.6+k*10, 116, 130, 30))
    bevel(rb, .6, 2); tag(rb, 'stainless', 'skin')
    ar = plate([[108, 72.8], [226, 72.8], ['q', 234, 74, 234, 81], [108, 81]], 28.2, n=8); bevel(ar, 1.4, 3); both(lambda s: cut(ar, box(112, 226, 78.6, 79.6, 1.4, s*14.2))); tag(ar, 'stainless', 'skin', 40)
    fs = plate([[246, 117], [264, 113.4], [263, 124], [256, 126.6], [249, 118.6]], 4); bevel(fs, .6); tag(fs, 'dsteel')
    rs = plate([[8, 113], [36, 113], [34, 118], [22, 126], [10, 126]], 27); cut(rs, box(0, 60, 119.4, 140, 4.4)); bevel(rs, 1, 2); tag(rs, 'dsteel', 'slide'); both(lambda s: tag(rod(7.4, 9, 1.3, 122, s*6, 12), 'worn')) if 0 else None
    # frame
    fr = plate([[8, 46], [8, 72.6], [199, 72.6], [205, 65], ['q', 201, 52, 188, 50], [133, 50], [124, 44]], 28.4, n=8); bevel(fr, 2.6, 4); both(lambda s: cut(fr, bevel(slot(136, 192, 62, 5, 1.6, s*14.4), .5, 1))); tag(fr, 'stainless', 'skin', 40)
    tag(box(12, 200, 72.2, 73.6, 27), 'hole')
    ss = plate([[58, 62], [92, 64], [100, 68], [98, 73], [74, 73], [60, 69]], 3, -15.4); bevel(ss, 1); tag(ss, 'dsteel'); 
    for u, v in ((104, 60), (70, 56), (150, 57)): both(lambda s: screw(u, v, s, 3, s*14, 'pin', 'dsteel', 1))
    screw(122, 66, -1, 4.6, -14, 'slot', 'dsteel', 1.4); tag(knurl(-19, -14, 5, 10, 48, 0, 'x', 76, .5), 'dsteel')          # barrel lock, magazine catch
    both(lambda s: [tag(ring([[14.6, 6.6], [18.4, 6.2]] if s > 0 else [[-18.4, 6.2], [-14.6, 6.6]], 100, 0, 26, 'x', 9), 'dsteel', 'slide'), tag(bevel(plate([[6, 96], [26, 92], [28, 97], [10, 104]], 2.6, s*17.4), .9), 'dsteel', 'slide')])   # safety both sides
    tg = plate([[76, 51], [134, 51], ['q', 137, 30, 126, 21], ['q', 122, 18, 116, 18], [90, 18.6], ['q', 78, 21, 74, 32]], 10.5, n=10); cut(tg, plate([[84, 60], [127, 60], ['q', 130, 34, 118, 24.4], [94, 25], ['q', 85, 27, 84, 36]], 30, n=10)); bevel(tg, 1.6, 3); 
    for k in range(5): cut(tg, box(130, 140, 26+k*4, 27.6+k*4, 30))
    tag(tg, 'stainless')
    tr = plate([[94, 52], [103, 52], ['q', 106, 40, 98.6, 31], ['q', 96, 29.4, 93, 31], ['q', 98.6, 41, 94, 52]], 8.4); bevel(tr, 1.8, 3); 
    tag(tr, 'dsteel')
    hm = plate([[-3, 80], [7, 80], [7, 98], ['q', 3, 104, -4, 107], ['q', -13, 109, -14.6, 103], ['q', -8, 101, -6, 96]], 8.6, n=8); bevel(hm, 1.2, 2); 
    for k in range(4): cut(hm, box(-13+k*2.4, -12+k*2.4, 104.6-k*.2, 112, 20))
    tag(hm, 'dsteel')
    # one-piece rubber grip with finger grooves and checkered panels, beavertail in steel
    bt = plate([[8, 72], [8, 50], ['q', 0, 58, -13, 62], ['q', -14, 66, -8, 69]], 24, n=8); bevel(bt, 3.4, 4); tag(bt, 'stainless')
    gr = plate([[8, 49], [72, 49], ['q', 72, 40, 64, 30], ['q', 65, 23, 61, 16], ['q', 61.5, 9, 57.5, 2], ['q', 58, -6, 54, -13], ['q', 54, -21, 50, -28], [50, -36], ['q', 47, -44, 36, -44], [10, -44], ['q', -4, -41, -5, -28], [-2, 22], ['q', 0, 40, 8, 49]], 33, n=8); bevel(gr, 8, 5, 26); tag(gr, 'rubber', '', 55)
    for s in (-1, 1):
        V = []
        for i in range(10):
            for j in range(18):
                u, v = 12.5+i*3.9-j*.4, 33-j*3.6; V.append(plate([[u-1.7, v], [u, v+1.55], [u+1.7, v], [u, v-1.55]], 1.2, s*16.4))
        o = V[0]; act(o); [q.select_set(True) for q in V]; bpy.ops.object.join(); tag(o, 'rubber', '', 20)
        tag(ring([[16, 5], [17.4, 4.6]] if s > 0 else [[-17.4, 4.6], [-16, 5]], 40, 0, 24, 'x', 30), 'dsteel')
    mg = plate([[5, -43], [50, -43], [54, -49], ['q', 54, -53, 48, -53], [6, -53], ['q', 2, -52, 3, -47]], 28); bevel(mg, 2.2, 3); tag(mg, 'dsteel', 'mag'); tag(bevel(plate([[8, -43], [48, -43], [60, 58], [22, 58]], 19), 2, 3), 'dsteel', 'mag'); tag(rod(24, 48, 6.6, 63, 0, 18), 'brass', 'mag'); tag(rod(48, 60, 5.4, 63, 0, 18, ch=3), 'copper', 'mag')
SPEC = dict(u0=100, v0=95, muzzle=272)
