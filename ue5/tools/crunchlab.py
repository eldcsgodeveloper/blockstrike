"""The crunch of a headshot that kills: a hammer through a melon, cracking wood and stone slowed down until it is bone, something wet after it and a short blow underneath. All recordings CC0 from github.com/Robj1925/free-sfx-library (Melon pack by Ben Burnes, 100-CC0 wood/metal, Kenney impacts, BFH1 rock and wood), put flat in /tmp/sfxlib/w with _ for spaces. -> Import/Sounds/body_crunch_*.wav"""
import subprocess,sys,os,numpy as np,soundfile as sf,scipy.signal as ss
R=48000; W='/tmp/sfxlib/w/'; O=sys.argv[1] if len(sys.argv)>1 else '/tmp/crunch/Import/Sounds/'; os.makedirs(O,exist_ok=True); S='/home/claude/ue/BlockStrikeUE/Import/Sounds/'
def rd(f,a=0,L=None,slow=1.):
    r=subprocess.run(['ffmpeg','-v','error','-i',W+f,'-ac','1','-ar',str(R),'-f','f32le','-'],capture_output=True,check=True).stdout; x=np.frombuffer(r,'<f4').astype('f8')
    i=max(0,np.argmax(np.abs(x)>.12*np.abs(x).max())-40) if a==0 else int(a*R); x=x[i:]
    if L: x=x[:int(L*R)]
    if slow!=1: x=ss.resample_poly(x,int(100*slow),100)
    return x/np.abs(x).max()
bp=lambda x,a,b,o=2: ss.sosfilt(ss.butter(o,[a,b],'band',fs=R,output='sos'),x)
hp=lambda x,f,o=2: ss.sosfilt(ss.butter(o,f,'high',fs=R,output='sos'),x)
lp=lambda x,f,o=2: ss.sosfilt(ss.butter(o,f,'low',fs=R,output='sos'),x)
def loud(x,w=.05): n=int(R*w); return np.sqrt(np.convolve(x**2,np.ones(n)/n,'valid').max())
def unit(x): return x/(np.sqrt((x**2)[:int(.12*R)].mean())+1e-9)*.2
def fall(x,d,hold=.0): t=np.arange(len(x))/R; return x*np.exp(-np.maximum(0,t-hold)/d)
def put(o,x,at,g): i=int(at*R); m=min(len(x),len(o)-i); o[i:i+m]+=g*x[:m]
def thump(f0,f1,d,L=.3): t=np.arange(int(L*R))/R; f=f1+(f0-f1)*np.exp(-t/(d*.4)); return np.sin(2*np.pi*np.cumsum(f)/R)*np.exp(-t/d)*np.minimum(1,t/.0012)
CR=[('wood_cracking_04.ogg',1.5),('bfh1_rock_breaking_01.ogg',1.35),('bfh1_wood_breaking_04.ogg',1.55),('wood_cracking_02.ogg',1.6),('bfh1_wood_breaking_03.ogg',1.5),('bfh1_rock_breaking_03.ogg',1.6)]
WET=[('Rip_and_Tear_1.wav',.05),('Rip_and_Tear_2.wav',.80),('creature_slime_02.ogg',0),('Rip_and_Tear_1.wav',.35),('creature_slime_01.ogg',0)]
def take(k):
    rng=np.random.default_rng(40+k); n=int(.46*R); o=np.zeros(n)
    ham=rd('Hammer_Strike.wav',0,.30,[1.,.93,1.08,.97,1.04][k])
    put(o,unit(fall(hp(ham,140),.07,.03)),0,1.05)
    put(o,unit(fall(rd(f'impactPlank_medium_00{k}.ogg',0,.16),.022)),.0,.55)         # the skull itself
    # it doesn't break once: a hard crack, then smaller ones falling over each other
    at=[.004,.026,.050,.078,.112][:5]; g=[1.25,1.1,.95,.62,.42]
    for j,(t,a) in enumerate(zip(at,g)):
        f,sl=CR[(k+j*2)%len(CR)]; c=rd(f,0,.12,sl*rng.uniform(.92,1.1)); put(o,unit(fall(bp(c,480,6200),.020 if j<3 else .03,.006)),t+rng.uniform(-.003,.004),a)
    f,a=WET[k]; put(o,fall(unit(fall(bp(rd(f,a,.35,1.15),350,5200),.075,.04)),.05,.12),.03,.62)
    put(o,thump(150,58,.055),.0,.34)
    e=o/np.abs(o).max(); y=np.tanh(3.1*e)/np.tanh(3.1)                                # driven hard: it should feel too close
    y=lp(hp(y,45),7000,1); y=y+.55*bp(y,500,1500); q=int(.05*R); y[-q:]*=np.linspace(1,0,q)**2
    y=np.tanh(1.5*y/np.abs(y).max()); y*=10**(-9/20)/loud(y); m=np.abs(y).max(); return y if m<.98 else y/m*.98
if __name__=='__main__':
    ak=sf.read(S+'own_ak_0.wav')[0]; ak=ak if ak.ndim==1 else ak.mean(1); ak=ak[max(0,np.argmax(np.abs(ak)>.2*np.abs(ak).max())-40):]
    old=sf.read(S+'body_head_0.wav')[0]
    def rows(x,v=1.): x=bp(x,700,6000)*v; return [round(20*np.log10(np.sqrt((x[int(a*R):int((a+.03)*R)]**2).mean())+1e-6)) for a in(0,.03,.06,.09,.12,.15,.2,.25,.3)]
    print('ms after        0  30 60 90 120 150 200 250 300'); print('own ak    ',rows(ak)); print('old head  ',rows(old,.9))
    for k in range(5):
        y=take(k); sf.write(O+f'body_crunch_{k}.wav',y.astype('f4'),R,subtype='PCM_16'); F=np.abs(np.fft.rfft(y))**2; q=np.fft.rfftfreq(len(y),1/R)
        print('crunch',k,'  ',rows(y),'loud %.1f'%(20*np.log10(loud(y))),[round(float(F[(q>=a)&(q<b)].sum()/F.sum()),2) for a,b in((0,200),(200,1000),(1000,3000),(3000,24000))])
