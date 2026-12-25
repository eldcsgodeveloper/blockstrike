from gunlib import *
def build():
    # ---- stock: black composite, wide flat forend, vertical-ish pistol grip, aluminium-bedded like the police rifle ----
    st = plate([[8, -12.5], [200, -16], [262, -18], ['q', 292, -22, 318, -17], ['q', 336, -11, 356, -7], [560, -5], [740, -7], ['q', 800, -9, 803, -24], ['q', 802, -36, 770, -42], [700, -47], [480, -55], [334, -56], ['q', 322, -58, 318, -72], [309, -104], ['q', 305, -116, 292, -114], [272, -107], ['q', 264, -104, 263, -96], ['q', 256, -76, 228, -77], ['q', 205, -78, 170, -91], [60, -128], [8, -138]], 44, n=12)
    bevel(st, 15, 6, 30); sculpt(st, 1.7, 10)
    K = [(0, 41), (60, 43), (200, 41), (270, 39), (300, 41), (350, 50), (420, 57), (560, 59), (700, 58), (780, 55), (820, 52)]
    lo, hi = {}, {}
    for p in st.data.vertices: b = round(p.co.x/4); lo[b] = min(lo.get(b, 9e9), p.co.z); hi[b] = max(hi.get(b, -9e9), p.co.z)
    for p in st.data.vertices: # oval section at the wrist and butt, flatter along the forend
        b = round(p.co.x/4); t = abs(2*(p.co.z-lo[b])/max(1, hi[b]-lo[b])-1); n = np.interp(p.co.x, [0, 200, 280, 380, 800], [3.4, 2.7, 2.3, 3.2, 3]); p.co.y *= max(.42, (1-min(t, .999)**n)**(1/n))
    for p in st.data.vertices:
        f = np.interp(p.co.x, [a for a, _ in K], [b for _, b in K])/44
        if p.co.x < 330 and p.co.z < -58: f *= 1-.10*min(1, max(0, (p.co.x-235)/30))*min(1, (-58-p.co.z)/20)
        p.co.y *= f
    mod(st, 'SMOOTH', factor=.5, iterations=10)
    cut(st, box(300, 540, -14, 40, 35.4), rod(330, 830, 16.9, 0, 0, 40, ch=.1))                      # inletting for the action, barrel channel
    cut(st, box(405, 475, -20, 60, 24))
    mod(st, 'DECIMATE', ratio=min(1, 6800/ (len(st.data.polygons)*2)))
    tag(st, 'kevlar', 'skin', 50)
    pad = sweep([(-13, -75.5, 0, 60.5, 19.5, 2.6), (-11, -75.5, 0, 62.5, 20.8, 2.6), (7, -75.5, 0, 63, 21.2, 2.6), (8.5, -75.5, 0, 63, 21.1, 2.6)], 44, 2); tag(pad, 'rubber', '', 60)
    tag(sweep([(8, -75.5, 0, 63.4, 21.4, 2.6), (10.5, -75.5, 0, 63.4, 21.4, 2.6)], 44, 1), 'poly', '', 60)       # white-line spacer, in black
    # ---- barrelled action ----
    rc = rod(345, 522, 17.2, 0, 0, 48, ch=.8); add(rc, box(326, 420, -17, -4, 25))
    tang = plate([[306, -13], [330, -17], [352, -17], [352, 6], ['q', 335, 4, 322, -6]], 19); bevel(tang, 3, 3); add(rc, tang)
    cut(rc, rod(300, 480, 9.4, 0, 0, 32, ch=.1), box(402, 476, 1.5, 30, 40, 14), box(394, 477, 9, 30, 30, 0)) # bolt way and ejection port, open on the right
    cut(rc, box(362, 376, -9, 30, 30, 18))                                                               # bolt handle notch
    bevel(rc, .5, 2, 40); tag(rc, 'blued', '', 35)
    tag(bevel(cut(plate([[522, -21], [527, -21], [527, 17], [522, 17]], 30), rod(515, 530, 12, ch=.1)), .6), 'steel')   # recoil lug
    br = ring([[526, 14.5], [527, 15.4], [585, 15.4], [680, 13.2], [1176, 10.6], [1180.4, 10.2], [1181, 9.4], [1179, 6.6], [1178.6, 3.9]], 0, 0, 48); engrave(br, 'BLOCK STRIKE  MOD 700 P', 650, 0, 3.8, -1, 13.4, .8); engrave(br, '.308 WIN', 650, 0, 3.8, 1, 13.4, .8); tag(br, 'blued', '', 30)
    tag(rod(1150, 1178.4, 3.85, 0, 0, 20), 'hole')
    # bolt body with its shroud, fluted knob on a swept handle
    tag(rod(338, 474, 8.9, 0, 0, 36), 'stainless', 'bolt'); tag(bevel(box(440, 474, -3, 6, 5, 9.5), 1), 'steel', 'bolt')   # extractor claw
    sh = ring([[300, 5], [301.5, 8.5], [309, 10.8], [334, 11.8], [345, 11.8]], 0, 0, 36); cut(sh, box(296, 312, -2.2, 2.2, 6)); tag(sh, 'blued', 'bolt')
    tag(rod(297, 306, 3.4, 0, 0, 20), 'steel', 'bolt')                                                      # cocking piece
    hd = sweep([(369, 2, 0, 5.8, 5.6, 2.4), (369.2, 2, 0, 5.8, 5.6, 2.4)], 20, 1); bpy.data.objects.remove(hd)
    pts = [(369, -1, 8), (368, -4, 20), (364, -10, 33), (355, -19, 44), (344, -29, 51), (338, -35, 54)]; rr = [6, 5.6, 4.8, 4.4, 4.6, 5]
    V, F = [], []; seg = 20
    for i, (u, v, x) in enumerate(pts):
        a = Vector(pts[max(i-1, 0)]); b = Vector(pts[min(i+1, len(pts)-1)]); d = (b-a).normalized(); s1 = d.cross(Vector((0, 1, 0))).normalized(); s2 = d.cross(s1)
        for k in range(seg): t = 2*math.pi*k/seg; p = Vector((u, v, x)) + (s1*math.cos(t) + s2*math.sin(t))*rr[i]; V.append((p[0], -p[2], p[1]))
    for i in range(len(pts)-1):
        for k in range(seg): F.append([i*seg+k, i*seg+(k+1) % seg, (i+1)*seg+(k+1) % seg, (i+1)*seg+k])
    h = mesh(V, F+[list(range(seg)), list(range((len(pts)-1)*seg, len(pts)*seg))]); mod(h, 'SUBSURF', levels=1); tag(h, 'blued', 'bolt', 60)
    kn = sweep([(343, -29.5, -128, 5.4, 5.4, 2), (340, -33, -128, 9.2, 9.2, 2), (335, -39, -128, 11.2, 11.2, 2), (330, -45, -128, 9.6, 9.6, 2), (327.5, -48, -128, 5, 5, 2), (327, -48.6, -128, 1, 1, 2)], 28, 4); move(kn, x=54, rot=(0, 0, 0)); tag(kn, 'blued', 'bolt', 60)
    # safety, bolt stop, action screws
    sf = plate([[322, -12], [338, -11], [338, -5], [330, -4], ['q', 322, -2, 318, 4], [313, 3], ['q', 314, -6, 322, -12]], 3, 14.5); bevel(sf, .8); tag(sf, 'steel')
    tag(bevel(box(352, 392, -8, -3, 2, -17.4), .6), 'steel')
    # ---- bottom metal, trigger guard, trigger ----
    tg = plate([[318, -50], [470, -50], [470, -61.5], [392, -61.5], ['q', 384, -62, 383, -68], ['q', 380, -89, 352, -89], ['q', 330, -89, 326, -70], ['q', 325, -62, 318, -61.5]], 15.5)
    cut(tg, plate([[330, -61], [379, -61], ['q', 378, -85, 352, -85.5], ['q', 334, -85, 330.5, -70]], 30)); bevel(tg, 1.4, 3); tag(tg, 'blued')
    fp = box(392, 468, -61.5, -50, 21); bevel(fp, 2, 3); tag(fp, 'blued')
    tag(bevel(box(384, 391, -66, -58, 8), 1), 'steel')
    tr = plate([[352, -46], [361, -46], ['q', 361, -60, 354, -70], ['q', 350, -77, 343, -79], [341.5, -76.5], ['q', 349, -70, 351, -60], ['q', 352, -54, 352, -46]], 8); bevel(tr, 1.6, 3); tag(tr, 'steel')
    for u in (324, 474): tag(rod(-62.4, -58, 4.2, 0, 0, 20, 'v', u), 'steel')
    for u, v in ((70, -128), (712, -51), (752, -46)):                                                       # sling studs
        tag(rod(v-6, v+6, 2.6, 0, 0, 16, 'v', u), 'steel'); s = ring([[-2.2, 5.4], [2.2, 5.4]], v-8, 0, 24, 'x', u); cut(s, ring([[-4, 2.6], [4, 2.6]], v-8, 0, 20, 'x', u)); bevel(s, .6); tag(s, 'steel')
    # ---- one-piece rail and two rings ----
    rl = box(352, 512, 14, 24, 21)
    cut(rl, rod(340, 530, 17.3, 0, 0, 48, ch=.1))
    for k in range(15): cut(rl, box(357.5+k*10, 362.8+k*10, 21, 30, 40))
    both(lambda s: cut(rl, plate([[340, 0]]*0 or [[340, 20.5], [530, 20.5], [530, 16.5], [340, 16.5]], 3, s*11.2)))
    bevel(rl, .5, 1, 40); tag(rl, 'anod')
    both(lambda s: [tag(rod(24.0, 24.9, 2.6, 0, 0, 16, 'v', u), 'steel') for u in (373, 493)] if s > 0 else None)
    C = 47
    for u in (388, 474):
        q = ring([[u-11, 20.5], [u+11, 20.5]], C, 0, 44); add(q, box(u-11, u+11, 22, C-6, 25)); cut(q, rod(u-20, u+20, 14.9, C, 0, 44, ch=.1)); both(lambda s: cut(q, box(u-20, u+20, C-.6, C+.6, 12, s*20)))
        both(lambda s: add(q, box(u-10.4, u+10.4, C-7, C-.9, 5, s*20.4), box(u-10.4, u+10.4, C+.9, C+7, 5, s*20.4))); bevel(q, .7, 2, 40); tag(q, 'anod')
        for s in (-1, 1):
            for d in (-5.5, 5.5): tag(rod(C+6, C+9, 2.2, 0, s*20.6, 14, 'v', u+d), 'steel')
        nut = knurl(12, 19, 6.5, 6, 21, 0, 'x', u, .5); tag(nut, 'steel'); tag(bevel(box(u-10, u+10, 17, 27, 4, -12.5), 1), 'anod')
    # ---- Mark 4 style 10x40 scope ----
    sc = ring([[318, 17.6], [318.6, 20.4], [320.5, 21.4], [333, 21.6], [335, 21], [360, 20.4], [370, 17.6], [377, 15.2], [560, 15.2], [580, 17.4], [606, 23.4], [612, 24.4], [650, 24.6], [652, 24], [652.6, 22.6], [648, 21.4]], C, 0, 56); tag(sc, 'scopeb', 'skin', 28)
    tag(knurl(336, 346, 22.3, 36, C, 0, 'u', 0, .5), 'rubber', '', 30)
    tag(ring([[319.5, 17.6], [319.6, .1]], C, 0, 40), 'glass', 'back'); tag(ring([[647.2, 21.4], [648.4, 12], [648.8, .1]], C, 0, 40), 'glass')
    tb = sweep([(414, C, 0, 15.2, 15.2, 2), (418, C, 0, 19.5, 19.5, 2.8), (432, C, 0, 20.5, 20.5, 3.2), (446, C, 0, 19.5, 19.5, 2.8), (450, C, 0, 15.2, 15.2, 2)], 40, 4); tag(tb, 'scopeb', 'skin', 40)
    for ax, s in (('v', 1), ('x', 1), ('x', -1)):                                                          # elevation, windage and focus knobs
        a0 = C+18 if ax == 'v' else 18*s; q = lambda a, b: (a, b) if s > 0 else (b, a)
        def kn_(a, b, r, n=0, mat='scopeb', d=.6):
            a, b = sorted((a0+s*a, a0+s*b)); v = 0 if ax == 'v' else C
            o = knurl(a, b, r, n, v, 0, ax, 432, d) if n else rod(a, b, r, v, 0, 40, ax, 432, .5); tag(o, mat, '', 30)
        kn_(0, 4, 12.5); kn_(4, 9.5, 13.6); kn_(9.5, 10, 12.9, 0, 'stainless'); kn_(10, 22, 13.4, 30); kn_(22, 23.6, 11.2)
        kn_(23.6, 24.4, 4.4, 0, 'steel')
SPEC = dict(u0=420, muzzle=1181)
if __name__ == '__main__':
    reset(); build()
    render('/tmp/guns/r700_a.jpg', [((560, -2000, 0), (560, 0, -20), 1260), ((560, 2000, 0), (560, 0, -20), 1260), ((180, -420, 210), (420, 0, 0), 420)])
    print(len(PARTS), sum(len(o.data.polygons) for o, *_ in PARTS), sorted(((len(o.data.polygons), m) for o, m, *_ in PARTS), reverse=True)[:12])
