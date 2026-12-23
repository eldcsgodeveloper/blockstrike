// compares hitboxes with the drawn soldiers: node hitfit.mjs
import fs from 'fs';
const src = fs.readFileSync(new URL('./shot-maps.mjs', import.meta.url),'utf8').split("// WAIT=ms")[0];
fs.writeFileSync(new URL('./_hf.mjs', import.meta.url), src + `
await page.evaluate(()=>{const b=__bs;b.settings.map='dunes';b.settings.mode='comp';b.settings.team='CT';document.getElementById('play').click();for(let i=0;i<180;i++)b.step(1/30);b.game.state='live';});
const R=await page.evaluate(()=>{const b=__bs,T=b.THREE,V=T.Vector3,out=[],fit={};
 const men=b.ents.filter(e=>e!==b.player&&e.model&&e.model.real); const pick=[men.find(e=>e.team==='T'),men.find(e=>e.team==='CT')];
 for(const e of pick) for(const pose of ['stand','run','strafe','crouch','crouchwalk']){ e.pos.set(40,0,40);e.yaw=0;e.pitch=0;e.health=100;e.alive=true;
  for(let i=0;i<40;i++){e.crouch=pose.startsWith('crouch')?1:0;const s=pose==='run'?5.5:pose==='strafe'?4:pose==='crouchwalk'?2:0;e.vel.set(pose==='strafe'?s:0,0,pose==='strafe'?0:-s);e.pos.set(40,0,40);e.onGround=true;b.animChar(e,1/30);} e.model.root.visible=true;e.model.root.updateMatrixWorld(true);
  const tri=[]; const tmp=new V();
  e.model.root.traverse(o=>{ if(!o.isSkinnedMesh||!o.visible)return; let q=o,vis=true;while(q){if(!q.visible)vis=false;q=q.parent;}if(!vis)return; const g=o.geometry,p=g.attributes.position,N=p.count,W=new Float32Array(N*3);o.skeleton.update(); const bw=o.skeleton.bones.map(x=>x.name.replace(/^.*mixamorig:?/,''));
   for(let i=0;i<N;i++){tmp.fromBufferAttribute(p,i);o.applyBoneTransform(i,tmp);tmp.applyMatrix4(o.matrixWorld);W[i*3]=tmp.x;W[i*3+1]=tmp.y;W[i*3+2]=tmp.z;
    if(pose==='stand'){const si=g.attributes.skinIndex,sw=g.attributes.skinWeight;let k=0;for(let j=1;j<4;j++)if(sw.getComponent(i,j)>sw.getComponent(i,k))k=j;const n=bw[si.getComponent(i,k)];(fit[n]||(fit[n]=[])).push([tmp.x,tmp.y,tmp.z]);}}
   const ix=g.index; const M=ix?ix.count:N; for(let i=0;i<M;i+=3){const a=ix?ix.getX(i):i,c=ix?ix.getX(i+1):i+1,d=ix?ix.getX(i+2):i+2;tri.push(W[a*3],W[a*3+1],W[a*3+2],W[c*3],W[c*3+1],W[c*3+2],W[d*3],W[d*3+1],W[d*3+2]);} });
  // draw the silhouettes on grids of 2 cm from three sides, by filling projected triangles
  for(const [vn,ax] of [['front',0],['side',1],['diag',2]]){ const c=Math.cos(ax===1?Math.PI/2:ax===2?Math.PI/4:0),s=Math.sin(ax===1?Math.PI/2:ax===2?Math.PI/4:0),S=.02,GW=100,GH=105,m=new Uint8Array(GW*GH);
   const U=(x,z)=>(((x-40)*c+(z-40)*s)/S)+GW/2; for(let i=0;i<tri.length;i+=9){const x=[U(tri[i],tri[i+2]),U(tri[i+3],tri[i+5]),U(tri[i+6],tri[i+8])],y=[tri[i+1]/S,tri[i+4]/S,tri[i+7]/S];const x0=Math.max(0,Math.floor(Math.min(...x))),x1=Math.min(GW-1,Math.ceil(Math.max(...x))),y0=Math.max(0,Math.floor(Math.min(...y))),y1=Math.min(GH-1,Math.ceil(Math.max(...y)));const A=(x[1]-x[0])*(y[2]-y[0])-(x[2]-x[0])*(y[1]-y[0]);if(Math.abs(A)<1e-9)continue;for(let gy=y0;gy<=y1;gy++)for(let gx=x0;gx<=x1;gx++){const px=gx+.5,py=gy+.5,w0=((x[1]-px)*(y[2]-py)-(x[2]-px)*(y[1]-py))/A,w1=((x[2]-px)*(y[0]-py)-(x[0]-px)*(y[2]-py))/A;if(w0>=-.02&&w1>=-.02&&w0+w1<=1.02)m[gy*GW+gx]=1;}}
   const hb=b.hitboxes(e),d=new V(-s,0,c); let mesh=0,oldMiss=0,oldAir=0,newMiss=0,newAir=0;const pic=[];
   for(let gy=GH-1;gy>=0;gy--){let row='';for(let gx=0;gx<GW;gx++){const u=(gx+.5-GW/2)*S,o=new V(40+u*c+s*5,(gy+.5)*S,40+u*s-c*5);const on=m[gy*GW+gx],od=b.rayBox(o,d,hb.hmin,hb.hmax)!==null||b.rayBox(o,d,hb.bmin,hb.bmax)!==null,q=b.rayMan(e,o,d,20);if(on)mesh++;if(on&&!od)oldMiss++;if(!on&&od)oldAir++;if(on&&!q)newMiss++;if(!on&&q)newAir++;row+=on?(q?(q.part==='head'?'H':q.part==='leg'?'l':'b'):'x'):(q?'+':' ');}if(gy%2===0)pic.push(row.slice(12,88));}
   const pc=x=>Math.round(x/mesh*100); out.push({t:e.team+' '+pose+' '+vn,o:'old miss '+pc(oldMiss)+'% air '+pc(oldAir)+'%   new miss '+pc(newMiss)+'% air '+pc(newAir)+'%',pic}); }
  if(pose==='stand'){ const F={};for(const c of b.capsOf(e)){const L=c.B.clone().sub(c.A),l2=L.lengthSq();const names=c.a.name.replace(/^.*mixamorig:?/,'');const P=fit[names]||[];const rr=[];for(const p of P){const v=new V(...p).sub(c.A),t=v.dot(L)/l2;if(t<0||t>1)continue;rr.push(v.addScaledVector(L,-t).length());}rr.sort((x,y)=>x-y);F[names]=[rr.length,c.r,...[.5,.75,.9].map(k=>+(rr[Math.floor(rr.length*k)]||0).toFixed(3))].join(' ');} out.push({t:'RADII '+e.team,o:JSON.stringify(F)}); for(const k in fit)delete fit[k]; }
 } return out;});
for(const r of R) console.log(r.t+': '+r.o); if(process.argv[2]) for(const r of R.filter(r=>r.t.includes(process.argv[2])&&r.pic)) console.log(r.t+'\\n'+r.pic.join('\\n'));
await browser.close();`);
await import(new URL('./_hf.mjs', import.meta.url));
