"""Head shots that cut through the rifle: the hard bright knock of a helmet (body_head: a head shot that doesn't kill), and the same knock with the skull going under it (body_crunch: one that does).
A rifle fills everything below 2 kHz for the first 40 ms, so the knock lives at 2.3-7 kHz and the crunch arrives as the rifle lets go. Our own sound, made of CC0 recordings (Kenney impacts, 100-CC0 wood/metal, the melon of crunchlab.py) and a few tuned rings. -> Import/Sounds"""
import sys,os,numpy as np,soundfile as sf
O=sys.argv[1] if len(sys.argv)>1 else '/tmp/dink/'; os.makedirs(O,exist_ok=True)
import crunchlab as c
from crunchlab import R,rd,bp,hp,lp,loud,unit,fall,put,thump,CR,WET
S='/home/claude/ue/BlockStrikeUE/Import/Sounds/'
def lim(y,peak=.98,look=.0012,rel=.03):
    "loud without a flat top: the gain dips ahead of each peak"
    n=int(look*R); a=np.abs(y); m=np.array([a[max(0,i):i+n].max() for i in range(0,len(y),8)]).repeat(8)[:len(y)]; g=np.minimum(1,peak/np.maximum(m,1e-9)); o=np.empty_like(g); s=1.; k=np.exp(-1/(rel*R))
    for i,v in enumerate(g): s=v if v<s else 1-(1-s)*k if 1-(1-s)*k<v else v; o[i]=s
    return np.clip(y*np.convolve(o,np.ones(n)/n,'same'),-.995,.995)
def ring(n,f0,seed):
    r=np.random.default_rng(seed); t=np.arange(n)/R; o=np.zeros(n)
    for m,a,d in((1,1.,.075),(1.483,.8,.055),(1.94,.65,.045),(2.61,.45,.03),(3.07,.25,.02)): o+=a*np.sin(2*np.pi*f0*m*r.uniform(.992,1.008)*t+r.uniform(0,6))*np.exp(-t/d)
    return o*np.minimum(1,t/.0004)
def knock(k,n):
    o=np.zeros(n); tune=[1.,.96,1.05,.92,1.08][k]
    put(o,unit(fall(bp(rd(f'impactMetal_light_00{[0,2,3,0,2][k]}.ogg',0,.2),1500,9000),.05,.01)),0,1.)
    put(o,unit(fall(hp(rd(['metal_hit_01.ogg','metal_hit_03.ogg','metal_hit_01.ogg','metal_hit_03.ogg','metal_hit_05.ogg'][k],0,.14),1200),.02)),0,.8)   # the hit itself, dry
    put(o,unit(ring(n,2380*tune,70+k)),.0005,.85)
    return o
def head(k):
    n=int(.34*R); o=knock(k,n); put(o,thump(210,90,.03),0,.28); y=np.tanh(2.2*o/np.abs(o).max()); return y
def kill(k):
    n=int(.5*R); r=np.random.default_rng(90+k); o=.92*knock(k,n)
    ham=rd('Hammer_Strike.wav',0,.30,[1.,.93,1.08,.97,1.04][k]); put(o,unit(fall(hp(ham,160),.06,.03)),.004,.8)
    for j,(t,a) in enumerate(((.012,.95),(.034,1.15),(.058,1.05),(.086,.75),(.122,.5))):
        f,sl=CR[(k+j*2)%len(CR)]; put(o,unit(fall(bp(rd(f,0,.12,sl*r.uniform(.9,1.1)),700,7500),.024,.008)),t+r.uniform(-.003,.004),a)
    f,a=WET[k]; put(o,fall(unit(fall(bp(rd(f,a,.35,1.15),400,5200),.07,.04)),.05,.12),.04,.5)
    put(o,thump(165,62,.05),.0,.4); put(o,thump(150,55,.075),.042,.6)   # and once more as the rifle lets go
    return np.tanh(2.6*o/np.abs(o).max())
def fin(y,db):
    y=y+.5*bp(y,2200,6500,1); q=int(.04*R); y[-q:]*=np.linspace(1,0,q)**2
    y=y/loud(y)*10**(db/20); return lim(y)
if __name__=='__main__':
    m=lambda x:x if x.ndim==1 else x.mean(1)
    ak=m(sf.read(S+'own_ak_0.wav')[0]); ak=ak[max(0,np.argmax(np.abs(ak)>.2*np.abs(ak).max())-40):]; tail=m(sf.read(S+'tail_alley_ak_0.wav')[0]); ak=ak[:R]; ak[:min(R,len(tail))]+=tail[:R]
    # what the ear can pick out: per third of an octave, how far a sound stands above the rifle
    B=[1000*2**(i/3) for i in range(-6,10)]
    def pick(y,v,duck,a,b):
        W=[]; 
        for f in B:
            s=(bp(y,f*.89,f*1.12)[int(a*R):int(b*R)]*v); g=(bp(ak,f*.89,f*1.12)[int(a*R):int(b*R)]*duck); W.append(10*np.log10((s**2).mean()/(g**2).mean()))
        return 'best %.0f dB at %.0f Hz, %d of 16 bands clear'%(max(W),B[int(np.argmax(W))],sum(w>3 for w in W))
    old=[('head as it was',m(sf.read(S+'body_head_0.wav')[0]),.9,1.),('crunch as it was',m(sf.read(S+'body_crunch_0.wav')[0]),1.,1.)]
    new=[]
    for k in range(5):
        for nm,fn,db in(('body_head',head,-8.),('body_crunch',kill,-5.)):
            y=fin(fn(k),db); sf.write(O+f'{nm}_{k}.wav',np.stack([y,y],1).astype('f4'),R,subtype='PCM_16'); new.append((f'{nm} {k}',y,1.,.6)); 
    for n,y,v,d in old+new:
        F=np.abs(np.fft.rfft(y))**2;q=np.fft.rfftfreq(len(y),1/R)
        print(f'{n:17s} loud {20*np.log10(loud(y)*v):5.1f} |',' | '.join(pick(y,v,d,a,b) for a,b in((0,.04),(.04,.12),(.12,.22))),'|',[round(float(F[(q>=a)&(q<b)].sum()/F.sum()),2) for a,b in((0,300),(300,2000),(2000,8000),(8000,24000))])
