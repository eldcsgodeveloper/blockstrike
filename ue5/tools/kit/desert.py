"""Dresses the desert towns with the kit: colours each building, tops the walls, fills the roofs, hangs cloth over the lanes and puts one landmark by each bomb site.
Reads Import2 (as made by pack2.py), writes Import6. Layouts, walls and sight lines stay as they are: everything is above head height, flat on a wall or low and soft."""
import json,struct,os,sys,math,shutil,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from kit import *
import zlib
try: from kit2 import *
except Exception as e: print(e)
exec('import base64\n'+open('pack.py').read().split('def glb(')[1].join(['def glb(','']).split('MAT={}; USED=set()')[0])
O='Import6/'; 
for d in ('Meshes','Textures','Data/Maps'): os.makedirs(O+d,exist_ok=True)
SW=np.array([[1,0,0],[0,0,1],[0,1,0]],'f8')
def quat(m):
    t=np.trace(m)
    if t>0: s=math.sqrt(t+1)*2; q=[(m[2,1]-m[1,2])/s,(m[0,2]-m[2,0])/s,(m[1,0]-m[0,1])/s,.25*s]
    else:
        i=int(np.argmax(np.diag(m))); j=(i+1)%3; k=(i+2)%3; s=math.sqrt(max(1+m[i,i]-m[j,j]-m[k,k],1e-12))*2; q=[0,0,0,(m[k,j]-m[j,k])/s]; q[i]=.25*s; q[j]=(m[j,i]+m[i,j])/s; q[k]=(m[k,i]+m[i,k])/s
    return [round(float(v),5) for v in q]
PAL=[tuple(.62*a+.38*b for a,b in zip(c,(.96,.88,.74))) for c in [(1,.88,.66),(1,1,1),(.96,.52,.34),(1,.72,.32),(.55,.80,.92),(.74,.70,.64),(.90,.62,.46),(.66,.74,.58),(1,.82,.50)]]   # sand, lime white, terracotta, ochre, faded blue, stone, clay, faded green, straw
CLOTHS=[(.62,.14,.09),(.70,.45,.12),(.72,.66,.52),(.12,.24,.30),(.55,.28,.12),(.35,.40,.24)]
WALLS=('worn_plaster','damaged_plaster','plastered_wall','white_plaster','painted_plaster','concrete_wall_008','cracked','beige','yellow_plaster')
def calm(d,ID,keep,W,H):
    nj=struct.unpack('<I',d[12:16])[0]; g=json.loads(d[20:20+nj]); o=28+nj; b=bytearray(d[o:]); names=[m['name'] for m in g['materials']]; plain=[names.index('M_white_plaster_02_1'),names.index('M_plastered_wall_02_1')]; n=[0,0]
    def A(i,k,t='<f4'): a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]; z=v['byteOffset']+a.get('byteOffset',0); return np.frombuffer(bytes(b[z:z+a['count']*k*4]),t).reshape(-1,k)
    for m in g['meshes']:
        out=[]
        for p in m['primitives']:
            if not any(w in names[p['material']] for w in ('worn_plaster','damaged_plaster','cracked')): out.append(p); continue
            I=A(p['indices'],1,'<u4').reshape(-1,3); P,N=A(p['attributes']['POSITION'],3),A(p['attributes']['NORMAL'],3); q=P[I].mean(1)-N[I].mean(1)*.4; h=ID[np.clip((q[:,2]//2).astype(int),0,H-1),np.clip((q[:,0]//2).astype(int),0,W-1)]
            to=np.array([p['material'] if k<0 or keep[k] else plain[0 if k%5 else 1] for k in h]); n[0]+=len(to); n[1]+=(to!=p['material']).sum()
            for t in np.unique(to):
                J=I[to==t].astype('<u4').tobytes()
                while len(b)%4: b.append(0)
                g['bufferViews'].append(dict(buffer=0,byteOffset=len(b),byteLength=len(J),target=34963)); b+=J; g['accessors'].append(dict(bufferView=len(g['bufferViews'])-1,componentType=5125,count=len(J)//4,type='SCALAR')); out.append(dict(p,material=int(t),indices=len(g['accessors'])-1))
        m['primitives']=out
    while len(b)%4: b.append(0)
    g['buffers'][0]['byteLength']=len(b); j=json.dumps(g,separators=(',',':')).encode(); j+=b' '*(-len(j)%4); print('wall faces',n[0],'made plain',n[1])
    return b'glTF'+struct.pack('<II',2,28+len(j)+len(b))+struct.pack('<I',len(j))+b'JSON'+j+struct.pack('<I',len(b))+b'BIN\0'+bytes(b)
MK=dict(K_windtower=[1,.86,.66],K_watertower=[.55,.80,.78],K_radiomast=[.92,.40,.30])
def dress(id,cfg):
    J=json.load(open(f'BlockStrikeUE/Content/Data/Maps/{id}.json')); J['props']={k:v for k,v in J['props'].items() if not k.startswith('K_')}; W,H=J['w'],J['h']; HM=np.array(J['height']).reshape(H,W); G=J['grid']; R=np.random.RandomState(zlib.crc32(id.encode())&0xffff)
    solid=HM>3.5
    # ---- buildings: same height and touching, cut into houses 6 to 12 m wide
    B=-np.ones((H,W),int); n=0
    for z in range(H):
        for x in range(W):
            if B[z,x]>=0 or not solid[z,x]: continue
            st=[(z,x)]; B[z,x]=n
            while st:
                a,b=st.pop()
                for c,d in ((a+1,b),(a-1,b),(a,b+1),(a,b-1)):
                    if 0<=c<H and 0<=d<W and solid[c,d] and B[c,d]<0 and HM[c,d]==HM[z,x]: B[c,d]=n; st.append((c,d))
            n+=1
    cx=np.zeros(W,int); cz=np.zeros(H,int); 
    for arr in (cx,cz):
        i=0;k=0
        while i<len(arr): s=R.randint(3,7); arr[i:i+s]=k; i+=s; k+=1
    key={}; ID=-np.ones((H,W),int)
    for z in range(H):
        for x in range(W):
            if solid[z,x]: ID[z,x]=key.setdefault((B[z,x],cx[x],cz[z]),len(key))
    tint=[]; 
    for i in range(len(key)):
        p=np.array(PAL[R.choice(len(PAL),p=cfg['pal'])]); tint.append(p*(.74+.26*R.rand()))
    # every part of town has its own colour; the houses in it differ a little. One in four keeps its broken plaster, the rest are plain, so people stand out against them
    RA=np.random.RandomState(5+zlib.crc32(id.encode())%1000); AR=cfg['areas']; mid_={}
    for z in range(H):
        for x in range(W):
            if ID[z,x]>=0: mid_.setdefault(ID[z,x],[]).append((x*2+1,z*2+1))
    def area(x,z): return min(range(len(AR)),key=lambda i:math.hypot(AR[i][0]-x,AR[i][1]-z))
    zone=[area(*np.mean(mid_[i],0)) for i in range(len(key))]; rough_=RA.rand(len(key))<.25
    tint=[np.array(AR[k][2][RA.randint(len(AR[k][2]))])*(.90+.10*RA.rand()) for k in zone]
    tint=np.array(tint)
    # ---- colour in the wall shells
    for f in [f for f in os.listdir('Import2/Meshes') if f.startswith(f'W_{id}_') and f[len(id)+3:-4].isdigit()]:
        d=bytearray(open('Import2/Meshes/'+f,'rb').read()); nj=struct.unpack('<I',d[12:16])[0]; g=json.loads(d[20:20+nj]); o=28+nj; done=set()
        def A(i,k,t='<f4'): a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]; return np.frombuffer(d,t,a['count']*k,o+v['byteOffset']).reshape(-1,k)
        for m in g['meshes']:
            for p in m['primitives']:
                nm=g['materials'][p['material']]['name']; at=p['attributes']
                if not any(w in nm for w in WALLS) or 'COLOR_0' not in at or at['COLOR_0'] in done: continue
                done.add(at['COLOR_0']); P,N,C=A(at['POSITION'],3),A(at['NORMAL'],3),A(at['COLOR_0'],4); q=P-N*.5; ix=np.clip((q[:,0]//2).astype(int),0,W-1); iz=np.clip((q[:,2]//2).astype(int),0,H-1)
                # corners sit on the line between two cells: go by the middle of the face
                I=np.frombuffer(d,'<u4',g['accessors'][p['indices']]['count'],o+g['bufferViews'][g['accessors'][p['indices']]['bufferView']]['byteOffset']).reshape(-1,3); own=-np.ones(len(P),int); mid=P[I].mean(1)-N[I].mean(1)*.4; far_=ID[np.clip((mid[:,2]//2).astype(int),0,H-1),np.clip((mid[:,0]//2).astype(int),0,W-1)]<0; mid[far_]-=N[I].mean(1)[far_]*.5; ci=ID[np.clip((mid[:,2]//2).astype(int),0,H-1),np.clip((mid[:,0]//2).astype(int),0,W-1)]
                for k in range(3): own[I[:,k]]=ci
                big='concrete_wall_008' in nm; ok_=(own>=0)&((abs(N[:,1])<.5)|big); T=np.ones((len(P),3)); T[ok_]=tint[own[ok_]]
                if big: T=.45+.55*T
                C2=C.copy(); C2[:,:3]=np.clip(C[:,:3]*T,0,1); a=g['accessors'][at['COLOR_0']]; v=g['bufferViews'][a['bufferView']]; d[o+v['byteOffset']:o+v['byteOffset']+C2.nbytes]=C2.astype('<f4').tobytes()
        d=calm(d,ID,rough_,W,H)
        open(O+'Meshes/'+f,'wb').write(d)
    # ---- what already hangs on the walls
    old=[]; 
    for nm,pr in J['props'].items():
        if any(k in nm for k in ('grass','weed','stones','rock')): continue
        i=pr['i']; old+=[(i[k]/100,i[k+2]/100+dy,i[k+1]/100,nm) for k in range(0,len(i),13) for dy in (0,.6,1.3)]
    OX=np.array([o[:3] for o in old]) if old else np.zeros((0,3)); extra=[]
    # painted windows and doors are part of the shell: every window or shutter piece near a wall counts too
    win=[]
    for f in [f for f in os.listdir('Import2/Meshes') if f.startswith(f'W_{id}_') and f[len(id)+3:-4].isdigit()]:
        d=open('Import2/Meshes/'+f,'rb').read(); nj=struct.unpack('<I',d[12:16])[0]; g=json.loads(d[20:20+nj]); o=28+nj
        for m in g['meshes']:
            for p in m['primitives']:
                nm=g['materials'][p['material']]['name']
                if any(w in nm for w in ('plank','glass','green_metal','sign','plain')):
                    a=g['accessors'][p['attributes']['POSITION']]; v=g['bufferViews'][a['bufferView']]; q=np.frombuffer(d,'<f4',a['count']*3,o+v['byteOffset']).reshape(-1,3); win.append(np.unique((q/.25).round(),axis=0)*.25)
    WX=np.unique(np.vstack(win),axis=0) if win else np.zeros((0,3))
    allp=np.vstack([OX,WX])
    def clear(c,hw,y0,y1,out=.9):   # nothing within hw either side, between two heights
        q=np.abs(allp-c); return not ((np.maximum(q[:,0],q[:,2])<hw)&(allp[:,1]>y0)&(allp[:,1]<y1)).any()
    P={}
    def put(nm,t,yaw=0.,s=(1,1,1),c=(1,1,1),tilt=None):
        assert nm in K,nm
        R3=ry(yaw)@(tilt if tilt is not None else np.eye(3)); M3=SW@R3@SW; T=SW@np.array(t)*100
        P.setdefault(nm,[]).extend([*[round(float(v),1) for v in T],*quat(M3),round(float(s[0]),4),round(float(s[2]),4),round(float(s[1]),4),*[round(float(v),3) for v in c]])
    # ---- runs of wall: same house, same top, same foot
    D={(0,1):0.,(1,0):math.pi/2,(0,-1):math.pi,(-1,0):-math.pi/2}   # outward (dx,dz) -> yaw that turns +z that way
    style={}
    def sty(i,h):
        if i not in style:
            r=R.rand(); style[i]=dict(top='merlon' if r<cfg['mer'] else 'merlonb' if r<cfg['mer']+.14 else 'eave' if r<cfg['mer']+.30 and h<=7 else 'cornice' if r<cfg['mer']+.52 else 'dentil' if r<.9 else 'plain',viga=R.rand()<.45,c=tint[i]*np.array([1,1,1]))
        return style[i]
    runs=[]
    for (dx,dz),yaw in D.items():
        along=(0,1) if dx else (1,0); seen=set()
        for z in range(H):
            for x in range(W):
                if not solid[z,x] or (x,z) in seen: continue
                def face(x,z):
                    a,b=x+dx,z+dz
                    if not(0<=x<W and 0<=z<H and solid[z,x] and 0<=a<W and 0<=b<H) or HM[z,x]-HM[b,a]<1.5: return None
                    return (ID[z,x],HM[z,x],HM[b,a] if solid[b,a] else 0.)
                f=face(x,z)
                if not f: continue
                L=1
                while face(x+along[0]*L,z+along[1]*L)==f: L+=1
                for k in range(L): seen.add((x+along[0]*k,z+along[1]*k))
                a=np.array([x*2+(2 if dx>0 else 0),0,z*2+(2 if dz>0 else 0)],float); runs.append(dict(a=a,u=np.array([along[0],0,along[1]],float),o=np.array([dx,0,dz],float),L=L*2.,id=f[0],h=f[1],b=f[2],yaw=yaw,ends=(face(x-along[0],z-along[1]),face(x+along[0]*L,z+along[1]*L))))
    for r in runs:
        s=sty(r['id'],r['h']); c=s['c']; at=lambda u,y,o=0.: r['a']+r['u']*u+r['o']*o+np.array([0,y,0]); L,h,b=r['L'],r['h'],r['b']; top=h+.2
        if s['top'] in('merlon','merlonb'):
            n=max(1,int(round(L/(.98 if s['top']=='merlon' else .78)))); st=L/n
            for i in range(n): put('K_'+s['top'],at((i+.5)*st,top-.02,-.13),r['yaw'],(1,1,1),c)
        elif s['top'] in('cornice','dentil'):
            n=int(L/2)
            for i in range(n):
                put('K_cornice',at(i*2+1,h-.02),r['yaw'],(1.004,1,1),c*1.0)
                if s['top']=='dentil': put('K_dentil',at(i*2+1,h-.02),r['yaw'],(1,1,1),c)
        elif s['top']=='eave' and h-b>4:
            for i in range(int(L/2)): put('K_eave',at(i*2+1,h-.28),r['yaw'],(1.003,1,1),np.array([1,1,1])*(.85+.15*R.rand()))
        if s['viga'] and s['top']!='eave' and h-b>4.5:
            n=int(L/.67); y=h-.95
            for i in range(n):
                q=at((i+.5)*L/n,y)
                if clear(q,.22,y-.25,y+.25): put('K_viga',q,r['yaw'],(1,1,.8+.35*R.rand()),(1,1,1))
        # the seam between two houses of one row gets a pier, or a rain pipe
        for e,u in ((0,0.),(1,L)):
            o=r['ends'][e]
            if o is None or o[0]==r['id'] or b>0: continue
            if e==1:
                q=at(u,0.); t=min(h,o[1])
                if clear(q,.38,.3,t-.3):
                    if R.rand()<.6: put('K_pilaster',at(u,0),r['yaw'],(1,t-.15,1),c); put('K_cap',at(u,t-.42),r['yaw'],(1,1,1),c); put('K_foot',at(u,0),r['yaw'],(1,1,1),c)
                    else:
                        put('K_pipe',at(u,.12),r['yaw'],(1,t-.75,1),(.55,.5,.45)); put('K_hopper',at(u,t-.55),r['yaw'],(1,1,1),(.55,.5,.45))
                        for y in np.arange(.8,t-.9,1.6): put('K_bracket',at(u,y),r['yaw'],(1,1,1),(.45,.4,.36))
        if b>0: continue
        # blank stretches at eye level: niches, rugs, sand
        for i in range(int(L/2)):
            q=at(i*2+1,0); free=clear(q,.95,.2,2.9)
            if free and h>=5:
                z=R.rand()
                if z<cfg['niche']: put('K_niche',at(i*2+1,0),r['yaw'],(1,1,1),c); continue
                if z<cfg['niche']+cfg['rug']: put('K_rug%d'%R.randint(4),at(i*2+1,2.55+.2*R.rand()),r['yaw'],(1,1,1),(.9+.1*R.rand(),)*3); continue
            if clear(q,.7,.0,1.) and R.rand()<cfg['drift']: put('K_drift%d'%R.randint(3),at(i*2+1+R.rand()*.6-.3,0,0.),r['yaw'],(.8+.4*R.rand(),.8+.5*R.rand(),.8+.4*R.rand()),(.95+.05*R.rand(),)*3)
    # ---- landmarks
    taken=np.zeros((H,W),bool)
    def block(sz,near,far=(0,99),hmin=4.):
        best=None
        for z in range(1,H-sz):
            for x in range(1,W-sz):
                q=HM[z:z+sz,x:x+sz]
                if taken[z:z+sz,x:x+sz].any() or q.min()<hmin or np.ptp(q)>0: continue
                c=((x+sz/2)*2,(z+sz/2)*2); dd=math.hypot(c[0]-near[0],c[1]-near[1])
                if far[0]<=dd<=far[1] and (best is None or dd<best[0]): best=(dd,x,z,c,q[0,0])
        return best
    S={s['name']:(s['x'],s['z']) for s in J['sites']}; mid=(W,H); marks=[]
    for nm,sz,near,rng in cfg['marks']:
        p=S.get(near,mid) if isinstance(near,str) else near; q=block(sz,p,rng)
        if not q: print(id,'no room for',nm); continue
        _,x,z,c,h=q; taken[z:z+sz,x:x+sz]=True; put(nm,(c[0],h-.05,c[1]),R.randint(4)*math.pi/2,(cfg.get('mk',1.),)*3,np.array(MK.get(nm,[1,.97,.9]))); marks.append((nm,near,round(q[0]),h))
    # ---- life on the roofs
    for z in range(1,H-1):
        for x in range(1,W-1):
            if not solid[z,x] or taken[z,x] or HM[z,x]>13.5: continue
            h=HM[z,x]; ok=lambda w,d: x+w<W and z+d<H and (HM[z:z+d,x:x+w]==h).all() and not taken[z:z+d,x:x+w].any(); v=R.rand(); C=lambda w,d:(x*2+w,h+.02,z*2+d)
            # only where somebody could see it: some lower ground within three cells
            if not (HM[max(0,z-3):z+4,max(0,x-3):x+4]<h-1.5).any(): continue
            if v<.045 and ok(2,2) and h<11: taken[z:z+2,x:x+2]=True; put('K_hut',C(2,2),R.randint(4)*math.pi/2,(.95,1,.95),tint[ID[z,x]])
            elif v<.085 and ok(2,2): taken[z:z+2,x:x+2]=True; put('K_pergola',C(2,2),R.randint(2)*math.pi/2,(.9,1,.9),(1,.93,.8))
            elif v<.11 and ok(1,1): taken[z,x]=True; put('K_tank',C(1,1),R.rand()*6,(1,1,1),((.62,.5,.4),(.8,.8,.78),(.4,.46,.5))[R.randint(3)])
            elif v<.135 and ok(1,1): taken[z,x]=True; put('K_ptank',(x*2+1,h+.14,z*2+1),R.randint(4)*math.pi/2,(1,1,1),((1,1,1),(.12,.12,.13),(.95,.9,.8))[R.randint(3)])
            elif v<.165 and ok(2,1): taken[z,x:x+2]=True; put('K_laundry',C(2,1),0 if R.rand()<.5 else math.pi,(1,1,1),(1,1,1))
            elif v<.20: put('K_antenna',(x*2+.6+R.rand()*.8,h,z*2+.6+R.rand()*.8),R.rand()*3,(1,.8+.5*R.rand(),1),(.6,.55,.5))
    # ---- over the lanes: shade cloth where it is narrow, flags and cables where it is wider
    openc=~solid; n1=n2=0; used=[]
    for ax in (0,1):
        for a in range(1,(H if ax==0 else W)-1):
            b=0; N=W if ax==0 else H
            while b<N:
                cell=(lambda k:(a,k)) if ax==0 else (lambda k:(k,a))
                if not openc[cell(b)]: b+=1; continue
                e=b
                while e<N and openc[cell(e)]: e+=1
                w=e-b
                if b>0 and e<N:
                    h=min(HM[cell(b-1)],HM[cell(e)]); c=(b+e); pos=(c,a*2+1) if ax==0 else (a*2+1,c); far=all(math.hypot(pos[0]-u[0],pos[1]-u[1])>cfg['gap'] for u in used); v=R.rand()
                    if far and h>=5.5 and 2<=w<=5 and v<.75:
                        y=min(h-.9,4.7+R.rand()*.8); yaw=0 if ax==0 else math.pi/2; k=R.randint(3); used.append(pos); n1+=1
                        for j in range(1+(R.rand()<.45)): put('K_shade%d'%((k+j)%3),(pos[0]+(0 if ax==0 else j*3.6),y+.25*j,pos[1]+(j*3.6 if ax==0 else 0)),yaw+(R.rand()-.5)*.12,((w*2+.0)/5.8,1,1),AR[area(*pos)][3] if R.rand()<.8 else CLOTHS[R.randint(len(CLOTHS))])
                    elif far and h>=5.5 and w<=9 and v<.95:
                        y=h-.8-R.rand()*.6; yaw=(0 if ax==0 else math.pi/2)+(R.rand()-.5)*.1; used.append(pos); n2+=1
                        if R.rand()<.6 and w<=7: put('K_flags',(pos[0],y,pos[1]),yaw,(w*2/6.,1+w*.06,1),(1,1,1))
                        else:
                            for j in range(3): put('K_cable',(pos[0]+(0 if ax==0 else j*.12),y+.18*j,pos[1]+(j*.12 if ax==0 else 0)),yaw,(w*2,1.2+j*.35,1),(1,1,1))
                b=e
    SMALL=('K_viga','K_bracket','K_antenna','K_drift0','K_drift1','K_drift2')
    SOFT=('K_shade0','K_shade1','K_shade2','K_flags','K_cable','K_laundry','K_antenna','K_drift0','K_drift1','K_drift2','K_rug0','K_rug1','K_rug2','K_rug3')
    for nm,i in P.items(): J['props'][nm]=dict(small=False,soft=nm in SOFT,far=9000 if nm in SMALL else 0,i=i)
    json.dump(J,open(O+f'Data/Maps/{id}.json','w'),separators=(',',':')); shutil.copy(O+f'Data/Maps/{id}.json',f'BlockStrikeUE/Content/Data/Maps/{id}.json'); print(id,'houses',len(key),'runs',len(runs),'marks',marks,'cloth',n1,'lines',n2,{k:len(v)//13 for k,v in P.items()})
# colours of the walls, by what they are
SAND,STRAW,LIME,CLAY,ROSE,BLUE,SAGE,STONE=[(1,.90,.72),(1,.93,.78)],[(1,.84,.52),(1,.88,.60)],[(.88,.97,1),(.84,.92,.96)],[(.96,.62,.42),(.94,.68,.48)],[(1,.80,.68),(.98,.84,.74)],[(.50,.67,1),(.58,.74,1)],[(.64,.80,.84),(.72,.86,.86)],[(.88,.84,.76),(.92,.88,.80)]
RED,TEAL,OCHRE,CREAM,GREEN,NAVY=(.62,.14,.09),(.10,.34,.38),(.74,.46,.10),(.76,.70,.56),(.30,.40,.22),(.12,.22,.38)
# parts of each town: middle in metres, wall colours, colour of the cloth overhead
AREAS=dict(
 dunes=[(43,80,STRAW,OCHRE),(76,58,LIME,CREAM),(66,14,CLAY,RED),(36,8,ROSE,RED),(46,36,SAND,GREEN),(8,12,BLUE,NAVY),(12,56,SAGE,TEAL)],
 souk=[(71,21,STRAW,OCHRE),(16,46,BLUE,NAVY),(42,4,LIME,CREAM),(12,18,SAGE,TEAL),(42,32,CLAY,RED),(60,54,SAND,GREEN),(42,66,ROSE,RED)],
 storm=[(67,26,LIME,CREAM),(14,30,CLAY,RED),(36,4,ROSE,RED),(40,32,SAND,OCHRE),(66,52,STRAW,OCHRE),(38,64,STONE,CREAM)],
 duel=[(0,0,SAND,OCHRE)])
if __name__=='__main__':
    build(); build2(); q=[.19,.12,.13,.13,.07,.12,.12,.05,.07]
    dress('dunes',dict(areas=AREAS['dunes'],pal=q,mer=.24,niche=.16,rug=.05,drift=.3,gap=13,marks=[('K_minaret',2,'A',(0,60)),('K_windtower',2,'B',(0,60)),('K_dome',5,'mid',(0,40)),('K_watertower',2,(43,82),(0,40)),('K_radiomast',2,(84,56),(0,40))]))
    dress('souk',dict(areas=AREAS['souk'],pal=[.12,.10,.20,.14,.10,.08,.16,.05,.05],mer=.18,niche=.12,rug=.16,drift=.12,gap=9,marks=[('K_dome',5,'A',(0,70)),('K_windtower',2,'B',(0,60)),('K_minaret',2,'mid',(0,40)),('K_watertower',2,(60,60),(0,40)),('K_radiomast',2,(42,2),(0,40))]))
    dress('storm',dict(areas=AREAS['storm'],pal=[.22,.06,.18,.18,.03,.13,.15,.0,.05],mer=.3,niche=.14,rug=.04,drift=.62,gap=14,marks=[('K_windtower',2,'A',(0,60)),('K_minaret',2,'B',(0,60)),('K_dome',5,'mid',(0,40)),('K_watertower',2,(38,66),(0,40))]))
    dress('duel',dict(areas=AREAS['duel'],pal=q,mer=.35,niche=.2,rug=.08,drift=.3,gap=10,mk=.9,marks=[('K_minaret',2,'mid',(10,60))]))
