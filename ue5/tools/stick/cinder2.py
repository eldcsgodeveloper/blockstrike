import cairocffi as cairo,numpy as np,cv2,math
from art import D,hx,arr,N
def shard():
    d=D(); K='1a0d08'; O=[(-30,-440),(150,-330),(270,-60),(215,250),(30,440),(-170,330),(-280,60),(-205,-270)]; c1,c2,c3=(-40,-170),(60,60),(-95,150)
    F=[([O[0],O[1],c1],['3b3230','6a5b55']),([O[7],O[0],c1],['5c4f4a','8a7a72']),([O[1],O[2],c2,c1],['2a2220','43302a']),([O[6],O[7],c1,c3],['4a3a34','a0481c']),([c1,c2,c3],['ff9a2e','ffd86a']),([O[2],O[3],c2],['5e1f0e','c23a12']),([O[3],O[4],c2],['a8280d','ff6a1a']),([O[4],c3,c2],['ff7a1c','ffcf55']),([O[5],O[4],c3],['e2430f','ff9a2e']),([O[6],O[5],c3],['7a1f0c','e2521a'])]
    d.poly(O,K,K,54)
    for P,g in F:
        x=[p[0] for p in P]; y=[p[1] for p in P]; d.poly(P,line=None,grad=((min(x),min(y),max(x),max(y)),g)); 
    q=d.c
    for P,w,c in (([O[7],c1,O[1]],9,('ffe7b8',.55)),([c1,c2,O[2]],11,('ffd98a',.8)),([c1,c3,O[6]],11,('ffe7a8',.85)),([c3,c2,O[4]],10,('fff3c4',.9)),([c3,O[4]],10,('fff3c4',.8)),([c3,O[5]],9,('ffd98a',.7)),([c2,O[3]],9,('ff9a4a',.7)),([c1,O[0]],8,('d8c8bc',.5))): d.poly(P,line=c,w=w,close=False)
    S=[(-150,-300),(-60,-215),(-85,-120),(20,-40),(-15,60),(85,150),(70,270),(120,350)]
    for w,c in((46,('ff5a10',.55)),(28,'ffb53a'),(12,'fffbe2')): d.poly(S,line=c,w=w,close=False)
    return arr(d.s).astype('f4')/255
a=shard(); al=a[...,3:]; hot=np.clip(a[...,2]-.62,0,1)[...,None]*2.2; gl=cv2.GaussianBlur((a[...,:3]*hot).astype('f4'),(0,0),30)*.9; rgb=a[...,:3]/np.maximum(al,1e-4); ga=np.clip(cv2.GaussianBlur(al[...,0],(0,0),34)*.55,0,.5)[...,None]
A=al+(1-al)*ga; c=(np.clip(rgb+gl*.5,0,1)*al+np.array([.06,.32,1.])*(1-al)*ga)/np.maximum(A,1e-4); o=(np.clip(np.dstack([c,A]),0,1)*255).astype('u1')
big=cv2.resize(o,(256,256),interpolation=3); cv2.imwrite('ui/cinder.png',big)
# small: no outer glow, cropped to the stone, a little brighter
t=(np.clip(np.dstack([np.clip(rgb*1.12,0,1),al]),0,1)*255).astype('u1')[25:999,212:812]; p=np.zeros((974,974,4),'u1'); p[:,187:787]=t; cv2.imwrite('ui/cinder_s.png',cv2.resize(p,(64,64),interpolation=3))
s=cv2.imread('ui/cinder_s.png',-1)
def on(i,z): i=cv2.resize(i,(z,z),interpolation=3).astype('f4'); k=i[...,3:]/255; return (i[...,:3]*k+np.array([20,18,17])*(1-k)).astype('u1')
C=np.zeros((420,760,3),'u1'); C[:]=(20,18,17); C[2:402,2:402]=on(o,400); x=430
for z in(64,40,30,22,18): C[60:60+z,x:x+z]=on(s,z); x+=z+16
cv2.imwrite('/tmp/q.png',C)
