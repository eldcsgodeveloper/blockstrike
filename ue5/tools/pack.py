import json,base64,numpy as np,struct,os,shutil,subprocess,urllib.request,sys
X='export/'; O='BlockStrikeUE/Import/'; os.makedirs(O+'Textures',exist_ok=True); os.makedirs(O+'Meshes',exist_ok=True); os.makedirs(O+'Sounds',exist_ok=True)
TX={t['id']:t for t in json.load(open(X+'tex.json'))}
def arr(b,t,k): return np.frombuffer(base64.b64decode(b),t).reshape(-1,k) if b else None
def glb(path,meshes,mats):
    """meshes: [(name,[(mat,p,n,uv,uv1,col,idx)])]"""
    bin=bytearray(); acc=[]; views=[]; ms=[]; nodes=[]
    def add(a,typ,ct,target,mm=False):
        while len(bin)%4: bin.append(0)
        views.append(dict(buffer=0,byteOffset=len(bin),byteLength=a.nbytes,target=target)); bin.extend(a.tobytes())
        d=dict(bufferView=len(views)-1,componentType=ct,count=len(a) if typ!='SCALAR' else a.size,type=typ)
        if mm: d['min']=[float(v) for v in a.min(0)]; d['max']=[float(v) for v in a.max(0)]
        acc.append(d); return len(acc)-1
    for name,prims in meshes:
        P=[]
        for m,p,n,u,u1,c,i,*x in prims:
            at=dict(POSITION=add(p.astype('<f4'),'VEC3',5126,34962,True),NORMAL=add(n.astype('<f4'),'VEC3',5126,34962),TEXCOORD_0=add(u.astype('<f4'),'VEC2',5126,34962))
            if u1 is not None: at['TEXCOORD_1']=add(u1.astype('<f4'),'VEC2',5126,34962)
            if x: at['TEXCOORD_2']=add(x[0].astype('<f4'),'VEC2',5126,34962)
            if c is not None: at['COLOR_0']=add(np.hstack([np.clip(c,0,1),np.ones((len(c),1))]).astype('<f4'),'VEC4',5126,34962)
            P.append(dict(attributes=at,indices=add(i.astype('<u4').reshape(-1),'SCALAR',5125,34963),material=m))
        ms.append(dict(name=name,primitives=P)); nodes.append(dict(name=name,mesh=len(ms)-1))
    while len(bin)%4: bin.append(0)
    j=dict(asset=dict(version='2.0',generator='Block Strike'),scene=0,scenes=[dict(nodes=list(range(len(nodes))))],nodes=nodes,meshes=ms,materials=[dict(name=m,pbrMetallicRoughness=dict()) for m in mats],accessors=acc,bufferViews=views,buffers=[dict(byteLength=len(bin))])
    s=json.dumps(j,separators=(',',':')).encode(); s+=b' '*(-len(s)%4)
    open(path,'wb').write(struct.pack('<III',0x46546C67,2,28+len(s)+len(bin))+struct.pack('<II',len(s),0x4E4F534A)+s+struct.pack('<II',len(bin),0x004E4942)+bytes(bin))
def ok(p,i): # degenerate triangles out
    a,b,c=p[i[:,0]],p[i[:,1]],p[i[:,2]]; return i[np.linalg.norm(np.cross(b-a,c-a),axis=1)>1e-10]
MAT={}; USED=set()
def fetch(pid):
    r={}
    for k,kk in (('diff','diff'),('nor','nor_gl'),('arm','arm')):
        f=f'{pid}_{k}.jpg'
        if not os.path.exists(O+'Textures/'+f):
            for kk2 in ([kk] if k!='diff' else ['diff','col','diffuse']):
                q=subprocess.run(['curl','-sfL','--max-time','90','-o',O+'Textures/'+f,f'https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/{pid}/{pid}_{kk2}_2k.jpg'])
                if q.returncode==0: break
            else:
                loc=f'/home/claude/game/tex/{f}'
                if os.path.exists(loc): shutil.copy(loc,O+'Textures/'+f); print('local',f)
                else: print('MISSING',f); continue
        r[k]=f[:-4]
    return r
def use(t):
    if t is None: return None
    f=TX[t]['f']; USED.add(f); return f.split('.')[0]
def mat(name,m):
    d=dict(color=m['color'],rough=m['rough'],metal=m['metal'],vc=m['vc'],em=m['em'],ns=m['ns'],clear=m['clear'],two=m['side']==2,mode='masked' if m['alphaTest'] else 'translucent' if m['transparent'] else 'opaque',win=m['win'],opacity=m['opacity'])
    src=TX[m['map']]['src'] if m['map'] is not None else ''
    if src.endswith('_diff.jpg'):
        r=fetch(src[:-9]); d.update(map=r.get('diff'),nor=r.get('nor'),arm=r.get('arm'))
    else:
        d.update(map=use(m['map']),nor=use(m['nor']),emap=use(m['emap']))
        if m['rgh'] is not None and m['rgh']==m['mtl']: d['arm']=use(m['rgh'])
        elif m['rgh'] is not None: d['rgh']=use(m['rgh'])
    MAT[name]=d
# ---- harbor
H=json.load(open(X+'harbor.json')); names=[]; seen={}
for k,m in enumerate(H['mats']):
    src=TX[m['map']]['src'] if m['map'] is not None else ''; b=(m['name'] or (src.rsplit('_diff',1)[0] if '_diff' in src else src.split('.')[0]) or ('glass' if m['win'] else 'lamp' if m['em'] and max(m['em'])>1 else 'plain')).replace(' ','_').replace('.','_').replace('-','_')
    seen[b]=seen.get(b,0)+1; names.append(f'M_{b}_{seen[b]}'); mat(names[-1],m)
CH=12.0; by={}
for q in H['meshes']:
    p=arr(q['p'],'<f4',3); i=arr(q['i'],'<u4',3).copy()
    if q['det']: i=i[:,::-1]
    i=ok(p,i)
    if not len(i): continue
    ctr=p[i].mean(1); key=np.floor(ctr[:,[0,2]]/CH).astype(int)
    n,u,u1,c=arr(q['q'],'<f4',3),arr(q['u'],'<f4',2),None,arr(q['c'],'<f4',3)
    for K in np.unique(key,axis=0):
        I=i[(key==K).all(1)]; v,inv=np.unique(I,return_inverse=True)
        by.setdefault((q['k'],*K),[]).append((p[v],n[v],u[v],c[v] if c is not None else np.ones((len(v),3),'f4'),inv.reshape(-1,3)))
ms=[]; tris=0
for (k,x,z),L in sorted(by.items()):
    o=0; I=[]
    for a in L: I.append(a[4]+o); o+=len(a[0])
    I=np.vstack(I); tris+=len(I); ms.append((f'H_{names[k][2:]}_{x+50}_{z+50}',[(k,*(np.vstack([a[e] for a in L]) for e in (0,1,2)),None,np.vstack([a[3] for a in L]),I)]))
PT=5
for q in range(PT): glb(O+f'Meshes/Harbor_{q}.glb',ms[q::PT],names)
print('harbor pieces',len(ms),'tris',tris,'mats',len(names))
bnd=np.vstack([np.vstack([a[0] for a in L]) for L in by.values()]); print('bounds',bnd.min(0),bnd.max(0))
# ---- first and third person AK: one mesh per moving part
GT={t['id']:t for t in json.load(open(X+'gtex.json'))}; GUSED=set()
from PIL import Image
def gmat(name,m,k):
    global TX,USED
    a,b=TX,USED; TX,USED=GT,GUSED; mat(name,m); TX,USED=a,b
    arms=m['part']=='arms'; MAT[name]['skin' if arms else 'gun']=1
    if not arms: MAT[name]['mask']=k+'_mask'
GM=[]; GMESH=[]; bnds={}
def addgun(J,k,pre,rename):
    P={}
    for q in J['meshes']:
        m=J['mats'][q['k']]; key=json.dumps(m,sort_keys=True)+k
        if key not in seen2: n=f'G_{k}_{len(GM)}' if m['part']!='arms' else f'A_{len(GM)}'; seen2[key]=n; GM.append(n); gmat(n,m,k)
        p=arr(q['p'],'<f4',3); i=arr(q['i'],'<u4',3).copy()
        if q['det']: i=i[:,::-1]
        i=ok(p,i); pt=rename(q['part'])
        if not len(i): continue
        u1=arr(q['u1'],'<f4',2)
        P.setdefault(pt,[]).append((GM.index(seen2[key]),p,arr(q['q'],'<f4',3),arr(q['u'],'<f4',2),u1 if u1 is not None or m['part']=='arms' else np.zeros((len(p),2),'f4'),None,i))
    for pt,L in P.items(): GMESH.append((f'{pre}_{k}_{pt}' if pt else f'{pre}_{k}',L)); a=np.vstack([x[1] for x in L]); bnds[GMESH[-1][0]]=(a.min(0).round(3).tolist(),a.max(0).round(3).tolist())
seen2={}
for k in ('ak','m4','awp','deagle','karambit','m9'):
    for side in ('T','CT'): addgun(json.load(open(X+f'vm_{k}_{side}.json')),k,'FP',lambda p: 'arms'+side if p=='arms' else 'slide' if p=='bolt' else p)
    addgun(json.load(open(X+f'tp_{k}.json')),k,'TP',lambda p:'')
    w=f'/home/claude/game/guns/{k}.webp'; w=w if os.path.exists(w) else f'/home/claude/game/guns/k_{k}.webp'; Image.open(w).convert('RGB').save(O+f'Textures/{k}_mask.png')
glb(O+'Meshes/Guns.glb',GMESH,GM); print('guns',len(GMESH),'mats',len(GM)); [print(' ',a,b) for a,b in bnds.items() if 'TP' in a or 'ak' in a]
for f in GUSED: shutil.copy(X+'gtex/'+f,O+'Textures/'+f)
# ---- soldiers
for t in ('CT','T'):
    shutil.copy(X+t+'.glb',O+f'Meshes/Soldier_{t}.glb')
    for m in json.load(open(X+t+'_mats.json')): mat(f'S_{t}_{m["name"]}',m)
for f in USED: shutil.copy(X+'tex/'+f,O+'Textures/'+f)
# ---- collision boxes (metres, y up), lamps, spawns
D=json.load(open(X+'data.json')); W,HH=D['W'],D['H']; HM=np.array(D['HM']).reshape(HH,W); B=[]; done=np.zeros((HH,W),bool)
for z in range(HH):
    for x in range(W):
        L=D['PB'][z*W+x]
        if L: done[z,x]=True; B+= [[b[0],0,b[1],b[2],b[4],b[3]] for b in L]
for z in range(HH):
    for x in range(W):
        if done[z,x] or HM[z,x]<=0: continue
        h=HM[z,x]; tall=h>3; same=lambda a,b: not done[b,a] and ((HM[b,a]>3) if tall else abs(HM[b,a]-h)<1e-3)
        x1=x
        while x1+1<W and same(x1+1,z): x1+=1
        z1=z
        while z1+1<HH and all(same(a,z1+1) for a in range(x,x1+1)): z1+=1
        done[z:z1+1,x:x1+1]=True; B.append([x*2,0,z*2,(x1+1)*2,12 if tall else float(h),(z1+1)*2])
def zone(ch): return [[x*2+1,z*2+1] for z in range(HH) for x in range(W) if D['GR'][z][x]==ch]
mid=(W,HH)
sp={}
for t,ch in (('T','T'),('CT','U')):
    sp[t]=[[x,z] for x,z in zone(ch) if not any(b[0]-.6<x<b[3]+.6 and b[2]-.6<z<b[5]+.6 for b in B)]
for n,c in (('d_white',(255,255,255)),('d_flat',(128,128,255)),('d_arm',(255,255,255))): Image.new('RGB',(8,8),c).save(O+f'Textures/{n}.png')
Image.open('/home/claude/game/fx/hole.webp').convert('RGBA').crop((0,0,256,256)).save(O+'Textures/hole.png')
json.dump(dict(materials=MAT,boxes=B,lamps=D['lamps'],spawns=sp,size=[W*2,HH*2],fov=60),open(O+'manifest.json','w'))
print('boxes',len(B),'lamps',len(D['lamps']),'spawns',{k:len(v) for k,v in sp.items()},'materials',len(MAT)); print([ (k,v.get('map'),v['mode']) for k,v in MAT.items()][:80])
