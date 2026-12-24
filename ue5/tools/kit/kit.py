"""Desert town kit: K_* meshes (landmarks, roof life, wall depth, cloth). Writes kit_out/Meshes/Kit_0.glb and returns materials."""
import sys,os,math,json,numpy as np,shutil
sys.path.insert(0,os.path.dirname(__file__)); from geo import *
from PIL import Image,ImageDraw,ImageFilter
def tone(c,b=1.): return [c[0]*b,c[1]*b,c[2]*b]
PL,PS,ST,WD,MT,TL,CL,SN,BR,DK,RG='K_plaster','K_smooth','K_stone','K_wood','K_metal','K_tile','K_cloth','K_sand','K_brass','K_dark','K_rug'
K={}
def new(n): K[n]=M(); return K[n]
def merlon():
    m=new('K_merlon'); box(m,PL,-.36,0,-.14,.36,.3,.14,bev=.02,skip='-y'); box(m,PL,-.24,.3,-.13,.24,.52,.13,bev=.02,skip='-y'); box(m,PL,-.12,.52,-.12,.12,.72,.12,bev=.02,skip='-y')
def merlon2():
    m=new('K_merlonb'); box(m,PL,-.3,0,-.13,.3,.45,.13,bev=.025,skip='-y')
    P=[(-.3,.45),(0,.78),(.3,.45)]
    for z,s in ((.13,1),(-.13,-1)): 
        q=[(x,y,z) for x,y in P]; q=q if s>0 else q[::-1]; q=[q[0],q[2],q[1]]; m.add(PL,q,np.tile([0,0,s],(3,1)),[[x/2,-y/2] for x,y,_ in q],[[0,1,2]])
    quad(m,PL,(.3,.45,.13),(.3,.45,-.13),(0,.78,-.13),(0,.78,.13)); quad(m,PL,(-.3,.45,-.13),(-.3,.45,.13),(0,.78,.13),(0,.78,-.13))
def viga():
    m=new('K_viga'); lathe(m,WD,[(.105,-.12),(.1,.42),(.085,.47),(0,.475)],seg=10,ts=.8); m.tf(rx(math.pi/2))   # sticks out along +z
def pilaster():   # 1 m tall, stretched to fit
    m=new('K_pilaster'); box(m,PS,-.24,0,-.02,.24,1,.1,bev=.02,skip='-z -y +y')
def cap():
    m=new('K_cap'); box(m,PS,-.3,0,-.02,.3,.1,.16,bev=.02,skip='-z'); box(m,PS,-.34,.1,-.02,.34,.24,.21,bev=.025,skip='-z'); box(m,PS,-.28,-.08,-.02,.28,0,.13,bev=.02,skip='-z')
def foot():
    m=new('K_foot'); box(m,PS,-.3,0,-.02,.3,.5,.15,bev=.03,skip='-z -y')
def cornice():   # 2 m run along x, stretched a little to fit
    m=new('K_cornice'); pr=[(0,-.34),(.05,-.34),(.05,-.26),(.09,-.24),(.13,-.14),(.13,-.09),(.2,-.06),(.27,.02),(.27,.1),(.24,.13),(-.1,.13)]
    for (z0,y0),(z1,y1) in zip(pr,pr[1:]): quad(m,PS,(-1,y0,z0),(1,y0,z0),(1,y1,z1),(-1,y1,z1))
    for x,s in ((-1,-1),(1,1)):
        P=np.array([(x,y,z) for z,y in pr]); c=P.mean(0); I=[[0,i+1,i+2] for i in range(len(pr)-1)]; V=np.vstack([c,P]); I=[[0,b,a] for _,a,b in I] if s<0 else I
        N=np.cross(V[I[0][1]]-V[0],V[I[0][2]]-V[0]); I=[[a,c_,b] for a,b,c_ in I] if N[0]*s<0 else I; m.add(PS,V,np.tile([s,0,0],(len(V),1)),V[:,[2,1]]/2,I)
def dentil():   # a row of small blocks under a cornice
    m=new('K_dentil')
    for i in range(7): x=-1+.143+i*2/7; box(m,PS,x-.07,-.52,-.02,x+.07,-.34,.09,bev=.012,skip='-z')
def eave():   # clay tiles on timber brackets, 2 m
    m=new('K_eave'); a=math.radians(24); L=.95
    n=10
    for i in range(n):
        x=-1+.1+i*.2
        for k in range(3):
            s0=L*k/3; s1=s0+L/3+.05; y=lambda s:.42-s*math.sin(a)+.012*k; z=lambda s:s*math.cos(a)
            P=[];N=[];U=[]
            for e,(s,r) in enumerate(((s0,.085),(s1,.1))):
                for j in range(7): w=math.pi*j/6; P.append((x+math.cos(w)*r,y(s)+math.sin(w)*r*.75+(.022 if e else 0),z(s))); N.append((math.cos(w),math.sin(w),.3)); U.append((j/6*.3+i*.13,(s*1.1+k*.37)))
            I=[]
            for j in range(6): I+=[[j,j+1,j+8],[j,j+8,j+7]]
            p=np.array(P); I=[t if np.cross(p[t[1]]-p[t[0]],p[t[2]]-p[t[0]])@np.array(N[t[0]])>0 else t[::-1] for t in I]; b=.82+.3*rnd(i*7+k).rand(); m.add(TL,P,N,U,I,np.clip([b,b*.97,b*.94],0,1))
    y=lambda s:.42-s*math.sin(a); z=lambda s:s*math.cos(a)
    quad(m,TL,(-1,y(L),z(L)),(1,y(L),z(L)),(1,y(0),z(0)),(-1,y(0),z(0)),col=(.6,.55,.5)); quad(m,WD,(-1,y(0)-.03,z(0)),(1,y(0)-.03,z(0)),(1,y(L)-.03,z(L)),(-1,y(L)-.03,z(L)),ts=1.)
    box(m,WD,-1,y(L)-.12,z(L)-.1,1,y(L)-.03,z(L)-.02,ts=1.,bev=.01)
    for x in (-.8,0,.8): 
        box(m,WD,x-.045,-.35,0,x+.045,.4,.08,ts=1.,bev=.01); n=len(m.L); box(m,WD,-.04,-.04,0,.04,.04,.9,ts=1.,bev=.008); m.tf(rx(math.radians(-36)),(x,-.3,.04),since=n)
def shade(name,W,D,sag,seed,frill):   # cloth between two walls: ropes at the corners
    m=new(name); R=rnd(seed); ph=R.rand(4)*6.28
    def f(u,v):
        e=(1-(2*u-1)**2)*(1-(2*v-1)**2); x=(u-.5)*W*(1-.05*math.sin(v*math.pi)); z=(v-.5)*D*(1-.07*math.sin(u*math.pi)); return (x,-sag*(1-(2*u-1)**2)*(.75+.25*(1-(2*v-1)**2))+.05*math.sin(u*9+ph[0])*e+.035*math.sin(v*13+u*4+ph[1])*e,z)
    grid(m,CL,lambda u,v:f(1-u,v),26,18,uv=(W/1.2,D/1.2))
    if frill:
        for v in (0,1): grid(m,CL,lambda u,w,v=v:(lambda q:(q[0],q[1]-w*(.2+.04*math.sin(u*40)),q[2]+.02*math.sin(u*55+w)))(f(u if v else 1-u,v)),40,2,uv=(W/1.2,.2))
    for u in (0,1):
        for v in (0,1): p=np.array(f(u,v)); tube(m,DK,[p,p+[(.3 if u else -.3),.14,0]],.012,seg=5)
def rope():   # a cable that sags, 1 unit long; stretched to the street's width
    m=new('K_cable'); tube(m,DK,[((t-.5),-.32*(1-(2*t-1)**2),0) for t in np.linspace(0,1,17)],.011,seg=5)
def bulbs():   # a string of lamps and pennants, 1 street wide (6 m)
    m=new('K_flags'); f=lambda t:np.array([(t-.5)*6,-.45*(1-(2*t-1)**2),0]); tube(m,DK,[f(t) for t in np.linspace(0,1,21)],.009,seg=5); R=rnd(4); cols=[(.75,.12,.08),(.9,.62,.12),(.1,.35,.4),(.85,.8,.68),(.16,.38,.2)]
    for i in range(17):
        t=(i+.7)/18; p=f(t); w=.13; a=R.rand()*.5-.25; h=.3
        P=[p+[-w,0,0],p+[w,0,0],p+[0,-h,math.sin(a)*h]]; N=np.cross(P[2]-P[0],P[1]-P[0]); m.add(CL,P,np.tile(N,(3,1)),[[0,0],[.25,0],[.12,.25]],[[0,2,1]],cols[i%5])
def tank():
    m=new('K_tank'); 
    for x in (-.5,.5):
        for z in (-.5,.5): box(m,MT,x-.035,0,z-.035,x+.035,1.,z+.035,ts=1.)
    for z in (-.5,.5): box(m,MT,-.55,.96,z-.04,.55,1.04,z+.04,ts=1.); box(m,MT,-.5,.45,z-.02,.5,.5,z+.02,ts=1.)
    p=[(0,1.04),(.6,1.04)]; 
    for i in range(6): y=1.08+i*.2; p+=[(.62,y),(.62,y+.09),(.6,y+.11),(.6,y+.17)]
    p+=[(.6,2.3),(.42,2.46),(.2,2.5),(.2,2.58),(0,2.58)]; lathe(m,MT,p,seg=20,ts=1.5); tube(m,MT,[(.55,1.1,0),(.75,1.1,0),(.78,1.05,0),(.78,0,0)],.025)
def ptank():   # the ribbed plastic kind, white or black
    m=new('K_ptank'); p=[(0,0),(.5,0),(.54,.04)]
    for i in range(5): y=.06+i*.2; p+=[(.55,y),(.55,y+.1),(.525,y+.12),(.525,y+.18)]
    p+=[(.52,1.1),(.36,1.24),(.18,1.28),(.18,1.36),(0,1.36)]; lathe(m,PS+'w',p,seg=22,ts=1.5); box(m,PL,-.62,-.12,-.62,.62,0,.62,bev=.02)
def hut():   # where the stairs come out on the roof
    m=new('K_hut'); box(m,PL,-1.5,0,-1.3,1.5,2.5,1.3,bev=.03,skip='-y +y'); quad(m,PL,(-1.5,2.4,1.3),(1.5,2.4,1.3),(1.5,2.4,-1.3),(-1.5,2.4,-1.3)); 
    for (x0,x1,z0,z1) in ((-1.62,1.62,1.2,1.42),(-1.62,1.62,-1.42,-1.2),(-1.62,-1.4,-1.2,1.2),(1.4,1.62,-1.2,1.2)): box(m,PS,x0,2.36,z0,x1,2.62,z1,bev=.02)
    box(m,PS,-1.0,0,1.28,.1,2.12,1.36,bev=.02); box(m,WD,-.9,.04,1.3,0,2.02,1.375,ts=1.,bev=.01)
    for x in (-.68,-.45,-.22): box(m,WD,x-.012,.06,1.37,x+.012,2.0,1.385,ts=1.)
    box(m,PS,.55,1.1,1.28,1.15,1.8,1.35,bev=.02); box(m,DK,.62,1.17,1.3,1.08,1.73,1.36)
def pergola():
    m=new('K_pergola')
    for x in (-1.6,1.6):
        for z in (-1.1,1.1): box(m,WD,x-.05,0,z-.05,x+.05,2.2,z+.05,ts=1.,bev=.01)
    for z in (-1.1,1.1): box(m,WD,-1.8,2.16,z-.04,1.8,2.27,z+.04,ts=1.,bev=.01)
    for i in range(9): x=-1.7+i*.425; box(m,WD,x-.025,2.27,-1.35,x+.025,2.33,1.35,ts=1.)
    n=len(m.L); grid(m,CL,lambda u,v:((u-.5)*3.4,2.36+.03*math.sin(u*17)+.02*math.sin(v*11),(.5-v)*2.4),16,8,uv=(2.6,1.9))
def antenna():
    m=new('K_antenna'); tube(m,MT,[(0,0,0),(0,2.8,0)],.018,seg=6); 
    for y,w in ((2.75,.45),(2.55,.5),(2.35,.55),(2.1,.34)): tube(m,MT,[(-w,y,0),(w,y,0)],.008,seg=5)
    tube(m,MT,[(0,2.45,-.4),(0,2.45,.5)],.01,seg=5)
    for a in (0,2.1,4.2): tube(m,DK,[(0,2.0,0),(math.sin(a)*1.1,0,math.cos(a)*1.1)],.004,seg=4)
def laundry():
    m=new('K_laundry'); 
    for x in (-1.9,1.9): tube(m,MT,[(x,0,0),(x,1.9,0)],.025,seg=6)
    f=lambda t:np.array([(t-.5)*3.8,1.85-.12*(1-(2*t-1)**2),0]); tube(m,DK,[f(t) for t in np.linspace(0,1,13)],.006,seg=4); x=.05; R=rnd(9)
    for w,h,c in ((.2,.95,(.82,.8,.75)),(.13,.6,(.2,.32,.45)),(.24,1.1,(.75,.7,.6)),(.14,.7,(.55,.16,.12)),(.17,.55,(.86,.84,.8))):
        ph=R.rand()*6; grid(m,CL,lambda u,v,x=x,w=w,h=h,ph=ph:tuple(f(x+(1-u)*w)+np.array([0,-v*h,.07*v*math.sin(u*8+ph)+.08*v*v])),12,6,uv=(w*3,h),col=c); x+=w+.015
def pipe():
    m=new('K_pipe'); tube(m,MT,[(0,0,.09),(0,1,.09)],.05,seg=9); 
def bracket():
    m=new('K_bracket'); lathe(m,MT,[(.05,-.03),(.068,-.03),(.068,.03),(.05,.03)],seg=10); m.tf(t=(0,0,.09)); box(m,MT,-.02,-.02,-.01,.02,.02,.05)
def hopper():
    m=new('K_hopper'); lathe(m,MT,[(.05,-.12),(.06,0),(.13,.12),(.13,.26),(.1,.26),(.1,.15)],seg=4,flat=True); m.tf(ry(math.pi/4),(0,0,.12))
def drift(name,W,D,H,seed):   # sand blown against a wall
    m=new(name); R=rnd(seed); a=R.rand(6)*6.28
    def f(u,v):
        x=(.5-u)*W; e=max(0,1-(2*u-1)**2)**.8; r=(1-v)**1.7; edge=D*(.62+.25*math.sin(u*5+a[0])+.13*math.sin(u*11+a[1]))*(.25+.75*e); return (x,H*e*r*(.8+.2*math.sin(u*7+a[2]))+.006-.03*(v>.97),v*edge)
    grid(m,SN,f,22,9,uv=(W/2,D/2))
def ledge():
    m=new('K_ledge'); box(m,PS,-1,-.06,-.02,1,.06,.12,bev=.02,skip='-z')
def buttress():   # a thick leaning foot at a corner
    m=new('K_buttress'); P=[(-.45,.45,.55),(-.3,.3,.06)]; H=3.0
    a=[(-.45,0,.55),(.45,0,.55),(.3,H,.06),(-.3,H,.06)]; quad(m,PL,*a); quad(m,PL,(.45,0,.55),(.45,0,-.05),(.3,H,-.05),(.3,H,.06)); quad(m,PL,(-.45,0,-.05),(-.45,0,.55),(-.3,H,.06),(-.3,H,-.05)); quad(m,PL,(-.3,H,.06),(.3,H,.06),(.3,H,-.05),(-.3,H,-.05))
def niche():   # a tall blind arch with a surround, 1.7 wide
    m=new('K_niche'); archwall(m,PS,1.7,2.9,1.15,2.45,.1,z=.12,back=(.62,.6,.56),bmat=PL)
    box(m,PS,-.95,2.86,-.02,.95,3.02,.2,bev=.02,skip='-z'); quad(m,PS,(.85,0,.12),(.85,0,-.02),(.85,2.9,-.02),(.85,2.9,.12)); quad(m,PS,(-.85,0,-.02),(-.85,0,.12),(-.85,2.9,.12),(-.85,2.9,-.02))
def rugs(n):
    for i in range(n):
        m=new('K_rug%d'%i); W,H=1.25,1.95; u0=i/n; grid(m,RG,lambda u,v:((1-u-.5)*W+.0,-v*H,.05+.02*math.sin(u*9+i)*(v)+.012*math.sin(v*7)),8,10,uv=(1,1)); q=m.L[-1]; q[3][:,0]=(u0+(1-q[3][:,0])/n*.98+.01/n); tube(m,WD,[(-W/2-.1,.01,.05),(W/2+.1,.01,.05)],.018,seg=6)
def rugtex(n):
    W=Image.new('RGB',(512*n,768)); R=rnd(3); P=[((110,24,20),(32,28,52),(196,160,104),(150,88,40)),((28,44,72),(120,30,26),(206,184,140),(60,88,84)),((132,84,34),(70,22,20),(222,200,158),(38,60,58)),((62,20,22),(168,116,48),(214,194,152),(30,54,66))]
    for i in range(n):
        im=Image.new('RGB',(512,768),P[i][0]); d=ImageDraw.Draw(im); a,b,c,e=P[i]
        for k,(o,col) in enumerate(((0,b),(16,c),(26,b),(62,c),(70,a))): d.rectangle([o,o,511-o,767-o],fill=col)
        for t in range(0,512,32):
            for y in (44,723): d.polygon([(t+16,y-14),(t+30,y),(t+16,y+14),(t+2,y)],fill=e); d.ellipse([t+11,y-5,t+21,y+5],fill=c)
        for t in range(0,768,32):
            for x in (44,467): d.polygon([(x,t+2),(x+14,t+16),(x,t+30),(x-14,t+16)],fill=e); d.ellipse([x-5,t+11,x+5,t+21],fill=c)
        for y,s in ((384,150),(384,118),(384,84),(384,48)): d.polygon([(256,y-s*1.5),(256+s,y),(256,y+s*1.5),(256-s,y)],fill={150:c,118:b,84:e,48:a}[s])
        for y in range(110,700,44):
            for x in range(104,420,44):
                if abs(x-256)/150+abs(y-384)/225>1.15: d.polygon([(x,y-12),(x+12,y),(x,y+12),(x-12,y)],fill=(b if (x//44+y//44)%2 else e)); d.rectangle([x-3,y-3,x+3,y+3],fill=c)
        A=np.asarray(im).astype('f4'); A*=(.86+.14*np.sin(np.arange(768)*2.1))[:,None,None]; A*=(.93+.07*np.sin(np.arange(512)*2.6))[None,:,None]; A*=(.8+.3*np.asarray(Image.fromarray((R.rand(24,16)*255).astype('u1')).resize((512,768),Image.BICUBIC))/255.)[...,None]
        W.paste(Image.fromarray(np.clip(A*.85+8,0,255).astype('u1')),(512*i,0))
    return W
# ---- landmarks. They stand on the roofs of solid blocks, so nobody walks near them.
def ring_arches(m,mat,r,y,h,n,ow,oh,t,back=(.1,.09,.08),ts=2.):
    w=2*r*math.tan(math.pi/n)
    for i in range(n): k=len(m.L); archwall(m,mat,w,h,ow,oh,t,back=back,bmat=DK,ts=ts); m.tf(ry(2*math.pi*i/n),since=k); 
    k0=len(m.L)-n*0
def dome_prof(r,y,h,n=16,on=.1):   # slightly pointed
    return [(r*math.cos(t)**.9*(1+on*math.sin(2*t)),y+h*math.sin(t)**(1.04)) for t in np.linspace(0,math.pi/2,n)][:-1]+[(0,y+h)]
def finial(m,y,s=1.): lathe(m,BR,[(.05*s,y-.05),(.05*s,y+.25*s),(.16*s,y+.36*s),(.19*s,y+.5*s),(.12*s,y+.64*s),(.04*s,y+.72*s),(.035*s,y+.9*s),(.1*s,y+1.0*s),(.09*s,y+1.1*s),(.02*s,y+1.2*s),(.015*s,y+1.7*s),(0,y+1.75*s)],seg=14,ts=1.)
def minaret():
    m=new('K_minaret'); a=1.7
    for i in range(4): k=len(m.L); archwall(m,ST,2*a,7,1.7,5.2,.22,z=a,back=(.8,.77,.7),bmat=PL); box(m,DK,-.22,3.0,a-.24,.22,4.2,a-.18); m.tf(ry(i*math.pi/2),since=k)
    for y,o,h in ((0,.18,.6),(6.9,.12,.16),(7.06,.24,.2),(7.26,.34,.16)): box(m,PS,-a-o,y,-a-o,a+o,y+h,a+o,bev=.03)
    # eight sides above, a band of small arches, then the balcony on three stepped rings
    lathe(m,PL,[(1.62,7.4),(1.5,7.9),(1.46,14.2)],seg=8,flat=True); 
    for y in (8.6,11.2,13.7): lathe(m,PS,[(1.44,y),(1.6,y+.04),(1.6,y+.16),(1.44,y+.2)],seg=8,flat=True)
    for i in range(8): k=len(m.L); archwall(m,PS,.95,2.1,.5,1.75,.1,z=1.46*math.cos(math.pi/8)+.05,back=(.14,.12,.1),bmat=DK); m.tf(ry(math.pi/8+i*math.pi/4),(0,8.95,0),since=k)
    for i,(r,y) in enumerate(((1.6,14.1),(1.85,14.35),(2.1,14.6),(2.35,14.85))):
        lathe(m,PS,[(1.3,y-.02),(r,y),(r,y+.22),(1.3,y+.24)],seg=24 if i==3 else 16,flat=i<3)
        if i<3:
            for j in range(16): k=len(m.L); box(m,PS,-.09,-.2,-.3,.09,.02,.0,bev=.02); m.tf(ry(j*math.pi/8),(math.sin(j*math.pi/8)*(r+.12),y,math.cos(j*math.pi/8)*(r+.12)),since=k)
    for j in range(24): w=j*math.pi/12; k=len(m.L); lathe(m,PS,[(.05,0),(.07,.12),(.045,.3),(.07,.5),(.05,.62)],seg=6,ts=1.); m.tf(t=(math.sin(w)*2.2,15.07,math.cos(w)*2.2),since=k)
    lathe(m,PS,[(2.1,15.66),(2.3,15.66),(2.32,15.74),(2.28,15.82),(2.1,15.82),(2.1,15.66)],seg=24)
    lathe(m,PL,[(.95,15.05),(.95,18.0)],seg=8,flat=True)
    for i in range(8): k=len(m.L); archwall(m,PS,.74,2.4,.44,1.95,.12,z=.95*math.cos(math.pi/8)+.04,back=(.07,.06,.05),bmat=DK); m.tf(ry(math.pi/8+i*math.pi/4),(0,15.2,0),since=k)
    lathe(m,PS,[(.9,17.7),(1.15,17.8),(1.28,18.0),(1.28,18.14),(1.0,18.2)],seg=24); lathe(m,TL+'d',dome_prof(1.05,18.15,1.7,on=.16),seg=28,ts=1.5); finial(m,19.75,1.)
def dome():
    m=new('K_dome'); R=3.6; box(m,PL,-4.3,0,-4.3,4.3,1.5,4.3,bev=.05,skip='-y'); box(m,PS,-4.5,1.42,-4.5,4.5,1.68,4.5,bev=.04)
    n=12; r=R*math.cos(math.pi/n)
    for i in range(n): k=len(m.L); archwall(m,PL,2*R*math.sin(math.pi/n),2.2,.85,1.6,.2,z=r,back=(.07,.06,.05),bmat=DK); box(m,PS,-.98,0,r-.05,-.78,2.2,r+.1,bev=.02); m.tf(ry(2*math.pi*(i+.5)/n),(0,1.66,0),since=k)
    lathe(m,PS,[(3.3,3.8),(3.75,3.86),(3.9,4.02),(3.9,4.2),(3.7,4.3),(3.5,4.34)],seg=40)
    P=dome_prof(3.55,4.3,3.9,n=22,on=.12); lathe(m,TL+'d',P,seg=48,ts=2.)
    for i in range(24): w=2*math.pi*i/24; tube(m,TL+'d',[(p[0]*math.sin(w),p[1],p[0]*math.cos(w)) for p in P[:-2]],.045,seg=6,ts=2.)
    finial(m,8.1,1.7)
    for x in (-3.9,3.9):
        for z in (-3.9,3.9): k=len(m.L); lathe(m,PL,[(.34,1.6),(.3,2.7)],seg=8,flat=True); lathe(m,PS,[(.3,2.7),(.42,2.74),(.42,2.86),(.3,2.9)],seg=16); lathe(m,TL+'d',dome_prof(.36,2.88,.62,n=9),seg=16,ts=1.5); m.tf(t=(x,0,z),since=k)
def windtower():   # badgir: a square tower with tall slots that catch the wind
    m=new('K_windtower'); a=1.9; box(m,PL,-a,0,-a,a,6.4,a,bev=.05,skip='-y'); 
    for y,o,h in ((6.1,.1,.14),(6.24,.2,.2),(11.2,.12,.14),(11.34,.24,.22),(11.56,.14,.3)): box(m,PS,-a-o,y,-a-o,a+o,y+h,a+o,bev=.03)
    box(m,DK,-a+.35,6.4,-a+.35,a-.35,11.2,a-.35)
    for i in range(4):
        k=len(m.L)
        for x in (-a+.17,-a/3*1.05,0,a/3*1.05,a-.17): w=.17 if abs(x)>a-.3 else .1; box(m,PL,x-w,6.4,a-.42,x+w,11.2,a,bev=.02)
        for y in (6.9,8.6,10.3):
            for j in range(4): pass
            box(m,PS,-a+.1,y-.05,a-.3,a-.1,y+.05,a-.06,bev=.01)
        for x in (-1.32,-.42,.42,1.32): z=a-.05; P=arch(.6,.6); 
        for y in (2.4,4.3): 
            for x in (-1.05,0,1.05): box(m,DK,x-.16,y,a-.03,x+.16,y+.62,a+.012); box(m,PS,x-.24,y-.1,a-.02,x+.24,y-.0,a+.09,bev=.015)
        for x in (-1.3,-.65,0,.65,1.3): 
            q=len(m.L); lathe(m,WD,[(.07,0),(.065,.55),(0,.56)],seg=8,ts=.8); m.tf(rx(math.pi/2),(x,10.75,a-.05),since=q)
            q=len(m.L); lathe(m,WD,[(.07,0),(.065,.55),(0,.56)],seg=8,ts=.8); m.tf(rx(math.pi/2),(x,5.7,a-.05),since=q)
        m.tf(ry(i*math.pi/2),since=k)
    for x in (-1.6,-.8,0,.8,1.6):
        for z in (-1.95,1.95): k=len(m.L); m.put(K['K_merlon'],t=(x,11.86,z*.98),k=.8); k=len(m.L); m.put(K['K_merlon'],R=ry(math.pi/2),t=(z*.98,11.86,x),k=.8)
def gatearch():   # a big arch over a street: legs hug the walls, the span is up high (4..8 m wide, stretched)
    m=new('K_streetarch'); W=6.; 
    P=[(x,4.6+1.5*math.sqrt(max(0,1-(2*x/W)**2)),0) for x in np.linspace(-W/2,W/2,25)]
    for z,s in ((.45,1),(-.45,-1)):
        V=[];I=[]
        for x,y,_ in P: V+=[(x,y,z),(x,7.1,z)]
        for i in range(24): a=2*i; I+=[[a,a+2,a+3],[a,a+3,a+1]] if s>0 else [[a,a+3,a+2],[a,a+1,a+3]]
        V=np.array(V); m.add(PL,V,np.tile([0,0,s],(len(V),1)),V[:,:2]*[.5,-.5],I)
    for a,b in zip(P,P[1:]): quad(m,PS,(a[0],a[1],-.45),(b[0],b[1],-.45),(b[0],b[1],.45),(a[0],a[1],.45)); 
    box(m,PS,-W/2,7.05,-.6,W/2,7.3,.6,bev=.04)
    for z in (-.55,.55): box(m,PS,-W/2,6.7,min(z,z*.8),W/2,6.82,max(z,z*.8),bev=.02)
    for i in range(7): m.put(K['K_merlonb'],t=(-W/2+.43+i*.857,7.3,.0))
    for s in (1,-1): k=len(m.L); lathe(m,PS,[(0,0),(.4,0),(.42,.05),(.4,.1),(.3,.12),(0,.12)],seg=20); m.tf(rx(math.pi/2*s),(0,6.45,.44*s),since=k)
def build():
    merlon();merlon2();viga();pilaster();cap();foot();cornice();dentil();eave();shade('K_shade0',5.2,3.4,.5,1,0);shade('K_shade1',5.2,2.4,.42,2,1);shade('K_shade2',5.2,4.4,.62,5,0);rope();bulbs();tank();ptank();hut();pergola();antenna();laundry();pipe();bracket();hopper();drift('K_drift0',2.6,1.0,.26,1);drift('K_drift1',3.8,1.25,.34,2);drift('K_drift2',1.7,.7,.18,3);ledge();buttress();niche();rugs(4);minaret();dome();windtower();gatearch()
    return K
def surf(pid,color,vc=True,two=False,rough=1.,ns=1.): return dict(color=color,rough=rough,metal=0.,vc=vc,em=None,ns=ns,clear=0,two=two,mode='opaque',win=False,room=False,opacity=1,map=pid+'_diff',nor=pid+'_nor',arm=pid+'_arm',surf=1)
def plain(color,rough,metal=0.,two=False): return dict(color=color,rough=rough,metal=metal,vc=True,em=None,ns=1,clear=0,two=two,mode='opaque',win=False,room=False,opacity=1,map=None,nor=None,arm=None,emap=None)
MATS={PL:surf('plastered_wall_02',[1.35,1.25,1.08]),PS:surf('white_plaster_02',[1.95,1.8,1.5]),PS+'w':plain([.62,.62,.6],.55),ST:surf('damaged_plaster',[1.8,1.66,1.45]),WD:surf('weathered_planks',[.95,.66,.42]),MT:surf('green_metal_rust',[2.1,1.9,1.7]),TL:surf('worn_plaster_wall',[2.0,.95,.58]),TL+'d':surf('worn_plaster_wall',[.62,1.45,1.5],rough=.8),CL:surf('poly_wool_herringbone',[1.6,1.6,1.6],two=True),SN:surf('coast_sand_01',[1.,1.,1.]),BR:plain([.75,.5,.18],.32,1.),DK:plain([.03,.028,.025],.8),RG:dict(surf('x',[1,1,1],two=True),map='k_rugs',nor='poly_wool_herringbone_nor',arm='poly_wool_herringbone_arm')}
if __name__=='__main__':
    build(); print({k:sum(len(q[5]) for q in m.L) for k,m in K.items()})
