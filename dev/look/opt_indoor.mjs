import { NodeIO } from '/tmp/ph/gt/node_modules/@gltf-transform/core/dist/index.js';
import { ALL_EXTENSIONS } from '/tmp/ph/gt/node_modules/@gltf-transform/extensions/dist/index.js';
import { simplify, weld, prune, dedup, textureCompress, flatten, dequantize, unpartition } from '/tmp/ph/gt/node_modules/@gltf-transform/functions/dist/index.js';
import { MeshoptSimplifier } from '/tmp/ph/gt/node_modules/meshoptimizer/index.js';
import sharp from '/tmp/ph/gt/node_modules/sharp/dist/index.mjs';
import fs from 'fs';
await MeshoptSimplifier.ready; const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
// name: [target triangles, texture px, node filter]
const L = { modular_airduct_rectangular_01: [900, 512, /tripple/] };
fs.mkdirSync('out2', { recursive: true }); let tot = 0;
for (const [n, [tris, px, re]] of Object.entries(L)) {
  try {
    const d = await io.read(`raw/${n}/${n}.gltf`); let t = 0;
    if (re) for (const q of d.getRoot().listNodes()) if (q.getMesh() && !re.test(q.getName())) q.dispose();
    await d.transform(prune(), dedup(), flatten()); const cnt = () => { let t = 0; for (const m of d.getRoot().listMeshes()) for (const p of m.listPrimitives()) t += p.getIndices() ? p.getIndices().getCount() / 3 : p.getAttribute('POSITION').getCount() / 3; return t; }; t = cnt();
    if (t > tris * 1.15) await d.transform(weld(), simplify({ simplifier: MeshoptSimplifier, ratio: tris / t, error: /grass|weed|shrub/.test(n) ? 0.2 : 0.06 }));
    const alpha = d.getRoot().listMaterials().some(m => m.getAlphaMode() !== 'OPAQUE');
    await d.transform(textureCompress({ encoder: sharp, targetFormat: 'webp', resize: [px, px], quality: 82 }), prune(), unpartition());
    await io.write(`out2/${n.toLowerCase()}.glb`, d); const s = fs.statSync(`out2/${n.toLowerCase()}.glb`).size; tot += s; console.log(n, t | 0, '->', cnt() | 0, (s / 1024 | 0) + 'KB', alpha ? 'alpha' : '', d.getRoot().listNodes().map(q => q.getName()).join(',').slice(0, 130));
  } catch (e) { console.log(n, 'ERR', e.message.slice(0, 200)); }
}
console.log((tot / 1048576).toFixed(1) + ' MB');
