import cv2,numpy as np,os
def bleed(a):
    al=a[...,3].astype(np.float32)/255; c=a[...,:3].astype(np.float32)*al[...,None]; o=np.zeros_like(c); w=np.zeros_like(al)
    for s in (2,6,20,80):
        cc=cv2.GaussianBlur(c,(0,0),s); ww=cv2.GaussianBlur(al,(0,0),s); m=(w<1e-3)&(ww>2e-3); o[m]=cc[m]/ww[m][:,None]; w[m]=1
    r=a.copy(); k=np.clip(al*4,0,1)[...,None]; r[...,:3]=np.clip(a[...,:3]*k+o*(1-k),0,255).astype(np.uint8); return r
def snow(a,seed):
    al=a[...,3].astype(np.float32)/255; h=a.shape[0]
    up=np.zeros_like(al)
    for d in (3,6,10,15): s=np.roll(al,d,0); s[:d]=0; up+=1-s*0.98
    up/=4; R=np.random.default_rng(seed); n=cv2.GaussianBlur(R.random(al.shape).astype(np.float32),(0,0),14); n=(n-n.min())/(n.max()-n.min()); f=cv2.GaussianBlur(R.random(al.shape).astype(np.float32),(0,0),1.5); f=(f-f.min())/(f.max()-f.min())
    dens=cv2.blur(al,(25,25)); k=np.clip((cv2.GaussianBlur(up,(0,0),1.2)*0.9+n*0.7+f*.35-0.78)*3,0,1)*np.clip(dens*2,0,1); g=np.clip(1-(np.arange(h)/h-.8)*6,0,1)[:,None]; k=(k*g)[...,None]*.93
    r=a.astype(np.float32); s=np.array([250,243,236],np.float32)*(0.78+0.22*f[...,None]); r[...,:3]=r[...,:3]*(1-k)+s*k; return r.clip(0,255).astype(np.uint8)
def card(out,name,sn=False,W=512,gain=1.0):
    P=[]
    for i in (0,1):
        a=cv2.imread(f'trees/{name}_{i}.png',-1)
        if sn: a=snow(a,i+3)
        P.append(a)
    H=int(round(W*P[0].shape[0]/P[0].shape[1])); H=min(1536,H)
    if H>1024: k=1024/H; H=1024; w=int(W*k)//4*4
    else: w=W
    Q=[]
    for a in P:
        a=bleed(a); a[...,:3]=np.clip(a[...,:3].astype(np.float32)*gain,0,255); b=cv2.resize(a,(w-8,H-4),interpolation=cv2.INTER_AREA); al=b[...,3].astype(np.float32); b[...,3]=np.clip(al*1.35,0,255); b=cv2.copyMakeBorder(b,4,0,4,4,cv2.BORDER_REPLICATE); b[:4,:,3]=0; b[:,:4,3]=0; b[:,-4:,3]=0; Q.append(b)
    im=np.hstack(Q); cv2.imwrite(f'env/{out}.webp',im,[cv2.IMWRITE_WEBP_QUALITY,84]); print(out,im.shape,os.path.getsize(f'env/{out}.webp')//1024,'KB')
card('t_firsnow_a','fir_sapling_medium_a_LOD0',True); card('t_firsnow_b','fir_tree_01_a_LOD0',True)
card('t_olive','island_tree_01_LOD0',W=640,gain=1.15); card('t_tree','tree_small_02_LOD0',W=512); card('t_broad','jacaranda_tree_LOD0',W=768,gain=1.2); card('t_pine','pine_tree_01_a_LOD0',gain=1.25)
for o,n in [('sky_dunes','sunflowers'),('sky_souk','kloofendal_43d_clear'),('sky_harbor','overcast_soil'),('sky_alpine','snow_field'),('sky_villa','kloofendal_48d_partly_cloudy')]:
    a=cv2.imread(f'hdr/{n}_puresky.jpg'); a=a[:int(a.shape[0]*.5)]; a=cv2.resize(a,(4096,1024),interpolation=cv2.INTER_AREA); cv2.imwrite(f'env/{o}.jpg',a,[cv2.IMWRITE_JPEG_QUALITY,84]); print(o,os.path.getsize(f'env/{o}.jpg')//1024,'KB')
