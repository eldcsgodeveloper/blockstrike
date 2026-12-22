import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 320, height: 200 } });
page.on('pageerror', e => console.log('pageerror', e.message, (e.stack || '').split('\n')[1]));
await page.route('**/*', r => { const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); return r.fulfill({ status: 404, body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; window.__BS_NOREAL = 1; });
await page.goto(GAME_URL);
await page.waitForFunction(() => window.__bs);
const r = await page.evaluate((map) => {
  const b = __bs; b.settings.map = map; b.settings.mode = 'comp'; b.settings.diff = 'hard'; document.getElementById('play').click();
  const p = b.player; const st = { jig: 0, jigBots: new Set(), chase: 0, push: 0, lurk: 0, rounds: 0, kills: 0, plants: 0 };
  let lastRound = -1;
  for (let i = 0; i < 30 * 600; i++) {
    if (p.alive) { p.health = 100; p.pos.set(-50, 0, -50); }
    b.step(1 / 30);
    if (b.game.round !== lastRound) { lastRound = b.game.round; st.rounds++; for (const e of b.ents) { if (e.push) st.push++; if (e.lurk) st.lurk++; } }
    for (const e of b.ents) { if (e.jig && e.jig.ph === 0 && !e._j) { st.jig++; st.jigBots.add(e.name); } e._j = e.jig && e.jig.ph === 0; if (e.chase && !e._c) st.chase++; e._c = !!e.chase; }
    if (b.game.state === 'matchEnd') break;
  }
  return { ...st, jigBots: [...st.jigBots].join(','), heat: b.game.heat, score: b.game.score };
}, process.argv[2] || 'dunes');
console.log(JSON.stringify(r)); await browser.close();
