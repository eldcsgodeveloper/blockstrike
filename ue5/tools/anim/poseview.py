"""the hold in the player's view: where the wrist is, how the hand is turned"""
from t1 import *
def basis(fwd,thumb):
    """turn of the wrist bone so that the knuckles look along fwd and the thumb side along thumb (view space: x right, -y ahead, z up)"""
    f=np.asarray(fwd,'f8'); f/=np.linalg.norm(f); t=np.asarray(thumb,'f8'); return m2q(frame(f,t)@frame(FWD,-ACR).T)
def hold(k,rot,PP,W,H,left=None,pole=(9,14,-13)):
    c=base(I,1); n=len(PP); c.pp=np.zeros((1,n,3)); c.pr=np.zeros((1,n,4)); c.pv=np.ones((1,n)); c.rot[0]=np.where(np.isin(np.arange(NB),list(UN))[:,None],rot,c.rot[0]); arm_to(c.sc,c.pos[0],c.rot[0],R0,'R',np.asarray(W,'f8'),H,pole=pole)
    if left is not None: arm_to(c.sc,c.pos[0],c.rot[0],R0,'L',np.asarray(left[0],'f8'),left[1],pole=(-9,14,-13))
    P,Q,S=world(c.sc,c.pos[0],c.rot[0])
    for i,(p,q) in enumerate(PP): c.pp[0,i]=P[HB]+qr(Q[HB],p); c.pr[0,i]=qm(Q[HB],q)
    return c
