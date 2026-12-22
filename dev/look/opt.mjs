import { NodeIO } from '/tmp/ph/gt/node_modules/@gltf-transform/core/dist/index.js';
import { ALL_EXTENSIONS } from '/tmp/ph/gt/node_modules/@gltf-transform/extensions/dist/index.js';
import { simplify, weld, prune, dedup, textureCompress, flatten, dequantize, unpartition } from '/tmp/ph/gt/node_modules/@gltf-transform/functions/dist/index.js';
import { MeshoptSimplifier } from '/tmp/ph/gt/node_modules/meshoptimizer/index.js';
import sharp from '/tmp/ph/gt/node_modules/sharp/dist/index.mjs';
import fs from 'fs';
await MeshoptSimplifier.ready; const io = new NodeIO().registerExtensions(ALL_EXTENSIONS);
// name: [target triangles, texture px, node filter]
const L = { covered_car: [4200, 1024], Barrel_01: [700, 512], Barrel_02: [700, 512], barrel_03: [700, 512], concrete_road_barrier: [700, 512], concrete_road_barrier_02: [800, 512], wooden_crate_01: [700, 512], wooden_crate_02: [1200, 512], old_military_crate: [1000, 512, /_a$|^old_military_crate$/], wooden_military_crate: [900, 512], ammo_box: [700, 256], utility_box_01: [700, 512], utility_box_02: [800, 512], exterior_aircon_unit: [700, 512, /rusted/], rollershutter_door: [300, 512], rollershutter_window_01: [300, 512], rollershutter_window_02: [300, 512], rollershutter_window_03: [300, 512], old_tyre: [260, 256], trashbag: [150, 256], cardboard_box_01: [140, 256], cement_bag: [180, 256], plastic_crate_02: [360, 256], metal_jerrycan_green: [400, 256], namaqualand_stones_01: [500, 256], grass_medium_02: [900, 512], weed_plant_02: [750, 512], grass_bermuda_01: [941, 512], planter_box_01: [700, 512], potted_plant_04: [700, 512], shrub_02: [2000, 512], metal_trash_can: [1500, 512, /^metal_trash_can(_rust)?(_lid|_handle_left|_handle_right)?$/], wooden_picnic_table: [900, 512], wine_barrel_01: [700, 512], rock_moss_set_01: [1500, 512], industrial_wall_lamp: [600, 256] };
fs.mkdirSync('out', { recursive: true }); let tot = 0;
for (const [n, [tris, px, re]] of Object.entries(L)) {
  try {
    const d = await io.read(`raw/${n}/${n}.gltf`); let t = 0;
    if (re) for (const q of d.getRoot().listNodes()) if (q.getMesh() && !re.test(q.getName())) q.dispose();
    await d.transform(prune(), dedup(), flatten()); const cnt = () => { let t = 0; for (const m of d.getRoot().listMeshes()) for (const p of m.listPrimitives()) t += p.getIndices() ? p.getIndices().getCount() / 3 : p.getAttribute('POSITION').getCount() / 3; return t; }; t = cnt();
    if (t > tris * 1.15) await d.transform(weld(), simplify({ simplifier: MeshoptSimplifier, ratio: tris / t, error: /grass|weed|shrub/.test(n) ? 0.2 : 0.06 }));
    const alpha = d.getRoot().listMaterials().some(m => m.getAlphaMode() !== 'OPAQUE');
    await d.transform(textureCompress({ encoder: sharp, targetFormat: 'webp', resize: [px, px], quality: 82 }), prune(), unpartition());
    await io.write(`out/${n.toLowerCase()}.glb`, d); const s = fs.statSync(`out/${n.toLowerCase()}.glb`).size; tot += s; console.log(n, t | 0, '->', cnt() | 0, (s / 1024 | 0) + 'KB', alpha ? 'alpha' : '', d.getRoot().listNodes().map(q => q.getName()).join(',').slice(0, 130));
  } catch (e) { console.log(n, 'ERR', e.message.slice(0, 200)); }
}
console.log((tot / 1048576).toFixed(1) + ' MB');
