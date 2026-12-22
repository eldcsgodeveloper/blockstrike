import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
import sharp from 'sharp';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 1200, height: 560 } });
page.on('pageerror', e => console.log('pageerror', e.message, (e.stack||'').split('\n')[1])); page.on('console', m => { if (/Shader|ERROR:|CONTEXT/.test(m.text())) console.log(m.text().slice(0, 500)); });
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto(GAME_URL); await page.waitForFunction(() => window.__bs && __bs.REAL.ready, null, { timeout: 200000 });

const E = (f, a) => page.evaluate(f, a); const T = []; const out = process.argv[2];
await page.setViewportSize({ width: 1240, height: 672 });
await E(process_map => { const b = __bs; b.settings.map = process_map; b.settings.mode = 'comp'; b.settings.gfx = 'high'; document.getElementById('play').click(); for (let i = 0; i < 175; i++) b.step(1 / 30); b.forceControl(); }, process.argv[3] || 'villa');
await page.waitForTimeout(6000);



await page.waitForFunction(() => __bs.FX.ok, null, { timeout: 60000 }).catch(() => console.log('fx not loaded'));
const pics = [];
const setup = await E(() => { const b = __bs, p = b.player, V = b.THREE.Vector3, G = b.GR; b.ents.forEach(o => { if (o !== p) o.pos.set(3, -60, 3); }); let best = null; for (let z = 4; z < G.length - 4; z++) for (let x = 4; x < G[0].length - 4; x++) { const P = new V(x * 2 + 1, 1.6, z * 2 + 1); if (b.maxH(P.x, P.z, .4) > .05) continue; for (const [dx, dz] of [[0, -1], [1, 0], [0, 1], [-1, 0]]) { const h = b.castRay(P, new V(dx, 0, dz), 60); if (h && h.t > 3.4 && h.t < 5.6 && !h.n[1]) { const l = b.castRay(P, new V(-dx, 0, -dz), 60), sc = l ? l.t : 60; if (!best || sc > best.sc) best = { sc, x: P.x, z: P.z, dx, dz, t: h.t }; } } } window.__S = best; return JSON.stringify(best); }); console.log(setup);
const shoot = async (name, fn, arg) => { const t = await E(fn, arg); pics.push(await page.screenshot({ type: 'jpeg', quality: 92, clip: { x: 120, y: 60, width: 1000, height: 560 } })); if (t) console.log(name, t); };
const place = `const b = __bs, p = b.player, S = window.__S, V = b.THREE.Vector3; p.pos.set(S.x, 0, S.z); p.yaw = Math.atan2(-S.dx, -S.dz); p.pitch = 0; const D = new V(S.dx, 0, S.dz), run = (n, k = 1 / 120) => { for (let i = 0; i < n; i++) b.stepParticles(k); }, go = () => { b.updateCamera(.001); b.render(); };`;
const J = JSON.parse(process.argv[4]), TT = (process.argv[5] || '0.12,0.3,0.55,0.9,2.5').split(',').map(Number);
for (const k of J) for (const t of TT) await shoot(k + ' ' + t, new Function('a', place + `
  const [k, t, first] = a; document.getElementById('hud').style.visibility = 'hidden'; b.VM.flashT = 0; const back = D.clone().negate(), side = new V(-back.z, 0, back.x); p.yaw += Math.PI; const [zone, dir, mv, wall] = k.split(' ');
  if (first) { if (window.__E) window.__E.pos.set(3, -60, 3), window.__E.alive = true, b.animChar(window.__E, .01); window.__E = b.ents.filter(e => e !== p)[(window.__n = (window.__n || 0) + 1) % (b.ents.length - 1)]; }
  const e = window.__E; b.ents.forEach(o => { if (o !== p && o !== e) o.pos.set(3, -60, 3); });
  const wl = b.castRay(new V(S.x, 1, S.z).addScaledVector(back, 4.2), side, 40);
  if (first) { e.alive = true; e.health = 100; e.vel.set(0, 0, 0); b.animChar(e, .01); e.pos.set(S.x, 0, S.z).addScaledVector(back, 4.2); if (wall === 'wall') e.pos.addScaledVector(side, wl.t - .55); e.yaw = Math.atan2(-D.x, -D.z) + (dir === 'back' ? Math.PI : dir === 'side' ? Math.PI / 2 : 0); e.crouch = zone === 'crouch' ? 1 : 0; if (mv === 'run') e.vel.set(side.x * 5, 0, side.z * 5), e.yaw = Math.atan2(-side.x, -side.z); for (let i = 0; i < 30; i++) b.animChar(e, 1 / 60);
    const y = zone === 'head' ? 1.7 : zone === 'leg' ? .5 : 1.25; if (zone === 'blast') { e.alive = false; e.blast = e.pos.clone().addScaledVector(side, -2.5); } else { b.strike(e, e.pos.clone().add(new V(0, y, 0)), wall === 'wall' ? side : back, zone === 'head'); if (zone !== 'flinch') e.alive = false, e.headKill = zone === 'head', e.blast = null; } window.__T = 0; }
  if (wall === 'wall') { p.pos.copy(e.pos).addScaledVector(D, 3.6).addScaledVector(side, -1); p.pos.y = 0; } p.pitch = -.34; if (wall !== 'wall') p.pos.set(S.x, 0, S.z).addScaledVector(back, 1.3);
  while (window.__T < t - 1e-6) { b.animChar(e, 1 / 60); window.__T += 1 / 60; } b.updateCamera(.001); b.vmGun.visible = false; b.render(); const R = e.model.rag; return R ? JSON.stringify([R.done, +R.t.toFixed(2), +R.p[0].y.toFixed(2), +R.p[3].y.toFixed(2)]) : 'no rag';`), [k, t, t === TT[0]]);
await sharp({ create: { width: TT.length * 420, height: J.length * 300, channels: 3, background: '#000' } }).composite(await Promise.all(pics.map(async (b, i) => ({ input: await sharp(b).extract({ left: 200, top: 20, width: 600, height: 428 }).resize(420, 300).toBuffer(), left: (i % TT.length) * 420, top: Math.floor(i / TT.length) * 300 })))).jpeg({ quality: 90 }).toFile(out); await browser.close();
