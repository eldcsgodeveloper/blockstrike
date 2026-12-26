"""Two moves of the left hand, posed again in the gun's own space: racking the AK's bolt (overhand, fingers hooked over the handle and going back with it) and pressing the M4's bolt catch with the thumb. Used by arms.py on the recorded clips."""
import sys; sys.path.insert(0,'/home/claude/ue/anim')
from kit import *; from scipy.spatial.transform import Rotation as Ro
G=json.load(open(UE+'anim/gunspace.json')); HA=BI['LeftHand']; FO=BI['LeftForeArm']; FI=[[BI[f'LeftHand{n}{i}'] for i in(1,2,3)] for n in('Index','Middle','Ring','Pinky')]; TH=[BI[f'LeftHandThumb{i}'] for i in(1,2,3)]; ALL=sum(FI,[])+TH
_,_,_,_,_,ib,mp=arm('T'); BD={b:np.linalg.inv(ib[i]) for i,b in enumerate(mp) if b>=0}
def mq(R): return Ro.from_matrix(R/np.linalg.norm(R,axis=0)).as_quat()
bq=lambda b:mq(BD[b][:3,:3]); bp=lambda b:BD[b][:3,3]
def toworld(k,c,f,q): A=np.array(G[k]['A']); o=np.array(G[k]['o']); return qr(c.pr[f,0],np.asarray(q,'f8')@A+o)+c.pp[f,0]
def axes(k,c,f): # forward, up, the shooter's left, each one unit long
    A=np.array(G[k]['A']); u,v=[qr(c.pr[f,0],A[i]/np.linalg.norm(A[i])) for i in(0,1)]; l=np.cross(v,u); return u,v,l*(-1 if l[0]>0 else 1)
# the hand in the resting body: along the fingers, out of the palm, towards the thumb
al=np.mean([bp(F[0]) for F in FI],0)-bp(HA); al/=np.linalg.norm(al); th=bp(FI[0][0])-bp(FI[3][0]); th-=al*(th@al); th/=np.linalg.norm(th); pa=np.cross(al,th)
def frame(a,b): a=a/np.linalg.norm(a); b=b-a*(a@b); b/=np.linalg.norm(b); return np.stack([a,b,np.cross(a,b)],1)
def turned(along,palm): # the hand bone's turn that puts the fingers along one line and the palm to one side
    return qm(mq(frame(along,palm)@frame(al,PALM).T),bq(HA))
PALM=-pa
def curl_axis():
    global PALM
    c=load0('ak')['reload']; f=20; R=c.rot[f]; ax_=[]
    for F in FI:
        for i,b in enumerate(F): r=qm(qc(loc(b)),R[b]); r=r if r[3]>0 else -r; ax_.append((b,r[:3]/np.linalg.norm(r[:3]),np.degrees(2*np.arccos(min(1,r[3])))))
    return ax_
def loc(b): return qm(qc(bq(PA[b])),bq(b))
_src=[D]
def load0(k):
    import kit; o=kit.D; kit.D=_src[0]; r=load(k); kit.D=o; return r
def bend(b,deg,side=0): # a finger bone bent about the line across the hand
    w=bq(b); a=np.cross(al,PALM); return qm(loc(b),ax(qr(qc(w),a),deg))
def grip(angles,spread=(4,0,-3,-7)):
    r={}
    for F,s in zip(FI,spread):
        for b,d in zip(F,angles): r[b]=bend(b,d)
        r[F[0]]=qm(r[F[0]],ax(qr(qc(bq(F[0])),PALM),s))
    return r
ez=lambda t:(lambda q:q*q*(3-2*q))(np.clip(t,0,1))
class Pose:
    def __init__(s,p,q,fi): s.p,s.q,s.fi=np.asarray(p,'f8'),q,fi # in the gun's space
def taken(k,c,f):
    P,Q,S=world(c.sc,c.pos[f],c.rot[f]); g=qc(c.pr[f,0]); return Pose(qr(g,P[HA]-c.pp[f,0]),qm(g,Q[HA]),{b:c.rot[f,b].copy() for b in ALL})
def put(c,f,P0):
    """the hand to that pose; the forearm only has to reach, arms.py works it out afterwards"""
    P,Q,S=world(c.sc,c.pos[f],c.rot[f]); W=qr(c.pr[f,0],P0.p)+c.pp[f,0]; H=qm(c.pr[f,0],P0.q); up=BI['LeftArm']; sh=PA[up]; d=W-P[HA]; c.pos[f,up]=c.pos[f,up]+qr(qc(Q[sh]),d)/S[sh]; c.rot[f,HA]=qm(qc(Q[FO]),H)
    for b,q in P0.fi.items(): c.rot[f,b]=q
def mix(a,b,t,arc=None):
    e=float(ez(t)); p=a.p*(1-e)+b.p*e+(0 if arc is None else np.asarray(arc)*np.sin(np.pi*e)); return Pose(p,slerp(a.q,b.q,e),{k:slerp(a.fi[k],b.fi[k],e) for k in a.fi})
def at(k,c,f,wrist,along,palm,fi): # a pose given in millimetres and directions of the gun
    u,v,l=axes(k,c,f); w=lambda d:d[0]*u+d[1]*v+d[2]*l; g=qc(c.pr[f,0]); base=dict(taken(k,c,f).fi); base.update(fi); return Pose(qr(g,toworld(k,c,f,wrist)-c.pp[f,0]),qm(g,turned(w(along),w(palm))),base)
def move(k,c,t0,t1,t2,t3,act,arc_in,arc_out,follow=None):
    A0,A3=taken(k,c,t0),taken(k,c,t3); u,v,l=axes(k,c,t1); g=qc(c.pr[t1,0]); L=lambda a:qr(g,a[0]*u+a[1]*v+a[2]*l); N={}
    for f in range(t0,t3+1):
        if f<t1: N[f]=mix(A0,act(f),(f-t0)/(t1-t0),L(arc_in))
        elif f<=t2: N[f]=act(f)
        else: N[f]=mix(act(t2),A3,(f-t2)/(t3-t2),L(arc_out))
        if follow is not None and t1<=f<=t2: N[f]=Pose(N[f].p+follow(f),N[f].q,N[f].fi)
    if follow is not None:
        e=follow(t2)
        for f in range(t2+1,t3+1): N[f].p=N[f].p+e*float(1-ez((f-t2)/3))
    for f,p in N.items(): put(c,f,p)
HAND=1. # gun space (forward, up, left) is right- or left-handed like the room, so the thumb side keeps its sign
def ak(c,t0,t1,t2,t3,al_=(.5,.62,-.6),pa_=(-.8,-.45,0),fg=(38,58,34),hold=(120,17,18),th_=(0,0,0)):
    """the hand comes from the left and hooks its first fingers over the front of the bolt handle, at (491, 11), which sticks out 10 to 38 mm. hold: where on the hand the handle lies, along, out of the palm, towards the thumb"""
    fi=grip(fg); fi.update({b:qm(loc(b),ax(qr(qc(bq(b)),np.cross(al,PALM)),d)) for b,d in zip(TH,th_)}); rel=[qr(qc(c.pr[f,0]),c.pp[f,2]-c.pp[f,0]) for f in range(c.F)]
    F=frame(np.array(al_,'f8'),np.array(pa_,'f8')); sg=np.sign(np.cross(al,PALM)@th); w=np.array([491,11,26.])-F@np.array([hold[0],hold[1],0])-F[:,2]*sg*hold[2]*HAND
    A=at('ak',c,t1,w,al_,pa_,fi); move('ak',c,t0,t1,t2,t3,lambda f:A,(0,0,7.),(0,1.,4.),lambda f:rel[f]-rel[0])
def m4(c,t0,t1,t2,t3):
    """the thumb rides up from the magazine and presses the catch at (344, -14)"""
    A=np.array(G['m4']['A']); A0=taken('m4',c,t0); fi=dict(A0.fi); fi.update(grip((74,92,48))); d=lambda u,v,x:np.array([u,v,x],'f8')@A
    def act(f): pr=ez((f-t1)/3.)*ez((t2-f)/2.+.2); return Pose(A0.p+d(-92,66,-33+6*pr),A0.q,fi)
    move('m4',c,t0,t1,t2,t3,act,(0,0,2.),(2.,-2.,4.))
