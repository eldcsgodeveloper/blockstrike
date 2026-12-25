"""The right thumb lies along the gun instead of through it (and the AK's trigger finger stays in the guard). Reads and rewrites the clips in place; from ue/vm_before."""
import sys,shutil; sys.path.insert(0,'/home/claude/ue/anim')
import kit; from kit import *
from scipy.optimize import minimize
B='/home/claude/ue/vm_before/'; MZ=json.load(open(UE+'BlockStrikeUE/Content/Data/muzzles.json')); T=[BI['RightHandThumb%d'%i] for i in(1,2,3)]; X=[BI['RightHandIndex%d'%i] for i in(1,2,3)]
def side_field(k,c,sd,h,cell=.12,R=9):
    """how far out the gun's near side reaches, seen square on"""
    up=np.array([0,0,1.]); up-=sd*(up@sd); up/=np.linalg.norm(up); fw=np.cross(sd,up); n=int(2*R/cell); F=np.full((n,n),-99.)
    for i,L in enumerate(gun(k)):
        if c.pv[0,i]<.5: continue
        for gv,gn,gf,col in L:
            v=qr(c.pr[0,i],gv)+c.pp[0,i]-h; t=v[gf]; s=np.stack([t@fw,t@up,t@sd],-1); ok=(np.abs(s[:,:,0]).min(1)<R)&(np.abs(s[:,:,1]).min(1)<R)
            for a,b,d in s[ok]:
                e1,e2=b-a,d-a; m=min(120,int(np.linalg.norm(e1[:2])/cell*1.6)+2); l=min(120,int(np.linalg.norm(e2[:2])/cell*1.6)+2); u,w=np.meshgrid(np.linspace(0,1,m),np.linspace(0,1,l)); g=u+w<=1.0001; p=a+u[g][:,None]*e1+w[g][:,None]*e2
                x=((p[:,0]+R)/cell).astype(int); y=((p[:,1]+R)/cell).astype(int); g=(x>=0)&(x<n)&(y>=0)&(y<n); np.maximum.at(F,(y[g],x[g]),p[g,2])
    return lambda v:(lambda q:np.where((np.abs(q[:,0])<R-.2)&(np.abs(q[:,1])<R-.2),F[((q[:,1]+R)/cell).astype(int).clip(0,n-1),((q[:,0]+R)/cell).astype(int).clip(0,n-1)],-99)-q[:,2])(np.stack([(v-h)@fw,(v-h)@up,(v-h)@sd],-1))
V,N,I,J,W,ib,mp=arm('T'); wt=np.zeros(len(V))
for i,b in enumerate(mp):
    if b in T[1:] or b==BI['RightHandThumb4']: wt+=(W*(J==i)).sum(1)
sel=wt>.5; iw=sum((W*(J==i)).sum(1) for i,b in enumerate(mp) if b in X+[BI['RightHandIndex4']])>.5
from scipy.spatial import cKDTree
def fit(k):
    c=load(k)['idle']; sd=qr(c.pr[0,0],np.array(MZ[k]['fp'][9:12])); sd/=np.linalg.norm(sd); P,Q,S=world(c.sc,c.pos[0],c.rot[0]); sd=sd if (P[BI['RightHand']]-c.pp[0,0])@sd>0 or sd[0]>0 else -sd; sd=sd*np.sign(sd[0]) ; h=P[T[1]]; deep=side_field(k,c,sd,h)
    base=c.rot[0].copy()
    def pose(x):
        r=base.copy(); r[T[0]]=qm(base[T[0]],eulr(x[:3])); r[T[1]]=qm(base[T[1]],eulr([x[3],x[4],0])); r[T[2]]=qm(base[T[2]],eulr([x[5],x[6],0])); return r
    def cost(x):
        v,_,_=skin('T',*world(c.sc,c.pos[0],pose(x))); d=deep(v[sel]); inn=np.clip(d+.03,0,3); inn=np.where(d>20,0,inn); nd=cKDTree(v[iw]).query(v[sel])[0].min(); gap=np.clip(-d,0,3); gap=gap[d>-50]; gap=gap*(gap>.05); return 2.5*np.clip(.5-nd,0,1)+(inn**2).mean()*60+inn.max()*1.2+ (.45*np.median(gap) if len(gap)>12 else .8)+(np.asarray(x)**2).sum()*.00035
    best=None
    for s in ([0]*7,[0,20,0,0,0,0,0],[0,-20,0,0,0,0,0],[20,0,0,0,0,0,0],[-20,0,0,0,0,0,0],[0,0,20,0,0,0,0],[0,0,-20,0,0,0,0]):
        r=minimize(cost,s,method='Powell',options=dict(maxiter=6,maxfev=500,xtol=.5,ftol=1e-3),bounds=[(-40,40)]*3+[(-30,30)]*4)
        if best is None or r.fun<best.fun: best=r
    v,_,_=skin('T',*world(c.sc,c.pos[0],base)); d0=deep(v[sel]); v,_,_=skin('T',*world(c.sc,c.pos[0],pose(best.x))); d1=deep(v[sel]); f=lambda d:round(float(np.where(d>20,0,d).clip(0).max()),2); print(k,'deepest',f(d0),'->',f(d1),best.x.round(0),round(best.fun,2),flush=True); return base,pose(best.x)
def eulr(a): return qm(ax([0,0,1],a[2]),qm(ax([0,1,0],a[1]),ax([1,0,0],a[0])))
def run(ks,extra={}):
    for k in ks:
        shutil.copy(B+k+'.bin',D+k+'.bin'); IX[k]['clips']=json.load(open(B+'index.json'))[k]['clips']; O=load(k); base,new=fit(k); js=list(T)
        if k in extra:
            for b,a in zip(X,extra[k]): new[b]=qm(base[b],eulr(a)); js.append(b)
        for nm,c in O.items():
            for b in js:
                d=np.abs((c.rot[:,b]*base[b]).sum(-1)).clip(0,1); an=np.degrees(2*np.arccos(d)); w=np.clip(1-(an-2)/22,0,1)[:,None]; w=w*w*(3-2*w); rel=qm(qc(base[b]),new[b]); full=qm(c.rot[:,b],np.broadcast_to(rel,(c.F,4))); c.rot[:,b]=np.stack([slerp(a_,b_,float(q)) for a_,b_,q in zip(c.rot[:,b],full,w[:,0])])
        save(k,O)
if __name__=='__main__': run(sys.argv[1:] or ['ak','m4','deagle','g3','g36','awp','r700'],dict(ak=[(16,0,-20),(8,0,-16),(0,0,0)]))
