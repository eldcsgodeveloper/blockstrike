"""The karambit, moved the way Counter-Strike 2 moves it: it lives on the index finger."""
from author import *
import pickle
import gzip
K=pickle.load(gzip.open(os.path.dirname(os.path.abspath(__file__))+'/kar0.pkl.gz')); I=K['idle']; h=BI['RightHand']; R0=world(I.sc,I.pos[0],I.rot[0]); P0,Q0,S0=R0
p0=qr(qc(Q0[h]),I.pp[0,0]-P0[h]); q0=qm(qc(Q0[h]),I.pr[0,0])
def rel(c,f): P,Q,S=world(c.sc,c.pos[f],c.rot[f]); return qr(qc(Q[h]),c.pp[f,0]-P[h]),qm(qc(Q[h]),c.pr[f,0])
U=np.array([.97,-.008,-.241]); U/=np.linalg.norm(U)
M=[];B=[]
for f in range(26,62,3): p,q=rel(K['inspect'],f); R=q2m(qm(q,qc(q0))); M.append(np.eye(3)-R); B.append(p-R@p0)
C,*_=np.linalg.lstsq(np.concatenate(M),np.concatenate(B),rcond=None)
FG=[BI[b] for b in BN if b.startswith('RightHand') and b!='RightHand']; OPEN=K['inspect'].rot[48].copy()
PALM=P0[[BI['RightHandMiddle1'],BI['RightHandIndex1']]].mean(0)
def move(rows,lrows=None,dur=None):
    """rows: t, x,y,z, yaw,pitch,roll, open 0..1, spin in degrees about the finger"""
    k=Keys(rows); lk=Keys(lrows) if lrows else None; n=int(round((dur or rows[-1][0])*30))+1; c=base(I,n); Lh=BI['LeftHand']
    for f in range(n):
        v=k(f/30); dq=eul(*v[3:6]); H=qm(dq,Q0[h]); W=PALM+v[:3]+qr(dq,P0[h]-PALM); arm_to(c.sc,c.pos[f],c.rot[f],R0,'R',W,H,pole=[9,14,-13])
        o=np.clip(v[6],0,1)
        for b in FG: c.rot[f,b]=slerp(I.rot[0,b],OPEN[b],o)
        s=ax(U,v[7]); pr=qm(s,q0); pp=qr(s,p0-C)+C; c.pp[f,0]=W+qr(H,pp); c.pr[f,0]=qm(H,pr)
        if lk is not None: u=lk(f/30); dl=eul(*u[3:6]); arm_to(c.sc,c.pos[f],c.rot[f],R0,'L',P0[Lh]+u[:3],qm(dl,Q0[Lh]))
    return fair(c)
