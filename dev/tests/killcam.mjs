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
await E(() => { const b = __bs; b.settings.map = 'dunes'; b.settings.mode = 'comp'; document.getElementById('play').click(); for (let i = 0; i < 170; i++) b.step(1 / 30); b.forceControl(); });
console.log(await E(() => { const b = __bs, p = b.player, foe = b.ents.filter(e => e.team !== p.team), me = b.ents.filter(e => e.team === p.team && e !== p); const run = n => { for (let i = 0; i < n; i++) b.step(1 / 60); };
  run(60); const f = foe[0]; b.damage(foe[1], 500, p, false, 'AK-47'); b.damage(foe[2], 500, p, false, 'AK-47');
  // stand 9 m from the last enemy with a clear line and strafe past while shooting him
  let ok = 0; for (const [dx, dz] of [[9,0],[-9,0],[0,9],[0,-9],[6,6],[-6,6],[6,-6],[-6,-6],[4,0],[0,4],[-4,0],[0,-4]]) { if (b.maxH(f.pos.x + dx, f.pos.z + dz, .4) < .05 && b.lineClear(f.pos.x + dx, f.pos.z + dz, f.pos.x, f.pos.z)) { p.pos.set(f.pos.x + dx, 0, f.pos.z + dz); ok = 1; break; } }
  f.health = 100; for (let i = 0; i < 190; i++) { p.health = 100; f.protectT = b.now + 1; p.yaw = Math.atan2(-(f.pos.x - p.pos.x), -(f.pos.z - p.pos.z)); p.pitch = -.05; b.step(1 / 60); }
  f.protectT = 0; if (p.weapon.mag > 0) b.fire(p); b.damage(f, 500, p, true, 'AK-47'); run(2);
  return JSON.stringify({ ok, state: b.game.state, endT: +b.game.endT.toFixed(2), at: +(b.KC.at - b.now).toFixed(2), frames: b.KC.fr.length }); }));
await E(() => { for (let i = 0; i < 80; i++) __bs.step(1 / 60); });
for (const [n, back] of [[1, 0], [28, 0], [22, 0], [14, 0]]) { console.log(await E(n => { const b = __bs; b.settings.gfx = 'high'; let r = ''; const snap = () => b.ents.map(e => [e.pos.x, e.pos.z, e.yaw, e.alive, e.crouch].join()).join('|'); let same = true; for (let i = 0; i < n; i++) { b.step(1 / 20); const s0 = snap(), k = b.kcBegin(1 / 20); b.updateCamera(1 / 20); b.updateVM(1 / 20); if (i === n - 1) b.render(); if (k) b.kcEnd(); if (snap() !== s0) same = false; } return JSON.stringify({ on: b.KC.on, pt: +b.KC.pt.toFixed(2), untouched: same, endT: +b.game.endT.toFixed(2), state: b.game.state }); }, n)); T.push(await page.screenshot()); }
console.log('perf', await E(() => { const b = __bs; for (let i = 0; i < 400 && b.game.state !== 'live'; i++) b.step(1 / 30); let t = performance.now(); return b.game.state + ' round ' + b.game.round + ' KC.on ' + b.KC.on + ' vis ' + b.ents.map(e => +e.model.root.visible).join(''); }));
await sharp({ create: { width: 1600, height: 900, channels: 3, background: '#000' } }).composite(await Promise.all(T.map(async (b, i) => ({ input: await sharp(b).resize(800, 450).toBuffer(), left: (i % 2) * 800, top: Math.floor(i / 2) * 450 })))).jpeg({ quality: 88 }).toFile(OUT + 'kc.jpg');
await browser.close();