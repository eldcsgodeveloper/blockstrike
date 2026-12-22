import numpy as np, soundfile as sf, scipy.signal as sg, os
SR=48000; FA='/tmp/snd/fa/w/'
def load(n):
    p='/tmp/snd/c/'+n+'.npy'; os.makedirs('/tmp/snd/c',exist_ok=True)
    if os.path.exists(p): return np.load(p)
    x,sr=sf.read(FA+n+'.wav',always_2d=True,dtype='float32'); x=sg.resample_poly(x,1,sr//SR,axis=0).astype(np.float32); np.save(p,x); return x
def env(x,ms=2):
    m=np.abs(x).max(1) if x.ndim>1 else np.abs(x); n=max(1,int(SR*ms/1000)); return np.maximum.reduceat(m,np.arange(0,len(m),n)),n
def onsets(x,rel=.25,gap=.35):
    e,n=env(x); th=e.max()*rel; out=[]; last=-9
    for i in range(1,len(e)):
        if e[i]>th and (i*n/SR-last)>gap:
            k=i*n; 
            while k>0 and np.abs(x[k-n:k]).max()>e.max()*.02 and i*n-k<SR*.01: k-=n
            out.append(k/SR); last=i*n/SR
        elif e[i]>th: pass
    return out
def db(v): return 20*np.log10(max(v,1e-9))
def bands(x):
    m=x.mean(1) if x.ndim>1 else x; f,p=sg.welch(m,SR,nperseg=min(8192,len(m))); r=[]
    for a,b in ((20,60),(60,120),(120,300),(300,1000),(1000,3000),(3000,8000),(8000,20000)): r.append(10*np.log10(p[(f>=a)&(f<b)].sum()+1e-20))
    r=np.array(r); return (r-10*np.log10((10**(r/10)).sum())).round(1)
