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
const ids = process.argv[3] && process.argv[3] !== 'all' ? process.argv[3].split(',') : await page.evaluate(() => __bs.SKINS.filter(s => !s.anim).map(s => s.gen ? s.id + '#7' : s.id));
await page.waitForFunction(() => __bs.GUNM.k_bowie && __bs.GUNM.r700, null, { timeout: 60000 });
const cols = +(process.argv[4] || 6), W = Math.floor(1980 / cols), out = [];
for (const id of ids) { const [u, ms] = await page.evaluate(id => { const t = performance.now(), u = __bs.previewOf(id); return [u, Math.round(performance.now() - t)]; }, id); if (!u) { console.log('no picture', id); continue; } out.push([id, Buffer.from(u.split(',')[1], 'base64'), ms]); }
console.log('slowest', out.slice().sort((a, b) => b[2] - a[2]).slice(0, 4).map(o => o[0] + ' ' + o[2]).join(', '));
const H = Math.round(W / 2) + 18, comp = []; let k = 0;
for (const [id, b] of out) { const x = (k % cols) * W, y = Math.floor(k / cols) * H; k++; comp.push({ input: await sharp(b).resize(W, H - 18).toBuffer(), left: x, top: y }, { input: Buffer.from(`<svg width="${W}" height="18"><text x="6" y="13" font-family="sans-serif" font-size="12" fill="#ccc">${id}</text></svg>`), left: x, top: y + H - 18 }); }
await sharp({ create: { width: cols * W, height: Math.ceil(k / cols) * H, channels: 3, background: '#1d1f1c' } }).composite(comp).jpeg({ quality: 90 }).toFile(process.argv[2]);
await browser.close();
