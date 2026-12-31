"""How smooth the first-person moves are: jumps at the end of a clip, single frames that stand out, and what is gained by curves instead of straight lines between the 30 pictures a second."""
import json,numpy as np,sys
D='/home/claude/ue/BlockStrikeUE/Content/Data/VM/'; J=json.load(open(D+'index.json')); Nb=len(J['bones']); BN=J['bones']
def clips(k):
    raw=open(D+k+'.bin','rb').read(); Np=len(J[k]['parts']); o={}
    for n,(at,fr,*_) in J[k]['clips'].items():
        f=np.frombuffer(raw,'<f4',Nb*3+fr*(Nb*7+Np*8),at); b=f[Nb*3:Nb*3+fr*Nb*7].reshape(fr,Nb,7).astype(float); p=f[Nb*3+fr*Nb*7:].reshape(fr,Np,8).astype(float); o[n]=(b,p)
    return o
def ang(a,b): d=np.abs((a*b).sum(-1)).clip(0,1); return np.degrees(2*np.arccos(d))
nq=lambda q:q/np.linalg.norm(q,axis=-1,keepdims=True)
if __name__=='__main__':
    print('gun clip          frames | end against rest: parts cm, deg, bones deg | worst lone frame: part cm, bone deg (where)')
    for k in [x for x in J if x!='bones']:
        C=clips(k); I=C['idle'] if 'idle' in C else None
        for n,(b,p) in C.items():
            if len(b)<4: continue
            s=''
            if I is not None:
                v=(p[-1,:,7]>.5)&(I[1][0,:,7]>.5); e1=np.linalg.norm(p[-1,:,:3]-I[1][0,:,:3],axis=1)[v]; e2=ang(nq(p[-1,:,3:7]),nq(I[1][0,:,3:7]))[v]; e3=ang(nq(b[-1,:,3:]),nq(I[0][0,:,3:])); s='%5.2f %5.1f %5.1f'%(e1.max() if len(e1) else 0,e2.max() if len(e2) else 0,e3.max())
            # a lone frame: how far it lies from the middle of its neighbours, against how fast things move there
            vis=(p[1:-1,:,7]>.5)&(p[:-2,:,7]>.5)&(p[2:,:,7]>.5); d=np.linalg.norm(p[1:-1,:,:3]-(p[:-2,:,:3]+p[2:,:,:3])/2,axis=2)*vis; w=np.unravel_index(d.argmax(),d.shape)
            q=nq(b[:,:,3:]); mid=nq(q[:-2]*np.sign((q[:-2]*q[2:]).sum(-1,keepdims=True))+q[2:]); a=ang(q[1:-1],mid); u=np.unravel_index(a.argmax(),a.shape)
            print(f'{k:9s} {n:9s} {len(b):4d} | {s:17s} | {d[w]:5.2f} at {w[0]+1} part {w[1]}, {a[u]:5.1f} at {u[0]+1} {BN[u[1]]}')
