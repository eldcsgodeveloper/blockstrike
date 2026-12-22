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
const out = await page.evaluate(() => { const b = __bs, p = b.player, R = []; const run = (n, f) => { for (let i = 0; i < n; i++) { b.step(1 / 60); f && f(i); } };
  for (const e of b.ents) if (e !== p) { e.pos.set(p.pos.x + 60, 0, p.pos.z + 60); e.protectT = 1e9; } p.protectT = 1e9;
  const mouse = (t, btn = 0) => (t === 'down' ? document.getElementById('gl') : window).dispatchEvent(new MouseEvent('mouse' + t, { button: btn, bubbles: true })), tap = btn => { mouse('down', btn); mouse('up', btn); };
  const give = t => { p.nades = p.flashes = p.hes = 0; p[{ smoke: 'nades', flash: 'flashes', he: 'hes' }[t]] = 1; };
  const thrown = f => { const c0 = new Set(b.nades); let n = 0; const seen = new Set(b.nades); f(() => { for (const x of b.nades) if (!seen.has(x)) { seen.add(x); n++; } }); return n; };
  for (const t of ['smoke', 'flash', 'he']) for (const btn of [0, 2]) {
    for (const [name, wait, after] of [['tap at once', 0, 60], ['tap when ready', 30, 60], ['switch away 0.05 s after', 30, 3], ['switch away 0.4 s after', 30, 24], ['again after that switch', 30, 60]]) {
      give(t); b.setSlot('primary'); run(40); const n = thrown(c => { b.setSlot('nade'); run(wait, c); tap(btn); c(); run(after, c); b.setSlot('primary'); c(); run(50, c); });
      R.push([t, btn ? 'lob' : 'throw', name, n === 1 && p.nades + p.flashes + p.hes === 0 ? 'ok' : 'FAILED ' + n + ' left ' + (p.nades + p.flashes + p.hes)]); run(40);
  } }
  // held fire while switching to a grenade must not throw it
  give('he'); b.setSlot('primary'); run(40); mouse('down'); let n = thrown(c => { b.setSlot('nade'); run(60, c); mouse('up'); run(40, c); }); R.push(['he', '-', 'fire still held from the gun', n === 0 ? 'ok, kept' : 'FAILED threw']);
  // nose against a wall
  b.setSlot('primary'); run(40); b.clearSmokes && 0; const o = { x: p.pos.x, z: p.pos.z }; let bad = 0, tot = 0; for (let a = 0; a < 16; a++) { p.yaw = a / 16 * 6.283; p.pitch = 0; const h = b.castRay({ x: p.pos.x, y: 1.6, z: p.pos.z }, { x: -Math.sin(p.yaw), y: 0, z: -Math.cos(p.yaw) }, 40); if (!h) continue; const px = p.pos.x, pz = p.pos.z; p.pos.x += -Math.sin(p.yaw) * (h.t - 0.36); p.pos.z += -Math.cos(p.yaw) * (h.t - 0.36); const s0 = new Set(b.nades); b.throwNade(p, false, 'he'); const g = b.nades.find(q => !s0.has(q)); let top = 0; for (let i = 0; i < 80 && b.nades.includes(g); i++) { b.stepNades(1 / 60); top = Math.max(top, g.p.y); } tot++; if (top > 2.4) bad++; p.pos.x = px; p.pos.z = pz; } R.push(['against a wall', tot + ' tries', bad ? 'FAILED ' + bad + ' on the roof' : 'ok']);
  // crouch and walk speeds
  b.setSlot('primary'); run(30); const sp = (k, label) => { p.pos.set(o.x, 0, o.z); let best = 0, end = 0; for (let a = 0; a < 8; a++) { p.pos.set(o.x, 0, o.z); p.vel.set(0, 0, 0); p.yaw = a / 8 * 6.283; for (const q in b.keys) b.keys[q] = false; b.keys.KeyW = true; run(30); for (const q of k) b.keys[q] = true; run(60); const v = Math.hypot(p.vel.x, p.vel.z); best = Math.max(best, v); } for (const q in b.keys) b.keys[q] = false; R.push([label, best.toFixed(2) + ' m/s']); }; sp([], 'run'); sp(['ShiftLeft'], 'walk'); sp(['KeyC'], 'crouch'); sp(['KeyC', 'ShiftLeft'], 'crouch and walk');
  return R; });
for (const l of out) console.log(l.join(' | ')); await browser.close();