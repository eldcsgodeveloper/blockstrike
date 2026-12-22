# fills the unused gaps in a baked picture from their nearest neighbour, and packs a model's normals and mask layout into fewer bytes
import cv2, numpy as np, json, struct, glob, os, sys
src, dst = sys.argv[1], sys.argv[2]; os.makedirs(dst, exist_ok=True)
for f in glob.glob(src+'/*.webp'):
    a = cv2.imread(f); bg = a.max(2) < 7; bg = cv2.morphologyEx(bg.astype(np.uint8), cv2.MORPH_OPEN, np.ones((3, 3), np.uint8))
    _, lab = cv2.distanceTransformWithLabels(bg, cv2.DIST_L2, 5, labelType=cv2.DIST_LABEL_PIXEL); ys, xs = np.where(bg == 0); lut = np.zeros((lab.max()+1, 3), np.uint8); lut[lab[ys, xs]] = a[ys, xs]; o = np.where(bg[..., None] > 0, lut[lab], a)
    cv2.imwrite(dst+'/'+os.path.basename(f), o, [cv2.IMWRITE_WEBP_QUALITY, 90])
for f in glob.glob(src+'/*.glb'):
    b = open(f, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20+n]); d = b[28+n:]; out = b''; V = []; tg = {}
    for m in j['meshes']:
        for k, i in m['primitives'][0]['attributes'].items(): tg[i] = k
    for i, a in enumerate(j['accessors']):
        v = j['bufferViews'][a['bufferView']]; r = d[v['byteOffset']:v['byteOffset']+v['byteLength']]; k = tg.get(i); nv = dict(buffer=0, byteOffset=len(out), target=v['target'])
        if k == 'NORMAL': q = np.frombuffer(r, np.float32).reshape(-1, 3); r = np.hstack([np.round(q*127).astype(np.int8), np.zeros((len(q), 1), np.int8)]).tobytes(); a.update(componentType=5120, normalized=True); a.pop('min', 0); a.pop('max', 0); nv['byteStride'] = 4
        if k == 'TEXCOORD_1': q = np.frombuffer(r, np.float32).reshape(-1, 2); r = np.round(np.clip(q, 0, 1)*65535).astype(np.uint16).tobytes(); a.update(componentType=5123, normalized=True)
        nv['byteLength'] = len(r); V.append(nv); out += r; out += b'\0'*((-len(out)) % 4)
    j['bufferViews'] = V; j['buffers'][0]['byteLength'] = len(out); j['extensionsUsed'] = j['extensionsRequired'] = ['KHR_mesh_quantization']; s = json.dumps(j, separators=(',', ':')).encode(); s += b' '*((-len(s)) % 4)
    open(dst+'/'+os.path.basename(f), 'wb').write(struct.pack('<4sIIII', b'glTF', 2, 28+len(s)+len(out), len(s), 0x4E4F534A)+s+struct.pack('<II', len(out), 0x004E4942)+out)
