"""Every take of every bank as wav, plus the few beeps the browser game makes itself."""
import json,subprocess,os,shutil,numpy as np,wave
s=open('/home/claude/blockstrike/dev/pc/public/index.html').read(); i=s.index('SNDX = ')+7; d,_=json.JSONDecoder().raw_decode(s[i:])
O='Import3/Sounds/'; shutil.rmtree(O,ignore_errors=True); os.makedirs(O); n=0
STEREO=('own','amb','music','case','ui','hand')
def cut(b,t,l,out,mono,af=None):
    subprocess.run(['ffmpeg','-v','error','-y','-ss',str(t),'-t',str(l),'-i',f'/home/claude/blockstrike/snd/{b}.ogg','-ar','48000','-c:a','pcm_s16le',*(['-ac','1'] if mono else []),*(['-af',af] if af else []),out],check=True)
for b,ks in d.items():
    for k,v in ks.items():
        for q,(t,l) in enumerate(v): cut(b,t,l,O+f"{k.replace('.','_')}_{q}.wav",not k.startswith(STEREO)); n+=1
def take(k): return next((b,d[b][k]) for b in d if k in d[b])
b,v=take('big.boom'); cut(b,*v[0],O+'big_he_0.wav',True,'asetrate=48000*1.55,aresample=48000')
b,v=take('blade.swish'); [cut(b,*x,O+f'nade_toss_{i}.wav',True,'asetrate=48000*0.85,aresample=48000') for i,x in enumerate(v)]
b,v=take('imp.bounce'); [cut(b,*x,O+f'nade_bounce_{i}.wav',True) for i,x in enumerate(v)]
b,v=take('big.smoke'); cut(b,*v[0],O+'nade_smoke_0.wav',True)
SR=48000
def piezo(f,dur):
    t=np.arange(int(SR*(dur+.04)))/SR; x=np.sign(np.sin(2*np.pi*f*t)); X=np.fft.rfft(x); F=np.fft.rfftfreq(len(x),1/SR); X*=1/np.sqrt(1+(25*(F/(f*1.02)-f*1.02/np.maximum(F,1))**2)); x=np.fft.irfft(X,len(x)); return x*np.minimum(1,t/.0015)*np.where(t<dur,1,np.exp(-(t-dur)/.006))
def save(n,x): w=wave.open(O+n+'_0.wav','wb'); w.setparams((1,2,SR,0,'NONE','')); w.writeframes((np.clip(x/abs(x).max()*.5,-1,1)*32767).astype('<i2').tobytes()); w.close()
save('ui_beep',piezo(2850,.045)); save('bomb_beep',piezo(3100,.05)); z=np.zeros(int(SR*1.05)); p=piezo(2850,.03)
for i in range(13): a=int(i*.075*SR); z[a:a+len(p)]+=p
save('big_armed',z); print(n,'sounds',len(os.listdir(O)))
