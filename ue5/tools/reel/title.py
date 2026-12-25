"""The name: a tracer crosses the dark, lights the letters as it goes and cuts them in two; the line cools. frame(i) -> BGR float 1080x1920, ends exactly as the menu draws it."""
import numpy as np,cv2,math
from logo import *
W_,H_=1920,1080; N=150; HIT=.10; RUN=.13
INK=np.array([0xd7,0xe1,0xe8],'f4')/255; HOT=np.array([0x3a,0x9a,0xf2],'f4')/255; CORE=np.array([0xa6,0xdc,0xff],'f4')/255; BLACK=np.array([7,6,5],'f4')/255
R=np.random.RandomState(4)
# sparks and chips: born when the tracer passes them
M=620; bx=R.uniform(-20,WIDE+20,M); born=HIT+RUN*(bx+40)/(WIDE+80); ang=R.uniform(-1,1,M)*1.35+np.where(R.rand(M)<.5,-math.pi/2,math.pi/2); sp=R.gamma(2.,170,M)
vx=np.cos(ang)*sp+R.uniform(100,620,M); vy=np.sin(ang)*sp; life=R.uniform(.25,1.15,M); size=R.uniform(.8,2.4,M)
def fbm(n,seed):
    q=np.random.RandomState(seed); a=np.zeros((n,n),'f4')
    for o in range(6): s=4<<o; a+=cv2.resize(np.pad(q.rand(s,s).astype('f4'),2,mode='wrap'),(n+4*n//s,)*2,interpolation=cv2.INTER_CUBIC)[2*n//s:2*n//s+n,2*n//s:2*n//s+n]*.55**o
    a-=a.min(); return a/a.max()
F1,F2=fbm(1024,1),fbm(1024,2)
YY,XX=np.mgrid[0:H_//4,0:W_//4].astype('f4'); XX*=4; YY*=4
def smooth(x): x=min(1,max(0,x)); return x*x*(3-2*x)
def out(x,p=3): return 1-(1-min(1,max(0,x)))**p
def frame(i):
    t=i/60.; a=t-HIT; cx,cy=W_/2,H_/2
    # the picture is knocked by the shot and settles; the last half second doesn't move at all
    push=1+.055*(1-out(a/1.5,4))*(a>0); sh=9*math.exp(-a*9) if a>0 else 0
    cx+=sh*math.sin(a*97); cy+=sh*math.cos(a*83); k=2.35*push
    upto=min(1.,max(0,a/RUN)); im=np.zeros((H_,W_,3),'f4')+BLACK
    if a<=0: return im
    slip=2.2*(1-math.exp(-a*16)*math.cos(a*26)); gap=5.2*min(1,a/.05)
    A,B=masks(W_,H_,k,cx,cy,gap,slip,upto)
    head=cx+k*(-40+(WIDE+80)*(a/RUN)-WIDE/2); lit=np.clip((head-np.arange(W_))/90,0,1).astype('f4') if a<RUN+.1 else np.ones(W_,'f4')
    m=np.maximum(A,B)*lit[None]
    # letters come up burning and cool to bone
    heat=math.exp(-a*6.5); col=INK*(1-heat)+np.array([.75,.93,1.],'f4')*heat*1.25
    # smoke torn off the wall, along the line
    s=H_//4; d=(YY-(cy+(XX-cx)*TILT))/(60+230*out(a/1.6)); u=((XX*.5+t*46)%1024).astype('f4'); v=((YY*.8+t*(-24))%1024).astype('f4')
    n1=cv2.remap(F1,u,v,cv2.INTER_LINEAR,borderMode=cv2.BORDER_WRAP); n2=cv2.remap(F2,(XX*1.3+t*90+n1*160)%1024,(YY*1.6+n1*120)%1024,cv2.INTER_LINEAR,borderMode=cv2.BORDER_WRAP)
    hz=np.exp(-d*d)*np.clip(n1*1.5+n2-1.05,0,1)*np.clip((head-XX)/200,0,1)*math.exp(-a*1.3)*.95*smooth((2.0-t)/.6)
    im+=cv2.resize(hz,(W_,H_),interpolation=cv2.INTER_CUBIC)[...,None]*np.array([.30,.50,.72],'f4')
    im=im*(1-m[...,None])+m[...,None]*col
    x1=min(WIDE+46.,-46+(WIDE+92)*max(0,a/RUN)); L=scar(W_,H_,k,cx,cy,x1=x1,thick=2.1+5*math.exp(-a*11))
    g=cv2.GaussianBlur(cv2.resize(L,(W_//4,H_//4),interpolation=cv2.INTER_AREA),(0,0),4.)*1.5; g=cv2.resize(g,(W_,H_))+cv2.GaussianBlur(L,(0,0),4.5)*.6
    # exactly the menu's own glow at rest, much more when fresh
    gl=np.clip(g,0,1)*.62; im=im*(1-gl[...,None])+HOT*gl[...,None]; ex=math.exp(-a*5)*1.6
    if ex>.01: im+=(cv2.resize(cv2.GaussianBlur(cv2.resize(L,(W_//8,H_//8),interpolation=cv2.INTER_AREA),(0,0),11),(W_,H_))*ex*2.2)[...,None]*HOT
    im=im*(1-L[...,None])+L[...,None]*(CORE*(1-heat)+np.array([1.2,1.2,1.2],'f4')*heat)
    # sparks
    S_=np.zeros((H_,W_),'f4'); q=t-born; on=(q>0)&(q<life)
    for j in np.where(on)[0]:
        e=(1-math.exp(-q[j]*3.2))/3.2; X=cx+k*(bx[j]-WIDE/2)+vx[j]*e; Y=cy+k*(yline(bx[j])-H/2)+vy[j]*e+430*q[j]**2; b=(1-q[j]/life[j])**1.5
        dx=vx[j]*math.exp(-q[j]*3.2)*.018; dy=(vy[j]*math.exp(-q[j]*3.2)+860*q[j])*.018
        cv2.line(S_,(int((X-dx)*16),int((Y-dy)*16)),(int(X*16),int(Y*16)),float(b*size[j]*.8),1,cv2.LINE_AA,4)
    im+=S_[...,None]*np.array([.42,.78,1.1],'f4')+cv2.GaussianBlur(S_,(0,0),5)[...,None]*np.array([.25,.8,1.5],'f4')
    fl=math.exp(-a*22)*.55; return np.clip(im+fl*np.array([.62,.85,1.],'f4'),0,1)
if __name__=='__main__':
    import sys
    P=[5,8,11,16,24,40,70,149]; T=np.zeros((1080,1920,3),'f4')
    for n,i in enumerate(P): T[(n//3)*360:(n//3)*360+360,(n%3)*640:(n%3)*640+640]=cv2.resize(frame(i),(640,360),interpolation=cv2.INTER_AREA)
    cv2.imwrite('/tmp/s.jpg',(T*255).astype('u1'),[1,90])
