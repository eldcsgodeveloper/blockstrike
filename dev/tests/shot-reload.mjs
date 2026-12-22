import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
import sharp from 'sharp';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 800, height: 450 } });
page.on('pageerror', e => console.log('pageerror', e.message, (e.stack||'').split('\n')[1])); page.on('console', m => { if (/Shader|ERROR:|CONTEXT/.test(m.text())) console.log(m.text().slice(0, 500)); });
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto(GAME_URL); await page.waitForFunction(() => window.__bs && __bs.REAL.ready, null, { timeout: 200000 });

const E = (f, a) => page.evaluate(f, a); const T = [];
const [out, w, id, what, times] = process.argv.slice(2);
await E(() => { const b = __bs; b.settings.map = 'dunes'; b.settings.mode = 'comp'; b.settings.gfx = 'high'; document.getElementById('play').click(); for (let i = 0; i < 170; i++) b.step(1 / 30); b.game.state = 'live'; b.forceControl(); document.getElementById('hud').style.visibility = 'hidden'; });
await page.waitForTimeout(3000);
for (const t of times.split(',').map(Number)) {
  await E(([w, id, what, t]) => { const b = __bs, p = b.player; p.held = 'gun'; p.pitch = -.03; p.scope = 0; const g = { type: w, skin: id, mag: what === 'empty' ? 0 : 4, reserve: 90, nextFire: 0, shot: 0, lastShot: -9, reloading: 0 }; p.weapon = g; if (w === 'deagle') p.pistol = g; else p.primary = g; b.vmRefresh(); b.VM.draw = 0; b.VM.kick = b.VM.rot = 0; b.VM.shotT = 99; b.updateVM(.001);
    const L = b.GUNS[w].reload; if (what === 'fire') { b.VM.shotT = 0; b.VM.ej = true; let q = 0; while (q < t) { b.updateVM(.01); b.stepShells(.01); q += .01; } } else { g.reloading = L; b.updateVM(.001); g.reloading = L - t; b.updateVM(.001); }
    b.VM.flashT = 0; b.updateCamera(.016); b.render(); }, [w, id, what, t]);
  T.push(await page.screenshot());
}
const n = T.length, R = Math.ceil(n / 3);
await sharp({ create: { width: 1800, height: R * 338, channels: 3, background: '#000' } }).composite(await Promise.all(T.map(async (b, i) => ({ input: await sharp(b).resize(600, 338).toBuffer(), left: (i % 3) * 600, top: Math.floor(i / 3) * 338 })))).jpeg({ quality: 90 }).toFile(out);
await browser.close();