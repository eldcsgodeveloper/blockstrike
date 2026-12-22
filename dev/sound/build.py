# builds the game's sound banks from real recordings. See README.md for the sources and licences.
import json, os, sys, glob, subprocess
from lib import *
rng=np.random.default_rng(5)
def oc(n): return rd('/tmp/snd/oc/'+n+'.ogg')
def fs(n): return rd(glob.glob('/tmp/snd/fs/'+n+'.*')[0])
def rd(p):
    x,sr=sf.read(p,always_2d=True,dtype='float32'); return (sg.resample_poly(x,SR,sr,axis=0) if sr!=SR else x).astype(np.float32)
mono=lambda x:(x.mean(1) if x.ndim>1 else x).astype(np.float32); st=lambda x:np.stack([x,x],1) if x.ndim==1 else np.repeat(x,2,1) if x.shape[1]==1 else x
def flt(x,k,f,o=2): return sg.sosfilt(sg.butter(o,f,k,fs=SR,output='sos'),x,axis=0)
hp=lambda x,f,o=2:flt(x,'high',f,o); lp=lambda x,f,o=2:flt(x,'low',f,o); bp=lambda x,a,b,o=2:flt(x,'band',(a,b),o)
def eq(x,f,g,q=.8):
    A=10**(g/40); w=2*np.pi*f/SR; al=np.sin(w)/(2*q); b=[1+al*A,-2*np.cos(w),1-al*A]; a=[1+al/A,-2*np.cos(w),1-al/A]; return sg.lfilter(np.array(b)/a[0],np.array(a)/a[0],x,axis=0)
def pitch(x,r): n=max(8,int(len(x)/r)); i=np.arange(n)*r; j=np.minimum(i.astype(int),len(x)-2); f=(i-j); f=f[:,None] if x.ndim>1 else f; return x[j]*(1-f)+x[j+1]*f
def norm(x,p=1.0): return x*(p/max(1e-6,np.abs(x).max()))
def sat(x,d): x=np.asarray(x)/max(1e-6,np.abs(x).max()); return np.tanh(x*d)/np.tanh(d)
def limit(x,th=.97,rel=.06):
    m=np.abs(x).max(1) if x.ndim>1 else np.abs(x); L=int(.002*SR); from scipy.ndimage import maximum_filter1d,minimum_filter1d,uniform_filter1d
    g=np.minimum(1,th/np.maximum(1e-6,maximum_filter1d(m,2*L+1))); k=np.exp(-1/(rel*SR)); o=np.empty_like(g); c=1.0
    for i,v in enumerate(g): c=v if v<c else 1-(1-c)*k; c=min(c,v); o[i]=c
    o=uniform_filter1d(o,L); return x*(o[:,None] if x.ndim>1 else o)*1.0
def fade(x,a=.0005,b=.05):
    x=x.copy(); n=max(1,min(len(x),int(a*SR))); m=max(1,min(len(x),int(b*SR))); w=np.ones(len(x)); w[:n]=np.linspace(0,1,n); w[-m:]*=np.linspace(1,0,m)**1.5; return x*(w[:,None] if x.ndim>1 else w)
def take(n,i,dur,rel=.25): x=load(n); o=onsets(x,rel); t=int((o[min(i,len(o)-1)])*SR); s=x[max(0,t-24):t+int(dur*SR)]; s=np.pad(s,((0,max(0,int(dur*SR)-len(s))),(0,0))); return norm(hp(s,28))
class Low(np.ndarray): pass
low_=lambda x:np.asarray(x).view(Low)
def en(x,d=.35): x=np.asarray(x); x=mono(x)[:int(d*SR)]; return float((x**2).sum())+1e-9
LOWK=.34
def mix(*L):
    # weight layers are set against the energy of the first layer (the recording), never by peak: a gain of 1 sits about 4 dB under it
    ref=en(L[0][0])*L[0][1]**2; L=[(np.asarray(a),(g*np.sqrt(LOWK*ref/en(a)) if isinstance(a,Low) and i else g),at) for i,(a,g,at) in enumerate(L)]
    n=max(len(a)+int(at*SR) for a,_,at in L); ch=max(2 if a.ndim>1 else 1 for a,_,_ in L); o=np.zeros((n,ch)) if ch>1 else np.zeros(n)
    for a,g,at in L: k=int(at*SR); a=st(a) if ch>1 else a; o[k:k+len(a)]+=a*g
    return o
def thump(f0,f1,d,dur=None,click=0):
    dur=max(dur or 0,4.5*d+.1); f0,f1=f0*1.7,(38 if f1<33 else max(f1*1.35,54)); t=np.arange(int(dur*SR))/SR; f=f1+(f0-f1)*np.exp(-t/(d*.35)); y=np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-t/d)*np.minimum(1,t/.0012)*np.minimum(1,(dur-t)/(.3*dur)); return low_(y)
def dense(x,k=5.0,tau=.30):
    # the first spike of a real shot is far above its body: squash it so the body has weight, keep the first two milliseconds sharp
    # then lift what follows: half the distance (in decibels) back up towards the peak, for the first third of a second and into the echoes
    x=x/np.abs(x).max(); y=np.tanh(x*k)/np.tanh(k); m=np.abs(y).max(1) if y.ndim>1 else np.abs(y); a=np.exp(-1/(.004*SR)); e=sg.lfilter([1-a],[1,-a],m)
    e=np.maximum(e/e.max(),1e-3); g=np.minimum(e**-.5,7); g=g/max(1e-6,1); y=y*(g[:,None] if y.ndim>1 else g); y=y/np.abs(y).max(); return .8*y+.2*x
def octave(s,f=300): m=dense(mono(s),4); return norm(bp(sg.resample_poly(m,2,1),70,f,2))
def decay(x,t0,tau): t=np.arange(len(x))/SR; w=np.where(t<t0,1,np.exp(-(t-t0)/tau)); return x*(w[:,None] if x.ndim>1 else w)
B={}
def put(bank,name,x,peak=.97):
    if bank in('body','imp'): x=hp(x,58 if bank=='body' else 110,1)
    B.setdefault(bank,{}).setdefault(name,[]).append(norm(np.nan_to_num(x),peak).astype(np.float32))
# ---------------- gunshots ----------------
def gun(name,T,dur,tail,low,drive,air=0,p=1.0,extra=None,boom=0,dens=5.0):
    for near,beh,side,i in T:
        a=take(near,i,dur); b=take(beh,i,dur); L=[(a,.85,0),(b,.6,0)]
        if side: L.append((hp(mono(take(side,i,.35,.2)),1800),.35,.001))
        if extra: L+=extra(i)
        x=mix(*L); x=pitch(x,p) if p!=1 else x; x=dense(x,dens); x=decay(x,.16,tail); s=octave(a)
        x=mix((x,1,0),(low_(s[:int(.9*SR)]*np.exp(-np.arange(min(len(s),int(.9*SR)))/SR/.16)),low[3]*.9,0),(thump(*low[:3]),low[4],.0004))
        if boom: x=mix((x,1,0),(decay(lp(mono(take(beh,i,dur)),420),.05,.5),boom,.045))
        x=x[:int(dur*SR)]; x=hp(x,30); x=sat(x/np.abs(x).max(),drive*.8); x=eq(x,420,-2.5,.7); x=eq(x,3600,2+air,.6); x=eq(x,85,2.5,.8); G=dict(ak=2.9,m4=1.8,awp=3.9,deagle=3.6)[name]; x=x/np.abs(x).max()*G; x=np.where(np.abs(x)>.8,np.sign(x)*(.8+.35*np.tanh((np.abs(x)-.8)/.35)),x); put('own',name,fade(limit(x,.97,.035),.0002,.35))
def gun3(name,near,far,dn,df,low,p=1.0,sup=False):
    for n,i in near:
        x=mono(take(n,i,dn)); x=pitch(x,p) if p!=1 else x; x=dense(x,4); x=mix((decay(x,.2,.55),1,0),(thump(*low[:3]),low[4]*.8,.0004),(low_(octave(x)[:int(.6*SR)]*np.exp(-np.arange(int(.6*SR))/SR/.14)),low[3]*.7,0)); x=hp(x,32); x=sat(x/np.abs(x).max(),1.5); put('near',name,fade(limit(np.tanh(x/np.abs(x).max()*(1.6 if name=='m4' else 2.6)),.97,.04),.0002,.3))
    for n,i in far:
        x=mono(take(n,i,df)); x=pitch(x,p) if p!=1 else x; x=dense(lp(x,5200,1),3.5); x=mix((x,1,0),(low_(octave(x,140)[:len(x)]*np.exp(-np.arange(len(x))/SR/.3)),low[3]*.8,.004)); x=hp(x,34); x=sat(x/np.abs(x).max(),1.4); put('far',name,fade(limit(np.tanh(x/np.abs(x).max()*2),.97,.05),.001,.6))
def guns():
    gun('ak',[('C_28','C_42','C_48',0),('C_28','C_42','C_48',1),('C_28','C_42','C_48',2),('C_25','C_39','C_45',1)],1.7,.34,(118,44,.10,.62,.75),2.3,0,1,None,.35)
    gun3('ak',[('C_31',0),('C_31',1),('C_37',0)],[('C_17',0),('C_17',1),('C_24',0)],1.3,2.4,(112,42,.11,.6,.7))
    body=lambda i:[(lp(take(('D_31','D_32')[i%2],i%2,.6),1500),.34,0),(hp(mono(take('D_28',i%3,.12,.2)),2500),.30,.002)]
    gun('m4',[('T_29','T_28',None,0),('T_29','T_28',None,1),('T_31','T_30',None,0),('T_31','T_30',None,1)],1.0,.12,(105,50,.055,.36,.52),1.7,-3,.94,body)
    gun3('m4',[('T_20',0),('T_22',0),('T_20',1)],[('T_21',0),('T_23',0)],.9,1.5,(100,50,.06,.35,.45),.95)
    gun('awp',[('W_27','W_26',None,0),('W_29','W_28',None,0),('W_27','W_26',None,1),('W_29','W_28',None,1)],3.2,.95,(92,29,.26,.62,.78),2.7,3.5,.97,None,.6)
    gun3('awp',[('W_22',0),('W_24',0)],[('W_23',0),('W_25',0),('W_23',1)],2.4,3.6,(90,30,.24,.9,1.0),.95)
    de=lambda i:[(lp(take(('W_27','W_29')[i%2],i%2,1.6),900),.42,.002)]
    gun('deagle',[('A_41','A_35','A_37',0),('A_42','A_36','A_38',0),('A_41','A_35','A_37',1),('A_42','A_36','A_38',1)],2.0,.48,(108,38,.15,.52,.62),2.5,3.5,.9,de,.4)
    gun3('deagle',[('A_33',0),('A_34',0)],[('A_39',0),('A_40',0)],1.6,2.4,(104,38,.15,.75,.85),.88)
# ---------------- handling: real parts of the real guns, laid on the animations' times ----------------
def part(n,pre=.10,post=.34,which=0,lo=70):
    x=mono(load(n)); x=hp(x,lo); e,h=env(x,4); k=int(e.argmax()*h)
    a=max(0,k-int(pre*SR)); s=x[a:k+int(post*SR)]; return fade(norm(s),.012,.10),(k-a)/SR
def lay(dur,items,out):
    o=np.zeros(int(dur*SR))
    for n,t,g,*r in items:
        s,pk=part(n,*(r or [])); k=int((t-pk)*SR); 
        if k<0: s=s[-k:]; k=0
        s=s[:max(0,len(o)-k)]; o[k:k+len(s)]+=s*g
    o=eq(o,140,4,.7); o=eq(o,2800,1.5,.7); o=sat(o,1.4); put('hand',out,fade(limit(o),.002,.05),.9)
def handling(D):
    lay(D['ak'],[('C_11',.40,.62),('C_10',1.49,.95),('C_12',1.90,.8,.10,.06),('C_13',2.0,1.0,.02,.35)],'rel_ak')
    lay(D['m4'],[('D_5',.40,.6),('D_4',1.71,.95),('D_11',2.32,1.0,.05,.35)],'rel_m4')
    lay(D['deagle'],[('A_5',.20,.6),('A_4',1.09,.95),('A_8',1.60,.75,.12,.06),('A_17',1.72,1.0,.02,.35)],'rel_deagle')
    lay(D['awp'],[('W_5',.40,.6),('W_4',1.64,.9),('W_6',2.48,.8,.08,.10),('W_9',2.69,.9,.12,.12),('W_12',2.965,.95,.10,.14),('T_6',3.08,.9,.05,.3)],'rel_awp')
    lay(D['awp'],[('T_1',.40,.8,.08,.1),('T_3',.62,.9,.12,.2)]+[('T_10',t,.62,.08,.12) for t in (1.06,1.42,1.78,2.14)]+[('T_5',2.86,.95,.1,.1),('T_6',2.98,.95,.04,.3)],'rel_r700')
    lay(1.5,[('W_6',.5,.75,.08,.10),('W_9',.71,.85,.12,.12),('W_12',.985,.9,.10,.1),('T_6',1.1,.85,.05,.3)],'bolt_awp'); lay(1.5,[('T_1',.5,.75,.08,.1),('T_3',.71,.85,.12,.12),('T_5',.985,.9,.10,.1),('T_6',1.1,.85,.05,.3)],'bolt_r700')
    for n in ('D_16','A_19'): s,_=part(n,.03,.2); put('hand','dry',s,.8)
    for n in ('D_19','D_20','A_31','W_18'): s,_=part(n,.02,.12); put('ui','click',eq(s,180,4),.7)
    for n in ('C_5','C_3'): s,_=part(n,.05,.2); put('ui','switch',eq(s,140,4),.8)
    for n in ('W_18','T_12'): s,_=part(n,.02,.1); put('hand','zoom',lp(s,5000),.6)
def trim(x,th=.02,pre=.004,mx=9):
    m=np.abs(x).max(1) if x.ndim>1 else np.abs(x); k=np.argmax(m>m.max()*th); e=len(m)-np.argmax(m[::-1]>m.max()*.006); return x[max(0,k-int(pre*SR)):min(e+int(.05*SR),k+int(mx*SR))]
def foley():
    gear=[mono(trim(oc(f'CLOTHMvmt_MovementWithGear_OS_0{i}'))) for i in (1,2,3,4)]
    # boots: the recorded step, a heavier heel under it and a little webbing and kit on top
    def step(src,name,lpf=None,heel=.5,hi=0,n=5,p=.9):
        for i in range(n):
            s=mono(trim(oc(f'FEETHmn_Shoe{src}Run_OS_0{i+1}'),mx=.45)); s=norm(pitch(s,p*(1+rng.uniform(-.03,.03)))); s=lp(s,lpf,1) if lpf else s; s=eq(s,3500,hi) if hi else s
            g=gear[i%4]; k=rng.integers(0,max(1,len(g)-int(.25*SR))); gg=fade(g[k:k+int(.25*SR)],.03,.12); gg=norm(gg)
            x=mix((s,1,0),(thump(95,60,.03,.14),heel*.6,.002),(low_(bp(norm(s),90,300)),.3,0),(gg,.10,.01)); put('foot',name,fade(sat(hp(eq(x,85,-4 if src in('Concrete','Metal') else 0),50),1.5),.001,.06),.9)
    step('Concrete','concrete'); step('Concrete','stone',None,.55,3,5,.96); step('Concrete','tile',None,.42,5,5,1.04); step('Concrete','rubber',1300,.45); step('Dirt','sand',5200,.42); step('Dirt','gravel',None,.45,6,5,1.02); step('Grass','carpet',900,.5); step('Snow','snow',None,.35); step('Wood','wood',None,.65); step('Metal','metal',None,.55)
    for src,name in (('Concrete','hard'),('Dirt','soft'),('Wood','wood'),('Metal','metal'),('Snow','snow')):
        for i in (1,2): s=pitch(mono(trim(oc(f'FEETHmn_Shoe{src}Land_OS_0{i}'),mx=.6)),.86); put('foot','land_'+name,fade(sat(mix((norm(s),1,0),(thump(88,40,.08,.35),.9,.002),(norm(gear[i]),.25,.02))[:int(.7*SR)]/1.6,1.6),.001,.1))
    # the body and the hits on it
    punch=lambda n:mono(trim(oc('FGHTImpt_'+n),mx=.5)); bone=lambda n:mono(trim(oc('GOREBone_'+n),mx=.4)); wet=lambda n:mono(trim(oc('GORESqsh_BloodSquishSlimy_OS_0'+n),mx=.35)); ml=lambda n:mono(trim(fs(n),mx=.7))
    for i in range(1,5): put('body','hit',fade(sat(mix((punch(f'PunchHarder_OS_0{i}'),.9,0),(thump(120,50,.05,.2),.7,0),(norm(wet(str(i))),.25,.004))/1.4,1.7),.0004,.08))
    for i in range(3): # a round into a helmet: steel shell, a crack, and weight under it
        x=mix((norm(pitch(ml(f'impactPlate_heavy_00{i}'),.92)),.8,0),(norm(pitch(ml(f'bfh1_metal_hit_0{i+1}'),1.1)),.55,0),(norm(bone(f'SkullCracking_OS_0{i%2+1}')),.5,.003),(punch('PunchHardest_OS_01'),.6,0),(thump(150,55,.06,.25),.8,0)); put('body','head',fade(sat(decay(x,.05,.16)/1.5,2.0),.0003,.2))
    for i in range(1,4): put('body','kill',fade(sat(mix((punch(f'Kick_OS_0{i}'),.8,0),(thump(85,36,.12,.45),1.0,0),(norm(bone(f'BonesBreaking_OS_0{i}')),.28,.01))/1.5,1.6),.001,.12))
    for i in range(1,4):
        put('body','hurt',fade(sat(mix((punch(f'PunchHarder_OS_0{i}'),.9,0),(thump(100,42,.08,.3),.8,0),(norm(mono(trim(oc(f'VOXMale_Male01Hurt_OS_0{i}'),mx=.7))),.5,.05))/1.4,1.4),.0005,.1))
    for m in (1,2):
        for i in range(1,4):
            fall=mix((norm(mono(trim(oc('FEETHmn_ShoeDirtLand_OS_0%d'%(i%2+1)),mx=.6))),.9,.42),(thump(80,38,.1,.4),.9,.43),(norm(gear[i]),.5,.36),(norm(mono(trim(oc('METLImpt_MetalObjDrop_OS_0%d'%i),mx=.8))),.22,.55)); put('body','die',fade(mix((norm(mono(trim(oc(f'VOXMale_Male0{m}Death_OS_0{i}'),mx=1.4))),.55,0),(fall,.8,0)),.002,.15))
    for i in range(1,5): put('foot','gear',fade(norm(gear[i-1][:int(.8*SR)]),.02,.2),.8)
    # blades
    for i in range(1,7): put('blade','swish',fade(eq(pitch(mono(trim(oc(f'SWSH_Swoosh_OS_0{i}'),mx=.6)),.9),200,5),.004,.1),.8)
    for i in (1,2,3): put('blade','stab',fade(sat(mix((punch(f'PunchHarder_OS_0{i+1}'),.8,0),(norm(wet(str(i))),.7,.01),(thump(110,48,.06,.22),.6,0))/1.4,1.5),.0005,.1))
    for i in range(3): put('blade','clink',fade(mix((norm(ml(f'impactMetal_medium_00{i}')),.6,0),(norm(ml(f'bfh1_rock_falling_0{i+1}'))[:int(.4*SR)],.5,.01),(norm(ml('bfh1_metal_hit_04')),.3,0)),.0003,.15),.8)
    s=hp(mono(trim(oc('WEAPSwrd_SwordScrape_OS_01'),mx=.5)),500); put('blade','draw',fade(s[:int(.45*SR)],.01,.2),.55); s=hp(mono(trim(oc('WEAPKnif_KnifeScrape_OS_01'),mx=.5)),400); put('blade','draw',fade(s[:int(.45*SR)],.01,.2),.55)
    for n in ('A_30','A_28','A_29','A_27'): s,_=part(n,.012,.09); put('blade','flick',eq(s,2500,3),.7)
def impacts():
    ml=lambda n,mx=.7:norm(mono(trim(fs(n),mx=mx)))
    for i in range(1,6): put('imp','rock',fade(sat(mix((ml('bfh1_rock_hit_01',.25),.7,0),(ml(f'bfh1_rock_falling_0{i}',.6),.6,.015),(thump(170,70,.03,.12),.7,0),(hp(ml(f'impactMining_00{i-1}',.2),900),.5,0))/1.3,1.6),.0002,.12))
    for i in range(5): put('imp','metal',fade(sat(mix((ml(f'impactPlate_medium_00{i}',.6),.7,0),(ml(f'impactMetal_heavy_00{i}',.6),.6,0),(thump(190,80,.03,.12),.5,0))/1.3,1.6),.0002,.2))
    for i in (1,2,3): put('imp','wood',fade(sat(mix((ml(f'bfh1_wood_hit_0{i}',.35),.8,0),(ml(f'bfh1_wood_breaking_0{i}',.4),.35,.01),(thump(180,80,.035,.12),.6,0))/1.3,1.5),.0002,.12))
    for i in range(3): # a round going past: the sharp snap it drags with it
        s=hp(mono(take(('C_45','C_48','D_30')[i],i%2,.09,.2)),1500); put('imp','snap',fade(mix((norm(s),1,0),(norm(hp(mono(trim(oc(f'SWSH_Swoosh_OS_0{i+1}'),mx=.3)),1200)),.35,.004)),.0002,.05),.9)
    for i in range(1,5): put('imp','case',fade(hp(ml(f'impactMetal_light_00{i}',.3),1800)[:int(.3*SR)],.0004,.15),.5)
    s=mono(trim(oc('OBJCoin_CoinDrop_OS_01'),mx=.9)); put('imp','case',fade(hp(s,1500),.0004,.2),.5)
    for i in (1,2,3): put('imp','bounce',fade(sat(mix((ml(f'bfh1_metal_hit_0{i+2}',.4),.6,0),(norm(mono(trim(oc('METLImpt_CanDrop_OS_01'),mx=.25))),.5,0),(thump(150,70,.03,.12),.6,0))/1.2,1.4),.0003,.12),.85)
def big():
    far=lambda n,i,d:mono(take(n,i,d)); th=mono(trim(fs('sfx100v2_thunder_01'),mx=5)); rk=[norm(mono(trim(fs(f'bfh1_rock_falling_0{i}'),mx=1.5))) for i in range(4,10)]
    # the bomb: slowed gun and cannon blasts stacked, a long sub drop, falling rubble and a rolling tail
    c=[norm(mono(trim(fs(f'cannon_0{i}'),mx=3))) for i in (1,2,3)]; w=far('W_29',0,3.4)
    x=mix((pitch(w,.42),1.0,0),(pitch(far('N0' if False else 'W_27',0,3),.6),.7,.004),(pitch(c[0],.55),.7,.006),(pitch(c[1],.7),.5,.02),(thump(66,26,.75,3.0),1.35,.002),(norm(lp(th,700)),.55,.25),*[(hp(r,250),.16+.05*(k%3),.35+.27*k) for k,r in enumerate(rk)])
    x=x[:int(6*SR)]; l=mix((x,1,0),(rng.normal(0,1,int(.05*SR))*np.exp(-np.arange(int(.05*SR))/SR/.012),.5,0)); l=sat(l/1.7,2.6); r=np.roll(l,int(.011*SR)); s=np.stack([l*.85+r*.25,l*.7+r*.4],1); put('big','boom',fade(limit(s/np.abs(s).max()*1.3),.0002,1.6))
    # flashbang: a very hard crack with its own echo
    x=mix((dense(pitch(far('A_41',0,1.6),1.25),4),1,0),(pitch(far('W_27',0,1.6),.8),.6,.001),(thump(130,45,.09,.4),1.0,0),(hp(rng.normal(0,1,int(.03*SR))*np.exp(-np.arange(int(.03*SR))/SR/.006),1500),.6,0)); put('big','flash',fade(limit(2.2*sat(decay(x,.12,.4),2.8)),.0002,.4))
    # smoke: the fuse pops, then gas under pressure
    n=int(3.6*SR); t=np.arange(n)/SR; h=hp(lp(rng.normal(0,1,n),7000,1),900,1); wob=1+.25*np.interp(t,np.arange(0,4,.09),rng.normal(0,1,45)[:len(np.arange(0,4,.09))]); h=norm(h)*np.clip(t/.06,0,1)*np.exp(-t/1.25)*wob; low=norm(bp(rng.normal(0,1,n),120,500))*np.exp(-t/.5)
    put('big','smoke',fade(mix((h,.5,.03),(low,.3,.02),(thump(140,55,.05,.2),.8,0),(norm(mono(trim(fs('impactPlate_medium_001'),mx=.3))),.35,0)),.001,.8))
def bomb():
    b=lambda n,mx=1.2:norm(mono(trim(oc(n),mx=mx)))
    for i in (1,2): put('bomb','bag',fade(mix((b('OBJBag_KnapsackNylonOpen_OS_01',.9),.8,0),(b('OBJBag_CanvasCaseDrop_OS_01',.6),.9,.28),(thump(100,45,.08,.3),.7,.29),(b('OBJLug_CaseOpen_OS_01',.7),.6,.5)),.004,.15))
    for n in ('D_19','A_31','D_20'): s,_=part(n,.012,.08); put('bomb','key',eq(s,220,4),.7)
    put('bomb','lid',fade(sat(mix((b('OBJLug_CaseClose_OS_01',.8),.9,0),(b('DOORMetl_HatchClose_OS_01',1.2),.5,.03),(thump(90,38,.12,.5),.9,.02))/1.4,1.4),.002,.2))
    for i,n in enumerate(('METLHndl_ElectricBoxOpen_OS_01','DOORHdwr_GlassDoorLock_OS_01','DOORHdwr_OfficeDoorLock_OS_01')): put('bomb','tool',fade(b(n,.55),.003,.12),.85)
    s,_=part('W_1',.05,.25); put('bomb','tool',s,.85); s1,_=part('T_13',.01,.06); s2,_=part('C_8',.01,.08); put('bomb','snip',mix((s1,1,0),(s2,.7,.03)),.9)
    put('bomb','kit',fade(mix((b('OBJBag_KnapsackNylonOpen_OS_01',.8),.9,0),(b('OBJBag_ToolBagDrop_OS_01',.8),.7,.35),(norm(part('W_1')[0]),.5,.42)),.003,.15))
    put('bomb','off',fade(sat(mix((norm(part('D_11')[0]),.8,0),(b('DOORMetl_HatchClose_OS_01',1.2),.5,.1),(thump(75,30,.25,.8),.8,.1))/1.4,1.4),.001,.25))
def ui():
    b=lambda n,mx=1.5:norm(trim(oc(n),mx=mx))
    s=part('D_11',.04,.3)[0]; put('ui','equip',eq(mix((s,.9,0),(norm(mono(trim(oc('CLOTHMvmt_MovementWithGear_OS_02'),mx=.5))),.35,.02)),130,4),.8)
    for k,(v,d) in {'low':(.5,.5),'high':(1,1.1)}.items(): put('ui','reveal_'+k,fade(sat(mix((mono(b('DOORMetl_HatchOpen_OS_01',1.3)),.7,0),(thump(70,30,.3*d+.1,1.3),v,.06),(norm(part('C_13')[0]),.6,.05))/1.4,1.5),.002,.3),.85)
    for n,o,mx in (('MUSCStngr_VictoryOrchestral_OS_01','win',7),('MUSCStngr_VictoryOrchestral_OS_02','win',7),('MUSCStngr_LossOrchestral_OS_01','lose',7),('MUSCStngr_LossOrchestral_OS_02','lose',7),('MUSCStngr_MarchingSnare_OS_01','rank',6)):
        x=st(trim(oc(n),mx=mx)); x=eq(eq(x,90,3),5000,-2); put('music',o,fade(x,.003,1.2),.8)
def amb():
    def loop(x,sec=16,xf=1.5):
        x=st(x); n=min(len(x),int(sec*SR)); x=x[:n]; k=int(min(xf,n/SR/4)*SR); w=np.linspace(0,1,k)[:,None]; y=x[:-k].copy(); y[:k]=x[:k]*np.sqrt(w)+x[-k:]*np.sqrt(1-w); return y
    def wind(sec,lo,hi,g,seed):
        r=np.random.default_rng(seed); n=int(sec*SR); L=[]
        for c in range(2): e=np.interp(np.arange(n)/SR,np.linspace(0,sec,int(sec*1.1)+2),np.convolve(np.abs(r.normal(0,1,int(sec*1.1)+4)),[.25,.5,.25],'valid')[:int(sec*1.1)+2]); L.append(norm(bp(r.normal(0,1,n),lo,hi,1))*(.35+.5*e))
        return np.stack(L,1)*g
    A={'wind':wind(18,60,420,1,1)+wind(18,300,1500,.22,2),'cold':wind(18,90,700,1,3)+wind(18,700,2600,.35,4)}
    for k,n,g in (('sea','AMBSea_BeachWavesStonesBirds_LOOP_01',0),('machine','AMBInd_RoomToneMachineRoom_LOOP_01',2),('city','AMBUrbn_CityEuroDaytime_LOOP_01',0),('trees','WINDVege_LightWindTreesBirds_LOOP_01',0),('room','AMBHome_RoomTone_LOOP_01',0)): A[k]=eq(oc(n),120,g) if g else oc(n)
    for k,x in A.items(): y=loop(x); r=np.sqrt((y**2).mean()); put('amb',k,limit(y*(.09/r),.9),float(min(.9,np.abs(limit(y*(.09/r),.9)).max())))
if __name__=='__main__':
    D=json.loads(sys.argv[1]) if len(sys.argv)>1 else dict(ak=2.45,m4=3.0,deagle=2.2,awp=3.6)
    guns(); handling(D); foley(); impacts(); big(); bomb(); ui(); amb()
    os.makedirs('out',exist_ok=True); IDX={}; GAP=int(.06*SR); files={'own':'guns_own','near':'guns_world','far':'guns_world','hand':'hands','foot':'foley','body':'foley','blade':'foley','imp':'foley','bomb':'foley','ui':'foley','big':'big','music':'music','amb':'ambience'}; S={}
    for bank,names in B.items():
        f=files[bank]; ste=any(a.ndim>1 for v in names.values() for a in v); C=S.setdefault(f,[0,[],ste])
        for nm,v in names.items():
            for a in v:
                a=st(a) if C[2] else mono(a); key=(bank+'.'+nm); IDX.setdefault(f,{}).setdefault(key,[]).append([round(C[0]/SR,5),round(len(a)/SR,5)]); C[1]+=[a,np.zeros((GAP,2) if C[2] else GAP,np.float32)]; C[0]+=len(a)+GAP
    tot=0
    for f,(n,L,ste) in S.items():
        x=np.concatenate(L).astype(np.float32); sf.write(f'out/{f}.wav',x,SR,subtype='PCM_16'); q={'guns_own':6,'ambience':3,'music':4}.get(f,5); subprocess.run(['ffmpeg','-y','-v','error','-i',f'out/{f}.wav','-c:a','libvorbis','-q:a',str(q),f'out/{f}.ogg'],check=True); z=os.path.getsize(f'out/{f}.ogg'); tot+=z; print(f,'%.1fs'%(len(x)/SR),'st' if ste else 'mono',z//1024,'KB')
    print('total',tot//1024,'KB'); json.dump(IDX,open('out/index.json','w'),separators=(',',':'))
    import pickle; pickle.dump(B,open('out/B.pkl','wb'))
