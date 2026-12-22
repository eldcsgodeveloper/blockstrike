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
const J = JSON.parse(process.argv[4] || '["hit","holes","blood","vm","boom1","boom2","boom3","flash","smoke"]');
for (const k of J) await shoot(k, new Function('k', place + `
  document.getElementById('hud').style.visibility = 'hidden'; p.held = 'gun'; const w0 = new V(S.x, 1.6, S.z).addScaledVector(D, S.t), n = [-S.dx, 0, -S.dz], side = new V(-S.dz, 0, S.dx), at = (u, v) => w0.clone().addScaledVector(side, u).add(new V(0, v, 0));
  if (k[0] === 'h' && k[1] === 'i') { p.pos.addScaledVector(D, S.t - 3.2); b.hitFx(at(-1.2, 0), n, 'stone'); b.hitFx(at(0.1, .1), n, 'metal'); b.hitFx(at(1.3, 0), n, 'wood'); run(+k.slice(3) || 9); }
  if (k === 'holes') { run(500); const q = at(0, .1); for (let i = 0; i < 5; i++) { b.hitFx(at(-1 + i * .22, .25 - (i % 2) * .3), n, 'stone'); b.hitFx(at(.35 + i * .2, .2 - (i % 2) * .3), n, i < 3 ? 'metal' : 'wood'); } run(700); p.pos.addScaledVector(D, S.t - 1.6); }
  if (k[0] === 'b' && k[1] === 'l') { run(700); b.bloodFx(at(-.7, .1).addScaledVector(D, -1.1), D, true); b.bloodFx(at(.7, -.2).addScaledVector(D, -1.1), D, true); run(+k.slice(5) || 12); }
  if (k[0] === 'v') { run(700); p.weapon = { ...p.weapon, type: k.slice(3) || 'ak', skin: '' }; b.vmRefresh(); b.VM.draw = 0; b.updateCamera(.001); for (let i = 0; i < 20; i++) b.updateVM(.016); b.VM.flashT = .045; const o = new V(S.x, 1.6, S.z).addScaledVector(D, 1.2); b.muzzleFx(o.add(new V(0, -.12, 0)), D, p.weapon.type, true); run(4); b.updateVM(.002); }
  if (k.startsWith('boom') || k === 'flash' || k === 'smoke' || k === 'foe') { p.yaw += Math.PI; }
  const back = D.clone().negate();
  if (k === 'boom1') { run(900); window.__B = new V(S.x, 1, S.z).addScaledVector(back, Math.min(13, S.sc * .6)); b.blastFx(window.__B); run(16); }
  if (k === 'boom2') run(50); if (k === 'boom3') run(170);
  if (k === 'flash') { run(3000, .01); b.flashFx(new V(S.x, 1, S.z).addScaledVector(back, 5)); run(7); }
  if (k === 'foe') { run(3000, .01); const q = new V(S.x, 1.5, S.z).addScaledVector(back, 6); b.muzzleFx(q, side, 'ak'); b.muzzleFx(q.clone().add(new V(0, -.9, 0)).addScaledVector(side, -.6), D, 'awp'); run(3); }
  if (k === 'smoke') { run(3000, .01); const sm = b.makeSmoke(new V(S.x, 0, S.z).addScaledVector(back, 7)); for (let i = 0; i < 150; i++) b.step(1 / 60); p.pos.set(S.x, 0, S.z); p.yaw = Math.atan2(-S.dx, -S.dz) + Math.PI; }
  if (k[0] !== 'v') b.VM.flashT = 0; b.updateVM(.001); go(); return '';`), k);
await sharp({ create: { width: 1800, height: Math.ceil(pics.length / 2) * 504, channels: 3, background: '#000' } }).composite(await Promise.all(pics.map(async (b, i) => ({ input: await sharp(b).resize(900, 504).toBuffer(), left: (i % 2) * 900, top: Math.floor(i / 2) * 504 })))).jpeg({ quality: 92 }).toFile(out); await browser.close();
