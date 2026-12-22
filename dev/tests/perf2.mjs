import fs from 'fs';
import { chromium } from '/opt/npm-tools/node_modules/playwright/index.mjs';
import sharp from '/opt/npm-tools/node_modules/sharp/dist/index.mjs';
const three = fs.readFileSync('/home/claude/game/node_modules/three/build/three.module.js');
const browser = await chromium.launch({ executablePath: '/usr/bin/google-chrome', args: ['--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader','--enable-precise-memory-info','--js-flags=--expose-gc'] });
const page = await browser.newPage({ viewport: { width: 1200, height: 560 } });
page.on('pageerror', e => console.log('pageerror', e.message, (e.stack||'').split('\n')[1])); page.on('console', m => { if (/Shader|ERROR:|CONTEXT/.test(m.text())) console.log(m.text().slice(0, 500)); });
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync('/home/claude/game/node_modules/three/examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync('/home/claude/game/chars/' + mc[1])) return r.fulfill({ body: fs.readFileSync('/home/claude/game/chars/' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync('/home/claude/game/' + mlk[1])) return r.fulfill({ body: fs.readFileSync('/home/claude/game/' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync('/home/claude/game/tex/' + mt[1])) return r.fulfill({ body: fs.readFileSync('/home/claude/game/tex/' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync('/home/claude/game/tex/' + m[1])) return r.fulfill({ body: fs.readFileSync('/home/claude/game/tex/' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto('file:///home/claude/game/index.html'); await page.waitForFunction(() => window.__bs && __bs.REAL.ready, null, { timeout: 200000 });

const E = (f, a) => page.evaluate(f, a); const T = []; const out = process.argv[2];

await page.setViewportSize({ width: 1280, height: 720 });
const maps = (process.argv[3] || 'villa').split(',');
const cdp = await page.context().newCDPSession(page); await cdp.send('Profiler.enable'); await cdp.send('HeapProfiler.enable'); await cdp.send('Profiler.setSamplingInterval', { interval: 200 });
for (const m of maps) {
  await E(m => { const b = __bs; if (b.game.state !== 'menu') b.toMenu(); b.settings.map = m; b.settings.mode = 'comp'; b.settings.gfx = 'high'; document.getElementById('play').click(); for (let i = 0; i < 175; i++) b.step(1 / 30); b.forceControl(); }, m);
  await page.waitForTimeout(5000);
  await E(() => { const b = __bs; for (let i = 0; i < 2; i++) { b.updateCamera(.016); b.updateVM(.016); b.render(); } });
  await E(() => { const gl = __bs.renderer.getContext(); for (const f of ['drawElements','drawArrays','drawElementsInstanced','drawArraysInstanced','clear','finish','readPixels','blitFramebuffer','generateMipmap']) { if (!gl['__' + f]) gl['__' + f] = gl[f]; gl[f] = () => {}; } });
  await E(() => { const T = __bs.THREE, C = window.__CPK = {}; const seen = new Set(), hook = m => { if (seen.has(m)) return; seen.add(m); const f = m.customProgramCacheKey; m.customProgramCacheKey = function () { const k = (m.name || m.type) + ':' + (m.userData && m.userData.sid || '') + ':' + (m.color ? m.color.getHexString() : '') + ':' + m.id; C[k] = (C[k] || 0) + 1; return f.call(this); }; }; for (const sc of [__bs.scene, __bs.vmScene]) sc.traverse(o => { if (o.material) [].concat(o.material).forEach(hook); }); });
  await cdp.send('HeapProfiler.startSampling', { samplingInterval: 8192, includeObjectsCollectedByMajorGC: true, includeObjectsCollectedByMinorGC: true });
  await cdp.send('Profiler.start');
  const r = await E(async () => {
    const b = __bs, gl = b.renderer.getContext(), P = {}, F = [], add = (k, t) => (P[k] || (P[k] = [])).push(t), N = 500, now = () => performance.now(); let info = null; const R = b.renderer; R.info.autoReset = false; const tri = [];
    window.__BS_TEST = true; const HUD = b.updateHUD, h0 = performance.memory ? performance.memory.usedJSHeapSize : 0; let heap = 0, last = h0;
    // draw calls still run, but only every 10th frame, since a software GPU would swamp the numbers
    for (let i = 0; i < N; i++) {
      const p = b.player; if (p.health < 60) p.health = 100; p.yaw += .01; let t = now(), t0 = t;
      b.step(1 / 120); let u = now(); add('step', u - t); t = u;
      b.updateCamera(1 / 120); u = now(); add('camera', u - t); t = u;
      b.updateVM(1 / 120); u = now(); add('hands', u - t); t = u;
      HUD && HUD(1 / 120); u = now(); add('hud', u - t); t = u;
      if (1) { window.__BS_TEST = false; R.info.reset(); b.render(); u = now(); add(i & 1 ? 'renderB' : 'renderA', u - t); tri.push([R.info.render.calls, R.info.render.triangles]); window.__BS_TEST = true; gl.finish(); }
      const m = performance.memory.usedJSHeapSize; if (m > last) heap += m - last; last = m;
      if (i % 50 === 49) await new Promise(r => setTimeout(r, 0));
    }
    const st = a => { a = a.slice().sort((x, y) => x - y); return a.length ? { avg: +(a.reduce((x, y) => x + y, 0) / a.length).toFixed(3), p95: +a[a.length * .95 | 0].toFixed(3), max: +a[a.length - 1].toFixed(2) } : 0; }; const o = {}; for (const k in P) o[k] = st(P[k]);
    o.kbPerFrame = Math.round(heap / N / 1024); o.calls = tri.slice(2, 8); o.hud0 = !!HUD; return o;
  });
  const { profile } = await cdp.send('Profiler.stop'); console.log(m, JSON.stringify(r));
  { const h = (await cdp.send('HeapProfiler.stopSampling')).profile, A = {}, walk = (n, par) => { const f = n.callFrame, k = f.functionName + ':' + (f.lineNumber + 1), own = f.lineNumber > 10000 && par ? k + '<' + par : k; A[own] = (A[own] || 0) + n.selfSize; for (const c of n.children) walk(c, f.lineNumber < 9100 || !par ? k : par); }; walk(h.head, ''); console.log('ALLOC KB/frame', Object.entries(A).sort((a, b) => b[1] - a[1]).slice(0, 30).map(([k, v]) => k + ' ' + (v / 1024 / 500).toFixed(1)).join(' | ')); console.log('PROGRAM', await E(() => Object.entries(__CPK).sort((a, b) => b[1] - a[1]).slice(0, 24).map(e => e.join(' ')).join(' | '))); }
  const self = {}, dt = profile.timeDeltas, by = new Map(profile.nodes.map(n => [n.id, n])); let tot = 0;
  profile.samples.forEach((id, i) => { const n = by.get(id), f = n.callFrame, k = (f.functionName || '(anon)') + ':' + (f.lineNumber + 1); self[k] = (self[k] || 0) + dt[i]; tot += dt[i]; });
  await E(() => { const gl = __bs.renderer.getContext(); for (const k of Object.getOwnPropertyNames(gl)) if (k.startsWith('__')) delete gl[k.slice(2)]; });
  console.log(Object.entries(self).sort((a, b) => b[1] - a[1]).slice(0, 34).map(([k, v]) => k + ' ' + (v / 1000).toFixed(0)).join(' | '), 'total', (tot / 1000).toFixed(0));
}
await browser.close();
