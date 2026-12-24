import json,base64,numpy as np,sys
V='export/vm/'; f32=lambda b,*s:np.frombuffer(base64.b64decode(b),'<f4').reshape(*s).astype('f8')
A=json.load(open(V+'arms_T.json')); nb=len(A['bones']); inv=np.array(A['inv'],'f8').reshape(nb,4,4).transpose(0,2,1); p=A['parts'][0]; P=f32(p['p'],-1,3); Jn=np.frombuffer(base64.b64decode(p['j']),'<u2').reshape(-1,4); w=f32(p['w'],-1,4); w=w/w.sum(1,keepdims=True); I=np.frombuffer(base64.b64decode(p['i']),'<u4').reshape(-1,3); B=A['bones']; par=A['parent']
# open rim: edges used once, after welding
_,weld=np.unique((P*1e4).round(),axis=0,return_inverse=True); weld=weld.reshape(-1); T=weld[I]; E=np.sort(np.concatenate([T[:,[0,1]],T[:,[1,2]],T[:,[2,0]]]),1); u,c=np.unique(E,axis=0,return_counts=True); rimw=np.unique(u[c==1]); rim=np.isin(weld,rimw); ax=abs(P[:,0]); print('rim |x| hist',np.histogram(ax[rim],bins=12)); rim&=ax<ax.min()+.06; print('upper rim',rim.sum(),ax.min())
infl=np.zeros((len(P),nb)); 
for k in range(4): np.add.at(infl,(np.arange(len(P)),Jn[:,k]),w[:,k])
print('verts',len(P),'rim',rim.sum(),{B[i]:round(infl[:,i].sum()) for i in np.argsort(-infl.sum(0))[:10]}); print('rim bones',{B[i]:round(infl[rim][:,i].sum()) for i in np.argsort(-infl[rim].sum(0))[:8]}); print('x range',P[:,0].min(),P[:,0].max(),'rim x',np.unique(P[rim][:,0].round(2))[:12])
def mats(q):
    t,r,s=q[:,:3],q[:,3:7],q[:,7:]; x,y,z,W=r.T; R=np.stack([1-2*(y*y+z*z),2*(x*y-z*W),2*(x*z+y*W),2*(x*y+z*W),1-2*(x*x+z*z),2*(y*z-x*W),2*(x*z-y*W),2*(y*z+x*W),1-2*(x*x+y*y)],1).reshape(-1,3,3)*s[:,None,:]; M=np.tile(np.eye(4),(nb,1,1)); M[:,:3,:3]=R; M[:,:3,3]=t; G=[None]*nb
    for i in range(nb): G[i]=M[i] if par[i]<0 else G[par[i]]@M[i]
    return np.array(G)
def rig(Ii):   # everything that isn't hand or forearm follows the forearm
    X=Ii.copy(); L=[i for i,n in enumerate(B) if not any(k in n for k in('Hand','ForeArm'))]; m=X[:,L].sum(1); side=np.where(P[:,0]>0,B.index('LeftForeArm') if P[infl[:,B.index('LeftHand')]>.5][:,0].mean()>0 else B.index('RightForeArm'),B.index('RightForeArm') if P[infl[:,B.index('LeftHand')]>.5][:,0].mean()>0 else B.index('LeftForeArm')); X[:,L]=0; X[np.arange(len(P)),side]+=m; return X
new=rig(infl); tx=np.tan(np.radians(91.5/2)); ty=tx*9/16
for k in sys.argv[1:]:
    J=json.load(open(V+k+'.json'))
    for cl in J['clips']:
        Q=f32(cl['bones'],cl['n'],nb,10); res=[]
        for f in range(0,cl['n'],3):
            S=mats(Q[f])@inv; row=[]
            for X in (infl,new):
                a=np.nonzero(rim)[0]; v=np.einsum('ij,jkl,il->ik',X[a],S,np.c_[P[a],np.ones(len(a))])[:,:3]; d=-v[:,2]; on=(d>.02)&(abs(v[:,0])<d*tx)&(abs(v[:,1])<d*ty); row.append(on.sum())
                al=np.arange(0,len(P),7); z=np.einsum('ij,jkl,il->ik',X[al],S,np.c_[P[al],np.ones(len(al))])[:,:3]; row.append(np.linalg.norm(z,axis=1).min())
            a=np.nonzero(rim)[0]; e=P[a].copy(); e[:,0]-=np.sign(e[:,0])*.3; v=np.einsum('ij,jkl,il->ik',infl[a],S,np.c_[e,np.ones(len(a))])[:,:3]; d=-v[:,2]; row.append(((d>.02)&(abs(v[:,0])<d*tx)&(abs(v[:,1])<d*ty)).sum()); v=np.einsum('ij,jkl,il->ik',new[a],S,np.c_[e,np.ones(len(a))])[:,:3]; d=-v[:,2]; row.append(((d>.02)&(abs(v[:,0])<d*tx)&(abs(v[:,1])<d*ty)).sum())
            res.append(row)
        r=np.array(res); print(k,cl['name'],'rim on screen now %d (%d frames), rigid %d (%d) | nearest to eye now %.2f rigid %.2f'%(r[:,0].max(),(r[:,0]>0).sum(),r[:,2].max(),(r[:,2]>0).sum(),r[:,1].min(),r[:,3].min()),'| longer: %d (%d), rigid+longer %d (%d)'%(r[:,4].max(),(r[:,4]>0).sum(),r[:,5].max(),(r[:,5]>0).sum()))
