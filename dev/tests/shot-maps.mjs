import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
import sharp from 'sharp';
// two eye-level views of each map: node shot-maps.mjs out.jpg dunes,souk,...
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 960, height: 540 } });
page.on('pageerror', e => console.log('pageerror', e.message)); page.on('console', m => { if (/Shader|ERROR:|CONTEXT/.test(m.text())) console.log(m.text().slice(0, 700)); });
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync('/home/claude/game/' + mlk[1])) return r.fulfill({ body: fs.readFileSync('/home/claude/game/' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; if (0) window.__BS_NOREAL = 1; });
await page.goto(GAME_URL); await page.waitForFunction(() => window.__bs && (window.__BS_NOREAL || __bs.REAL.ready), null, { timeout: 200000 });
// WAIT=ms to let the scenery stream in
const maps = (process.argv[3] || 'dunes,souk,storm,harbor,alpine,villa').split(','), T = [];
for (const m of maps) {
  await page.evaluate(m => { const b = __bs; if (b.game.state !== 'menu') b.toMenu(); b.settings.map = m; b.settings.mode = 'comp'; b.settings.gfx = 'high'; document.getElementById('play').click(); for (let i = 0; i < 175; i++) b.step(1 / 30); b.game.state = 'live'; b.forceControl(); document.getElementById('hud').style.visibility = 'hidden'; }, m);
  await page.waitForTimeout(+process.env.WAIT || 9000);
  for (const k of [0, 1]) {
    const t = await page.evaluate(k => { const b = __bs, V = b.THREE, G = b.GR, W = G[0].length, out = []; for (let z = 1; z < G.length - 1; z++) for (let x = 1; x < W - 1; x++) { if (b.HM[z * W + x] > 0) continue; for (let a = 0; a < 8; a++) { const yw = a * Math.PI / 4 + .2, d = new V.Vector3(-Math.sin(yw), 0, -Math.cos(yw)), h = b.castRay(new V.Vector3(x * 2 + 1, 1.6, z * 2 + 1), d, 200); out.push([h ? h.t : 0, x * 2 + 1, z * 2 + 1, yw]); } } out.sort((p, q) => q[0] - p[0]); const p1 = out[8], p2 = out.find(o => Math.hypot(o[1] - p1[1], o[2] - p1[2]) > 24 && o[0] < p1[0] * .75) || out[40], o = k ? p2 : p1;
      const p = b.player; p.held = 'gun'; p.pos.set(o[1], 0, o[2]); p.yaw = o[3]; p.pitch = -.03; b.vmRefresh(); b.VM.draw = 0; const f = b.ents.filter(e => e !== p); f.slice(0, 2).forEach((e, i) => { const dx = -Math.sin(o[3]), dz = -Math.cos(o[3]), s = i ? 1.6 : -1.3, dd = 6 + i * 3; const X = o[1] + dx * dd + dz * s, Z = o[2] + dz * dd - dx * s; if (b.maxH(X, Z, .3) < .05) { e.pos.set(X, 0, Z); e.yaw = o[3] + (i ? 2.4 : .7); e.vel.set(0, 0, 0); b.animChar(e, .05); } }); b.camera.updateProjectionMatrix(); b.updateCamera(.016); for (let i = 0; i < 6; i++) b.updateVM(.016); const t0 = performance.now(); b.render(); return Math.round(performance.now() - t0); }, k);
    T.push(await page.screenshot({ type: 'jpeg', quality: 92 })); console.log(m, k, t + 'ms', await page.evaluate(() => { const i = __bs.renderer ? __bs.renderer.info.render : {}; return [__bs.LOOK && __bs.LOOK(), i.triangles, i.calls].join(' '); }));
  }
}
await sharp({ create: { width: 1600, height: maps.length * 450, channels: 3, background: '#000' } }).composite(await Promise.all(T.map(async (b, i) => ({ input: await sharp(b).resize(800, 450).toBuffer(), left: (i % 2) * 800, top: Math.floor(i / 2) * 450 })))).jpeg({ quality: 90 }).toFile(process.argv[2]);
await browser.close();