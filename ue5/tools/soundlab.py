"""Echo of a shot in a room, an alley and out in the open, and the weight under a hit and a kill. Made from the game's own recordings: the echo is the shot itself sent through a made-up place. -> Import/Sounds"""
import numpy as np,soundfile as sf,scipy.signal as ss,os
S='/home/claude/ue/BlockStrikeUE/Import/Sounds/'; R=48000; rng=np.random.default_rng(7)
def bp(x,lo,hi,o=2): return ss.sosfilt(ss.butter(o,[lo,hi],'band',fs=R,output='sos'),x,axis=0)
def lp(x,f,o=2): return ss.sosfilt(ss.butter(o,f,'low',fs=R,output='sos'),x,axis=0)
def hp(x,f,o=2): return ss.sosfilt(ss.butter(o,f,'high',fs=R,output='sos'),x,axis=0)
def loud(x): m=x if x.ndim==1 else np.sqrt((x**2).mean(1)); n=R//10; return np.sqrt(np.convolve(m**2,np.ones(n)/n,'valid').max())
def diffuse(rt,L,f0,f1,pre): # both ears hear different walls; high tones die first
    n=int(L*R); t=np.arange(n)/R; o=np.zeros((n,2))
    for lo,hi,k in ((90,400,1.15),(400,1500,1.),(1500,4500,.72),(4500,9000,.45)):
        if lo>f1: continue
        o+=bp(rng.standard_normal((n,2)),lo,min(hi,f1*1.2 if f1*1.2>lo+50 else hi))*np.exp(-6.9*t/(rt*k))[:,None]
    o[:int(pre*R)]*=np.linspace(0,1,max(1,int(pre*R)))[:,None]**2; return o/np.sqrt((o**2).sum())
def taps(L,ts): # single walls: time ms, strength, side -1..1, how dull
    o=np.zeros((int(L*R),2))
    for ms,g,pan,f in ts:
        i=int(ms*R/1000); q=np.zeros(1200); q[8]=1; q=lp(q,f,1); 
        for c,s in ((0,-1),(1,1)): d=i+int(max(0,s*-pan)*24); o[d:d+1200,c]+=g*(1-.45*max(0,-s*pan))*q
    return o
ROOM=lambda:taps(.9,[(4+i*2.3+rng.random()*1.6,.34*.86**i,rng.uniform(-1,1),6500-260*i) for i in range(14)])+.95*diffuse(.55,.9,90,6500,.012)
ALLEY=lambda:taps(1.5,[(m+rng.random()*3,g,p,f) for m,g,p,f in((19,.55,-.9,5200),(31,.5,.9,4800),(52,.40,-.8,4200),(71,.34,.8,3700),(98,.27,-.7,3200),(131,.21,.6,2700),(178,.15,-.5,2300),(246,.10,.4,1900))])+.62*diffuse(1.05,1.5,90,3800,.03)
OPEN=lambda:taps(2.6,[(m+rng.random()*9,g,p,f) for m,g,p,f in((164,.30,-.7,2300),(228,.24,.8,2000),(391,.17,-.3,1500),(560,.12,.6,1200),(840,.08,-.6,900),(1230,.045,.3,700))])+.42*diffuse(1.9,2.6,90,1500,.16)
def save(n,x,rms=None,peak=.95):
    if rms: x=x*rms/loud(x)
    m=np.abs(x).max(); x=x/m*peak if m>peak else x
    k=int(.006*R); x[-k:]=(x[-k:].T*np.linspace(1,0,k)).T; sf.write(S+n+'.wav',x.astype('f4'),R,subtype='PCM_16'); return loud(x)
T={}
own=loud(sf.read(S+'own_ak_0.wav')[0])
for g,ln in(('ak',.32),('m4',.25),('awp',.42),('deagle',.32)):
    a,_=sf.read(S+f'own_{g}_0.wav'); a=a.mean(1); i=np.argmax(np.abs(a)>.2*np.abs(a).max()); a=a[max(0,i-60):i+int(ln*R)].copy(); a[-2400:]*=np.linspace(1,0,2400); a=hp(a,70)
    for nm,ir,k in(('room',ROOM(),.52),('alley',ALLEY(),.44),('open',OPEN(),.30)):
        w=np.stack([ss.fftconvolve(a,ir[:,c]) for c in(0,1)],1); e=np.sqrt(np.convolve((w**2).mean(1),np.ones(960)/960,'same')); w=w[:np.nonzero(e>e.max()*.004)[0][-1]]; T[nm,g]=(save(f'tail_{nm}_{g}_0',w,own*k*(.55 if g=='m4' else 1.15 if g=='awp' else 1)),len(w)/R)
def thump(f0,f1,d,L): t=np.arange(int(L*R))/R; f=f1+(f0-f1)*np.exp(-t/(d*.45)); return np.sin(2*np.pi*np.cumsum(f)/R)*np.exp(-t/d)*np.minimum(1,t/.0015)
for i in range(3):
    L=.24; t=np.arange(int(L*R))/R; n=rng.standard_normal(len(t)); x=1.0*thump(128-9*i,54+3*i,.045,L)+.55*bp(n,260,1100)*np.exp(-t/.016)+.16*bp(n,2200,5200)*np.exp(-t/.006); save(f'body_thud_{i}',np.tanh(1.6*x),own*.42)
for i in range(2):
    L=.62; t=np.arange(int(L*R))/R; n=rng.standard_normal(len(t)); x=1.0*thump(92-8*i,33+2*i,.17,L)+.42*thump(180,70,.05,L)+.30*lp(bp(n,120,700),600)*np.exp(-t/.06)+.10*bp(n,1500,4000)*np.exp(-t/.008); save(f'body_drop_{i}',np.tanh(1.8*x),own*.55)
if __name__=='__main__':
    db=lambda v:round(20*np.log10(v/own),1)
    for k,v in T.items(): print(k,'%.1f dB under your own AK'%-db(v[0]),'%.2f s'%v[1])
    for n in('body_hit_0','body_kill_0','body_head_0','body_thud_0','body_drop_0','foot_concrete_0'): print(n,db(loud(sf.read(S+n+'.wav')[0])))
