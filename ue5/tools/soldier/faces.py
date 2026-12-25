# Heads (1.33.0): the head gets a picture of its own, seven times the pixels it had. The soft original gives the broad colours; pores,
# stubble, wrinkles, scars, dirt and sweat are painted from where each texel sits on this man's face. Also writes a matching relief and gloss.
from bodylib import *
import cv2
U0, U1, V0, V1 = .632, 1.0, .17, .862; TW, TH = 1024, 1920
def noise(sh, s, seed, oct=1):
    R = np.random.default_rng(seed); o = np.zeros(sh, np.float32); a = 1; n = 0
    for k in range(oct): q = max(1.2, s/2**k); m = R.random((int(sh[0]/q)+3, int(sh[1]/q)+3), np.float32); o += a*cv2.resize(m, (sh[1], sh[0]), interpolation=cv2.INTER_CUBIC); n += a; a *= .55
    return o/n
def raster(uv, tri, A):
    """per-texel interpolation of vertex values over the head's layout"""
    O = np.zeros((TH, TW, A.shape[1]), np.float32); M = np.zeros((TH, TW), bool); p = np.stack([(uv[:, 0]-U0)/(U1-U0)*TW, (uv[:, 1]-V0)/(V1-V0)*TH], 1)
    for t in tri:
        a, b, c = p[t]; x0, x1 = int(max(0, np.floor(min(a[0], b[0], c[0])-1))), int(min(TW, np.ceil(max(a[0], b[0], c[0])+2))); y0, y1 = int(max(0, np.floor(min(a[1], b[1], c[1])-1))), int(min(TH, np.ceil(max(a[1], b[1], c[1])+2)))
        if x1 <= x0 or y1 <= y0: continue
        X, Y = np.meshgrid(np.arange(x0, x1)+.5, np.arange(y0, y1)+.5); d = (b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1])
        if abs(d) < 1e-9: continue
        w1 = ((X-a[0])*(c[1]-a[1])-(c[0]-a[0])*(Y-a[1]))/d; w2 = ((b[0]-a[0])*(Y-a[1])-(X-a[0])*(b[1]-a[1]))/d; w0 = 1-w1-w2; m = (w0 > -.02) & (w1 > -.02) & (w2 > -.02)
        if m.any(): O[y0:y1, x0:x1][m] = (w0[..., None]*A[t[0]]+w1[..., None]*A[t[1]]+w2[..., None]*A[t[2]])[m]; M[y0:y1, x0:x1] |= m
    return O, M
def spread(a, M, n=24):
    M = M.copy(); a = a.copy(); k = np.ones((3, 3), np.uint8)
    for _ in range(n):
        g = cv2.dilate(M.astype(np.uint8), k) > 0; e = g & ~M
        if not e.any(): break
        w = cv2.blur(M.astype(np.float32), (3, 3)); f = cv2.blur(np.where(M[..., None], a, 0).astype(np.float32), (3, 3)); f = f if f.ndim == 3 else f[..., None]; a[e] = (f/np.maximum(w, 1e-6)[..., None])[e]; M = g
    return a
def head(g, name, src, cfg):
    d = g.get('Skin'); P, N, uv, I = toB(d['P']), np.stack([d['N'][:, 0], -d['N'][:, 2], d['N'][:, 1]], 1), d['UV'], d['I']
    ok = ((uv[:, 0] > U0) & (uv[:, 0] < U1) & (uv[:, 1] > V0) & (uv[:, 1] < V1))[I].all(1); lo = cfg.get('hide', None); E = float(toB(g.get('Eyes')['P'])[:, 2].mean())
    if lo is not None: ok &= P[I][:, :, 2].max(1) > E+lo
    far = ~((uv[:, 0] > U0) & (uv[:, 0] < U1) & (uv[:, 1] > V0) & (uv[:, 1] < V1)); mouth = (np.abs(P[:, 0]) < 4) & (P[:, 2] > E-10.5) & (P[:, 2] < E-4) & (P[:, 1] > -16) & (P[:, 1] < -5)   # the neck's lower ring sits on the body's layout
    extra = I[(~ok) & (~(far[I] & mouth[I]).any(1)) & (P[I][:, :, 2].max(1) < E-4) & (P[I][:, :, 2].max(1) > (E+lo if lo is not None else -1))]; I0 = I; I = I[ok]; uv = uv.copy()
    O, M = raster(uv, I, np.concatenate([P, N], 1)); x, y, z = O[..., 0], O[..., 1], O[..., 2]-E; ax = np.abs(x); ny = -O[..., 4]; nz = O[..., 5]; sh = (TH, TW); G = lambda v, c, s: np.exp(-((v-c)/s)**2)
    h0, w0 = src.shape[:2]; a = src[int(V0*h0):int(V1*h0), int(U0*w0):int(round(U1*w0)), :3]; a = cv2.resize(a, (TW, TH), interpolation=cv2.INTER_CUBIC).astype(np.float32); a = cv2.bilateralFilter(a, 7, 18, 5); lum = a.mean(2, keepdims=True); mean = np.array(cfg['tone'][::-1], np.float32)*255
    a = lum+(a-lum)*.72; front = np.clip((-y-3)/6, 0, 1); a *= mean/np.median(a[M & (front > .6) & (z > -4) & (z < 5) & (np.abs(z) > 1.5)], 0); seed = cfg['seed']
    # ---- relief in tenths of a millimetre
    H = np.zeros(sh, np.float32); R = np.random.default_rng(seed); wh = R.random(sh, np.float32)
    pore = cv2.GaussianBlur(wh, (0, 0), 1.5); pore = (pore-pore.mean())/pore.std(); fine = cv2.GaussianBlur(R.random(sh, np.float32), (0, 0), 3.2); fine = (fine-fine.mean())/fine.std(); por = -np.clip(pore-.55, 0, 2)*(.5+.6*G(ax, 1.5, 3)*front)-.18*np.abs(fine); H += por*.55
    n1 = (noise(sh, 90, seed+1, 3)-.5)*2; n2 = (noise(sh, 30, seed+2, 3)-.5)*2; age = cfg.get('age', 1); W = np.zeros(sh, np.float32)
    def line(dist, width, depth): return depth*np.exp(-(dist/width)**2)
    for k, zz in enumerate((3.4, 4.5, 5.6)): W += line(z-zz-.35*np.cos(x*.55)-.25*n1, .10+.03*k, 1.6)*G(x, 0, 4.2-.4*k)*(.7+.5*n2)*(z > 2.2)          # forehead
    for s in (-1, 1): W += line(x-s*(.62+.10*(z-1.4))-.06*n2, .07, 1.5)*G(z, 1.7, .9)*front                                                       # frown
    for k in range(5): q = np.arctan2(z+.25, ax-4.3); r = np.hypot(z+.25, ax-4.3); W += line((q-(-.55+.27*k)-.10*n2)*np.maximum(r, .5), .055, 1.2)*np.clip((r-.4)/.4, 0, 1)*np.clip((2.4-r)/1.2, 0, 1)*(ax > 4.1)  # crow's feet
    fold = ax-(1.75+np.clip(-4.2-z, 0, 4)*.42+np.clip(z+4.2, 0, 2)*-.35); W += line(fold-.08*n2, .17, 3.0)*np.clip((-z-3.6)/.8, 0, 1)*np.clip((z+8.0)/1.2, 0, 1)*front*1.0                                     # nose to mouth
    bag = z-(-1.35-.28*np.cos((ax-3.1)*.95)); W += line(bag, .10, 1.8)*G(ax, 3.1, 1.25)*front; W += line(z-1.05-.12*np.cos(ax-3.1), .07, 1.3)*G(ax, 3.1, 1.3)*front
    W *= age; H -= W; H += .8*n2*cv2.GaussianBlur((front > .2).astype(np.float32), (0, 0), 9)*.5
    # ---- colour
    f3 = lambda m: m[..., None]; red = np.array([.80, .84, 1.10], np.float32); nose = G(ax, 0, 1.5)*G(z, -3.9, 1.7)*front; cheek = G(ax, 4.2, 1.9)*G(z, -3.2, 1.9)*front; ear = cv2.GaussianBlur((ax > 7.0).astype(np.float32), (0, 0), 14)*G(z, -1.5, 2.6)
    a *= 1+(red-1)*f3(np.clip(.75*nose+(.45*cheek)+.35*ear, 0, 1)); sock = G(ax, 3.1, 1.7)*G(z, .1, 1.15)*front; a *= 1-f3(sock)*np.array([.10, .16, .18], np.float32); under = G(ax, 2.9, 1.2)*G(z, -1.0, .5)*front; a *= 1-f3(under)*np.array([.06, .17, .20], np.float32)
    lipm = np.clip(((a[..., 2]-a[..., 1])/np.maximum(a.mean(2), 1)-.42)*5, 0, 1)*G(ax, 0, 2.6)*G(z, -7.0, 1.1)*front; lipm = cv2.GaussianBlur(lipm.astype(np.float32), (0, 0), 3); a = a*(1-f3(lipm)*.62)+f3(lipm)*.62*mean*np.array([.50, .52, .80], np.float32)
    a *= 1+f3(.055*n1+.05*n2+.030*fine-.035*np.clip(pore, -1, 2)); a *= 1-f3(np.clip(W, 0, 3)*.10)
    fr = cv2.GaussianBlur((R.random(sh) > .9996).astype(np.float32), (0, 0), 1.9); fr /= max(1e-6, fr.max()); a *= 1-f3(np.clip(fr*1.4, 0, 1)*front)*np.array([.30, .24, .16], np.float32)*cfg.get('freckle', .6)
    # stubble: short strokes, denser on the chin, the lip and the jaw; the scalp is shaved close
    jaw = np.clip((-z-5.6+.42*np.clip(ax-2.6, 0, 5)+.8*n1+.5*n2)/2.2, 0, 1)*np.clip((z+12.0)/3.5, 0, 1); lipup = G(ax, 0, 2.4)*G(z, -5.75, .65); beard = np.clip(np.maximum(jaw*np.clip((9.0-ax)/1.4, 0, 1)*np.clip((-y+3.5)/3, 0, 1), lipup)*(1-lipm*1.2)-.9*G(ax, 0, 1.2)*G(z, -8.2, .35), 0, 1)
    side = np.clip((ax-6.6)/.6, 0, 1)*np.clip((z+4.5)/2, 0, 1); scalp = np.clip(np.maximum(np.clip((z-6.6-.3*n1)/.8, 0, 1), side*np.clip((y+7.5)/1.5, 0, 1))*(1-ear*.9), 0, 1)
    dots = (R.random(sh) > .945).astype(np.float32); dn = np.where(True, dots, 0); K = np.zeros((9, 9), np.float32); cv2.line(K, (1, 3), (7, 5), 1, 1, cv2.LINE_AA); hair = np.clip(cv2.filter2D(dn, -1, K), 0, 1); hair = cv2.GaussianBlur(hair, (0, 0), .6)
    hc = np.array(cfg['hair'][::-1], np.float32)*255; dens = np.clip(beard*cfg.get('beard', .5)*(1+.35*n1), 0, 1); den2 = np.clip(scalp*.85, 0, 1)
    for D, sh_ in ((dens, .42), (den2, .5)): a = a*(1-f3(D*sh_*.62))+(hc*1.2+mean*.18)*f3(D*sh_*.62); a = a*(1-f3(hair*np.clip(D*1.35, 0, 1)*.8))+hc*f3(hair*np.clip(D*1.35, 0, 1)*.8)
    H += hair*np.clip(dens+den2, 0, 1)*1.3
    bt = np.clip((ax-1.15)/4.5, 0, 1); bz_ = z-(.62+.80*np.sin(bt*2.25)); bw = .40-.20*bt**2; brow = np.clip((bw-np.abs(bz_)+.12*n2)/.16, 0, 1)*np.clip((ax-.95)/.35, 0, 1)*np.clip((5.75-ax)/.5, 0, 1)*front; K2 = np.zeros((13, 13), np.float32); cv2.line(K2, (1, 8), (11, 4), 1, 1, cv2.LINE_AA)
    bh = np.maximum(cv2.filter2D((R.random(sh) > .93).astype(np.float32), -1, K2)*(x > 0), cv2.filter2D((R.random(sh) > .93).astype(np.float32), -1, K2[:, ::-1])*(x < 0)); bh = cv2.GaussianBlur(np.clip(bh, 0, 1), (0, 0), .7); bm_ = np.clip(brow*(.42+.75*bh), 0, .92); a = a*(1-f3(bm_))+hc*.8*f3(bm_); H += bh*brow*1.4
    for sx, sz, ln, an in cfg.get('scars', []): c, s = math.cos(an), math.sin(an); u = (x-sx)*c+(z-sz)*s; v = -(x-sx)*s+(z-sz)*c+.10*np.sin(u*3); m = np.clip((ln-np.abs(u))/.3, 0, 1)*front; sc = m*np.exp(-(v/.085)**2); a = a*(1-f3(sc)*.7)+f3(sc)*.7*mean*np.array([.92, .90, 1.16], np.float32); H += sc*2.2-m*np.exp(-((np.abs(v)-.17)/.05)**2)*.8
    grime = np.clip((n1*.5+n2*.35+.25*G(z, 5, 3)+.25*np.clip(-z-7, 0, 3)/3-.18)*1.9, 0, 1)*cfg.get('dirt', .3); grime = np.maximum(grime, .45*cfg.get('dirt', .3)*np.clip(W, 0, 1.6)/1.6); a = a*(1-f3(grime))+f3(grime)*np.array([44, 58, 74], np.float32)*.9
    for bz, th_, dk in cfg.get('paint', []): m = np.clip((th_-np.abs(z-bz-.12*x-.5*n1))/.35, 0, 1)*np.clip(.55+n2*1.2, 0, 1)*front; a = a*(1-f3(m)*.8)+f3(m)*.8*np.array(dk[::-1], np.float32)*255
    rough = .56-.16*nose-.13*G(ax, 0, 4)*G(z, 4.5, 2)*front-.10*cheek+.12*n1*.5+.22*grime+.18*np.clip(dens+den2, 0, 1)-.22*lipm*.6; rough = np.clip(rough, .25, .95)
    H = np.where(M, H, 0); px = 10*(U1-U0)/TW*56  # a texel is about 0.2 mm
    dx, dy = cv2.Sobel(H, cv2.CV_32F, 1, 0, ksize=3)/8, cv2.Sobel(H, cv2.CV_32F, 0, 1, ksize=3)/8; k = .55; n = np.stack([-dx*k, dy*k, np.ones(sh, np.float32)], 2); n /= np.linalg.norm(n, axis=2, keepdims=True)
    a = spread(a.clip(0, 255), M); n = spread(n, M); r = spread(rough[..., None], M)[..., 0]; o = f'/tmp/sol2/out/{name}_'
    cv2.imwrite(o+'hcol.webp', a.clip(0, 255).astype(np.uint8), [cv2.IMWRITE_WEBP_QUALITY, 86]); cv2.imwrite(o+'hnor.webp', ((n[..., ::-1]*.5+.5)*255).clip(0, 255).astype(np.uint8), [cv2.IMWRITE_WEBP_QUALITY, 84])
    orm = np.stack([np.zeros(sh, np.float32), r*255, np.full(sh, 255, np.float32)], 2); cv2.imwrite(o+'horm.webp', cv2.resize(orm.clip(0, 255).astype(np.uint8), (TW//2, TH//2), interpolation=cv2.INTER_AREA), [cv2.IMWRITE_WEBP_QUALITY, 80])
    if len(extra):
        us = np.unique(I); us = us[(P[us, 2] < E-7) & ~far[us]]
        for i in np.unique(extra):
            if far[i]: uv[i] = uv[us[np.argmin(((P[us]-P[i])**2).sum(1))]]
        I = np.concatenate([I, extra])
    U = uv.copy(); U[:, 0] = (uv[:, 0]-U0)/(U1-U0); U[:, 1] = (uv[:, 1]-V0)/(V1-V0); return I, U
FACE = dict(ct_a=dict(seed=11, tone=(.70, .52, .42), hair=(.22, .17, .13), beard=.35, dirt=.22, age=.5, hide=-4.5, paint=[(-1.9, .5, (.14, .15, .11))], freckle=.8),
    ct_b=dict(seed=22, tone=(.64, .47, .37), hair=(.25, .18, .13), beard=.85, dirt=.3, age=1.1, scars=[(4.4, -4.6, 1.3, .9)]),
    t_a=dict(seed=33, tone=(.55, .39, .29), hair=(.09, .075, .06), beard=.9, dirt=.28, age=.85, scars=[(-3.6, 2.4, 1.6, 1.1), (3.3, -4.9, .9, -.4)], freckle=.3),
    t_b=dict(seed=44, tone=(.62, .46, .37), hair=(.16, .12, .10), beard=.6, dirt=.35, age=1.0, hide=-3.2))
def test(n):
    g = Glb(n); si = g.j['textures'][g.j['materials'][g.prims['Skin']['material']]['pbrMetallicRoughness']['baseColorTexture']['index']]['source']; v = g.j['bufferViews'][g.j['images'][si]['bufferView']]; o = v.get('byteOffset', 0); a = cv2.imdecode(np.frombuffer(bytes(g.bin[o:o+v['byteLength']]), np.uint8), cv2.IMREAD_UNCHANGED); return head(g, n, a, FACE[n])
if __name__ == '__main__':
    for n in sys.argv[1:]: I, U = test(n); print(n, len(I))
