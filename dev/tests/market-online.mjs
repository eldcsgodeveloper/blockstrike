import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import { chromium } from 'playwright';
import fs from 'fs';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const mk = async (url, tag) => {
  const ctx = await browser.newContext({ viewport: { width: 960, height: 540 } });
  const page = await ctx.newPage(); page.setDefaultTimeout(120000);
  page.on('pageerror', e => console.log(tag, 'pageerror:', e.message, e.stack.split('\n')[1]));
  page.on('console', m => { if (m.type() === 'error') console.log(tag, 'console error:', m.text()); });
  await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('fonts.g')) return r.fulfill({ body: '' }); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (!u.includes('127.0.0.1') && !u.includes('localhost')) return r.fulfill({ status: 404, body: '' }); return r.continue(); });
  await page.goto(url, { timeout: 180000, waitUntil: 'domcontentloaded' });
  await page.waitForFunction(() => window.__bs, null, { timeout: 180000 });
  await page.evaluate(() => document.querySelector('#gfxSeg [data-g="low"]').click());
  return page;
};
const PORT = 27115;
const A = await mk(`http://localhost:${PORT}/`, 'HOST');
const B = await mk(`http://127.0.0.1:${PORT}/`, 'FRIEND');
await A.waitForTimeout(800);
await A.evaluate(() => { Object.assign(__bs.SAVE.equip, { ak: 'ak_gem#417', m4: 'm4_glass#45', awp: 'awp_arc', deagle: 'dg_opal#7' }); }); await B.evaluate(() => { Object.assign(__bs.SAVE.equip, { ak: 'ak_lava', m4: 'm4_morph#88', awp: 'awp_marble#9', deagle: 'dg_agate#321' }); });
// friend makes a server profile with a few items
await B.evaluate(() => { __bs.SAVE.coins = 777; __bs.SAVE.inv.push({ u: 'abc1', s: 'flip_doppler', t: 1 }); });
await B.evaluate(() => document.getElementById('rankChip').click()); await B.waitForTimeout(1500); await B.fill('#profName', 'Buddy'); await B.fill('#profPin', '4321'); await B.click('#profNew'); await B.waitForTimeout(800);
console.log('profile:', await B.evaluate(() => document.getElementById('profSave').innerText.split('\n').slice(0, 3).join(' | ')));

for (const P of [A, B]) await P.setViewportSize({ width: 1280, height: 800 }); const J = (P, f, a) => P.evaluate(f, a);
for (const P of [A, B]) await J(P, () => { window.__BS_TEST = true; }); await A.waitForTimeout(1500); await J(A, () => { document.getElementById('rankChip').click(); }); await A.waitForTimeout(1500); await J(A, () => { document.getElementById('profName').value = 'Kyle'; document.getElementById('profPin').value = '1234'; }); await J(A, () => document.getElementById('profNew').click()); await A.waitForTimeout(3000);
await J(A, () => { const S = __bs.SAVE; S.coins = 100; const t = Date.now(); S.inv.push({ u: 'g1', s: 'ak_gem#4', t }, { u: 'g2', s: 'kar_lava', t }, { u: 'g3', s: 'm4_glass#45', t }, { u: 'g4', s: 'awp_arc', t }, { u: 'g5', s: 'dg_opal#7', t }); __bs.showTab('inv'); }); await A.waitForTimeout(3000);
await J(A, () => document.querySelector('[data-insp="ak_gem#4"]').click()); await A.waitForTimeout(3500); await A.screenshot({ path: OUT + 'i1.png' });
await J(A, () => document.querySelector('[data-a="sell"]').click()); await J(A, () => { document.getElementById('inPrice').value = '640'; }); await J(A, () => document.querySelector('[data-a="list"]').click()); await A.waitForTimeout(3000);
console.log('listed', await J(A, () => __bs.MK.rows.map(r => r.s + ' ' + r.p + ' ' + r.by).join() + ' | kyle inv ' + __bs.SAVE.inv.map(i => i.s)));
console.log(await J(A, async () => { const r = []; for (const [s, p] of [['kar_lava', 2500], ['m4_glass#45', 900], ['awp_arc', 120]]) r.push((await __bs.marketSell(s, p)).ok); return 'more listed ' + r; }));
await J(B, () => { __bs.SAVE.coins = 777; __bs.showTab('market'); }); await B.waitForTimeout(5000); await B.screenshot({ path: OUT + 'i2.png' });
const id = await J(B, () => __bs.MK.rows.find(r => r.s === 'ak_gem#4').id); for (let k = 0; k < 2; k++) { await J(B, id => document.querySelector(`[data-t="${id}"]`).click(), id); await B.waitForTimeout(3000); }
console.log('buddy', await J(B, () => __bs.SAVE.coins + ' coins, inv ' + __bs.SAVE.inv.map(i => i.s) + ' | ' + (document.querySelector('#mkBody .mpStatus') || {}).innerText));
await J(A, async () => { await __bs.marketSell('dg_opal#7', 50); }); await A.waitForTimeout(1500); console.log('kyle', await J(A, () => __bs.SAVE.coins + ' coins, inv ' + __bs.SAVE.inv.map(i => i.s)));
await J(A, () => { __bs.showTab('cases'); document.querySelector('[data-case="genesis"]').click(); document.querySelector('#caseGrid .ic').click(); }); await A.waitForTimeout(3500); await A.screenshot({ path: OUT + 'i3.png' }); await A.keyboard.press('Escape'); console.log('closed by Esc', await J(A, () => document.getElementById('inspect').hidden));
await J(A, () => __bs.showTab('inv')); await A.waitForTimeout(2500); await A.screenshot({ path: OUT + 'i4.png' }); await browser.close();