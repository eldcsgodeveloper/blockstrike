"""Fits a move of Unreal's mannequin to our soldier: every bone turns as the actor's did, feet and hips go where his went (scaled to our legs), our gun points where his pointed."""
import numpy as np, json
from rig import *
import src
MZ=json.load(open('/home/claude/ue/BlockStrikeUE/Content/Data/muzzles.json'))
S_={'Spine':'spine_02','Spine1':'spine_03','Spine2':'spine_05','Neck':'neck_01','Head':'head'}
for a,b in(('Left','l'),('Right','r')): S_.update({a+'Shoulder':'clavicle_'+b,a+'Arm':'upperarm_'+b,a+'ForeArm':'lowerarm_'+b,a+'Hand':'hand_'+b,a+'UpLeg':'thigh_'+b,a+'Leg':'calf_'+b,a+'Foot':'foot_'+b,a+'ToeBase':'ball_'+b})
KID={'UpLeg':'Leg','Leg':'Foot','Arm':'ForeArm','ForeArm':'Hand'}; EK={'thigh':'calf','calf':'foot','upperarm':'lowerarm','lowerarm':'hand'}
def basis(f,u): # rotation taking z->f, y->u
    f=f/np.linalg.norm(f,axis=-1,keepdims=True); u=u-f*(u*f).sum(-1,keepdims=True); u/=np.linalg.norm(u,axis=-1,keepdims=True); x=np.cross(u,f); from_=np.stack([x,u,f],-1)
    from scipy.spatial.transform import Rotation as Ro; return Ro.from_matrix(from_).as_quat()
def gun_axes(k): m=MZ[k]['tp']; sw=lambda v: np.array([v[0],v[2],v[1]]); return sw(m[3:6]),sw(m[12:15])
_i=src.clip('MF_Rifle_Idle_ADS'); _h=_i['Q'][:,_i['B']['hand_r']][0]; EG=(qr(qc(_h),[0,0,1.]),qr(qc(_h),[0,1.,0])) # how the actor's gun sits in his hand
_i=src.clip('MF_Pistol_Idle_ADS'); _h=_i['Q'][:,_i['B']['hand_r']][0]; EP=(qr(qc(_h),[0,0,1.]),qr(qc(_h),[0,1.,0]))
HOLD=None
def holds():
    global HOLD
    if HOLD is None:
        import re; t=open('/home/claude/ue/BlockStrikeUE/Source/BlockStrike/BSHolds.inc').read(); names=re.findall(r'TEXT\("(\w+)"\)',t.split('Fingers[]')[1].split('}')[0]) if 'Fingers[]' in t else []; rows=re.findall(r'\{ \{ ([-\d.f, ]+) \},\n\t\{ .*?\},\n\t\{ (.*?) \} \}',t,re.S); HOLD=(names,rows)
    return HOLD
def ik(P,Q,I,a,m,e,to,pole=None):
    """bends a limb of every frame so its end reaches `to`; the end keeps its turn"""
    A,M,E=I[a],I[m],I[e]; pa,pm,pe=P[:,A],P[:,M],P[:,E]; l1=np.linalg.norm(pm-pa,axis=1); l2=np.linalg.norm(pe-pm,axis=1); d=to-pa; L=np.linalg.norm(d,axis=1); d=d/L[:,None]; L=np.minimum(L,(l1+l2)*.9985); x=(l1**2-l2**2+L**2)/(2*L); y=np.sqrt(np.maximum(l1**2-x**2,0)); s=pm-pa if pole is None else np.asarray(pole)*np.ones_like(pa); s=s-d*(s*d).sum(1)[:,None]; s/=np.linalg.norm(s,axis=1)[:,None].clip(1e-9); j=pa+d*x[:,None]+s*y[:,None]; t=pa+d*L[:,None]
    q1=qm(between(pm-pa,j-pa),Q[:,A]); off=qr(qc(Q[:,M]),pe-pm); q2=qm(between(pm-pa,j-pa),Q[:,M]); q2=qm(between(qr(q2,off),t-j),q2); Q[:,A]=q1; Q[:,M]=q2; P[:,M]=j; P[:,E]=t
def knees(rig,P,Q):
    """turns thigh and shin about their own length so the kneecap points where the knee bends"""
    I=rig.I; L=np.array([1,0,0.]); A=np.array([0,0,1.])
    for s in('Left','Right'):
        a,m,e=(I[s+x] for x in('UpLeg','Leg','Foot')); d1=P[:,m]-P[:,a]; d2=P[:,e]-P[:,m]; d1=d1/np.linalg.norm(d1,axis=1)[:,None]; d2=d2/np.linalg.norm(d2,axis=1)[:,None]
        h=np.cross(d1,d2); sn=np.linalg.norm(h,axis=1); h=h/sn[:,None].clip(1e-6); b=np.degrees(np.arctan2(sn,(d1*d2).sum(1))); w=np.clip((b-8)/22,0,1); w=w*w*(3-2*w)
        for i,d in((a,d1),(m,d2)):
            x=qr(qm(Q[:,i],qc(rig.ref_Q[i])),np.broadcast_to(L,d.shape)); x=x-d*(x*d).sum(1)[:,None]; x/=np.linalg.norm(x,axis=1)[:,None]; y=h-d*(h*d).sum(1)[:,None]; y/=np.linalg.norm(y,axis=1)[:,None].clip(1e-6)
            t=np.degrees(np.arctan2((np.cross(x,y)*d).sum(1),(x*y).sum(1)))*w; t=np.convolve(np.pad(t,4,mode='wrap' if np.abs(t[0]-t[-1])<4 else 'edge'),np.ones(9)/9,'valid') if len(t)>9 else t
            hf=np.radians(t)/2; Q[:,i]=qm(np.concatenate([d*np.sin(hf)[:,None],np.cos(hf)[:,None]],1),Q[:,i])
def fit(rig,name,g='ak',c=None,hold='rifle',frames=None):
    c=c or src.clip(name); B=c['B']; F=c['n']; rp=c['P'][:,B['root']]; rq=c['Q'][:,B['root']]; I=rig.I
    eP=c['P']-rp[:,None]; eQ=c['Q'] # root never turns in these
    if hold=='dead': eP=c['P']-rp[:1,None]
    sc=rig.ref_P[I['Hips']][1]/src.REF['pelvis'][0][1]
    Q=np.tile(rig.ref_Q,(F,1,1)); 
    D=lambda b: qm(eQ[:,B[b]],qc(src.REF[b][1]))
    W=np.tile(rig.ref_Q,(F,1,1)); W[:,I['Hips']]=qm(D('pelvis'),rig.ref_Q[I['Hips']]); al={}
    for n,b in S_.items():
        i=I[n]; side=n.replace('Left','').replace('Right',''); A=np.array([0,0,0,1.])
        if side in KID and side!='Shoulder': e=b[:-2]; sd=b[-2:]; A=between(rig.ref_P[I[n.replace(side,KID[side])]]-rig.ref_P[i],src.REF[EK[e]+sd][0]-src.REF[b][0]); al[n]=A
        if side=='Hand': A=al[n.replace('Hand','ForeArm')]
        W[:,i]=qm(D(b),qm(A,rig.ref_Q[i]))
    # feet: the soles of both are flat in their rest poses
    base,_=rig.sample('idle' if hold!='pistol' else 'pidle'); loc=np.tile(base[:1],(F,1,1)); done=set(S_)|{'Hips'}
    q=np.zeros_like(W)
    for i,n in enumerate(rig.N):
        a=rig.par[i]
        if n not in done: W[:,i]=qm(W[:,a],loc[:,i])
        q[:,i]=W[:,i] if a<0 else qm(qc(W[:,a]),W[:,i])
    hp=rig.ref_P[I['Hips']]+(eP[:,B['pelvis']]-src.REF['pelvis'][0])*sc
    P,Q=rig.fk(qn(q),hp)
    for s,b in(('Left','l'),('Right','r')):
        a=eP[:,B['foot_'+b]]; h0=rig.ref_P[I[s+'Foot']][1]; to=np.stack([a[:,0]*sc,(a[:,1]-src.REF['foot_'+b][0][1])*sc+h0,a[:,2]*sc],1); ik(P,Q,I,s+'UpLeg',s+'Leg',s+'Foot',to)
    knees(rig,P,Q)
    if g and hold!='dead':
        f,u=gun_axes(g); ef,eu=EP if hold=='pistol' else EG; hq=eQ[:,B['hand_r']]; Q[:,I['RightHand']]=qm(basis(qr(hq,ef),qr(hq,eu)),qc(basis(f,u)))
    q=rig.local(Q); return q,hp,(rp[-1]-rp[0])*sc,c['len']
def show(rig,q,hp,ks,tag,**k):
    P,Q=rig.fk(q,hp); return [label(draw(rig,P[int(round(x*(len(q)-1)))],Q[int(round(x*(len(q)-1)))],**k),f'{tag} {x:.2f}') for x in ks]
if __name__=='__main__':
    r=Rig('CT'); rows=[]; K=[0,.08,.16,.24,.32,.4]
    for n in('MF_Rifle_Idle_ADS','MF_Rifle_Jog_Fwd','MF_Rifle_Jog_Left','MF_Rifle_Walk_Fwd'): q,hp,mv,L=fit(r,n); rows.append(show(r,q,hp,K,n[3:],yaw=55))
    for n in('MF_Pistol_Jog_Fwd',): q,hp,mv,L=fit(r,n,'deagle',hold='pistol'); rows.append(show(r,q,hp,K,n[3:],yaw=55,g='deagle'))
    sheet(rows,'/tmp/s.jpg')
