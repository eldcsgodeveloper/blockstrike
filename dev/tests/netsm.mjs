// how even is an online player's movement? feeds a steady run at 5 m/s with network wobble through old and new smoothing
import fs from 'fs';
const src = fs.readFileSync('/home/claude/game/index.html', 'utf8'), i = src.indexOf('function updateNetEnt('), j = src.indexOf('  e.onGround = true;\n  const hs', i);
let clockT = 0; const performance = { now: () => clockT * 1000 }, clamp = (v, a, b) => Math.max(a, Math.min(b, v)), wrapA = a => Math.atan2(Math.sin(a), Math.cos(a));
const neu = new Function('performance', 'clamp', 'wrapA', src.slice(i, j) + '}\nreturn updateNetEnt;')(performance, clamp, wrapA);
const old = (e, dt) => { const [x, , z] = e.netTarget, k = 1 - Math.exp(-dt * 18); e.pos.x += (x - e.pos.x) * k; };
const P = () => ({ x: 0, y: 0, z: 0, set(x, y, z) { this.x = x; this.y = y; this.z = z; } });
let sd = 7; const rnd = () => (sd = (sd * 16807) % 2147483647) / 2147483647;
for (const [n, f] of [['old', old], ['new', neu]]) { sd = 7; clockT = 0; const e = { pos: P(), vel: { x: 5, z: 0 }, yaw: 0, netYaw: 0, alive: true, netTarget: [0, 0, 0] }; const arr = []; for (let k = 1; k < 200; k++) arr.push([k * .05 + rnd() * .025, k * .25]); const V = []; let last = 0, lag = 0, c = 0;
  for (let fr = 0; fr < 1300; fr++) { const dt = 1 / 144; clockT += dt; while (arr.length && arr[0][0] <= clockT) { e.netTarget = [arr.shift()[1], 0, 0]; } f(e, dt); if (fr > 200) { V.push((e.pos.x - last) / dt); lag += clockT * 5 - e.pos.x; c++; } last = e.pos.x; }
  const m = V.reduce((a, b) => a + b) / V.length; console.log(n, 'speed', m.toFixed(2), 'wobble', Math.sqrt(V.reduce((a, b) => a + (b - m) ** 2, 0) / V.length).toFixed(2), 'min', Math.min(...V).toFixed(1), 'max', Math.max(...V).toFixed(1), 'behind ms', (lag / c / 5 * 1000).toFixed(0)); }
