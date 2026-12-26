"""The opening's sound, all made here or taken from the game's own library. cuts and gunshots come from edit.json so picture and sound can't drift."""
import numpy as np, json, sys, wave, os
from scipy import signal
SR=48000; LIB='/home/claude/ue/BlockStrikeUE/Import/Sounds/'
R=np.random.RandomState(9)
def load(n):
    w=wave.open(LIB+n+'.wav'); a=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f8')/32768; c=w.getnchannels(); a=a.reshape(-1,c).mean(1)
    if w.getframerate()!=SR: a=signal.resample_poly(a,SR,w.getframerate())
    return a
def t(n): return np.arange(int(n*SR))/SR
def bp(x,a,b,o=2): return signal.sosfilt(signal.butter(o,[a,b],'band',fs=SR,output='sos'),x)
def lp(x,f,o=2): return signal.sosfilt(signal.butter(o,f,'low',fs=SR,output='sos'),x)
def hp(x,f,o=2): return signal.sosfilt(signal.butter(o,f,'high',fs=SR,output='sos'),x)
def noise(n): return R.randn(int(n*SR))
def drum(big=1.):
    q=t(1.3*big); f=44+70*np.exp(-q*26); s=np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-q*(5.2/big)); s+=.5*bp(noise(1.3*big),60,420)*np.exp(-q*17); s+=.22*bp(noise(1.3*big),1500,5200)*np.exp(-q*60); return np.tanh(s*1.9)
def boom(n=3.2):
    q=t(n); f=29+58*np.exp(-q*9); s=np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-q*1.5); s+=.8*lp(noise(n),190)*np.exp(-q*3.)*2.2; s+=.35*bp(noise(n),300,2600)*np.exp(-q*11); return np.tanh(s*1.7)
def tick(f=5200): q=t(.09); return bp(noise(.09),f*.7,f*1.4)*np.exp(-q*85)
def brass(note,n,open_=1.):
    q=t(n); s=0
    for d in(-.11,-.04,.05,.12): s=s+signal.sawtooth(2*np.pi*note*2**(d/12)*q+R.rand()*6)
    s+=1.4*signal.sawtooth(2*np.pi*note*.5*q); e=np.minimum(1,q/.045)*np.exp(-q*1.35/n*2.2)
    # opens with the attack and closes again
    out=np.zeros_like(s); L=int(.02*SR); zi=None
    for i in range(0,len(s),L):
        c=180+2100*open_*np.exp(-i/SR*2.6)*min(1,i/SR/.05+.25); so=signal.butter(2,c,'low',fs=SR,output='sos'); zi=signal.sosfilt_zi(so)*0 if zi is None else zi; out[i:i+L],zi=signal.sosfilt(so,s[i:i+L],zi=zi)
    return np.tanh(out*.55*e*1.6)
def pad(notes,n):
    q=t(n); s=0
    for f in notes:
        for d in(-.07,.06): s=s+signal.sawtooth(2*np.pi*f*2**(d/12)*q+R.rand()*6)
    return lp(s,520)/len(notes)*.5
def riser(n):
    q=t(n); x=q/n; s=noise(n); out=np.zeros_like(s); L=960; zi=None
    for i in range(0,len(s),L):
        k=i/len(s); so=signal.butter(2,[300+2200*k*k,900+7000*k*k],'band',fs=SR,output='sos'); zi=signal.sosfilt_zi(so)*0 if zi is None else zi; out[i:i+L],zi=signal.sosfilt(so,s[i:i+L],zi=zi)
    return out*x**2.4+.35*np.sin(2*np.pi*np.cumsum(110*2**(2.2*x*x))/SR)*x**3
def shing(n=1.9):
    q=t(n); s=0
    for f,a,d in((2130,1,3.2),(3370,.8,4),(4610,.6,5),(5980,.5,6.5),(7740,.35,8),(9320,.2,10)): s=s+a*np.sin(2*np.pi*f*q*(1+.0025*np.exp(-q*8))+R.rand()*6)*np.exp(-q*d)
    s=s*.16+bp(noise(n),2500,11000)*np.exp(-((q-.05)/.045)**2)*.9; return s
def beep(f=1870,n=.085): q=t(n); return (np.sin(2*np.pi*f*q)+.3*np.sin(4*np.pi*f*q))*np.minimum(1,q/.003)*np.minimum(1,(n-q)/.012)
def hall(n,lo=250,hi=5200): q=t(n); return [hp(lp(noise(n),hi),lo)*np.exp(-q*6.9/n)*np.minimum(1,q/.012) for _ in(0,1)]
class Mix:
    def __init__(s,n): s.d=np.zeros((int(n*SR),2)); s.w=np.zeros((int(n*SR),2))
    def add(s,x,at,g=1.,pan=0.,wet=0.):
        i=int(at*SR); 
        if i<0: x=x[-i:]; i=0
        x=x[:len(s.d)-i]; th=(pan+1)*np.pi/4; st=np.stack([x*np.cos(th),x*np.sin(th)],1)*1.414*g; s.d[i:i+len(x)]+=st; s.w[i:i+len(x)]+=st*wet
def finish(m,name,rev=2.8,gain=.68):
    ir=hall(rev); wet=np.stack([signal.fftconvolve(m.w[:,c],ir[c])[:len(m.d)] for c in(0,1)],1); wet/=np.sqrt((ir[0]**2).sum()); x=m.d+wet
    x=np.stack([hp(x[:,c],26) for c in(0,1)],1)
    # one hand on the fader: loud things stay under the ceiling without crushing
    e=np.maximum(np.abs(x).max(1),1e-6); k=int(.004*SR); e=signal.fftconvolve(np.maximum.reduceat(e,np.arange(0,len(e),k)).repeat(k)[:len(e)],np.hanning(int(.03*SR))/np.hanning(int(.03*SR)).sum(),'same')
    g=np.minimum(1,.86/np.maximum(e,1e-6)); x=np.tanh(x*g[:,None]*1.05)*gain
    n=int(.35*SR); x[-n:]*=np.linspace(1,0,n)[:,None]
    w=wave.open(name,'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes()); w.close()
    q=x.mean(1); L=int(.1*SR); r=np.sqrt(np.add.reduceat(q**2,np.arange(0,len(q),L))/L); print(name,'%.2f s'%(len(x)/SR),'peak %.2f'%np.abs(x).max(),'loudness by half second (dB):',[int(round(20*np.log10(max(1e-4,np.sqrt((r[i:i+5]**2).mean()))))) for i in range(0,len(r),5)])
def name_hit(m,at):
    """at: when the tracer enters"""
    m.add(shing(),at-.02,.55,-.25,.5); m.add(shing(1.4)*.8,at+.05,.3,.4,.5)
    c=load('near_awp_0'); m.add(c,at,.55,0,.35); m.add(boom(3.6),at+.09,1.05,0,.18); m.add(drum(1.5),at+.09,.8,0,.2)
    m.add(brass(36.7,3.4,1.1),at+.09,.62,0,.3); m.add(brass(55,3.0,.8),at+.09,.26,-.3,.4); m.add(brass(73.4,3.,.7),at+.09,.22,.35,.4)
    q=pad([73.4,110,146.8,220],4.2); e=np.minimum(1,t(4.2)/.6)*np.exp(-np.maximum(0,t(4.2)-1.2)*1.1); m.add(q*e,at+.2,.30,0,.8)
    for i in range(9): m.add(load('imp_rock_%d'%(i%5))*(.8**i),at+.12+.05*i+R.rand()*.03,.20,R.uniform(-.8,.8),.3)
if __name__=='__main__':
    J=json.load(open('edit.json')); cuts=J['cuts']; title=J['title']; end=J['end']; B=J['beat']
    m=Mix(end+2.6)
    # the bed: one low chord that leans in and turns when he falls; a heart under it instead of a beat
    stop=J['quiet']; q=t(stop); f=cuts['fall']
    A=pad([36.7,55.,87.3,110.],stop)*np.minimum(1,q/2.2)*np.clip((f+.4-q)/.8,0,1); Z=pad([34.6,51.9,82.4,103.8],stop)*np.clip((q-f+.4)/.8,0,1)
    m.add((A+Z)*(.40+.60*q/stop),0,.85,0,.75)
    air=bp(noise(stop),300,1500)*(.5+.5*np.sin(2*np.pi*q/3.7))*.05; m.add(air,0,.9,0,.6)
    for i in range(int(stop/(2*B))):
        x=i*2*B; g=.34+.34*x/stop
        if x<cuts['last']: m.add(drum(1.25),x,g,0,.35); m.add(drum(1.)*.6,x+.21,g*.7,0,.3)
    m.add(riser(stop-cuts['last']),cuts['last'],.42,0,.5); m.add(brass(36.7,2.6,.45),cuts['walk'],.34,0,.7); m.add(brass(34.6,3.0,.5),cuts['fall'],.42,0,.8); m.add(boom(3.),cuts['fall']+.2,.42,0,.6)
    # each picture arrives on a breath of wind, not on a hit
    for k,x in cuts.items():
        if k in('pulse','fire','brass'): continue
        w=bp(noise(1.),250,2600)*np.sin(np.linspace(0,np.pi,SR))**3; m.add(w,x-.55,.30,-.3 if k in('hands','eye') else .3,.5)
    for e in J['events']:
        k=e['kind']; g=e.get('gain',1.); p=e.get('pan',0.)
        if k=='beep': m.add(beep(),e['at'],.17*g,p,.75)
        elif k=='breath':
            z=t(1.5); m.add(bp(noise(1.5),500,2400)*(np.exp(-((z-.38)/.22)**2)+.7*np.exp(-((z-1.05)/.26)**2)),e['at'],.20*g,-.15,.25)
        elif k=='steps':
            for i in range(e['n']): m.add(load('foot_concrete_%d'%(i%5)),e['at']+i*e['every']+R.uniform(-.015,.015),.55*g,R.uniform(-.6,.6),.15)
        else: x=load(e['take']); m.add(x[:int(e.get('cut',9)*SR)],e['at'],.62*g,p,.22)
    # everything stops; a breath; then the shot
    i0=int(stop*SR); f=int(.02*SR); m.d[i0-f:i0]*=np.linspace(1,0,f)[:,None]; m.w[i0:]=0; m.d[i0:]=0; m.w[i0-f:i0]*=np.linspace(1,0,f)[:,None]
    m.add(load('hand_dry_0'),stop+.0,.5,0,.5)
    name_hit(m,title)
    finish(m,'/home/claude/ue/BlockStrikeUE/Import/Sounds/ui_opening_0.wav')
    s=Mix(4.6); name_hit(s,J['short']); finish(s,'/home/claude/ue/BlockStrikeUE/Import/Sounds/ui_opening_short_0.wav')
    c=Mix(1.5); c.add(shing(.9),0,.5,-.2,.3); c.add(drum(.9),.05,.6,0,.2); c.add(bp(noise(.4),300,2500)*np.sin(np.linspace(0,np.pi,int(.4*SR)))**2,.02,.35,0,.2); finish(c,'/home/claude/ue/BlockStrikeUE/Import/Sounds/ui_cut_0.wav',1.2,.8)
