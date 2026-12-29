"""Footsteps one can place, and a Desert Eagle with weight.
The recorded steps had nine tenths of their energy under 500 Hz, where an ear can't tell where a sound comes from. Here the boom is taken down, what is there between 1 and 6 kHz is brought up, and each step gets the heel, the toe and the grit of its own floor. -> Import/Sounds (and nothing else)."""
import json,subprocess,os,sys,numpy as np,soundfile as sf,scipy.signal as ss
R=48000; O=sys.argv[1] if len(sys.argv)>1 else '/tmp/foot/Import/Sounds/'; os.makedirs(O,exist_ok=True); rng=np.random.default_rng(11)
s=open('/home/claude/blockstrike/dev/pc/public/index.html').read(); i=s.index('SNDX = ')+7; D,_=json.JSONDecoder().raw_decode(s[i:])
def takes(k,mono=True):
    for b in D:
        if k in D[b]:
            for t,l in D[b][k]:
                r=subprocess.run(['ffmpeg','-v','error','-ss',str(t),'-t',str(l),'-i',f'/home/claude/blockstrike/snd/{b}.ogg','-ar',str(R),*(['-ac','1'] if mono else []),'-f','f32le','-'],check=True,capture_output=True).stdout
                x=np.frombuffer(r,'<f4').astype('f8'); yield x if mono else x.reshape(-1,2)
def bp(x,lo,hi,o=2): return ss.sosfilt(ss.butter(o,[lo,hi],'band',fs=R,output='sos'),x,axis=0)
def hp(x,f,o=2): return ss.sosfilt(ss.butter(o,f,'high',fs=R,output='sos'),x,axis=0)
def lp(x,f,o=2): return ss.sosfilt(ss.butter(o,f,'low',fs=R,output='sos'),x,axis=0)
def peak(x,f,db,q):
    A=10**(db/40); w=2*np.pi*f/R; a=np.sin(w)/(2*q); b=[1+a*A,-2*np.cos(w),1-a*A]; c=[1+a/A,-2*np.cos(w),1-a/A]; return ss.lfilter(b,c,x,axis=0)
def shelf(x,f,db):
    A=10**(db/40); w=2*np.pi*f/R; c=np.cos(w); a=np.sin(w)/2*np.sqrt(2); q=2*np.sqrt(A)*a
    b=[A*((A+1)-(A-1)*c+q),2*A*((A-1)-(A+1)*c),A*((A+1)-(A-1)*c-q)]; d=[(A+1)+(A-1)*c+q,-2*((A-1)+(A+1)*c),(A+1)+(A-1)*c-q]; return ss.lfilter(b,d,x,axis=0)
def loud(x,w=.05): m=x if x.ndim==1 else np.sqrt((x**2).mean(1)); n=min(len(m)-1,int(R*w)); return np.sqrt(np.convolve(m**2,np.ones(n)/n,'valid').max())
def burst(n,at,atk,dec,lo,hi):
    t=np.arange(n)/R-at; e=np.where(t<0,0,np.minimum(1,t/atk)*np.exp(-np.maximum(0,t-atk)/dec)); return bp(rng.standard_normal(n),lo,hi)*e
def ring(n,at,fs,dec):
    t=np.arange(n)/R-at; return sum(a*np.sin(2*np.pi*f*(1+.01*rng.standard_normal())*np.maximum(t,0)+rng.uniform(0,6))*np.exp(-np.maximum(t,0)/d) for f,a,d in ((f,.8**k,dec*.85**k) for k,f in enumerate(fs)))*(t>=0)
def grains(n,at,L,N,lo,hi):
    o=np.zeros(n)
    for _ in range(N): p=int((at+rng.beta(1.3,2.4)*L)*R); m=int(rng.uniform(.0008,.004)*R); g=rng.standard_normal(m)*np.hanning(m)*rng.uniform(.25,1); o[p:p+m]+=g[:max(0,min(m,n-p))]
    return bp(o,lo,hi)
# heel, toe, grit and ring of each floor: how strong against the step itself
F=dict(concrete=(.85,.45,.30,None),stone=(.9,.5,.28,None),tile=(1.0,.55,.10,([2300,3650,5200],.012,.35)),rubber=(.6,.35,.05,([700,1250],.02,.3)),wood=(.55,.35,.12,([420,870,1650,2500],.026,.9)),metal=(.7,.45,.12,([1150,1930,2870,4300],.06,.75)),
 carpet=(.35,.3,.35,None),sand=(.25,.25,1.1,None),gravel=(.45,.4,1.4,None),snow=(.2,.2,1.2,None))
def share(x): f=np.abs(np.fft.rfft(x))**2; q=np.fft.rfftfreq(len(x),1/R); return f[(q>1000)&(q<7000)].sum()/f.sum()
def step(x,k,land=False):
    n=max(len(x),int(.24*R)); x=np.pad(x,(0,n-len(x))); e=np.sqrt(np.convolve(x**2,np.ones(240)/240,'same')); at=max(0,np.argmax(e>.35*e.max())/R-.002)
    y=hp(x,95 if not land else 60); y=shelf(y,450,-9 if not land else -5); y=peak(y,1500,5,.8); y=peak(y,2800,9,.8); y=peak(y,5200,6,.9); y/=loud(y)
    h,t,g,r=F.get(k,F['concrete']); unit=lambda v:v/(loud(v)+1e-9); soft=k in('carpet','snow','sand')
    a=h*unit(burst(n,at,.0006 if not soft else .003,.010 if not soft else .02,1500,6500 if not soft else 4200))
    b=t*unit(burst(n,at+rng.uniform(.058,.078),.001,.009,1200,5200))
    c=g*unit(grains(n,at+.004,.13 if not soft else .16,160 if k in('gravel','sand','snow') else 60,1300,7500 if k!='snow' else 5000))
    z=y+.6*(a+b+c)
    if r: z=z+r[2]*unit(ring(n,at,r[0],r[1]))+.5*r[2]*unit(ring(n,at+.066,r[0],r[1]*.7))
    z=np.tanh(1.15*z/np.abs(z).max())/np.tanh(1.15); z*=10**((-15.5 if not land else -11.5)/20)/loud(z); m=np.abs(z).max(); z=z if m<.97 else np.tanh(z/m*1.6)/np.tanh(1.6)*.97
    k_=int(.012*R); z[-k_:]*=np.linspace(1,0,k_); return z
if __name__=='__main__':
    keys=[k for b in D for k in D[b] if k.startswith('foot.') and 'gear' not in k]
    for k in keys:
        sh=[]
        for q,x in enumerate(takes(k)):
            nm=k.replace('.','_'); land='land' in nm; kind=nm.split('_')[-1]; kind={'hard':'concrete','soft':'sand'}.get(kind,kind); a=share(x); z=step(x,kind,land); sh.append((a,share(z),20*np.log10(loud(z)))); sf.write(O+f'{nm}_{q}.wav',z.astype('f4'),R,subtype='PCM_16')
        print(k,' '.join(f'{a*100:.0f}>{b*100:.0f}%({l:.0f})' for a,b,l in sh))
    # the Desert Eagle: .50, a heavy slug and a short barrel. Lower and longer underneath, less of the crack in the middle
    def boom(n,at,f0,f1,dec): t=np.maximum(0,np.arange(n)/R-at); f=f1+(f0-f1)*np.exp(-t/(dec*.4)); return np.sin(2*np.pi*np.cumsum(f)/R)*np.exp(-t/dec)*np.minimum(1,t/.0012)
    def onset(m): return np.argmax(np.abs(m)>.3*np.abs(m).max())/R
    for k,low,mid in(('own.deagle',.52,-4),('near.deagle',.46,-4.5),('far.deagle',.38,-4)):
        for q,x in enumerate(takes(k,not k.startswith('own'))):
            m=x if x.ndim==1 else x.mean(1); n=len(m); at=onset(m); L0=loud(x,.1)
            # the recording a little slower: a bigger gun
            y=ss.resample_poly(x,112,100,axis=0)[:n]; y=np.pad(y,[(0,n-len(y))]+([(0,0)] if y.ndim>1 else []))
            y=peak(y,850,mid,.9); y=peak(y,2600,-2.5,.8); y=shelf(y,190,2)
            b=boom(n,at,118,41,.17)+.55*boom(n,at,230,78,.06)+.22*lp(bp(rng.standard_normal(n),60,900),500)*np.exp(-np.maximum(0,np.arange(n)/R-at)/.09)*(np.arange(n)/R>=at)*3
            b=b/loud(b,.1)*loud(y,.1)*low; z=y+(b[:,None] if y.ndim>1 else b); z=np.tanh(1.5*z/np.abs(z).max())/np.tanh(1.5); z*=L0*1.06/loud(z,.1); p=np.abs(z).max(); z=z if p<.99 else np.tanh(z/p*1.4)/np.tanh(1.4)*.99
            f=np.abs(np.fft.rfft(z if z.ndim==1 else z.mean(1)))**2; h=np.fft.rfftfreq(n,1/R); g=np.abs(np.fft.rfft(m))**2; cen=lambda w:np.exp((np.log(h[1:])*w[1:]).sum()/w[1:].sum())
            w=int(.01*R); z[-w:]=(z[-w:].T*np.linspace(1,0,w)).T; sf.write(O+f"{k.replace('.','_')}_{q}.wav",z.astype('f4'),R,subtype='PCM_16'); print(k,q,'middle %.0f > %.0f Hz, under 200 Hz %.0f > %.0f%%, loud %.1f > %.1f'%(cen(g),cen(f),100*g[h<200].sum()/g.sum(),100*f[h<200].sum()/f.sum(),20*np.log10(L0),20*np.log10(loud(z,.1))))
