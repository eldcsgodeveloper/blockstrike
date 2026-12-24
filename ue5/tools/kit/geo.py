"""Small mesh kit in numpy. Browser space: metres, Y up, faces counter-clockwise. A part is (material, p, n, uv, col, idx)."""
import numpy as np, math
rnd=np.random.RandomState
class M:
    def __init__(s): s.L=[]
    def add(s,mat,p,n,uv,idx,col=None):
        p=np.asarray(p,'f4').reshape(-1,3); n=np.asarray(n,'f4').reshape(-1,3); n=n/np.maximum(np.linalg.norm(n,axis=1,keepdims=True),1e-9)
        c=np.ones((len(p),3),'f4') if col is None else np.broadcast_to(np.asarray(col,'f4'),(len(p),3)).copy()
        s.L.append([mat,p,n,np.asarray(uv,'f4').reshape(-1,2),c,np.asarray(idx,'u4').reshape(-1,3)]); return s
    def tf(s,R=None,t=(0,0,0),k=1.0,since=0):
        R=np.eye(3) if R is None else R
        for q in s.L[since:]: q[1]=(q[1]*np.asarray(k))@R.T+np.asarray(t,'f4'); q[2]=q[2]@R.T
        return s
    def put(s,o,R=None,t=(0,0,0),k=1.0):
        n=len(s.L); s.L+=[[q[0],q[1].copy(),q[2].copy(),q[3].copy(),q[4].copy(),q[5].copy()] for q in o.L]; return s.tf(R,t,k,n)
    def prims(s):
        by={}
        for q in s.L: by.setdefault(q[0],[]).append(q)
        out=[]
        for m,L in by.items():
            o=0; I=[]
            for q in L: I.append(q[5]+o); o+=len(q[1])
            out.append((m,np.vstack([q[1] for q in L]).astype('f4'),np.vstack([q[2] for q in L]).astype('f4'),np.vstack([q[3] for q in L]).astype('f4'),None,np.vstack([q[4] for q in L]),np.vstack(I).astype('u4')))
        return out
def ry(a): c,s=math.cos(a),math.sin(a); return np.array([[c,0,s],[0,1,0],[-s,0,c]])
def rx(a): c,s=math.cos(a),math.sin(a); return np.array([[1,0,0],[0,c,-s],[0,s,c]])
def rz(a): c,s=math.cos(a),math.sin(a); return np.array([[c,-s,0],[s,c,0],[0,0,1]])
def quad(m,mat,a,b,c,d,ts=2.,n=None,col=None):
    P=np.array([a,b,c,d],'f8'); N=np.cross(P[1]-P[0],P[2]-P[0]); N=N/max(np.linalg.norm(N),1e-9) if n is None else np.asarray(n)
    u=P[1]-P[0]; u=u/max(np.linalg.norm(u),1e-9); v=np.cross(N,u); m.add(mat,P,np.tile(N,(4,1)),np.stack([P@u/ts,-(P@v)/ts],1),[[0,1,2],[0,2,3]],col)
def box(m,mat,x0,y0,z0,x1,y1,z1,ts=2.,bev=.0,col=None,skip=''):
    """a box, its edges broken by a small bevel"""
    b=min(bev,(x1-x0)*.4,(y1-y0)*.4,(z1-z0)*.4)
    F={'+x':((x1,0),),'-x':(),'+y':(),'-y':(),'+z':(),'-z':()}
    X,Y,Z=(x0,x1),(y0,y1),(z0,z1)
    def P(sx,sy,sz,ax): # corner of the face that looks along ax, pulled in by the bevel
        q=[X[sx],Y[sy],Z[sz]]
        for i,(s,k) in enumerate(((sx,0),(sy,1),(sz,2))):
            if i!=ax: q[i]+=(b if s==0 else -b)
        return q
    fs={'+x':(0,[(1,0,1),(1,0,0),(1,1,0),(1,1,1)]),'-x':(0,[(0,0,0),(0,0,1),(0,1,1),(0,1,0)]),'+y':(1,[(0,1,1),(1,1,1),(1,1,0),(0,1,0)]),'-y':(1,[(0,0,0),(1,0,0),(1,0,1),(0,0,1)]),'+z':(2,[(0,0,1),(1,0,1),(1,1,1),(0,1,1)]),'-z':(2,[(1,0,0),(0,0,0),(0,1,0),(1,1,0)])}
    for k,(ax,c) in fs.items():
        if k not in skip.split(): quad(m,mat,*[P(*q,ax) for q in c],ts=ts,col=col)
    if b>0:
        for ax,(a1,a2) in ((0,(1,2)),(1,(0,2)),(2,(0,1))):   # the twelve edges
            for s1 in (0,1):
                for s2 in (0,1):
                    e=[]
                    for sa in (0,1):
                        for f in (a1,a2):
                            s=[0,0,0]; s[ax]=sa; s[a1]=s1; s[a2]=s2; p=P(*s,f); p[ax]=[X,Y,Z][ax][sa]+(b if sa==0 else -b); e.append(p)
                    a,bb,c,d=e[0],e[1],e[3],e[2]; ctr=np.zeros(3); ctr[a1]=1 if s1 else -1; ctr[a2]=1 if s2 else -1
                    N=np.cross(np.subtract(bb,a),np.subtract(c,a))
                    if N@ctr<0: a,bb,c,d=d,c,bb,a
                    quad(m,mat,a,bb,c,d,ts=ts,col=col)
def lathe(m,mat,prof,seg=24,ts=2.,sharp=(),a0=0.,a1=2*math.pi,col=None,flat=False):
    """turns a profile [(r,y)...] (bottom to top, outside) round Y"""
    pr=np.array(prof,'f8'); L=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(pr,axis=0),axis=1))])
    A=np.linspace(a0,a1,seg+1); R=pr[:,0].max()
    if flat:
        for i in range(len(pr)-1):
            for j in range(seg):
                a,b=A[j],A[j+1]; f=lambda r,y,t:(r*math.sin(t),y,r*math.cos(t)); (r0,y0),(r1,y1)=pr[i],pr[i+1]
                q=[f(r0,y0,a),f(r0,y0,b),f(r1,y1,b),f(r1,y1,a)]
                if r1<1e-6: m.add(mat,q[:3],np.tile(np.cross(np.subtract(q[1],q[0]),np.subtract(q[2],q[0])),(3,1)),[[a*R/ts,-L[i]/ts],[b*R/ts,-L[i]/ts],[(a+b)/2*R/ts,-L[i+1]/ts]],[[0,1,2]],col)
                elif r0<1e-6: m.add(mat,[q[0],q[2],q[3]],np.tile(np.cross(np.subtract(q[2],q[0]),np.subtract(q[3],q[0])),(3,1)),[[0,0],[b*R/ts,-L[i+1]/ts],[a*R/ts,-L[i+1]/ts]],[[0,1,2]],col)
                else: N=np.cross(np.subtract(q[1],q[0]),np.subtract(q[2],q[0])); m.add(mat,q,np.tile(N,(4,1)),[[a*R/ts,-L[i]/ts],[b*R/ts,-L[i]/ts],[b*R/ts,-L[i+1]/ts],[a*R/ts,-L[i+1]/ts]],[[0,1,2],[0,2,3]],col)
        return
    runs=[]; s=0
    for i in range(1,len(pr)-1):
        d0,d1=pr[i]-pr[i-1],pr[i+1]-pr[i]; ca=d0@d1/max(np.linalg.norm(d0)*np.linalg.norm(d1),1e-9)
        if ca<.75 or i in sharp: runs.append((s,i)); s=i
    runs.append((s,len(pr)-1))
    for s,e in runs:
        q=pr[s:e+1]; t=np.gradient(q,axis=0) if len(q)>2 else np.tile(q[-1]-q[0],(len(q),1)); nr,ny=t[:,1],-t[:,0]; k=len(q)
        P=np.array([[r*math.sin(a),y,r*math.cos(a)] for r,y in q for a in A]); N=np.array([[nr[i]*math.sin(a),ny[i],nr[i]*math.cos(a)] for i in range(k) for a in A])
        U=np.array([[a*R/ts,-L[s+i]/ts] for i in range(k) for a in A]); I=[]
        for i in range(k-1):
            for j in range(seg):
                a=i*(seg+1)+j; b=a+1; c=a+seg+2; d=a+seg+1
                if q[i][0]>1e-6: I.append([a,b,c])
                if q[i+1][0]>1e-6: I.append([a,c,d])
        m.add(mat,P,N,U,I,col)
def tube(m,mat,pts,r,seg=8,ts=1.,col=None):
    P=np.array(pts,'f8'); T=np.gradient(P,axis=0); V=[];N=[];U=[];L=0
    for i,(p,t) in enumerate(zip(P,T)):
        t=t/np.linalg.norm(t); up=np.array([0,1.,0]) if abs(t[1])<.95 else np.array([1.,0,0]); a=np.cross(up,t); a/=np.linalg.norm(a); b=np.cross(t,a)
        if i: L+=np.linalg.norm(P[i]-P[i-1])
        for j in range(seg+1):
            w=2*math.pi*j/seg; d=a*math.cos(w)+b*math.sin(w); V.append(p+d*r); N.append(d); U.append([j/seg*2*math.pi*r/ts,L/ts])
    I=[]
    for i in range(len(P)-1):
        for j in range(seg): a=i*(seg+1)+j; I+=[[a,a+1,a+seg+2],[a,a+seg+2,a+seg+1]]
    m.add(mat,V,N,U,I,col)
def grid(m,mat,f,nu,nv,uv=(1,1),two=True,col=None):
    """a sheet from f(u,v), smooth"""
    U,V=np.meshgrid(np.linspace(0,1,nu+1),np.linspace(0,1,nv+1)); P=np.array([[f(u,v) for u,v in zip(a,b)] for a,b in zip(U,V)]); du=np.gradient(P,axis=1); dv=np.gradient(P,axis=0); N=np.cross(du,dv); I=[]
    w=nu+1
    for j in range(nv):
        for i in range(nu): a=j*w+i; I+=[[a,a+1,a+w+1],[a,a+w+1,a+w]]
    m.add(mat,P,N,np.stack([U*uv[0],V*uv[1]],-1),I,col)
def arch(w,h,rise=None,n=14,pointed=True):
    """outline of an opening from the left foot over the top to the right foot, as (x,y)"""
    r=w/2; pts=[(-r,0)]; s=h-(rise or w*.62); ri=h-s
    for i in range(n+1):
        t=i/n; x=-r+2*r*t; k=abs(x)/r; y=s+ri*((1-k**1.75)**.62 if pointed else math.sqrt(max(0,1-k*k))); pts.append((x,y))
    return pts+[(r,0)]
def archwall(m,mat,w,h,ow,oh,t,z=0.,ts=2.,back=None,bmat=None,col=None):
    """a wall panel w x h centred on x, facing +z, with an arched opening t deep"""
    A=np.array(arch(ow,oh)); n=len(A); 
    # each outline point joins the panel's rim straight out
    rim=[]
    for i,(x,y) in enumerate(A):
        if i==0: rim.append((-w/2,0))
        elif i==n-1: rim.append((w/2,0))
        else:
            f=(i-1)/(n-3); 
            if f<.25: rim.append((-w/2,h*(f/.25)))
            elif f>.75: rim.append((w/2,h*((1-f)/.25)))
            else: rim.append((-w/2+w*(f-.25)/.5,h))
    P=[(*a,z) for a in A]+[(*b,z) for b in rim]; I=[]
    for i in range(n-1): I+=[[i,i+n+1,i+n],[i,i+1,i+n+1]]
    I=[[a,c,b] for a,b,c in I] if np.cross(np.subtract(P[I[0][1]],P[I[0][0]]),np.subtract(P[I[0][2]],P[I[0][0]]))[2]<0 else I
    P=np.array(P); II=[]
    for a,b,c in I:
        N=np.cross(P[b]-P[a],P[c]-P[a]); 
        if abs(N[2])>1e-9: II.append([a,b,c] if N[2]>0 else [a,c,b])
    m.add(mat,P,np.tile([0,0,1.],(len(P),1)),P[:,:2]*[1/ts,-1/ts],II,col)
    L=np.concatenate([[0],np.cumsum(np.linalg.norm(np.diff(A,axis=0),axis=1))])
    for i in range(n-1):
        a,b=A[i],A[i+1]; quad(m,mat,(*a,z),(*b,z),(*b,z-t),(*a,z-t),ts=ts,col=col)
    if back is not None:
        c=A.mean(0); P=np.array([(*c,z-t)]+[(*a,z-t) for a in A]); m.add(bmat or mat,P,np.tile([0,0,1.],(len(P),1)),P[:,:2]*[1/ts,-1/ts],[[0,i+2,i+1] for i in range(n-1)],back)
