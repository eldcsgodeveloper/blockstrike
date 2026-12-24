"""Where bullets leave and cases fly, per gun, in the space of the drawn models -> Content/Data/muzzles.json
fp: point, direction, port, side in the space of part 0 (cm); tp: the same for TP_<gun>; bolt: how far part 2 slides back (cm, 0 = it doesn't)"""
import sys,json,numpy as np
sys.path.insert(0,'/home/claude/ue'); from geo import meshes
from near import glb,fit
FP=meshes('Import3/Meshes/Guns_0.glb'); TP=meshes('Import9/Meshes/Near_0.glb')
PORT=dict(g3=[480,8,20],g36=[430,14,24],ak=[470,18,-20],m4=[410,10,22],awp=[455,16,18],r700=[436,14,16],deagle=[92,112,12]); BOLT=dict(ak=7,m4=0,g3=0,g36=0,awp=0,r700=0,deagle=4.2)
SP=dict(ak=(1.25,400,891),m4=(1.25,380,1000),awp=(1.25,420,1240),r700=(1.25,420,1181),g3=(1.25,410,1023),g36=(1.16,318,871),deagle=(1,100,272))
O={}
for k,p in PORT.items():
    N=glb(f'/home/claude/blockstrike/guns/{k}.glb'); al=np.concatenate([v for _,v in N]); 
    def best(tris):
        b=None
        for q,_,_ in tris:
            for n,v in N:
                if len(v)==len(q) and len(q)>20:
                    A,e=fit(v,q.astype('f8'))
                    if e<.01 and (b is None or len(q)>b[0]): b=(len(q),A)
        return b[1]
    out={}
    print(k,'glb',al.min(0).round(3),al.max(0).round(3))
    for w,T in(('fp',FP[f'FP_{k}_0']),('tp',TP[f'TP_{k}'])):
        A=best(T); ax=np.argmax(np.ptp(al,axis=0)); print('  ',w,'axis',ax,'det',np.linalg.det(A[:3]).round(1)); out[w]=A
    O[k]=(N,out)

R={}
for k,(N,out) in O.items():
    al=np.concatenate([v for _,v in N]); z=al[:,2].min(); tip=al[al[:,2]<z+2.5]; m=np.array([0,(tip[:,1].min()+tip[:,1].max())/2,z]); q=PORT[k]; pt=np.array([abs(q[2]),q[1],-q[0]],'f8'); R[k]={}
    for w,A in out.items():
        T=lambda p:np.r_[p,1]@A; D=lambda d:(lambda v:v/np.linalg.norm(v))(np.array(d,'f8')@A[:3]); f=lambda v:[round(float(x),3) for x in v]
        R[k][w]=f(T(m))+f(D([0,0,-1]))+f(T(pt))+f(D([1,0,0]))+f(D([0,1,0]))
    R[k]['bolt']=BOLT[k]; print(k,'tip v',tip[:,1].min(),tip[:,1].max(),R[k])
json.dump(R,open('BlockStrikeUE/Content/Data/muzzles.json','w'))
