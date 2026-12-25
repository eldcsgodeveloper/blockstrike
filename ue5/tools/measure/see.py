"""How well a man stands out: reads see_<map>.png (columns: places; rows: CT, T, nobody). Prints the difference in lightness and in colour between him and what is right around him."""
import sys,glob,os,numpy as np,cv2
def lab(a): return cv2.cvtColor(a.astype('f4')/255,cv2.COLOR_BGR2LAB)
def run(f):
    a=cv2.imread(f); W,H=150,230; out=[[],[]]
    for c in range(a.shape[1]//W):
        r=[a[H*k:H*(k+1),W*c:W*(c+1)] for k in range(3)]; E=lab(r[2])
        for s in(0,1):
            L=lab(r[s]); d=np.sqrt(((L-E)**2).sum(2)); d[:,:0]=0; m=cv2.morphologyEx((d>7).astype('u1'),cv2.MORPH_OPEN,np.ones((3,3),'u1')); n,lb,st,_=cv2.connectedComponentsWithStats(m)
            if n<2: out[s].append(np.nan); continue
            k=1+int(np.argmax([st[i,4]-abs(st[i,0]+st[i,2]/2-W/2)*4 for i in range(1,n)])); 
            m=(lb==k).astype('u1'); m=cv2.morphologyEx(m,cv2.MORPH_CLOSE,np.ones((7,7),'u1'))
            if m.sum()<120: out[s].append(np.nan); continue
            ring=(cv2.dilate(m,np.ones((13,13),'u1'))-cv2.dilate(m,np.ones((3,3),'u1')))>0; man=m>0
            # share of his outline that is clearly different from the wall next to it, and the plain difference
            q=np.median(L[man],0)-np.median(L[ring],0); b=cv2.GaussianBlur(L,(0,0),2); inn=(m-cv2.erode(m,np.ones((5,5),'u1')))>0
            ys,xs=np.where(inn); far=cv2.blur((ring[...,None]*L).astype('f4'),(17,17))/np.maximum(cv2.blur(ring.astype('f4'),(17,17)),1e-3)[...,None]; e=np.sqrt(((b[ys,xs]-far[ys,xs])**2).sum(1)); out[s].append(float((e>12).mean()))
    return out
if __name__=='__main__':
    T=[[],[]]
    for f in sorted(glob.glob(sys.argv[1]+'/see_*.png')):
        o=run(f); [T[s].extend(o[s]) for s in(0,1)]; print(f"{os.path.basename(f)[4:-4]:14s}",*[f"{n}: outline {np.nanmean(o[s])*100:3.0f}%  poor {sum(1 for v in o[s] if v<.55)}/{sum(1 for v in o[s] if v==v)}  missed {sum(1 for v in o[s] if v!=v)}  " for s,n in((0,'CT'),(1,'T'))])
    print('all',[round(float(np.nanmean(t))*100) for t in T])
