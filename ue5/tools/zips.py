import os,zipfile,sys,shutil
SRC='Import2/'; OUT='/mnt/user-data/outputs/parts/'; shutil.rmtree(OUT,ignore_errors=True); os.makedirs(OUT); LIM=23.5e6
sent=set(open('sent.txt').read().split('\n')) if os.path.exists('sent.txt') else set(); old='BlockStrikeUE/Import/Textures/'
F=[]
for r,_,fs in os.walk(SRC):
    for f in fs:
        p=os.path.join(r,f); rel=p[len(SRC):]; k=f'{rel}:{os.path.getsize(p)}'
        if rel.startswith('Data'): continue
        if k in sent or (rel.startswith('Textures/') and os.path.exists(old+f) and os.path.getsize(old+f)==os.path.getsize(p)): continue
        F.append((p,'Import/'+rel,k))
import zlib
def z(p): d=open(p,'rb').read(); return len(zlib.compress(d,6)) if p.endswith(('.glb','.json')) else len(d)
F=sorted(((z(p),p,a,k) for p,a,k in F),reverse=True); bins=[]
for s,p,a,k in F:
    for b in bins:
        if b[0]+s<LIM: b[0]+=s; b[1].append((p,a)); break
    else: bins.append([s,[(p,a)]])
for i,b in enumerate(bins):
    with zipfile.ZipFile(OUT+f'import_{i}.zip','w') as Z:
        for p,a in b[1]: Z.write(p,a,zipfile.ZIP_DEFLATED if p.endswith(('.glb','.json')) else zipfile.ZIP_STORED,compresslevel=6)
open('sending.txt','w').write('\n'.join(k for *_,k in F)); print(len(F),'files',len(bins),'zips',sum(b[0] for b in bins)/1e6,'biggest',max(b[0] for b in bins)/1e6)
