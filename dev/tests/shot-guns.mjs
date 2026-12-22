import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
import sharp from 'sharp';
// every gun in the inspect view: node shot-guns.mjs out.jpg [key:yaw:pitch:zoom,...]
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 1200, height: 620 } });
page.on('pageerror', e => console.log('pageerror', e.message)); page.on('console', m => { if (/Shader|ERROR:|CONTEXT|drawn guns/.test(m.text())) console.log(m.text().slice(0, 900)); });
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto(GAME_URL); await page.waitForFunction(() => window.__bs && __bs.REAL.ready, null, { timeout: 200000 });
const L = (process.argv[3] || 'def_ak:0.35:0.08:1.3,def_m4:0.35:0.08:1.3,awp~r7:0.35:0.08:1.3,def_awp:0.35:0.08:1.3,def_deagle:0.35:0.08:1.2,awp_ink~r7:-2.6:0.15:2.2').split(',').map(s => s.split(':')), T = [];
for (const [key, y, p, z] of L) {
  await page.evaluate(([key, y, p, z]) => { const b = __bs; b.IN.R && (b.IN.spin = false); b.inspectOpen([key], 0, ''); b.IN.yaw = +y; b.IN.pit = +p; b.IN.zoom = +z; b.IN.spin = false; }, [key, y, p, z]);
  await page.waitForTimeout(2500); T.push(await page.screenshot({ type: 'jpeg', quality: 93, clip: { x: 0, y: 0, width: 1200, height: 520 } }));
}
await sharp({ create: { width: 1600, height: Math.ceil(L.length / 2) * 347, channels: 3, background: '#000' } }).composite(await Promise.all(T.map(async (b, i) => ({ input: await sharp(b).resize(800, 347).toBuffer(), left: (i % 2) * 800, top: Math.floor(i / 2) * 347 })))).jpeg({ quality: 92 }).toFile(process.argv[2]);
await browser.close();
