import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 640, height: 360 } });
page.on('pageerror', e => console.log('pageerror', e.message));
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto(GAME_URL);
await page.waitForFunction(() => window.__bs && __bs.REAL && __bs.REAL.ready, null, { timeout: 90000 });
await page.evaluate(() => { const b = __bs; b.settings.map = 'dunes'; b.settings.mode = 'comp'; document.getElementById('play').click(); for (let i = 0; i < 6 * 30; i++) b.step(1 / 30); b.game.state = 'live'; });
for (const mode of ['stand', 'run', 'crouch']) {
  const r = await page.evaluate((mode) => { const b = __bs, T = b.THREE, out = [];
    for (const e of b.ents) { if (e === b.player) continue; e.crouch = mode === 'crouch' ? 1 : 0; }
    for (let i = 0; i < 20; i++) { for (const e of b.ents) if (e !== b.player) { e.crouch = mode === 'crouch' ? 1 : 0; if (mode === 'run') { e.vel.x = 5; } else { e.vel.x = 0; e.vel.z = 0; } } b.step(1 / 30); }
    for (const e of b.ents) { if (e === b.player || !e.alive || !e.model) continue; let head = null, hips = null, top = null; e.model.root.updateMatrixWorld(true);
      e.model.root.traverse(o => { if (o.isBone && /Head$/.test(o.name) && !head) head = o.getWorldPosition(new T.Vector3()); if (o.isBone && /HeadTop_End$/.test(o.name)) top = o.getWorldPosition(new T.Vector3()); if (o.isBone && /Hips$/.test(o.name)) hips = o.getWorldPosition(new T.Vector3()); });
      if (!head) continue; const hb = b.hitboxes(e), hc = (hb.hmin.y + hb.hmax.y) / 2;
      const hcx = (hb.hmin.x + hb.hmax.x) / 2, hcz = (hb.hmin.z + hb.hmax.z) / 2; out.push({ n: e.name, head: [+(head.y - e.pos.y).toFixed(2), +(top.y - e.pos.y).toFixed(2)], box: [+(hb.hmin.y - e.pos.y).toFixed(2), +(hb.hmax.y - e.pos.y).toFixed(2)], off: +Math.hypot((head.x + top.x) / 2 - hcx, (head.z + top.z) / 2 - hcz).toFixed(3) }); }
    return out; }, mode);
  console.log(mode, JSON.stringify(r));
}
await browser.close();
