"""what a bullet leaves: 4 in plaster or stone, 2 in sheet metal, 2 in wood, 4 blood, 2 scorches, 2 knife cuts. 4 x 4 pictures, colour and relief"""
import numpy as np,cv2,sys
from tex import noise,ss
S=512; yy,xx=np.mgrid[0:S,0:S].astype('f4'); X=(xx-255.5)/256; Y=(yy-255.5)/256; R=np.hypot(X,Y); A=np.arctan2(Y,X)
def ring(seed,rough,lob=7):   # a ragged outline: how far out it is broken in each direction
    r=np.random.default_rng(seed); s=np.zeros_like(A)
    for k in range(1,26): s+=np.sin(k*A+r.uniform(0,6.28))*r.uniform(.4,1)*rough/(1+(k/lob)**1.5)
    return s
def rag(seed,k): return ((noise(S,S,11,11,seed,3)-.5)*1.0+(noise(S,S,30,30,seed+1,4)-.5)*.55+(noise(S,S,5,5,seed+2,2)-.5)*.7)*k   # broken where the stuff is weak, not in petals
def n(c,seed,o=5): return noise(S,S,c,c,seed,o)
def cell(kind,i):
    s=kind*10+i*37+3; a=np.zeros((S,S),'f4'); c=np.zeros((S,S,3),'f4'); h=np.zeros((S,S),'f4'); f=n(34,s,5); m=n(9,s+1,5)
    if kind==0:   # a shallow crater in render: broken edge, bare sand and grit inside, a small deep hole, dust about it
        d=R/.195+rag(s,2.1); inn=ss(d,1.03,.97); hole=ss(R/(.043*(1+ring(s+5,.10,4))),1.12,.8); bowl=np.clip(1-R/.2,0,1)**.8*inn
        base=np.array([.455,.415,.355],'f4')*(.66+.62*f)[...,None]*(1-.42*bowl)[...,None]; grit=ss(n(60,s+2,3),.63,.72)[...,None]; base=base*(1-grit*.45)
        lip=ss(np.abs(d-1),.10,.0)*inn; base=base*(1+.22*lip)[...,None]; c[:]=np.array([.40,.37,.33],'f4'); dust=ss(R+(m-.5)*.25,.52,.16)*.20*(.5+f)
        chips=ss(n(26,s+4,3),.70,.73)*ss(d,2.0,1.2)*ss(d,1.0,1.1); c=c*(1-chips[...,None])+chips[...,None]*np.array([.42,.385,.33])
        c=c*(1-inn[...,None])+base*inn[...,None]; c*=(1-.95*hole)[...,None]; a=np.maximum(np.maximum(dust,chips*.9),np.maximum(inn*.97,hole)); h=-inn*(.35+bowl*1.0+(f-.5)*.35)-hole*1.3-chips*.25
        r=np.random.default_rng(s+9)
        for _ in range(r.integers(1,4)):   # hair cracks, thin and broken off
            t=r.uniform(0,6.28); p=np.array([np.cos(t),np.sin(t)])*.19; L=[p.copy()]
            for _ in range(r.integers(4,9)): t+=r.normal(0,.38); p=p+np.array([np.cos(t),np.sin(t)])*r.uniform(.02,.05); L.append(p.copy())
            k=np.zeros((S,S),'u1'); cv2.polylines(k,[np.int32((np.array(L)*256+255.5)*16)],False,255,1,cv2.LINE_AA,4); k=k.astype('f4')/255*.5; c=c*(1-k[...,None])+np.array([.07,.06,.05])*k[...,None]; a=np.maximum(a,k); h-=k*.2
    if kind==1:   # paint knocked off, bare bright steel pushed in, a clean dark hole
        g=ring(s,.05,5); hole=ss(R/(.082*(1+g)),1.06,.93); d=R/(.082*(1+g)); dent=ss(d,2.6,1.0); fd=R/.150+rag(s,1.5); bare=ss(fd,1.03,.97)
        st=np.array([.30,.30,.305],'f4')*(.72+.5*n(3,s+7)+.25*(f-.5))[...,None]; pr=ss(np.abs(fd-1.02),.09,0); c[:]=np.array([.16,.09,.05],'f4')*(.6+.8*f)[...,None]; smear=ss(R+(m-.5)*.3,.42,.12)*.30
        c=np.where(smear[...,None]>0,np.array([.10,.10,.105],'f4'),c); c=c*(1-pr[...,None])+np.array([.17,.10,.055])*pr[...,None]; c=c*(1-bare[...,None])+st*(1-.45*ss(d,1.9,1.0))[...,None]*bare[...,None]; lip=ss(np.abs(d-1.12),.14,0); c*=(1+.55*lip)[...,None]; c*=(1-.97*hole)[...,None]; a=np.maximum(np.maximum(bare,hole),np.maximum(smear,pr*.8)); h=-dent*.8+lip*.45-hole*1.6
    if kind==2:   # splintered along the grain, pale fresh wood, a dark ragged hole
        gx=noise(S,S,2.2,70,s,4); lng=ring(s,.12); e=np.hypot(X/(.075*(1+(gx-.5)*2.4)),Y/(.26*(1+(noise(S,S,1.2,46,s+2,3)-.5)*2.6))); inn=ss(e,1.04,.94); hole=ss(np.hypot(X/.043,Y/.055)/(1+ring(s+5,.14,5)),1.1,.85)
        w=np.array([.36,.25,.145],'f4')*(.52+.85*gx)[...,None]; w*=(1-.45*ss(np.hypot(X/.09,Y/.14),1.,.2))[...,None]; c[:]=np.array([.13,.09,.06],'f4'); br=ss(np.hypot(X,Y)+(m-.5)*.2,.24,.07)*.32
        c=c*(1-inn[...,None])+w*inn[...,None]; c*=(1-.95*hole)[...,None]; a=np.maximum(np.maximum(inn*.97,hole),br); h=-inn*(.4+(gx-.5)*1.6)-hole*1.4
    if kind==3:   # blood: one dense patch, thinner at its rim, fine drops thrown one way
        r=np.random.default_rng(s); D=np.zeros((S,S),'f4'); t0=r.uniform(0,6.28)
        for _ in range(230):
            t=t0+r.normal(0,.75 if r.random()<.75 else 2.2); q=.10+abs(r.normal(0,.27)); z=(r.random()**5)*.030*(1.15-min(q,1))+.0028; L=z*(1+q*2.2*r.random()); q=min(q,.92-L); p=np.array([np.cos(t),np.sin(t)])*q; k=np.zeros((S,S),'u1')
            cv2.ellipse(k,(np.int32((p*256+255.5)*16).tolist()),(int(L*256*16),int(z*256*16)),np.degrees(t),0,360,255,-1,cv2.LINE_AA,4); D=np.maximum(D,k.astype('f4')/255*r.uniform(.55,.95))
        d=R/.145+rag(s,2.3); blob=ss(d,1.03,.95); mist=ss(R+(m-.5)*.5,.42,.05)*ss(n(80,s+3,3),.56,.66)*.55; a=np.maximum(np.maximum(blob*(.80+.18*ss(d,.4,1.)),D),mist); c[:]=np.array([.105,.007,.006],'f4')*(.62+.6*n(6,s+4))[...,None]; c*=(1-.38*ss(np.abs(d-.95),.12,0))[...,None]; h=blob*.12*(1-ss(d,.8,1.))
    if kind==4:   # soot
        d=R+(m-.5)*.62+(n(4,s+2)-.5)*.5; a=ss(d,.80,.12)*(.60+.55*f)*.93*ss(R,.97,.80); c[:]=np.array([.036,.032,.029],'f4')*(.7+.9*f)[...,None]; ash=ss(n(14,s+6),.60,.72)*ss(R,.55,.1)*.5; c+=ash[...,None]*np.array([.14,.13,.12]); h=(f-.5)*.12*a
    if kind==5:   # a knife's cut
        t=np.radians(32 if i==0 else 43); u=X*np.cos(t)+Y*np.sin(t); v=-X*np.sin(t)+Y*np.cos(t); v=v-.035*u*u; w=.0145*np.clip(1-(np.abs(u)/.55)**2.4,0,1)*(1+.35*(noise(S,S,8,8,s)-.5)); k=ss(np.abs(v),w+.004,w-.002)*(np.abs(u)<.55); rim=ss(np.abs(v+.012),.016,.004)*ss(np.abs(u),.54,.3)*(1-k); c[:]=np.array([.055,.05,.045],'f4'); c=np.where((rim>k)[...,None],np.array([.42,.39,.34],'f4'),c); a=np.maximum(k*.95,rim*.45*(.4+f)); h=-k*1.1+rim*.3
    return np.clip(c,0,1),np.clip(a,0,1)*ss(np.maximum(np.abs(X),np.abs(Y)),.99,.93),h
def main():
    C=np.zeros((2048,2048,4),'u1'); N=np.zeros((2048,2048,3),'u1'); L=[(0,i) for i in range(4)]+[(1,0),(1,1),(2,0),(2,1)]+[(3,i) for i in range(4)]+[(4,0),(4,1),(5,0),(5,1)]
    for k,(q,i) in enumerate(L):
        c,a,h=cell(q,i); h=cv2.GaussianBlur(h.astype('f4'),(0,0),1.1); gx=cv2.Sobel(h,cv2.CV_32F,1,0)*.55; gy=cv2.Sobel(h,cv2.CV_32F,0,1)*.55; z=1/np.sqrt(gx*gx+gy*gy+1); s=np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-6)**(1/2.4)-.055); y,x=k//4*S,k%4*S
        C[y:y+S,x:x+S]=np.dstack([s[...,::-1],a])*255; N[y:y+S,x:x+S]=(np.dstack([z,gy*z*GY,-gx*z])*.5+.5)*255
    cv2.imwrite('out/holes.png',C); cv2.imwrite('out/holes_n.png',N)
GY=1; main()
