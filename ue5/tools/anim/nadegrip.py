"""The hand round a grenade: the body is measured as a turned shape, and the fingers bend until they lie on it."""
from t1 import *
import t1,grip,pickle,gzip
ND=('he','flash','nade'); _nf=os.path.join(os.path.dirname(os.path.abspath(__file__)),'nades0.pkl.gz')
if not os.path.exists(_nf): pickle.dump({k:load(k) for k in ND},gzip.open(_nf,'wb'))
N0=pickle.load(gzip.open(_nf)); SZ=dict(he=.86,flash=.8,nade=.82); grip.SCALE.update(SZ)
def surf(k): v,n=knife(k); return v,n
v,n=surf('nade'); w,E=np.linalg.eigh(n.T@n)
def lathe(k):
    """axis through the body in the part's own space, and how thick it is along it"""
    v,n=surf(k); best=None
    for a in(E[:,0],E[:,1],E[:,2]):
        side=np.abs(n@a)<.35; X=np.stack([v[side]@u for u in(np.cross(a,[.3,.5,.8]),)],1)
        # lines along the normals of a turned shape all meet the axis: least squares for the point nearest to all of them
        P=np.eye(3)-a[None,:,None]*a[None,None,:]; q=v[side]; m=n[side]-np.outer(n[side]@a,a); m/=np.linalg.norm(m,axis=1,keepdims=True); A=np.eye(3)-m[:,:,None]*m[:,None,:]-np.outer(a,a); c=np.linalg.lstsq(A.sum(0)+np.outer(a,a)*len(q),np.einsum('nab,nb->a',A,q)+a*(q@a).sum(),rcond=None)[0]; e=np.median(np.linalg.norm(np.einsum('nab,nb->na',A,q-c),axis=1))
        if best is None or e<best[0]: best=(e,a,c)
    return best
class Round:
    def __init__(s,cen,axis,x,r): s.c=cen; s.a=axis; s.x=x; s.r=r
    def d(s,v):
        p=v-s.c; t=p@s.a; rho=np.linalg.norm(p-np.outer(t,s.a),axis=1); r=np.interp(t,s.x,s.r); out=np.maximum(np.maximum(s.x[0]-t,t-s.x[-1]),0); return np.where(out>0,np.hypot(out,np.maximum(rho-r,0)),rho-r)
if __name__=='__main__':
    for k in ND:
        e,a,c=lathe(k); v,n=surf(k); x=(v-c)@a; rho=np.linalg.norm(v-c-np.outer(x,a),axis=1); id_=N0[k]['idle']; P,Q,S=world(id_.sc,id_.pos[0],id_.rot[0]); q=qm(qc(Q[HB]),id_.pr[0,0]); p=qr(qc(Q[HB]),id_.pp[0,0]-P[HB]); aa=qr(q,a); cc=qr(q,c)+p
        print(k,'fit',round(e,3),'axis fwd/pal/acr',np.round([aa@FWD,aa@PAL,aa@ACR],2),'centre',np.round([cc@FWD,cc@PAL,cc@ACR],2),'along',x.min().round(1),x.max().round(1)); print('   ',[(round(b,1),round(float(np.median(rho[(x>b)&(x<b+1)])),2),round(float(rho[(x>b)&(x<b+1)].max()),2)) for b in np.arange(np.floor(x.min()),x.max())])
        t=id_ and N0[k]['throw']; print('   seen in throw',t.pv[:,0].astype(int),'lob',N0[k]['lob'].pv[:,0].astype(int))
