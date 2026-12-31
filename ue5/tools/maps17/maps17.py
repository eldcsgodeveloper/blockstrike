"""1.17.0: opens passages in the shells of four maps and adds heavens, ladders, long structures, cubbies and boosts.
python3 maps17/maps17.py [map...]   reads plans/base/<map>.json and the current shells, writes maps17/out/X17_<map>.glb and Content/Data/Maps/<map>.json"""
import json,sys,os,math,copy,numpy as np
R='/home/claude/ue/'; sys.path[:0]=[R+'fin',R+'kit']; os.chdir(R)
from glb import read,write
from geo import *
_box=box
def box(m,mat,x0,y0,z0,x1,y1,z1,ts=2.,bev=.0,col=None,skip=''):
    if mat=='M_K_steel' and col is None: col=(.42,.41,.38)
    if ROOF and mat=='M_K_stone': mat='M_rustic_stone_wall_02_2'; col=(1.05,1.02,.98)
    _box(m,mat,x0,y0,z0,x1,y1,z1,ts,bev,col,skip)
ROOF=False
SHELL=dict(souk=['Import6/Meshes/W_souk_0.glb'],storm=['Import6/Meshes/W_storm_0.glb'],foundry=['fin/out/W_foundry_0.glb'],hanok=['Import2/Meshes/W_hanok_0.glb','Import2/Meshes/W_hanok_1.glb'])
TOP=2.7; DECK=2.4; HIGH=2.5
P=dict(
 souk=dict(wall='M_K_plaster',trim='M_K_wood',deck='M_weathered_planks_1',step='M_K_stone',lad='M_K_wood',
  open=[(41,11,41,12),(2,24,2,25)], long=[('stall',33,10,36,10),('wall',8,21,8,24)], up=[(35,5,39,6)], ramp=[(33,5,34,5,1)], ladder=[(40,6,-1,0)], boost=[(8,25)], ways=[], hold=dict(A=[((36,6),(35,12)),((39,6),(34,13))])),
 storm=dict(wall='M_K_plaster',trim='M_K_wood',deck='M_weathered_planks_1',step='M_K_stone',lad='M_K_wood',
  open=[(35,27,38,28),(37,18,38,26),(40,11,40,12),(1,14,1,15)], long=[('mud',33,8,33,14),('truck',5,13,7,13)], up=[(10,8,12,9)], ramp=[(8,8,9,8,1)], ladder=[(11,10,0,-1)], boost=[(33,15)],
  ways=[('A',[(36,27),(38,23),(38,18)])], hold=dict(B=[((10,9),(8,16)),((12,9),(11,15))])),
 foundry=dict(wall='M_K_concrete',trim='M_K_steel',deck='M_K_steel',step='M_K_concrete',lad='M_K_steel',
  open=[(38,15,38,16),(19,2,20,2),(34,30,34,31)], long=[('casting',22,7,26,7),('ladle',25,28,29,28),('screen',36,15,36,16)], up=[(29,3,30,5)], ramp=[(31,5,32,5,-1)], ladder=[(29,6,0,-1)], boost=[(24,28)],
  ways=[], hold=dict(A=[((29,5),(20,8)),((30,5),(21,10))],mid=[((38,15),(27,16)),((39,16),(30,17))])),
 hanok=dict(wall='M_K_stone',trim='M_dark_wooden_planks_5',deck='M_dark_wooden_planks_5',step='M_K_stone',lad='M_dark_wooden_planks_5',
  open=[(30,22,31,26),(41,13,41,14),(2,18,2,19)], long=[('pavilion',33,14,35,15),('hall',8,14,8,18)], up=[(38,9,40,10),(10,11,11,11)], ramp=[(36,9,37,9,1)], ladder=[(39,11,0,-1),(10,12,0,-1)], boost=[],
  ways=[('A',[(30,27),(30,23),(30,20)])], hold=dict(A=[((38,10),(33,18)),((40,10),(37,18))])),
)
LONG=dict(stall=.92,wall=.5,mud=.5,truck=.96,casting=.8,ladle=.9,screen=.09,pavilion=1.,hall=.5)   # half the thickness
def cells(L): return [(x,y) for a in L for y in range(a[1],a[3]+1) for x in range(a[0],a[2]+1)]
def clip(P,A,lo,hi):
    """one triangle less a box: the pieces outside. P 3x3, A list of 3xk"""
    out=[]; V=[np.concatenate([P[i]]+[a[i] for a in A]) for i in range(3)]
    for ax in range(3):
        for s,b in ((1,lo[ax]),(-1,hi[ax])):
            f=[s*(b-v[ax]) for v in V]; O=[];I=[]      # f>0: outside of this plane
            n=len(V)
            for i in range(n):
                a,c=V[i],V[(i+1)%n]; fa,fc=f[i],f[(i+1)%n]
                (O if fa>0 else I).append(a)
                if (fa>0)!=(fc>0): m=a+(c-a)*(fa/(fa-fc)); O.append(m); I.append(m)
            if len(O)>2: out.append(O)
            V=I
            if len(V)<3: return out
    return out
def cut(ms,boxes,tint):
    done=[]
    for n,prims in ms:
        new=[]; hit=False
        for m,A,I in prims:
            T=I.reshape(-1,3); X=A['POSITION'][0].astype('f8'); q=X[T]; mn,mx=q.min(1),q.max(1); keys=[k for k in A if k!='POSITION']; NY=A['NORMAL'][0][T][:,:,1].mean(1)
            flat=(mx[:,1]<.06)
            sel=np.zeros(len(T),bool)
            for lo,hi in boxes: sel|=((mx>np.array(lo)+1e-4)&(mn<np.array(hi)-1e-4)).all(1)
            sel&=~flat
            if not sel.any(): new.append([m,A,I]); continue
            hit=True; keep=T[~sel]; V=[];D=[]
            for t in T[sel]:
                polys=[[np.concatenate([X[i]]+[A[k][0][i].astype('f8') for k in keys]) for i in t]]
                for lo,hi in boxes:
                    nx=[]
                    for p in polys:
                        for j in range(1,len(p)-1):
                            tri=np.array([p[0],p[j],p[j+1]]); a,b=tri[:,:3].min(0),tri[:,:3].max(0)
                            if (b>np.array(lo)+1e-4).all() and (a<np.array(hi)-1e-4).all(): nx+=clip(tri[:,:3],[tri[:,3:]],lo,hi)
                            else: nx.append(list(tri))
                    polys=nx
                for p in polys:
                    for j in range(1,len(p)-1): V+=[p[0],p[j],p[j+1]]
                ar=float(np.linalg.norm(np.cross(X[t[1]]-X[t[0]],X[t[2]]-X[t[0]])))/2; tint[m]=tint.get(m,0)+ar*(abs(A['NORMAL'][0][t[0]][1])<.3)
            # the cut ones get corners of their own
            V=np.array(V).reshape(-1,3+sum(A[k][0].shape[1] for k in keys)); B={'POSITION':(np.vstack([A['POSITION'][0],V[:,:3].astype('f4')]),False)}; o=3
            for k in keys: w=A[k][0].shape[1]; B[k]=(np.vstack([A[k][0],V[:,o:o+w].astype(A[k][0].dtype)]),A[k][1]); o+=w
            J=np.concatenate([keep.reshape(-1),np.arange(len(V))+len(X)]).astype('u4')
            u,inv=np.unique(J,return_inverse=True); new.append([m,{k:(a[u],q2) for k,(a,q2) in B.items()},inv.astype('u4')])
        if hit: done.append([n,new])
    return done
def prims(m): return [[a,{'POSITION':(p,False),'NORMAL':(n,False),'TEXCOORD_0':(u,False),'COLOR_0':(np.hstack([c,np.ones((len(c),1),'f4')]).astype('f4'),False)},i.reshape(-1)] for a,p,n,u,_,c,i in m.prims()]
def ladder(m,c,x,z,dx,dz,h):
    """on the face between this square and the raised one"""
    cx,cz=x*2+1+dx*.9,z*2+1+dz*.9; sx,sz=abs(dz),abs(dx)
    for s in (-.26,.26): box(m,c['lad'],cx+sx*s-.035,0,cz+sz*s-.035,cx+sx*s+.035,h+.95,cz+sz*s+.035,1.,.008)
    y=.3
    while y<h+.05: tube(m,c['lad'],[(cx-sx*.25,y,cz-sz*.25),(cx+sx*.25,y,cz+sz*.25)],.02,6); y+=.3
def tileroof(m,x0,z0,x1,z1,y,rise,over,along):
    """a low tiled roof, ridge along x (or z), its eaves turned up a little"""
    x0-=over;x1+=over;z0-=over;z1+=over
    for s in (-1,1):
        def f(u,v):
            k=1-v; e=rise*(k**1.35)+.10*(abs(2*u-1)**4)*v
            if along: return (x0+(x1-x0)*(u if s>0 else 1-u),y+e,(z0+z1)/2+s*(z1-z0)/2*v)
            return ((x0+x1)/2+s*(x1-x0)/2*v,y+e,z0+(z1-z0)*(1-u if s>0 else u))
        n=len(m.L); L=(x1-x0) if along else (z1-z0); grid(m,'M_plain_79',f,14,6,(L/1.2,1.)); q=m.L[n]
        if q[2][:,1].mean()<0: q[2]*=-1
        a,b,c=q[1][q[5][0]]; 
        if np.cross(b-a,c-a)[1]<0: q[5]=q[5][:,::-1]
        # the round tiles
        cnt=int(L/.3)
        for i in range(cnt+1): u=i/cnt; tube(m,'M_plain_79',[np.add(f(u,v),(0,.03,0)) for v in np.linspace(0,1,5)],.045,6)
    if along: tube(m,'M_plain_79',[(x0+.05,y+rise+.06,(z0+z1)/2),((x0+x1)/2,y+rise+.03,(z0+z1)/2),(x1-.05,y+rise+.06,(z0+z1)/2)],.11,8)
    else: tube(m,'M_plain_79',[((x0+x1)/2,y+rise+.06,z0+.05),((x0+x1)/2,y+rise+.03,(z0+z1)/2),((x0+x1)/2,y+rise+.06,z1-.05)],.11,8)
    # under the eaves
    box(m,'M_dark_wooden_planks_5',x0+.12,y-.10,z0+.12,x1-.12,y+.02,z1-.12,2.,.02)
def build(kind,m,x0,z0,x1,z1,rs):
    """x0.. in metres, the full squares; along: the long way"""
    al=(x1-x0)>=(z1-z0); t=LONG[kind]; cx,cz=(x0+x1)/2,(z0+z1)/2
    if kind=='pavilion': a,b,c,d=x0+.15,x1-.15,z0+.15,z1-.15
    elif al: a,b,c,d=x0+.06,x1-.06,cz-t,cz+t
    else: a,b,c,d=cx-t,cx+t,z0+.06,z1-.06
    L=(b-a) if al else (d-c); at=lambda s,w,y: (a+s,y,cz+w) if al else (cx+w,y,c+s)      # along, across, up
    def bx(mat,s0,s1,w0,w1,y0,y1,ts=2.,bev=.02,col=None):
        p,q=at(s0,w0,y0),at(s1,w1,y1); box(m,mat,min(p[0],q[0]),y0,min(p[2],q[2]),max(p[0],q[0]),y1,max(p[2],q[2]),ts,bev,col)
    solid=[(a,0,c,b,HIGH,d)]
    if kind=='stall':
        bx('M_K_plaster',0,L,-t+.08,t-.08,0,2.3,2.,.03,(.92,.84,.70)); bx('M_K_stone',0,L,-t,t,0,.45,2.,.03)
        for i in range(5): s=min(max(i*L/4,.09),L-.09); [bx('M_K_wood',s-.08,s+.08,w-.05,w+.05,0,2.42,1.) for w in (-t+.03,t-.03)]
        for i in range(4):   # shutters
            s=(i+.5)*L/4
            for w in (-1,1): bx('M_weathered_planks_1',s-.62,s+.62,w*(t-.07)-.03,w*(t-.07)+.03,.95,1.95,1.5,.01); bx('M_K_wood',s-.75,s+.75,w*(t+.0)-.05,w*(t+.0)+.05,.84,.95,1.)
        for w in (-1,1):   # the cloth over both sides
            f=lambda u,v,w=w: tuple(np.add(at(u*L,w*(.0+v*(t+.45)),2.62-.38*v-.07*math.sin(u*math.pi*4)**2*v),(0,0,0)))
            n=len(m.L); grid(m,'M_K_cloth',f,24,5,(L/2,1.),col=(.70,.30,.14) if w>0 else (.72,.62,.42)); q=m.L[n]
            if q[2][:,1].mean()<0: q[2]*=-1
            aa,bb,cc=q[1][q[5][0]]
            if np.cross(bb-aa,cc-aa)[1]<0: q[5]=q[5][:,::-1]
            m.add(q[0],q[1]-[0,.012,0],-q[2],q[3],q[5][:,::-1],q[4])
        bx('M_K_wood',0,L,-.06,.06,2.5,2.62,1.)
    elif kind in('wall','mud'):
        col=(.90,.80,.64) if kind=='wall' else (.80,.66,.48)
        gaps=[] if kind=='wall' else [(L*.28,.34),(L*.68,.34)]     # two holes to look through
        s=0.
        for g,w in gaps+[(L,0)]:
            e=g-w; bx('M_K_plaster',s,e,-t,t,0,2.36,2.,.05,col)
            if w: bx('M_K_plaster',g-w,g+w,-t,t,0,1.25,2.,.03,col); bx('M_K_plaster',g-w,g+w,-t,t,1.78,2.36,2.,.03,col); bx('M_K_wood',g-w-.12,g+w+.12,-t-.03,t+.03,1.78,1.88,1.)
            s=g+w
        bx('M_K_stone',0,L,-t-.05,t+.05,0,.38,2.,.04)
        k=int(L/.8)
        for i in range(k):
            h=2.5+rs.uniform(-.06,.05) if kind=='wall' else 2.5+rs.uniform(-.13,.12)
            bx('M_K_plaster' if kind=='mud' else 'M_K_stone',i*L/k,(i+1)*L/k,-t-.03,t+.03,2.34,h,2.,.05,col if kind=='mud' else None)
    elif kind=='truck':
        g=(.30,.34,.24)
        bx('M_K_steel',.1,L-.1,-.5,.5,.55,.75,2.,.02,(.12,.12,.12))
        cab=[(L-1.78,.7),(L-1.78,2.12),(L-1.70,2.24),(L-1.5,2.30),(L-.95,2.28),(L-.80,2.18),(L-.58,1.52),(L-.52,1.46),(L-.16,1.38),(L-.05,1.26),(L-.03,.7)]
        for i in range(len(cab)-1):
            (s0,y0),(s1,y1)=cab[i],cab[i+1]; q=[at(s0,.9,y0),at(s1,.9,y1),at(s1,-.9,y1),at(s0,-.9,y0)]; glass=i==5; N=np.cross(np.subtract(q[1],q[0]),np.subtract(q[2],q[0])); o=np.subtract(np.mean(q,0),at(L-.95,0,1.3)); q=q if N@o>0 else q[::-1]; quad(m,'M_K_dark' if glass else 'M_K_smooth',*q,ts=2.,col=None if glass else g)
        for w in (-.9,.9):
            P0=np.array([at(a_,w,b_) for a_,b_ in cab]); cc=np.array(at(L-1.,w,1.3)); V=np.vstack([[cc],P0]); nn=np.array(at(0,1 if w>0 else -1,0))-np.array(at(0,0,0)); I_=[[0,i+1,i+2] for i in range(len(cab)-1)]+[[0,len(cab),1]]
            I_=[t if np.cross(V[t[1]]-V[t[0]],V[t[2]]-V[t[0]])@nn>0 else t[::-1] for t in I_]; m.add('M_K_smooth',V,np.tile(nn,(len(V),1)),V[:,[0 if al else 2,1]]/2,I_,g)
            tube(m,'M_K_smooth',[at(a_,w,b_) for a_,b_ in cab],.03,8,1.,g)
            for s_ in (.8,1.75,L-.75): o=M(); lathe(o,'M_K_smooth',[(.50,-.17),(.53,-.17),(.55,0),(.53,.17),(.50,.17)],18,1.,(),0,math.pi,g); m.put(o,(rx(math.pi/2)@ry(math.pi/2) if al else rz(math.pi/2)),at(s_,w*.84,.5))
            tube(m,'M_K_steel',[at(L-.78,w*1.0,1.55),at(L-.70,w*1.12,1.62),at(L-.70,w*1.12,1.95)],.015,6,1.,(.2,.2,.2)); bx('M_K_dark',L-.74,L-.70,w*1.12-.07,w*1.12+.07,1.66,1.98,1.,.01)
        bx('M_K_dark',L-.04,L-.015,-.42,.42,.8,1.22,1.,.01)
        for k_ in range(7): bx('M_K_steel',L-.03,L+.0,-.4+k_*.13,-.37+k_*.13,.8,1.22,1.,0,(.2,.2,.18))
        tube(m,'M_K_steel',[at(L-1.9,.8,.7),at(L-1.9,.8,2.55)],.05,8,1.,(.25,.2,.17)); bx('M_K_steel',L-.08,L,-.9,.9,.5,.72,2.,.03,(.2,.2,.2))
        for w in (-1,1): bx('M_K_dark',L-1.5,L-.85,w*.925-.01,w*.925+.01,1.45,2.02,2.,.0); bx('M_K_brass',L-.07,L-.03,w*.62-.1,w*.62+.1,1.,1.2,1.,.02)
        bx('M_K_wood',0,L-1.85,-.94,.94,.8,1.35,1.5,.03,(.55,.6,.45))
        n=len(m.L); arc=[(-.92,1.3),(-.915,1.9),(-.87,2.12),(-.74,2.30),(-.52,2.42),(-.25,2.49),(0,2.51),(.25,2.49),(.52,2.42),(.74,2.30),(.87,2.12),(.915,1.9),(.92,1.3)]
        for k_ in range(5): tube(m,'M_K_cloth',[at(.1+k_*(L-2.1)/4,w_*1.012,y_*1.004) for w_,y_ in arc],.022,6,1.,(.38,.38,.26))
        for i in range(12): (w0,y0),(w1,y1)=arc[i],arc[i+1]; q=[at(.03,w0,y0),at(L-1.9,w0,y0),at(L-1.9,w1,y1),at(.03,w1,y1)]; N=np.cross(np.subtract(q[1],q[0]),np.subtract(q[2],q[0])); out=np.subtract(np.mean(q,0),at(L/2,0,1.4)); out[0 if al else 2]=0; q=q if N@out>0 else q[::-1]; quad(m,'M_K_cloth',*q,ts=2.,col=(.42,.42,.28)); quad(m,'M_K_cloth',*q[::-1],ts=2.,col=(.3,.3,.2))
        for s in (.04,L-1.91): bx('M_K_cloth',s-.01,s+.01,-.9,.9,1.3,2.1,2.,0,(.36,.36,.25)); bx('M_K_cloth',s-.01,s+.01,-.62,.62,2.1,2.42,2.,0,(.36,.36,.25))
        for s in (.8,1.75,L-.75):
            for w in (-1,1):
                o=M(); lathe(o,'M_K_dark',[(0,-.14),(.30,-.14),(.44,-.12),(.47,-.04),(.47,.04),(.44,.12),(.30,.14),(0,.14)],20,1.); lathe(o,'M_K_steel',[(0,-.16),(.2,-.16),(.22,-.13)],14,1.,col=(.25,.27,.2)); lathe(o,'M_K_steel',[(.22,.13),(.2,.16),(0,.16)],14,1.,col=(.25,.27,.2)); m.put(o,rx(math.pi/2) if al else rz(math.pi/2),at(s,w*.78,.47))
        # nothing shows under the bed from the other side
        bx('M_K_cloth',0.05,L-1.9,-.6,.6,.12,.8,2.,0,(.25,.25,.18))
    elif kind=='casting':
        bx('M_K_concrete',0,L,-t,t,0,.55,2.,.03); bx('M_K_steel',0,L,-t,-t+.12,.55,.95,1.,.01,(.5,.42,.3)); bx('M_K_steel',0,L,t-.12,t,.55,.95,1.,.01,(.5,.42,.3))
        for i in range(int(L/.35)): s=.2+i*.35; tube(m,'M_K_steel',[at(s,-t+.1,.86),at(s,t-.1,.86)],.07,10)
        for i in range(6):    # moulds
            s=.85+i*(L-1.7)/5; bx('M_rusty_metal_04_3',s-.62,s+.62,-.5,.5,.93,1.75,1.5,.04); bx('M_K_steel',s-.66,s+.66,-.54,.54,1.3,1.38,1.,.01,(.4,.35,.3))
        for s in (.12,L/3,L*2/3,L-.12): [bx('M_K_steel',s-.09,s+.09,w-.09,w+.09,.0,2.5,1.,.01,(.75,.55,.12)) for w in (-t+.05,t-.05)]
        bx('M_K_corrugated',0,L,-t,t,1.72,2.45,2.,.02,(.45,.42,.38)); bx('M_K_steel',0,L,-t-.03,t+.03,2.42,2.5,1.,.01,(.75,.55,.12))
    elif kind=='ladle':
        for w in (-.6,.6): bx('M_K_steel',0,L,w-.05,w+.05,0,.12,1.,.01)
        bx('M_K_steel',.15,L-.15,-t,t,.35,.8,1.,.03,(.55,.36,.12))
        for i in range(6): [m.put(wheel(),rx(math.pi/2) if al else rz(math.pi/2),at(.7+i*(L-1.4)/5,w,.3)) for w in (-.6,.6)]
        for k,s in enumerate((1.6,L-1.6)):
            o=M(); lathe(o,'M_rusty_metal_04_3',[(0,.0),(.72,.0),(.80,.1),(.90,1.5),(.96,1.52),(.96,1.66),(.84,1.66),(.8,1.35),(0,1.33)],28,1.5); m.put(o,None,at(s,0,.8)); bx('M_K_steel',s-.16,s+.16,-t,-t+.16,.8,2.5,1.,.02,(.75,.55,.12)); bx('M_K_steel',s-.16,s+.16,t-.16,t,.8,2.5,1.,.02,(.75,.55,.12))
        bx('M_K_corrugated',2.75,L-2.75,-t+.05,t-.05,.8,2.42,2.,.02,(.32,.36,.38)); bx('M_K_steel',2.7,L-2.7,-t,t,2.4,2.5,1.,.01,(.55,.36,.12))
        for s in (.2,L-.35): bx('M_K_corrugated',s,s+.15,-t+.05,t-.05,.8,2.1,2.,.01,(.55,.36,.12))
    elif kind=='screen':
        for i in range(5): s=.06+i*(L-.12)/4; bx('M_K_steel',s-.05,s+.05,-.07,.07,0,2.5,1.,.01)
        bx('M_K_corrugated',.02,L-.02,-.035,.035,.04,2.46,2.,.0,(.62,.30,.20))
        for y in (.25,2.3): bx('M_K_steel',0,L,-.08,.08,y-.05,y+.05,1.,.01)
        bx('M_K_concrete',0,L,-.24,.24,0,.18,2.,.02)
    elif kind=='pavilion':
        box(m,'M_K_stone',a-.1,0,c-.1,b+.1,.42,d+.1,2.,.04); box(m,'M_white_plaster_02_3',a+.12,.4,c+.12,b-.12,2.35,d-.12,2.,.01)
        n=4
        for i in range(n+1):
            X=a+.1+(b-a-.2)*i/n
            for Z in (c+.1,d-.1): lathe_at(m,'M_dark_wooden_planks_5',X,.4,Z,.11,2.0)
        for i in range(3):
            Z=c+.1+(d-c-.2)*i/2
            for X in (a+.1,b-.1): lathe_at(m,'M_dark_wooden_planks_5',X,.4,Z,.11,2.0)
        for y in (.5,1.0,2.22): box(m,'M_dark_wooden_planks_5',a+.07,y-.05,c+.07,b-.07,y+.05,d-.07,1.5,.01)
        for i in range(n):    # lattice windows
            X0=a+.25+(b-a-.2)*i/n; X1=X0+(b-a-.2)/n-.3
            for Z,s in ((c+.1,-1),(d-.1,1)):
                for k in range(6): x=X0+(X1-X0)*(k+.5)/6; box(m,'M_dark_wooden_planks_5',x-.015,1.05,Z-.02,x+.015,2.17,Z+.02,1.,0)
                for k in range(4): y=1.2+k*.27; box(m,'M_dark_wooden_planks_5',X0,y-.015,Z-.02,X1,y+.015,Z+.02,1.,0)
        tileroof(m,a,c,b,d,2.48,.95,.45,al)
    elif kind=='hall':
        bx('M_K_stone',0,L,-t,t,0,1.05,2.,.05); bx('M_white_plaster_02_3',0,L,-t+.07,t-.07,1.0,2.15,2.,.01)
        for i in range(6): s=min(max(i*L/5,.1),L-.1); bx('M_dark_wooden_planks_5',s-.09,s+.09,-t+.02,t-.02,1.0,2.2,1.5,.01)
        bx('M_dark_wooden_planks_5',0,L,-t+.03,t-.03,2.08,2.22,1.5,.01)
        p=(cx-t,z0+.06,cx+t,z1-.06) if not al else (x0+.06,cz-t,x1-.06,cz+t); tileroof(m,*p,2.24,.36,.24,al)
    return solid
WC=(.74,.60,.40)
def base(m,id,c,a,b,e,f):
    if id=='foundry':
        box(m,'M_K_corrugated',a+.02,.3,b+.02,e-.02,DECK-.3,f-.02,2.,0,(.36,.40,.42)); box(m,'M_K_concrete',a-.03,0,b-.03,e+.03,.32,f+.03,2.,.03); return
    box(m,'M_K_stone',a-.02,0,b-.02,e+.02,.5,f+.02,2.,.04)
    if id=='hanok':
        for X in np.arange(a,e+.01,2.): [box(m,'M_dark_wooden_planks_5',X-.08,.45,Z-.05,X+.08,DECK-.1,Z+.05,1.5,.01) for Z in (b,f)]
        for Z in np.arange(b,f+.01,2.): [box(m,'M_dark_wooden_planks_5',X-.05,.45,Z-.08,X+.05,DECK-.1,Z+.08,1.5,.01) for X in (a,e)]
        return
    n=int(round((e-a)/2))
    for i in range(n+1): X=a+i*2.; [box(m,'M_K_stone',max(X-.17,a-.03),0,Z-.07,min(X+.17,e+.03),DECK-.2,Z+.07,2.,.03) for Z in (b,f)]
    for i in range(n):
        for Z,s in ((f,1),(b,-1)):
            o=M(); archwall(o,'M_K_plaster',1.66,1.55,1.05,1.32,.02,0.,2.,(.5,.40,.27),'M_K_plaster',WC); m.put(o,None if s>0 else ry(math.pi),(a+i*2+1,.5,Z+s*.0))
def wheel(): o=M(); lathe(o,'M_K_steel',[(0,-.06),(.22,-.06),(.24,-.03),(.24,.03),(.22,.06),(0,.06)],16,1.); return o
def lathe_at(m,mat,x,y,z,r,h): o=M(); lathe(o,mat,[(r,0),(r,h)],10,1.5); m.put(o,None,(x,y,z))
def run(id):
    global ROOF; ROOF=id=='hanok'; c=P[id]; J=json.load(open(f'plans/base/{id}.json')); W,H=J['w'],J['h']; G=[list(r) for r in J['grid']]; HT=J['height']; rs=np.random.RandomState(7)
    op=cells(c['open']); lg=[(k,cells([e])) for k,*e in c['long']]; up=cells(c['up']); rp=[(x,y,d) for a in c['ramp'] for x,y in cells([a[:4]]) for d in [a[4]]]; ld=c['ladder']; bo=c['boost']
    assert all(G[y][x]=='#' for x,y in op),[(x,y,G[y][x]) for x,y in op if G[y][x]!='#']
    built=[q for _,L in lg for q in L]+up+[r[:2] for r in rp]; clear=set(built)|{(x,y) for x,y,_,_ in ld}|set(bo)
    assert all(G[y][x]!='#' for x,y in clear),[(q,G[q[1]][q[0]]) for q in clear if G[q[1]][q[0]]=='#']
    # ---- what stood where something new stands
    BX=[J['boxes'][i:i+6] for i in range(0,len(J['boxes']),6)]; far=lambda x,y: (x,y)
    src=None; gone=[]
    NB=[]
    for b in BX:
        cc=(int((b[0]+b[3])/4),int((b[2]+b[5])/4))
        if b[4]<3 and cc in clear and b[3]-b[0]<4.1 and b[5]-b[2]<4.1: gone.append(b); continue
        NB.append(b)
    BX=NB
    # ---- walls: take the opened squares out of the solid blocks
    for x,y in op:
        a,b,e,f=x*2,y*2,x*2+2,y*2+2; NB=[]
        for q in BX:
            X0,Y0,Z0,X1,Y1,Z1=q
            if Y1<2.6 or X1<=a+.01 or X0>=e-.01 or Z1<=b+.01 or Z0>=f-.01: NB.append(q); continue
            if X0<a: NB.append([X0,Y0,Z0,a,Y1,Z1])
            if X1>e: NB.append([e,Y0,Z0,X1,Y1,Z1])
            u,v=max(X0,a),min(X1,e)
            if Z0<b: NB.append([u,Y0,Z0,v,Y1,b])
            if Z1>f: NB.append([u,Y0,f,v,Y1,Z1])
            NB.append([u,TOP,max(Z0,b),v,Y1,min(Z1,f)])
        BX=NB
    m=M(); o=set(op); isopen=lambda x,y: (x,y) in o or G[y][x]!='#'
    # ---- cut the shells
    tint={}; vol=[]
    for x,y in op:
        lo=[x*2,-.1,y*2]; hi=[x*2+2,TOP,y*2+2]
        for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
            if G[y+dz][x+dx]!='#' :
                if dx>0: hi[0]+=.32
                if dx<0: lo[0]-=.32
                if dz>0: hi[2]+=.32
                if dz<0: lo[2]-=.32
        # faces that lie exactly on the edge go too
        vol.append(([lo[0]-.01,lo[1],lo[2]-.01],[hi[0]+.01,hi[1],hi[2]+.01]))
    # drawn leftovers of what is gone (sandbags, low walls built into the shell)
    ms=[]; [ms.extend(read(f)[0]) for f in SHELL[id]]
    extra=[([b[0]-.12,.07,b[2]-.12],[b[3]+.12,b[4]+.5,b[5]+.12]) for b in gone]
    new=cut(ms,vol+extra,tint); wall=max((v,k) for k,v in tint.items() if not any(s in k for s in('glass','decal','sign','lamp','ivy')))[1] if tint else c['wall']
    print(id,'cut',len(new),'pieces; wall material',wall,{k:round(v,1) for k,v in sorted(tint.items(),key=lambda q:-q[1])[:5]})
    ren={n:'X17_'+n[2:] for n,_ in new}
    # ---- the inside of the passages
    fl={}
    for n,pr in ms:
        for mt,A,I in pr:
            X=A['POSITION'][0]; T=I.reshape(-1,3); q=X[T]; f=(q[:,:,1].max(1)<.03)
            if f.any() and 'decal' not in mt:
                g=q[f]; ar=np.linalg.norm(np.cross(g[:,1]-g[:,0],g[:,2]-g[:,0]),axis=1)/2; ce=g.mean(1)
                for x,y in op: d=np.hypot(ce[:,0]-x*2-1,ce[:,2]-y*2-1); fl[mt]=fl.get(mt,0)+float(ar[d<8].sum())
    floor=max(fl,key=fl.get) if fl else 'M_K_concrete'; print('  floor',floor)
    dim=(.80,.80,.80)
    for x,y in op:
        a,b,e,f=x*2.,y*2.,x*2+2.,y*2+2.
        quad(m,floor,(a,.012,f),(e,.012,f),(e,.012,b),(a,.012,b),2.,col=dim); quad(m,c['trim'] if 'steel' in c['trim'] else 'M_K_wood' if id!='hanok' else c['trim'],(a,TOP,b),(e,TOP,b),(e,TOP,f),(a,TOP,f),2.,col=(.6,.6,.6))
        for dx,dz,q in ((-1,0,[(a,0,f),(a,0,b),(a,TOP,b),(a,TOP,f)]),(1,0,[(e,0,b),(e,0,f),(e,TOP,f),(e,TOP,b)]),(0,-1,[(a,0,b),(e,0,b),(e,TOP,b),(a,TOP,b)]),(0,1,[(e,0,f),(a,0,f),(a,TOP,f),(e,TOP,f)])):
            if not isopen(x+dx,y+dz): quad(m,wall,*q,ts=2.,col=dim)
            elif (x+dx,y+dz) not in o:   # the mouth: a beam and, at the ends, posts
                s=.09
                if dx: X=e if dx>0 else a; box(m,c['trim'],X-s,TOP-.16,b,X+s,TOP+.06,f,1.5,.01); [box(m,c['trim'],X-s,0,z-.07,X+s,TOP-.1,z+.07,1.5,.01) for z,k in ((b+.07,-1),(f-.07,1)) if (x,y+k) not in o]
                else: Z=f if dz>0 else b; box(m,c['trim'],a,TOP-.16,Z-s,e,TOP+.06,Z+s,1.5,.01); [box(m,c['trim'],X-.07,0,Z-s,X+.07,TOP-.1,Z+s,1.5,.01) for X,k in ((a+.07,-1),(e-.07,1)) if (x+k,y) not in o]
    lit=[]
    for x,y in sorted(op,key=lambda q:(q[1],q[0])):
        X,Z=x*2+1.,y*2+1.
        if len(op)>8 and all(math.hypot(X-p,Z-q)>5.2 for p,_,q in lit) and sum((x+a,y+b) in o for a,b in((1,0),(-1,0),(0,1),(0,-1)))>1:
            lit.append((X,2.62,Z)); q=M(); lathe(q,'M_K_dark',[(.0,.12),(.05,.12),(.06,.02),(.17,-.05),(.16,-.06),(0,-.02)][::-1],16,1.); lathe(q,'M_K_bulb',[(0,-.14),(.045,-.11),(.055,-.07),(.03,-.02)],12,1.); m.put(q,None,(X,2.58,Z))
    J['lamps']=list(J['lamps'])+[round(v,2) for p in lit for v in p]; print('  lamps',lit)
    # ---- long structures
    for k,L in lg:
        xs=[q[0] for q in L]; ys=[q[1] for q in L]
        for s in build(k,m,min(xs)*2.,min(ys)*2.,max(xs)*2+2.,max(ys)*2+2.,rs): BX.append([round(v,3) for v in s])
    # ---- heavens
    U=set(up); RP={(x,y):d for x,y,d in rp}
    for r in c['up']:
        a,b,e,f=r[0]*2.,r[1]*2.,r[2]*2+2.,r[3]*2+2.; box(m,c['wall'],a+.04,0,b+.04,e-.04,DECK-.12,f-.04,2.,.03,WC if 'plaster' in c['wall'] else (.8,.8,.8)); base(m,id,c,a,b,e,f); box(m,c['deck'],a,DECK-.13,b,e,DECK,f,1.5,.015); BX.append([a,0,b,e,DECK,f])
        if id=='foundry': [box(m,'M_K_steel',X-.09,0,Z-.09,X+.09,DECK-.1,Z+.09,1.,.01,(.75,.55,.12)) for X in (a+.05,e-.05) for Z in (b+.05,f-.05)]
        if id in('souk','storm'): [box(m,'M_K_wood',X-.07,DECK-.34,b-.14,X+.07,DECK-.16,f+.14,1.,.01) for X in np.arange(a+.5,e,1.)]
    for x,y in up:   # a parapet towards every open square, with a gap at steps and ladders
        for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
            q=(x+dx,y+dz)
            if q in U or G[q[1]][q[0]]=='#' and q not in o or q in RP and (dx if dx else 0)==-RP[q]: continue
            lad=any((lx,ly)==q and (ldx,ldz)==(-dx,-dz) for lx,ly,ldx,ldz in ld); a,b=x*2.,y*2.; spans=[(0,2.)] if not lad else [(0,.55),(1.45,2.)]
            for s0,s1 in spans:
                if dx: X=a+2 if dx>0 else a; q0=(min(X,X-dx*.16),b+s0,max(X,X-dx*.16),b+s1)
                else: Z=b+2 if dz>0 else b; q0=(a+s0,min(Z,Z-dz*.16),a+s1,max(Z,Z-dz*.16))
                if id=='foundry':
                    box(m,'M_K_corrugated',q0[0]+.02,DECK,q0[1]+.02,q0[2]-.02,DECK+.88,q0[3]-.02,2.,0,(.42,.44,.46)); box(m,'M_K_steel',q0[0]-.01,DECK+.86,q0[1]-.01,q0[2]+.01,DECK+.95,q0[3]+.01,1.,.01,(.75,.55,.12))
                elif id=='hanok':
                    box(m,'M_white_plaster_02_3',q0[0]+.03,DECK,q0[1]+.03,q0[2]-.03,DECK+.8,q0[3]-.03,2.,0); box(m,'M_dark_wooden_planks_5',q0[0]-.02,DECK+.78,q0[1]-.02,q0[2]+.02,DECK+.95,q0[3]+.02,1.5,.015)
                    for t in (0.,.98): xx=q0[0]+(q0[2]-q0[0])*t; zz=q0[1]+(q0[3]-q0[1])*t; box(m,'M_dark_wooden_planks_5',(q0[0] if dx else xx-.05),DECK,(q0[1] if dz else zz-.05),(q0[2] if dx else xx+.05),DECK+.9,(q0[3] if dz else zz+.05),1.5,.01)
                else: box(m,c['wall'],q0[0],DECK,q0[1],q0[2],DECK+.88,q0[3],2.,.02,WC); box(m,c['trim'],q0[0]-.03,DECK+.86,q0[1]-.03,q0[2]+.03,DECK+.95,q0[3]+.03,1.,.012)
                BX.append([q0[0],DECK,q0[1],q0[2],DECK+.95,q0[3]])
    for r in c['ramp']:
        a,b,e,f,d=r[0]*2.,r[1]*2.,r[2]*2+2.,r[3]*2+2.,r[4]; n=8; L=(e-a)/n
        for i in range(n):
            h=DECK*(i+1)/n; X0=a+i*L if d>0 else e-(i+1)*L; box(m,c['step'],X0,0,b+.03,X0+L+(.0),h,f-.03,2.,.015); BX.append([X0,0,b,X0+L,h,f])
    for x,y,dx,dz in ld: ladder(m,c,x,y,dx,dz,DECK)
    # ---- crates to be boosted from: a copy of one that is there already
    PR=J['props']; near=lambda i,q: (int(i[0]/200),int(i[1]/200))==q
    for k in list(PR):
        I=PR[k]['i']; out=[]
        for q in range(0,len(I),13):
            i=I[q:q+13]; ce=(int(i[0]/200),int(i[1]/200)); inside=False
            for x,y in op:
                if x*200-65<i[0]<x*200+265 and y*200-65<i[1]<y*200+265 and i[2]<300 : inside=True
            if ce in clear and i[2]<330: inside=True
            if not inside: out+=i
        PR[k]['i']=out
    for x,y in bo:
        q=PR['P_wooden_military_crate']['i']; X,Y=x*200+100.,y*200+100.
        for ox,oy,oz,r,sc in ((0,45,0,0,1.52),(0,-45,0,0,1.52),(-45,0,69,1,1.5)): q+=[X+ox,Y+oy,float(oz),0.,0.,.70711 if r else 1.,.70711 if r else 0.,sc,1.6,1.5,1,1,1]
        BX+=[[X/100-.94,0,Y/100-.87,X/100+.94,.69,Y/100+.87],[X/100-.88,0,Y/100-.93,X/100-.02,1.38,Y/100+.93]]
    # ---- the drawn map
    idx=lambda x,y: y*W+x; pen={J['pen'][i]:J['pen'][i:i+3] for i in range(0,len(J['pen']),3)}; surf=list(J['surf'])
    for x,y in op:
        nb=[(a,b) for a,b in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)) if G[b][a]!='#']; HT[idx(x,y)]=0.0; pen.pop(idx(x,y),None)
    for _ in range(12):
        for x,y in op:
            for a,b in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
                if G[y][x]=='#' and G[b][a]!='#': G[y][x]='.' if G[b][a] in 'ABcCTU' else G[b][a]; surf[idx(x,y)]=surf[idx(a,b)]; break
    zone={s['name']:[(x,y) for y in range(H) for x in range(W) if G[y][x]==s['name']] for s in J['sites']}
    for k,L in lg:
        for x,y in L: G[y][x]='C'; HT[idx(x,y)]=HIGH; pen.pop(idx(x,y),None)
        if k in('screen','truck','stall'): 
            for x,y in L: pen[idx(x,y)]=[idx(x,y),dict(screen=70,truck=40,stall=30)[k],1 if k!='stall' else 0]
    for x,y in up: G[y][x]='.'; HT[idx(x,y)]=DECK; pen.pop(idx(x,y),None)
    for x,y,_ in rp: G[y][x]='.'; HT[idx(x,y)]=1.2; pen.pop(idx(x,y),None)
    for x,y,_,_ in ld: G[y][x]='.' if G[y][x] in 'cC' else G[y][x]; HT[idx(x,y)]=0.; pen.pop(idx(x,y),None)
    for x,y in bo: G[y][x]='C'; HT[idx(x,y)]=1.38; pen[idx(x,y)]=[idx(x,y),72,0]
    J['grid']=[''.join(r) for r in G]; J['height']=[round(v,2) for v in HT]; J['surf']=''.join(surf); J['pen']=[v for k in sorted(pen) for v in pen[k]]
    if J.get('ceil') : 
        for x,y in op: J['ceil'][idx(x,y)]=TOP if isinstance(J['ceil'],list) else 0
    J['boxes']=[round(float(v),3) for b in BX for v in b]
    J['up']=[[x,y,DECK] for x,y in up]+[[x,y,round(DECK*((x-a[0]+.5) if a[4]>0 else (a[2]-x+.5))/(a[2]-a[0]+1),2),1] for a in c['ramp'] for x,y in cells([a[:4]])]
    J['ladders']=[[x*2+1+dx*.9,y*2+1+dz*.9,dx,dz,DECK] for x,y,dx,dz in ld]
    # ---- the bots
    A=J['ai']; blocked={(x,y) for y in range(H) for x in range(W) if any(b[4]>.25 and b[1]<1.7 and b[0]<x*2+1.36 and b[3]>x*2+.64 and b[2]<y*2+1.36 and b[5]>y*2+.64 for b in BX)}-{(x,y) for x,y in up}-{r[:2] for r in rp}; ce=lambda p:(int(p[0]//2),int(p[1]//2)); mid=lambda q:[q[0]*2+1,q[1]*2+1]
    for s in('A','B'):
        p=A['plant'][s]
        if ce(p) in blocked or ce(p) in U or ce(p) in RP:
            z=[q for q in zone[s] if q not in blocked and q not in U and G[q[1]][q[0]]==s]; q=min(z,key=lambda q:(q[0]*2+1-p[0])**2+(q[1]*2+1-p[1])**2); A['plant'][s]=mid(q); print('  plant',s,p,'->',mid(q))
        for key in('thold','cthold'):
            L=A[key][s]; A[key][s]=[h for h in L if ce(h['p']) not in blocked and ce(h['p']) not in U and ce(h['p']) not in RP]; print('  ',key,s,len(L),'->',len(A[key][s]),end='')
        A['routes'][s]=[[p if ce(p) not in blocked|U|set(RP) else mid(min(((x,y) for y in range(H) for x in range(W) if G[y][x]!='#' and (x,y) not in blocked|U|set(RP)),key=lambda q:(q[0]*2+1-p[0])**2+(q[1]*2+1-p[1])**2)) for p in r] for r in A['routes'][s]]
    print()
    for s,w in c['ways']: A['routes'][s].append([mid(q) for q in w])
    for s,L in c['hold'].items(): A['cthold'][s]=[dict(p=mid(p),l=mid(l)) for p,l in L]+A['cthold'][s]
    J['shell']=[[ren.get(n,n),f] for n,f in J['shell']]
    pr=prims(m); parts=[]
    # in pieces of twelve metres, so what is out of sight is not drawn
    by={}
    for mt,AA,I in pr:
        T=I.reshape(-1,3); ctr=AA['POSITION'][0][T].mean(1); key=np.floor(ctr[:,[0,2]]/12).astype(int)
        for K in np.unique(key,axis=0):
            t=T[(key==K).all(1)]; u,inv=np.unique(t,return_inverse=True); by.setdefault(tuple(K),[]).append([mt,{k:(v[u],q) for k,(v,q) in AA.items()},inv.reshape(-1).astype('u4')])
    for K,L in by.items(): n=f'X17_{id}_n_{K[0]+20}_{K[1]+20}'; parts.append([n,L]); J['shell'].append([n,0])
    write(f'maps17/out/X17_{id}.glb',[[ren[n],p] for n,p in new]+parts)
    json.dump(J,open(f'BlockStrikeUE/Content/Data/Maps/{id}.json','w'),separators=(',',':'))
    # ---- can everything be reached, and how much of a site is in view
    from collections import deque
    lev={(x,y):h for x,y,h,*_ in J['up']}
    def reach(ch):
        d={(x,y):0 for y in range(H) for x in range(W) if G[y][x]==ch and (x,y) not in blocked}; q=deque(d)
        while q:
            x,y=q.popleft()
            for a,b in((1,0),(-1,0),(0,1),(0,-1)):
                n=(x+a,y+b)
                if n in d or G[n[1]][n[0]]=='#' or n in blocked: continue
                if ((x,y) in RP or n in RP) and b: continue
                if abs(lev.get((x,y),0)-lev.get(n,0))>1.3: continue
                d[n]=d[(x,y)]+1; q.append(n)
        return d
    t,u=reach('T'),reach('U'); miss=[(x,y) for y in range(H) for x in range(W) if G[y][x]!='#' and (x,y) not in blocked and (x,y) not in u]; print('  out of reach',miss,'| plant',{s:(t.get(ce(p)),u.get(ce(p))) for s,p in A['plant'].items()},'| up',[u.get(q) for q in up][:3])
for id in (sys.argv[1:] or P): run(id)
