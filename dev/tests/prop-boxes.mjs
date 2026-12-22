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
for (const m of ['dunes', 'souk', 'storm', 'office', 'tube', 'harbor', 'alpine', 'villa', 'foundry', 'tramline', 'killhouse', 'duel']) {
  const r = await page.evaluate((m) => { const b = __bs; b.loadMap(m); const PB = b.PB, G = b.GR, W = G[0].length; let cells = 0, boxes = 0, open = 0, tot = 0, full = 0; const ex = {};
    for (let i = 0; i < PB.length; i++) { const L = PB[i]; if (!L) { if ('cC'.includes(G[(i / W) | 0][i % W]) && b.HM[i] > 0) full++; continue; } cells++; boxes += L.length;
      // how much of the cell (sampled 10x10) is free above knee height
      for (let a = 0; a < 10; a++) for (let c = 0; c < 10; c++) { const x = (i % W) * 2 + 0.1 + a * 0.2, z = ((i / W) | 0) * 2 + 0.1 + c * 0.2; tot++; if (b.ptH(x, z) < 0.5) open++; }
      const k = G[(i / W) | 0][i % W] + L.length; ex[k] = (ex[k] || 0) + 1; }
    return { cells, boxes, freePct: tot ? Math.round(open / tot * 100) : 0, unboxed: full, ex: JSON.stringify(ex).slice(0, 160) }; }, m);
  console.log(m, JSON.stringify(r));
}
await browser.close();
