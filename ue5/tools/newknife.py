"""A knife the browser game never had: python3 newknife.py kestrel -> ImportH/Meshes/Guns_kestrel.glb, Near_kestrel.glb, its mask and its rows in vm.json. It lies where the M9 lies; in other people's hands it is turned round, blade down."""
import sys
K=sys.argv[1]; src_=open('hd.py').read(); sys.argv=['hd.py','/tmp/hd']
a=src_.index("MS=[]; TP=[]"); code=src_[:a].replace("exec(S[:S.index('MS=[]; IX={}')])","exec(S[:S.index('MS=[]; IX={}')].replace(\"shutil.rmtree('ImportH',ignore_errors=True)\",\"0\").replace('[os.makedirs(O+d) for d in (','[os.makedirs(O+d,exist_ok=True) for d in ('))"); exec(code)
G='/tmp/hd/'; L_='m9'; J=OLD[L_]['rigid']; P=PLACE[L_]; new=full(f'/tmp/hd/k_{K}.glb'); b64=lambda a: base64.b64encode(np.ascontiguousarray(a,'<f4').tobytes()).decode()
T=json.load(open(V+'tp_m9.json')); fr=[None,None]
for w,(GG,D) in enumerate(((rglb(G0+'k_m9.glb'),J),(rglb(G0+'k_m9_far.glb'),T))):
    best=None
    for d in D:
        p=A(d['p'],3)
        for n,v in GG:
            if len(v)==len(p) and len(p)>20:
                q,e=fit(v,p)
                if e<1e-5 and (best is None or len(p)>best[0]): Q=np.eye(4); Q[:3,:3]=q[:3].T; Q[:3,3]=q[3]; best=(len(p),Q)
    fr[w]=best[1]
M=fr[0]; i0=next(i for i,(n,_,_) in P.items() if J[i].get('fin')); ba=P[i0][2]
# workshop file space: x = across, y = up (v), z = -along (u), in millimetres
mm=np.abs(new[next(n for n in new if n.startswith('satin'))][0]).max(); print('file units, longest',mm); u_=62*mm/342
R=np.eye(4); R[:3,:3]=np.diag([-1.,1,-1]); C0=np.eye(4); C0[2,3]=u_; C1=np.eye(4); C1[2,3]=-u_; TURN=C1@R@C0 # half a turn about the middle of the grip, edge still forward
g=[]; tp=[]
for n,(p,q,u,u1,ix) in new.items():
    mt,fl=n.split('__'); fin='skin' in fl; m=LEND.get((mt,fin)) or LEND.get((mt,not fin)); print(n,len(ix),'from',m[0])
    for X,out in ((M,g),(fr[1]@TURN,tp)):
        Ni=np.linalg.inv(X[:3,:3]).T; pp=p@X[:3,:3].T+X[:3,3]; qq=q@Ni.T; qq/=np.linalg.norm(qq,axis=1,keepdims=True)+1e-12
        r=dict(m=m[1],p=b64(pp),q=b64(qq),u=b64(np.c_[u[:,0],1-u[:,1]] if mt not in ('edge','hole','rubber') else u),u1=b64(u1),i=base64.b64encode(ix.tobytes()).decode(),det=np.linalg.det(X[:3,:3])<0,fin=1 if fin else 0)
        if fin: r['u2']=b64(np.c_[p,np.ones(len(p))]@ba)
        out.append(prim(r,K)); t=out[-1][6][:4000]; fn=np.cross(out[-1][1][t[:,1]]-out[-1][1][t[:,0]],out[-1][1][t[:,2]]-out[-1][1][t[:,0]]); print('   facing %.2f'%np.sign((fn*out[-1][2][t[:,0]]).sum(1)).mean(),end='')
    print()
FILES=[]; exec(src[src.index('def ship('):src.index("ship('Props',PMESH)")])
for pre,nm,L in (('Guns',f'FP_{K}_0',g),('Near',f'TP_{K}',tp)): FILES=[]; ship('One',[(nm,L)]); assert FILES==['One_0.glb']; os.rename(O+'Meshes/One_0.glb',O+f'Meshes/{pre}_{K}.glb')
filled(f'/tmp/hd/k_{K}.webp',f'/tmp/{K}_m.png'); shutil.copy(f'/tmp/{K}_m.png',O+f'Textures/{K}_mask.png')
vm=json.load(open(O+'vm.json')); vm['materials']={n:d for n,d in vm['materials'].items() if not n.startswith('V_'+K)}; vm['materials'].update({n:d for n,d in MAT.items() if n.startswith('V_'+K)}); json.dump(vm,open(O+'vm.json','w')); print([ (n,d.get('mask')) for n,d in MAT.items() if n.startswith('V_'+K)])
[os.remove(O+'Textures/'+f) for f in os.listdir(O+'Textures') if not f.endswith('_mask.png')]
json.dump(M.tolist(),open(f'anim/{K}_frame.json','w'))
