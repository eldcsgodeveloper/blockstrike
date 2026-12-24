// how a soldier's left hand and fingers sit on every gun, at rest and through a reload -> export/holds.json
import fs from 'fs'; import { open, saveTex } from './lib.mjs';
const OUT = '/home/claude/ue/export/vm/'; fs.mkdirSync(OUT, { recursive: true });
const { browser, page, start, helpers } = await open(); await start('dunes'); await page.waitForTimeout(1500); await page.evaluate(helpers);

await page.evaluate(() => { window.ALTSKIN = base => base + __bs.ALT[base].s; });
const ALT = { g3: 'ak', g36: 'm4', r700: 'awp' }, OUTR = {};
for (const k of ['ak', 'g3', 'm4', 'g36', 'awp', 'r700', 'deagle']) {
  const r = await page.evaluate(([k, base]) => { const b = __bs, T = b.THREE, e = b.ents.find(e => e.model && e.model.real && e !== b.player), G = b.GUNS[base]; e.skins = {}; e.alive = true; e.vel.set(0, 0, 0); e.pitch = 0; e.yaw = 0; e.crouch = 0; e.onGround = true; e.held = 'gun'; e.weapon = { type: base, skin: k !== base ? ALTSKIN(base) : '', mag: 30, reserve: 90, nextFire: 0, shot: 0, lastShot: -9, reloading: 0 };
    const cam = b.camera; if (cam) cam.position.copy(e.pos).add(new T.Vector3(0, 1.5, 4));
    for (let i = 0; i < 40; i++) { b.animChar(e, 1 / 30); for (const [q, v] of b.RDY.m) if (q.startsWith('f|')) v.ok = true; }
    const B = {}; e.model.root.traverse(o => { if (o.isBone) B[o.name] = o; }); const key = n => Object.keys(B).find(q => q.endsWith(n)), R = B[key('RightHand')], L = B[key('LeftHand')];
    const rel = () => { e.model.root.updateMatrixWorld(true); const m = R.matrixWorld.clone().invert().multiply(L.matrixWorld), p = new T.Vector3(), q = new T.Quaternion(), s = new T.Vector3(); m.decompose(p, q, s); return [...p.toArray(), ...q.toArray()]; };
    const out = { mk: e.model.gun && e.model.gun.mk, on: !!(e.model.hands && !e.model.hands.off), k: e.model.hands && e.model.hands.k, rest: rel(), f: {}, rl: [] }; for (const n in B) if (/Hand(Thumb|Index|Middle|Ring|Pinky)/.test(n)) out.f[n] = B[n].quaternion.toArray();
    const N = 30; for (let i = 0; i <= N; i++) { e.weapon.reloading = Math.max(1e-3, G.reload * (1 - i / N)); b.animChar(e, 1e-4); out.rl.push(rel()); } e.weapon.reloading = 0; return out; }, [k, ALT[k] || k]);
  OUTR[k] = r; console.log(k, r.mk, r.on, r.k, r.rest.map(x => +x.toFixed(3)).join(' '), 'fingers', Object.keys(r.f).length, 'low', Math.max(...r.rl.map(a => Math.hypot(a[0], a[1], a[2]))).toFixed(2));
}
fs.writeFileSync('/home/claude/ue/export/holds.json', JSON.stringify(OUTR)); await browser.close();
