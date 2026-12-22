# packs the simulated flipbooks and draws the still effects: fx.webp (R light, G heat, A density) and hole.webp / hole_n.webp (bullet holes, blood, scorch)
import numpy as np, cv2
from scipy.ndimage import gaussian_filter as gf, map_coordinates
rng=np.random.default_rng(11)
def noise(n,f,seed=0,o=5):
    r=np.random.default_rng(seed); s=np.zeros((n,n)); a=.5
    for k in range(o):
        m=int(f*2**k)+3; g=r.random((m,m)); y,x=np.mgrid[0:n,0:n]/n*(m-3)+1; s+=a*map_coordinates(g,[y,x],order=3); a*=.5
    return s
def book(f,n): return np.fromfile(f'{f}.raw',np.uint8).reshape(n,128,128,4).astype(np.float32)/255
S=np.zeros((2048,2048,4),np.float32)
yy,xx=np.mgrid[0:128,0:128]; e=np.minimum(np.minimum(xx,127-xx),np.minimum(yy,127-yy))/127; edge=np.clip(e/.09,0,1); edge=edge*edge*(3-2*edge)
def put(a,x0,y0,cols):
    for i,t in enumerate(a): t=t.copy(); t[...,3]*=edge; y,x=y0+i//cols*128,x0+i%cols*128; S[y:y+128,x:x+128]=t
put(book('fire1',64),0,0,8); put(book('dust1',32),1024,0,8); put(book('dust2',32),1024,512,8); put(book('smoke1',32),0,1024,8); put(book('fire2',64)[::2],0,1536,8)
n=256; Y,X=(np.mgrid[0:n,0:n]+.5)/n*2-1; r=np.hypot(X,Y); th=np.arctan2(Y,X)
def cell(k,L,H,A): y,x=1024+k//4*256,1024+k%4*256; S[y:y+256,x:x+256]=np.stack([np.clip(L,0,1)*np.ones((n,n)),np.clip(H,0,1)*np.ones((n,n)),np.zeros((n,n)),np.clip(A,0,1)],-1)
# 0-3: muzzle flash from the front: gas bursting out in uneven tongues
for k in range(4):
    q=np.random.default_rng(40+k); m=5+k%2; R=np.zeros_like(th)+.27
    for j in range(m): a=2*np.pi*j/m+q.uniform(-.35,.35); d=np.angle(np.exp(1j*(th-a))); R=np.maximum(R,.27+q.uniform(.34,.66)*np.exp(-(d/q.uniform(.17,.32))**2))
    t=noise(n,7,60+k); t=(t-t.mean())/t.std(); f=np.clip(1-r/(R*(1+.22*t)),0,1); I=f**1.15*(1+.35*t)+.9*np.exp(-(r/.16)**2); cell(k,1,np.clip(I,0,1)**.62,np.clip(I*1.5,0,1)*np.clip((1-r)/.12,0,1))
# 4-5: the same from the side: a tongue of flame leaving the barrel at the left edge
for k in range(2):
    u=(X+1)/2; t=noise(n,6,80+k); t=(t-t.mean())/t.std(); w=(.16+.55*np.sin(np.pi*np.clip(u,0,1)**.62)**1.2)*(1-u)**.35*.62; f=np.clip(1-np.abs(Y)/(w*(1+.28*t)+1e-3),0,1)*np.clip((.93-u+.10*t)/.3,0,1); I=f**.9*(1.15-.55*u); core=np.exp(-(Y/.10)**2)*np.exp(-((u-.10)/.17)**2); I=np.clip(I+core,0,1.2); cell(4+k,1,np.clip(I,0,1)**.7,np.clip(I*1.6,0,1)*np.clip(u/.03,0,1))
cell(6,1,np.exp(-(Y/.13)**2)*np.clip(1-np.abs(X),0,1)**.6,np.exp(-(Y/.16)**2)*np.clip((1-np.abs(X))/.5,0,1)**1.4) # spark or tracer streak
g=np.exp(-(r/.33)**2); cell(7,1,g**.6,g*np.clip((1-r)/.3,0,1)) # soft glow
for k in range(2): # 8-9 fine red mist
    t=noise(n,5,100+k); t=(t-t.mean())/t.std(); f=np.clip(1-r/(.78+.18*t),0,1); s=noise(n,38,120+k,3); s=(s-s.mean())/s.std(); cell(8+k,.55+.2*t,0,np.clip(f**1.3*(.75+.55*np.clip(s,-1,2)),0,1))
for k in range(2): # 10-11 flung drops
    q=np.random.default_rng(140+k); A=np.zeros((n,n),np.float32)
    for j in range(70): a=q.uniform(0,2*np.pi); d=q.uniform(.02,.9)**.8*110; z=q.uniform(.6,1)*(1-d/150)*5.5; p=(128+d*np.cos(a),128+d*np.sin(a)); L=z*q.uniform(1,3.6); cv2.line(A,tuple(int(v*16) for v in p),tuple(int(v*16) for v in (p[0]+L*np.cos(a),p[1]+L*np.sin(a))),1.,max(1,int(z)),cv2.LINE_AA,4)
    A=gf(A,.8); hl=np.clip(gf(A,1.2)-gf(np.roll(A,(2,2),(0,1)),1.2),0,1)*2; cell(10+k,.45+hl,0,np.clip(A*1.3,0,1))
def shard(sz,q,long=1.):
    pts=[]; m=q.integers(5,9)
    for a in np.sort(q.uniform(0,2*np.pi,m)): d=q.uniform(.55,1)*sz*.44; pts.append((sz/2+d*np.cos(a)*(1 if long==1 else .25),sz/2+d*np.sin(a)*long))
    M=np.zeros((sz*4,sz*4),np.uint8); cv2.fillPoly(M,[np.int32(np.array(pts)*4)],255); M=cv2.resize(M,(sz,sz),interpolation=cv2.INTER_AREA)/255.; g=(np.mgrid[0:sz,0:sz][1]*q.uniform(-1,1)-np.mgrid[0:sz,0:sz][0])/sz; f=noise(sz,6,int(q.integers(1e6)),4); return np.clip(.75+.55*g*0+.9*(f-f.mean())+.35*(g-g.mean()),.12,1),M
for k,lg in ((12,1.),(13,1.9)): # 12 stone chips, 13 splinters: four in a tile
    q=np.random.default_rng(160+k); L=np.zeros((n,n)); A=np.zeros((n,n))
    for j in range(4): a,b=shard(128,q,min(lg,1.05) if lg==1 else 1.0 if False else lg/1.9*1.02); 
    for j in range(4):
        a,b=shard(128,q,1.) if lg==1 else (lambda s:(s[0],s[1]))(shard(128,q,.999)); y,x=j//2*128,j%2*128; L[y:y+128,x:x+128]=a; A[y:y+128,x:x+128]=b
    cell(k,L,0,A)
ring=np.exp(-((r-.74)/.10)**2); t=noise(n,8,200); cell(14,.8,0,ring*np.clip(t*1.7-.25,0,1)) # ground dust ring
t=noise(n,4,210,6); t=(t-t.mean())/t.std(); f=np.clip(1-r/(.86+.13*t),0,1); d=noise(n,9,211); d=(d-d.mean())/d.std(); gy,gx=np.gradient(gf(d*.6+t*.8,2.)); cell(15,.62-gy*5+gx*-3,0,np.clip(f**.85*(1.0+.28*d),0,1)) # one thick still puff, for the smoke grenade
cv2.imwrite('fx.webp',np.round(np.clip(S,0,1)*255).astype(np.uint8)[...,[2,1,0,3]],[cv2.IMWRITE_WEBP_QUALITY,82])
# ---------------- bullet holes ----------------
C=np.zeros((1024,1024,4),np.float32); Nn=np.zeros((1024,1024,3),np.float32); Nn[:]=(.5,.5,1)
def hole(k,col,a,h,s=9.):
    y,x=k//4*256,k%4*256; b=np.clip((1-np.maximum(np.abs(X),np.abs(Y)))/.06,0,1); C[y:y+256,x:x+256]=np.concatenate([np.clip(col,0,1),(np.clip(a,0,1)*b)[...,None]],-1); gy,gx=np.gradient(gf(h,1.)); v=np.stack([-gx*s,gy*s,np.ones_like(gx)],-1); v/=np.linalg.norm(v,axis=-1,keepdims=True); Nn[y:y+256,x:x+256]=v*.5+.5
def ang(seed,m=6,amp=.3,p=1.): q=np.random.default_rng(seed); f=np.zeros_like(th); [f.__iadd__(q.uniform(.3,1)/j**p*np.cos(j*th+q.uniform(0,6.28))) for j in range(1,m+1)]; return 1+amp*f/np.abs(f).max()
sm=lambda v,a,b:(lambda t:t*t*(3-2*t))(np.clip((v-a)/(b-a),0,1)); rgb=lambda *c:np.array(c,np.float32)[None,None]
for k in range(4): # stone and plaster: a chipped crater, pale inside, with a black bore and hairline cracks
    t=noise(n,9,300+k); t=(t-t.mean())/t.std(); fine=noise(n,34,310+k,3); fine=(fine-fine.mean())/fine.std(); R=(.34+.05*k%.09)*ang(320+k,9,.42,.7)*(1+.10*t); bore=.115*ang(330+k,5,.18); cr=1-sm(r,R*.30,R); inside=1-sm(r,R*.94,R*1.03); bo=1-sm(r,bore*.75,bore*1.15)
    ck=np.zeros((n,n),np.float32); q=np.random.default_rng(340+k)
    for j in range(5):
        a=q.uniform(0,6.28); p=np.array([128.,128.])+np.array([np.cos(a),np.sin(a)])*20
        for _ in range(16): a+=q.uniform(-.45,.45); p2=p+np.array([np.cos(a),np.sin(a)])*q.uniform(3,7); cv2.line(ck,tuple(np.int32(p*16)),tuple(np.int32(p2*16)),1.,1,cv2.LINE_AA,4); p=p2
    ck=ck*(1-sm(r,.5,.92)); col=rgb(.66,.62,.56)*(1+.13*fine+.10*t)[...,None]*(.62+.38*sm(r,bore,R*.9))[...,None]; col=col*(1-bo[...,None])+rgb(.015,.013,.012)*bo[...,None]; halo=np.exp(-(r/.52)**2)*.32*(1-inside); a=np.maximum.reduce([inside,ck*.75,halo]); col=np.where((inside>.02)[...,None],col*inside[...,None]+rgb(.10,.09,.08)*(1-inside[...,None]),rgb(.10,.09,.08)); hole(k,col,a,-cr*13*(1+.10*fine)-bo*26-ck*2+fine*.35*inside,.55)
for k in range(2): # sheet metal: a dished dent with bare bright rim and a torn hole
    t=noise(n,10,400+k); t=(t-t.mean())/t.std(); bore=.17*ang(410+k,7,.30,.6); bo=1-sm(r,bore*.9,bore*1.06); rim=np.exp(-((r-bore*1.22)/.05)**2); dish=np.exp(-(r/.40)**2); sc=np.abs(np.sin(th*23+t*2.2))**14*np.exp(-((r-.33)/.12)**2); col=rgb(.60,.60,.61)*(.75+.45*rim+.08*t)[...,None]; col=col*(1-bo[...,None])+rgb(.01,.01,.012)*bo[...,None]; a=np.maximum.reduce([bo,rim*.98,dish*.30*(r>bore),sc*.5]); col=np.where((rim+bo<.12)[...,None],rgb(.14,.13,.12)+sc[...,None]*.5,col); hole(4+k,col,a,-dish*15+rim*9-bo*18,.6)
for k in range(2): # wood: torn along the grain, pale splinters
    t=noise(n,8,500+k); t=(t-t.mean())/t.std(); g=noise(n,5,510+k); gr=map_coordinates(np.random.default_rng(520+k).random((n,8)),[np.mgrid[0:n,0:n][0]*0+(np.mgrid[0:n,0:n][1]+g*16)%255,np.mgrid[0:n,0:n][0]/40.],order=1); W_=.17*(1+.35*(gr-.5)*2); Lh=.62*(.55+.75*gr); f=np.clip(1-np.sqrt((X/W_)**2*.9+(Y/Lh)**2),0,1); bore=.10*ang(530+k,5,.3); bo=1-sm(r,bore*.8,bore*1.2); ins=sm(f,0,.18); col=rgb(.72,.55,.35)*(.62+.62*gr)[...,None]*(1-.35*sm(f,.3,1))[...,None]; col=col*(1-bo[...,None])+rgb(.02,.014,.01)*bo[...,None]; hole(6+k,col,np.maximum(ins,np.exp(-(r/.34)**2)*.25),-f*9-bo*16+gr*4*ins,.6)
for k in range(4): # blood on a wall: a burst of drops with runs
    q=np.random.default_rng(600+k); A=np.zeros((n,n),np.float32); t=noise(n,8,610+k); t=(t-t.mean())/t.std(); A=np.clip((.24*ang(620+k,8,.45,.6)*(1+.16*t)-r)*22,0,1).astype(np.float32); A=A.copy()
    for j in range(95):
        a=q.uniform(0,6.28); d=22+q.exponential(27); z=q.uniform(.5,3.6)*np.exp(-d/130)
        if d>112: continue
        p=np.array([128+d*np.cos(a),128+d*np.sin(a)]); l=q.uniform(0,4)*z*d/60; cv2.line(A,tuple(np.int32(p*16)),tuple(np.int32((p+l*np.array([np.cos(a),np.sin(a)]))*16)),1.,max(1,int(round(z*1.5))),cv2.LINE_AA,4)
    for j in range(4): x=128+q.normal(0,17); y=128+q.uniform(0,14); l=q.uniform(18,72); cv2.line(A,(int(x*16),int(y*16)),(int((x+q.uniform(-1,1))*16),int((y+l)*16)),1.,2,cv2.LINE_AA,4); cv2.circle(A,(int(x),int(y+l)),2,1.,-1,cv2.LINE_AA)
    A=np.clip(gf(A,.7)*1.15,0,1); th_=np.clip(gf(A,5),0,1); col=rgb(.30,.018,.014)*(1.05-.62*th_)[...,None]; hole(8+k,col,A*.95,gf(A,2)*7,.6)
for k in range(2): # scorch
    t=noise(n,5,700+k,6); t=(t-t.mean())/t.std(); ry=np.abs(np.cos(th*9+t))**.6; f=np.clip(1-r/(.80+.16*t+.10*ry),0,1); hole(12+k,rgb(.028,.024,.021)*np.ones((n,n,1)),np.clip(f*2.2,0,1)**.9*(.95+.08*t),t*.6,.5)
for k in range(2): # knife cut
    a=.5+k*.25; u=X*np.cos(a)+Y*np.sin(a); v_=-X*np.sin(a)+Y*np.cos(a); w=.035*np.clip(1-(u/.8)**2,0,1); f=np.clip((w-np.abs(v_))*70,0,1); hole(14+k,rgb(.09,.08,.07)*np.ones((n,n,1))+.45*np.exp(-((v_-.045)/.02)**2)[...,None],np.maximum(f,np.exp(-((v_-.045)/.02)**2)*np.clip(1-(u/.8)**2,0,1)*.6),-f*10,.6)
# spread colour under the transparent parts so edges don't darken
A=C[...,3:]; b=gf(C[...,:3]*A,(5,5,0))/np.maximum(gf(A,(5,5,0)),1e-4); C[...,:3]=np.where(A>.05,C[...,:3],b); srgb=lambda v:np.where(v<=.0031308,v*12.92,1.055*np.maximum(v,1e-6)**(1/2.4)-.055)
O=np.concatenate([srgb(np.clip(C[...,:3],0,1)),C[...,3:]],-1); cv2.imwrite('hole.webp',np.round(np.clip(O,0,1)*255).astype(np.uint8)[...,[2,1,0,3]],[cv2.IMWRITE_WEBP_QUALITY,88]); cv2.imwrite('hole_n.webp',np.round(np.clip(Nn,0,1)*255).astype(np.uint8)[...,::-1],[cv2.IMWRITE_WEBP_QUALITY,88])
# contact sheet
s=S[1024:,1024:]; Af=s[...,3:]; H=s[...,1:2]; fire=np.clip(np.concatenate([H*2.6,H**1.6*2.,H**2.6*1.6],-1),0,1); p=np.clip(np.array([.62,.58,.52])*s[...,:1]*Af*(H<.02)+fire*Af+np.array([.12,.14,.17])*(1-Af*(H<.02)),0,1)
nz=Nn*2-1; lt=np.clip((nz*np.array([-.5,.62,.6])).sum(-1,keepdims=True),0,1)*1.35+.15; w=np.array([.55,.52,.46]); q=srgb(C[...,:3]*lt*C[...,3:]+srgb(w)*0+(w**2.2)*(1-C[...,3:])*1.0); cv2.imwrite('/tmp/an/fx2.jpg',(np.hstack([p,np.clip(q,0,1)])[...,::-1]*255).astype(np.uint8))
