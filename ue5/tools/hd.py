"""Better weapon models in place of the old ones, without touching a single recorded move: every old part tells where its replacement goes.
python3 hd.py <folder of new <name>.glb + .webp>  ->  ImportH (FP_* parts, TP_* whole, masks, vm.json, near.json). Names: ak g3 m4 g36 awp r700 deagle k_karambit ...; a weapon with no new file keeps the old model."""
import sys,json,base64,os,shutil,struct,numpy as np
from near import glb as rglb,fit
NEW=sys.argv[1]; S=open('pack_vm.py').read(); S=S.replace("O='Import3/'\"","O='ImportH/'\"").replace("rmtree('Import3'","rmtree('ImportH'").replace("OUT='BlockStrikeUE/Content/Data/VM/'","OUT='/tmp/vmtrash/'")
exec(S[:S.index('MS=[]; IX={}')]); G0='/home/claude/blockstrike/guns/'; KN='karambit m9 butterfly flip stiletto bowie'.split(); ORDER='ak g3 m4 g36 awp r700 deagle karambit m9 butterfly flip stiletto bowie'.split()
base_vm=json.load(open('Import5/vm.json')); IDX=json.load(open('BlockStrikeUE/Content/Data/VM/index.json'))
def full(f):
    """a workshop glb with everything: name -> points, normals, two picture layouts, triangles"""
    d=open(f,'rb').read(); n=struct.unpack('<I',d[12:16])[0]; j=json.loads(d[20:20+n]); b=d[28+n:]; T={5120:'i1',5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}; W={'SCALAR':1,'VEC2':2,'VEC3':3}; o={}
    def acc(i):
        a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; t=np.dtype(T[a['componentType']]); k=W[a['type']]; st=v.get('byteStride') or t.itemsize*k; return np.ndarray((a['count'],k),t,b,v.get('byteOffset',0)+a.get('byteOffset',0),(st,t.itemsize)).astype('f8')*(1/np.iinfo(t).max if a.get('normalized') else 1)
    for q in j['nodes']:
        if 'mesh' not in q: continue
        p=j['meshes'][q['mesh']]['primitives'][0]; a=p['attributes']; o[q['name']]=(acc(a['POSITION']),acc(a['NORMAL']),acc(a['TEXCOORD_0']),acc(a['TEXCOORD_1']),acc(p['indices']).astype('<u4').reshape(-1,3))
    return o
def filled(a,b): # the empty space between the pieces takes the colour of the nearest one, or the small copies of the picture used further away bleed
    import cv2; m=cv2.imread(a); bg=((m[...,0]<9)&(m[...,2]<9)&(m[...,1]>246)).astype('u1'); bg=cv2.morphologyEx(bg,cv2.MORPH_OPEN,np.ones((3,3),'u1')); bg=cv2.dilate(bg,np.ones((3,3),'u1')); _,lab=cv2.distanceTransformWithLabels(bg,cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL); ys,xs=np.where(bg==0); lut=np.zeros((lab.max()+1,3),'u1'); lut[lab[ys,xs]]=m[ys,xs]; o=np.where(bg[...,None]>0,lut[lab],m); cv2.imwrite(b,o)
A=lambda s,k: np.frombuffer(base64.b64decode(s),'<f4').reshape(-1,k).astype('f8')
OLD={k:json.load(open(V+k+'.json')) for k in ORDER}
def names_of(k):  # which workshop part each recorded part was, and how it was placed
    pre=G0+('k_' if k in KN else '')+k; N=rglb(pre+'.glb'); r={}
    for i,q in enumerate(OLD[k]['rigid']):
        p=A(q['p'],3)
        for n,v in N:
            if len(v)==len(p) and n not in [x[0] for x in r.values()]:
                a,e=fit(v,p)
                if e<1e-5 and np.abs(np.linalg.det(a[:3]))>1e-12: r[i]=(n,a,fit(v,A(q['u2'],2))[0] if q.get('u2') else None); break
    return r
PLACE={k:names_of(k) for k in ORDER}
# a sample of each kind of material, to lend to a weapon that didn't have it. finished parts and plain ones are different materials
LEND={}
for k in ORDER:
    for i,(n,_,_) in PLACE[k].items(): LEND.setdefault((n.split('__')[0],bool(OLD[k]['rigid'][i].get('fin'))),(k,OLD[k]['rigid'][i]['m']))
def grouping(k):
    J=OLD[k]; nr=len(J['rigid']); C={c['name']:(c['n'],f32(c['rigid'],c['n'],nr,16).reshape(c['n'],nr,4,4).transpose(0,1,3,2).astype('f8'),np.frombuffer(base64.b64decode(c['vis']),'u1').reshape(c['n'],nr)) for c in J['clips']}
    I0=np.linalg.inv(C['idle'][1][0]); D={n:np.einsum('fnij,njk->fnik',c[1],I0) for n,c in C.items()}; sig=[np.concatenate([np.concatenate([D[n][:,m].reshape(-1),C[n][2][:,m]*3.]) for n in C]) for m in range(nr)]; g=[]
    for m in range(nr):
        if not any(C[n][2][:,m].any() for n in C) or not len(prim(J['rigid'][m],k)[6]): continue
        for q in g:
            if np.abs(sig[q[0]]-sig[m]).max()<2e-3: q.append(m); break
        else: g.append([m])
    assert len(g)==len(IDX[k]['parts']),(k,len(g)); return g
MS=[]; TP=[]
b64=lambda a: base64.b64encode(np.ascontiguousarray(a,'<f4').tobytes()).decode()
for k in ORDER:
    f=NEW+'/'+('k_' if k in KN else '')+k; pre=G0+('k_' if k in KN else '')+k; new=full(f+'.glb') if os.path.exists(f+'.glb') else None; J=OLD[k]['rigid']; g=grouping(k); where={i:q for q,L in enumerate(g) for i in L}; P=PLACE[k]; by={n:i for i,(n,_,_) in P.items()}
    if os.path.exists(f+'.webp'): filled(f+'.webp',f'/tmp/{k}_m.png')
    out=[[] for _ in g]; tpo=[]
    # where the whole weapon sits in a soldier's hand
    T=json.load(open(V+f'tp_{k}.json')); fr=[None,None]; own=[{},{}]
    for w,(GG,D) in enumerate(((rglb(pre+'.glb'),J),(rglb(pre+'_far.glb'),T))):
        best=None
        for d in D:
            p=A(d['p'],3)
            for n,v in GG:
                if len(v)==len(p) and len(p)>20:
                    a,e=fit(v,p)
                    if e<1e-5:
                        Q=np.eye(4); Q[:3,:3]=a[:3].T; Q[:3,3]=a[3]; own[w][n]=Q
                        if best is None or len(p)>best[0]: best=(len(p),Q)
        fr[w]=best[1]
    use=new if new is not None else full(pre+'.glb'); miss=[]
    if k in ('awp','r700'): # the scope tube is a solid piece: its painted end faces lay in front of the glass. Off with them
        g_=np.concatenate([x[0] for n_,x in use.items() if n_.startswith('glass')]); mid_=(g_[:,2].min()+g_[:,2].max())/2
        for n_,x in list(use.items()):
            if 'skin' not in n_: continue
            T_=x[0][x[4]]; gone=np.zeros(len(T_),bool)
            for h_ in (g_[g_[:,2]<mid_],g_[g_[:,2]>mid_]):
                c_=(h_[:,:2].min(0)+h_[:,:2].max(0))/2; R_=np.linalg.norm(h_[:,:2]-c_,axis=1).max(); gone|=(np.linalg.norm(T_[...,:2]-c_,axis=2)<R_*1.02).all(1)&(np.ptp(T_[...,2],axis=1)<.02)&(np.abs(T_[:,0,2]-h_[:,2].mean())<3)
            print('   end faces gone',n_,gone.sum()); use[n_]=(*x[:4],x[4][~gone])
            for i_,h_ in enumerate((g_[g_[:,2]<mid_],g_[g_[:,2]>mid_])): # and the glass out to the rim, or there is a gap to look through
                if not gone.any(): break
                e_=np.concatenate([T_[gone][...,2].ravel()]); e_=e_[np.abs(e_-h_[:,2].mean())<3]; rim_=np.median(e_); r_=np.linalg.norm(h_[:,:2]-(h_[:,:2].min(0)+h_[:,:2].max(0))/2,axis=1); at_=np.median(h_[r_>r_.max()*.98,2]); lo_,hi_=h_[:,2].min(),h_[:,2].max()
                for m_ in use:
                    if m_.startswith('glass'): y=use[m_]; v_=y[0].copy(); w_=(v_[:,2]>=lo_-1e-3)&(v_[:,2]<=hi_+1e-3); v_[w_,2]+=(rim_-at_)*.96; use[m_]=(v_,*y[1:])
                print('   glass moved %.2f'%(rim_-at_))
    for n,(p,q,u,u1,ix) in use.items():
        mt,fl=n.split('__'); i=by.get(n)
        if i is None: # a part the old one didn't have: goes along with one that has the same flags
            c=[j for j,(m,_,_) in P.items() if m.split('__')[1]==fl and j in where] or [j for j,(m,_,_) in P.items() if m.split('__')[1].replace('skin','').strip()==fl.replace('skin','').strip().replace('x','') and j in where] or [j for j in P if j in where]; i=max(c,key=lambda j:J[j]['n']); fin='skin' in fl; mat_=next((J[j]['m'] for j,(m,_,_) in P.items() if m.split('__')[0]==mt and bool(J[j].get('fin'))==fin),None); miss.append((n,P[i][0],'lent '+LEND.get((mt,fin),LEND.get((mt,not fin),('?',)))[0] if mat_ is None else 'own')); mat_=mat_ or LEND.get((mt,fin),LEND.get((mt,not fin)))[1]
        else: mat_=J[i]['m']; fin=bool(J[i].get('fin'))
        if i not in where: continue
        a=P[i][1]; M=np.eye(4); M[:3,:3]=a[:3].T; M[:3,3]=a[3]; det=np.linalg.det(M[:3,:3])<0; Ni=np.linalg.inv(M[:3,:3]).T
        pp=p@M[:3,:3].T+M[:3,3]; qq=q@Ni.T; qq/=np.linalg.norm(qq,axis=1,keepdims=True)+1e-12; uu=np.c_[u[:,0],1-u[:,1]] if mt not in ('edge','hole','rubber') else u; ba=P[i][2] if fin and P[i][2] is not None else next((x[2] for x in P.values() if x[2] is not None),None); u2=np.c_[p,np.ones(len(p))]@ba if fin else None
        def rec(pp,qq,det): 
            r=dict(m=mat_,p=b64(pp),q=b64(qq),u=b64(uu),u1=b64(u1),i=base64.b64encode(ix.tobytes()).decode(),det=det,fin=1 if fin else 0)
            if fin: r['u2']=b64(u2)
            return prim(r,k)
        # the workshop files wind their triangles the same way as the old recordings; J tells whether they were mirrored
        r=rec(pp,qq,det); out[where[i]].append(r)
        C=own[1].get(n,own[1].get(P[i][0],fr[1]))@np.linalg.inv(M) if k=='butterfly' and (n in own[1] or P[i][0] in own[1]) else fr[1]@np.linalg.inv(fr[0]); W_=C@M; Nw=np.linalg.inv(W_[:3,:3]).T; q3=q@Nw.T; q3/=np.linalg.norm(q3,axis=1,keepdims=True)+1e-12; tpo.append(rec(p@W_[:3,:3].T+W_[:3,3],q3,np.linalg.det(W_[:3,:3])<0))
    for j in where: # a loaded round and the like, drawn by the game and not in the workshop
        if j not in P: out[where[j]].append(prim(J[j],k))
    for name,L in zip(IDX[k]['parts'],out): MS.append((name,L)); assert L,(name,'is empty')
    TP.append((f'TP_{k}',tpo)); 
    if os.path.exists(f'/tmp/{k}_m.png') and new is not None: shutil.copy(f'/tmp/{k}_m.png',O+f'Textures/{k}_mask.png')
    print(k,'NEW' if new is not None else 'old',sum(len(r[6]) for L in out for r in L),'tris',[len(L) for L in out],'extra parts',miss)
    # does every triangle face the way its normals say?
    for r in tpo[:2]+out[0][:2]: t=r[6][:4000]; fn=np.cross(r[1][t[:,1]]-r[1][t[:,0]],r[1][t[:,2]]-r[1][t[:,0]]); s=np.sign((fn*r[2][t[:,0]]).sum(1)).mean(); print('   facing %.2f'%s,end='')
    print()
FILES=[]; exec(src[src.index('def ship('):src.index("ship('Props',PMESH)")])
for k in sys.argv[2:]: # python3 hd.py <folder> m4: also a pair of files with that weapon alone, for the stage one:m4
    n0=len(IDX[k]['parts']); FILES=[]; ship('One',[q for q in MS if q[0] in IDX[k]['parts']]); assert FILES==['One_0.glb'],FILES; os.rename(O+'Meshes/One_0.glb',O+f'Meshes/Guns_{k}.glb'); FILES=[]; ship('One',[q for q in TP if q[0]==f'TP_{k}']); os.rename(O+'Meshes/One_0.glb',O+f'Meshes/Near_{k}.glb')
FILES=[]; ship('Guns',MS); a=FILES; FILES=[]; ship('Near',TP)
for n,d in MAT.items():
    if n in base_vm['materials'] and json.dumps(base_vm['materials'][n],sort_keys=True)!=json.dumps(d,sort_keys=True): print('changed',n)
print('added',[n for n in MAT if n not in base_vm['materials']]); base_vm['materials'].update(MAT); base_vm['files']=a; json.dump(base_vm,open(O+'vm.json','w')); json.dump(FILES,open(O+'near.json','w'))
have={f.split('.')[0] for d in ('Import3','Import5') for f in os.listdir(d+'/Textures')}; need={d[q] for d in MAT.values() for q in('map','nor','rgh','arm') if d.get(q)}; print('pictures missing',need-have); [os.remove(O+'Textures/'+f) for f in os.listdir(O+'Textures') if not f.endswith('_mask.png')]
[os.remove(O+'Textures/'+k+'_mask.png') for k in ORDER if not os.path.exists(NEW+'/'+('k_' if k in KN else '')+k+'.glb') and os.path.exists(O+'Textures/'+k+'_mask.png')]; print(os.listdir(O+'Textures'),a,FILES)
