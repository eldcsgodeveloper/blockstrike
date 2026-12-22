import numpy as np,cv2,os
for n in ('a','v'):
    a=np.fromfile(n+'.raw',np.float32).reshape(1536,8192,4); a=cv2.resize(a,(4096,768),interpolation=cv2.INTER_AREA); al=a[...,3:]; c=a[...,:3]/np.maximum(al,1e-3)
    al=al.copy(); last=767-np.argmax(al[::-1,:,0]>.9,0)
    for x in range(4096): al[last[x]:,x]=1; c[last[x]:,x]=c[last[x]-2,x]
    ys=np.argmax(al[...,0]>.02,0); print(n,'highest row',ys.min())
    c=np.where(al<.002,c[np.minimum(ys+1,767),np.arange(4096)][None],c)
    s=np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-6)**(1/2.4)-.055); o=(np.dstack([np.clip(s,0,1),al[...,0]])*255).astype(np.uint8)
    f='env/pano_'+('alpine' if n=='a' else 'villa')+'.webp'; cv2.imwrite(f,o,[cv2.IMWRITE_WEBP_QUALITY,82]); print(os.path.getsize(f)//1024,'KB'); m=o[...,:3]*(o[...,3:]/255.)+np.array([225,205,180])*(1-o[...,3:]/255.); m=m[:,:1400]; cv2.imwrite(n+'.jpg',cv2.resize(m.astype(np.uint8),(1400,int(1400*(20 if n=='a' else 11)/(1400/4096*360))),interpolation=3))
cv2.imwrite('pano.jpg',np.vstack([cv2.imread(x+'.jpg') for x in 'av']))
