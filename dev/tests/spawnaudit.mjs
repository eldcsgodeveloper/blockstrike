// how soon can an enemy see into your spawn, on every map: node spawnaudit.mjs [maps] [draw]
import fs from 'fs';
const src = fs.readFileSync(new URL('./shot-maps.mjs', import.meta.url),'utf8').split("// WAIT=ms")[0].replace(/if \(0\) window.__BS_NOREAL = 1/,'window.__BS_NOREAL = 1');
fs.writeFileSync(new URL('./_sa.mjs', import.meta.url), src + `
const OPS=JSON.parse(process.env.OPS||'{}');const names=(process.argv[2]||'dunes,office,tube,harbor,alpine,villa,foundry,tramline,souk,storm,duel').split(',');
for(const m of names){ const r=await page.evaluate(([m,draw,ops])=>{ const b=__bs,V=b.THREE.Vector3; if(ops){const g0=b.MAPS[m].grid;b.MAPS[m].grid=()=>{const g=g0().map(r=>[...r]);for(const[x0,z0,x1,z1,c]of ops)for(let z=z0;z<=z1;z++)for(let x=x0;x<=x1;x++)g[z][x]=c;return g;};} b.loadMap(m); const G=b.GR,H=G.length,W=G[0].length,S={T:[],CT:[]};
 for(let z=0;z<H;z++)for(let x=0;x<W;x++){if(G[z][x]==='T')S.T.push([x,z]);if(G[z][x]==='U')S.CT.push([x,z]);}
 const walk=(x,z)=>x>=0&&z>=0&&x<W&&z<H&&b.maxH(x*2+1,z*2+1,.3)<1.2;
 const field=src=>{const D=new Float64Array(W*H).fill(1e9),q=[];for(const[x,z]of src){D[z*W+x]=0;q.push([0,x,z]);}while(q.length){q.sort((a,c)=>c[0]-a[0]);const[d,x,z]=q.pop();if(d>D[z*W+x])continue;for(let i=-1;i<2;i++)for(let j=-1;j<2;j++){if(!i&&!j)continue;const X=x+i,Z=z+j;if(!walk(X,Z)||(i&&j&&(!walk(x+i,z)||!walk(x,z+j))))continue;const n=d+Math.hypot(i,j)*2/6.25;if(n<D[Z*W+X]-1e-4){D[Z*W+X]=n;q.push([n,X,Z]);}}}return D;};
 const F={T:field(S.T),CT:field(S.CT)}, out=[];
 const sees=(x,z,s)=>{const o=new V(x*2+1,1.62,z*2+1);for(const y of [1.6,1.0]){const d=new V(s[0]*2+1-o.x,y-o.y,s[1]*2+1-o.z),L=d.length();d.divideScalar(L);const h=b.castRay(o,d,L);if(!h||h.t>L-.4)return L;}return 0;};
 for(const vic of ['T','CT']){const en=vic==='T'?'CT':'T',P=[];for(let z=0;z<H;z++)for(let x=0;x<W;x++){const t=F[en][z*W+x];if(t>9||!walk(x,z))continue;let n=0,L=0;for(const s of S[vic]){const l=sees(x,z,s);if(l){n++;L=l;}}if(n)P.push([+t.toFixed(1),x,z,n+'/'+S[vic].length,Math.round(L)+'m']);}P.sort((a,c)=>a[0]-c[0]);out.push(vic+' spawn seen by '+en+': '+(P.length?P.length+' cells, before 5 s: '+P.filter(p=>p[0]<5).length+', first '+P.slice(0,4).map(p=>p.join(' ')).join(' | '):'never within 9 s'));}
 const site={};for(const c of 'AB')for(const s of ['T','CT']){let t=1e9;for(let z=0;z<H;z++)for(let x=0;x<W;x++)if(G[z][x]===c)t=Math.min(t,F[s][z*W+x]);site[s+'→'+c]=+t.toFixed(1);}
 return m+'  '+JSON.stringify(site)+'\\n  '+out.join('\\n  ')+(draw?'\\n'+G.map((r,z)=>String(z).padStart(2)+' '+(Array.isArray(r)?r.join(''):r)).join('\\n'):''); },[m,process.argv[3],OPS[m]]); console.log(r); }
await browser.close();`);
await import(new URL('./_sa.mjs', import.meta.url));
