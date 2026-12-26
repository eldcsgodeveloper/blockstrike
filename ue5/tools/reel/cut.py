"""Cuts the opening: reads edit.json, the shots filmed in the game and the title; writes both films. python3 cut.py [check]"""
import cv2,numpy as np,json,subprocess,sys
import title
D='/mnt/user-data/uploads/Games/BlockStrikeUE/Saved/Shots/'; OUT='/home/claude/ue/BlockStrikeUE/Content/Movies/'
FPS=60; W,H=1920,1080; BAR=106
J=json.load(open('edit.json')); R=np.random.RandomState(3)
G=[cv2.GaussianBlur(R.randn(H,W).astype('f4'),(0,0),.7)*5.0 for _ in range(6)]; G=[np.clip(g+128,0,255).astype('u1') for g in G]
y,x=np.mgrid[0:H,0:W].astype('f4'); V=1-.34*np.clip(np.hypot((x-W/2)/(W*.62),(y-H/2)/(H*.72))-.35,0,1)**1.6; V=cv2.merge([(V*255).astype('u1')]*3)
# one look: deep but readable shade, warm light, cool dark, nothing clipped
i=np.arange(256)/255.; c=i*.97+.20*(i-.45)*i*(1-i)*4*.9; c=np.clip(c,0,1)
lb=np.clip(c*.93+.030*(1-c)**3,0,1); lg=np.clip(c*.985+.008*(1-c)**3,0,1); lr=np.clip(c*1.012-.004*(1-c)**3,0,1)
LUT=(np.stack([lb,lg,lr],1)*255).astype('u1').reshape(1,256,3)
def grade(f,k,hit=0.):
    f=cv2.LUT(f,LUT); g=cv2.cvtColor(cv2.cvtColor(f,cv2.COLOR_BGR2GRAY),cv2.COLOR_GRAY2BGR); f=cv2.addWeighted(f,.80,g,.20,0)
    f=cv2.multiply(f,V,scale=1/255.)
    s=cv2.resize(f,(W//4,H//4),interpolation=cv2.INTER_AREA); s=cv2.subtract(s,(196,196,196,0)); s=cv2.GaussianBlur(s,(0,0),16); f=cv2.add(f,cv2.convertScaleAbs(cv2.resize(s,(W,H)),alpha=.7))
    if hit>0: f=cv2.convertScaleAbs(f,alpha=1+hit*.45,beta=hit*12)
    n=np.roll(G[k%6],(k*397%H,k*733%W),(0,1)); f=cv2.addWeighted(f,1,cv2.cvtColor(n,cv2.COLOR_GRAY2BGR),1,-128)
    return f
def shot(n):
    c=cv2.VideoCapture(D+f'reel_{n}.mjpg'); F=[]
    while True:
        o,f=c.read()
        if not o: return F
        F.append(f)
def push(f,z,dx=0.,dy=0.):
    M=np.float32([[z,0,W/2*(1-z)+dx],[0,z,H/2*(1-z)+dy]]); return cv2.warpAffine(f,M,(W,H),flags=cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
def writer(p): return subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','bgr24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-vf','scale=out_color_matrix=bt709:out_range=tv,format=yuv420p','-c:v','libx264','-profile:v','high','-preset','slow','-crf','21','-maxrate','24M','-bufsize','30M','-g','30','-bf','2','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-color_range','tv','-movflags','+faststart',p],stdin=subprocess.PIPE)
def fbm(seed):
    q=np.random.RandomState(seed); a=np.zeros((H//2,W//2),'f4')
    for o in range(5): h=2<<o; a+=cv2.resize(q.rand(h+3,int(h*1.78)+3).astype('f4'),(W//2,H//2),interpolation=cv2.INTER_CUBIC)*.42**o
    a=cv2.resize(a,(W,H),interpolation=cv2.INTER_LINEAR); r=np.argsort(np.argsort(a[::8,::8].ravel()))/a[::8,::8].size; return np.interp(a,np.sort(a[::8,::8].ravel()),np.sort(r)).astype('f4')
def ink(a,b,p,N,warm):
    """b comes through a like ink through paper; the edge glows a little"""
    w=1.1; m=np.clip((p*(1+w)-N)/w,0,1); m=m*m*(3-2*m); f=a.astype('f4')*(1-m)[...,None]+b.astype('f4')*m[...,None]
    e=(4*m*(1-m))**2*np.sin(np.pi*p)*warm; return np.clip(f+e[...,None]*np.array([4,15,34],'f4'),0,255).astype('u1')
def film():
    from paint import paint
    P=J['shots']; Z=[]
    def pic(s,i):
        F=s['F']; q=s['from']+i*s['rate']; f=F[int(np.clip(q,0,len(F)-1))]; c=f'/tmp/pt/{s["shot"]}_{int(np.clip(q,0,len(F)-1))}.jpg'; g=cv2.imread(c)
        if g is None: g=paint(f,5,8.,2); cv2.imwrite(c,g,[1,97])
        f=cv2.addWeighted(g,.88,f,.12,0)
        if s.get('gamma'): f=cv2.LUT(f,(255*(np.arange(256)/255.)**s['gamma']).astype('u1'))
        n=s['len']*FPS; return push(f,1.012+.030*(i/n),0,s.get('down',0))
    k=0
    for z,s in enumerate(P):
        s.setdefault('F',shot(s['shot'])); n=int(round(s['len']*FPS)); nx=P[z+1] if z+1<len(P) else None; h=int(round(nx['mix']*FPS/2)) if nx else 0; h0=int(round(s['mix']*FPS/2))
        if nx: nx['F']=shot(nx['shot']); N=fbm(z+5)
        for i in range(h0,n+h):
            f=pic(s,i)
            if nx and h and i>=n-h: f=ink(f,pic(nx,i-n),(i-n+h+.5)/(2*h),N,1. if nx['shot'] in('walk','eye','fall') else .5)
            if s.get('fade') and i<s['fade']: f=cv2.convertScaleAbs(f,alpha=(i/s['fade'])**1.6)
            hit=max([np.exp(-(i-j)/2.2) for j in s.get('flash',[]) if i>=j]+[0.])*.35
            f=grade(f,k,hit); f[:BAR]=0; f[H-BAR:]=0; k+=1; yield f
        s['F']=None
    for i in range(int(round((J['title']-J['quiet'])*FPS))): yield np.zeros((H,W,3),'u1')
def ends(first=0):
    n=int(round(((J['end']-J['title']) if not first else J['shortLen'])*FPS))
    for i in range(n):
        f=title.frame(min(149,i)); yield np.clip(f*255+(G[i%6 if i<120 else 0].astype('f4')[...,None]-128)*.11,0,255).astype('u1')
if __name__=='__main__':
    if 'check' in sys.argv:
        A=[cv2.resize(f,(480,270),interpolation=cv2.INTER_AREA) for f in film()]; print(len(A)); S=[A[int(q)] for q in np.linspace(1,len(A)-2,40)]
        cv2.imwrite('/tmp/s.jpg',np.vstack([np.hstack(S[r*4:r*4+4]) for r in range(10)]),[1,86]); sys.exit()
    w=writer(OUT+'intro.mp4')
    for f in film(): w.stdin.write(f.tobytes())
    T=[t.tobytes() for t in ends()]
    for t in T: w.stdin.write(t)
    w.stdin.close(); w.wait()
    w=writer(OUT+'intro_short.mp4')
    for t in ends(1): w.stdin.write(t.tobytes())
    w.stdin.close(); w.wait()
