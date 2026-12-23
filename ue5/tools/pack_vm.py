"""First-person arms and weapons for Unreal: FP_<k>_<part> and TP_<k> meshes, VM_T / VM_CT arms, and Content/Data/VM/<k>.bin with every move."""
import json,base64,numpy as np,os,struct,shutil,re
from PIL import Image
src=open('pack2.py').read().replace("n=f'M_","n=f'V_"); exec(src[:src.index('# ------------------------------------------------ props')].replace("O='Import2/'","O='Import3/'"))
V='export/vm/'; TX={t['id']:t for f in('tex.json','tex_alt.json') if os.path.exists(V+f) for t in json.load(open(V+f))}; OUT='BlockStrikeUE/Content/Data/VM/'; shutil.rmtree(OUT,ignore_errors=True); os.makedirs(OUT); shutil.rmtree('Import3',ignore_errors=True); [os.makedirs(O+d) for d in ('Textures','Meshes')]
G='/home/claude/blockstrike/guns/'; ITEMS='ak g3 m4 g36 awp r700 deagle karambit m9 butterfly flip stiletto bowie he flash nade'.split()
P4=np.array([[1,0,0,0],[0,0,1,0],[0,1,0,0],[0,0,0,1]],'f8')
def f32(b,*s): return np.frombuffer(base64.b64decode(b),'<f4').reshape(s)
def q_of(R):
    m=R; t=m[0,0]+m[1,1]+m[2,2]
    if t>0: s=np.sqrt(t+1)*2; return np.array([(m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,.25*s])
    i=int(np.argmax(np.diag(m))); j=(i+1)%3; k=(i+2)%3; s=np.sqrt(max(1+m[i,i]-m[j,j]-m[k,k],1e-12))*2; q=np.zeros(4); q[3]=(m[k,j]-m[j,k])/s; q[i]=.25*s; q[j]=(m[j,i]+m[i,j])/s; q[k]=(m[k,i]+m[i,k])/s; return q
def trs(M): s=np.linalg.norm(M[:3,:3],axis=0); s=np.where(s<1e-9,1e-9,s); return M[:3,3],q_of(M[:3,:3]/s),s
SIGS={}
def gm(m,k,arms=False,fin=False):
    global SIG
    SIG=SIGS.setdefault(k+('!' if fin else ''),{}); n=mat({**m,'name':k+('_arms' if arms else '_fin' if fin else '')},TX,V+'tex/',k); d=MAT[n]; d['skin' if arms else 'gun']=1
    if not arms:
        w=G+k+'.webp' if os.path.exists(G+k+'.webp') else G+'k_'+k+'.webp'
        if os.path.exists(w): d['mask']=k+'_mask'; Image.open(w).convert('RGB').save(O+f'Textures/{k}_mask.png')
    return n
def prim(r,k):
    p=arr(r['p'],'<f4',3); i=arr(r['i'],'<u4',3).copy(); 
    if r['det']: i=i[:,::-1]
    i=ok(p,i); u1=arr(r['u1'],'<f4',2); u2=arr(r['u2'],'<f4',2) if r.get('fin') else None
    return (gm(r['m'],k,False,bool(r.get('fin'))),p,arr(r['q'],'<f4',3),arr(r['u'],'<f4',2),u1 if u1 is not None else np.zeros((len(p),2),'f4'),None,i,u2 if u2 is not None else np.zeros((len(p),2),'f4'))
MS=[]; IX={}
for k in ITEMS:
    J=json.load(open(V+k+'.json')); nr=len(J['rigid']); C={}
    for c in J['clips']: C[c['name']]=(c['n'],f32(c['rigid'],c['n'],nr,16).reshape(c['n'],nr,4,4).transpose(0,1,3,2).astype('f8'),np.frombuffer(base64.b64decode(c['vis']),'u1').reshape(c['n'],nr),f32(c['bones'],c['n'],c['nb'],10))
    I0=C['idle'][1][0]; D={n:np.einsum('fnij,njk->fnik',c[1],np.linalg.inv(I0+0)) if True else 0 for n,c in C.items()}
    # meshes that always move together are one part
    sig=[np.concatenate([np.concatenate([D[n][:,m].reshape(-1),C[n][2][:,m]*3.]) for n in C]) for m in range(nr)]; groups=[]
    for m in range(nr):
        if not any(C[n][2][:,m].any() for n in C) or not len(prim(J['rigid'][m],k)[6]): continue
        for g in groups:
            if np.abs(sig[g[0]]-sig[m]).max()<2e-3: g.append(m); break
        else: groups.append([m])
    names=[]
    for gi,g in enumerate(groups): names.append(f'FP_{k}_{gi}'); MS.append((names[-1],[prim(J['rigid'][m],k) for m in g]))
    b=bytearray(); idx={}
    for n,c in C.items():
        if k in('he','flash','nade') and n not in('idle','draw','throw','lob'): continue
        F=c[0]; B=c[3]; o=len(b); bones=np.zeros((F,B.shape[1],7),'f4'); bones[...,0]=B[...,0]*100; bones[...,1]=B[...,2]*100; bones[...,2]=B[...,1]*100; bones[...,3]=-B[...,3]; bones[...,4]=-B[...,5]; bones[...,5]=-B[...,4]; bones[...,6]=B[...,6]; sc=B[0,:,[7,9,8]].T.astype('f4')
        parts=np.zeros((F,len(groups),8),'f4')
        for gi,g in enumerate(groups):
            for f in range(F): M=P4@D[n][f,g[0]]@P4; t,q,s=trs(M); parts[f,gi]=[*(t*100),*q,1. if c[2][f,g[0]] else 0.]
        b+=sc.tobytes()+bones.tobytes()+parts.tobytes(); idx[n]=[o,F]
    open(OUT+k+'.bin','wb').write(bytes(b)); IX[k]=dict(parts=names,clips=idx); print(k,len(groups),'parts',{n:v[1] for n,v in idx.items()},len(b)//1000,'KB')
    T=json.load(open(V+f'tp_{k}.json')); MS.append((f'TP_{k}',[q for q in (prim(r,k) for r in T) if len(q[6])]))
FILES=[]
exec(src[src.index('def ship('):src.index("ship('Props',PMESH)")])
ship('Guns',MS)
# ---- the arms: rest pose is the bind pose
GB=[]
for side in ('T','CT'):
    A=json.load(open(V+f'arms_{side}.json')); nb=len(A['bones']); inv=np.array(A['inv'],'f8').reshape(nb,4,4).transpose(0,2,1); Gb=np.linalg.inv(inv); bn=bytearray(); acc=[]; views=[]
    def add(a,typ,ct,tgt=None,mm=False):
        while len(bn)%4: bn.append(0)
        v=dict(buffer=0,byteOffset=len(bn),byteLength=a.nbytes); 
        if tgt: v['target']=tgt
        views.append(v); bn.extend(a.tobytes()); d=dict(bufferView=len(views)-1,componentType=ct,count=len(a) if typ!='SCALAR' else a.size,type=typ)
        if mm: d['min']=[float(x) for x in a.min(0)]; d['max']=[float(x) for x in a.max(0)]
        acc.append(d); return len(acc)-1
    nodes=[]; prs=[]; mats=[]
    for i in range(nb):
        L=Gb[i] if A['parent'][i]<0 else np.linalg.inv(Gb[A['parent'][i]])@Gb[i]; t,q,s=trs(L); nodes.append(dict(name=A['bones'][i],translation=[float(v) for v in t],rotation=[float(v) for v in q/np.linalg.norm(q)],scale=[float(v) for v in s]))
    for i in range(nb):
        ch=[j for j in range(nb) if A['parent'][j]==i]
        if ch: nodes[i]['children']=ch
    for p in A['parts']:
        n=gm(p['m'],'arms',True); 
        if n not in mats: mats.append(n)
        P=arr(p['p'],'<f4',3); w=arr(p['w'],'<f4',4).copy(); w/=w.sum(1,keepdims=True)+1e-9; Nn=arr(p['q'],'<f4',3)
        g_=arr(p['gw'],'<f4',1)[:,0]>.5; GB.append((arr(p['gu'],'<f4',2)[g_,0],arr(p['gb'],'<f4',1)[g_,0]))
        prs.append(dict(attributes=dict(POSITION=add(P,'VEC3',5126,34962,True),NORMAL=add(Nn,'VEC3',5126,34962),TEXCOORD_0=add(arr(p['u'],'<f4',2),'VEC2',5126,34962),TEXCOORD_1=add(arr(p['gu'],'<f4',2),'VEC2',5126,34962),TEXCOORD_2=add(np.c_[arr(p['gw'],'<f4',1),np.zeros(len(P),'f4')].astype('<f4'),'VEC2',5126,34962),JOINTS_0=add(arr(p['j'],'<u2',4),'VEC4',5123,34962),WEIGHTS_0=add(w.astype('<f4'),'VEC4',5126,34962)),indices=add(ok(P,arr(p['i'],'<u4',3)).reshape(-1),'SCALAR',5125,34963),material=mats.index(n)))
    ib=add(inv.transpose(0,2,1).reshape(nb,16).astype('<f4'),'MAT4',5126); roots=[i for i in range(nb) if A['parent'][i]<0]
    nodes.append(dict(name='VM_'+side,mesh=0,skin=0)); j=dict(asset=dict(version='2.0',generator='Block Strike'),scene=0,scenes=[dict(nodes=roots+[nb])],nodes=nodes,meshes=[dict(name='VM_'+side,primitives=prs)],skins=[dict(joints=list(range(nb)),inverseBindMatrices=ib,skeleton=roots[0])],materials=[dict(name=m,pbrMetallicRoughness=dict()) for m in mats],accessors=acc,bufferViews=views)
    while len(bn)%4: bn.append(0)
    j['buffers']=[dict(byteLength=len(bn))]; s=json.dumps(j,separators=(',',':')).encode(); s+=b' '*(-len(s)%4); open(O+f'Meshes/VM_{side}.glb','wb').write(struct.pack('<III',0x46546C67,2,28+len(s)+len(bn))+struct.pack('<II',len(s),0x4E4F534A)+s+struct.pack('<II',len(bn),0x004E4942)+bytes(bn)); print(side,nb,'bones roots',[A['bones'][r] for r in roots],mats)
    IX['bones']=A['bones']; IX['parent']=A['parent']
json.dump(IX,open(OUT+'index.json','w')); json.dump(dict(materials=MAT,files=FILES,arms=['VM_T.glb','VM_CT.glb']),open(O+'vm.json','w')); print(FILES,len(MAT),'materials'); print([(m,d.get('map'),d.get('mask'),d['mode'],[round(c,2) for c in d['color']],d['metal']) for m,d in MAT.items()][:12])

if GB: json.dump([float(min(a.min() for a,_ in GB)),float(min(b.min() for _,b in GB)),float(max(a.max() for a,_ in GB)),float(max(b.max() for _,b in GB))],open('export/skins/glovebox.json','w'))
