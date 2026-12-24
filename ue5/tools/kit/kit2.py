"""More pieces: harbour, hill town, alpine village, and small things for the other maps."""
from kit import *
import kit as _k
CO,CR,SL,BK,RF,SW_,LF,BU,LN,GL='K_concrete','K_corrugated','K_steel','K_brick','K_roof','K_snow','K_leaf','K_bulb','K_lantern','K_glass'
def hvac():
    m=new('K_hvac'); 
    for x in (-.9,.9): box(m,SL,x-.05,0,-.55,x+.05,.18,.55,ts=1.)
    box(m,SL,-1.1,.18,-.6,1.1,1.25,.6,ts=1.5,bev=.02)
    for x in (-.52,.52): k=len(m.L); lathe(m,SL,[(.42,1.25),(.44,1.36),(.4,1.36),(.38,1.27)],seg=20,ts=1.); lathe(m,DK,[(.39,1.3),(0,1.3)],seg=16); lathe(m,SL,[(.1,1.3),(.1,1.36),(0,1.37)],seg=10); m.tf(t=(x,0,0),since=k)
    for i in range(9): box(m,DK,-1.0,.3+i*.095,.595,1.0,.34+i*.095,.615)
    tube(m,SL,[(1.1,.5,.2),(1.4,.5,.2),(1.45,.45,.2),(1.45,0,.2)],.05,seg=8)
def vent():
    m=new('K_vent'); lathe(m,SL,[(.22,0),(.22,.55)],seg=14,ts=1.); lathe(m,SL,[(.22,.5),(.42,.56),(.42,.62),(.3,.78),(0,.84)],seg=16,ts=1.); lathe(m,CO,[(.36,0),(.36,.08),(.22,.1)],seg=14)
def flue():
    m=new('K_flue'); lathe(m,SL,[(.28,0),(.26,.06),(.2,.1),(.2,3.4),(.24,3.42),(.24,3.5),(.2,3.52)],seg=14,ts=1.5); lathe(m,SL,[(0,3.95),(.05,3.93),(.34,3.72),(.34,3.69),(0,3.7)][::-1],seg=14); 
    for a in range(3): w=a*2.094; box(m,SL,-.012,3.5,-.012,.012,3.72,.012); tube(m,DK,[(0,2.6,0),(1.3*math.sin(w),0,1.3*math.cos(w))],.006,seg=4)
def piperack():   # three pipes along a wall, 2 m
    m=new('K_piperack')
    for y,r,c in ((.0,.07,(.7,.72,.72)),(.2,.045,(.75,.3,.18)),(.36,.055,(.35,.45,.5))): tube(m,SL,[(-1,y,.17),(1,y,.17)],r,seg=10,ts=1.,col=c)
    for x in (-.5,): box(m,SL,x-.03,-.14,-.02,x+.03,.5,.03,ts=1.); box(m,SL,x-.025,-.13,0,x+.025,-.08,.3,ts=1.)
    for y,r in ((0,.1),(.36,.08)): k=len(m.L); lathe(m,SL,[(0,-.03),(r,-.03),(r,.03),(0,.03)],seg=12); m.tf(rz(math.pi/2),(.45,y,.17),since=k)
def pipedown():
    m=new('K_pipedown'); tube(m,SL,[(0,0,.14),(0,1,.14)],.07,seg=10,col=(.7,.72,.72))
def ladder():   # 1 m of ladder
    m=new('K_ladder')
    for x in (-.22,.22): box(m,SL,x-.02,0,.14,x+.02,1,.18,ts=1.); box(m,SL,x-.015,.48,0,x+.015,.52,.16,ts=1.)
    for i in range(4): y=.125+i*.25; tube(m,SL,[(-.22,y,.16),(.22,y,.16)],.012,seg=6)
def cage():
    m=new('K_cage'); f=lambda a:(.34*math.sin(a),.18+.36*(1-math.cos(a))); 
    for y in (0.,.5): pts=[(.34*math.cos(a),y,.2+.55*math.sin(a)) for a in np.linspace(0,math.pi,13)]; tube(m,SL,pts,.012,seg=5)
    for a in np.linspace(.35,math.pi-.35,5): x,z=.34*math.cos(a),.2+.55*math.sin(a); box(m,SL,x-.01,0,z-.01,x+.01,1,z+.01)
def rail():
    m=new('K_rail')
    for y in (.55,1.05): tube(m,SL,[(-1,y,0),(1,y,0)],.02,seg=6)
    for x in (-.98,): tube(m,SL,[(x,0,0),(x,1.05,0)],.022,seg=6)
    box(m,SL,-1,0,-.01,1,.1,.01)
def mast():
    m=new('K_floodmast'); lathe(m,SL,[(.2,0),(.2,.1),(.11,.12),(.06,9)],seg=10); box(m,SL,-1.1,8.9,-.05,1.1,9.0,.05,ts=1.)
    for x in (-.95,-.35,.35,.95):
        k=len(m.L); box(m,SL,-.2,-.14,-.08,.2,.14,.06,ts=1.,bev=.02); box(m,BU,-.17,-.11,.06,.17,.11,.07); m.tf(rx(.5),(x,8.7,.12),since=k)
def lattice(m,x,z,w0,w1,h,n,r=.035,y0=0.):
    c=lambda i,s:(lambda w:np.array([x+s[0]*w,y0+h*i/n,z+s[1]*w]))((w0+(w1-w0)*i/n)/2); S=[(1,1),(-1,1),(-1,-1),(1,-1)]
    for s in S: tube(m,SL,[c(0,s),c(n,s)],r,seg=6)
    for i in range(n):
        for a in range(4):
            p,q=S[a],S[(a+1)%4]; tube(m,SL,[c(i+1,p),c(i+1,q)],r*.55,seg=4); tube(m,SL,[c(i,p) if (i+a)%2 else c(i,q),c(i+1,q) if (i+a)%2 else c(i+1,p)],r*.5,seg=4)
def watertower():
    m=new('K_watertower'); lattice(m,0,0,3.7,2.8,9.5,5,.07); lathe(m,CR,[(.0,8.9),(.8,8.95),(2.2,10.0),(2.2,13.4)],seg=32,ts=2.); lathe(m,SL,[(2.2,13.35),(2.45,13.4),(2.45,13.5),(2.2,13.55),(1.2,14.4),(.2,14.8),(0,14.82)],seg=32,ts=2.); 
    for y in (10.1,11.2,12.3,13.3): lathe(m,SL,[(2.2,y-.05),(2.24,y-.04),(2.24,y+.04),(2.2,y+.05)],seg=32)
    lathe(m,SL,[(2.2,9.75),(3.0,9.78),(3.0,9.86),(2.2,9.88)],seg=32); 
    for y in (10.35,10.85): tube(m,SL,[(2.98*math.sin(a),y,2.98*math.cos(a)) for a in np.linspace(0,2*math.pi,33)],.02,seg=5)
    for i in range(16): a=i*math.pi/8; tube(m,SL,[(2.98*math.sin(a),9.8,2.98*math.cos(a)),(2.98*math.sin(a),10.85,2.98*math.cos(a))],.02,seg=5)
    tube(m,SL,[(0,0,0),(0,9,0)],.22,seg=12); 
    for x in (-.2,.2): tube(m,SL,[(x,0,1.95),(x,9.8,1.75)],.022,seg=5)
    for i in range(36): t=i/36; tube(m,SL,[(-.2,9.8*t,1.95-.2*t),(.2,9.8*t,1.95-.2*t)],.012,seg=4)
def silo():
    m=new('K_silo'); p=[(1.8,0)]; 
    for i in range(12): y=i*.9; p+=[(1.8,y+.8),(1.86,y+.82),(1.86,y+.9),(1.8,y+.92)]
    p+=[(1.8,11.2),(1.7,11.4),(.5,12.3),(.35,12.35),(.35,12.6),(0,12.62)]; lathe(m,CR,p,seg=30,ts=2.); 
    for x in (-.22,.22): tube(m,SL,[(x,0,1.98),(x,11.6,1.98)],.022,seg=5)
    for i in range(44): tube(m,SL,[(-.22,.2+i*.26,1.98),(.22,.2+i*.26,1.98)],.012,seg=4)
    for y in (3,5,7,9,11): tube(m,SL,[(.36*math.cos(a),y,1.98+.6*math.sin(a)) for a in np.linspace(0,math.pi,9)],.013,seg=4)
def pipebridge():   # spans a road of 6 m, bottom at 0
    m=new('K_pipebridge')
    for z in (-.4,.4):
        for y in (0,.7): box(m,SL,-3,y,z-.05,3,y+.1,z+.05,ts=1.)
        for i in range(6): x=-3+i; box(m,SL,x-.03,.1,z-.03,x+.03,.7,z+.03,ts=1.); tube(m,SL,[(x,.1,z),(x+1,.7,z)] if i%2 else [(x,.7,z),(x+1,.1,z)],.025,seg=5)
    for i in range(7): box(m,SL,-3+i-.04,0,-.4,-3+i+.04,.06,.4,ts=1.)
    for z,r,c in ((-.2,.13,(.75,.76,.75)),(.05,.08,(.75,.3,.18)),(.26,.1,(.35,.45,.5))): tube(m,SL,[(-3,.1+r,z),(3,.1+r,z)],r,seg=12,ts=1.,col=c)
def campanile():
    m=new('K_campanile'); a=1.75
    box(m,BK,-a,0,-a,a,10.6,a,ts=2.,bev=.04,skip='-y')
    for i in range(4):
        k=len(m.L)
        for x in (-a,a-.36): box(m,PS,x,0,a-.04,x+.36,10.6,a+.07,bev=.02)
        for y in (3.4,7.0): box(m,PS,-a-.02,y,a-.02,a+.02,y+.22,a+.12,bev=.03)
        for y in (4.4,8.0): q=len(m.L); archwall(m,PS,.8,1.6,.36,1.2,.1,z=a+.06,back=(.05,.045,.04),bmat=DK); m.tf(t=(0,y,0),since=q)
        q=len(m.L); archwall(m,PS,3.3,3.4,1.5,2.75,.45,z=a-.05); m.tf(t=(0,11.0,0),since=q); 
        for x in (-.55,.55): pass
        box(m,PS,-.75,11.0,a-.38,.75,11.75,a-.24,bev=.02); m.tf(ry(i*math.pi/2),since=k)
    for y,o,h in ((10.55,.14,.18),(10.73,.28,.2),(10.93,.1,.12),(14.3,.1,.16),(14.46,.28,.22)): box(m,PS,-a-o,y,-a-o,a+o,y+h,a+o,bev=.04)
    lathe(m,BR,[(.05,12.6),(.62,12.62),(.6,12.72),(.44,13.0),(.36,13.5),(.2,13.7),(0,13.74)],seg=20,ts=1.); box(m,WD,-1.4,13.7,-.08,1.4,13.88,.08,ts=1.)
    lathe(m,RF,[(2.95,14.66),(0,17.0)],seg=4,flat=True,ts=2.); m.L[-1]; 
    n=8
    k=len(m.L)-4; m.tf(ry(math.pi/4),since=k); lathe(m,PS,[(.14,16.8),(.14,17.15),(0,17.3)],seg=10); tube(m,DK,[(0,17.2,0),(0,18.5,0)],.03,seg=5); tube(m,DK,[(-.35,18.05,0),(.35,18.05,0)],.028,seg=5)
def chapel():
    m=new('K_chapel'); a=1.7; box(m,PL,-a,0,-a,a,9.6,a,bev=.05,skip='-y',col=(1,1,1))
    for i in range(4):
        k=len(m.L)
        for x in (-a,a-.3): box(m,ST,x,0,a-.04,x+.3,9.6,a+.06,ts=1.5,bev=.02)
        q=len(m.L); archwall(m,PS,1.5,2.3,.8,1.75,.12,z=a+.06,back=(.06,.05,.045),bmat=DK); m.tf(t=(0,6.6,0),since=q)
        for j in range(6): box(m,WD,-.38,6.75+j*.24,a-.03,.38,6.87+j*.24,a+.03,ts=1.)
        q=len(m.L); lathe(m,PS,[(0,0),(.62,0),(.64,.04),(.62,.08),(.5,.09)],seg=26); lathe(m,DK,[(.5,.08),(0,.085)],seg=20,col=(3,3,2.8)); m.tf(rx(math.pi/2),(0,5.2,a+.0),since=q); box(m,BR,-.02,5.2,a+.09,.02,5.62,a+.1); q=len(m.L); box(m,BR,-.02,0,0,.02,.32,.01); m.tf(rz(-1.9),(0,5.2,a+.1),since=q)
        m.tf(ry(i*math.pi/2),since=k)
    for y,o,h in ((9.5,.12,.16),(9.66,.3,.22)): box(m,PS,-a-o,y,-a-o,a+o,y+h,a+o,bev=.04)
    lathe(m,RF+'g',[(2.35,9.88),(1.5,10.5),(1.25,11.0),(1.25,11.7)],seg=8,flat=True,ts=2.); lathe(m,RF+'g',[(1.3,11.7),(1.75,12.1),(1.95,12.6),(1.8,13.2),(1.2,13.8),(.55,14.3),(.28,14.9),(.14,15.6),(0,15.62)],seg=8,flat=True,ts=2.)
    lathe(m,SW_,[(1.98,12.62),(1.86,13.24),(1.26,13.86),(.6,14.35),(.3,14.9),(0,15.0)],seg=16,ts=2.); lathe(m,SW_,[(2.3,9.98),(1.55,10.6),(1.27,10.95),(0,10.96)],seg=16,ts=2.); finial(m,15.5,.8)
def radiomast():
    m=new('K_radiomast'); lattice(m,0,0,1.5,.5,17,14,.045); tube(m,SL,[(0,17,0),(0,20.5,0)],.035,seg=6); lathe(m,LN,[(.1,20.45),(.13,20.55),(.13,20.7),(0,20.78)],seg=10,col=(1,.06,.03)); box(m,CO,-1.3,-.3,-1.3,1.3,.12,1.3)
    for y,a,r in ((11.2,.4,.75),(13.4,2.6,.55),(15.0,4.6,.6)): k=len(m.L); lathe(m,SL,[(0,-.24),(r*.5,-.2),(r,0),(r,.05),(r*.5,-.13),(0,-.17)],seg=22,ts=1.); lathe(m,SL,[(.03,-.2),(.03,.2),(0,.2)],seg=6); m.tf(rx(math.pi/2),(0,0,.75),since=k); m.tf(ry(a),(0,y,0),since=k)
    for y in (12.3,14.2):
        for a in (.0,2.09,4.19): k=len(m.L); box(m,SL,-.09,-.7,.6,.09,.7,.68,ts=1.,bev=.02); m.tf(ry(a+1),(0,y,0),since=k)
def firewood():
    m=new('K_firewood'); R=rnd(8); r=.075
    for j in range(7):
        for i in range(13): x=-.93+i*.153+(j%2)*.076; k=len(m.L); q=r*(.85+.25*R.rand()); lathe(m,WD,[(q,0),(q,.3)],seg=7,ts=.6,flat=True,col=(.62,.55,.48)); lathe(m,WD,[(q,.3),(0,.301)],seg=7,ts=.3,flat=True,col=(1,.95,.8)); m.tf(rx(math.pi/2),(x,.1+j*.135,R.rand()*.03),since=k)
    for x in (-1.04,1.04): box(m,WD,x-.03,0,.0,x+.03,1.25,.3,ts=1.)
    k=len(m.L); box(m,WD,-1.2,0,0,1.2,.03,.46,ts=1.); box(m,SW_,-1.22,.03,0,1.22,.1,.47,bev=.03); m.tf(rx(.22),(0,1.3,0),since=k)
def chimney():
    m=new('K_chimney'); box(m,BK,-.38,-1.2,-.38,.38,1.3,.38,ts=1.5,bev=.02,skip='-y'); box(m,CO,-.46,1.3,-.46,.46,1.42,.46,bev=.02); 
    for x in (-.17,.17): k=len(m.L); lathe(m,RF,[(.13,0),(.11,.34),(.13,.36),(.09,.36),(.09,.2)],seg=12,ts=1.); m.tf(t=(x,1.42,0),since=k)
def chimneysnow(): m=new('K_chimneysnow'); m.put(K['K_chimney']); box(m,SW_,-.45,1.41,-.45,.45,1.52,.45,bev=.05)
def cablecar():   # one cabin on 24 m of rope
    m=new('K_cablecar')
    for z in (-.12,.12): tube(m,DK,[((t-.5)*24,-.9*(1-(2*t-1)**2),z) for t in np.linspace(0,1,25)],.022,seg=6)
    y=-.88; box(m,SL,-.35,y,-.16,.35,y+.14,.16,ts=1.); tube(m,SL,[(0,y,0),(0,y-1.5,0)],.05,seg=8); y-=1.5
    box(m,LN+'r',-1.3,y-.25,-.9,1.3,y,.9,bev=.12); box(m,LN+'r',-1.35,y-2.35,-.95,1.35,y-1.35,.95,bev=.1); box(m,GL,-1.27,y-1.4,-.87,1.27,y-.2,.87)
    for x in (-1.25,-.45,.45,1.25):
        for z in (-.86,.86): box(m,SL,x-.04,y-1.4,z-.04,x+.04,y-.2,z+.04)
    box(m,SW_,-1.28,y,-.88,1.28,y+.12,.88,bev=.06)
def lights():   # bulbs over a street, 6 m
    m=new('K_lights'); f=lambda t:np.array([(t-.5)*6,-.5*(1-(2*t-1)**2),0]); tube(m,DK,[f(t) for t in np.linspace(0,1,21)],.008,seg=5)
    for i in range(12): p=f((i+.5)/12); lathe(m,DK,[(.02,0),(.02,.06),(0,.06)],seg=6); m.tf(t=p-[0,.06,0],since=len(m.L)-1); lathe(m,BU,[(0,-.09),(.03,-.075),(.038,-.045),(.02,0)],seg=8); m.tf(t=p-[0,.05,0],since=len(m.L)-1)
def lanterns():   # paper lanterns
    m=new('K_lanterns'); f=lambda t:np.array([(t-.5)*6,-.45*(1-(2*t-1)**2),0]); tube(m,DK,[f(t) for t in np.linspace(0,1,21)],.008,seg=5); C=[(1,.16,.08),(1,.62,.12),(.2,.5,1),(.35,1,.4),(1,.9,.75)]
    for i in range(7):
        p=f((i+.5)/7)-[0,.3,0]; r=.17; lathe(m,LN,[(.09,-.2)]+[(r*math.cos(a),.19*math.sin(a)) for a in np.linspace(-1,1,9)]+[(.09,.2)],seg=14,col=C[i%5]); m.tf(t=p,since=len(m.L)-1)
        for y in (-.21,.19): lathe(m,DK,[(0,y-.015),(.095,y-.015),(.095,y+.02),(0,y+.02)],seg=10); m.tf(t=p,since=len(m.L)-1)
        tube(m,DK,[p+[0,.2,0],p+[0,.31,0]],.005,seg=4)
def washing():
    m=new('K_washing'); f=lambda t:np.array([(t-.5)*6,-.22*(1-(2*t-1)**2),0]); tube(m,DK,[f(t) for t in np.linspace(0,1,15)],.007,seg=4); R=rnd(12); x=.12
    for w,h,c in ((.13,.95,(.9,.9,.88)),(.07,.6,(.25,.4,.6)),(.07,.62,(.7,.2,.16)),(.15,1.05,(.88,.84,.74)),(.06,.5,(.9,.75,.3)),(.09,.7,(.35,.45,.4)),(.12,.9,(.92,.92,.95))):
        ph=R.rand()*6; grid(m,CL,lambda u,v,x=x,w=w,h=h,ph=ph:tuple(f(x+(1-u)*w)+np.array([0,-v*h,.06*v*math.sin(u*7+ph)+.05*v*v])),10,6,uv=(w*4,h),col=c); x+=w+.018
def banner(name,W,H,c):
    m=new(name); grid(m,CL,lambda u,v:((.5-u)*W,-v*H-(.35*(1-abs(2*u-1)) if v>.999 else 0),.1+.035*math.sin(v*7+u*3)*v+.02*math.sin(u*9)*v),8,16,uv=(W/1.2,H/1.2),col=c); 
    grid(m,CL,lambda u,v:((.5-u)*W*.42,-H*.18-v*H*.34,.118+.035*math.sin((.18+v*.34)*7+.5*3)*(.18+v*.34)+.012),6,6,uv=(.4,.4),col=(.86,.78,.56)); tube(m,WD,[(-W/2-.12,.01,.1),(W/2+.12,.01,.1)],.028,seg=7); 
    for x in (-W/2,W/2): box(m,DK,x-.02,-.01,-.02,x+.02,.03,.1)
def leaves(name,W,H,D,n,seed,row,hang=0.):   # climbing plant: cards in a loose blanket, denser at its middle; row picks the picture
    m=new(name); R=rnd(seed); P=[];N=[];U=[];C=[];I=[]; blobs=[(R.rand()*.7+.15,R.rand(),.16+.2*R.rand()) for _ in range(9)]
    k=0; tries=0
    while k<n and tries<n*30:
        tries+=1; u,v=R.rand(),R.rand()
        if not any((u-a)**2+((v-b)*H/W)**2<r*r for a,b,r in blobs) and R.rand()>.12: continue
        x=(u-.5)*W; y=v*H; z=.03+D*R.rand()**1.4; s=.13+.10*R.rand(); q=ry((R.rand()-.5)*1.5)@rx((R.rand()-.6)*.9)@rz(R.rand()*6.28); c=(.72+.28*R.rand())*(.55+.45*min(1,z/D+.25)); a=R.randint(4)
        for dx,dy in ((-1,-1),(1,-1),(1,1),(-1,1)): P.append(q@np.array([dx*s,dy*s,0])+[x,y,z]); N.append(q@np.array([dx*.35,dy*.35+.25,1])); U.append([(a+(dx+1)/2)/4,(row+(1-dy)/2)/4]); C.append((c,c,c))
        I+=[[k*4,k*4+1,k*4+2],[k*4,k*4+2,k*4+3]]; k+=1
    m.add(LF,P,N,U,I); m.L[-1][4]=np.array(C,'f4'); R2=rnd(seed+1)
    for i in range(4):
        x=(R2.rand()-.5)*W*.6; pts=[(x+.22*math.sin(j*.9+i)+(R2.rand()-.5)*.1,j*H/9,.03) for j in range(10)]; tube(m,WD,pts,.016,seg=5,col=(.6,.5,.4))
def flowerbox():
    m=new('K_flowerbox'); box(m,RF,-.5,0,.02,.5,.18,.24,ts=1.,bev=.015); R=rnd(2); q=len(m.L); K_=K; t=M(); P=[];N=[];U=[];C=[];I=[]
    for k in range(46):
        s=.09+.05*R.rand(); w=ry((R.rand()-.5)*2.4)@rx((R.rand()-.6)*1.2)@rz(R.rand()*6); p=np.array([(R.rand()-.5)*.95,.14+.22*R.rand()-(.2 if R.rand()<.25 else 0),.1+.2*R.rand()]); c=.7+.3*R.rand(); row=1 if R.rand()<.4 else 0; a=R.randint(4)
        for dx,dy in ((-1,-1),(1,-1),(1,1),(-1,1)): P.append(w@np.array([dx*s,dy*s,0])+p); N.append(w@np.array([dx*.3,dy*.3+.3,1])); U.append([(a+(dx+1)/2)/4,(row+(1-dy)/2)/4]); C.append((c,c,c))
        I+=[[k*4,k*4+1,k*4+2],[k*4,k*4+2,k*4+3]]
    m.add(LF,P,N,U,I); m.L[-1][4]=np.array(C,'f4')
def cypress():
    m=new('K_cypress'); R=rnd(6); P=[];N=[];U=[];C=[];I=[]; H=8.5
    for k in range(620):
        v=R.rand()**.85; r=.85*math.sin(min(1,v*1.25+.12)*math.pi*.5)*(1-v)**.55*(.55+.45*R.rand()); a=R.rand()*6.283; s=.34-.14*v; w=ry(a+(R.rand()-.5)*.8)@rx(-.35+(R.rand()-.5)*.5)@rz((R.rand()-.5)*.8); p=np.array([r*math.sin(a),.5+v*H,r*math.cos(a)]); c=(.45+.55*r/.85)*(.75+.25*R.rand()); i=R.randint(4)
        for dx,dy in ((-1,-1),(1,-1),(1,1),(-1,1)): P.append(w@np.array([dx*s*.7,dy*s*1.3,0])+p); N.append([math.sin(a)+dx*.2,.35,math.cos(a)]); U.append([(i+(dx+1)/2)/4,(2+(1-dy)/2)/4]); C.append((c,c,c))
        I+=[[k*4,k*4+1,k*4+2],[k*4,k*4+2,k*4+3]]
    m.add(LF,P,N,U,I); m.L[-1][4]=np.array(C,'f4'); lathe(m,WD,[(.13,0),(.09,1.2),(.02,8)],seg=8,col=(.5,.45,.4))
def leaftex():   # 4 x 4 pictures: ivy, bougainvillea, cypress sprays, spare
    S=512; W=Image.new('RGBA',(S*4,S*4),(0,0,0,0)); R=rnd(5)
    def leaf(d,x,y,r,a,c,lob):
        p=[]; 
        for t in np.linspace(0,2*math.pi,26,endpoint=False): q=r*(.62+.38*abs(math.cos(t*lob/2))**.7)*(1.25 if abs(math.sin(t/2))<.3 else 1); p.append((x+q*math.cos(t+a),y+q*math.sin(t+a)*.92))
        d.polygon(p,fill=(*c,255)); d.line([(x-r*.7*math.cos(a),y-r*.7*math.sin(a)),(x+r*.95*math.cos(a),y+r*.95*math.sin(a))],fill=(*[min(255,int(v*1.35)+12) for v in c],255),width=4)
    for i in range(4):
        for row in range(3):
            im=Image.new('RGBA',(S,S),(0,0,0,0)); d=ImageDraw.Draw(im)
            if row<2:
                for k in range(26):
                    a=R.rand()*6.28; rr=(R.rand()**.6)*S*.36; x,y=S/2+rr*math.cos(a),S/2+rr*math.sin(a); b=.55+.55*R.rand()
                    c=(int(52*b),int(84*b),int(30*b)) if row==0 or k<9 else (int(205*b+20),int((38+30*R.rand())*b),int(112*b)); leaf(d,x,y,S*(.075+.045*R.rand()) if row==0 or k<9 else S*(.05+.03*R.rand()),R.rand()*6.28,tuple(min(255,v) for v in c),5 if row==0 else 3)
            else:
                for k in range(150):
                    x=S/2+(R.rand()-.5)*S*.5; y=S*(.95-.88*R.rand()); w=(1-abs(y/S-.55)*1.5)*S*.32; x=S/2+(R.rand()-.5)*2*max(8,w); a=-math.pi/2+(x-S/2)/S*1.7+(R.rand()-.5)*.5; l=S*(.07+.07*R.rand()); b=.55+.6*R.rand(); d.line([(x,y),(x+l*math.cos(a),y+l*math.sin(a))],fill=(int(40*b),int(66*b),int(34*b),255),width=int(9+6*R.rand()))
            W.paste(im,(i*S,row*S))
    A=np.asarray(W).copy(); rgb=Image.fromarray(A[...,:3]); al=Image.fromarray(A[...,3]); bl=np.asarray(rgb.filter(ImageFilter.GaussianBlur(10))).astype('f4'); w=np.asarray(al.filter(ImageFilter.GaussianBlur(10))).astype('f4')[...,None]/255.; fill=bl/np.maximum(w,.02); m_=A[...,3:]>0; A[...,:3]=np.where(m_,A[...,:3],np.clip(fill,0,255)); return Image.fromarray(A)
def build2():
    hvac();vent();flue();piperack();pipedown();ladder();cage();rail();mast();watertower();silo();pipebridge();campanile();chapel();radiomast();firewood();chimney();chimneysnow();cablecar();lights();lanterns();washing()
    banner('K_banner0',.95,3.1,(.42,.05,.05)); banner('K_banner1',.95,3.1,(.07,.12,.3)); banner('K_banner2',.8,2.3,(.5,.36,.1))
    leaves('K_ivy0',2.6,3.6,.16,230,1,0); leaves('K_ivy1',1.7,5.2,.18,230,2,0); leaves('K_ivy2',3.6,2.3,.2,240,3,0); leaves('K_boug0',2.4,3.4,.24,230,4,1); leaves('K_boug1',3.4,2.0,.28,230,5,1); flowerbox(); cypress()
    for a,b in (('K_drift0','K_snowdrift0'),('K_drift1','K_snowdrift1'),('K_drift2','K_snowdrift2')):
        m=new(b); m.put(K[a],k=(1,1.5,1)); 
        for q in m.L: q[0]=SW_
EM=lambda c,k:dict(plain([.8,.8,.8],.6),em=[v*k for v in c])
MATS2={CO:surf('concrete_wall_008',[1.1,1.1,1.05]),CR:surf('corrugated_iron_02',[1.,1.,1.]),SL:plain([.42,.44,.45],.52,.3),BK:surf('plaster_brick_01',[1.25,1.15,1.05]),RF:surf('worn_plaster_wall',[1.9,.85,.5]),RF+'g':surf('worn_plaster_wall',[.55,.72,.62]),SW_:plain([.86,.89,.94],.75),LF:dict(surf('x',[1.35,1.35,1.35]),map='k_leaves',nor=None,arm=None,surf=0,rough=.75,mode='masked',two=True),BU:EM((1,.72,.4),6.),LN:EM((1,1,1),3.),LN+'r':plain([.55,.06,.05],.35),GL:plain([.03,.04,.05],.08)}
