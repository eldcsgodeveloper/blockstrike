# shrink the textures inside a GLB to at most MAX px and repack the binary chunk
import sys, json, struct, cv2, numpy as np
src, dst, MAX = sys.argv[1], sys.argv[2], int(sys.argv[3])
f = open(src, 'rb').read()
jl = struct.unpack('<I', f[12:16])[0]; j = json.loads(f[20:20 + jl]); bo = 20 + jl; bl = struct.unpack('<I', f[bo:bo + 4])[0]; binc = f[bo + 8:bo + 8 + bl]
views = j['bufferViews']; repl = {}
for im in j.get('images', []):
    if 'bufferView' not in im: continue
    v = views[im['bufferView']]; data = binc[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']]
    a = cv2.imdecode(np.frombuffer(data, np.uint8), cv2.IMREAD_UNCHANGED)
    if a is None: continue
    png = im.get('mimeType') == 'image/png'
    if png and a.ndim == 3 and a.shape[2] == 4 and a[:, :, 3].min() > 250: a = a[:, :, :3]
    big = max(a.shape[:2]) > MAX
    if not big and not (png and (a.ndim == 2 or a.shape[2] == 3)): continue
    if big: s = MAX / max(a.shape[:2]); a = cv2.resize(a, (round(a.shape[1] * s), round(a.shape[0] * s)), interpolation=cv2.INTER_AREA)
    if png and (a.ndim == 2 or a.shape[2] == 3):  # no alpha: JPEG is far smaller
        ok, enc = cv2.imencode('.jpg', a, [cv2.IMWRITE_JPEG_QUALITY, 86]); im['mimeType'] = 'image/jpeg'
    elif png: ok, enc = cv2.imencode('.png', a, [cv2.IMWRITE_PNG_COMPRESSION, 9])
    else: ok, enc = cv2.imencode('.jpg', a, [cv2.IMWRITE_JPEG_QUALITY, 86])
    repl[im['bufferView']] = enc.tobytes()
out = bytearray()
for i, v in enumerate(views):
    data = repl.get(i, binc[v.get('byteOffset', 0):v.get('byteOffset', 0) + v['byteLength']])
    while len(out) % 4: out.append(0)
    v['byteOffset'] = len(out); v['byteLength'] = len(data); out += data
while len(out) % 4: out.append(0)
j['buffers'][0]['byteLength'] = len(out)
js = json.dumps(j, separators=(',', ':')).encode()
while len(js) % 4: js += b' '
glb = struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(out)) + struct.pack('<II', len(js), 0x4E4F534A) + js + struct.pack('<II', len(out), 0x004E4942) + bytes(out)
open(dst, 'wb').write(glb); print(dst, len(f) // 1024, '->', len(glb) // 1024, 'KB')
