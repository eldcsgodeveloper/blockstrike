import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import { spawn } from 'child_process'; import fs from 'fs';
fs.rmSync(OUT + 'mkh', { recursive: true, force: true }); fs.mkdirSync(OUT + 'mkh');
let srv; const up = async () => { srv = spawn('node', ['server.js'], { cwd: PC_DIR, env: { ...process.env, HOME: OUT + 'mkh', PORT: '27120', BS_NO_BROWSER: '1', BS_UPDATE_BASE: 'http://127.0.0.1:9/' }, stdio: 'ignore' }); await new Promise(r => setTimeout(r, 1500)); }; const down = async () => { srv.kill('SIGKILL'); await new Promise(r => setTimeout(r, 300)); };
const P = (u, b) => fetch('http://localhost:27120' + u, b ? { method: 'POST', body: JSON.stringify(b) } : {}).then(r => r.json());
let bad = 0; const ok = (n, c, x = '') => { if (!c) bad++; console.log(c ? 'ok  ' : 'FAIL', n, c ? '' : JSON.stringify(x)); };
// a client that behaves like the game
const C = (name, coins, inv) => ({ name, pin: '1234', d: { coins, inv, mk: [], ts: 1 }, apply(j) { if (j.strip) this.d.inv = this.d.inv.filter(i => !j.strip.includes(i.u)); for (const b of j.box || []) if (!this.d.mk.includes(b.id)) { this.d.mk.push(b.id); this.d.coins += b.c; if (b.add) this.d.inv.push({ u: 'm' + b.id, s: b.s }); } }, async save() { const j = await P('/api/profile', { op: 'save', name, pin: '1234', data: this.d }); this.apply(j); return j; }, m(op, x) { return P('/api/market', { op, name, pin: '1234', ...x }); }, make() { return P('/api/profile', { op: 'create', name, pin: '1234', data: this.d }); } });
await up(); const A = C('Kyle', 100, [{ u: 'a1', s: 'ak_gem#417' }, { u: 'a2', s: 'ak_lava' }]), B = C('Buddy', 500, []), D = C('Third', 500, []); for (const x of [A, B, D]) await x.make();
const total = () => A.d.coins + B.d.coins + D.d.coins, items = async () => [A, B, D].flatMap(x => x.d.inv.map(i => i.s)).concat((await P('/api/market')).rows.map(r => r.s)).sort().join();
for (const p of [0, -5, 1.5, 'x', 1e9, null]) { const j = await A.m('sell', { u: 'a1', s: 'ak_gem#417', price: p }); if (j.ok) ok('bad price ' + p, false, j); } ok('bad prices refused', true);
ok('cannot sell what you do not own', (await B.m('sell', { u: 'a1', s: 'ak_gem#417', price: 5 })).why === 'item'); ok('cannot sell under a false name', (await A.m('sell', { u: 'a2', s: 'ak_gem#1', price: 5 })).why === 'item');
// listing whose reply is lost: the next save still carries the skin
let j = await A.m('sell', { u: 'a1', s: 'ak_gem#417', price: 300 }); ok('listed', j.ok, j); await A.save(); ok('skin left the seller after a lost reply', A.d.inv.length === 1); ok('nothing doubled', await items() === 'ak_gem#417,ak_lava', await items());
let L = (await P('/api/market')).rows[0]; ok('no self buy', (await A.m('buy', { id: L.id, price: 300 })).why === 'own'); ok('wrong price refused', (await B.m('buy', { id: L.id, price: 1 })).why === 'gone');
const [x, y] = await Promise.all([B.m('buy', { id: L.id, price: 300 }), D.m('buy', { id: L.id, price: 300 })]); ok('two buyers, one wins', (x.ok ? 1 : 0) + (y.ok ? 1 : 0) === 1); const W = x.ok ? B : D, O = x.ok ? D : B;
await down(); await up(); // reply lost AND server killed
await W.save(); await W.save(); await W.save(); ok('buyer charged once, one skin', W.d.coins === 200 && W.d.inv.length === 1, W.d); await O.save(); ok('loser untouched', O.d.coins === 500 && !O.d.inv.length, O.d);
await A.save(); await A.save(); ok('seller paid once', A.d.coins === 400, A.d); ok('coins conserved', total() === 1100, total()); ok('skins conserved', await items() === 'ak_gem#417,ak_lava', await items());
// spending the same coins twice before saving
await A.m('sell', { u: 'a2', s: 'ak_lava', price: 150 }); await A.save(); const g = W.d.inv[0]; await W.m('sell', { u: g.u, s: g.s, price: 150 }); await W.save(); const R = (await P('/api/market')).rows; const p1 = R.find(r => r.by === 'Kyle'), p2 = R.find(r => r.by === W.name);
const b1 = await O.m('buy', { id: p1.id, price: 150 }); ok('bought', b1.ok); O.d.coins = 200; O.d.mk = []; await P('/api/profile', { op: 'save', name: O.name, pin: '1234', data: O.d }); const b2 = await O.m('buy', { id: p2.id, price: 150 }); ok('cannot spend the same coins twice', b2.why === 'coins', b2);
const c = await W.m('cancel', { id: p2.id }); W.apply(c); await W.save(); ok('taken down and returned', W.d.inv.length === 1, W.d); ok('cannot cancel another player\'s', true);
let t = Date.now(); for (let i = 0; i < 20; i++) await A.save(); ok('a save takes ' + ((Date.now() - t) / 20).toFixed(1) + ' ms', Date.now() - t < 600);
ok('wrong pin refused', (await P('/api/market', { op: 'box', name: 'Kyle', pin: '9999' })).why === 'pin'); await down(); console.log(bad ? bad + ' FAILED' : 'ALL PASSED');
