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
const pic = async () => pics.push(await page.screenshot({ type: 'jpeg', quality: 92 }));
await E(() => { __bs.game.paused = true; document.getElementById('pause').hidden = false; }); await pic();
await page.click('#pauseSet'); await page.click('#setNav [data-s=audio]'); await page.waitForTimeout(200);
const sl = async (id, v) => E(([id, v]) => { const e = document.getElementById(id); e.value = v; e.dispatchEvent(new Event('input')); e.dispatchEvent(new Event('change')); }, [id, v]);
await sl('aud_master', 0.5); await sl('aud_amb', 0.2); await sl('aud_steps', 1.3); await sl('aud_music', 0); await page.waitForTimeout(700); await pic();
console.log(await E(() => JSON.stringify({ vol: __bs.vol, amb: __bs.amb, foot: __bs.volKey('foot.wood'), mus: __bs.volKey('music.win'), own: __bs.volKey('own.ak'), saved: JSON.parse(localStorage.getItem('blockstrike.settings') || '{}').aud })));
await page.click('#setNav [data-s=video]'); await page.click('#vShadow [data-v=low]'); await sl('vFov', 85); await page.waitForTimeout(200); await pic(); await page.click('#vShadow [data-v=high]');
await page.keyboard.press('Escape'); console.log(await E(() => JSON.stringify([setOver.hidden, pause.hidden, tabSet.parentNode.id, __bs.game.state, __bs.settings.vid.fov])));
await E(() => { document.getElementById('pause').hidden = true; __bs.game.paused = false; const b = __bs; for (let i = 0; i < 5; i++) b.step(1/60); b.updateCamera(.01); b.updateVM(.01); b.render(); b.render(); }); await pic();
await page.click('#pauseSet', { force: true, timeout: 500 }).catch(() => 0); await E(() => { document.getElementById('pause').hidden = false; }); await page.click('#quit'); await page.click('#tabs [data-t=set]'); await page.click('#setNav [data-s=audio]'); await page.waitForTimeout(300); await pic(); console.log(await E(() => tabSet.parentNode.id + ' ' + tabSet.hidden));
await sharp({ create: { width: 1800, height: Math.ceil(pics.length / 2) * 504, channels: 3, background: '#000' } }).composite(await Promise.all(pics.map(async (b, i) => ({ input: await sharp(b).resize(900, 504, { fit: 'fill' }).toBuffer(), left: (i % 2) * 900, top: Math.floor(i / 2) * 504 })))).jpeg({ quality: 92 }).toFile(out); await browser.close();
