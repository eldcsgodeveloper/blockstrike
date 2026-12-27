"""M9, bowie, butterfly, flip and stiletto, held and moved after Counter-Strike 2. A key says where the grip is, where the point looks and where the edge looks; the arm follows."""
from poseview import *
from hinge import fit,relp
from grips import SET
import pickle
GR,_st=pickle.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'grips.pkl'),'rb')); SET.update(_st); LH=BI['LeftHand']
def V(a): a=np.asarray(a,'f8'); return a/np.linalg.norm(a)
HIN={k:[fit(k,i,j)[:2]+(relp(PRE[k]['idle'],0,i,j),) for i,j in L_] for k,L_ in dict(butterfly=[(0,1),(1,2)],flip=[(0,1)],stiletto=[(0,1)]).items()}
if __name__!='x': pass
kit.gun=gs
A_=V(SET['m9']['axis']); E_=V(FWD-A_*(FWD@A_)); F0=frame(A_,E_); N_=np.cross(A_,E_)
def turn(a,e): return m2q(frame(V(a),np.asarray(e,'f8'))@F0.T)
RG,RA,RE=(10.,-37.,-11.),(-.5,-.42,.76),(-.72,-.68,.0)
LW,LQ=np.array([-20.,-31.,-16.5]),qm(eul(8,6,0),IQ_) if (IQ_:=world(I.sc,I.pos[0],I.rot[0])[1][LH]) is not None else None
def opened(k):
    r=GR[k][0].copy(); g=r.copy(); finger(r,'Index',(16,26,16),-5)
    for f,b,s in(('Middle',(18,30,18),0),('Ring',(24,34,20),4),('Pinky',(26,34,20),10)): finger(r,f,b,s)
    for t in TH: r[t]=slerp(g[t],OP[t],.75)
    return r
A3=[b for f in FN[1:] for b in JN[f]]; A2=JN['Index']+TH
CHN=dict(o=0.,oi=0.,spin=0.,lift=0.,out=0.,a=0.,b=0.,lx=0.,ly=0.,lz=0.,lw=0.)
def move(k,keys,F=None):
    """keys: (t, grip or None, point or None, edge or None, {other channels})"""
    rot,PP=GR[k]; op=opened(k); n=int(round((F or keys[-1][0])*30))+1; c=base(I,n); m=len(PP); c.pp=np.zeros((n,m,3)); c.pr=np.zeros((n,m,4)); c.pv=np.ones((n,m)); cen=SET[k]['cen']; t=[];G=[];Q=[];X=[]; last=dict(CHN)
    for K_ in keys:
        g,a,e,x=(list(K_[1:])+[None]*4)[:4]; t.append(K_[0]); G.append(RG if g is None else g); q=turn(RA if a is None else a,RE if e is None else e)
        if Q and (q*Q[-1]).sum()<0: q=-q
        Q.append(q); last.update(x or {}); X.append([last[z] for z in CHN])
    if len(t)==1: t.append(t[0]+1); G*=2; Q*=2; X*=2
    gi,qi,xi=[PchipInterpolator(t,np.array(z,'f8'),axis=0) for z in(G,Q,X)]; s=SCALE[k]
    for f in range(n):
        T=min(f/30,t[-1]); g=gi(T); H=qn(qi(T)); x=dict(zip(CHN,xi(T))); W=g-qr(H,cen); c.rot[f]=np.where(np.isin(np.arange(NB),list(UN))[:,None],rot,c.rot[f])
        for b in A3: c.rot[f,b]=slerp(rot[b],op[b],np.clip(x['o'],0,1))
        for b in A2: c.rot[f,b]=slerp(rot[b],op[b],np.clip(x['oi'],0,1))
        arm_to(c.sc,c.pos[f],c.rot[f],R0,'R',W,H,pole=(9,14,-13)); arm_to(c.sc,c.pos[f],c.rot[f],R0,'L',LW+[x['lx'],x['ly'],x['lz']],qm(eul(x['lw'],0,0),LQ),pole=(-9,14,-13))
        sp=ax(N_,x['spin']); p,q=PP[0]; pc=cen+PAL*x['out']; p=qr(sp,p-cen)+pc; q=qm(sp,q); L_=[(p,q)]
        for (C,u,(p0,q0_)),an,par in zip(HIN.get(k,[]),(x['a'],x['b']),(0,1)):
            d=ax(u,an); pq=L_[par]; pj=(qr(d,p0-C)+C)*s; L_.append((pq[0]+qr(pq[1],pj),qm(pq[1],qm(d,q0_))))
        for i,(p,q) in enumerate(L_): c.pp[f,i]=W+qr(H,p)+[0,0,x['lift']]; c.pr[f,i]=qm(H,q)
    return fair(c)
