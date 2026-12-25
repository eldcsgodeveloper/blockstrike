# colours, shine and relief of everything a soldier wears, worked out per texel from where it sits on the man and on its own piece:
# camouflage, fading, dust from the ground up, seams with their double stitching, hems, patches, bar tacks. Millimetres throughout.
import numpy as np, cv2, ctypes, os, math
L_ = ctypes.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'ras.so')); fp = lambda a: a.ctypes.data_as(ctypes.c_void_p)
def raster(px, uv, A, ids):
    O = np.zeros((px*px, A.shape[2]), np.float32); I = np.full(px*px, -1, np.int32); uv, A, ids = np.ascontiguousarray(uv, np.float32), np.ascontiguousarray(A, np.float32), np.ascontiguousarray(ids, np.int32)
    L_.raster(px, px, ctypes.c_long(len(uv)), fp(uv), fp(A), A.shape[2], fp(ids), fp(O), fp(I)); return O.reshape(px, px, -1), I.reshape(px, px)
def h(s): return np.array([int(s[i:i+2], 16) for i in (0, 2, 4)], np.float32)
# name: colour, second tone, worn edge colour, how worn, roughness, metal, kind (0 hard, 1 cloth, 2 nylon, 3 leather and rubber, 4 knitted, 5 lens)
HARD = dict(pol=('2a2c2e', '232527', '55585a', .5, .52, 0, 0), polT=('6a5f49', '5d533f', '8a7f66', .5, .55, 0, 0), foam=('18191b', '1d1e20', '2a2b2d', .1, .97, 0, 3), lens=('0e1213', '141a1b', '141a1b', 0, .08, 0, 5), lensA=('2c2013', '3a2a16', '3a2a16', 0, .07, 0, 5), gun=('2c2e30', '242628', '7c7f82', .7, .4, .7, 0), white=('cfcfc8', 'c0c0b8', '9a9a92', .3, .6, 0, 0), paintR=('8c2f26', '7b261e', '6b6058', .3, .6, 0, 0), sole=('1f1e1d', '191817', '35322f', .4, .9, 0, 3))
PAL = dict(
 ct_a=dict(cloA=('505a65', '4a535d', '74808b', .5, .93, 0, 1), helm=('3b434c', '353c44', '69727b', .5, .88, 0, 1), ny=('2f3338', '292d31', '555b61', .55, .86, 0, 2), web=('24272b', '1f2225', '4a4f54', .5, .86, 0, 2), webK=('1d1f21', '191b1d', '3c4043', .4, .85, 0, 2), scarfA=('2f353c', '2a2f35', '525a62', .3, .97, 0, 4), glovT=('25272a', '1f2123', '4b4e51', .4, .84, 0, 2), bootT=('2a2826', '232120', '57524c', .6, .68, 0, 3), polT=('33383e', '2d3237', '666c72', .5, .6, 0, 0), badge=('3b5f86', '37597e', '6a84a0', .2, .8, 0, 1)),
 t_a=dict(cloC=('76603f', '6b5639', '9f8a68', .55, .94, 0, 1), panC=('635c47', '59523f', '8b836b', .55, .94, 0, 1), nyB=('4a3c2a', '413524', '7a684e', .6, .88, 0, 2), webK=('2b2620', '25211b', '574e42', .5, .87, 0, 2), web=('4a4938', '403f30', '6b6a55', .5, .88, 0, 2), magK=('3a2c22', '32261d', '6a5644', .6, .55, .1, 0), knitD=('3a2a26', '32241f', '5e4a42', .3, .97, 0, 4), scarfC=('873b2b', '783325', 'a86a58', .3, .97, 0, 4), glovK=('2b2620', '24201b', '564c40', .5, .84, 0, 3), bootT=('6b4c30', '5c4028', '9a7a58', .7, .74, 0, 3), polT=('4a4030', '423929', '7a6c56', .5, .6, 0, 0)))
CAMO = dict(ct_a=dict(cloA=[('39434e', 13, .535, (1, 1, .55)), ('2a3038', 8, .585, (1, 1, .5)), ('66707a', 6, .63, (1, 1, .5))], helm=[('2a3038', 7, .56, (1, 1, .6)), ('59646f', 5, .60, (1, 1, .6))]), t_a=dict())
def dilate(a, M, n):
    a = a.copy(); M = M.copy(); k = np.ones((3, 3), np.uint8)
    for _ in range(n):
        e = (cv2.dilate(M, k) > 0) & (M == 0)
        if not e.any(): break
        w = cv2.blur(M.astype(np.float32), (3, 3)); f = cv2.blur((a*(M[..., None] if a.ndim == 3 else M)).astype(np.float32), (3, 3)); a[e] = (f/np.maximum(w, 1e-6)[..., None] if a.ndim == 3 else f/np.maximum(w, 1e-6))[e]; M[e] = 1
    return a
def paint(name, D, base_nor, aoe, px=4096):
    """D: tri uv (n,3,2, down), P (cm), N, mat id, names, cuff edges, joints; base_nor: tangent normals baked from the draped cloth; aoe: wide shade, sharp edges, close shade"""
    global H, dark, thread
    pal = {**HARD, **PAL[name]}; nm = D['names']; uv, P, N = D['uv'], D['P'], D['N']; nt = len(uv)
    ar3 = np.linalg.norm(np.cross(P[:, 1]-P[:, 0], P[:, 2]-P[:, 0]), axis=1); d = uv[:, 1:]-uv[:, :1]; ar2 = np.abs(d[:, 0, 0]*d[:, 1, 1]-d[:, 0, 1]*d[:, 1, 0]); 
    kind = np.array([pal[n][6] for n in nm]); cloth = D['cloth'] == 1; mm = np.where(cloth, math.sqrt(ar3[cloth].sum()/ar2[cloth].sum()), math.sqrt(ar3[~cloth].sum()/ar2[~cloth].sum()))*10/px   # mm across one texel
    print('mm per texel: clothes %.2f, kit %.2f' % (mm[cloth][0], mm[~cloth][0]), flush=True)
    O, I = raster(px, uv, np.concatenate([P, N, np.repeat(mm[:, None, None], 3, 1)], 2).astype(np.float32), np.arange(nt)); M = (I >= 0).astype(np.uint8); MM = np.maximum(O[..., 6], .05)
    # ---- how far each texel is from the rim of its own flat piece, and how far along that rim
    e = np.sort(D['tv'][:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2), 1); q = np.arange(nt).repeat(3); c = uv[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2, 2); w3 = P[:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2, 3)
    key = e[:, 0].astype(np.int64)*len(uv)*3+e[:, 1]; un, inv, cnt = np.unique(key, return_inverse=True, return_counts=True); rim = cnt[inv] == 1; c, w3, rv = c[rim], w3[rim], e[rim]
    S = np.zeros((px, px), np.float32); B = np.ones((px, px), np.uint8); follow = {}
    for i, (a, b) in enumerate(rv): follow.setdefault(int(a), []).append(i); follow.setdefault(int(b), []).append(i)
    ln = np.linalg.norm(w3[:, 1]-w3[:, 0], axis=1)*10; s0 = np.full(len(rv), -1.0); fl = np.zeros(len(rv), bool)
    raw = c   # each rim edge, walked round its loop so the stitches run on
    ends = [(int(a), int(b)) for a, b in rv]
    for i in range(len(rv)):
        if s0[i] >= 0: continue
        s = 0.; j = i; at = ends[i][0]
        while j is not None and s0[j] < 0:
            s0[j] = s; fl[j] = ends[j][0] != at; s += ln[j]; at = ends[j][1] if ends[j][0] == at else ends[j][0]; j = next((k for k in follow[at] if s0[k] < 0), None)
    tvraw = D['tv'][:, [[0, 1], [1, 2], [2, 0]]].reshape(-1, 2)[rim]; swap = tvraw[:, 0] > tvraw[:, 1]; c = np.where(swap[:, None, None], c[:, ::-1], c)
    for i in range(len(rv)):
        a, b = c[i]*px-.5; n = max(2, int(np.hypot(*(b-a))*1.5)+1); t = np.linspace(0, 1, n); X = np.round(a[0]+(b[0]-a[0])*t).astype(int).clip(0, px-1); Y = np.round(a[1]+(b[1]-a[1])*t).astype(int).clip(0, px-1); S[Y, X] = s0[i]+(1-t if fl[i] else t)*ln[i]; B[Y, X] = 0
    dist, lab = cv2.distanceTransformWithLabels(B, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL); zl = np.zeros(lab.max()+1, np.float32); zl[lab[B == 0]] = S[B == 0]; along = zl[lab]; dist *= MM; del lab, S
    nc, cc = cv2.connectedComponents(((M == 1) & (B == 1)).astype(np.uint8)); wide = np.zeros(nc, np.float32); np.maximum.at(wide, cc.ravel(), dist.ravel()); wide = wide[cc]; wide[cc == 0] = 0; del cc
    G = dict(M=M, MM=MM, dist=dist, along=along, wide=wide); out = {k: np.zeros((px, px, 4 if k == 'kind' else 3), np.uint8) for k in ('col', 'nor', 'orm', 'kind')}; step = 512; ov = 16
    for y0 in range(0, px, step):
        ya, yb = max(0, y0-ov), min(px, y0+step+ov); sh = (yb-ya, px); I_ = I[ya:yb]; M, MM, dist, along, wide = (G[k][ya:yb] for k in ('M', 'MM', 'dist', 'along', 'wide')); Q = np.ascontiguousarray(O[ya:yb, :, :3].reshape(-1, 3)); Nn = O[ya:yb, :, 3:6]
        mid = np.where(I_ >= 0, D['mat'][np.maximum(I_, 0)], -1); K = np.where(I_ >= 0, kind[np.maximum(mid, 0)], -1); isc = (I_ >= 0) & cloth[np.maximum(I_, 0)]; K = K.astype(np.int8); mid = mid.astype(np.int8)
        x, y, z = (Q[:, i].reshape(sh) for i in range(3))
        def fbm(sx, sy=None, sz=None, o=4, r=.55, s=1): a = np.empty(sh[0]*px, np.float32); L_.fbm(fp(Q), fp(M), ctypes.c_long(sh[0]*px), *(ctypes.c_float(v) for v in (sx, sy or sx, sz or sx)), o, ctypes.c_float(r), s, fp(a)); return a.reshape(sh)
        big, mid_, fine = fbm(14, o=4, s=1), fbm(2.2, o=4, s=2), fbm(.35, o=2, s=3)
        AO, E, A2 = (cv2.resize(aoe[ya//2:yb//2, :, i], (px, yb-ya), interpolation=cv2.INTER_LINEAR).astype(np.float32)/255 for i in range(3)); W = np.clip((1-E-.04)*4.5+(mid_-.5)*.9, 0, 1)
        H = np.zeros(sh, np.float32); dark = np.ones(sh, np.float32); thread = np.zeros(sh, np.float32)
        aa = lambda d, w: np.clip((w-np.abs(d))/np.maximum(MM, .3)+.5, 0, 1)
        def stitch(d, s, off, m, pitch=3.6, amt=1.):
            global H, dark, thread
            ph = np.mod(s, pitch)/pitch; q = aa(d-off, .42)*np.clip((.36-np.abs(ph-.5))*pitch/np.maximum(MM, .3)+.5, 0, 1)*m*amt; g = np.exp(-((d-off)/1.0)**2)*m*amt; H += q*.32-g*.30; dark *= 1-.24*g*(1-q); thread = np.maximum(thread, q)
        kit2 = (K == 2)&(~isc); stitch(dist, along, 4.2, kit2*(wide > 13)); stitch(dist, along, 2.4, kit2*((wide > 7) & (wide <= 13)))
        H += np.where(kit2 & (wide > 7), np.clip(dist/1.6, 0, 1)*.5, 0)
        # ---- the clothes' own seams, in space
        seamz = isc.astype(np.float32); arm = np.abs(x) > 23.5; J = D['joints']
        def line(d, s, m, flat=True):   # flat-felled seam: a raised band between two rows of stitching
            global H
            H += np.clip(1.6-np.abs(d)/3.2, 0, 1)*.42*m-np.exp(-((np.abs(d)-5.2)/.8)**2)*.12*m; stitch(np.abs(d), s, 3.4, m)
        for s in (1, -1):
            U, L, F = J['UpLeg'], J['Leg'], J['Foot']; k = np.clip((U[2]-z)/(U[2]-L[2]), 0, 1); k2 = np.clip((L[2]-z)/(L[2]-F[2]), 0, 1); cx = s*(U[0]+(L[0]-U[0])*k+(F[0]-L[0])*k2); cy = U[1]+(L[1]-U[1])*k+(F[1]-L[1])*k2; rx, ry = (x-cx)*s, -(y-cy); an = np.arctan2(ry, rx); rr = np.hypot(rx, ry)*10; leg = seamz*(z < 101)*(x*s > 0)*(~arm)
            line(an*rr, z*10, leg*(np.abs(an) < .6)); line((np.abs(np.abs(an)-math.pi))*rr*np.sign(an), z*10, leg*(np.abs(an) > 2.5)*(z < 84))
            fa = an-math.pi/2; du = np.abs(fa*rr)-82; dv = np.abs(z-55.5)*10-118; pk = np.maximum(du, dv); m = leg*(np.abs(fa) < 1.25); H += np.clip(-pk/1.2+.5, 0, 1)*.8*m; stitch(-pk, np.where(du > dv, z*10, fa*rr), 4, m*(pk < 2)); stitch(-pk, np.where(du > dv, z*10, fa*rr), 9, m*(pk < 2))   # doubled knee
            A, FA, HN = J['Arm'], J['ForeArm'], J['Hand']; sl = seamz*(x*s > 0)*arm; best = None
            for i, (a, b) in enumerate(((A, FA), (FA, HN))):
                a = np.array([a[0]*s, a[1], a[2]]); b = np.array([b[0]*s, b[1], b[2]]); dd = b-a; l = np.linalg.norm(dd); dd /= l; t = (x-a[0])*dd[0]+(y-a[1])*dd[1]+(z-a[2])*dd[2]; r = [x-a[0]-dd[0]*t, y-a[1]-dd[1]*t, z-a[2]-dd[2]*t]; rn = np.sqrt(sum(v*v for v in r)); on = (t < l) if i == 0 else (t >= 0); up = np.array([0, 0, 1.])-dd*dd[2]; up /= np.linalg.norm(up); sd = np.cross(dd, up); an2 = np.arctan2(sum(v*c for v, c in zip(r, sd)), -sum(v*c for v, c in zip(r, up))); m = sl*on*(rn < 14)
                if i == 1: m = m*((x-FA[0]*s)*dd[0]+(z-FA[2])*dd[2]+(y-FA[1])*dd[1] > 0)
                line(an2*rn*10, t*10, m*(np.abs(an2) < .8)); 
                if i == 0: line((t-1.5)*10, an2*rn*10, seamz*(x*s > 0)*(np.abs(t-1.5) < 2)*(rn < 13))
        tr = seamz*(~arm)*(z > 112); line(np.abs(np.abs(x))*10*np.sign(x)*1.0, z*10, tr*(y < -4)*(np.abs(x) < 2)*0+tr*(y > 2)*(np.abs(x) < 2)); line((np.arctan2(y+1.5, np.abs(x)))*np.hypot(x, y+1.5)*10, z*10, tr*(np.abs(x) > 8)*(np.abs(y+1.5) < 5)*(z < 140))
        if len(D['hem']):   # hems: sleeve ends, waist
            T = D['hem']; dh = np.full(sh, 99., np.float32); ys, xs = np.nonzero(isc & ((z < 32) | (np.abs(x) > 40) | (z > 104))); from scipy.spatial import cKDTree; dd, ii = cKDTree(T).query(np.stack([x[ys, xs], y[ys, xs], z[ys, xs]], 1), distance_upper_bound=4); dh[ys, xs] = np.minimum(dd, 99)*10
            an = (x+y*1.3)*10; stitch(dh, an, 17, seamz*(dh < 40)); stitch(dh, an, 22, seamz*(dh < 40)); H += seamz*np.clip((19-dh)/2, 0, 1)*.35
        # ---- colour
        col = np.zeros((*sh, 3), np.float32); ro = np.full(sh, .8, np.float32); me = np.zeros(sh, np.float32); cm = CAMO.get(name, {}); sm = lambda v, a, b: (lambda t: t*t*(3-2*t))(np.clip((v-a)/(b-a), 0, 1))
        for i, n in enumerate(nm):
            m = mid == i
            if not m.any(): continue
            a, b, wc, wk, r_, me_, kd = pal[n]; t = sm(big[m], .35, .65)[:, None]; c_ = h(a)*(1-t)+h(b)*t
            ro[m] = r_; me[m] = me_*(1-.6*(AO[m] < .4)); col[m] = c_
        for n, Ls in cm.items():
            if n not in nm: continue
            m = mid == nm.index(n)
            for q_, (cc_, sc, th, st) in enumerate(Ls): v = fbm(sc*1.5, sc*1.5, sc*1.5*st[2], 5, .56, 30+q_); a_ = np.clip((v-th)/.012+.5, 0, 1)*m; col = col*(1-a_[..., None])+h(cc_)*a_[..., None]; del v, a_
        if name == 't_a' and 'scarfC' in nm:   # a woven check with a paler thread
            m = mid == nm.index('scarfC'); an = np.arctan2(x, -(y+3))*11; zz = z*1.0+.25*np.sin(an*.7); g = np.maximum(np.clip(1.2-np.abs(np.mod(an, 2.6)-1.3)/.16, 0, 1), np.clip(1.2-np.abs(np.mod(zz, 2.3)-1.15)/.14, 0, 1)); g = np.maximum(g*.85, 1.0*(np.hypot(np.mod(an, 2.6)-1.3, np.mod(zz, 2.3)-1.15) < .36))*m*(.55+.6*mid_); col = col*(1-.72*g[..., None])+h('d8c39c')*.72*g[..., None]
        f3 = lambda a: a[..., None]
        wkA = np.zeros(sh, np.float32); wc = np.zeros((*sh, 3), np.float32)
        for i, n in enumerate(nm): m = mid == i; wkA[m] = pal[n][3]; wc[m] = h(pal[n][2])
        fade = np.clip(W*wkA*(.5+.9*mid_)*np.where(isc, .55, 1), 0, 1)*.75; col = col*(1-f3(fade))+wc*f3(fade); soft = isc | (K == 4)
        rub = np.zeros(sh, np.float32)     # clothes go pale where they rub: knees, seat, elbows, shoulders
        for c_, r_ in ((( 15.2, -12, 55), 9), ((-15.2, -12, 55), 9), ((9, 10, 95), 11), ((-9, 10, 95), 11), ((37.5, 4, 124), 8), ((-37.5, 4, 124), 8)): rub += np.exp(-((x-c_[0])**2+(y-c_[1])**2+(z-c_[2])**2)/r_**2)
        k = np.clip(rub, 0, 1)*isc*.34*(.4+1.1*mid_); col = col*(1-f3(k))+wc*f3(k); thc = np.where(f3(isc), wc*.75+col*.25, wc*.5+col*.5); col = col*(1-f3(thread)*.55)+thc*f3(thread)*.55
        col *= f3(dark)*(1+.10*f3(big-.5)+.16*f3(mid_-.5)+.10*f3(fine-.5))
        dust = np.clip(1.15-z/46, 0, 1)**2.0*(.25+1.0*big*mid_*2)*.46+.34*np.clip(rub, 0, 1)*sm(mid_, .35, .7)*(z < 70)+.20*sm(big+.25*(mid_-.5), .52, .72); dust = np.clip(dust, 0, .72)*(K != 5)*np.clip(.55+Nn[..., 2]*.5, .25, 1); dc = h('a8946f') if name[0] == 't' else h('98896c'); col = col*(1-f3(dust))+dc*f3(dust)
        gr = np.clip((1-A2)*1.1+(mid_-.5)*.5, 0, 1)*.45*(K != 5); col = col*(1-f3(gr))+h('241f19')*f3(gr)*.7+col*f3(gr)*.3; col *= f3(1-.28*(1-AO))
        ro = ro+(mid_-.5)*.10+dust*.22-fade*np.where(K == 0, .12, 0)+(fine-.5)*.06; ro = np.where(K == 5, .07+.12*mid_*mid_, np.clip(ro, .25, 1)); me = me*(1-dust)*(1-gr)
        # ---- relief
        H += (mid_-.5)*np.select([K == 3, K == 0, K == 2], [.5, .08, .22], .10); H += np.where(K == 3, (fine-.5)*.34, 0)
        if (K == 4).any(): an = np.arctan2(x, -(y+4)); m = (K == 4); rib = np.abs(np.sin(an*62))*.9 if name == 't_a' else np.abs(np.sin(an*46))*.25; H += np.where(m & (mid == (nm.index('knitD') if 'knitD' in nm else nm.index('scarfA') if 'scarfA' in nm else -1)), rib, 0)
        H = np.where(M == 1, H, 0); Hd = dilate(H, M, 3); gx, gy = cv2.Sobel(Hd, cv2.CV_32F, 1, 0, ksize=3)/8/MM, cv2.Sobel(Hd, cv2.CV_32F, 0, 1, ksize=3)/8/MM; g = 1.0; n = base_nor[ya:yb].astype(np.float32)/127.5-1; n[..., 2] = np.maximum(n[..., 2], .15); n = np.stack([n[..., 0]/n[..., 2]-gx*g, n[..., 1]/n[..., 2]+gy*g, np.ones(sh, np.float32)], 2); n /= np.linalg.norm(n, axis=2, keepdims=True)
        # which weave the game draws up close: cloth, nylon, leather, knit
        wv = np.stack([(K == 1) | (K == 4), (K == 2), (K == 3) | (K == 4), isc], 2).astype(np.uint8)*255
        col = dilate(col.clip(0, 255), M, 10); n = dilate(n, M, 10); orm = dilate(np.stack([np.clip(.25+.75*np.minimum(AO, .4+.6*A2), 0, 1), ro, me], 2)*255, M, 10); wv = dilate(wv.astype(np.float32), M, 10)
        for k, a in (('col', col), ('nor', (n+1)*127.5), ('orm', orm), ('kind', wv)): out[k][y0:y0+step] = a[y0-ya:y0-ya+min(step, px-y0)].clip(0, 255).astype(np.uint8)
    return dict(**out, mm=(float(mm[cloth][0]*px), float(mm[~cloth][0]*px)))

def colours(name, DD, nr, ao, PX):
    import json
    r = paint(name, DD, nr, ao, PX); tex = {}
    for k in ('col', 'nor', 'orm', 'kind'): cv2.imwrite(f'/tmp/sol2/out/{name}_{k}.png', cv2.cvtColor(r[k], cv2.COLOR_RGBA2BGRA if r[k].shape[2] == 4 else cv2.COLOR_RGB2BGR), [cv2.IMWRITE_PNG_COMPRESSION, 1])
    json.dump(dict(mm=r['mm']), open(f'/tmp/sol2/out/{name}_mm.json', 'w'))
    for k in ('col', 'nor', 'orm'): p = f'/tmp/sol2/out/{name}_{k}.webp'; a = r[k][..., ::-1]; cv2.imwrite(p, a if k != 'orm' else cv2.resize(a, (PX//2, PX//2), interpolation=cv2.INTER_AREA), [cv2.IMWRITE_WEBP_QUALITY, 88]); tex[k] = p
    return tex
if __name__ == '__main__':
    import sys, pickle, resource
    for n in sys.argv[1:]: L = list(pickle.load(open(f'/tmp/sol2/out/{n}.pkl', 'rb'))); colours(n, *L, L[1].shape[0]); print('painted', n, resource.getrusage(resource.RUSAGE_SELF).ru_maxrss//1024, 'MB', flush=True)
