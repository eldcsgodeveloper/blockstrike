"""New recordings (export/vm2) for the meshes already imported: keeps the parts and the zero pose of export/vm, writes Content/Data/VM/*.bin."""
s=open('pack_vm.py').read(); exec(s[s.index('import json'):s.index("from PIL")]); 
V='export/vm/'; W='export/vm2/'; OUT='BlockStrikeUE/Content/Data/VM/'
P4=np.array([[1,0,0,0],[0,0,1,0],[0,1,0,0],[0,0,0,1]],'f8')
exec(s[s.index('def f32('):s.index('SIGS={}')])
IX=json.load(open('/tmp/VM_old/index.json')); names={k:v['parts'] for k,v in IX.items() if isinstance(v,dict) and 'parts' in v}
def clips(J,nr): return {c['name']:(c['n'],f32(c['rigid'],c['n'],nr,16).reshape(c['n'],nr,4,4).transpose(0,1,3,2).astype('f8'),np.frombuffer(base64.b64decode(c['vis']),'u1').reshape(c['n'],nr),f32(c['bones'],c['n'],c['nb'],10)) for c in J['clips']}
for k in names:
    A=json.load(open(V+k+'.json')); B=json.load(open(W+k+'.json')); nr=len(A['rigid']); assert nr==len(B['rigid'])==B['clips'][0]['nr'] and [r['m']['name'] for r in A['rigid']]==[r['m']['name'] for r in B['rigid']]
    C0=clips(A,nr); C=clips(B,nr); I0=np.linalg.inv(C0['idle'][1][0]); D0={n:np.einsum('fnij,njk->fnik',c[1],I0) for n,c in C0.items()}; D={n:np.einsum('fnij,njk->fnik',c[1],I0) for n,c in C.items()}
    sig=[np.concatenate([np.concatenate([D0[n][:,m].reshape(-1),C0[n][2][:,m]*3.]) for n in C0]) for m in range(nr)]; groups=[]
    for m in range(nr):
        if not any(C0[n][2][:,m].any() for n in C0) or not len(A['rigid'][m]['i']): continue
        for g in groups:
            if np.abs(sig[g[0]]-sig[m]).max()<2e-3: g.append(m); break
        else: groups.append([m])
    assert len(groups)==len(names[k]),(k,len(groups),names[k])
    # everything in a part must still move as one
    off=max(np.abs(D[n][:,m]-D[n][:,g[0]]).max() for n in D for g in groups for m in g); see=sum(int((C[n][2][:,m]!=C[n][2][:,g[0]]).sum()) for n in D for g in groups for m in g)
    b=bytearray(); idx={}
    for n,c in C.items():
        if k in('he','flash','nade') and n not in('idle','draw','throw','lob'): continue
        F=c[0]; Q=c[3]; o=len(b); bones=np.zeros((F,Q.shape[1],7),'f4'); bones[...,0]=Q[...,0]*100; bones[...,1]=Q[...,2]*100; bones[...,2]=Q[...,1]*100; bones[...,3]=-Q[...,3]; bones[...,4]=-Q[...,5]; bones[...,5]=-Q[...,4]; bones[...,6]=Q[...,6]; sc=Q[0,:,[7,9,8]].T.astype('f4')
        parts=np.zeros((F,len(groups),8),'f4')
        for gi,g in enumerate(groups):
            for f in range(F): t,q,_=trs(P4@D[n][f,g[0]]@P4); parts[f,gi]=[*(t*100),*q,1. if c[2][f,g[0]] else 0.]
        b+=sc.tobytes()+bones.tobytes()+parts.tobytes(); idx[n]=[o,F]
    r=lambda n,f:np.round(D[n][f,groups[0][0]][:3,3]*100,2)
    print(k,'apart %.4f'%off,see,'rest',r('idle',0),'drift',np.round(r('idle',-1)-r('idle',0),2),'ends off rest',{n:float(np.abs(r(n,-1)-r('idle',0)).max().round(2)) for n in idx},'starts',{n:float(np.abs(r(n,0)-r('idle',0)).max().round(2)) for n in idx if n!='draw'})
    open(OUT+k+'.bin','wb').write(bytes(b)); IX[k]=dict(parts=names[k],clips=idx)
json.dump(IX,open(OUT+'index.json','w'))
