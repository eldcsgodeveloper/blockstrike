"""1.18.0: every sound that had something generated in it (sine weight, noise, chords, square-wave beeps) made again from recordings only.
Sources: Oculus Audio Pack (CC BY 4.0), Free Firearm Sound Library and the CC0 packs, see snd/CREDITS.md. The rifles keep their own recordings. -> Import/Sounds
python3 realsound.py [folder]"""
import sys,os,numpy as np,soundfile as sf
OUT=sys.argv[1] if len(sys.argv)>1 else '/home/claude/ue/BlockStrikeUE/Import/Sounds/'; sys.argv=sys.argv[:1]; os.makedirs(OUT,exist_ok=True)
sys.path.insert(0,'/home/claude/blockstrike/dev/sound'); import build as b
from build import *
_c={}
def rec(n,src=None,at=None,L=None,p=1.0):
    "one recording from where it starts, mono"
    k=(n,at,L,p)
    if k not in _c:
        x=mono((src or (oc if os.path.exists('/tmp/snd/oc/'+n+'.ogg') else fs))(n)); m=np.abs(x); i=int(at*SR) if at is not None else max(0,int(np.argmax(m>m.max()*.10))-40); x=x[i:]; x=x[:int(L*SR)] if L else x
        _c[k]=norm(pitch(x,p) if p!=1 else x)
    return _c[k].copy()
# weight under a hit: a heavy hatch, a kick drum of a door and a cannon, whichever is nearest in size, never a sine
def weight(f0,f1,d,dur=None,click=0):
    big=f1<34; src=[('DOORMetl_HatchOpen_OS_01',95),('WOODImpt_LargeWoodDrop_OS_01',110),('cannon_01',120),('DOORMetl_HatchClose_OS_01',90)]; weight.n=getattr(weight,'n',0)+1; n,f=src[weight.n%4] if not big else src[(weight.n%2)*3]
    x=rec(n,L=1.6); x=pitch(x,float(np.clip(f1*2/f,.45,1.35))); x=lp(hp(x,34),260 if not big else 190,2); dur=max(dur or 0,4.5*d+.1); x=x[:int(dur*SR)]; m=np.abs(x); i=int(np.argmax(m>.3*m.max())); x=x[max(0,i-60):]
    t=np.arange(len(x))/SR; return low_(norm(x*np.exp(-t/(d*2.2))*np.minimum(1,t/.0012)))
b.thump=weight; globals()['thump']=weight
class Quiet:                                            # where the old recipe reached for noise it gets a recording instead
    def __init__(s,seed): s.r=np.random.default_rng(seed)
    def normal(s,a,c,n):
        if isinstance(n,(int,np.integer)) and n>2000: x=rec('MACHHvac_HVAC_LOOP_01',at=float(s.r.uniform(0,10)),L=n/SR+.1)[:n]; x=hp(x,900); return x/(x.std()+1e-9)
        return s.r.normal(a,c,n)
    def __getattr__(s,k): return getattr(s.r,k)
b.rng=Quiet(5)
S={}
def keep(k,x,peak=.95): S.setdefault(k,[]).append(norm(np.nan_to_num(np.asarray(x,float)),peak))
def loud(x,w=.05): m=mono(x); n=min(len(m)-1,int(SR*w)); return np.sqrt(np.convolve(m.astype(float)**2,np.ones(n)/n,'valid').max())
def at_level(x,db,peak=.97): x=x*10**(db/20)/loud(x); return limit(np.pad(x,((0,64),)+((0,0),)*(x.ndim-1)),peak)
def punchy(x,g=2.0,tau=.012):
    "the start of a step stands out more, using nothing but the step"
    m=np.abs(x); a=np.exp(-1/(.0008*SR)); c=np.exp(-1/(tau*SR)); f=sg.lfilter([1-a],[1,-a],m); s=sg.lfilter([1-c],[1,-c],m); return x*np.clip(f/(s+1e-3*m.max()),.6,g)
def shelf(x,f,db): l=lp(x,f,1); return x+(10**(db/20)-1)*l
# ---- boots
gear=[rec(f'CLOTHMvmt_MovementWithGear_OS_0{i}') for i in (1,2,3,4)]+[rec(f'CLOTHMvmt_ClothingMovement_OS_0{i}') for i in (1,2,4)]
R=np.random.default_rng(21)
stone=[rec(f'bfh1_rock_falling_0{i}') for i in (1,2,3,4,5,6)]; dirt=[rec(f'FEETHmn_ShoeDirtWalk_OS_0{i}') for i in range(1,6)]
SHARE=dict(land_hard=.58,rubber=.40,carpet=.50,wood=.48,sand=.72,gravel=.75,snow=.75,tile=.66,stone=.60,metal=.66)
def share(x): F=np.abs(np.fft.rfft(x))**2; h=np.fft.rfftfreq(len(x),1/SR); return F[(h>1000)&(h<7000)].sum()/F.sum()
def boots(name,src,db=-10,land=False,grit=0,gritlo=2200,cloth=.10,top=None,bright=6,p=.95,heel=2.2,num=8):
    L=[f'FEETHmn_Shoe{src}Land_OS_0{i}' for i in (1,2)] if land else [f'FEETHmn_Shoe{src}Run_OS_0{i}' for i in range(1,6)]+[f'FEETHmn_Shoe{src}Walk_OS_0{i}' for i in (1,3,5)]
    for i,n in enumerate(L[:num]):
        x=rec(n,L=.62 if land else .40,p=p*(.9 if land else 1)*R.uniform(.98,1.02)); x=hp(x,60 if land else 95); x=eq(x,3000,bright,.8); x=punchy(x,heel); x=norm(x)
        if top: x=lp(x,top,1)
        want=SHARE.get(name,.58)*(.85 if land else 1)     # where a step comes from is heard between 1 and 7 kHz: the boom goes down until enough of it is left
        for _ in range(26):
            if share(x)>=want: break
            x=shelf(x,520,-2.2); x=eq(x,2400,1.1,.6)
        x=norm(x)
        ly=[(x,1,0)]
        if grit: g=hp(stone[(i*2)%6] if grit>0 else dirt[i%5],gritlo); k=.10+.09*R.random(); g=fade(g[:int(k*SR)],.003,k*.6); ly.append((norm(g),abs(grit),.004+.03*R.random()))
        g=gear[(i+len(name))%7]; k=int(R.integers(0,max(1,len(g)-int(.2*SR)))); ly.append((norm(fade(hp(g,900)[k:k+int(.2*SR)],.03,.12)),cloth,.012))
        y=mix(*ly); y=y[:int((.7 if land else .42)*SR)]; e=np.abs(y); last=len(e)-int(np.argmax(e[::-1]>e.max()*.01)); y=fade(y[:max(last,int(.2*SR))],.0006,.07); 
        goal=db-1.2+(1 if land else 0); d=1.
        while True:                                     # pressed together only as far as it takes to be as loud as the steps it replaces
            z=fade(np.tanh(d*norm(y))/np.tanh(d),.0004,.05)*.97
            if 20*np.log10(loud(z))>=goal or d>4: break
            d+=.25
        z=z*min(1,10**(goal/20)/loud(z)); keep('foot_'+name,z,float(np.abs(z).max()))
boots('concrete','Concrete',grit=-.16); boots('stone','Concrete',grit=.14,p=1.0,bright=7); boots('tile','Concrete',p=1.06,bright=8,heel=2.8); boots('rubber','Concrete',top=2600,bright=3,heel=1.6); boots('sand','Dirt',grit=-.45,gritlo=1500,bright=5,heel=1.7)
boots('gravel','Dirt',grit=.42,gritlo=1200,bright=6,p=1.02,heel=1.8); boots('carpet','Grass',top=2400,cloth=.22,bright=3,heel=1.4); boots('wood','Wood',bright=5); boots('metal','Metal',bright=4,p=.97); boots('snow','Snow',bright=4,heel=1.5)
for s,n in (('Concrete','hard'),('Dirt','soft'),('Wood','wood'),('Metal','metal'),('Snow','snow')): boots('land_'+n,s,land=True,cloth=.25,bright=4)
# ---- the body, blades, impacts, the bomb, grenades: the old recipes with recorded weight
b.foley(); b.impacts(); b.big(); b.bomb()
for bank,names in (('body',('hit','kill','hurt','die')),('blade',('stab',)),('imp',('rock','metal','wood','bounce')),('bomb',('bag','lid','kit','off')),('big',('boom',))):
    for n in names:
        for x in b.B[bank][n]: keep(f'{bank}_{n}',x,.97)
S['nade_bounce']=S.pop('imp_bounce')
# you are hit: a punch and the vest, felt more than heard; and the fall
for i,(a,c) in enumerate(((1,'impactPunch_heavy_000'),(2,'impactPunch_heavy_002'),(4,'impactPunch_heavy_004'))): keep('body_thud',.42*norm(fade(lp(mix((rec(f'FGHTImpt_PunchHarder_OS_0{a}',L=.24,p=.8),1,0),(rec(c,L=.24,p=.8),.7,0),(weight(120,50,.05,.2),.9,0)),1500,2),.0008,.1)),.42)
for i in (1,2): keep('body_drop',fade(lp(mix((rec('OBJBag_CanvasCaseDrop_OS_01',L=.5,p=.72+.05*i),1,0),(rec(f'FEETHmn_ShoeDirtLand_OS_0{i}',L=.6,p=.7),.8,.03),(weight(90,36,.14,.6),1.2,.01),(gear[i],.25,.06)),2600,1),.001,.25)[:int(.8*SR)],.55)
# ---- grenades
can=[norm(mono(trim(fs(f'cannon_0{i}'),mx=1.8))) for i in (1,2,3,4,5)]; shot=lambda n,i,d:mono(take(n,i,d)); rk=[norm(mono(trim(fs(f'bfh1_rock_falling_0{i}'),mx=1.4))) for i in range(1,10)]; th=mono(trim(fs('sfx100v2_thunder_01'),mx=5))
def he(k): # a fragmentation grenade: one very short hard blast, then earth and stones coming down; not a slowed-down fireball
    x=mix((dense(pitch(shot('W_29',k%2,2.4),.66),5),1,0),(pitch(can[(0,3,0)[k]],.7),.8,.001),(pitch(shot('W_27',(k+1)%2,2.0),.9),.55,.0),(norm(lp(th,500)),.30,.10),(weight(88,34,.22,1.2),1.1,.001),*[(hp(rk[(k*2+j*3)%9],350),.16+.04*(j%2),.28+.19*j) for j in range(4)]); x=decay(x,.22,.62); return fade(limit(sat(x,2.4)*1.15),.0002,.8)[:int(3.2*SR)]
for k in range(3): keep('big_he',he(k),1.)
for k in range(2): # a flashbang: two sharp cracks almost on top of each other and the slap off the walls
    x=mix((dense(pitch(shot('A_41',k,1.4),1.12),5),1,0),(pitch(can[1+k],1.15),.6,.0006),(shot('W_27',k,1.4),.6,.001),(weight(130,48,.08,.4),.8,0)); keep('big_flash',fade(limit(sat(decay(x,.10,.34),2.6)*1.12),.0002,.5)[:int(1.8*SR)],1.)
hiss=hp(rec('MACHInd_Hydraulic_OS_01'),700); gas=hp(rec('MACHHvac_HVAC_LOOP_01',L=6),1100); vent=hp(rec('TRNSbwy_SubwayPassbyExit_OS_01',at=9,L=6),1800)
n=int(3.8*SR); t=np.arange(n)/SR; fit=lambda x:np.pad(x,(0,max(0,n-len(x))))[:n]/(x[:n].std()+1e-9)
g=(fit(gas)*.6+fit(vent)*.6+fit(np.concatenate([hiss,hiss[::-1]]))*.25)*np.minimum(1,t/.05)*(.25*np.exp(-t/2.2)+.75*np.exp(-t/.55)); pop=mix((rec('impactPlate_medium_001',L=.3),.7,0),(shot('A_35',0,.35),.6,0),(rec('UIClick_MetalOpen_OS_01',L=.3),.5,0)); y=np.zeros(n); y[:len(pop)]+=norm(pop)*.9; y[int(.02*SR):]+=norm(g)[:n-int(.02*SR)]*.55; keep('nade_smoke',fade(eq(y,4200,-2.5,.7),.0005,1.0),.97)
for i in range(1,7): # thrown: sleeve and webbing, with a little air, no cartoon whoosh
    keep('nade_toss',fade(mix((rec(f'CLOTHMvmt_ClothingMovement_OS_0{(1,2,4,2,1,4)[i-1]}',L=.5,p=1.+.05*(i-3)),1,0),(gear[i%4],.45,.02),(lp(rec(f'SWSH_Swoosh_OS_0{i}',L=.5,p=.75),1300,2),.22,.05)),.006,.18)[:int(.55*SR)],.7)
# ---- the knife through the air: the same air, without the swoop in it
for i in range(1,7):
    x=rec(f'SWSH_Swoosh_OS_0{i}',L=.6,p=1.05); m=np.abs(x); e=sg.filtfilt(*sg.butter(1,18,fs=SR),m); k=int(np.argmax(e)); w=np.exp(-((np.arange(len(x))-k)/(.055*SR))**2); c=rec(f'CLOTHMvmt_ClothingMovement_OS_0{(1,2,4)[i%3]}',L=.35,p=1.1); keep('blade_swish',fade(mix((hp(x*w,260),1,0),(hp(c,700),.35,max(0,k/SR-.08))),.004,.1)[:int(.46*SR)],.72)
# ---- things that break: the crates, doors and lamps had a sine and noise in them
cut=lambda n,d,p=1.: rec(n,L=d,p=p)
def heap(d,*L):
    o=np.zeros(int(d*SR))
    for x,g_,at in L: k=int(at*SR); m=min(len(x),len(o)-k); o[k:k+m]+=x[:m]*g_
    return fade(norm(np.tanh(norm(hp(o,60))*1.6),.95),.0005,.25*d)
for a_,b_ in ((1,1),(2,2),(4,1)): keep('brk_wood',heap(1.1,(cut(f'bfh1_wood_breaking_0{a_}',1.),1,0),(cut('bfh1_wood_hit_02',.4),.6,0),(cut(f'bfh1_wood_falling_0{b_}',.8),.35,.2),(np.asarray(weight(140,80,.06,.3)),.5,0)))
for a_ in (1,3): keep('brk_door',heap(1.7,(cut(f'FGHTImpt_Kick_OS_0{a_}',.5),.8,0),(np.asarray(weight(120,50,.10,.5)),.9,0),(cut('WOODImpt_LargeWoodDrop_OS_01',1.2),.9,.012),(cut(f'bfh1_wood_breaking_0{a_}',1.),.8,.015),(cut('bfh1_metal_hit_02',.4),.25,.03),(cut('bfh1_wood_falling_02',.8),.4,.42)))
for c_ in (1.25,1.45): keep('brk_lamp',heap(1.,(cut('GLASBrk_GlassBottleBreak_OS_01',1.2,c_),.9,0),(cut('bfh1_glass_hit_01',.4),.6,0),(cut('METLHndl_ElectricBoxOpen_OS_01',.12,1.5),.35,.012),(cut('bfh1_glass_falling_02',.8,c_),.25,.25)))
# ---- electronics: a real relay and switch with the small speaker's own tone behind plastic
def piezo(f,d,k=0):
    "the only tone there is no recording of: a piezo disc as a real one answers, glued into a plastic box, with the box and the switch around it"
    r=np.random.default_rng(k); m=int((d+.12)*SR); t=np.arange(m)/SR; ph=2*np.pi*np.cumsum(f*(1-.012*np.exp(-t/.004)+.0012*np.sin(2*np.pi*43*t)))/SR; e=np.minimum(1,t/.0025)*np.where(t<d,1-.12*t/d,np.exp(-(t-d)/.007)); y=(np.sin(ph)+.16*np.sin(2.01*ph+1)+.20*np.sin(3*ph+.5)+.05*np.sin(5*ph))*e
    box=rec('PLASImpt_PlasticObjDrop_OS_01',L=.05); box=bp(box,500,7000); box/=np.sqrt((box**2).sum()); y=.55*y+.9*np.convolve(y,box)[:m]*.5; y=norm(y)*.8; c=rec('UIClick_MetalConfirm_OS_01',L=.05,p=1.3); y[:len(c)]+=.18*c[:m]; h=rec('OBJLug_CaseClose_OS_01',L=.1); y[:len(h)]+=.05*h[:m]; return lp(hp(y,350),7500,1)
keep('bomb_beep',piezo(2730,.060,1),.5); keep('ui_beep',piezo(2730,.055,2),.5)
z=np.zeros(int(1.15*SR)); 
for i in range(11): q=piezo(2730,.036,i); a=int(i*.088*SR); z[a:a+len(q)]+=q[:len(z)-a]
keep('big_armed',z,.5)
# ---- wind: recorded, looped
def loop(x,sec=14.5,xf=2.): k=int(xf*SR); n=int(sec*SR); x=x[:n+k]; w=np.linspace(0,1,k)[:,None]; y=x[:n].copy(); y[:k]=x[:k]*np.sqrt(w)+x[n:n+k]*np.sqrt(1-w); return y
def calm(x,sec,bird=1900):
    "the stretch with the fewest birds in it"
    m=mono(x); h=np.add.reduceat(bp(m,bird,7000)**2,np.arange(0,len(m),SR//2)); w=int(sec*2); s=[np.sort(h[i:i+w])[-6:].sum() for i in range(max(1,len(h)-w))]; i=int(np.argmin(s)); return x[i*SR//2:i*SR//2+int((sec+.2)*SR)]
for nm,src,cut,p in (('wind','WINDVege_WindTreesBirdsFlies_LOOP_01',1500,.8),('cold','WINDVege_LightWindTreesBirds_LOOP_01',2100,.9)):
    x=st(oc(src)); x=calm(x,17/p if False else 17.); x=lp(hp(x,70 if nm=='wind' else 130),cut,3); x=pitch(x,p) if p!=1 else x; y=loop(x,14.5 if len(x)>16.6*SR else len(x)/SR-2.1); r=np.sqrt((y**2).mean()); y=limit(y*.09/r,.9); keep('amb_'+nm,y,float(np.abs(y).max()))
# ---- the end of a round, a start, a case: steel and rooms, no chords
hatch=rec('DOORMetl_HatchOpen_OS_01',L=1.4); shut=rec('DOORMetl_HatchClose_OS_01',L=2.); big=[mono(oc(f'DSGNImpt_ImpactCreepyReverb_OS_0{i}')) for i in (1,2,3)]; bar=[rec(f'impactBell_heavy_00{i}',src=lambda n:rd('/tmp/sfxlib/w/'+n+'.ogg'),L=1.2) for i in range(5)]; anv=rec('METLImpt_HammerAnvilAmbient_OS_01',L=2.2); scr=rec('METLFric_ScratchCreepy_OS_02',L=1.8); snare=rec('MUSCStngr_MarchingSnare_OS_01')
ir=norm(big[2][int(.12*SR):int(2.2*SR)]); ir=st(ir); ir[:,1]=np.roll(ir[:,1],int(.013*SR)); ir=ir*np.exp(-np.arange(len(ir))/SR/.55)[:,None]; ir/=np.sqrt((ir**2).sum(0))
def hall(x,wet=.25): x=st(x); q=np.pad(x,((0,len(ir)//2),(0,0))); w=np.stack([sg.fftconvolve(q[:,c],hp(ir[:,c],160))[:len(q)] for c in (0,1)],1); return q+wet*norm(w)*np.abs(x).max()
def lay(*L):
    n=max(len(x)+int(at*SR) for x,_,at in L); o=np.zeros((n,2))
    for x,g_,at in L: x=st(norm(x)); k=int(at*SR); o[k:k+len(x)]+=x*g_
    return o
def rise(x,d): x=x[:int(d*SR)][::-1]; return x*(np.arange(len(x))/len(x))**1.8          # a recording played backwards into the hit
def out(k,x,pk,rel=.5): x=hp(x,34); l=lp(x,125,3); m=x-l; g_=min(1,.95*np.sqrt((m**2).sum()/max(1e-9,(l**2).sum()))); keep(k,fade(limit(sat(m+l*g_,1.5)*.98,.95),.0008,rel),pk)
q=lambda x,a,d,r=.2: fade(x[int(a*SR):int((a+d)*SR)],.0008,r)
out('case_thud',hall(lay((shut,1,0),(rec('OBJBag_ToolBagDrop_OS_01',L=.8),.5,0),(rec('FEETHmn_ShoeConcreteLand_OS_01',L=.35),.5,0)),.2)[:int(1.7*SR)],.8)
for i,nm in enumerate(('DOORHdwr_FrontDoorLock_OS_01','DOORHdwr_OfficeDoorLock_OS_01')): out(f'case_latch{i+1}',hall(lay((rec(nm,L=.4),.9,0),(rec('UIClick_MetalOpen_OS_01',L=.3),.7,0),(rec('METLHndl_ElectricBoxOpen_OS_01',L=.4),.35,.01)),.15)[:int(1.*SR)],.82)
out('case_creak',hall(lay((rec('OBJLug_CaseOpen_OS_01',L=1.4),1,0),(hatch,.5,0),(lp(scr,1500,1),.10,.1)),.2)[:int(2.2*SR)],.6)
step_=['impactPlate_heavy_000','impactPlate_heavy_002','impactPlate_heavy_003','impactPlate_heavy_004','impactPlate_heavy_001']
for i in range(5): out(f'case_step{i+1}',hall(lay((pitch(hatch,1.+.07*i),.9,0),(rec(step_[i],L=.6,p=.62+.07*i),.45+.05*i,0),(q(bar[i],0,1.,.6)*1.,.05+.025*i,0),(rise(hp(scr,900),.45),.05+.02*i,.12)),.22+.03*i)[:int((2.2+.18*i)*SR)],.6+.05*i,.6)
out('case_tease',hall(lay((rise(scr,.55),.6,0),(bar[3],.35,.55)),.25)[:int(1.7*SR)],.5)
out('case_dark',hall(lay((pitch(hatch,.75),.9,0),(pitch(shut,.7),.5,.40)),.2)[:int(2.6*SR)],.7)
for nm,k,L,pk,extra in (('blue',.5,2.2,.68,()),('purple',.65,3.2,.75,((bar[1],.10,.03),)),('pink',.8,4.2,.8,((bar[2],.13,.03),(anv,.18,.02))),('red',1.,5.2,.88,((bar[4],.13,.03),(anv,.28,.02),(pitch(big[0],.9),.55,.02))),('gold',1.1,6.5,.93,((bar[0],.15,.03),(anv,.34,.02),(pitch(big[0],.8),.65,.02),(pitch(big[1],.85),.6,.5),(q(snare,0,3.2,1.2),.16,.45)))):
    out('case_'+nm,hall(lay((hatch,.75,0),(pitch(big[1],1.1-.1*k),.45*k,.01),(shut,.35,.06),*extra),.18+.10*k)[:int(L*SR)],pk,1.2)
out('ui_reveal_high',hall(lay((pitch(hatch,.9),.8,0),(norm(b.part('C_13')[0]),.55,.05),(pitch(big[1],1.),.45,.05)),.25)[:int(2.1*SR)],.88); out('ui_reveal_low',hall(lay((hatch,.8,0),(norm(b.part('C_13')[0]),.45,.05)),.15)[:int(1.35*SR)],.85)
S['ui_reveal']=[S['ui_reveal_high'][0].copy()]
out('ui_cut',hall(lay((norm(b.part('D_11')[0]),.8,.10),(shut,.55,.10),(rise(hp(rec('CLOTHMvmt_MovementWithGear_OS_04'),500),.10),.25,0)),.2)[:int(1.5*SR)],.6)
for i in range(2): # won: a rifle bolt home and a wide low hit; lost: only the low one, darker
    out('music_win',hall(lay((norm(b.part('C_13')[0]),.35,0),(pitch(big[0],1.0-.06*i),.9,.02),(anv,.16,.02),(q(snare,.0,1.1,.7),.22,.10)),.2)[:int(2.9*SR)],.66,1.4); out('music_lose',hall(lay((lp(pitch(big[1],.86-.05*i),900,1),1,0),(lp(shut,700,1),.4,.02)),.2)[:int(3.0*SR)],.6,1.5)
if __name__=='__main__':
    old={}
    for d in ('/home/claude/ue/BlockStrikeUE/Import/Sounds/','/home/claude/ue/Import3/Sounds/'):
        for k in S:
            p=f'{d}{k}_0.wav'
            if k not in old and os.path.exists(p): old[k]=loud(sf.read(p)[0],.1)
    for k,v in S.items():
        for i,x in enumerate(v):
            if k in old and not k.startswith(('foot_','amb_')):          # as loud as the one it takes the place of
                g=old[k]/loud(x,.1); x=x*g; x=limit(np.pad(x,((0,96),)+((0,0),)*(x.ndim-1)),.985) if np.abs(x).max()>.985 else x
            sf.write(f'{OUT}{k}_{i}.wav',x.astype('f4'),SR,subtype='PCM_16')
        x=mono(v[0]).astype(float); F=np.abs(np.fft.rfft(x))**2; h=np.fft.rfftfreq(len(x),1/SR); T=F.sum(); print(f"{k:18s} x{len(v)} {len(x)/SR:4.2f}s loud {20*np.log10(loud(sf.read(f'{OUT}{k}_0.wav')[0],.1)):6.1f} was {20*np.log10(old.get(k,1e-3)):6.1f} | <150 {F[h<150].sum()/T:.2f} 1-7k {F[(h>1000)&(h<7000)].sum()/T:.2f} >7k {F[h>7000].sum()/T:.2f}")
