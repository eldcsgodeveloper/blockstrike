"""A hand that really closes on a handle: every finger is bent, joint by joint, until its pad lies on the surface and nothing goes through it."""
from karambit import *
from scipy.optimize import minimize
from scipy.spatial import cKDTree
FN=('Index','Middle','Ring','Pinky'); HB=BI['RightHand']; SIDE_='T'
V_,N_,I_,J_,W_,ib_,mp_=arm(SIDE_)
own=np.array([mp_[J_[i,np.argmax(W_[i])]] for i in range(len(V_))]) # the bone each vertex mostly follows
# ---- the hand by itself: wrist at the origin, resting turn of the recorded hand. Straight fingers, an axis across the palm.
Pw,Qw,Sw=world(I.sc,I.pos[0],I.rot[0]); inv=qc(Qw[HB]); L=lambda p:qr(inv,np.asarray(p)-Pw[HB])
IDX,PNK,MID=L(Pw[BI['RightHandIndex1']]),L(Pw[BI['RightHandPinky1']]),L(Pw[BI['RightHandMiddle1']])
ACR=PNK-IDX; ACR/=np.linalg.norm(ACR); FWD=(L(Pw[BI['RightHandMiddle1']])+L(Pw[BI['RightHandRing1']]))/2; FWD-=ACR*(FWD@ACR); FWD/=np.linalg.norm(FWD); PAL=np.cross(FWD,ACR)
# which way is the palm: the side the recorded fist bends to
tip=L(Pw[BI['RightHandMiddle3']])-MID; PAL=PAL if PAL@tip>0 else -PAL
def frame(d,a): a=a-d*(a@d); a/=np.linalg.norm(a); return np.stack([d,a,np.cross(d,a)],1)
def m2q(m):
    t=np.trace(m)
    if t>0: s=np.sqrt(t+1)*2; q=[(m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,s/4]
    else:
        i=int(np.argmax(np.diag(m))); j,k=(i+1)%3,(i+2)%3; s=np.sqrt(max(1e-9,1+m[i,i]-m[j,j]-m[k,k]))*2; q=[0,0,0,0]; q[i]=s/4; q[3]=(m[k,j]-m[j,k])/s; q[j]=(m[j,i]+m[i,j])/s; q[k]=(m[k,i]+m[i,k])/s
    return qn(np.array(q,'f8'))
OP=K['inspect'].rot[48]; Po,Qo,So=world(I.sc,I.pos[0],OP*1.) # an open hand, to learn how each bone lies across the finger
JN={f:[BI['RightHand%s%d'%(f,i)] for i in(1,2,3)] for f in FN}; TH=[BI['RightHandThumb%d'%i] for i in(1,2,3)]
CH={}
for f in FN:
    for a in JN[f]:
        kids=[b for b in range(NB) if PA[b]==a]; d=I.pos[0,kids[0]] if kids else CH[last][0]; d=d/np.linalg.norm(d); last=a
        across=qr(qc(Qo[a]),qr(Qo[HB],ACR)); CH[a]=(d,frame(d,across))
def finger(rot,f,t,splay=0.):
    """sets one finger. t: three bends in degrees, 0 straight on from the palm; splay: sideways, + toward the little finger"""
    F=FWD*np.cos(np.radians(splay))+ACR*np.sin(np.radians(splay)); q=np.array([0,0,0,1.]); an=0; A=ACR-F*(ACR@F); A/=np.linalg.norm(A)
    for a,b in zip(JN[f],t):
        an+=b; s=ax(np.cross(F,PAL-F*(PAL@F)),an); d=qr(s,F); G=m2q(frame(d,A)@CH[a][1].T); rot[a]=qm(qc(q),G); q=G
def knife(k,parts=None):
    v=[];n=[]
    for i,L_ in enumerate(gun(k)):
        if parts is None or i in parts:
            for gv,gn,gf,_ in L_:
                T=gv[gf]; A=np.linalg.norm(np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]),axis=1)/2; m=np.minimum(200,np.ceil(A/.004)).astype(int); r=np.random.default_rng(1); ix=np.repeat(np.arange(len(T)),m); u=r.random((len(ix),2)); s=u.sum(1)>1; u[s]=1-u[s]; v.append(T[ix,0]+u[:,:1]*(T[ix,1]-T[ix,0])+u[:,1:]*(T[ix,2]-T[ix,0])); fn=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]); fn/=np.linalg.norm(fn,axis=1,keepdims=True).clip(1e-12); n.append(fn[ix])
    return np.concatenate(v),np.concatenate(n)
# ---- the knives: how big they are in the hand, where the grip is, which way the edge looks
SCALE=dict(m9=.74,bowie=.76,butterfly=.80,flip=.82,stiletto=.76,karambit=.82)
SPEC={} # k: centre of the grip, axis to the point, edge direction, all in the first part's own space (before scaling)
def spec(k):
    if k in SPEC: return SPEC[k]
    c=PRE[k]['idle']; v=[]
    for i,L_ in enumerate(gun(k)): x=np.concatenate([g[0] for g in L_]); v.append(qr(c.pr[0,i],x)+c.pp[0,i])
    v=np.concatenate(v); m=v.mean(0); _,_,vt=np.linalg.svd(v-m,full_matrices=False); a,e=vt[0],vt[1]; P,_,_=world(c.sc,c.pos[0],c.rot[0]); a=a if (P[HB]-m)@a<0 else -a
    if k!='karambit': e=e if e[0]<0 else -e # the edge looks left at rest
    lo=((v-m)@a).min(); x=(v-m)@a; w=dict(m9=(-11,5),bowie=(-13,-1),butterfly=(-14,2),flip=(-10.5,3),stiletto=(-17,-1),karambit=(-7,3))[k]; g=v[(x>w[0])&(x<w[1])]; t=np.cross(a,e); mid=m+a*(w[0]+w[1])/2+e*(np.percentile((g-m)@e,[1,99]).mean())+t*(np.percentile((g-m)@t,[1,99]).mean())
    q=qc(c.pr[0,0]); SPEC[k]=(qr(q,mid-c.pp[0,0]),qr(q,a),qr(q,e),(w[1]-w[0])*SCALE[k]); return SPEC[k]
import pickle as _p,os as _o
_f=_o.path.join(_o.path.dirname(_o.path.abspath(__file__)),'knives0.pkl.gz')
if not _o.path.exists(_f): _p.dump({k:load(k) for k in('m9','bowie','butterfly','flip','stiletto','karambit')},gzip.open(_f,'wb'))
PRE=_p.load(gzip.open(_f))
def place(k,cen,axis,edge):
    """part 0 in the hand's space, so that its grip is there and lies so"""
    c0,a0,e0,_=spec(k); axis=np.asarray(axis,'f8')/np.linalg.norm(axis); q=m2q(frame(axis,np.asarray(edge,'f8'))@frame(a0,e0).T); return cen-qr(q,c0)*SCALE[k],q
def others(k,p,q):
    """the other parts, as they lie to the first when it is open"""
    c=PRE[k]['idle']; out=[(p,q)]
    for i in range(1,c.pp.shape[1]): r=qm(qc(c.pr[0,0]),c.pr[0,i]); d=qr(qc(c.pr[0,0]),c.pp[0,i]-c.pp[0,0]); out.append((p+qr(q,d)*SCALE[k],qm(q,r)))
    return out
CL={}
def cloud(k,P_):
    if k not in CL: CL[k]=[knife(k,[i]) for i in range(len(gun(k)))]
    v=np.concatenate([qr(q,x[0]*SCALE[k])+p for x,(p,q) in zip(CL[k],P_)]); n=np.concatenate([qr(q,x[1]) for x,(p,q) in zip(CL[k],P_)]); return v,n
UN=set(b for b in range(NB) if BN[b].startswith('RightHand') and b!=HB)
def eulr(a): return qm(ax([0,0,1],a[2]),qm(ax([0,1,0],a[1]),ax([1,0,0],a[0])))
# every bone carries its own piece of skin, stiff: near enough to find a grip with, and quick
BP=[world(I.sc,I.pos[0],I.rot[0]) for _ in(0,)][0]; _v,_n,_=skin(SIDE_,*BP); PIECE={}
for b in list(UN)+[HB]:
    s_=own==b
    if s_.sum(): PIECE[b]=(qr(qc(BP[1][b]),_v[s_]-BP[0][b]),qr(qc(BP[1][b]),_n[s_]))
def chain(rot,bones):
    """where the bones of one finger are, wrist at the origin"""
    P,Q=np.zeros(3),np.array([0,0,0,1.]); out=[]; up=[]; a=PA[bones[0]]
    while a!=HB: up.append(a); a=PA[a]
    S0=BP[2][HB]
    for b in up[::-1]+list(bones): P=P+qr(Q,S0*I.pos[0,b]); Q=qm(Q,rot[b]); S0=S0*I.sc[b]; out.append((b,P,Q))
    return [o for o in out if o[0] in bones]
def tail(b): return [x for x in UN if PA[x]==b]
def grown(js): return js+tail(js[-1])
class Bar:
    """the handle: a rounded bar. cen, axis, edge as in place(); half sizes along the edge and across; from..to along the axis, seen from cen"""
    def __init__(s,cen,axis,edge,w,t,lo,hi): F=frame(np.asarray(axis,'f8')/np.linalg.norm(axis),np.asarray(edge,'f8')); s.c=np.asarray(cen,'f8'); s.F=F; s.w=w; s.t=t; s.lo=lo; s.hi=hi
    def d(s,v):
        x=(v-s.c)@s.F; r=min(s.w,s.t)*.8; q=np.stack([np.abs(x[:,1])-(s.w-r),np.abs(x[:,2])-(s.t-r),np.maximum(s.lo-x[:,0],x[:,0]-s.hi)+r],1); return np.linalg.norm(np.maximum(q,0),axis=1)+np.minimum(q.max(1),0)-r
def pts(rot,js): return [(b,qr(Q,PIECE[b][0])+P) for b,P,Q in chain(rot,js) if b in PIECE]
def close(k,cen,axis,edge,start=(62,70,45),splay=(-3,0,3,8),rot=None,thumb=None,verbose=True,free=(),shape=None):
  if shape is not None: PP,bar=shape; w=t=0; rot=(I.rot[0] if rot is None else rot).copy(); fv=[]
  else:
    c0=PRE[k]['idle']; p,q=place(k,cen,axis,edge); PP=others(k,p,q); kv,_=cloud(k,PP); ln=spec(k)[3]; F=frame(np.asarray(axis,'f8')/np.linalg.norm(axis),np.asarray(edge,'f8')); x=(kv-cen)@F; h=np.abs(x[:,0])<ln/2-.6; w,t=np.percentile(np.abs(x[h,1]),96),np.percentile(np.abs(x[h,2]),96); bar=Bar(cen,axis,edge,w,t,x[:,0].min(),ln/2+.4); rot=(I.rot[0] if rot is None else rot).copy(); fv=[]
  if True:
    pal=PIECE[HB][0]; dp=bar.d(pal); 
    if verbose: print(k,'bar %.1f x %.1f, palm in %.2f gap %.2f'%(2*w,2*t,max(0,-dp.min()),max(0,dp.min())))
    for f,sp in zip(FN,splay):
        if f in free: continue
        js=JN[f]
        def cost(u):
            r=rot.copy(); finger(r,f,u[:3],sp+u[3]); c=0
            for b,v in pts(r,js): d=bar.d(v); c+=9*np.clip(-d.min()-.05,0,3)+4*np.clip(d.min(),0,4)*(.35,.7,1)[js.index(b)]
            for v in fv[-1:]: # not through the finger beside it
                pass
            return c+.004*abs(u[2]-.62*u[1])+.03*np.clip(12-u[2],0,99)+.02*u[3]**2+.004*np.clip(u[0]-88,0,99)
        best=None
        for st in((62,70,45),(35,85,50),(80,45,30),(50,100,60))+(() if shape is None else ((30,45,30),(45,55,35),(60,35,25),(20,60,40),(70,60,35))):
            r=minimize(cost,list(st)+[0],method='Powell',bounds=[(0,96),(4,116),(2,80),(-6,6)],options=dict(maxiter=8,xtol=.2,ftol=1e-4)); best=r if best is None or r.fun<best.fun else best
        finger(rot,f,best.x[:3],sp+best.x[3]); d=[bar.d(v).min() for b,v in pts(rot,js)]; fv.append(np.concatenate([v for b,v in pts(rot,js)]))
        if verbose: print(k,f,best.x.round(0),'cost %.2f'%best.fun,np.round(d,2),flush=True)
    b0=rot[TH].copy(); ft=cKDTree(np.concatenate(fv)) if fv else None; js=TH
    def tp(u):
        r=rot.copy(); r[TH[0]]=qm(eulr(u[:3]),b0[0]); r[TH[1]]=qm(b0[1],eulr((u[3],u[4],0))); r[TH[2]]=qm(b0[2],eulr((u[5],u[6],0))); return r
    want=None if thumb is None else np.asarray(thumb,'f8')
    def cost(u):
        c=0
        for b,v in pts(tp(u),js):
            d=bar.d(v); g=ft.query(v)[0] if ft is not None else d+9; c+=9*np.clip(-d.min()-.05,0,3)
            if b!=TH[0]: c+=9*np.clip(.16-g.min(),0,1)
            if b==TH[2]: c+=3*np.clip(min(d.min(),g.min()-.2),0,5); m=v.mean(0); c+=0 if want is None else .45*np.linalg.norm(m-want)
        return c+(np.asarray(u)**2).sum()*.0003
    best=None
    for st in([0]*7,[25,0,0,0,0,0,0],[-25,0,0,0,0,0,0],[0,25,0,0,0,0,0],[0,-25,0,0,0,0,0],[0,0,25,0,0,0,0],[0,0,-25,0,0,0,0]):
        r=minimize(cost,st,method='Powell',bounds=[(-60,60)]*3+[(-45,45)]*4,options=dict(maxiter=6,xtol=.3,ftol=1e-3)); best=r if best is None or r.fun<best.fun else best
    rot=tp(best.x)
    if verbose: print(k,'thumb',best.x.round(0),'cost %.2f'%best.fun,[round(float(bar.d(v).min()),2) for b,v in pts(rot,js)],flush=True)
    return rot,PP
