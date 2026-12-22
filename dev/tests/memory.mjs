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
await page.waitForFunction(() => __bs.GUNM.k_bowie && __bs.GUNM.r700, null, { timeout: 60000 }); await page.setViewportSize({ width: 1280, height: 720 });
page.setDefaultTimeout(200000); await page.setViewportSize({ width: 480, height: 270 });
const R = await page.evaluate(async () => { const b = __bs, r = b.renderer, out = [], q = () => [r.info.memory.geometries, r.info.memory.textures, r.info.programs.length]; const fr = n => { for (let k = 0; k < n; k++) { b.step(.016); b.updateCamera && b.updateCamera(.016); b.render(); } };
  out.push(['keys', Object.keys(b).filter(k => /menu|start|map|render|frame/i.test(k)).join()]);
  fr(4); out.push(['menu', ...q()]);
  for (const m of ['harbor', 'dunes', 'harbor', 'dunes', 'harbor', 'dunes']) { b.settings.map = m; document.querySelector('#modeSeg [data-m=comp]').click(); fr(4); out.push([m, ...q()]); }
  for (let k = 0; k < 4; k++) { b.settings.mode = 'dm'; document.querySelector('#modeSeg [data-m=dm]').click(); document.getElementById('play').click(); fr(30); const a = q(); b.toMenu ? b.toMenu() : document.getElementById('toMenu')?.click(); fr(4); out.push(['match ' + k, ...a, '| menu', ...q(), b.game.state]); }
  return out; });
for (const l of R) console.log(l.join(' ')); await browser.close();