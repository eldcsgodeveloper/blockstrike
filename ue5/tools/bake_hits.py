"""The soldiers' own surface, cut up by bone, for bullets: Content/Data/hits_CT.bin and hits_T.bin (UE bone space, cm)."""
import json,struct,numpy as np
CT={5120:'i1',5121:'u1',5122:'<i2',5123:'<u2',5125:'<u4',5126:'<f4'}; N={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
for t in('CT','T'):
    b=open(f'export/{t}.glb','rb').read(); n=struct.unpack('<I',b[12:16])[0]; J=json.loads(b[20:20+n]); B=b[28+n:]
    def acc(i):
        a=J['accessors'][i]; v=J['bufferViews'][a['bufferView']]; k=N[a['type']]; d=np.dtype(CT[a['componentType']]); o=v.get('byteOffset',0)+a.get('byteOffset',0); s=v.get('byteStride',0) or d.itemsize*k
        r=np.lib.stride_tricks.as_strided(np.frombuffer(B,'u1',offset=o,count=s*(a['count']-1)+d.itemsize*k),(a['count'],d.itemsize*k),(s,1)).copy().view(d).reshape(a['count'],k)
        return r.astype('f4')/np.iinfo(d).max if a.get('normalized') else r
    nd=J['nodes']; par={c:i for i,x in enumerate(nd) for c in x.get('children',[])}; T={}
    for i,x in enumerate(nd):
        if 'skin' not in x or 'mesh' not in x: continue
        sk=J['skins'][x['skin']]; ibm=acc(sk['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1)
        for p in J['meshes'][x['mesh']]['primitives']:
            A=p['attributes']; P=acc(A['POSITION']); JN=acc(A['JOINTS_0']).astype(int); W=acc(A['WEIGHTS_0']); I=acc(p['indices']).reshape(-1,3).astype(int)
            w=np.zeros((len(P),len(sk['joints'])),'f4'); np.add.at(w,(np.arange(len(P))[:,None],JN),W); own=w[I].sum(1).argmax(1)
            # loose bits thinner than a finger (aerials, cords) stop no bullet
            from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
            _,wd=np.unique(P.round(4),axis=0,return_inverse=True); wd=wd.reshape(-1); F=wd[I]; g=wd.max()+1; _,lb=connected_components(coo_matrix((np.ones(len(F)*2),(np.r_[F[:,0],F[:,1]],np.r_[F[:,1],F[:,2]])),(g,g)),directed=False); lt=lb[F[:,0]]; keep=np.ones(len(I),bool)
            for c in np.unique(lt):
                m=lt==c; v=P[np.unique(I[m])].astype('f8'); 
                if len(v)<4: continue
                v=v-v.mean(0); e=np.ptp(v@np.linalg.svd(v,full_matrices=False)[2].T,axis=0)*1.0
                if e[0]>.09 and e[1]<.022: keep[m]=False; print('  thin',t,m.sum(),(e*100).round(1))
            I=I[keep]; own=own[keep]
            mat=J['materials'][p['material']]['name'] if 'material' in p else ''
            for j in np.unique(own):
                q=P[I[own==j]].reshape(-1,3); q=(np.c_[q,np.ones(len(q))]@ibm[j].T)[:,:3].reshape(-1,3,3); T.setdefault(sk['joints'][j],[]).append(q)
    out=bytearray(struct.pack('<4sI','BSH1'.encode(),len(T))); tot=0
    for j,L in sorted(T.items()):
        q=np.vstack(L)[:,:,[0,2,1]]; nm=nd[j]['name']; up=[]; k=j
        while k in par: up.append(nd[k]['name']); k=par[k]
        # bone space keeps the armature's own scale; the engine's bones carry it too
        part=2 if any(u in('Head','HeadTop_End') for u in up) else 3 if any('UpLeg' in u for u in up) else 1
        s=100.; q=q*s; q=np.round(q/.6)*.6; area=np.linalg.norm(np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]),axis=1); q=q[area>1e-4]; _,u=np.unique(np.sort((q*10).round().astype(int).reshape(len(q),3,3)@np.array([1,4001,16008001]),axis=1),axis=0,return_index=True); q=q[u]; tot+=len(q); print(t,nm,part,len(q),(q.reshape(-1,3).max(0)-q.reshape(-1,3).min(0)).round(1))
        e=nm.encode(); out+=struct.pack('<B',len(e))+e+struct.pack('<BI',part,len(q))+q.astype('<f4').tobytes()
    open(f'BlockStrikeUE/Content/Data/hits_{t}.bin','wb').write(bytes(out)); print(t,tot,'triangles',len(out)//1000,'KB')
    r=[x for x in nd if x['name'] in('Hips','Armature','Root')]; print([{k:v for k,v in x.items() if k!='children'} for x in r][:4])
