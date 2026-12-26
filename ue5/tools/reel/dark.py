"""Writes the script of the opening: fragments of one round, filmed in a black studio with a lamp or two. Metres: x, height, z."""
import json
X,Z=-60.,-60.   # well away from the map
def p(x,h,z): return [X+x,h,Z+z]
AMB=[1.,.46,.13]; COLD=[.42,.62,1.]; RED=[1.,.03,.015]; BONE=[1.,.86,.68]
def lamp(at,aim,cd,col,w=60,h=60,**k): return dict(at=p(*at),aim=p(*aim),cd=cd,col=col,w=w,h=h,**{a:(p(*b) if a in('to','aimTo') else b) for a,b in k.items()})
floor=dict(mesh='plane',mat='I/MI_V_crate_floor',at=p(0,0,0),scale=40)
S=[]
def shot(name,len,cam,look,fov,lights,camTo=None,lookTo=None,focus=None,fstop=1.4,speed=(0,1),**k):
    d=dict(name=name,len=len,warm=k.pop('warm',2.),speed=list(speed),dark=1,cam=p(*cam),camTo=p(*(camTo or cam)),look=p(*look),lookTo=p(*(lookTo or look)),focus=p(*(focus or look)),fov=fov,fstop=fstop,shake=k.pop('shake',.25),blur=k.pop('blur',.5),bloom=k.pop('bloom',1.1),ev=k.pop('ev',0.),lights=lights,**k); S.append(d)
man=lambda team,gun,at,yaw=0,**k: dict(team=team,gun=gun,at=p(*at),yaw=yaw,**{a:(p(*b) if a=='to' else b) for a,b in k.items()})
K=6.  # small things are filmed six times their size: a lens this close would see nothing but blur
def thing(mesh,at=(0,0,0),**k): return dict(mesh=mesh,mid=1,scale=K,at=p(at[0]*K,2+at[1]*K,at[2]*K),**k)
def small(name,len,cam,look,fov,lights,camTo=None,lookTo=None,**k):
    q=lambda v:(v[0]*K,2+v[1]*K,v[2]*K); shot(name,len,q(cam),q(look),fov,[lamp(q(l[0]),q(l[1]),l[2]*K*K,l[3],l[4]*K,l[5]*K,reach=4000,**{a:(q(b) if a in('to','aimTo') else b) for a,b in (l[6] if l[6:] else {}).items()}) for l in lights],camTo=q(camTo or cam),lookTo=q(lookTo or look),**k)
# 1 the pulse: the charge in the dark, seen only while its light is on
shot('pulse',2.6,(.46,.17,.52),(0,.08,0),30,[lamp((-.8,.9,-.9),(0,.1,0),1.6,COLD,20,90)],camTo=(.34,.13,.42),bomb=p(0,0,0),bombYaw=25,beepEvery=.8,led=90,things=[floor],fstop=3.2)
# 2 hands at work over it
shot('hands',2.4,(.80,.36,.50),(.42,.20,-.02),36,[lamp((-.5,1.3,-.9),(.4,.2,0),9,AMB,20,70),lamp((1.6,.5,-.6),(.4,.3,0),2.5,COLD,20,60)],camTo=(.72,.30,.56),bomb=p(.45,0,0),bombYaw=80,beepEvery=.5,led=14,things=[floor],men=[man(0,0,(0,0,0),0,busyAt=-9,pitch=-30,bare=1)],speed=(0,.7),fstop=2.4)
# 3 a face, the light passing over it (written around the head: 1.6 up is the top of the neck)
shot('eye',2.2,(.72,1.57,.42),(.09,1.555,.02),17,[lamp((-.5,2.0,-.8),(.08,1.55,0),14,AMB,14,60,to=(1.1,1.8,-.55)),lamp((.3,1.75,1.2),(.08,1.55,0),.5,COLD,30,60)],camTo=(.70,1.565,.46),men=[man(0,0,(0,0,0),0)],speed=(0,.35),fstop=2.8,head=1)
shot('eye2',2.0,(.85,1.50,.22),(.08,1.545,0),17,[lamp((.52,1.12,.05),(.08,1.54,0),2.2,RED,6,6,keys=[0,1,.16,1,.22,0,.7,0,.76,1,.92,1,.98,0,1.4,0,1.46,1,1.62,1,1.68,0]),lamp((-.8,2.1,-.7),(.05,1.68,0),8,COLD,14,70)],camTo=(.70,1.66,.20),men=[man(1,2,(0,0,0),0)],fstop=2.8,head=1)
# 4 three men against the light
back=lambda cd:[lamp((-11,1.5,0),(0,1.3,0),cd,AMB,200,150,reach=3200,air=1.3)]
shot('walk',2.8,(3.6,.42,.5),(0,1.25,0),34,back(1100),camTo=(3.4,.44,.35),men=[man(1,2,(-4.2,0,-.1),0,to=(3,0,-.1),go=-1,run=1.7),man(1,2,(-5.6,0,-1.4),0,to=(3,0,-1.4),go=-1,run=1.7),man(1,4,(-6.2,0,1.3),0,to=(3,0,1.3),go=-1,run=1.7)],haze=.09,things=[floor],speed=(0,.4),fstop=2.8)
# 5 shots: a man who is only there while he fires
F=[.10,.21,.32,.62,.73]
shot('fire',1.4,(.50,1.54,1.25),(.52,1.52,0),44,[lamp((1.25,1.6,.25),(0,1.5,0),60,[1.,.62,.28],10,10,flash=F,die=34),lamp((-1.0,2.3,-1.),(.2,1.5,0),4,COLD,12,80)],men=[man(0,0,(0,0,0),0,fire=F)],speed=(0,.55),fstop=2.4,shake=.8)
# 6 brass, turning as it falls
br=lambda at,v,rot,spin: thing('Case_rifle',at,mat='M_Brass',v=[v[0]*K,v[1]*K,v[2]*K],g=2.*K,rot=rot,spin=spin)
small('brass',2.0,(0,0,.26),(0,0,0),22,[((-.3,.35,-.25),(0,0,0),3,AMB,6,40),((.35,.0,-.2),(0,0,0),1.6,COLD,6,40),((0,.3,.3),(0,0,0),.25,BONE,20,20)],speed=(0,.08),warm=0.,fstop=2.4,things=[br((-.022,.030,.0),(.10,.0,0),[20,30,0],[620,150,90]),br((.030,.055,-.05),(.03,-.05,.02),[-40,80,0],[-480,250,0]),br((-.05,.075,.03),(.16,-.1,0),[70,10,0],[380,-300,0])])
# 7 a light running along a rifle
small('steel',1.8,(-.05,.02,.62),(-.02,.01,0),30,[((-.7,.30,.12),(-.45,0,0),3.5,BONE,5,30,dict(to=(.7,.30,.12),aimTo=(.45,0,0))),((0,.35,-.4),(0,0,0),1.,AMB,100,6)],camTo=(.07,.02,.60),lookTo=(.10,.01,0),things=[thing('TP_ak')],fstop=3.2)
# 8 a blade turning
small('blade',1.8,(0,.02,.42),(0,0,0),30,[((-.35,.35,.15),(0,0,0),2.2,COLD,6,50),((.35,-.1,-.3),(0,0,0),2.5,AMB,8,50)],things=[thing('TP_karambit',rot=[0,-25,90],spin=[0,42,0])],fstop=2.8)
# 9 one man falls against the light
shot('fall',2.6,(.5,.7,5.0),(.1,.95,0),34,[lamp((0,1.5,-9.5),(0,1.2,0),1000,AMB,200,150,reach=3200,air=1.3)],camTo=(.4,.6,4.7),men=[man(1,2,(0,0,0),0,dieAt=.25)],haze=.09,things=[floor],speed=(0,.7,.9,.35),fstop=2.8)
# 10 one left, on his knee; the pulse gets quicker, then stops
shot('last',3.0,(1.70,.62,1.25),(.36,.42,0),38,[lamp((-1.2,2.3,-1.3),(.2,.6,0),26,COLD,20,90,keys=[0,1,2.2,1,2.32,0]),lamp((2.5,.6,-1.2),(.4,.6,0),4,AMB,20,60,keys=[0,1,2.2,1,2.32,0])],camTo=(1.50,.55,1.08),bomb=p(.45,0,0),bombYaw=80,beepEvery=.22,beepOff=2.2,led=45,things=[floor],men=[man(1,2,(0,0,0),0,busyAt=-9,pitch=-30,bare=1)],fstop=2.8)
import sys
if len(sys.argv)>1:
    for d in S: d['skip']=0 if d['name'] in sys.argv[1:] else 1
json.dump(dict(shots=S),open('/home/claude/ue/BlockStrikeUE/Content/Data/reel.json','w'),indent=1); print(len(S),sum(s['len'] for s in S))
