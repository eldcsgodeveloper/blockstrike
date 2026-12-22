import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
import sharp from 'sharp';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 640, height: 400 } });
page.on('pageerror', e => console.log('pageerror', e.message));
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto(GAME_URL); await page.waitForFunction(() => window.__bs && __bs.REAL.ready, null, { timeout: 200000 }); await page.waitForFunction(() => Object.keys(__bs.GUNM).filter(k => /^k_/.test(k)).length === 6, null, { timeout: 60000 }).catch(() => console.log('knives not loaded'));
const list = JSON.parse(process.argv[3]), T = [], cols = +(process.env.COLS || 3);
for (const v of list) {
  const r = await page.evaluate(([k, a, t, cam, g]) => { const b = __bs, T = b.THREE; for (const x of ['__KARV','__KARF','__FIT','__KFORE','__HOLDX']) delete window[x]; Object.assign(window, g || {}); document.getElementById('menu').hidden = true; for (const w of ['karambit','bowie','stiletto','ak','m4']) delete b.SAVE.equip[w];
    if (['ak','m4','awp','deagle'].includes(k)) { b.vmGunShot(k, 'T'); const g = b.vmGun; } else b.vmPose(k, 'T', a || null, t || 0);
    const A = b.vmGun.userData.arms, c = b.vmCam; if (['ak','m4','awp','deagle'].includes(k)) { const B = b.vmGun.userData.base; b.vmGun.position.set(B.x, B.y, B.z); b.vmGun.rotation.set(B.rx, B.ry, B.rz); b.vmGun.updateMatrixWorld(true); }
    b.vmGun.updateMatrixWorld(true);
    const p0 = c.position.clone(), q0 = c.quaternion.clone(), f0 = c.fov;
    if (cam) { const L = cam[0] === 'L', d = cam.replace(/^[LR]:/, '').split(',').map(Number), H = L ? A.L : A.R, h = H.hand.getWorldPosition(new T.Vector3()).lerp(H.fing.Middle[1].getWorldPosition(new T.Vector3()), .6); c.position.set(h.x + d[0], h.y + d[1], h.z + d[2]); c.lookAt(h); c.fov = 45; c.updateProjectionMatrix(); }
    b.renderer.setClearColor(0x9fc7e8, 1); b.renderer.clear(); b.renderer.render(b.vmScene, c); c.position.copy(p0); c.quaternion.copy(q0); c.fov = f0; c.updateProjectionMatrix(); return JSON.stringify({ R: b.wristAngles(A.R), L: A.L ? b.wristAngles(A.L) : 0 }); }, v);
  console.log(v.slice(0, 4).join(' '), r); T.push(await page.screenshot());
}
await sharp({ create: { width: cols * 533, height: Math.ceil(T.length / cols) * 333, channels: 3, background: '#000' } }).composite(await Promise.all(T.map(async (b, i) => ({ input: await sharp(b).resize(533, 333).toBuffer(), left: (i % cols) * 533, top: Math.floor(i / cols) * 333 })))).jpeg({ quality: 88 }).toFile(process.argv[2]);
await browser.close();