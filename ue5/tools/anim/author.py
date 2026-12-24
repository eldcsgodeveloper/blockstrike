"""Moves authored by keys: where a hand goes and how it turns, relative to how it rests. The arm bends to follow."""
from kit import *
from scipy.interpolate import PchipInterpolator,CubicSpline
Z,X_,Y_=[0,0,1],[1,0,0],[0,1,0]
def eul(y,p,r): return qm(qm(ax(Z,y),ax(X_,p)),ax(Y_,r))
class Keys:
    """rows: time (s), x, y, z (cm), yaw (+right), pitch (+down), roll (+top to the right), then any extra channels"""
    def __init__(s,rows,smooth=True): a=np.array(rows,'f8'); s.t=a[:,0]; s.v=a[:,1:]; s.f=PchipInterpolator(s.t,s.v,axis=0)
    def __call__(s,t): return s.f(np.clip(t,s.t[0],s.t[-1]))
SIDE={'R':('RightShoulder','RightArm','RightForeArm','RightHand'),'L':('LeftShoulder','LeftArm','LeftForeArm','LeftHand')}
def twist(q,a):
    """the part of q that turns about a"""
    p=np.dot(q[:3],a); t=np.r_[a*p,q[3]]; n=np.linalg.norm(t); return t/n if n>1e-6 else np.array([0,0,0,1.])
def part(q,k): q=q if q[3]>=0 else -q; return slerp(np.array([0,0,0,1.]),q,k)
def arm_to(sc,pos,rot,rest,side,W,H,pole=None,share=(.18,.62)):
    """bends one arm so that the wrist is at W and the hand is turned H (both in the common space). rest = world() of the resting pose. pos, rot: this frame's local arrays, changed in place"""
    sh,up,fo,ha=[BI[b] for b in SIDE[side]]; P0,Q0,S0=rest; P,Q,S=world(sc,pos,rot)
    A=P[up].copy(); a=np.linalg.norm(P0[fo]-P0[up]); b=np.linalg.norm(P0[ha]-P0[fo]); d=W-A; L=np.linalg.norm(d); far=(a+b)*.985
    if L>far: mv=d/L*(L-far); A=A+mv; pos[up]=qr(qc(Q[sh]),A-P[sh])/S[sh]; d=W-A; L=far
    near=abs(a-b)*1.06
    if L<near: mv=d/L*(near-L); A=A-mv; pos[up]=qr(qc(Q[sh]),A-P[sh])/S[sh]; d=W-A; L=near
    u=d/L; pl=(P0[fo]-P0[up]) if pole is None else np.asarray(pole,'f8'); pl=pl-u*(pl@u); pl/=np.linalg.norm(pl); ca=(a*a+L*L-b*b)/(2*a*L); ca=np.clip(ca,-1,1); E=A+u*a*ca+pl*a*np.sqrt(1-ca*ca)
    d1,d2=(E-A)/a,(W-E)/np.linalg.norm(W-E); r1,r2=(P0[fo]-P0[up])/a,(P0[ha]-P0[fo])/b
    q1=qm(between(r1,d1),Q0[up]); q2=qm(between(r2,d2),Q0[fo]); q2n=q2
    # the turn of the hand goes up the arm by degrees, as skin and cloth do
    dq=qm(H,qc(qm(between(r2,d2),Q0[ha]))); tw=twist(dq,d2); q2=qm(part(tw,share[1]),q2); q1=qm(part(twist(part(tw,share[0]),d1),1.),q1)
    rot[up]=qm(qc(Q[sh]),q1); rot[fo]=qm(qc(q1),q2); rot[ha]=qm(qc(q2),H)
def base(c,n):
    o=Clip(); o.sc=c.sc.copy(); o.pos=np.repeat(c.pos[:1],n,0); o.rot=np.repeat(c.rot[:1],n,0); o.pp=np.repeat(c.pp[:1],n,0); o.pr=np.repeat(c.pr[:1],n,0); o.pv=np.repeat(c.pv[:1],n,0); return o
def fair(c):
    """no quaternion jumps to its opposite between two frames"""
    for A in(c.rot,c.pr):
        for i in range(1,len(A)): s=(A[i]*A[i-1]).sum(-1,keepdims=True)<0; A[i]=np.where(s,-A[i],A[i])
    return c
