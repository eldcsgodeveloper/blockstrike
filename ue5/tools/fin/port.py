"""the harbour behind the walls: ship-to-shore cranes of lattice and tube, and a loaded ship. metres, y up. Same places as the old box ones"""
import numpy as np
from glb import *
class G:
    def __init__(s): s.P=[];s.N=[];s.U=[];s.C=[];s.I=[];s.n=0
    def quad(s,a,b,c,d,uv=None,col=(1,1,1),n=None):
        a,b,c,d=[np.asarray(v,'f8') for v in(a,b,c,d)]; m=np.cross(b-a,d-a); m=m/(np.linalg.norm(m)+1e-9) if n is None else n
        uv=uv or [(0,0),(np.linalg.norm(b-a)/3,0),(np.linalg.norm(b-a)/3,np.linalg.norm(d-a)/3),(0,np.linalg.norm(d-a)/3)]
        s.P+=[a,b,c,d]; s.N+=[m]*4 if n is None else list(n); s.U+=uv; s.C+=[(*col,1)]*4; k=s.n; s.I+=[k,k+1,k+2,k,k+2,k+3]; s.n+=4
    def box(s,lo,hi,col=(1,1,1),uv=None):
        x,y,z=lo; X,Y,Z=hi
        for q in (((x,y,Z),(X,y,Z),(X,Y,Z),(x,Y,Z)),((X,y,z),(x,y,z),(x,Y,z),(X,Y,z)),((X,y,Z),(X,y,z),(X,Y,z),(X,Y,Z)),((x,y,z),(x,y,Z),(x,Y,Z),(x,Y,z)),((x,Y,Z),(X,Y,Z),(X,Y,z),(x,Y,z)),((x,y,z),(X,y,z),(X,y,Z),(x,y,Z))): s.quad(*q,col=col,uv=uv(q) if uv else None)
    def beam(s,a,b,w,h=None,sides=4,col=(1,1,1),caps=True):
        a,b=np.asarray(a,'f8'),np.asarray(b,'f8'); h=h or w; d=b-a; L=np.linalg.norm(d); d/=L; r=np.cross(d,(0,1,0)) if abs(d[1])<.95 else np.cross(d,(1,0,0)); r/=np.linalg.norm(r); u=np.cross(r,d)
        if sides==4: K=[(-w/2,-h/2),(w/2,-h/2),(w/2,h/2),(-w/2,h/2)]
        else: t=np.arange(sides)*2*np.pi/sides; K=[(w/2*np.cos(v),w/2*np.sin(v)) for v in t]
        E=[r*p+u*q for p,q in K]; m=len(E)
        for i in range(m):
            e,f=E[i],E[(i+1)%m]; nn=None if sides==4 else [e/np.linalg.norm(e),f/np.linalg.norm(f),f/np.linalg.norm(f),e/np.linalg.norm(e)]; s.quad(a+f,a+e,b+e,b+f,col=col,n=None if nn is None else [nn[1],nn[0],nn[0],nn[1]])
        if caps and sides==4: s.quad(b+E[0],b+E[1],b+E[2],b+E[3],col=col); s.quad(a+E[1],a+E[0],a+E[3],a+E[2],col=col)
    def truss(s,a,b,w,h,bay,t=.28,r=.14):
        """a box lattice from a to b"""
        a,b=np.asarray(a,'f8'),np.asarray(b,'f8'); d=b-a; L=np.linalg.norm(d); d/=L; q=np.cross(d,(0,1,0)); q/=np.linalg.norm(q); u=np.cross(q,d); n=max(1,round(L/bay)); C=[q*w/2*i+u*h/2*j for i,j in((-1,-1),(1,-1),(1,1),(-1,1))]
        for c in C: s.beam(a+c,b+c,t)
        for k in range(n+1):
            p=a+d*L*k/n
            for i in range(4): s.beam(p+C[i],p+C[(i+1)%4],r,caps=False)
            if k<n:
                p2=a+d*L*(k+1)/n
                for i in range(4): x,y=(C[i],C[(i+1)%4]) if (k+i)%2 else (C[(i+1)%4],C[i]); s.beam(p+x,p2+y,r,caps=False)
    def prim(s,m): return [m,{'POSITION':(np.array(s.P,'f4'),False),'NORMAL':(np.array(s.N,'f4'),False),'TEXCOORD_0':(np.array(s.U,'f4'),False),'COLOR_0':(np.array(s.C,'f4'),False)},np.array(s.I)]
def crane(at,along,up,L,W):
    """at: the middle between its legs; along: unit direction the boom points, over the water; up: does the boom stand raised"""
    S,wh=G(),G(); f=np.array([along[0],0,along[1]],'f8'); q=np.array([-along[1],0,along[0]],'f8'); o=np.array([at[0],0,at[1]],'f8'); p=lambda x,y,z:o+f*x+q*z+np.array((0,y,0)); T=34; hx,hz=6,8
    for z in(-hz,hz):
        S.beam(p(-hx,1.6,z),p(hx,1.6,z),1.0,1.2); S.beam(p(-hx,13,z),p(hx,13,z),.9,1.3)
        for x in(-hx,hx): S.beam(p(x,1.2,z),p(x,T,z),1.05,1.25); wh.beam(p(x-1.6,.5,z),p(x+1.6,.5,z),.8,.9)
        S.beam(p(-hx,14,z),p(hx,T-1,z),.55,sides=8); S.beam(p(-hx,12.5,z),p(0,2,z),.4,sides=8); S.beam(p(hx,12.5,z),p(0,2,z),.4,sides=8)
        S.beam(p(-hx-1,T,z),p(hx+1,T,z),1.0,1.6); S.beam(p(hx,T,z),p(hx-1.5,T+15,z*.28),.75,.9); S.beam(p(-hx,T,z),p(hx-1.5,T+15,z*.28),.5,sides=8)
    for x in(-hx,hx): S.beam(p(x,13,-hz),p(x,13,hz),.9,1.3); S.beam(p(x,T,-hz),p(x,T,hz),1.1,1.8)
    S.beam(p(-hx,14,-hz),p(-hx,T-2,0),.4,sides=8); S.beam(p(-hx,14,hz),p(-hx,T-2,0),.4,sides=8); S.beam(p(hx-1.5,T+15,-2.6),p(hx-1.5,T+15,2.6),.8)
    # the bridge over the quay and the boom: two lattice girders, tied, with a walkway each side
    back=-L*.32; by=T+1.9; tip=L*.68; hg=hx+3; ang=np.radians(72 if up else 0); B=lambda x,y,z: p(hg+(x-hg)*np.cos(ang)-(y-by)*np.sin(ang),by+(x-hg)*np.sin(ang)+(y-by)*np.cos(ang),z) if x>hg else p(x,y,z)
    for z in(-1.9,1.9):
        S.truss(p(back,by,z),p(hg,by,z),.9,2.1,2.6); S.truss(B(hg+.01,by,z),B(tip,by,z),.9,2.1,2.6)
    for x in np.arange(back,tip,5.2): S.beam(B(x,by+1,-1.9),B(x,by+1,1.9),.3)
    for z in(-3.1,3.1):
        for a_,b_ in((back,hg),(hg+.01,tip)):
            S.beam(B(a_,by-1.0,z*.9),B(b_,by-1.0,z*.9),.8,.07); S.beam(B(a_,by+.1,z),B(b_,by+.1,z),.07,caps=False); S.beam(B(a_,by-.45,z),B(b_,by-.45,z),.06,caps=False)
        for x in np.arange(back,tip,2.6): S.beam(B(x,by-1,z),B(x,by+.1,z),.06,caps=False)
    ap=p(hx-1.5,T+15,0)
    for z in(-1.9,1.9):
        for x in(tip*.55,tip*.93): S.beam(ap+q*z,B(x,by+1.1,z),.22,sides=6)
        S.beam(ap+q*z,p(back+2,by+1.1,z),.24,sides=6)
    # machinery house, trolley, cabin, ropes and spreader
    h=lambda x0,x1,y0,y1,z0,z1,g: [g.quad(*[p(*c) for c in k]) for k in (((x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)),((x1,y0,z0),(x0,y0,z0),(x0,y1,z0),(x1,y1,z0)),((x1,y0,z1),(x1,y0,z0),(x1,y1,z0),(x1,y1,z1)),((x0,y0,z0),(x0,y0,z1),(x0,y1,z1),(x0,y1,z0)),((x0,y1,z1),(x1,y1,z1),(x1,y1,z0),(x0,y1,z0)),((x0,y0,z0),(x1,y0,z0),(x1,y0,z1),(x0,y0,z1)))]
    mx=back+3; h(mx,mx+9,by+1.3,by+5.2,-3,3,wh); h(mx-.25,mx+9.25,by+5.2,by+5.45,-3.3,3.3,S)
    for x in np.arange(mx+.9,mx+9,1.2): S.beam(p(x,by+1.3,3.04),p(x,by+5.2,3.04),.09,caps=False); S.beam(p(x,by+1.3,-3.04),p(x,by+5.2,-3.04),.09,caps=False)
    tx=-1.5 if up else tip*.42; h(tx-2.2,tx+2.2,by-1.9,by-1.35,-2.4,2.4,S); h(tx+2.4,tx+4.4,by-4.3,by-1.9,-.9,.9,wh); lamp=G(); h(tx+4.41,tx+4.45,by-3.6,by-2.4,-.75,.75,lamp); sp=16 if up else 13
    for x in(-1.6,1.6):
        for z in(-1.,1.): S.beam(p(tx+x,by-1.9,z),p(tx+x*.55,sp+1,z*.6),.06,caps=False)
    S.beam(p(tx,sp+.6,-6.1),p(tx,sp+.6,6.1),.8,.55); S.beam(p(tx-1.2,sp,-6),p(tx+1.2,sp,-6),.4); S.beam(p(tx-1.2,sp,6),p(tx+1.2,sp,6),.4)
    # stairs that turn up one leg
    y=1.8; k=0
    while y<T-2.6: a_,b_=(-hx-.9,-hx-3.7) if k%2 else (-hx-3.7,-hx-.9); z=hz+(.45 if k%2 else -.45); S.beam(p(a_,y,z),p(b_,y+2.7,z),.75,.14); S.beam(p(a_,y+1.05,z),p(b_,y+3.75,z),.06,caps=False); S.beam(p(b_-.5,y+2.7,hz),p(b_+.5,y+2.7,hz),1.7,.09); S.beam(p(-hx-3.7,y,hz+.9),p(-hx-3.7,y+2.7,hz+.9),.10,caps=False); y+=2.7;k+=1
    for x in np.arange(back+4,tip,11): c=B(x,by-1.35,0); S.beam(c-q*.4,c+q*.4,.3,.2); c=c-np.array((0,.14,0)); lamp.quad(c-f*.2-q*.35,c+f*.2-q*.35,c+f*.2+q*.35,c-f*.2+q*.35)
    return S,wh,lamp
def ship():
    hull,boot,wh,lit,dark,box=G(),G(),G(),G(),G(),G(); x0,x1,zc,b=-34.,116.,98.,13.; keel,wl,dk=-6.,-1.5,8.   # bow at x0
    def hw(t,y): u=np.clip(t/.23,0,1); full=u**(.42+.55*np.clip((dk-y)/(dk-wl),0,1)); st=np.clip((1-t)/.05,0,1); return b*full*(.86+.14*st**.5)*(1-.10*np.clip((wl-y)/4.5,0,1))
    sheer=lambda t: dk+3.4*np.clip(1-t/.16,0,1)**1.4; X=lambda t,y: x0+(x1-x0)*t-(7*(1-t/.06)*np.clip((y-wl)/10,0,1) if t<.06 else 0)
    ts=np.r_[np.linspace(0,.25,22),np.linspace(.29,.94,14),np.linspace(.96,1,4)]
    for s in(-1,1):
        for i in range(len(ts)-1):
            t,u=ts[i],ts[i+1]
            for g,ya,yb,n in((boot,keel,wl,2),(hull,wl,None,5)):
                for k in range(n):
                    f=lambda T,q: (lambda y:(X(T,y),y,zc+s*hw(T,y)))(ya+((yb if yb is not None else sheer(T)+1.1)-ya)*q); P=[f(t,k/n),f(u,k/n),f(u,(k+1)/n),f(t,(k+1)/n)]; g.quad(*(P if s>0 else [P[1],P[0],P[3],P[2]]))
    for y0,y1,g in((keel,wl,boot),(wl,dk+1.1,hull)): g.quad((x1,y0,zc+hw(1,y0)),(x1,y0,zc-hw(1,y0)),(x1,y1,zc-hw(1,y1)),(x1,y1,zc+hw(1,y1)))
    for i in range(len(ts)-1): t,u=ts[i],ts[i+1]; dark.quad((X(t,dk),sheer(t),zc+hw(t,dk)),(X(u,dk),sheer(u),zc+hw(u,dk)),(X(u,dk),sheer(u),zc-hw(u,dk)),(X(t,dk),sheer(t),zc-hw(t,dk)))
    # cargo: bays of forty-footers in ten rows, heaped unevenly
    R=np.random.default_rng(12); PAL=[(.23,.045,.026),(.36,.10,.035),(.045,.075,.14),(.10,.13,.155),(.05,.12,.085),(.42,.39,.32),(.30,.045,.04),(.20,.21,.21),(.44,.24,.06)]; x=-13.; bay=0
    while x<84:
        base=[2,3,4,4,3,4,3,2][bay%8]
        for r in range(10):
            z=zc-12.2+r*2.47; n=max(1,base+int(R.choice([-1,0,0,0,1]))); 
            if abs(z+1.2-zc)+1.3>hw((x-x0)/(x1-x0),dk): continue
            y=dk+.45; two=R.random()<.3
            for k in range(n):
                H=2.9 if R.random()<.45 else 2.59
                for a,e in(((0,6.06),(6.13,12.19)) if two else ((0,12.19),)):
                    c=np.array(PAL[R.choice(9,p=[.2,.12,.14,.13,.07,.12,.09,.07,.06])])*R.uniform(.75,1.15); o=R.random(); j=R.normal(0,.025); W=e-a
                    def uv(q,o=o,W=W): d=np.ptp(np.array(q),axis=0); w=max(d[0],d[2]) if d[1]>0 else d[0]; w/=4.1; return [(o,1),(o+w,1),(o+w,0),(o,0)]
                    box.box((x+a,y,z+j),(x+e,y+H,z+2.42+j),tuple(c),uv)
                y+=H+.03
        for z in(zc-12.6,zc+12.6):   # lashing bridge at the end of each bay
            wh.beam((x+12.75,dk,z),(x+12.75,dk+8.2,z),.3)
        for y in(dk+2.7,dk+5.4,dk+8.1): wh.beam((x+12.75,y,zc-12.7),(x+12.75,y,zc+12.7),.55,.12); wh.beam((x+12.45,y+1,zc-12.7),(x+12.45,y+1,zc+12.7),.06,caps=False)
        for z in np.arange(zc-10,zc+11,4.9): wh.beam((x+12.75,dk,z),(x+12.75,dk+8.1,z),.16,caps=False)
        x+=13.45; bay+=1
    # the house: decks that step in, rails, lit windows, a bridge with wings, mast and funnel
    X0,X1=90.,103.; y=dk
    for k in range(6):
        ins=.25*k; a,c,z0,z1=X0+ins,X1-ins*.5,zc-11.4+ins*1.4,zc+11.4-ins*1.4; wh.box((a,y,z0),(c,y+2.75,z1)); wh.box((a-1.1,y+2.75,z0-1.1),(c+1.6,y+2.93,z1+1.1))
        for P in(((a-1.05,z0-1.05),(c+1.55,z0-1.05)),((a-1.05,z1+1.05),(c+1.55,z1+1.05)),((a-1.05,z0-1.05),(a-1.05,z1+1.05))):
            A,Bb=np.array((P[0][0],0,P[0][1])),np.array((P[1][0],0,P[1][1])); 
            for e in(.4,.75,1.1): wh.beam(A+(0,y+2.93+e,0),Bb+(0,y+2.93+e,0),.05,caps=False)
            for t in np.linspace(0,1,9): p=A+(Bb-A)*t; wh.beam(p+(0,y+2.93,0),p+(0,y+4.03,0),.06,caps=False)
        for s,zz in((-1,z0),(1,z1)):
            for x in np.arange(a+1.2,c-1,1.85): g=lit if R.random()<.45 else dark; w=.36; q=[(x-w,y+1.15,zz+s*.03),(x+w,y+1.15,zz+s*.03),(x+w,y+1.95,zz+s*.03),(x-w,y+1.95,zz+s*.03)]; g.quad(*(q if s>0 else q[::-1]))
        for z in np.arange(z0+1.3,z1-1,2.1): g=lit if R.random()<.4 else dark; w=.38; g.quad((a-.03,y+1.15,z-w),(a-.03,y+1.15,z+w),(a-.03,y+1.95,z+w),(a-.03,y+1.95,z-w))
        y+=2.93
    wh.box((X0+1,y,zc-13.4),(X0+6,y+1.15,zc+13.4)); dark.box((X0+1.12,y+1.15,zc-13.25),(X0+5.9,y+2.15,zc+13.25)); wh.box((X0+.6,y+2.15,zc-13.7),(X0+6.5,y+2.5,zc+13.7))
    for z in np.arange(zc-13.3,zc+13.4,1.33): wh.beam((X0+1.05,y+1.1,z),(X0+1.05,y+2.2,z),.12,caps=False)
    m=y+2.5; wh.beam((X0+4,m,zc),(X0+4,m+7,zc),.5,sides=8); wh.beam((X0+4,m+3,zc-2.2),(X0+4,m+3,zc+2.2),.16); wh.beam((X0+4,m+5,zc-1.4),(X0+4,m+5,zc+1.4),.14); wh.beam((X0+3.4,m+3.5,zc-1.6),(X0+3.4,m+3.5,zc+1.6),.24,.3)
    for z in(-6,6.5): wh.beam((X0+4,m,zc+z),(X0+4,m+3.2,zc+z),.09,sides=6)
    hull.box((104,dk,zc-4),(111,dk+15,zc+4)); dark.box((104.3,dk+15,zc-3.6),(110.6,dk+15.7,zc+3.6))
    for z in(-2,0,2): dark.beam((107.5+z*.6,dk+15,zc+z),(108.2+z*.6,dk+18,zc+z),.7,sides=10)
    for s in(-1,1):   # lifeboats in their davits
        z=zc+s*13.1; wh.beam((94,dk+7.2,z),(101,dk+7.2,z),1.9,sides=10)
        for x in(94.4,100.6): wh.beam((x,dk+6,zc+s*11),(x,dk+10,z),.25); wh.beam((x,dk+10,z),(x,dk+7.6,z),.07,caps=False)
        lit.quad(*[(X0+.9,y+.2,zc+s*12-.3),(X0+.9,y+.2,zc+s*12+.3),(X0+.9,y+.6,zc+s*12+.3),(X0+.9,y+.6,zc+s*12-.3)])
    wh.beam((-27,dk+3,zc),(-27,dk+12,zc),.3,sides=8)
    return hull,boot,wh,lit,dark,box
def build():
    out=[]; C=[((4,-40),(0,-1),False,72),((54,-46),(0,-1),False,72),((128,22),(1,0),True,70),((134,62),(1,0),False,70)]
    for i,(a,d,u,L) in enumerate(C):
        for k,(g,m) in enumerate(zip(crane(a,d,u,L,16),('M_crane','M_shipwhite','M_lamp_5'))): out.append([f'W_harbor_night_9{k}_{i}_0',[g.prim(m)]])
    for k,(g,m) in enumerate(zip(ship(),('M_shiphull','M_shipboot','M_shipwhite','M_lamp_5','M_shipdark','M_plain_54'))): out.append([f'W_harbor_night_9{k+3}_9_0',[g.prim(m)]])
    print('port',sum(len(m[1][0][2])//3 for m in out),'triangles'); return out
