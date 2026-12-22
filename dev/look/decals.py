import cv2,numpy as np,os
S=512; R=np.random.default_rng(5)
def noise(s,seed,oct=6):
    r=np.random.default_rng(seed); o=np.zeros((S,S),np.float32); a=1;t=0
    for k in range(oct):
        n=max(2,int(S/s*2**k)); g=r.random((n+3,n+3)).astype(np.float32); o+=a*cv2.resize(g,(S+int(S*3/n),)*2,interpolation=cv2.INTER_CUBIC)[:S,:S]; t+=a; a*=.55
    o/=t; return np.clip((o-o.mean())/o.std()*.2+.5,0,1)
yy,xx=np.mgrid[0:S,0:S].astype(np.float32); u=xx/S-.5; v=yy/S-.5; r=np.sqrt(u*u+v*v)*2
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
def out(rgb,a,EDGE=16):
    e=np.minimum(np.minimum(xx,S-1-xx),np.minimum(yy,S-1-yy)); a=a*ss(2,EDGE,e); rgb=np.broadcast_to(np.array(rgb,np.float32),(S,S,3)) if np.ndim(rgb)==1 else rgb
    return np.dstack([rgb[...,::-1].clip(0,255),(a*255).clip(0,255)]).astype(np.uint8)
def lines(n,seed,w0,branch=.12,steps=46,step=17):
    q=np.random.default_rng(seed); m=np.zeros((S*2,S*2),np.uint8); st=[(S,S,q.random()*6.28,w0) for _ in range(n)]
    while st:
        x,y,a,w=st.pop()
        for _ in range(steps):
            b_=a+q.normal(0,.62); X=x+np.cos(b_)*step; Y=y+np.sin(b_)*step; cv2.line(m,(int(x),int(y)),(int(X),int(Y)),255,max(1,int(w)),cv2.LINE_AA); x,y=X,Y; w*=.975
            if q.random()<branch*.35 and w>1.5: st.append((x,y,a+q.choice([-1,1])*q.uniform(.5,1.2),w*.65))
            if w<.8 or not(0<x<2*S and 0<y<2*S): break
    return cv2.resize(m,(S,S),interpolation=cv2.INTER_AREA).astype(np.float32)/255
n1,n2,n3=noise(220,1),noise(60,2),noise(16,3)
T=[]
T.append(out([38,32,26],ss(1,.35,r+(n1-.5)*1.3+(n2-.5)*.5)*(.45+.4*n2),110))                      # 0 stain
tr=np.zeros((S,S),np.float32)                                                                  # 1 tyre tracks
for c in (.25,.75):
    d=np.abs(xx/S-c-.012*np.sin(yy/90))/.075; band=ss(1.05,.85,d); tread=.55+.45*((np.mod(yy+np.abs(xx-c*S)*.8,22)<13).astype(np.float32)); tread*=1-.7*(np.abs(d-.33)<.05); tr+=band*tread
T.append(out([44,38,31],cv2.GaussianBlur(tr,(0,0),1.1)*ss(.3,.62,n1*.6+n2*.4)*ss(0,90,yy)*ss(S,S-90,yy)*.75))
ck=lines(5,11,7); T.append(out([26,23,20],np.clip(ck*1.3,0,1)*.9+cv2.GaussianBlur(ck,(0,0),7)*.35))   # 2 cracks
g=(200+55*n3)[...,None]*np.array([1,1,1]); T.append(out(g,ss(1,.25,r+(n1-.5)*1.5+(n2-.5)*.7)*(.55+.45*ss(.3,.6,n3)),110))  # 3 dust (tinted in game)
st=np.zeros((S,S),np.float32)                                                                  # 4 leak streaks
for i in range(46):
    x=R.uniform(30,S-30); L=R.uniform(.25,.95)*S; w=R.uniform(2,11); st+=np.exp(-((xx-x-3*np.sin(yy/60+i))/w)**2)*np.clip(1-yy/L,0,1)**1.3*R.uniform(.25,.8)
T.append(out([48,38,28],np.clip(st,0,1)*(.45+.55*n2)*ss(0,12,yy)*ss(.5,.3,np.abs(u))))
im=np.full((S,S,3),120,np.float32); al=np.zeros((S,S),np.float32)                              # 5 bullet holes
for i in range(17):
    a,b=R.normal(0,.2,2).clip(-.4,.4); q=R.uniform(.018,.04); d=np.sqrt((u-a)**2+(v-b)**2)/q+(n3-.5)*1.5+(n2-.5)*1.0; chip=ss(1.5,1.1,d); hole=ss(.62,.4,d); c=np.array([196,186,168])*(.72+.5*n3[...,None])*(1-.35*ss(.0,-.03,v-b)[...,None]); im=im*(1-chip[...,None])+c*chip[...,None]; im=im*(1-hole[...,None])+22*hole[...,None]; al=np.maximum(al,chip)
T.append(out(im,al))
P=np.full((S,S,3),0,np.float32); al=np.zeros((S,S),np.float32)                                  # 6 torn posters
for (x0,y0,w,h,bg,fg) in [(40,40,190,270,(202,190,160),(120,36,28)),(255,70,200,280,(178,176,166),(42,58,82)),(120,270,180,210,(196,182,140),(38,40,38))]:
    M=((xx>x0)&(xx<x0+w)&(yy>y0)&(yy<y0+h)).astype(np.float32); ed=np.minimum(np.minimum(xx-x0,x0+w-xx),np.minimum(yy-y0,y0+h-yy)); M*=ss(-2,6,ed-(n2-.35)*75*(n1>.42)); c=np.zeros((S,S,3),np.float32)+np.array(bg); k=np.zeros((S,S),np.uint8); cv2.rectangle(k,(x0+14,y0+16),(x0+w-14,y0+int(h*.42)),255,-1); cv2.circle(k,(x0+w//2,y0+int(h*.29)),int(w*.16),0,-1)
    for j in range(6): cv2.rectangle(k,(x0+14,y0+int(h*.5)+j*18),(x0+14+int((w-28)*R.uniform(.5,1)),y0+int(h*.5)+j*18+(11 if j==0 else 6)),255,-1)
    f=(k/255.*ss(.25,.45,n3))[...,None]; c=c*(1-f)+np.array(fg)*f; c*=(.72+.4*n2[...,None]); P=P*(1-M[...,None])+c*M[...,None]; al=np.maximum(al,M)
T.append(out(P,al))
an=np.arctan2(v,u); ray=cv2.GaussianBlur(noise(30,9),(0,0),1); ry=np.interp((an+np.pi)/(2*np.pi)*63,np.arange(64),R.random(64)); T.append(out([16,14,13],ss(1,.12,r*(1.0+.45*(ry-.5))+(n1-.5)*.7+(n3-.5)*.25)*.92,70))  # 7 scorch
im=np.vstack([np.hstack(T[:4]),np.hstack(T[4:])]); cv2.imwrite('env/decals.webp',im,[cv2.IMWRITE_WEBP_QUALITY,86]); print(im.shape,os.path.getsize('env/decals.webp')//1024,'KB')
b=im[...,:3]*(im[...,3:]/255.)+np.array([150,170,185])*(1-im[...,3:]/255.); cv2.imwrite('dec.jpg',cv2.resize(b.astype(np.uint8),None,fx=.6,fy=.6,interpolation=3))
