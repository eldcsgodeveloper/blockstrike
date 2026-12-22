import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import { chromium } from 'playwright';
import fs from 'fs';
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
const browser = await chromium.launch(LAUNCH);
const mk = async (url, tag) => {
  const ctx = await browser.newContext({ viewport: { width: 960, height: 540 } });
  const page = await ctx.newPage(); page.setDefaultTimeout(120000);
  page.on('pageerror', e => (process.exitCode = 1, 0) || console.log(tag, 'pageerror:', e.message, e.stack.split('\n')[1]));
  page.on('console', m => { if (m.type() === 'error') console.log(tag, 'console error:', m.text()); });
  await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('fonts.g')) return r.fulfill({ body: '' }); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (!u.includes('127.0.0.1') && !u.includes('localhost')) return r.fulfill({ status: 404, body: '' }); return r.continue(); });
  await page.addInitScript(() => { window.__BS_NOREAL = 1; }); await page.goto(url, { timeout: 180000, waitUntil: 'domcontentloaded' });
  await page.waitForFunction(() => window.__bs, null, { timeout: 180000 });
  await page.evaluate(() => { document.querySelector('#gfxSeg [data-g="low"]').click(); __bs.renderer.render = () => {}; });
  return page;
};
const PORT = 27115;
const A = await mk(`http://localhost:${PORT}/`, 'HOST');
const B = await mk(`http://127.0.0.1:${PORT}/`, 'FRIEND');
await A.waitForTimeout(3000);
await A.evaluate(() => { __bs.SAVE.awpm = 'r700'; Object.assign(__bs.SAVE.equip, { ak: 'ak_gem#417', m4: 'm4_glass#45', awp: 'awp_arc', deagle: 'dg_opal#7' }); }); await B.evaluate(() => { Object.assign(__bs.SAVE.equip, { ak: 'ak_lava', m4: 'm4_morph#88', awp: 'awp_marble#9', deagle: 'dg_agate#321' }); });
// friend makes a server profile with a few items
await B.evaluate(() => { __bs.SAVE.coins = 777; __bs.SAVE.inv.push({ u: 'abc1', s: 'flip_doppler', t: 1 }); });
await B.evaluate(() => document.getElementById('rankChip').click()); await B.waitForTimeout(1500); await B.fill('#profName', 'Buddy'); await B.fill('#profPin', '4321'); await B.click('#profNew'); await B.waitForTimeout(3000);
console.log('profile:', await B.evaluate(() => document.getElementById('profSave').innerText.split('\n').slice(0, 3).join(' | ')));
await A.click('#tabs button[data-t="mp"]'); await A.fill('#mpName', 'Kyle'); await A.click('#mpHost'); await A.waitForTimeout(3000);
await B.click('#tabs button[data-t="mp"]'); await B.waitForSelector('#mpJoin'); await B.click('#mpJoin'); await B.waitForTimeout(600);
await B.click('button[data-team="CT"]'); await A.waitForTimeout(400);
await A.click('#mpDiff button[data-d="hard"]'); await A.waitForTimeout(400);
console.log('HOST lobby:', await A.evaluate(() => document.querySelector('.mpTeams').innerText.replace(/\n+/g, ' | ')));
console.log('FRIEND sees:', await B.evaluate(() => document.querySelector('#mpBody').innerText.match(/Bots: [a-z]+/)?.[0]));
await A.click('#mpStart');
await B.waitForFunction(() => window.__bs.player && window.__bs.game.state !== 'menu', null, { timeout: 90000, polling: 200 });
for (const P of [A, B]) await P.evaluate(() => __bs.forceControl());
await A.waitForTimeout(3000); const ff = s => A.evaluate(s => { for (let i = 0; i < s * 30; i++) __bs.step(1 / 30); }, s);
await ff(5.2); await A.waitForFunction(() => __bs.game.state === 'live', null, { timeout: 60000, polling: 100 });
const teams = P => P.evaluate(() => __bs.ents.map(e => `${e.name}:${e.team}`).join(' '));
const sk = P => P.evaluate(() => __bs.ents.filter(e => !/bot/i.test(e.name + (e.bot ? 'bot' : '')) || e.human || e.isPlayer).map(e => e.name + ':' + e.weapon.type + ':' + (e.weapon.skin || '-')).join('  ')); for (const P of [A, B]) await P.evaluate(() => { window.__kc = 0; setInterval(() => { if (__bs.KC.on) window.__kc++; }, 100); }); console.log('SKINS host sees  ', await sk(A)); console.log('SKINS friend sees', await sk(B));
console.log('diff on friend:', await B.evaluate(() => __bs.settings.diff), '| teams host:', await teams(A));
console.log('friend sees host sniper:', await B.evaluate(() => __bs.ents.find(e => e.name === 'Kyle').skins.awp), '| host sees friend:', await A.evaluate(() => __bs.ents.find(e => e.name === 'Buddy').skins.awp));
// smoke: friend throws one
await B.evaluate(() => { const p = __bs.player; p.nades = 1; __bs.setSlot('nade'); });
await B.evaluate(() => { for (let i = 0; i < 20; i++) __bs.step(1 / 30); document.getElementById('gl').dispatchEvent(new MouseEvent('mousedown', { button: 0 })); for (let i = 0; i < 30; i++) __bs.step(1 / 30); dispatchEvent(new MouseEvent('mouseup', { button: 0 })); });
await B.waitForTimeout(3000); await ff(3); await B.evaluate(() => { for (let i = 0; i < 90; i++) __bs.step(1 / 30); });
console.log('smokes host/friend:', await A.evaluate(() => __bs.smokes.length + __bs.nades.length), await B.evaluate(() => __bs.smokes.length + __bs.nades.length + ' held ' + __bs.player.held));
// team switch request, then the host ends the round
await B.evaluate(() => dispatchEvent(new KeyboardEvent('keydown', { code: 'KeyM' }))); await B.evaluate(() => dispatchEvent(new KeyboardEvent('keyup', { code: 'KeyM' })));
await A.waitForTimeout(400);
await A.evaluate(() => __bs.endRound('T', 'test')); await ff(5.2); await B.waitForTimeout(1500);
console.log('after switch host:', await teams(A)); console.log('after switch friend:', await teams(B), '| me', await B.evaluate(() => __bs.player.team));
// take over: host kills the friend; friend spectates and presses E
await ff(5.2);
await A.evaluate(() => { const f = __bs.ents.find(e => e.remote), b = __bs.ents.find(e => e.team !== f.team); f.protectT = 0; __bs.damage(f, 300, b, false, 'AK-47'); });
await B.waitForTimeout(3000); await B.evaluate(() => { for (let i = 0; i < 80; i++) { __bs.step(1 / 30); __bs.updateCamera(1 / 30); } });
await B.evaluate(() => { for (let k = 0; k < 4 && __bs.specEnt && __bs.specEnt.human; k++) { document.getElementById('gl').dispatchEvent(new MouseEvent('mousedown', { button: 0 })); dispatchEvent(new MouseEvent('mouseup', { button: 0 })); __bs.updateCamera(1 / 30); } });
console.log('friend spectating:', await B.evaluate(() => __bs.specEnt ? __bs.specEnt.name + ' bot:' + !__bs.specEnt.human : 'none'), await B.evaluate(() => document.getElementById('spec').innerText.replace(/\n/g, ' ')));
await B.evaluate(() => dispatchEvent(new KeyboardEvent('keydown', { code: 'KeyE' }))); await B.evaluate(() => dispatchEvent(new KeyboardEvent('keyup', { code: 'KeyE' })));
await B.waitForTimeout(3000);
console.log('takeover friend:', await B.evaluate(() => __bs.player.alive + ' hp ' + __bs.player.health), '| host:', await A.evaluate(() => { const f = __bs.ents.find(e => e.remote); const t = __bs.ents.find(e => e.taken); return f.alive + ' took ' + (t ? t.name : 'none'); }));
// halftime: host fast-forwards rounds
for (let i = 0; i < 6; i++) { await A.evaluate(() => __bs.endRound('T', 'test')); await ff(5.2); }
await B.waitForTimeout(3000);
console.log('round', await A.evaluate(() => __bs.game.round + ' score ' + JSON.stringify(__bs.game.score)), '| friend', await B.evaluate(() => __bs.game.round + ' score ' + JSON.stringify(__bs.game.score) + ' me ' + __bs.player.team));
console.log('host teams', await teams(A)); console.log('friend teams', await teams(B));
// finish the match and check MMR on the friend
for (let i = 0; i < 12; i++) { const st = await A.evaluate(() => __bs.game.state); if (st === 'matchEnd') break; await A.evaluate(() => __bs.endRound(__bs.player.team, 'test')); await ff(5.2); }
await B.waitForTimeout(1500);
console.log('end friend:', await B.evaluate(() => document.getElementById('endP').innerText), '| mmr', await B.evaluate(() => __bs.SAVE.mmr + ' w' + __bs.SAVE.w + ' l' + __bs.SAVE.l));
console.log('end host:', await A.evaluate(() => document.getElementById('endP').innerText));
for (const [n, P] of [['host', A], ['friend', B]]) console.log('LOG', n, await P.evaluate(() => JSON.stringify(__bs.SAVE.log[0])));
console.log('KILLCAM ticks host', await A.evaluate(() => window.__kc), 'friend', await B.evaluate(() => window.__kc));
await browser.close();
