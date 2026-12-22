import { LAUNCH, GAME_URL, THREE_DIR, CHARS_DIR, TEX_DIR, PC_DIR, OUT } from './env.mjs';
import { pathToFileURL, fileURLToPath } from 'url';
import fs from 'fs';
import { chromium } from 'playwright';
const browser = await chromium.launch(LAUNCH);
const page = await browser.newPage({ viewport: { width: 640, height: 360 } });
const three = fs.readFileSync(THREE_DIR + 'build/three.module.js');
page.on('pageerror', e => console.log('pageerror', e.message));
await page.route('**/*', r => { { const lu = r.request().url(); const mj = lu.match(/three@[\d.]+\/examples\/jsm\/(.*)$/); if (mj) return r.fulfill({ body: fs.readFileSync(THREE_DIR + 'examples/jsm/' + mj[1]), contentType: 'application/javascript' }); const mc = lu.match(/\/chars\/([\w.-]+\.glb)$/); if (mc && fs.existsSync(CHARS_DIR + '' + mc[1])) return r.fulfill({ body: fs.readFileSync(CHARS_DIR + '' + mc[1]), contentType: 'model/gltf-binary', headers: { 'access-control-allow-origin': '*' } }); const mlk = lu.match(/\/((?:env|props|guns|snd|fx)\/[\w.-]+)$/); if (mlk && !lu.startsWith('file:') && fs.existsSync(TEX_DIR + '../' + mlk[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '../' + mlk[1]), contentType: mlk[1].endsWith('.glb') ? 'model/gltf-binary' : mlk[1].endsWith('.webp') ? 'image/webp' : 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); const mt = lu.match(/\/tex\/([\w.-]+\.jpg)$/); if (mt && fs.existsSync(TEX_DIR + '' + mt[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + mt[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); }  const u = r.request().url(); if (u.includes('three.module.js')) return r.fulfill({ body: three, contentType: 'application/javascript' }); if (u.startsWith('file:')) return r.continue(); { const m = u.match(/\/tex\/([\w.-]+\.jpg)$/); if (m && fs.existsSync(TEX_DIR + '' + m[1])) return r.fulfill({ body: fs.readFileSync(TEX_DIR + '' + m[1]), contentType: 'image/jpeg', headers: { 'access-control-allow-origin': '*' } }); } return r.fulfill({ body: '' }); });
await page.addInitScript(() => { window.__BS_TEST = true; });
await page.goto(GAME_URL);
await page.waitForFunction(() => window.__bs && __bs.REAL.ready, null, { timeout: 200000 });
const out = await page.evaluate(() => { const b = __bs, T = b.THREE, r = []; b.settings.map='dunes'; b.settings.mode='comp'; document.getElementById('play').click(); for (let i=0;i<180;i++) b.step(1/30); b.game.state='live'; b.forceControl();
  const p=b.player; const W=o=>o.getWorldPosition(new T.Vector3());
  const run=(name,n,pre)=>{ let prev=null, mj=0, mjt=0, gap={R:0,L:0}; for(let i=0;i<n;i++){ if(pre)pre(i); b.updateVM(1/60); const g=b.vmGun,A=g.userData.arms; if(!A){r.push(name+' no arms');return;} g.updateMatrixWorld(true);
      const host=(A.host||g).getWorldQuaternion(new T.Quaternion()); const cur={}; for(const s of ['R','L']) if(A[s]) { cur[s]=A[s].fore.getWorldQuaternion(new T.Quaternion()); const c=A[s==='R'?'grip':'sup']; if(c){ const w=g.localToWorld(c.clone()); const m=W(A[s].hand).lerp(W(A[s].fing.Middle[0]),0.55); gap[s]=Math.max(gap[s],m.distanceTo(w)*1000);} }
      if(prev){ const hs=host.angleTo(prev.host)*57.3; for(const s in cur){ const j=cur[s].angleTo(prev[s])*57.3-hs; if(j>mj){mj=j;mjt=i;} } } prev={...cur,host}; }
    r.push(name+' elbow jump beyond gun/knife motion: '+mj.toFixed(1)+' deg @'+(mjt/60).toFixed(2)+'s  palm-to-grip mm R '+gap.R.toFixed(0)+' L '+gap.L.toFixed(0)); };
  const gun=g=>{ p.held='gun'; if(g==='deagle')p.weapon=p.pistol; else p.weapon=p.primary={type:g,skin:'',mag:30,reserve:90,nextFire:0,shot:0,lastShot:-9,reloading:0}; b.vmRefresh(); };
  for(const g of ['ak','awp','deagle']){ gun(g); run(g+' idle',60); run(g+' walk',120,()=>{p.vel.set(4,0,2);p.onGround=true;}); run(g+' turn',60,i=>{p.yaw+=0.05*Math.sin(i/5);}); p.vel.set(0,0,0);
    const total=2.2; run(g+' reload',140,i=>{p.weapon.reloading=Math.max(0,total-i/60);}); p.weapon.reloading=0; }
  for(const k of ['karambit','bowie','stiletto','m9','butterfly','flip']){ p.held='knife'; p.knife=k; b.vmRefresh(); for(const an of ['draw','slash1','slash2','stab','inspect']){ b.VM.ka={name:an,t:0}; run(k+' '+an,an==='inspect'?250:70); } }
  return r.join('\n'); });
console.log(out); await browser.close();
