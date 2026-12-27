from grip import *
from PIL import Image
import kit,sys,time
_g=kit.gun
def gs(k):
    s=SCALE[k]; return [[(v*s,n,f,c) for v,n,f,c in L_] for L_ in _g(k)]
def show(k,rot,PP,path):
    kit.gun=gs; c=base(I,1); c.rot[0]=rot; n=len(PP); c.pp=np.zeros((1,n,3)); c.pr=np.zeros((1,n,4)); c.pv=np.ones((1,n)); P,Q,S=world(c.sc,c.pos[0],c.rot[0])
    for i,(p,q) in enumerate(PP): c.pp[0,i]=P[HB]+qr(Q[HB],p); c.pr[0,i]=qm(Q[HB],q)
    at=P[HB]+qr(Q[HB],FWD*8); ims=[]
    for d,u in((-PAL,FWD),(PAL,FWD),(-ACR,FWD),(FWD,-ACR),(PAL*.7-ACR*.7,FWD),(-PAL*.6-ACR*.5+FWD*.6,FWD)):
        d=d/np.linalg.norm(d) # look from there toward the hand: camera's -y is forward, z up
        f=qr(Q[HB],-d); u=qr(Q[HB],u); u=u-f*(u@f); u/=np.linalg.norm(u); r=np.cross(f,u); M=np.stack([r,-f,u]); q=m2q(M); ims.append(draw(k,c,0,W=640,H=420,view=(q,np.array([0,-26,0])-qr(q,at)),fov=62))
    kit.gun=_g; Image.fromarray(np.vstack([np.hstack(ims[:3]),np.hstack(ims[3:])])).save(path)
if __name__=='__main__':
    k=sys.argv[1]; t=time.time(); pv=PIECE[HB][0]; z=(pv@FWD>5)&(pv@FWD<10.5); print('palm surface',np.percentile((pv@PAL)[z],[1,50,99]).round(2),'fwd',(pv@FWD).max().round(1))
    a=np.radians(16); ax_=-ACR*np.cos(a)+FWD*np.sin(a); deep=float(sys.argv[2]) if len(sys.argv)>2 else 3.; fw=float(sys.argv[3]) if len(sys.argv)>3 else 8.6; cen=FWD*fw+PAL*deep-ACR*.3; rot,PP=close(k,cen,ax_,FWD,thumb=cen+ax_*2.6+PAL*2.6+FWD*.6); print(time.time()-t); show(k,rot,PP,'/tmp/o.jpg')
