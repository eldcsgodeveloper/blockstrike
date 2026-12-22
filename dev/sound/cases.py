# the sounds of opening a case: real latches, hinges and metal, with deep pulses that climb and a different ending for every rarity
import sys; sys.argv=sys.argv[:1]
from build import *
import json, subprocess
rng=np.random.default_rng(11); T=lambda d: np.arange(int(d*SR))/SR
def room(x,sec=2.2,wet=.35,dark=4200,seed=3):
    r=np.random.default_rng(seed); n=int(sec*SR); ir=np.stack([bp(r.normal(0,1,n),120,dark,1) for _ in range(2)],1)*np.exp(-T(sec)/(sec*.2))[:,None]; ir/=np.sqrt((ir**2).sum(0)); x=st(x); p=np.pad(x,((0,n),(0,0))); w=np.stack([sg.fftconvolve(p[:,c],ir[:,c])[:len(p)] for c in range(2)],1); return p+w*wet*np.abs(x).max()/max(1e-6,np.abs(w).max())*1.6
def ring(f,d,seed=0,part=((1,1,1),(2.76,.5,.6),(5.4,.28,.36),(8.93,.14,.2))):   # a struck bar of steel
    r=np.random.default_rng(seed); t=T(d*4); y=sum(a*np.sin(2*np.pi*f*k*(1+r.normal(0,.0015))*t+r.uniform(0,6))*np.exp(-t/(d*q)) for k,a,q in part); return st(y*np.minimum(1,t/.001))
def swell(notes,a,h,rel,seed=1,bright=1800):                # a wide low chord of bowed metal, not a synth lead
    d=a+h+rel; t=T(d); o=np.zeros((len(t),2)); r=np.random.default_rng(seed)
    for f in notes:
        for v in range(5):
            det=f*2**(r.normal(0,7)/1200); ph=2*np.pi*det*t+.9*np.sin(2*np.pi*r.uniform(.15,.5)*t+r.uniform(0,6)); y=sum(np.sin(ph*k)/k**1.35 for k in range(1,9)); p=r.uniform(.2,.8); o+=y[:,None]*[1-p,p]
    e=np.minimum(1,t/a)**1.6*np.where(t<a+h,1,np.exp(-(t-a-h)/(rel*.32))); return norm(lp(o,bright,2)*e[:,None])
def sub(f0,f1,d,g=2.0): t=T(d); f=f1+(f0-f1)*np.exp(-t/(d*.12)); ph=2*np.pi*np.cumsum(f)/SR; e=np.exp(-t/(d*.3)); y=.55*np.sin(ph)+.6*np.sin(2*ph+.4)*e**.3+.5*np.sin(3*ph+1)*e**.5+.38*np.sin(5*ph)*e+.25*np.sin(7*ph)*e**1.5; return st(np.tanh(y*e*g)*np.minimum(1,t/.002)*np.minimum(1,(d-t)/.05))   # overtones carry the weight on speakers that can't play the bottom
def riser(d,lo,hi,seed=2):
    t=T(d); r=np.random.default_rng(seed); n=r.normal(0,1,(len(t),2)); a=bp(n,lo,lo*3,1); b=bp(n,hi*.5,hi*1.5,1); w=(t/d)[:,None]**2; return norm((a*(1-w)+b*w)*(t/d)[:,None]**2.6)
def lay(*L):
    n=max(len(st(x))+int(at*SR) for x,_,at in L); o=np.zeros((n,2))
    for x,g,at in L: x=norm(st(x)); k=int(at*SR); o[k:k+len(x)]+=x*g
    return o
def first(n,dur,pre=.01): x=oc(n); m=np.abs(mono(x)); i=int(np.argmax(m>m.max()*.25)); return fade(st(x[max(0,i-int(pre*SR)):i+int(dur*SR)]),.001,.12)
C={}; LOWMAX=.95   # the bass is kept in step with what small speakers can play
def out(k,x,peak=.9,rel=.4): x=hp(st(x),34); l=lp(x,125,3); m=hp(x,125,3); g=min(1,LOWMAX*np.sqrt((m**2).sum()/max(1e-9,(l**2).sum()))); C[k]=fade(limit(sat(norm(eq(m+l*g,1400,3,.6)),1.7)*.98,.95),.001,rel)*peak
out('case.thud',room(lay((sub(120,46,.5),.9,0),(first('DOORMetl_HatchClose_OS_01',.7),.75,0),(first('FEETHmn_ShoeConcreteLand_OS_01',.35),.6,.0),(first('CLOTHMvmt_MovementWithGear_OS_02',.5),.25,.05)),1.0,.18),.85)
for i,n in enumerate(('DOORHdwr_FrontDoorLock_OS_01','DOORHdwr_OfficeDoorLock_OS_01')): out(f'case.latch{i+1}',room(lay((first(n,.35),.8,0),(first('UIClick_MetalOpen_OS_01',.3),.8,0),(ring(1650-i*210,.05,i),.2,.004),(sub(180,90,.12),.4,0)),.7,.14),.8,.2)
out('case.creak',room(lay((first('OBJLug_CaseOpen_OS_01',1.3),1,0),(first('DOORMetl_HatchOpen_OS_01',1.0),.5,0),(sub(70,44,.8),.5,.05)),1.2,.2),.62)
base=[38.9,43.65,49,55,65.4]
for i,f in enumerate(base):                                # one pulse for each step the light climbs: the same heartbeat, tighter and brighter each time
    out(f'case.step{i+1}',room(lay((sub(f*3.2,f,.9,2+i*.4),1,0),(sub(f*2.6,f,.55),.45,.17),(ring(f*8,.22+.05*i,i+4),.10+.05*i,0),(swell([f*2,f*3],.05,.1,.8,i+2,700+i*420),.22+.05*i,0),(riser(.62,300,1500+i*900,i),.10+.035*i,.12)),1.4,.24,3000+i*700),.62+.05*i)
out('case.tease',room(lay((riser(.5,900,5200,9),.7,0),(ring(311,.12,3),.3,.42)),.8,.2),.5)
out('case.dark',room(lay((sub(52,38,1.0),.9,0),(sub(48,38,.8),.7,.42)),1.4,.2),.7)
hatch=first('DOORMetl_HatchOpen_OS_01',.8); creepy=oc('DSGNImpt_ImpactCreepyReverb_OS_02')
out('case.blue',room(lay((hatch,.7,0),(sub(110,49,.6),.8,.02),(ring(392,.18,1),.14,.03)),1.4,.2),.7,.6)
out('case.purple',room(lay((hatch,.65,0),(sub(115,46,.8),.95,.02),(swell([98,146.8,196],.04,.25,1.6,3,1500),.42,.02),(ring(587,.3,2),.12,.04)),1.8,.28),.78,.8)
out('case.pink',room(lay((hatch,.55,0),(sub(120,43.6,1.1,2.6),1,.02),(swell([87.3,130.8,174.6,261.6],.05,.5,2.2,4,2300),.55,.02),(ring(523,.45,5),.14,.05),(ring(784,.4,6),.08,.2)),2.4,.34),.85,1)
out('case.red',room(lay((creepy[:int(3*SR)],.55,0),(sub(130,38.9,1.6,3.2),1.1,.0),(sub(90,38.9,1.2),.6,.5),(swell([77.8,116.5,155.6,233,311],.06,.9,2.8,5,2800),.7,.02),(hatch,.4,0),(ring(466,.6,7),.13,.06)),2.8,.36),.92,1.2)
out('case.gold',room(lay((creepy[:int(4*SR)],.5,0),(sub(140,36.7,2.2,3.6),1.15,0),(sub(95,36.7,1.4),.7,.55),(swell([73.4,110,146.8,220,293.7,370],.08,1.6,3.6,6,3600),.85,.02),(swell([146.8,220,293.7,440,587],1.1,1.2,2.8,7,4600),.42,.5),(ring(587,.9,8),.13,.08),(ring(880,.8,9),.08,.32),(ring(1174,.7,10),.05,.6),(hatch,.35,0)),3.2,.4,5200),.97,1.6)
IDX={}; L=[]; pos=0; GAP=int(.06*SR)
for k,x in C.items(): IDX[k]=[[round(pos/SR,5),round(len(x)/SR,5)]]; L+=[x,np.zeros((GAP,2))]; pos+=len(x)+GAP
sf.write('out_cases.wav',np.concatenate(L).astype(np.float32),SR,subtype='PCM_16'); subprocess.run(['ffmpeg','-y','-v','error','-i','out_cases.wav','-c:a','libvorbis','-q:a','4','cases.ogg'],check=True); json.dump(IDX,open('cases.json','w'),separators=(',',':'))
for k,x in C.items(): m=mono(x); w=int(.1*SR); e=np.sqrt(np.convolve(m**2,np.ones(w)/w,'valid').max()); F=np.abs(np.fft.rfft(m))**2; fr=np.fft.rfftfreq(len(m),1/SR); s=F.sum(); print(f'{k:14s} {len(x)/SR:4.1f}s loud {20*np.log10(e):6.1f} dB  low {F[fr<150].sum()/s:.2f} mid {F[(fr>=150)&(fr<2000)].sum()/s:.2f} high {F[fr>=2000].sum()/s:.2f}')
print(os.path.getsize('cases.ogg')//1024,'KB')
