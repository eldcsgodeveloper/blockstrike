"""Turns export/maps/* into Unreal's Import folder: map shells (walls, floors, decals), one mesh per prop with full-detail scans, textures once each, and one data file per map."""
import json,base64,numpy as np,struct,os,shutil,subprocess,hashlib,sys,re
from PIL import Image
X='export/maps/'; O='Import2/'; D=O+'Data/Maps/'
for d in ('Textures','Meshes','Data/Maps'): os.makedirs(O+d,exist_ok=True)
IDS='dunes office tube harbor_night alpine_snow villa foundry hanok castle tramline_rain souk storm killhouse duel killhouse_1 killhouse_2 killhouse_3 killhouse_4 killhouse_5 killhouse_6 killhouse_7 killhouse_8'.split()
IDS=[i for i in IDS if os.path.exists(X+i+'.data.json')]
def arr(b,t,k): return np.frombuffer(base64.b64decode(b),t).reshape(-1,k) if b else None
exec(open('pack.py').read().split('def glb(')[1].join(['def glb(','']).split('MAT={}; USED=set()')[0])
MAT={}; HASH={}; TEXH={}; SIG={}
def put(path):   # same picture, same name
    h=hashlib.md5(open(path,'rb').read()).hexdigest()
    if h not in TEXH: n='x_'+h[:10]; shutil.copy(path,O+'Textures/'+n+os.path.splitext(path)[1]); TEXH[h]=n
    return TEXH[h]
def fetch(pid):
    r={}
    for k,kk in (('diff',['diff','col','diffuse']),('nor',['nor_gl']),('arm',['arm'])):
        f=f'{pid}_{k}.jpg'; p=O+'Textures/'+f; old='BlockStrikeUE/Import/Textures/'+f
        if not os.path.exists(p):
            if os.path.exists(old): shutil.copy(old,p)
            elif not any(subprocess.run(['curl','-sfL','--max-time','90','-o',p,f'https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/{pid}/{pid}_{q}_2k.jpg']).returncode==0 for q in kk):
                loc=f'/home/claude/blockstrike/tex/{f}'
                if os.path.exists(loc): shutil.copy(loc,p); print('local',f)
                else: print('MISSING',f); continue
        r[k]=f[:-4]
    return r
def mat(m,TX,td,hint=''):
    d=dict(color=[round(c,4) for c in m['color']],rough=m['rough'],metal=m['metal'],vc=m['vc'],em=m['em'],ns=m['ns'],clear=m['clear'],two=m['side']==2,mode='masked' if m['alphaTest'] else 'translucent' if m['transparent'] else 'opaque',win=m['win'] or m.get('room',False),room=m.get('room',False),opacity=m['opacity'])
    use=lambda t: put(td+TX[t]['f']) if t is not None else None
    src=TX[m['map']]['src'] if m['map'] is not None else ''
    if src.endswith('_diff.jpg'): r=fetch(src[:-9]); d.update(map=r.get('diff'),nor=r.get('nor'),arm=r.get('arm'),surf=1)
    else:
        d.update(map=use(m['map']),nor=use(m['nor']),emap=use(m['emap']))
        if m['rgh'] is not None and m['rgh']==m['mtl']: d['arm']=use(m['rgh'])
        elif m['rgh'] is not None: d['rgh']=use(m['rgh'])
    if src=='decals.webp': d['decal']=1
    s=json.dumps(d,sort_keys=True)
    if s in SIG: return SIG[s]
    b=re.sub('[^A-Za-z0-9]','_',m['name'] or (src.rsplit('_diff',1)[0] if '_diff' in src else src.split('.')[0]) or hint or ('glass' if d['win'] else 'lamp' if m['em'] and max(m['em'])>1 else 'plain')); HASH[b]=HASH.get(b,0)+1; n=f'M_{b}_{HASH[b]}'; SIG[s]=n; MAT[n]=d; return n
# ------------------------------------------------ props
R=json.load(open(X+'props.json')); PT={t['id']:t for t in json.load(open(X+'props.tex.json'))}
HDN={n:d for d in os.listdir('hd/raw') for n in [d.lower()]}
def loadhd(n):
    d='hd/raw/'+HDN[n]; j=json.load(open(f'{d}/{HDN[n]}.gltf')); B=[open(f"{d}/{b['uri']}",'rb').read() for b in j['buffers']]
    T={5126:'<f4',5125:'<u4',5123:'<u2',5121:'<u1'}; K=dict(SCALAR=1,VEC2=2,VEC3=3,VEC4=4)
    def acc(i):
        a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; k=K[a['type']]; t=np.dtype(T[a['componentType']]); o=v.get('byteOffset',0)+a.get('byteOffset',0); st=v.get('byteStride',0) or t.itemsize*k
        return np.ndarray((a['count'],k),t,B[v['buffer']],o,(st,t.itemsize)).copy()
    def q2m(q): x,y,z,w=q; return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
    out=[]
    def walk(i,M,top):
        nd=j['nodes'][i]; L=np.eye(4)
        if 'matrix' in nd: L=np.array(nd['matrix']).reshape(4,4).T
        else: L[:3,:3]=q2m(nd.get('rotation',[0,0,0,1]))*np.array(nd.get('scale',[1,1,1])); L[:3,3]=nd.get('translation',[0,0,0])
        M=M@L; top=top or nd.get('name','')
        if 'mesh' in nd:
            for p in j['meshes'][nd['mesh']]['primitives']:
                P=acc(p['attributes']['POSITION']).astype('f8')@M[:3,:3].T+M[:3,3]; N=acc(p['attributes']['NORMAL']).astype('f8')@np.linalg.inv(M[:3,:3]); N/=np.linalg.norm(N,axis=1,keepdims=True)+1e-9; I=acc(p['indices']).astype('u4').reshape(-1,3)
                if np.linalg.det(M[:3,:3])<0: I=I[:,::-1]
                out.append((top,p.get('material',0),P.astype('f4'),N.astype('f4'),acc(p['attributes']['TEXCOORD_0']).astype('f4'),I))
        for c in nd.get('children',[]): walk(c,M,top)
    for r in j['scenes'][j.get('scene',0)]['nodes']: walk(r,np.eye(4),'')
    return j,d,out
HDC={}
def hdmat(n,j,d,mi,like):
    m=j['materials'][mi]; pb=m.get('pbrMetallicRoughness',{}); img=lambda t: d+'/'+j['images'][j['textures'][t['index']]['source']]['uri'] if t else None
    s=dict(like); e={k:img(v) for k,v in (('map',pb.get('baseColorTexture')),('nor',m.get('normalTexture')),('arm',pb.get('metallicRoughnessTexture')))}
    q=dict(color=[round(c,4) for c in s['color']],rough=s['rough'],metal=s['metal'],vc=False,em=s['em'],ns=1,clear=s['clear'],two=True,mode='masked' if s['alphaTest'] else 'translucent' if s['transparent'] else 'opaque',win=False,room=False,opacity=s['opacity'],prop=1)
    for k,p in e.items():
        if not p: q[k]=None; continue
        if k=='map' and q['mode']=='masked':   # the cut-out lives in the colour picture's alpha, or in a picture of its own
            im=Image.open(p)
            if im.mode!='RGBA':
                al=[f for r,_,fs in os.walk(d) for f in [r+'/'+x for x in fs] if 'alpha' in f or 'opacity' in f]; im=im.convert('RGB')
                if al: im.putalpha(Image.open(al[0]).convert('L').resize(im.size)); 
                else: q['mode']='translucent' if 'glass' in m['name'] else 'opaque'; im=im.convert('RGB')
            t=f'/tmp/{n}_{mi}.png'; im.save(t); p=t
        q[k]=put(p)
    b=re.sub('[^A-Za-z0-9]','_',m['name']); sg=json.dumps(q,sort_keys=True)
    if sg in SIG: return SIG[sg]
    HASH[b]=HASH.get(b,0)+1; nm=f'M_{b}_{HASH[b]}'; SIG[sg]=nm; MAT[nm]=q; return nm
pm=[mat(m,PT,X+'tex_props/',m['prop']) for m in R['mats']]
for a in pm: MAT[a]['vc']=False; MAT[a]['prop']=1
PMESH=[]; PINFO={}; hdn=0
for n,k,S in R['P']:
    ref=np.vstack([arr(s['p'],'<f4',3) for s in S]); size=np.ptp(ref,0); L=None; like=R['mats'][S[0]['k']]
    if n in HDN:
        if n not in HDC: HDC[n]=loadhd(n)
        j,d,G=HDC[n]; san=lambda s: re.sub(r'[\s]','_',s).replace('.','')
        g=G if k=='all' else [q for q in G if ('rust' in q[0])==(k=='b')] if n=='metal_trash_can' else [q for q in G if san(q[0])==k or san(q[0]).strip('_')==k.strip('_')]
        def fit(g):
            if not g: return False
            z=np.ptp(np.vstack([q[2] for q in g]),0); return np.all(np.abs(z-size)<.04*size.max()+.01)
        if not fit(g):
            for t in dict.fromkeys(q[0] for q in G):
                if fit([q for q in G if q[0]==t]): g=[q for q in G if q[0]==t]; break
            else: print('keeps the browser version:',n,k,size.round(2),g and np.ptp(np.vstack([q[2] for q in g]),0).round(2)); g=None
        if g:
            P=np.vstack([q[2] for q in g]); lo,hi=P.min(0),P.max(0); c=np.array([(lo[0]+hi[0])/2,lo[1],(lo[2]+hi[2])/2],'f4'); L=[]
            names={R['mats'][s['k']]['name']:R['mats'][s['k']] for s in S}
            for _,mi,p,nn,u,i in g: L.append((hdmat(n,j,d,mi,names.get(j['materials'][mi]['name'],like)),p-c,nn,u,None,None,ok(p,i)))
            hdn+=1
    if L is None: L=[(pm[s['k']],arr(s['p'],'<f4',3),arr(s['q'],'<f4',3),(lambda u:u if not s['flip'] else np.c_[u[:,0],1-u[:,1]])(arr(s['u'],'<f4',2)),None,None,ok(arr(s['p'],'<f4',3),np.arange(len(arr(s['p'],'<f4',3)),dtype='u4').reshape(-1,3))) for s in S]
    nm='P_'+re.sub('[^A-Za-z0-9]','_',n+('' if k=='all' else '__'+k)); PMESH.append((nm,L)); a=np.vstack([q[1] for q in L]); PINFO[(n,k)]=dict(m=nm,size=[round(float(v),3) for v in np.ptp(a,0)],small=bool(np.ptp(a,0).max()<.45),soft=bool(re.search('grass|weed|shrub|plant',n)))
print('props',len(PMESH),'full detail',hdn,'tris',sum(len(q[6]) for _,L in PMESH for q in L))
# ------------------------------------------------ writing glbs in chunks a bridge can carry
FILES=[]
def ship(pre,ms):
    k=0; cur=[]; sz=0
    def flush():
        nonlocal k,cur,sz
        if not cur: return
        N=sorted({q[0] for _,L in cur for q in L}); ix={n:i for i,n in enumerate(N)}; f=f'{pre}_{k}.glb'; glb(O+'Meshes/'+f,[(a,[(ix[q[0]],*q[1:]) for q in L]) for a,L in cur],N); FILES.append(f); k+=1; cur=[]; sz=0
    for a,L in ms:
        s=sum(q[1].nbytes*2.7+q[6].nbytes for q in L)
        if sz+s>20e6: flush()
        cur.append((a,L)); sz+=s
    flush()
ship('Props',PMESH)
# ------------------------------------------------ maps
def quat(M):
    m=M; t=np.trace(m)
    if t>0: s=np.sqrt(t+1)*2; q=[(m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,.25*s]
    else:
        i=int(np.argmax(np.diag(m))); j=(i+1)%3; k=(i+2)%3; s=np.sqrt(max(1+m[i,i]-m[j,j]-m[k,k],1e-12))*2; q=[0,0,0,(m[k,j]-m[j,k])/s]; q[i]=.25*s; q[j]=(m[j,i]+m[i,j])/s; q[k]=(m[k,i]+m[i,k])/s
    return [round(float(v),5) for v in q]
SW=np.array([[1,0,0],[0,0,1],[0,1,0]],'f8'); CH=32.; SUM={}
for id in IDS:
    TX={t['id']:t for t in json.load(open(X+id+'.tex.json'))}; f=open(X+id+'.jsonl'); mats=json.loads(f.readline()); td=X+'tex_'+id+'/'; names=[mat(m,TX,td) for m in mats]; by={}
    for line in f:
        q=json.loads(line); p=arr(q['p'],'<f4',3); i=arr(q['i'],'<u4',3).copy()
        if q['det']: i=i[:,::-1]
        i=ok(p,i)
        if not len(i): continue
        key=np.floor(p[i].mean(1)[:,[0,2]]/CH).astype(int); n,u,c=arr(q['q'],'<f4',3),arr(q['u'],'<f4',2),arr(q['c'],'<f4',3)
        for K in np.unique(key,axis=0):
            I=i[(key==K).all(1)]; v,inv=np.unique(I,return_inverse=True); by.setdefault((q['k'],*map(int,K)),[]).append((p[v],n[v],u[v],c[v] if c is not None else np.ones((len(v),3),'f4'),inv.reshape(-1,3).astype('u4')))
    ms=[]; shell=[]
    for (k,x,z),L in sorted(by.items()):
        o=0; I=[]
        for a in L: I.append(a[4]+o); o+=len(a[0])
        nm=f'W_{id}_{k}_{x+20}_{z+20}'; ms.append((nm,[(names[k],*(np.vstack([a[e] for a in L]) for e in (0,1,2)),None,np.vstack([a[3] for a in L]),np.vstack(I))])); d=MAT[names[k]]
        shell.append([nm,1 if d['mode']=='translucent' or d.get('decal') else 0])
    ship('W_'+id,ms)
    J=json.load(open(X+id+'.data.json')); W,HH=J['W'],J['H']; HM=np.array(J['HM']).reshape(HH,W); B=[]; done=np.zeros((HH,W),bool); PR={}
    for n,k,m,t,ns in J['models']:
        M=np.array(m).reshape(4,4).T; R3=SW@M[:3,:3]@SW; T3=SW@M[:3,3]*100; s=np.linalg.norm(R3,axis=0); 
        if np.linalg.det(R3)<0: s[0]*=-1
        inf=PINFO.get((n,k))
        if not inf: print(id,'no prop',n,k); continue
        e=PR.setdefault(inf['m'],dict(small=inf['small'],soft=inf['soft'],i=[])); e['i']+=[*[round(float(v),1) for v in T3],*quat(R3/s),*[round(float(v),4) for v in s],*[round(v,3) for v in t]]
    for z in range(HH):
        for x in range(W):
            L=J['PB'][z*W+x]
            if L: done[z,x]=True; B+=[[b[0],0,b[1],b[2],b[4],b[3]] for b in L]
    for z in range(HH):
        for x in range(W):
            if done[z,x] or HM[z,x]<=0: continue
            h=HM[z,x]; tall=h>3; same=lambda a,b: not done[b,a] and ((HM[b,a]>3) if tall else abs(HM[b,a]-h)<1e-3); x1=x
            while x1+1<W and same(x1+1,z): x1+=1
            z1=z
            while z1+1<HH and all(same(a,z1+1) for a in range(x,x1+1)): z1+=1
            done[z:z1+1,x:x1+1]=True; B.append([x*2,0,z*2,(x1+1)*2,12 if tall else float(h),(z1+1)*2])
    SUM[id]=dict(tris=sum(len(L[0][6]) for _,L in ms),pieces=len(ms),props=len(J['models']),boxes=len(B),lamps=len(J['lamps']))
    json.dump(dict(id=id,w=W,h=HH,grid=J['GR'],height=[round(float(v),2) for v in HM.reshape(-1)],shell=shell,props=PR,boxes=[round(float(v),2) for b in B for v in b],lamps=[round(v,2) for l in J['lamps'] for v in l],ceil=J['ceil'],sites=[dict(name=a,x=round(b*2,2),z=round(c*2,2)) for a,b,c in J['sites']],sun=J['sun'],doors=J['doors'],trees=len(J['trees']),light={k:v for k,v in J['light'].items() if k in('sunCol','sunInt','sky','gnd','hemi','exp','fog','outdoor','sat','air','smoke','pano','wet','fall')}),open(D+id+'.json','w'),separators=(',',':'))
    print(id,SUM[id],flush=True)
for f in os.listdir('sky'):
    if f.startswith('sky_') and f.endswith('.hdr'): shutil.copy('sky/'+f,O+'Textures/'+f)
for n,c in (('d_white',(255,255,255)),('d_flat',(128,128,255)),('d_arm',(255,255,255))): Image.new('RGB',(8,8),c).save(O+f'Textures/{n}.png')
json.dump(dict(materials=MAT,files=FILES),open(O+'maps.json','w'))
used={v for d in MAT.values() for v in (d.get(k) for k in('map','nor','arm','rgh','emap')) if v}
print('materials',len(MAT),'textures',len(used),'MB tex',sum(os.path.getsize(O+'Textures/'+f) for f in os.listdir(O+'Textures'))/1e6,'mesh',sum(os.path.getsize(O+'Meshes/'+f) for f in FILES)/1e6)
