import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
// usage: node v.mjs out.png "map:x,z,yaw[,pitch] map:x,z,yaw ..."   (x,z in metres; omit x,z with map:,,yaw for spawn)
import { chromium } from 'playwright';
import fs from 'fs';
import sharp from 'sharp';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const W = +(process.env.VW || 960), H = +(process.env.VH || 540);
const page = await browser.newPage({ viewport: { width: W, height: H } });
const errs = []; page.on('pageerror', e => errs.push('pageerror: ' + e.message + (e.stack || '').split('\n').slice(1, 3).join(' ')));
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; window.__STEPS = 40; });
await page.addInitScript((n) => { window.__STEPS = n; }, +(process.env.STEPS || 3));
await page.goto(GAME_URL);
await page.waitForFunction(() => window.__bs);
const settle = async () => { await page.waitForTimeout(+(process.env.SETTLE || 2500)); };
const out = process.argv[2], specs = process.argv[3].split(' ').filter(Boolean);
const tiles = []; let cur = '';
for (const sp of specs) {
  const [map, rest0] = sp.split(':'), rest = rest0.split('#')[0], [x, z, yaw, pitch] = rest.split(',');
  if (map !== cur) {
    cur = map;
    await page.evaluate((map) => { const b = __bs; if (b.game.state !== 'menu') b.toMenu(); b.settings.map = map; b.settings.mode = 'comp'; document.getElementById('play').click(); if (document.getElementById('goT')) document.getElementById('goT').click(); for (let k = 0; k < 8; k++) b.step(1 / 30); for (const e of b.ents) if (!e.isPlayer) { e.remote = true; } document.getElementById('hud').hidden = !!window.__noHud; }, map);
  }
  if (tiles.length === 0 || specs[tiles.length - 1].split(':')[0] !== map) await settle();
  if (sp.includes('#')) { const g = sp.split('#')[1]; await page.evaluate((g) => { const p = __bs.player; if (g === 'knife') { p.held = 'knife'; } else { p.held = 'gun'; if (g === 'deagle') p.weapon = p.pistol; else { p.gun = g; p.primary = { type: g, skin: '', mag: 30, reserve: 90, nextFire: 0, shot: 0, lastShot: -9, reloading: 0 }; p.weapon = p.primary; } } __bs.vmRefresh(); __bs.VM.ka = null; }, g); }
  await page.evaluate(([x, z, yaw, pitch]) => {
    const b = __bs, p = b.player; if (x !== '') p.pos.set(+x, b.maxH ? b.maxH(+x, +z, 0.3) : 0, +z); p.yaw = +yaw; p.pitch = pitch ? +pitch : -0.03; b.game.state = 'live'; p.vel.set(0, 0, 0);
    for (let k = 0; k < (+window.__STEPS || 3); k++) b.step(1 / 30); b.VM.draw = 0; b.updateVM(0.016); b.frame();
  }, [x, z, yaw, pitch]);
  if (process.env.SIDECAM) { await page.evaluate((c) => { const b = __bs, v = b.vmCam; b._vp = v.position.clone(); b._vq = v.quaternion.clone(); const [x, y, z] = c[0].split(',').map(Number); v.position.set(x, y, z); const la = c[1].split(',').map(Number); v.lookAt(...la); v.updateMatrixWorld(); document.getElementById('hud').style.visibility = 'hidden'; b.render(); }, [process.env.SIDECAM, process.env.LOOK || '0.15,-0.2,-0.45']); }
  console.log('ARMSDBG', await page.evaluate(() => JSON.stringify({ ready: __bs.REAL.ready, arms: !!__bs.REAL.arms, failed: __bs.REAL.failed })));
  tiles.push(await page.screenshot());
  if (process.env.SIDECAM) await page.evaluate(() => { const b = __bs; b.vmCam.position.copy(b._vp); b.vmCam.quaternion.copy(b._vq); });
}
const cols = Math.min(2, tiles.length), rows = Math.ceil(tiles.length / cols);
await sharp({ create: { width: cols * W, height: rows * H, channels: 3, background: '#000' } }).composite(tiles.map((b, i) => ({ input: b, left: (i % cols) * W, top: Math.floor(i / cols) * H }))).png().toBuffer().then(b => sharp(b).resize(Math.min(1600, cols * W)).toFile(out));
if (errs.length) console.log(errs.join('\n'));
await browser.close();
