"""Empty cartridge cases: turned on a lathe, open at the neck, with rim and groove. -> Import11/Meshes/Cases.glb (metres, long axis up)"""
import numpy as np,json,struct,os
os.makedirs('Import11/Meshes',exist_ok=True)
P=dict(Case_rifle=[(0,0),(4.6,0),(5.6,.5),(5.6,1.4),(4.7,1.7),(4.7,2.6),(5.6,3.2),(5.1,29),(4.2,33),(4.3,38.7),(3.9,38.7),(3.85,33),(4.6,29),(4.6,12),(0,12)],
 Case_sniper=[(0,0),(6.2,0),(7.4,.6),(7.4,1.8),(6.4,2.1),(6.4,3.2),(7.4,4),(6.9,54),(4.8,60),(4.75,69),(4.3,69),(4.3,60),(6.3,54),(6.3,20),(0,20)],
 Case_pistol=[(0,0),(5.6,0),(6.5,.5),(6.5,1.6),(5.6,1.9),(5.6,2.8),(6.9,3.4),(6.8,32.6),(6.3,32.6),(6.3,8),(0,8)])
bn=bytearray(); J=dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0,1,2])],nodes=[],meshes=[],accessors=[],bufferViews=[],materials=[dict(name='brass')])
def put(a,t,c,mm=False):
    while len(bn)%4: bn.append(0)
    J['bufferViews'].append(dict(buffer=0,byteOffset=len(bn),byteLength=a.nbytes)); bn.extend(a.tobytes()); d=dict(bufferView=len(J['bufferViews'])-1,componentType=c,count=len(a) if t!='SCALAR' else a.size,type=t)
    if mm: d.update(min=a.min(0).tolist(),max=a.max(0).tolist())
    J['accessors'].append(d); return len(J['accessors'])-1
for i,(n,pr) in enumerate(P.items()):
    pr=np.array(pr)/1000; L=pr[:,1].max(); S=20; V=[];N=[];U=[];I=[]
    for a,b in zip(pr[:-1],pr[1:]):
        d=b-a; nr=np.array([d[1],-d[0]]); nr/=np.linalg.norm(nr); o=len(V)
        for s in range(S+1):
            t=s/S*2*np.pi; c,q=np.cos(t),np.sin(t)
            for p in(a,b): V.append([p[0]*c,p[1]-L/2,p[0]*q]); N.append([nr[0]*c,nr[1],nr[0]*q]); U.append([s/S,p[1]/L])
        for s in range(S): k=o+s*2; I+=[k,k+1,k+2,k+2,k+1,k+3]
    V,N,U=[np.array(x,'<f4') for x in(V,N,U)]; I=np.array(I,'<u2'); f=I.reshape(-1,3); g=np.cross(V[f[:,1]]-V[f[:,0]],V[f[:,2]]-V[f[:,0]]); bad=(g*N[f[:,0]]).sum(1)<0; f=f.copy(); f[bad]=f[bad][:,[0,2,1]]; f=f[np.linalg.norm(g,axis=1)>1e-12]
    J['meshes'].append(dict(name=n,primitives=[dict(attributes=dict(POSITION=put(V,'VEC3',5126,True),NORMAL=put(N,'VEC3',5126),TEXCOORD_0=put(U,'VEC2',5126)),indices=put(f.astype('<u2').reshape(-1),'SCALAR',5123),material=0)])); J['nodes'].append(dict(name=n,mesh=i))
while len(bn)%4: bn.append(0)
J['buffers']=[dict(byteLength=len(bn))]; s=json.dumps(J).encode(); s+=b' '*(-len(s)%4)
open('Import11/Meshes/Cases.glb','wb').write(struct.pack('<III',0x46546C67,2,28+len(s)+len(bn))+struct.pack('<II',len(s),0x4E4F534A)+s+struct.pack('<II',len(bn),0x004E4942)+bytes(bn)); print(len(bn))
