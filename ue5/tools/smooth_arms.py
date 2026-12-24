"""First-person arms with four times the triangles: every edge gets a middle point pushed out onto the curve its normals describe, so sleeves and fingers have round outlines. Import8a -> Import10"""
import json,struct,numpy as np,os,shutil
shutil.rmtree('Import10',ignore_errors=True); os.makedirs('Import10/Meshes'); os.makedirs('Import10/Textures'); shutil.copy('/home/claude/blockstrike/tex/weave.jpg','Import10/Textures/d_weave.jpg')
CT={5123:'<u2',5125:'<u4',5126:'<f4',5121:'u1'}; S=dict(SCALAR=1,VEC2=2,VEC3=3,VEC4=4,MAT4=16)
for side in('T','CT'):
    d=open(f'Import8a/Meshes/VM_{side}.glb','rb').read(); n=struct.unpack('<I',d[12:16])[0]; j=json.loads(d[20:20+n]); o=28+n
    def A(i): a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; return np.frombuffer(d,CT[a['componentType']],a['count']*S[a['type']],o+v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(a['count'],-1)
    AC=[A(i).copy() for i in range(len(j['accessors']))]; p=j['meshes'][0]['primitives'][0]; at=p['attributes']; V={k:AC[i] for k,i in at.items()}; I=AC[p['indices']].reshape(-1,3).astype('i8')
    P=V['POSITION'].astype('f8'); N=V['NORMAL'].astype('f8'); _,w=np.unique((P*1e5).round(),axis=0,return_inverse=True); w=w.reshape(-1); M=np.zeros((w.max()+1,3)); np.add.at(M,w,N); M/=np.linalg.norm(M,axis=1,keepdims=True)+1e-12; NS=M[w]
    E=np.concatenate([I[:,[0,1]],I[:,[1,2]],I[:,[2,0]]]); E.sort(1); U,inv=np.unique(E,axis=0,return_inverse=True); inv=inv.reshape(3,-1)+len(P); a,b=U.T
    m=(P[a]+P[b])/2; pr=lambda q,i:q-((q-P[i])*NS[i]).sum(1,keepdims=True)*NS[i]; fold=(NS[a]*NS[b]).sum(1,keepdims=True); k=.72*np.clip((fold-.2)/.4,0,1); mp=m*(1-k)+(pr(m,a)+pr(m,b))/2*k
    out={'POSITION':np.r_[P,mp].astype('<f4')}; nn=N[a]+N[b]; out['NORMAL']=np.r_[N,nn/(np.linalg.norm(nn,axis=1,keepdims=True)+1e-12)].astype('<f4')
    for k2 in V:
        if k2.startswith('TEXCOORD'): out[k2]=np.r_[V[k2],(V[k2][a]+V[k2][b])/2].astype('<f4')
    J,Wt=V['JOINTS_0'].astype('i8'),V['WEIGHTS_0'].astype('f8'); nb=J.max()+1; F=np.zeros((len(U),nb)); r=np.arange(len(U))
    for c in range(4): np.add.at(F,(r,J[a,c]),Wt[a,c]/2); np.add.at(F,(r,J[b,c]),Wt[b,c]/2)
    top=np.argsort(-F,1)[:,:4]; tw=np.take_along_axis(F,top,1); tw/=tw.sum(1,keepdims=True); out['JOINTS_0']=np.r_[J,top].astype('<u2'); out['WEIGHTS_0']=np.r_[Wt,tw].astype('<f4')
    x,y,z=I.T; q0,q1,q2=inv; T=np.concatenate([np.c_[x,q0,q2],np.c_[q0,y,q1],np.c_[q2,q1,z],np.c_[q0,q1,q2]]).astype('<u4')
    for k2,i in at.items(): AC[i]=out[k2]; j['accessors'][i]['count']=len(out[k2])
    AC[p['indices']]=T.reshape(-1,1); j['accessors'][p['indices']].update(count=T.size,componentType=5125); i=at['POSITION']; j['accessors'][i]['min']=[float(v) for v in out['POSITION'].min(0)]; j['accessors'][i]['max']=[float(v) for v in out['POSITION'].max(0)]
    bn=bytearray(); BV=[]
    for i,a_ in enumerate(AC):
        while len(bn)%4: bn.append(0)
        old=j['bufferViews'][j['accessors'][i]['bufferView']]; v=dict(buffer=0,byteOffset=len(bn),byteLength=a_.nbytes); 
        if 'target' in old: v['target']=old['target']
        j['accessors'][i]['bufferView']=i; j['accessors'][i].pop('byteOffset',None); BV.append(v); bn+=a_.tobytes()
    while len(bn)%4: bn.append(0)
    j['bufferViews']=BV; j['buffers']=[dict(byteLength=len(bn))]; s=json.dumps(j,separators=(',',':')).encode(); s+=b' '*(-len(s)%4)
    open(f'Import10/Meshes/VM_{side}.glb','wb').write(struct.pack('<III',0x46546C67,2,28+len(s)+len(bn))+struct.pack('<II',len(s),0x4E4F534A)+s+struct.pack('<II',len(bn),0x004E4942)+bytes(bn)); print(side,len(I),'->',len(T),'moved mm max',np.linalg.norm(mp-m,axis=1).max()*1000)
