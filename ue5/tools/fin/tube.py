"""Tube: a train of true size (2.9 m wide, not 6) standing at the platform edge, the platform brought out to meet it, a track bed as wide as a track"""
import numpy as np,json,cairocffi as cairo,cv2
from glb import *
from port import G
Z0,HW=21.57,1.45; X0,X1=16.0,68.0; EDGE=23.12; OPEN=[(22,26),(34,38),(44,48),(54,58)]; NORTH=[(34,38),(54,58)]; SHUT=[(28.9,30.5),(40.2,41.8),(62.0,63.6)]; JOIN=[(32.1,32.9),(50.6,51.4)]; LANE=[(.16,1.80),(2.20,3.84)]
OUT=[(1.30,.06),(1.385,.24),(1.43,.45),(1.45,.85),(1.447,1.2),(1.425,1.55),(1.38,1.85),(1.30,2.08),(1.17,2.26),(.97,2.41),(.68,2.53),(.35,2.59),(0,2.61)]
INN=[(1.30,.0),(1.325,.45),(1.335,.9),(1.325,1.3),(1.295,1.65),(1.235,1.9),(1.12,2.08),(.92,2.22),(.62,2.31),(.3,2.35),(0,2.355)]
def at(P,y): p=np.array(P); return float(np.interp(y,p[:,1],p[:,0]))
class M:
    def __init__(s): s.g={}
    def __getitem__(s,k): return s.g.setdefault(k,G())
    def q(s,m,P,out,N=None,uv=None):
        P=[np.asarray(p,'f8') for p in P]; n=np.cross(P[1]-P[0],P[3]-P[0]); n=n if np.linalg.norm(n)>1e-12 else np.cross(P[2]-P[1],P[3]-P[1]); f=np.dot(n,out)<0
        uv=uv or [(p[0]/1.0,(p[1]+p[2])/1.0) for p in P]; n=n/(np.linalg.norm(n)+1e-12)
        if f: P,uv,n=P[::-1],uv[::-1],-n; N=N[::-1] if N else None
        s[m].quad(*P,uv=uv,n=N or [n]*4)
    def box(s,m,lo,hi): s[m].box(lo,hi)
    def tube(s,m,a,b,d,k=10): s[m].beam(a,b,d,sides=k)
def nrm(P,i,sg,inn=False):
    a,b=np.array(P[max(i-1,0)]),np.array(P[min(i+1,len(P)-1)]); t=b-a; n=np.array([0,-t[0],t[1]]); n/=np.linalg.norm(n); n[2]=n[2]; v=np.array([0,abs(n[1]),n[2]]); v=np.array([0,-t[0]/np.hypot(*t),t[1]/np.hypot(*t)]); v[2]*=sg; return -v if inn else v
def skin(m,mat,P,xa,xb,ya,yb,sg,inn=False,e=0.):
    """a stretch of the side or roof between two heights"""
    ys=sorted({ya,yb,*[p[1] for p in P if ya<p[1]<yb]}); p=np.array(P)
    def nn(y): i=int(np.argmin(np.abs(p[:,1]-y))); return nrm(P,i,sg,inn)
    for a,b in zip(ys,ys[1:]):
        za,zb=Z0+sg*(at(P,a)+e),Z0+sg*(at(P,b)+e); o=nn((a+b)/2); m.q(mat,[(xa,a,za),(xb,a,za),(xb,b,zb),(xa,b,zb)],o,[nn(a),nn(a),nn(b),nn(b)])
def plate(m,mat,P,x0,x1,y0,y1,sg,e,r=.07,inn=False,uv=None,k=5):
    """a flush pane or panel with round corners that follows the side"""
    ys=[]; [ys.append(y0+r*(1-np.cos(a))) for a in np.linspace(0,np.pi/2,k)]; ys+=list(np.linspace(y0+r,y1-r,5)[1:-1]); [ys.append(y1-r*(1-np.cos(a))) for a in np.linspace(np.pi/2,0,k)]
    ys=sorted(set([round(v,5) for v in ys]+[p[1] for p in P if y0+1e-3<p[1]<y1-1e-3]))
    def ins(y): d=max(0,(y0+r)-y,y-(y1-r)); return r-np.sqrt(max(0,r*r-d*d))
    for a,b in zip(ys,ys[1:]):
        if b-a<1e-6: continue
        s=-1 if inn else 1; za,zb=Z0+sg*(at(P,a)+s*e),Z0+sg*(at(P,b)+s*e); ia,ib=ins(a),ins(b); Q=[(x0+ia,a,za),(x1-ia,a,za),(x1-ib,b,zb),(x0+ib,b,zb)]; f=(lambda p:(uv[0]+(uv[2]-uv[0])*((p[0]-x0)/(x1-x0) if sg*s<0 or True else 0),uv[3]+(uv[1]-uv[3])*(p[1]-y0)/(y1-y0))) if uv else None
        m.q(mat,Q,(0,.05,sg*s),uv=[f(p) for p in Q] if f else None)
def window(m,x0,x1,sg,inn=False,y0=.98,y1=1.74):
    P=INN if inn else OUT; plate(m,'M_tb_dark',P,x0,x1,y0,y1,sg,.004,.10,inn); plate(m,'M_tb_glass',P,x0+.035,x1-.035,y0+.035,y1-.035,sg,.008,.075,inn)
def leaf(m,x0,x1,sg,e,inn=False,yt=2.0,mat='M_tb_red'):
    P=INN if inn else OUT; plate(m,'M_tb_dark',P,x0,x1,.07,yt,sg,e,.03,inn); plate(m,mat,P,x0+.012,x1-.012,.09,yt-.02,sg,e+.004,.03,inn); window(m,x0+.13,x1-.13,sg,inn,.95,1.72) if not e else (plate(m,'M_tb_dark',P,x0+.11,x1-.11,.93,1.74,sg,e+.008,.09,inn),plate(m,'M_tb_glass',P,x0+.14,x1-.14,.96,1.71,sg,e+.012,.07,inn))
def spans(gaps,a=X0+1.6,b=X1-1.6):
    out=[]; x=a
    for g0,g1 in sorted(gaps):
        if g0>x: out.append((x,g0))
        x=max(x,g1)
    if x<b: out.append((x,b))
    return out
def train():
    m=M(); yt=2.02
    for sg,doors in((1,OPEN),(-1,NORTH)):
        ways=[(a+u,a+v) for a,_ in doors for u,v in LANE]
        for a,b in spans(ways+JOIN): skin(m,'M_tb_blue',OUT,a,b,.06,.45,sg); skin(m,'M_tb_white',OUT,a,b,.45,2.08,sg); plate(m,'M_tb_dark',OUT,a,b,.445,.46,sg,.002,.001)
        for a,b in spans(JOIN): skin(m,'M_tb_roof',OUT,a,b,2.08,2.61,sg)
        for a,b in ways:
            skin(m,'M_tb_white',OUT,a,b,yt,2.08,sg); skin(m,'M_tb_grey',INN,a,b,yt,2.08,sg,True)
            for x,o in((a,1),(b,-1)):   # the cheeks of the doorway
                Y=np.linspace(0,yt,9)
                for p,q in zip(Y,Y[1:]): m.q('M_tb_dark',[(x,p,Z0+sg*at(INN,p)),(x,p,Z0+sg*at(OUT,max(p,.06))),(x,q,Z0+sg*at(OUT,max(q,.06))),(x,q,Z0+sg*at(INN,q))],(o,0,0))
            m.q('M_tb_dark',[(a,yt,Z0+sg*at(INN,yt)),(b,yt,Z0+sg*at(INN,yt)),(b,yt,Z0+sg*at(OUT,yt)),(a,yt,Z0+sg*at(OUT,yt))],(0,-1,0)); m.box('M_tb_steel',(a,-.02,min(Z0+sg*1.29,Z0+sg*1.42)),(b,.016,max(Z0+sg*1.29,Z0+sg*1.42)))
            c=a if (a%1)<.5 else b; w=.80; q=(a-w-.02,a-.02) if (a-.16)%2==0 else (b+.02,b+w+.02); leaf(m,*q,sg,.028,mat='M_tb_red') if sg>0 else None
        if sg>0:
            for a,b in SHUT: c=(a+b)/2; leaf(m,a,c,sg,.0045); leaf(m,c,b,sg,.0045)
            gone=[(a-.95,b+.95) for a,b in OPEN]+[(a-.12,b+.12) for a,b in SHUT]+[(a-.15,b+.15) for a,b in JOIN]
            for a,b in spans(gone,X0+2.0,X1-2.0):
                n=max(1,round((b-a)/1.75)); w=(b-a)/n
                if b-a>.7: [window(m,a+w*i+.09,a+w*(i+1)-.09,sg) for i in range(n)]
        # inside: panels, windows, doors, the strip of maps and notices
        for a,b in spans(ways+JOIN): skin(m,'M_tb_grey',INN,a,b,0,2.08,sg,True); plate(m,'M_tb_dark',INN,a,b,.0,.10,sg,.004,.002,True)
        for a,b in spans(JOIN): skin(m,'M_tb_ceil',INN,a,b,2.08,2.355,sg,True); plate(m,'M_lamp_5',INN,a+.12,b-.12,2.245,2.300,sg,.010,.01,True); plate(m,'M_tb_steel',INN,a+.10,b-.10,2.235,2.31,sg,.005,.01,True)
        inner=SHUT+([d for d in OPEN if d not in NORTH] if sg<0 else [])
        for a,b in inner:
            for u,v in ([(a,b)] if b-a<2 else [(a+p,a+q) for p,q in LANE]): c=(u+v)/2; leaf(m,u,c,sg,.004,True); leaf(m,c,v,sg,.004,True)
        gone=[(a-.12,b+.12) for a,b in (doors+inner)]+[(a-.1,b+.1) for a,b in JOIN]; j=0
        for a,b in spans(gone,X0+2.05,X1-2.05):
            n=max(1,round((b-a)/1.75)); w=(b-a)/n
            for i in range(n):
                x=a+w*i
                if w>.7: window(m,x+.10,x+w-.10,sg,True,1.02,1.70)
                if w>.9: k=j%5; plate(m,'M_tb_print',INN,x+.10,x+w-.10,1.775,1.955,sg,.006,.012,True,uv=(0,0,1,.5) if k in(0,3) else [(0,.5,.5,1),(.5,.5,1,1),(0,.5,.5,1),(.5,.5,1,1),(0,.5,.5,1)][k]); j+=1
            seats(m,a+.10,b-.10,sg)
            for x in(a+.03,b-.03):   # screens at the doors and their poles
                z=sorted((Z0+sg*1.32,Z0+sg*(.80 if sg>0 else 1.14))); m.box('M_tb_grey',(x-.014,.0,z[0]),(x+.014,.82,z[1])); m.box('M_tb_glass',(x-.008,.82,z[0]),(x+.008,1.45,z[1])); m.tube('M_tb_pole',(x,0,Z0+sg*(.79 if sg>0 else 1.12)),(x,at([(q[1],q[0]) for q in INN[::-1]],0) if 0 else 2.24,Z0+sg*(.79 if sg>0 else 1.12)),.034)
        for a,b in spans(JOIN): m.tube('M_tb_pole',(a+.3,1.98,Z0+sg*.80),(b-.3,1.98,Z0+sg*.80),.034); [m.tube('M_tb_pole',(x,1.98,Z0+sg*.80),(x,2.27,Z0+sg*.80),.024,6) for x in np.arange(a+.4,b-.3,1.6)]
    for a,b in OPEN+SHUT:   # poles in the vestibules
        for x in ([a+2.0] if b-a>2 else [(a+b)/2]): m.tube('M_tb_pole',(x,0,Z0+.30),(x,2.35,Z0+.30),.036)
    # floor, with a pale edge at the doors
    m.q('M_rubber_tiles_1',[(X0+1.5,.012,Z0-1.31),(X1-1.5,.012,Z0-1.31),(X1-1.5,.012,Z0+1.31),(X0+1.5,.012,Z0+1.31)],(0,1,0),uv=[(X0/1.2,0),(X1/1.2,0),(X1/1.2,2.2),(X0/1.2,2.2)])
    for sg,doors in((1,OPEN),(-1,NORTH)):
        for a,b in doors: z=sorted((Z0+sg*1.12,Z0+sg*1.30)); m.q('M_plain_40',[(a+.1,.016,z[0]),(b-.1,.016,z[0]),(b-.1,.016,z[1]),(a+.1,.016,z[1])],(0,1,0))
    for a,b in JOIN:   # the bellows between two cars
        n=10
        for sg in(1,-1):
            for i in range(n):
                x,y=a+(b-a)*i/n,a+(b-a)*(i+1)/n; c=(x+y)/2
                for P,f,g_,inn in((OUT,.90,.95,False),(INN,.93,.88,True)):
                    Q=[(p[0]*1.0,p[1]) for p in P]
                    for p,q in zip(Q,Q[1:]):
                        for u,v,fu,fv in((x,c,f,g_),(c,y,g_,f)): S=lambda X,r,k:(X,max(r[1]*(1-(1-k)*.5),0),Z0+sg*r[0]*k); m.q('M_tb_dark',[S(u,p,fu),S(v,p,fv),S(v,q,fv),S(u,q,fu)],(0,(p[1]+q[1])*.2*(1 if not inn else -1),sg*(p[0]+.05)*(1 if not inn else -1)))
            for x,o in((a,1),(b,-1)):   # end of the car round the bellows
                for (p,q),(r,s) in zip(zip(OUT,OUT[1:]),zip(INN+[INN[-1]]*2,INN[1:]+[INN[-1]]*2)): pass
                R=lambda P,t:(lambda i:(np.interp(t,np.linspace(0,1,len(P)),[p[0] for p in P]),np.interp(t,np.linspace(0,1,len(P)),[p[1] for p in P])))(0)
                T=np.linspace(0,1,25)
                for t,u in zip(T,T[1:]): A,B,C_,D=R(OUT,t),R(OUT,u),R(INN,u),R(INN,t); k=.88; m.q('M_tb_white',[(x,A[1],Z0+sg*A[0]),(x,B[1],Z0+sg*B[0]),(x,C_[1]*(1-(1-k)*.5),Z0+sg*C_[0]*k),(x,D[1]*(1-(1-k)*.5),Z0+sg*D[0]*k)],(o,0,0)); m.q('M_tb_grey',[(x-o*.004,A[1],Z0+sg*A[0]),(x-o*.004,B[1],Z0+sg*B[0]),(x-o*.004,C_[1]*(1-(1-k)*.5),Z0+sg*C_[0]*k),(x-o*.004,D[1]*(1-(1-k)*.5),Z0+sg*D[0]*k)],(-o,0,0))
        m.box('M_tb_steel',(a-.12,.0,Z0-1.0),(b+.12,.018,Z0+1.0))
    for xe,o in((X0,-1),(X1,1)): cab(m,xe,o)
    return m
def seats(m,a,b,sg):
    n=int((b-a)/.50); 
    if n<1: return
    w=(b-a)/n; S=[(.86,.10),(.85,.36),(.83,.43),(.88,.455),(1.14,.42),(1.20,.45),(1.245,.70),(1.265,.92),(1.285,.955),(1.32,.955)] if sg>0 else [(1.27,.42),(1.21,.44),(1.195,.50),(1.20,.88),(1.215,.93),(1.30,.95)]
    m.box('M_tb_dark',(a,.10,min(Z0+sg*.93,Z0+sg*1.31)),(b,.36,max(Z0+sg*.93,Z0+sg*1.31))) if sg>0 else None
    for i in range(n):
        x0,x1=a+w*i+.008,a+w*(i+1)-.008; v=0; s0=1 if sg>0 else 0
        for k in range(s0,len(S)-1):
            p,q=S[k],S[k+1]; d=np.hypot(q[0]-p[0],q[1]-p[1]); t=np.array([0,q[1]-p[1],sg*(q[0]-p[0])]); o=np.array([0,sg*t[2],-sg*t[1]]); 
            def nn(j): c,e=S[max(j-1,s0)],S[min(j+1,len(S)-1)]; r=np.array([0,(e[0]-c[0]),-sg*(e[1]-c[1])]); return r/np.linalg.norm(r)
            m.q('M_tb_seat',[(x0,p[1],Z0+sg*p[0]),(x1,p[1],Z0+sg*p[0]),(x1,q[1],Z0+sg*q[0]),(x0,q[1],Z0+sg*q[0])],nn(k)+nn(k+1),[nn(k),nn(k),nn(k+1),nn(k+1)],uv=[(x0*2,v*2),(x1*2,v*2),(x1*2,(v+d)*2),(x0*2,(v+d)*2)]); v+=d
        for x,oo in((x0,-1),(x1,1)):
            for k in range(s0,len(S)-1): p,q=S[k],S[k+1]; m.q('M_tb_seat',[(x,p[1],Z0+sg*p[0]),(x,q[1],Z0+sg*q[0]),(x,q[1],Z0+sg*1.31),(x,p[1],Z0+sg*1.31)],(oo,0,0))
        if sg>0 and i%2==0 and i: z=sorted((Z0+sg*.90,Z0+sg*1.24)); m.box('M_tb_dark',(x0-.03,.62,z[0]),(x0+.014,.66,z[1])); m.box('M_tb_dark',(x0-.022,.43,z[0]+.02),(x0+.006,.62,z[0]+.06))
def cab(m,xe,o):
    """the end of the train: sides that draw in, a raked face with a wide screen"""
    L=1.6; xi=xe-o*L; N=10; shr=lambda s:1-.115*s**2.6; low=lambda y,s:y*(1-.055*s**2.4*(y/2.6)**1.5); rake=lambda y:.30*max(0,(y-.9)/1.7)**1.6+.10*max(0,(.5-y)/.5)**1.5; bul=lambda z:.20*(abs(z)/1.3)**2.6
    def P(s,r,sg): 
        y=low(r[1],s); z=r[0]*shr(s); return np.array([xi+o*(L-rake(y)-bul(z))*s,y,Z0+sg*z])
    S=np.linspace(0,1,N+1); F=[OUT[0]]+[tuple(np.array(a)+(np.array(b)-np.array(a))*t) for a,b in zip(OUT,OUT[1:]) for t in(.5,1)]
    for sg in(1,-1):
        for s,t in zip(S,S[1:]):
            for i,(p,q) in enumerate(zip(F,F[1:])):
                y=(p[1]+q[1])/2; mat='M_tb_blue' if y<.45 else 'M_tb_white' if y<2.08 else 'M_tb_roof'; Q=[P(s,p,sg),P(t,p,sg),P(t,q,sg),P(s,q,sg)]
                def nn(s_,r,j): c,e=F[max(j-1,0)],F[min(j+1,len(F)-1)]; tv=P(s_,e,sg)-P(s_,c,sg); xv=P(min(1,s_+.03),r,sg)-P(max(0,s_-.03),r,sg); n=np.cross(tv,xv); n*=np.sign(np.dot(n,(0,.3 if r[1]>2 else 0,sg*(r[0]+.02)))+1e-9); return n/np.linalg.norm(n)
                m.q(mat,Q,(0,(p[1]-1.2)*.4 if y>2 else 0,sg*(p[0]+q[0]+.02)),[nn(s,p,i),nn(t,p,i),nn(t,q,i+1),nn(s,q,i+1)])
    fx=lambda y,z,e=0: xe-o*(rake(y)+bul(z))+o*e
    zw=lambda y: at([(p[0]*shr(1),low(p[1],1)) for p in OUT],y); top=low(2.61,1)-1e-3
    def face(mat,y0,y1,zf,e,r=0.,ny=14,nz=14,uv=None):
        Y=np.linspace(y0,y1,ny+1) if not r else np.array(sorted([y0+r*(1-np.cos(a)) for a in np.linspace(0,np.pi/2,6)]+list(np.linspace(y0+r,y1-r,8)[1:-1])+[y1-r*(1-np.cos(a)) for a in np.linspace(0,np.pi/2,6)]))
        def w(y): d=max(0,y0+r-y,y-(y1-r)) if r else 0; return zf(y)-(r-np.sqrt(max(0,r*r-d*d)) if r else 0)
        for a,b in zip(Y,Y[1:]):
            if b-a<1e-6: continue
            for i in range(nz):
                u,v=-1+2*i/nz,-1+2*(i+1)/nz; Q=[(fx(a,w(a)*u,e),a,Z0+w(a)*u),(fx(a,w(a)*v,e),a,Z0+w(a)*v),(fx(b,w(b)*v,e),b,Z0+w(b)*v),(fx(b,w(b)*u,e),b,Z0+w(b)*u)]
                def nn(y,z): h=.01; dy=(fx(y+h,z)-fx(y-h,z))/(2*h); dz=(fx(y,z+h)-fx(y,z-h))/(2*h); n=np.array([1,-dy,-dz])*o; return n/np.linalg.norm(n)
                U=[(uv[0]+(uv[2]-uv[0])*(.5-o*(q[2]-Z0)/(2*zf(q[1]))),uv[3]+(uv[1]-uv[3])*(q[1]-y0)/(y1-y0)) for q in Q] if uv else None
                m.q(mat,Q,(o,0,0),[nn(a,w(a)*u),nn(a,w(a)*v),nn(b,w(b)*v),nn(b,w(b)*u)],uv=U)
    face('M_tb_white',.40,top,zw,0,ny=24); face('M_tb_blue',.06,.40,zw,0,ny=4); face('M_tb_red',.40,.98,lambda y:zw(y)-.012,.004,ny=8); face('M_tb_dark',1.10,2.10,lambda y:min(1.10,zw(y)-.07),.006,.12); face('M_tb_glass',1.13,2.07,lambda y:min(1.07,zw(y)-.10),.012,.10); face('M_tb_print',2.13,2.27,lambda y:.40,.008,.02,uv=(.02,.03,.48,.13)); 
    for z in(-1,1): face('M_tb_dark',.055,.30,lambda y:.16,.02,.03) if z<0 else None
    for sg in(-1,1):
        for y,z,d,mat in((.70,.86,.085,'M_lamp_5'),(.70,.66,.062,'M_tb_lampr')):
            A=np.linspace(0,2*np.pi,21); c=(fx(y,z,.022),y,Z0+sg*z)
            for a,b in zip(A,A[1:]):
                f=lambda t,k,e:(fx(y+np.sin(t)*k,z+np.cos(t)*k,e),y+np.sin(t)*k,Z0+sg*(z+np.cos(t)*k)); m.q('M_tb_steel',[f(a,d*1.28,.006),f(b,d*1.28,.006),f(b,d,.03),f(a,d,.03)],(o,0,0)); m.q(mat,[c,f(a,d,.022),f(b,d,.022),c],(o,0,0))
        m.tube('M_tb_dark',(fx(1.16,sg*.45,.03),1.16,Z0+sg*.45),(fx(1.72,sg*.10,.03),1.72,Z0+sg*.10),.022,6)
    for z in(-.36,.36):   # the way out through the front
        Y=np.linspace(.10,1.10,8)
        for a,b in zip(Y,Y[1:]): m.q('M_tb_dark',[(fx(a,z,.007),a,Z0+z-.007),(fx(a,z,.007),a,Z0+z+.007),(fx(b,z,.007),b,Z0+z+.007),(fx(b,z,.007),b,Z0+z-.007)],(o,0,0))
    m.box('M_tb_dark',(min(xe-o*.5,xe+o*.18),.12,Z0-.14),(max(xe-o*.5,xe+o*.18),.36,Z0+.14))
    # the wall behind the driver
    x=xi-o*.38; T=np.linspace(0,1,21)
    for sg in(1,-1):
        for t,u in zip(T,T[1:]): f=lambda t:(np.interp(t,np.linspace(0,1,len(INN)),[p[0] for p in INN]),np.interp(t,np.linspace(0,1,len(INN)),[p[1] for p in INN])); A,B=f(t),f(u); m.q('M_tb_grey',[(x,A[1],Z0),(x,A[1],Z0+sg*A[0]),(x,B[1],Z0+sg*B[0]),(x,B[1],Z0)],(-o,0,0))
    s=sorted((x-o*.012,x)); m.box('M_tb_dark',(s[0],.03,Z0-.36),(s[1],1.96,Z0+.36)); s=sorted((x-o*.018,x)); m.box('M_tb_blue',(s[0],.05,Z0-.34),(s[1],1.94,Z0+.34)); s=sorted((x-o*.024,x)); m.box('M_tb_glass',(s[0],1.2,Z0-.2),(s[1],1.7,Z0+.2)); s=sorted((x-o*.05,x)); m.box('M_tb_steel',(s[0],.98,Z0+.24),(s[1],1.02,Z0+.31))
def prints():
    O='/home/claude/ue/fin/out/'; W,H=2048,512; s=cairo.ImageSurface(cairo.FORMAT_ARGB32,W,H); c=cairo.Context(s); c.set_source_rgb(.93,.93,.90); c.paint(); c.select_font_face('DejaVu Sans',0,1)
    ST=['Kiln Hill','Saltgate','Block Street','Foundry Lane','Tannery Row','Old Quay','Lantern Yard','Copper Mews','Weir End','Northfield']; c.set_source_rgb(.10,.24,.52); c.rectangle(0,0,W,30); c.fill(); c.set_source_rgb(.72,.08,.09); c.set_line_width(20); c.move_to(70,150); c.line_to(W-70,150); c.stroke()
    for i,n in enumerate(ST):
        x=90+i*(W-180)/9; c.set_source_rgb(.72,.08,.09); c.rectangle(x-7,128 if i%2 else 150,14,22); c.fill(); c.set_source_rgb(.08,.08,.10); c.set_font_size(27); e=c.text_extents(n); c.move_to(min(max(x-e[2]/2,14),W-e[2]-14),112 if i%2 else 206); c.show_text(n)
        if n=='Block Street': c.arc(x,150,17,0,7); c.set_source_rgb(1,1,1); c.fill_preserve(); c.set_source_rgb(0,0,0); c.set_line_width(6); c.stroke()
    for i,(bg,fg,a,b) in enumerate((((.09,.20,.24),(.95,.80,.42),'NIGHT MARKET','Lantern Yard, every Friday'),((.86,.62,.20),(.12,.09,.07),'MIND YOUR BAGS','Report anything left behind'))):
        x=i*1024; c.set_source_rgb(*bg); c.rectangle(x,256,1024,256); c.fill(); c.set_source_rgb(*fg); c.set_font_size(92); e=c.text_extents(a); c.move_to(x+512-e[2]/2,390); c.show_text(a); c.set_font_size(40); e=c.text_extents(b); c.move_to(x+512-e[2]/2,455); c.show_text(b)
    a=np.frombuffer(s.get_data(),'u1').reshape(H,W,4)[...,:3].copy(); a[256:512,0:0]=0; cv2.imwrite(O+'tb_print.png',a)
    n=512; yy,xx=np.mgrid[0:n,0:n]; r=np.random.default_rng(4); im=np.zeros((n,n,3),'f4'); im[:]=(.18,.075,.045)   # moquette, blue-green-red blocks in b,g,r
    cv=(im*255).astype('u1').copy()
    for j in range(8):
        for i in range(8):
            x,y=i*64,j*64; k=(i*3+j*5)%7; col=[(70,46,28),(36,30,120),(112,78,30),(60,120,150),(84,50,30),(40,34,96),(120,96,60)][k]; cv2.rectangle(cv,(x+6,y+10+(i%2)*14),(x+58,y+24+(i%2)*14),col,-1); cv2.rectangle(cv,(x+26,y+2),(x+38,y+60),[(96,60,34),(44,38,130),(58,112,140)][(i+j)%3],-1)
    f=cv.astype('f4')*(.78+.34*r.random((n,n,1),'f4'))*(1-.10*((xx+yy)%4==0))[...,None]; cv2.imwrite(O+'tb_seat.png',np.clip(cv2.GaussianBlur(f,(0,0),.6),0,255).astype('u1'))
def shell(ms):
    """the station round it"""
    fl={}; out=[]; cnt=0
    for n,P in ms:
        for p in P:
            mat,A,I=p; V=A['POSITION'][0]; T=I.reshape(-1,3); 
            if mat in('M_plain_40','M_plain_41'):   # the lines go where the edge goes
                k=(V[:,2]>25.95)&(V[:,2]<26.9); V[k,2]+=EDGE-26.0
            Q=V[T]; c=Q.mean(1); inz=(c[:,2]>20.06)&(c[:,2]<25.97); tr=inz&(c[:,0]>15.8)&(c[:,0]<68.2); kill=tr&(c[:,1]<3.6); flat=(np.ptp(Q[:,:,1],axis=1)<1e-4)&(c[:,1]<.02)
            if mat not in fl and flat.any():   # how this floor's picture lies: u and v from x and z
                i=np.where(flat)[0][0]; U=A['TEXCOORD_0'][0][T[i]]; B=np.c_[V[T[i]][:,[0,2]],np.ones(3)]; fl[mat]=np.linalg.solve(B.astype('f8'),U.astype('f8'))
            if mat=='M_gravel_stones_1': kill|=inz
            if mat in('M_plain_38','M_rusty_metal_04_1','M_dark_wooden_planks_1'):
                k=(V[:,2]>21.5)&(V[:,2]<24.6); V[k,2]+=Z0-23.0
                kill&=False
            if mat=='M_plain_34':   # mouths of the tunnel: as wide as the track
                k=(V[:,2]>19.9)&(V[:,2]<26.1); V[k,2]=20+(V[k,2]-20)*(EDGE-20)/6; kill&=False
            cnt+=kill.sum(); p[2]=T[~kill].ravel()
            if flat.any(): z=c[flat]; k=(z[:,2]>26.9)&(z[:,2]<33); fl.setdefault('plat',{}); fl['plat'][mat]=fl['plat'].get(mat,0)+int(k.sum())
    plat=max(fl['plat'],key=fl['plat'].get); print('gone',cnt,'platform is',plat); g=M()
    def ground(mat,x0,x1,z0,z1,y=0.):
        f=fl[mat]; n=int(round((x1-x0)/2))
        for i in range(n): a,b=x0+2*i,x0+2*i+2; Q=[(a,y,z0),(b,y,z0),(b,y,z1),(a,y,z1)]; g.q(mat,Q,(0,1,0),uv=[tuple(np.array([q[0],q[2],1])@f) for q in Q])
    ground('M_gravel_stones_1',2,86,20,EDGE,-.004); ground(plat,2,86,EDGE,26)
    for x,o in((2.,1),(86.,-1)):   # the wall beside the mouth of the tunnel
        for mat,y0,y1 in(('M_long_white_tiles_2',0,.9),('M_long_white_tiles_1',.9,4.2)): Q=[(x+o*.002,y0,EDGE),(x+o*.002,y0,26),(x+o*.002,y1,26),(x+o*.002,y1,EDGE)]; g.q(mat,Q,(o,0,0),uv=[(q[2]/2,-q[1]/2) for q in Q])
    return g
def build():
    ms,_=read(I2+'W_tube_0.glb'); g=shell(ms); t=train(); out=[m for m in ms]; k=0
    for s,name in((g,'a'),(t,'b')):
        for mat,q in s.g.items(): out.append([f'W_tube_{90+k}_0_0',[q.prim(mat)]]); k+=1
    print('train',sum(len(q.I)//3 for q in t.g.values())); return out,t,g
def data():
    f='/home/claude/ue/BlockStrikeUE/Content/Data/Maps/tube.json'; src='/home/claude/ue/Import2/Data/Maps/tube.json'; d=json.load(open(f)); W=44; g=[list(r) for r in d['grid']]; o=[r[:] for r in g]
    if d['props'].get('P_carside') is None: raise SystemExit('done before')
    s=[list(d['surf'][z*W:z*W+W]) for z in range(30)]
    for x in range(8,34):
        g[10][x]=o[11][x]; g[11][x]=o[10][x] if x not in(8,33) else 'R'; g[12][x]='.'
        for z,r in((10,11),(11,10)):
            c=o[r][x]; h=2.9 if g[z][x]=='R' else 0.; d['height'][z*W+x]=h; d['ceil'][z*W+x]=4.2 if h else 2.35
        d['height'][12*W+x]=0.; d['ceil'][12*W+x]=4.2; s[10][x]=s[11][x]; s[11][x]='c'; s[12][x]=s[13][10]
    for x in list(range(1,8))+list(range(34,43)): g[12][x]='.'; s[12][x]=s[13][10]
    d['grid']=[''.join(r) for r in g]; d['surf']=''.join(''.join(r) for r in s)
    b=np.array(d['boxes']).reshape(-1,6); old=(b[:,2]>=19.95)&(b[:,5]<=26.05)&(b[:,0]>=15.9)&(b[:,3]<=68.1); print('boxes out',old.sum()); b=b[~old].tolist(); zi,zo=Z0+1.29,Z0+1.47; ni,no=Z0-1.29,Z0-1.47
    b+=[[X0,0,no,X0+1.98,2.62,zo],[X1-1.98,0,no,X1,2.62,zo]]
    for sg,doors in((1,OPEN),(-1,NORTH)):
        for a,c in spans([(x+u,x+v) for x,_ in doors for u,v in LANE],X0+1.98,X1-1.98): b.append([a,0,zi,c,2.62,zo] if sg>0 else [a,0,no,c,2.62,ni])
    gone=[(a-.12,c+.12) for a,c in OPEN+SHUT]+[(a-.1,c+.1) for a,c in JOIN]
    for a,c in spans(gone,X0+2.05,X1-2.05): b.append([a,0,Z0+.84,c,.45,zi])
    d['boxes']=[round(v,3) for r in b for v in r]; [d['props'].pop(k) for k in('P_carside','P_cab')]
    for x in(20.,30.,41.,52.,63.): d['lamps']+=[x,2.22,Z0]
    fl={n:v for n,v in d['shell']}; d['shell']=[[n[0],fl.get(n[0],0)] for n in build()[0] if sum(len(p[2]) for p in n[1])]; json.dump(d,open(f,'w'),separators=(',',':')); print('\n'.join(d['grid'][8:14]))
if __name__=='__main__':
    prints(); o,t,g=build(); write('/home/claude/ue/fin/out/W_tube_0.glb',o)
