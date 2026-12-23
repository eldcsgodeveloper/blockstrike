"""finishes, thumbnails and the list of them for Unreal"""
import json,os,shutil,glob
from PIL import Image
O='Import4/'; shutil.rmtree(O,ignore_errors=True); os.makedirs(O+'Skins'); os.makedirs(O+'UI'); J=json.load(open('export/skins/skins.json')); BX=json.load(open('export/skins/box.json')); S=[]
for s in J['skins']:
    d=dict(id=s['id'],w=s['w'],name=s['name'],r=s['r']); p='export/skins/'+s['id']
    if s.get('cs'): d['cs']=s['cs']
    if s.get('anim'): d['anim']=True
    if s.get('gen'): d['gen']=True
    if os.path.exists(p+'.json'): c,r,g,w=json.load(open(p+'.json')); d.update(coat=round(c,3),rel=round(r,3),wear=round(w,3)); g and d.update(glow=True); shutil.copy(p+'_a.jpg',O+'Skins/'); shutil.copy(p+'_b.jpg',O+'Skins/')
    elif s['w']!='glove': print('no pictures',s['id'])
    if s.get('fx') and s['fx']!='ice' and s['w']!='glove':
        q,o=BX[s['w']]; f=s.get('off') or [3.7,9.1]; h=lambda x:[round(((v/255+.055)/1.055)**2.4 if v>10 else v/255/12.92,5) for v in (int(x[i:i+2],16) for i in (1,3,5))]
        cs=s['c']; d.update(fx=s['fx'],c=[y for i in range(4) for y in h(cs[min(i,len(cs)-1)])],v=((s.get('v') or [.5]*4)+[0]*4)[:4],q=[round(q[0]+f[0],4),round(q[1]+f[1],4),round(q[2]+f[0],4),round(q[3]+f[1],4)],b=[round(o[0]+f[0],4),round(o[1]+f[1],4),round(o[2]+f[0],4),round(o[3]+f[1],4)],off=f,coat=.1 if s['fx']=='lava' else .35 if s['fx'] in('gem','chrome') else .8)
    S.append(d)
C=[dict(id=k,name=c['name'].replace(' Case',''),col=(c.get('shell') or c['col'][0]).lstrip('#') if 0 else c['col'][0].lstrip('#')) for sh in J['shelves'] for k in sh[1] for c in [J['cases'][k]]]
json.dump(dict(skins=S,cases=C,chal=J['chal']),open('BlockStrikeUE/Content/Data/skins.json','w'),separators=(',',':'))
for f in glob.glob('export/thumbs/*.webp'): Image.open(f).convert('RGBA').save(O+'UI/'+os.path.basename(f)[:-5]+'.png')
E='/home/claude/blockstrike/env/'
for f in glob.glob(E+'map_*.webp')+glob.glob(E+'rank_*.webp'): Image.open(f).convert('RGBA' if 'rank' in f else 'RGB').save(O+'UI/'+os.path.basename(f)[:-5]+'.png')
import numpy as np
y,x=np.mgrid[-1:1:512j,-1:1:512j]; r=np.minimum(1,np.hypot(x,y)); a=(np.exp(-r*r*5)*(1-r*r)*255).astype('u1'); g=np.full((512,512,4),255,'u1'); g[...,3]=a; Image.fromarray(g).save(O+'UI/glow.png')
print(len(S),'finishes',len(C),'cases',len(os.listdir(O+'UI')),'pictures',sum(os.path.getsize(O+'Skins/'+f) for f in os.listdir(O+'Skins'))/1e6)
