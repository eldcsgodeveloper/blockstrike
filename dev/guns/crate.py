"""The case that finishes come in, for the Unreal game: a rugged transit case with a lid, two latches and foam. python3 crate.py [ship]
u runs along it, v up, x towards whoever opens it (mm). Flags: base, lid (hinged along the back), latch (one, about its own pivot)."""
import sys, json, struct
from gunlib import *
L, D, HB, HL = 1200, 460, 128, 84      # length, depth, height of the tray and of the lid
def rbox(u1, u2, v1, v2, x1, x2, r, b, seg=6):
    """a box with round upright corners (r) and softened edges (b)"""
    a = np.linspace(0, math.pi/2, seg+1); P = []
    for cu, cx, t in ((u2-r, x2-r, 0), (u1+r, x2-r, 1), (u1+r, x1+r, 2), (u2-r, x1+r, 3)): P += [(cu+r*math.cos(q+t*math.pi/2), cx+r*math.sin(q+t*math.pi/2)) for q in a]
    n = len(P); o = mesh([(u, -x, v1) for u, x in P]+[(u, -x, v2) for u, x in P], [list(range(n)), list(range(2*n-1, n-1, -1))]+[[i, (i+1) % n, n+(i+1) % n, n+i] for i in range(n)]); return bevel(o, b, 3, 50)
def build():
    h, d = L/2, D/2
    # ---- tray: a hollow shell with pressed ribs, a rolled rim and a sill
    b = rbox(-h, h, 0, HB, -d, d, 34, 9); cut(b, rbox(-h+16, h-16, 14, HB+20, -d+16, d-16, 24, 0)); tag(b, 'poly', 'base', 40)
    rim = rbox(-h-7, h+7, HB-17, HB-1, -d-7, d+7, 40, 3); cut(rim, rbox(-h+14, h-14, HB-40, HB+20, -d+14, d-14, 24, 0)); tag(rim, 'dark', 'base', 40)
    for u in (-470, -330, -110, 110, 330, 470):
        for s in (1, -1): tag(bevel(box(u-24, u+24, 12, HB-24, 13, s*(d+2)), 4.5, 3), 'poly', 'base')
    for s in (1, -1):
        for x in (-110, 110): tag(bevel(box(*sorted((s*(h-6), s*(h+7))), 12, HB-24, 44, x), 4.5, 3), 'poly', 'base')
    # foam with the shape of what lies in it
    f = rbox(-h+17, h-17, 14, HB-10, -d+17, d-17, 22, 2.5); cut(f, bevel(plate([[-420, 0], [420, 0], [420, 1], [-420, 1]], 10), 0)) if 0 else None
    c = rbox(-480, 480, HB-62, HB+30, -84, 84, 60, 0, 10); cut(f, c); cut(f, rbox(-190, 20, HB-62, HB+30, -84, 176, 36, 0, 8), rbox(-440, -300, HB-50, HB+30, 104, 178, 24, 0, 8), rbox(180, 420, HB-46, HB+30, 104, 172, 30, 0, 8)); bevel(f, 2, 2, 50); tag(f, 'foam', 'base', 40)
    # ---- lid
    l = rbox(-h, h, HB, HB+HL, -d, d, 34, 16, 8); cut(l, rbox(-h+16, h-16, HB-20, HB+HL-16, -d+16, d-16, 24, 0)); cut(l, rbox(-300, 300, HB+HL-5, HB+HL+20, -92, 92, 22, 0, 6)); bevel(l, .8, 2, 55); tag(l, 'poly', 'lid', 40)
    rim = rbox(-h-7, h+7, HB+1, HB+16, -d-7, d+7, 40, 3); cut(rim, rbox(-h+14, h-14, HB-40, HB+60, -d+14, d-14, 24, 0)); tag(rim, 'dark', 'lid', 40)
    tag(rbox(-h+17, h-17, HB+22, HB+HL-15, -d+17, d-17, 22, 2), 'foam', 'lid', 40)
    for i in range(9): tag(bevel(box(-h+50+i*122, -h+124+i*122, HB+8, HB+24, D-70), 7, 4), 'foam', 'lid')
    for u in (-470, -330, 330, 470):
        for s in (1, -1): tag(bevel(box(u-24, u+24, HB+20, HB+HL-20, 13, s*(d+2)), 4.5, 3), 'poly', 'lid')
        tag(bevel(box(u-24, u+24, HB+HL-6, HB+HL+7, D-96), 4.5, 3), 'poly', 'lid')
    # the name and its broken line, raised in the panel
    for t, u, sz, x in (('SCARLINE', 0, 74, 0),):
        o = letters(t, 0, 0, sz, 1, 0, 2.2, out=True); o.data.transform(Matrix.Translation((u, -x, HB+HL-3.6)) @ Matrix.Rotation(math.radians(-90), 4, 'X')); tag(o, 'trim', 'lid', 40)
    for a, b_, x in ((-250, -30, 66), (-12, 60, 59), (78, 250, 66)): tag(bevel(box(a, b_, HB+HL-5.5, HB+HL-.8, 7, x), 1, 2), 'trim', 'lid')
    # ---- steel: corners with their rivets, hinges, handle, latch keepers
    for su in (1, -1):
        for s in (1, -1):
            for fl, v1, v2 in (('base', -4, 62), ('lid', HB+HL-44, HB+HL+5)):
                k = rbox(-h-6, h+6, v1, v2, -d-6, d+6, 40, 10 if fl == 'lid' else 8, 8); cut(k, rbox(-h-1, h+1, v1+6 if fl == 'base' else v1-20, v2+20 if fl == 'base' else v2-6, -d-1, d+1, 35, 0, 8)); m = box(su*(h-86) if su > 0 else -h-40, h+40 if su > 0 else -(h-86), v1-10, v2+20, 130, s*(d-20)); cut(k, m, op='INTERSECT'); bevel(k, 1, 2, 50); tag(k, 'steel', fl, 40)
                vv = (v1+v2)/2+(6 if fl == 'base' else -6)
                tag(ring([[-2, 6.4], [2, 5.4], [3.4, 3]] if s > 0 else [[-3.4, 3], [-2, 5.4], [2, 6.4]], vv, s*(d+6), 18, 'x', su*(h-58)), 'bright', fl); tag(ring([[-2, 6.4], [2, 5.4], [3.4, 3]] if su > 0 else [[-3.4, 3], [-2, 5.4], [2, 6.4]], vv, s*(d-58), 18, 'u').__class__ and ring([[su*(h+4), 6.4], [su*(h+8), 5.4], [su*(h+9.4), 3]] if su > 0 else [[su*(h+9.4), 3], [su*(h+8), 5.4], [su*(h+4), 6.4]], vv, s*(d-58), 18), 'bright', fl)
    for u in (-400, 0, 400):
        for i in range(5): tag(rod(u-60+i*24.4, u-60+i*24.4+23, 8, HB, -d-13, 22, ch=1), 'steel', 'lid' if i % 2 else 'base')
        tag(bevel(box(u-60, u+62, HB-46, HB-6, 5, -d-8), 1.5, 2), 'steel', 'base'); tag(bevel(box(u-60, u+62, HB+6, HB+40, 5, -d-8), 1.5, 2), 'steel', 'lid')
    for u in (-90, 90): tag(bevel(box(u-15, u+15, 46, 84, 26, d+10), 4, 3), 'steel', 'base'); tag(rod(-9, 9, 8, 65, d+24, 20, 'x', u), 'steel', 'base') if 0 else None
    H = sweep([(u, v, 0, 8 if abs(u) < 70 else 5.5, 8 if abs(u) < 70 else 5.5, 2.2) for u, v in ((-92, 62), (-84, 40), (-66, 30), (-30, 27), (30, 27), (66, 30), (84, 40), (92, 62))], 18, 5); move(H, x=d+26); tag(H, 'rubber', 'base', 60)
    for u in (-240, 240):
        tag(bevel(box(u-40, u+40, 40, 78, 7, d+8), 2, 2), 'steel', 'base'); k = bevel(box(u-34, u+34, HB+10, HB+42, 10, d+9), 3, 3); tag(k, 'steel', 'lid'); tag(rod(u-30, u+30, 5, HB+38, d+17, 18), 'bright', 'lid')
    # one latch, about its pivot at u 0, v 58, x d+14
    p = plate([[-31, 0], [31, 0], [31, 74], [24, 84], [-24, 84], [-31, 74]], 1); bpy.data.objects.remove(p)
    y = d+20; q = bevel(box(-32, 32, 50, 158, 6, y), 2, 3); cut(q, bevel(box(-20, 20, 78, 126, 20, y), 5, 4)); tag(q, 'steel', 'latch'); tag(rod(-37, 37, 7, 58, d+14, 22), 'steel', 'latch'); hook = bevel(box(-26, 26, 150, 172, 13, y-3), 5, 4); tag(hook, 'steel', 'latch'); tag(bevel(box(-24, 24, 62, 74, 9, y+3), 3, 3), 'rubber', 'latch')
SPEC = dict(u0=0, muzzle=1200)
KIND = dict(poly='poly', dark='rubber', foam='rubber', steel='steel', bright='bright', trim='worn', rubber='rubber')
def ship(src, out):
    """workshop file -> P_crate_base, _lid (origin on the hinge), _latch (origin on its pivot), _rays; centimetres, X away from the viewer, Y to the right, Z up"""
    d = open(src, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20+n]); b = d[28+n:]
    def acc(i): a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; t = {5123: '<u2', 5125: '<u4', 5126: '<f4'}[a['componentType']]; k = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3}[a['type']]; return np.frombuffer(b, t, a['count']*k, v.get('byteOffset', 0)+a.get('byteOffset', 0)).reshape(-1, k)
    M = {}; J = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[])], nodes=[], meshes=[], materials=[], accessors=[], bufferViews=[]); B = bytearray()
    def add(a, ct, ty):
        while len(B) % 4: B.append(0)
        J['bufferViews'].append(dict(buffer=0, byteOffset=len(B), byteLength=a.nbytes)); B.extend(a.tobytes()); q = dict(bufferView=len(J['bufferViews'])-1, componentType=ct, count=len(a), type=ty)
        if ty == 'VEC3': q.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        J['accessors'].append(q); return len(J['accessors'])-1
    def mat(n): 
        if n not in [m['name'] for m in J['materials']]: J['materials'].append(dict(name=n))
        return [m['name'] for m in J['materials']].index(n)
    all_ = [(q['name'], j['meshes'][q['mesh']]['primitives'][0]) for q in j['nodes'] if 'mesh' in q]; ext = max(np.ptp(acc(p['attributes']['POSITION'])[:, 2]) for _, p in all_); K = (L+14)/10/ext if ext else 1
    K = .1 if ext > 50 else 100
    org = dict(base=(0, 0, 0), lid=(D/20+1.3, 0, HB/10), latch=(-(D/2+14)/10, 0, 5.8))
    for nm, p in all_:
        mt, fl = nm.split('__'); a = p['attributes']; P, N = acc(a['POSITION']), acc(a['NORMAL']); f = acc(p['indices']).reshape(-1, 3).astype('<u4')
        ue = np.stack([-P[:, 0], -P[:, 2], P[:, 1]], 1)*K-np.array(org[fl]); un = np.stack([-N[:, 0], -N[:, 2], N[:, 1]], 1); g = (ue/100)[:, [0, 2, 1]].astype('<f4'); gn = un[:, [0, 2, 1]].astype('<f4')
        t = g[f]; s = np.sign((np.cross(t[:, 1]-t[:, 0], t[:, 2]-t[:, 0])*gn[f[:, 0]]).sum(1)).mean(); f = f if s > 0 else f[:, [0, 2, 1]]
        u0 = acc(a['TEXCOORD_0']).astype('<f4').copy(); u0[:, 1] = 1-u0[:, 1]
        M.setdefault('P_crate_'+fl, []).append(dict(attributes=dict(POSITION=add(g, 5126, 'VEC3'), NORMAL=add(gn, 5126, 'VEC3'), TEXCOORD_0=add(u0, 5126, 'VEC2'), TEXCOORD_1=add(acc(a['TEXCOORD_1']).astype('<f4'), 5126, 'VEC2')), indices=add(f.reshape(-1, 1).copy(), 5125, 'SCALAR'), material=mat('V_crate_'+mt)))
        print(nm, len(f), 'size', np.ptp(ue, 0).round(1), 'faces', round(float(s), 2))
    # the light that comes out: four sheets leaning outwards from the opening
    a, V, N, U, I = [(-20, -57), (-20, 57), (20, 57), (20, -57)], [], [], [], []
    for i in range(4):
        p, q = a[i], a[(i+1) % 4]; k = 1.75; o = len(V)
        for x, y, z, u, v in ((p[0], p[1], 0, i, 0), (q[0], q[1], 0, i+1, 0), (q[0]*k*1.5, q[1]*k, 95, i+1, 1), (p[0]*k*1.5, p[1]*k, 95, i, 1)): V.append((x/100, z/100, y/100)); N.append((0, 1, 0)); U.append((u, v))
        I += [(o, o+1, o+2), (o, o+2, o+3)]
    M['P_crate_rays'] = [dict(attributes=dict(POSITION=add(np.array(V, '<f4'), 5126, 'VEC3'), NORMAL=add(np.array(N, '<f4'), 5126, 'VEC3'), TEXCOORD_0=add(np.array(U, '<f4'), 5126, 'VEC2')), indices=add(np.array(I, '<u4').reshape(-1, 1), 5125, 'SCALAR'), material=mat('V_crate_ray'))]
    for n, pr in M.items(): J['meshes'].append(dict(name=n, primitives=pr)); J['nodes'].append(dict(name=n, mesh=len(J['meshes'])-1)); J['scenes'][0]['nodes'].append(len(J['nodes'])-1)
    while len(B) % 4: B.append(0)
    J['buffers'] = [dict(byteLength=len(B))]; s = json.dumps(J).encode(); s += b' '*(-len(s) % 4); open(out, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28+len(s)+len(B))+struct.pack('<II', len(s), 0x4E4F534A)+s+struct.pack('<II', len(B), 0x004E4942)+bytes(B)); print(out, len(B)//1024, 'KB')
if __name__ == '__main__':
    reset(); build()
    if 'ship' in sys.argv: finish('crate', '/tmp/hd', 2048, 8, 0); ship('/tmp/hd/crate.glb', '/home/claude/ue/BlockStrikeUE/Import/Meshes/Crate_0.glb')
    else:
        COL.update(dark=(.012, .012, .012), foam=(.02, .02, .022), trim=(.35, .3, .2), bright=(.4, .4, .4))
        render('/tmp/guns/crate.jpg', [((-900, -2300, 1300), (0, 0, 60), 0), ((700, 2000, 900), (0, 0, 60), 0)], 1400, 700); print(len(PARTS), sum(len(o.data.polygons) for o, *_ in PARTS))
