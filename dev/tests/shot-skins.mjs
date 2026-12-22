import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 1320, height: 1500 } });
page.on('pageerror', e => console.log('pageerror', e.message)); page.on('console', m => { if (/Shader|GLSL|ERROR/.test(m.text())) console.log(m.text().slice(0, 900)); });
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; window.__BS_NOREAL = 1; });
await page.goto(GAME_URL); await page.waitForFunction(() => window.__bs);
for (const kind of ['anim', 'gen']) {
  console.log(kind, await page.evaluate((kind) => { const b = __bs, SK = b.SKINS.filter(s => kind === 'anim' ? s.cs === 'kinetic' : s.cs === 'genesis'); let h = '', cols = kind === 'anim' ? 4 : 5;
    const cell = (k, t) => '<div style="background:#23272e;color:#ccc;font:11px sans-serif"><img src="' + b.previewOf(k) + '" style="width:100%"><br>' + k + ' ' + (t || '') + '</div>'; const t0 = performance.now(); let n = 0;
    for (const s of SK) { if (kind === 'anim') { h += cell(s.id); n++; } else for (const q of [1, 2, 3, 4, 5]) { h += cell(s.id + '#' + q); n++; } }
    let d = document.getElementById('SHEET'); if (!d) { d = document.createElement('div'); d.id = 'SHEET'; document.body.append(d); } d.style.cssText = 'position:fixed;inset:0;z-index:99999;background:#111;display:grid;gap:4px;align-content:start;grid-template-columns:repeat(' + cols + ',1fr)'; d.innerHTML = h; return n + ' previews ' + Math.round(performance.now() - t0) + 'ms'; }, kind));
  await page.setViewportSize({ width: 1320, height: kind === 'anim' ? 760 : 2160 }); await page.waitForTimeout(500);
  await page.screenshot({ path: OUT + 'sheet_' + kind + '.png' });
}
await browser.close();