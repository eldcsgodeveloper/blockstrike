import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 400, height: 300 } });
page.on('pageerror', e => console.log('pageerror', e.message));
await page.route('**/*', r => { const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); return r.fulfill({ status: 404, body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; window.__BS_NOREAL = 1; });
await page.goto(GAME_URL);
await page.waitForFunction(() => window.__bs);
const out = await page.evaluate(() => {
  const b = __bs; b.settings.mode = 'kh'; document.getElementById('play').click(); const res = [];
  for (const w of [1, 3, 6]) {
    b.KH.wave = w - 1; b.startWave();
    const G = b.GR.map(r => r.slice()); for (const e of b.ents) if (e.team === 'T' && !e.khOff) { const x = Math.floor(e.pos.x / 2), z = Math.floor(e.pos.z / 2); G[z][x] = 'X'; } else if (e.team === 'CT') { const x = Math.floor(e.pos.x / 2), z = Math.floor(e.pos.z / 2); G[z][x] = 'Y'; }
    res.push('wave ' + w + '\n' + G.map(r => r.join('')).join('\n'));
  }
  return res.join('\n\n');
});
console.log(out); await browser.close();
