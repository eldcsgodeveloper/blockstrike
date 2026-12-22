import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 640, height: 360 } });
page.on('pageerror', e => console.log('pageerror', e.message));
await page.route('**/*', r => { const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); return r.fulfill({ status: 404, body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; window.__BS_NOREAL = 1; });
await page.goto(GAME_URL);
await page.waitForFunction(() => window.__bs);
await page.evaluate(() => { const b = __bs; b.settings.map = 'dunes'; b.settings.mode = 'comp'; document.getElementById('play').click(); for (let i = 0; i < 6 * 30; i++) b.step(1 / 30); b.game.state = 'live'; b.forceControl(); });
const res = [];
for (const [type, btn] of [['smoke', 'left'], ['flash', 'right'], ['smoke', 'left']]) {
  await page.evaluate((type) => { const b = __bs, p = b.player; p.nades = 2; p.flashes = 2; p.nadeType = type; b.setSlot('nade'); }, type);
  console.log('before', type, btn, await page.evaluate(() => { const p = __bs.player; return JSON.stringify({ held: p.held, nadeT: p.nadeT, type: p.nadeType, kn: +(p.knifeNext - __bs.now).toFixed(2), n: p.nades, f: p.flashes }); }));
  // a quick tap during the 0.4 s lock after switching
  await page.mouse.move(320, 180); await page.mouse.down({ button: btn }); await page.mouse.up({ button: btn });
  const r = await page.evaluate(() => { const b = __bs, p = b.player, c0 = p.nades + p.flashes; let sp = 0, ty = p.nadeType; const seen = new Set(b.nades); for (let i = 0; i < 90; i++) { b.step(1 / 60); const n = b.nades.find(x => !seen.has(x)); if (n && !sp) sp = +Math.hypot(n.v.x, n.v.z).toFixed(1); } return { type: ty, thrown: c0 - p.nades - p.flashes, hspeed: sp }; });
  res.push(type + '/' + btn + ' ' + JSON.stringify(r));
  await page.evaluate(() => { for (let i = 0; i < 30; i++) __bs.step(1 / 30); });
}
console.log(res.join('\n')); await browser.close();
