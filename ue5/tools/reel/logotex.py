import numpy as np,cv2,os
from logo import *
O='/home/claude/ue/BlockStrikeUE/Import/UI/'; os.makedirs(O,exist_ok=True)
w,h=4096,1024; f=w/1664; k=2.35*f
a,b=masks(w,h,k,w/2,h/2,slip=2.2); l=scar(w,h,k,w/2,h/2)
INK=np.array([0xd7,0xe1,0xe8],'f4'); HOT=np.array([0x3a,0x9a,0xf2],'f4'); CORE=np.array([0xa6,0xdc,0xff],'f4')   # BGR
word_=np.zeros((h,w,4),'f4'); word_[...,:3]=INK; word_[...,3]=np.maximum(a,b)*255
g=(cv2.GaussianBlur(l,(0,0),16*f)*1.5+cv2.GaussianBlur(l,(0,0),4.5*f)*.6).clip(0,1)*.62
A=l+g*(1-l); C_=(CORE*l[...,None]+HOT*(g*(1-l))[...,None])/np.maximum(A,1e-4)[...,None]
sc=np.zeros((h,w,4),'f4'); sc[...,:3]=np.where(A[...,None]>1e-3,C_,HOT); sc[...,3]=A*255
def save(n,x,W):
    p=x.copy(); al=p[...,3:]/255; p[...,:3]*=al; p=cv2.resize(p,(W,W//4),interpolation=cv2.INTER_AREA); al=p[...,3:]/255; base=INK if 'word' in n else HOT
    p[...,:3]=np.where(al>1/512,p[...,:3]/np.maximum(al,1e-4),base); cv2.imwrite(O+n+'.png',p.clip(0,255).round().astype('u1'))
save('logo_word',word_,2048); save('logo_scar',sc,2048); save('logo_word_s',word_,512); save('logo_scar_s',sc,512)
# the icon: the S with the cut, on dark
def icon(S):
    n=1024; s,c=surf(n,n); r=150
    c.new_path(); import math as m
    for (x,y,q) in((n-r,r,-.5),(n-r,n-r,0),(r,n-r,.5),(r,r,1)): c.arc(x,y,r,q*m.pi,(q+.5)*m.pi)
    c.close_path(); g=C.LinearGradient(0,0,0,n); g.add_color_stop_rgb(0,.115,.12,.13); g.add_color_stop_rgb(1,.03,.032,.036); c.set_source(g); c.fill()
    k=6.9; T=m.tan(m.radians(-12)); cy=n/2+10
    for side in(-1,1):
        c.save(); c.new_path(); gp=30
        c.move_to(-50,cy+(-50-n/2)*T+side*gp); c.line_to(n+50,cy+(n+50-n/2)*T+side*gp); c.line_to(n+50,n/2+side*3000); c.line_to(-50,n/2+side*3000); c.close_path(); c.clip()
        c.translate(n/2+side*22,n/2); c.scale(k,k); c.translate(-31,-50)
        for p in LET['S'][1]:
            for i,q in enumerate(p): (c.move_to if i==0 else c.line_to)(*q)
            c.close_path()
        c.set_source_rgb(0xe8/255,0xe1/255,0xd7/255); c.fill(); c.restore()
    base=arr(s).astype('f4'); s2,c=surf(n,n)
    x0,x1=60,n-60; c.move_to(x0,cy+(x0-n/2)*T); c.line_to(n/2,cy-17); c.line_to(x1,cy+(x1-n/2)*T); c.line_to(n/2,cy+17); c.close_path(); c.set_source_rgba(1,1,1,1); c.fill()
    L=arr(s2)[...,3].astype('f4')/255; gl=(cv2.GaussianBlur(L,(0,0),34)*1.5+cv2.GaussianBlur(L,(0,0),10)*.5).clip(0,1)*.75*(base[...,3]/255)
    im=base.copy(); 
    im[...,:3]=im[...,:3]*(1-gl[...,None])+HOT*gl[...,None]; im[...,:3]=im[...,:3]*(1-L[...,None])+CORE*L[...,None]; im[...,3]=np.maximum(im[...,3],0)
    return cv2.resize(im,(S,S),interpolation=cv2.INTER_AREA).clip(0,255).astype('u1')
from PIL import Image
I=[Image.fromarray(cv2.cvtColor(icon(s),cv2.COLOR_BGRA2RGBA)) for s in(256,)]
os.makedirs('/home/claude/ue/BlockStrikeUE/Build/Windows',exist_ok=True)
I[0].save('/home/claude/ue/BlockStrikeUE/Build/Windows/Application.ico',sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)]); I[0].save('/tmp/icon.png')
x=np.zeros((700,1664,3),'f4')+np.array([90,110,120],'f4'); x[:416]=(12,13,14)
for n in('logo_word','logo_scar'):
    t=cv2.resize(cv2.imread(O+n+'.png',-1).astype('f4'),(1664,416),interpolation=cv2.INTER_AREA); al=t[...,3:]/255; x[:416]=x[:416]*(1-al)+t[...,:3]*al
    t=cv2.resize(cv2.imread(O+n+'_s.png',-1).astype('f4'),(256,64),interpolation=cv2.INTER_AREA); al=t[...,3:]/255; x[520:584,60:316]=x[520:584,60:316]*(1-al)+t[...,:3]*al
ic=np.array(I[0]).astype('f4'); al=ic[...,3:]/255; x[430:686,500:756]=x[430:686,500:756]*(1-al)+ic[...,2::-1]*al
for j,s in enumerate((64,48,32,16)): q=np.array(I[0].resize((s,s),Image.LANCZOS)).astype('f4'); al=q[...,3:]/255; xx=800+j*90; x[520:520+s,xx:xx+s]=x[520:520+s,xx:xx+s]*(1-al)+q[...,2::-1]*al
cv2.imwrite('/tmp/s.png',x.astype('u1'))
