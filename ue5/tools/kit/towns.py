"""Dresses the other maps: harbour, villa, alpine, and small finishing touches for hanok, castle, office, tube, foundry and tramline. Same rules as desert.py: nothing that changes a layout, a wall or a line of sight.
Also lists where steam, smoke, sparks and blowing dust come from, and which lamps flicker."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from desert import *; import desert; from kit2 import *
def glbs(id):
    for f in sorted(os.listdir('Import2/Meshes')):
        if f.startswith(f'W_{id}_') and f[len(id)+3:-4].isdigit():
            d=open('Import2/Meshes/'+f,'rb').read(); nj=struct.unpack('<I',d[12:16])[0]; yield json.loads(d[20:20+nj]),d,28+nj
class Town:
    def __init__(s,id):
        s.id=id; s.J=json.load(open(f'BlockStrikeUE/Content/Data/Maps/{id}.json')); s.J['props']={k:v for k,v in s.J['props'].items() if not k.startswith('K_')}; s.W,s.H=s.J['w'],s.J['h']; s.HM=np.array(s.J['height']).reshape(s.H,s.W); s.R=np.random.RandomState(zlib.crc32(id.encode())&0xffff); s.solid=s.HM>3.1; s.P={}; s.air=[]; s.used=[]; s.taken=np.zeros((s.H,s.W),bool)
        T=[];near=[]
        for g,d,o in glbs(id):
            for m in g['meshes']:
                for p in m['primitives']:
                    nm=g['materials'][p['material']]['name']; a=g['accessors'][p['attributes']['POSITION']]; v=g['bufferViews'][a['bufferView']]; q=np.frombuffer(d,'<f4',a['count']*3,o+v['byteOffset']).reshape(-1,3); ia=g['accessors'][p['indices']]; i=np.frombuffer(d,'<u4',ia['count'],o+g['bufferViews'][ia['bufferView']]['byteOffset']).reshape(-1,3); T.append(q[i])
                    if any(w in nm for w in ('plank','glass','metal','sign','plain','wood','shutter')): near.append(np.unique((q/.25).round(),axis=0)*.25)
        T=np.concatenate(T); N=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]); s.T=T[N[:,1]>1e-5]   # what a bird could land on
        s.cells={}; lo=(s.T[...,[0,2]].min(1)//2).astype(int); hi=(s.T[...,[0,2]].max(1)//2).astype(int)
        for k in range(len(s.T)):
            for a in range(max(-3,lo[k,0]),min(s.W+3,hi[k,0]+1)):
                for b in range(max(-3,lo[k,1]),min(s.H+3,hi[k,1]+1)): s.cells.setdefault((a,b),[]).append(k)
        for nm,pr in s.J['props'].items():
            if any(k in nm for k in ('grass','weed','stones','rock')): continue
            i=np.array(pr['i']).reshape(-1,13); [near.append(i[:,[0,2,1]]/100+np.array([0,dy,0])) for dy in (0,.6,1.3)]
        s.near=np.unique(np.vstack(near),axis=0)
    def top(s,x,z):   # the roof over a point
        L=s.cells.get((int(x//2),int(z//2)))
        if not L: return None
        t=s.T[L]; a,b,c=t[:,0],t[:,1],t[:,2]; d=(b[:,2]-c[:,2])*(a[:,0]-c[:,0])+(c[:,0]-b[:,0])*(a[:,2]-c[:,2]); d=np.where(abs(d)<1e-9,1e-9,d); u=((b[:,2]-c[:,2])*(x-c[:,0])+(c[:,0]-b[:,0])*(z-c[:,2]))/d; v=((c[:,2]-a[:,2])*(x-c[:,0])+(a[:,0]-c[:,0])*(z-c[:,2]))/d; ok_=(u>=-1e-4)&(v>=-1e-4)&(u+v<=1.0001)
        return float((u*a[:,1]+v*b[:,1]+(1-u-v)*c[:,1])[ok_].max()) if ok_.any() else None
    def put(s,nm,t,yaw=0.,k=(1,1,1),c=(1,1,1),tilt=None):
        assert nm in K,nm
        R3=ry(yaw)@(tilt if tilt is not None else np.eye(3)); M3=SW@R3@SW; T=SW@np.array(t)*100; s.P.setdefault(nm,[]).extend([*[round(float(v),1) for v in T],*quat(M3),round(float(k[0]),4),round(float(k[2]),4),round(float(k[1]),4),*[round(float(v),3) for v in c]])
    def clear(s,c,hw,y0,y1): q=np.abs(s.near-c); return not ((np.maximum(q[:,0],q[:,2])<hw)&(s.near[:,1]>y0)&(s.near[:,1]<y1)).any()
    def runs(s,mind=1.5):
        D={(0,1):0.,(1,0):math.pi/2,(0,-1):math.pi,(-1,0):-math.pi/2}; out=[]
        for (dx,dz),yaw in D.items():
            al=(0,1) if dx else (1,0); seen=set()
            def face(x,z):
                a,b=x+dx,z+dz
                if not(0<=x<s.W and 0<=z<s.H and s.solid[z,x] and 0<=a<s.W and 0<=b<s.H) or s.HM[z,x]-s.HM[b,a]<mind: return None
                return (s.HM[z,x],s.HM[b,a] if s.solid[b,a] else 0.)
            for z in range(s.H):
                for x in range(s.W):
                    f=face(x,z)
                    if not f or (x,z) in seen: continue
                    L=1
                    while face(x+al[0]*L,z+al[1]*L)==f: L+=1
                    for k in range(L): seen.add((x+al[0]*k,z+al[1]*k))
                    out.append(dict(a=np.array([x*2+(2 if dx>0 else 0),0,z*2+(2 if dz>0 else 0)],float),u=np.array([al[0],0,al[1]],float),o=np.array([dx,0,dz],float),L=L*2.,h=f[0],b=f[1],yaw=yaw))
        return out
    def far(s,p,d): return all(math.hypot(p[0]-u[0],p[1]-u[1])>d for u in s.used)
    def lanes(s,wmin,wmax,hmin=4.5):
        for ax in (0,1):
            for a in range(1,(s.H if ax==0 else s.W)-1):
                b=0; N=s.W if ax==0 else s.H; cell=(lambda k,a=a:(a,k)) if ax==0 else (lambda k,a=a:(k,a))
                while b<N:
                    if s.solid[cell(b)]: b+=1; continue
                    e=b
                    while e<N and not s.solid[cell(e)]: e+=1
                    if b>0 and e<N and wmin<=e-b<=wmax and min(s.HM[cell(b-1)],s.HM[cell(e)])>=hmin: c=b+e; yield ((c,a*2+1) if ax==0 else (a*2+1,c)),(0. if ax==0 else math.pi/2),e-b,min(s.HM[cell(b-1)],s.HM[cell(e)])
                    b=e
    def mark(s,nm,sz,near,k=1.,c=(1,1,1),sink=.0,rng=(0,80),behind=False):
        S={q['name']:(q['x'],q['z']) for q in s.J['sites']}; p=S.get(near,(s.W,s.H)) if isinstance(near,str) else near; best=None
        for z in range(0,s.H-sz+1):
            for x in range(0,s.W-sz+1):
                if not s.solid[z:z+sz,x:x+sz].all() or s.taken[z:z+sz,x:x+sz].any(): continue
                c_=((x+sz/2)*2,(z+sz/2)*2); d=math.hypot(c_[0]-p[0],c_[1]-p[1])
                if rng[0]<=d<=rng[1] and (best is None or d<best[0]): best=(d,x,z,c_)
        if not best: print(s.id,'no room for',nm); return None
        _,x,z,c_=best; s.taken[z:z+sz,x:x+sz]=True; hs=[s.top(c_[0]+a*sz*.8,c_[1]+b*sz*.8) for a in (-1,0,1) for b in (-1,0,1)]; hs=[h for h in hs if h is not None]; y=(min(hs) if hs else s.HM[z,x])-sink; s.put(nm,(c_[0],y,c_[1]),s.R.randint(4)*math.pi/2,(k,k,k),c); return (c_[0],y,c_[1])
    def roof(s,fn):
        for z in range(1,s.H-1):
            for x in range(1,s.W-1):
                if s.solid[z,x] and not s.taken[z,x] and (s.HM[max(0,z-3):z+4,max(0,x-3):x+4]<s.HM[z,x]-1.5).any():
                    X,Z=x*2+1.,z*2+1.; h=[s.top(X+a,Z+b) for a,b in ((0,0),(-.8,0),(.8,0),(0,.8),(0,-.8))]
                    if None in h: continue
                    fn(x,z,X,Z,h[0],max(h)-min(h)<.12,s.R.rand())
    def add(s,kind,p,every=1.,size=1.): s.air.append([kind,round(float(p[0])*100,1),round(float(p[2])*100,1),round(float(p[1])*100,1),every,size])
    def save(s,wisp=0,flick=0.,motes=0):
        SMALL=('K_bracket','K_drift','K_snowdrift','K_ladder','K_cage','K_flowerbox','K_vent','K_piperack','K_pipedown','K_rail'); SOFT=('K_shade','K_flags','K_cable','K_laundry','K_antenna','K_drift','K_snowdrift','K_rug','K_ivy','K_boug','K_flowerbox','K_cypress','K_lights','K_lanterns','K_washing','K_banner')
        for nm,i in s.P.items(): s.J['props'][nm]=dict(small=False,soft=nm.startswith(SOFT),far=8000 if nm.startswith(SMALL) else 0,i=i)
        s.J['air']=s.air; s.J['wisp']=wisp; s.J['motes']=motes; s.J['flicker']=flick
        json.dump(s.J,open(f'BlockStrikeUE/Content/Data/Maps/{s.id}.json','w'),separators=(',',':')); print(s.id,{k:len(v)//13 for k,v in s.P.items()},'air',len(s.air),flush=True)
def harbor():
    t=Town('harbor_night'); R=t.R; GY=[(.75,.78,.78),(.55,.6,.62),(.8,.62,.4),(.5,.58,.5)]
    a=t.mark('K_watertower',2,'A',1.,(.78,.82,.82),rng=(8,60)); b=t.mark('K_silo',2,'B',1.,(.86,.87,.84),rng=(6,60)); b2=t.mark('K_silo',2,'B',1.,(.8,.82,.8),rng=(6,60)); t.mark('K_floodmast',1,'mid',1.,(.8,.8,.8)); t.mark('K_floodmast',1,'A',1.,(.8,.8,.8),rng=(12,60))
    def f(x,z,X,Z,h,flat,v):
        if not flat: 
            if v<.05: t.put('K_vent',(X,h-.08,Z),0,(1,1.2,1),GY[0])
            return
        if v<.09: t.put('K_hvac',(X,h,Z),R.randint(4)*math.pi/2,(.8,.95,.9),GY[R.randint(2)]); R.rand()<.4 and t.add('steam',(X,h+1.3,Z),.5,.8)
        elif v<.17: t.put('K_vent',(X+R.rand()-.5,h,Z+R.rand()-.5),0,(1,1,1),GY[R.randint(4)])
        elif v<.21: t.put('K_flue',(X,h,Z),R.rand()*6,(1,.8+.4*R.rand(),1),GY[R.randint(3)]); t.add('smoke',(X,h+3.8,Z),.7,.8)
        elif v<.24: t.put('K_antenna',(X,h,Z),R.rand()*3,(1,1,1),(.6,.6,.6))
    t.roof(f)
    for r in t.runs():
        L,h,b=r['L'],r['h'],r['b']; at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0])
        if b>0: continue
        if h>=5.2 and L>=6 and R.rand()<.5:
            y=h-1.5
            for i in range(int(L/2)): t.clear(at(i*2+1,y),.9,y-.25,y+.6) and t.put('K_piperack',at(i*2+1,y),r['yaw'],(1.001,1,1))
        if L>=4 and h>=4.5 and R.rand()<.16:
            u=1+2*R.randint(int(L/2))
            if t.clear(at(u,0),.6,.2,h):
                for y in np.arange(2.3,h+.8,1.): t.put('K_ladder',at(u,y),r['yaw'],(1,1,1),(.85,.65,.2)); y>2.8 and t.put('K_cage',at(u,y),r['yaw'],(1,1,1),(.85,.65,.2))
        if L>=8 and h>=6 and R.rand()<.4:
            q=[t.top(*(at(i*2+1,0,-.25)[[0,2]])) for i in range(int(L/2))]
            for i,y in enumerate(q): y is not None and abs(y-(q[0] or 0))<.05 and t.put('K_rail',at(i*2+1,y,-.12),r['yaw'],(1,1,1),(.85,.68,.25))
    for p,yaw,w,h in t.lanes(2,6,4.5):
        if R.rand()<.3 and t.far(p,16) and w<=5: t.used.append(p); t.put('K_pipebridge',(p[0],max(4.3,h-1.4),p[1]),yaw,(w/3.,1,1),(.8,.82,.8)); t.add('drip',(p[0],max(4.3,h-1.4),p[1]),1.6,1.)
        elif R.rand()<.3 and t.far(p,9): t.used.append(p); [t.put('K_cable',(p[0],h-.6-.15*j,p[1]),yaw,(w*2,1.2+j*.4,1)) for j in range(3)]
    t.save(flick=.06)
def villa():
    t=Town('villa'); R=t.R; t.mark('K_campanile',2,'A',1.,(1,.96,.86),sink=.6,rng=(6,60)); t.mark('K_campanile',2,'B',.82,(1,.86,.72),sink=.6,rng=(8,60))
    for r in t.runs():
        L,h,b=r['L'],r['h'],r['b']; at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0])
        if b>0: continue
        for i in range(int(L/2)):
            u=i*2+1; p=at(u,0); v=R.rand()
            if v<.10 and t.clear(p,1.0,.3,2.6): t.put(('K_ivy0','K_ivy1')[R.randint(2)],p,r['yaw'],(.9,min(1.,(h-.2)/5.2)*1.0,1)); continue
            if v<.15 and h>=4.4 and t.clear(at(u,3.6),.8,2.9,4.6): t.put('K_ivy2',at(u,2.7),r['yaw'],(.9,min(.8,(h-2.9)/2.3),1)); continue
            if v<.21 and t.clear(p,.9,.3,2.6): t.put('K_boug0',p,r['yaw'],(.85,.95,1)); continue
            if v<.25 and h>=4.4 and t.clear(at(u,3.5),.7,3.,4.2): t.put('K_boug1',at(u,h-2.0),r['yaw'],(.8,.85,1)); continue
            # flowers under upstairs windows: where something hangs at window height but the wall below is free
            if h>=5 and v<.62 and not t.clear(at(u,4.),.6,3.6,4.6) and t.clear(at(u,3.0),.6,2.85,3.05): t.put('K_flowerbox',at(u,3.0),r['yaw'],(1.05,1,1),(1,.9,.8))
    for p,yaw,w,h in t.lanes(2,7,4.2):
        if not t.far(p,7): continue
        v=R.rand(); y=min(h-.35,5.2)
        if v<.22 and w<=5: t.used.append(p); t.put('K_washing',(p[0],y,p[1]),yaw,(w/3.,1,1))
        elif v<.5: t.used.append(p); t.put('K_lights',(p[0],y,p[1]),yaw,(w/3.,1+w*.05,1))
        elif v<.58 and w<=5: t.used.append(p); t.put('K_shade%d'%R.randint(3),(p[0],min(h-.6,4.4),p[1]),yaw,(w*2/5.8,1,1),((.8,.74,.6),(.72,.3,.16),(.85,.8,.7))[R.randint(3)])
    # cypresses behind the outer walls
    for x in range(1,t.W-1):
        for z in range(1,t.H-1):
            if (x<3 or z<3 or x>=t.W-3 or z>=t.H-3) and t.solid[z,x] and R.rand()<.09 and not t.taken[z,x]:
                y=t.top(x*2+1,z*2+1)
                if y is not None and y<7: t.taken[z,x]=True; q=.8+.5*R.rand(); t.put('K_cypress',(x*2+1,y-2.5,z*2+1),R.rand()*6,(q,q*(1.+.3*R.rand()),q))
    def f(x,z,X,Z,h,flat,v):
        if v<.045: t.taken[z,x]=True; t.put('K_chimney',(X,h+.1,Z),R.randint(2)*math.pi/2,(1,1,1),(1,.93,.85)); R.rand()<.35 and t.add('smoke',(X,h+1.9,Z),1.,.6)
        elif v<.06: t.put('K_antenna',(X,h-.05,Z),R.rand()*3,(1,.8,1),(.6,.55,.5))
    t.roof(f); t.save(wisp=1,motes=0)
def alpine():
    t=Town('alpine_snow'); R=t.R; t.mark('K_chapel',2,'A',1.,(1,1,1),sink=.8,rng=(6,60)); q=t.mark('K_radiomast',2,'B',1.,(.8,.82,.84),sink=.2,rng=(8,60))
    def f(x,z,X,Z,h,flat,v):
        if v<.038: t.taken[z,x]=True; t.put('K_chimneysnow',(X,h+.2,Z),R.randint(2)*math.pi/2,(1,1,1),(.9,.9,.92)); R.rand()<.6 and t.add('smoke',(X,h+2.1,Z),.7,.8)
        elif flat and v<.09: t.put('K_vent',(X,h-.05,Z),0,(1,1,1),(.7,.75,.78))
    t.roof(f)
    for r in t.runs():
        L,h,b=r['L'],r['h'],r['b']; at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0])
        if b>0: continue
        for i in range(int(L/2)):
            u=i*2+1; p=at(u,0); v=R.rand()
            if v<.07 and t.clear(p,1.0,.1,1.7): t.put('K_firewood',p,r['yaw'],(.82,1,.9)); continue
            if v<.5 and t.clear(p,.7,.0,.8): t.put('K_snowdrift%d'%R.randint(3),at(u+R.rand()*.6-.3,0),r['yaw'],(.9+.4*R.rand(),.9+.5*R.rand(),.9+.4*R.rand()))
    # a cable car over the village, north to south
    X=t.W*.62*1.; 
    for k in range(4): t.put('K_cablecar' if k%2 else 'K_cable',(X*1.15+0*k,17.-k*1.1 if k%2 else 17.1-k*1.1,-6+24*k+0),math.pi/2,(1,1,1) if k%2 else (24,2.8,1))
    for p,yaw,w,h in t.lanes(2,7,3.6):
        if t.far(p,14) and R.rand()<.3: t.used.append(p); t.put('K_lights',(p[0],max(3.7,min(h-.3,4.8)),p[1]),yaw,(w/3.,1,1))
        elif t.far(p,10) and R.rand()<.2: t.used.append(p); [t.put('K_cable',(p[0],h-.2-.12*j,p[1]),yaw,(w*2,1.+j*.3,1)) for j in range(2)]
    t.save()
def small():
    t=Town('hanok'); R=t.R
    for p,yaw,w,h in t.lanes(2,7,3.3):
        if t.far(p,8) and R.rand()<.45: t.used.append(p); t.put('K_lanterns',(p[0],max(3.7,min(h+.2,4.6)),p[1]),yaw,(w/3.,1,1)); 
    st=t.J['props'].get('P_stall') or {}; i=np.array(st.get('i',[])).reshape(-1,13)
    for q in i[:8]: t.add('steam',(q[0]/100,q[2]/100+1.3,q[1]/100),.45,.55)
    t.save(wisp=0,motes=1,flick=.03)
    t=Town('castle'); R=t.R
    for r in t.runs():
        at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0])
        for i in range(int(r['L']/2)):
            if r['b']==0 and r['h']>=4.8 and R.rand()<.13 and t.clear(at(i*2+1,0),.75,1.4,r['h']-.4): n=R.randint(3); t.put('K_banner%d'%n,at(i*2+1,min(r['h']-.5,4.9)),r['yaw'])
            elif r['b']==0 and R.rand()<.06 and t.clear(at(i*2+1,0),1.,.2,2.8): t.put('K_ivy%d'%R.randint(2),at(i*2+1,0),r['yaw'],(.85,.8,1),(.8,.85,.8))
    t.save(motes=1)
    t=Town('foundry'); R=t.R; t.mark('K_silo',2,'A',1.,(.62,.5,.4),rng=(6,60)); t.mark('K_silo',2,'A',1.,(.6,.55,.5),rng=(6,60)); t.mark('K_watertower',2,'B',1.,(.66,.45,.34),rng=(6,60))
    def f(x,z,X,Z,h,flat,v):
        if flat and v<.06: t.put('K_flue',(X,h,Z),R.rand()*6,(1.3,1.+.6*R.rand(),1.3),(.6,.45,.36)); R.rand()<.5 and t.add('smoke',(X,h+5,Z),.6,1.2)
        elif flat and v<.12: t.put('K_vent',(X,h,Z),0,(1,1,1),(.6,.5,.42))
        elif flat and v<.15: t.put('K_hvac',(X,h,Z),R.randint(4)*math.pi/2,(.8,.95,.9),(.6,.56,.5))
    t.roof(f)
    for r in t.runs():
        L,h,b=r['L'],r['h'],r['b']; at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0])
        if b>0 or h<4.5: continue
        if L>=6 and R.rand()<.5:
            y=min(h-1.2,4.6)
            for i in range(int(L/2)): t.clear(at(i*2+1,y),.9,y-.25,y+.6) and t.put('K_piperack',at(i*2+1,y),r['yaw'],(1.001,1,1),(.75,.66,.6))
            R.rand()<.45 and t.add('jet',at(L*R.rand(),y+.1,.3),4.+4*R.rand(),1.)
        if R.rand()<.07: t.add('spark',at(L*R.rand(),3.4,.12),6.+6*R.rand(),1.)
    for p,yaw,w,h in t.lanes(2,6,4.5):
        if w<=5 and t.far(p,15) and R.rand()<.35: t.used.append(p); t.put('K_pipebridge',(p[0],max(4.4,h-1.4),p[1]),yaw,(w/3.,1,1),(.7,.56,.46)); t.add('drip',(p[0],max(4.4,h-1.4),p[1]),1.4,1.)
    t.save(motes=1,flick=.1)
    t=Town('tramline_rain'); R=t.R
    for p,yaw,w,h in t.lanes(3,9,6):
        if t.far(p,11) and R.rand()<.4: t.used.append(p); [t.put('K_cable',(p[0],h-.9-.2*j,p[1]),yaw+(R.rand()-.5)*.08,(w*2,1.+j*.5,1)) for j in range(3)]
    for r in t.runs():
        at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0])
        if r['b']==0 and R.rand()<.12: t.add('spark',at(r['L']*R.rand(),3.6,.12),7.+7*R.rand(),1.)
        if r['b']==0 and R.rand()<.14: t.add('steam',at(r['L']*R.rand(),.05,1.6),.6,.9)
    t.save(flick=.12)
    t=Town('office'); t.save(motes=1,flick=.05)
    t=Town('tube'); R=t.R
    for r in t.runs(.5):
        at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0])
        if R.rand()<.05: t.add('jet',at(r['L']*R.rand(),2.7,.1),6.+6*R.rand(),.7)
    t.save(motes=1,flick=.08)
    for id,w,m in (('dunes',1,0),('souk',1,0),('storm',3,0),('duel',1,0)):
        t=Town.__new__(Town); J=json.load(open(f'BlockStrikeUE/Content/Data/Maps/{id}.json')); J.update(air=[],wisp=w,motes=m,flicker=0.); json.dump(J,open(f'BlockStrikeUE/Content/Data/Maps/{id}.json','w'),separators=(',',':'))
def bundle():
    A={**MATS,**MATS2}; names=list(A); glb(O+'Meshes/Kit_0.glb',[(n,[(names.index(p[0]),*p[1:]) for p in m.prims()]) for n,m in K.items()],['M_'+n for n in names]); leaftex().save(O+'Textures/k_leaves.png')
    M=json.load(open('Import2/maps.json'))
    for k,v in A.items(): M['materials']['M_'+k]=v
    M['files'].append('Kit_0.glb'); json.dump(M,open(O+'maps.json','w'))
    for v in {x for m in A.values() for x in (m.get('map'),m.get('nor'),m.get('arm')) if x and not x.startswith('k_')}:
        if not any(os.path.exists(f'{d}/Textures/{v}.jpg') for d in ('Import2','Import3','Import5','Import6','BlockStrikeUE/Import')): shutil.copy(f'/home/claude/blockstrike/tex/{v}.jpg',O+f'Textures/{v}.jpg'); print('new texture',v)
if __name__=='__main__':
    build(); build2(); bundle(); w=sys.argv[1:]
    for f in (harbor,villa,alpine,small): (not w or f.__name__ in w) and f()
