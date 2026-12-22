import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import { chromium } from 'playwright';
import fs from 'fs';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 1280, height: 720 } });
const errs = [];
page.on('console', m => { if (m.type() === 'error' || m.type() === 'warning') errs.push(m.type() + ': ' + m.text()); else if (m.text().startsWith('LOG')) console.log(m.text()); });
page.on('pageerror', e => errs.push('pageerror: ' + e.message));
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } 
  const u = r.request().url();
  if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' });
  if (u.startsWith('file:')) return r.continue();
  return r.fulfill({ body: '', contentType: 'text/css' });
});
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto(GAME_URL);
await page.waitForFunction(() => window.__bs, null, { timeout: 90000 });
const mode = process.argv[2] || 'all';
await page.evaluate(() => { __bs.frame(); });
await page.screenshot({ path: 'shot_menu.png' });
// start match as chosen team
const team = process.argv[3] || 'T';
const gmode = process.argv[4] || 'comp', gmap = process.argv[5] || 'dunes';
await page.evaluate(([team, gmode, gmap]) => { document.querySelector(`#modeSeg [data-m="${gmode}"]`).click(); document.getElementById("mapBtn").click(); document.querySelector(`#mapList [data-map="${gmap}"]`).click(); document.getElementById('play').click(); if (gmode !== 'dm') document.getElementById(team === 'T' ? 'goT' : 'goCT').click(); }, [team, gmode, gmap]);
await page.evaluate(() => { for (let i = 0; i < 3; i++) __bs.frame(); });
await page.screenshot({ path: 'shot_spawn.png' });
// simulate the match headless, logging events
const log = await page.evaluate(() => {
  const out = []; const g = __bs.game; let last = '', lastBomb = '';
  let t = 0;
  for (let i = 0; i < 30 * 60 * 6; i++) {
    __bs.step(1 / 30); t += 1 / 30;
    const st = g.state + ' ' + (g.mode === 'dm' ? 'kills ' + __bs.ents.map(e => e.kills).join(',') : g.score.T + '-' + g.score.CT);
    if (st !== last) { out.push(t.toFixed(1) + 's ' + st + ' r' + g.round + ' alive:' + __bs.ents.map(e => (e.alive ? 1 : 0)).join('')); last = st; }
    if (__bs.bomb.state !== lastBomb) { out.push(t.toFixed(1) + 's bomb ' + __bs.bomb.state + (__bs.bomb.carrier ? ' by ' + __bs.bomb.carrier.name : '') + ' site ' + (__bs.bomb.site || '')); lastBomb = __bs.bomb.state; }
    if (g.state === 'matchEnd') break;
    // keep the player alive-ish but passive: stay in spawn
  }
  return out;
});
console.log(log.join('\n'));
console.log('ERRORS:\n' + errs.slice(0, 20).join('\n'));
await browser.close();
