# things that break: windows, lamps, crates, doors, pots and boxes, from the same recordings as build.py. Writes brk.ogg and brk.json
import json, os, subprocess, sys
sys.argv=['x']
from build import *
def cut(n,d,src=fs):
    x=mono(src(n)); m=np.abs(x); i=int(np.argmax(m>m.max()*.12)); x=x[max(0,i-30):i+int(d*SR)]; return norm(x)
def lay(d,*L):
    o=np.zeros(int(d*SR))
    for x,g,at in L: k=int(at*SR); n=min(len(x),len(o)-k); o[k:k+n]+=x[:n]*g
    return o
def body(f,d,g): t=np.arange(int(.25*SR))/SR; return np.sin(2*np.pi*np.cumsum(f*(1+.7*np.exp(-t/.012)))/SR)*np.exp(-t/d)*g
C={}
def out(k,x,d,p=.95): C.setdefault(k,[]).append(fade(norm(np.tanh(norm(hp(x,70))*1.6),p),.0005,.25*d)[:int(d*SR)])
win=lambda i:cut(f'bfh1_glass_breaking_0{i}',1.4); fall=lambda i:cut(f'bfh1_glass_falling_0{i}',1.4); pane=cut('GLASBrk_WindowPaneSmallBreak_OS_01',1.6,oc); bot=cut('GLASBrk_GlassBottleBreak_OS_01',1.2,oc)
for a,b,c in ((1,1,1.0),(3,2,1.08),(5,3,.94)): out('brk.glass',lay(1.7,(win(a),1,0),(pitch(pane,c),.6,.004),(fall(b),.45,.22)),1.7)
rng=np.random.default_rng(3)
for c in (1.25,1.45):
    n=int(.22*SR); t=np.arange(n)/SR; arc=rng.normal(0,1,n)*np.exp(-t/.05)*(np.sin(2*np.pi*100*t)>-.2); arc=norm(bp(arc,900,9000))
    out('brk.lamp',lay(1.0,(pitch(bot,c),.9,0),(cut('bfh1_glass_hit_01',.4),.6,0),(arc,.4,.012),(pitch(fall(2),c),.25,.25)),1.0)
for a,b in ((1,1),(2,2),(4,1)): out('brk.wood',lay(1.1,(cut(f'bfh1_wood_breaking_0{a}',1),1,0),(cut('bfh1_wood_hit_02',.4),.6,0),(cut(f'bfh1_wood_falling_0{b}',.8),.35,.2),(body(95,.05,1),.5,0)),1.1)
for a in (1,3): out('brk.door',lay(1.7,(cut(f'FGHTImpt_Kick_OS_0{a}',.5,oc),.8,0),(body(62,.09,1),1.0,.0),(cut('WOODImpt_LargeWoodDrop_OS_01',1.2,oc),.9,.012),(cut(f'bfh1_wood_breaking_0{a}',1),.8,.015),(cut('bfh1_metal_hit_02',.4),.25,.03),(cut('bfh1_wood_falling_02',.8),.4,.42)),1.7)
for a in (1,3): out('brk.pot',lay(1.1,(cut(f'bfh1_rock_breaking_0{a}',.8),.7,0),(cut(f'impactPlate_heavy_00{a}',.5),1,0),(cut(f'bfh1_rock_falling_0{a}',.9),.5,.15)),1.1)
for a in (0,2): out('brk.box',lay(.5,(cut(f'impactSoft_heavy_00{a}',.4),1,0),(cut('cloth2',.4),.3,.03)),.5,.7)
IDX={}; L=[]; pos=0; G=int(.06*SR)
for k,v in C.items():
    for x in v: IDX.setdefault(k,[]).append([round(pos/SR,5),round(len(x)/SR,5)]); L+=[x,np.zeros(G)]; pos+=len(x)+G
    m=v[0]; w=int(.1*SR); e=np.sqrt(np.convolve(m**2,np.ones(w)/w,'valid').max()); F=np.abs(np.fft.rfft(m))**2; fr=np.fft.rfftfreq(len(m),1/SR); s=F.sum(); print(f'{k:10s} {len(v)} loud {20*np.log10(e):.1f} low {F[fr<200].sum()/s:.2f} mid {F[(fr>=200)&(fr<2500)].sum()/s:.2f} high {F[fr>=2500].sum()/s:.2f}')
sf.write('out_brk.wav',np.concatenate(L).astype(np.float32),SR,subtype='PCM_16'); subprocess.run(['ffmpeg','-y','-v','error','-i','out_brk.wav','-c:a','libvorbis','-q:a','5','brk.ogg'],check=True); json.dump(IDX,open('brk.json','w'),separators=(',',':')); print(os.path.getsize('brk.ogg')//1024,'KB'); print(json.dumps(IDX))
