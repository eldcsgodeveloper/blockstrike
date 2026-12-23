# weather loops from the same recordings as build.py: rain on a city street, and distant thunder. Writes wx.ogg and wx.json
import json, os, subprocess, sys
sys.argv=['x']
from build import *
x=st(oc('RAIN_CityRain_LOOP_01')); n=min(len(x),16*SR); x=x[:n]; k=int(1.5*SR); w=np.linspace(0,1,k)[:,None]; y=x[:-k].copy(); y[:k]=x[:k]*np.sqrt(w)+x[-k:]*np.sqrt(1-w)
y=eq(eq(y,110,2),6500,-3); y=limit(y*(.1/np.sqrt((y**2).mean())),.9); C={'amb.rain':[y]}
T=[]
for f in glob.glob('/tmp/snd/fs/*hunder*'):
    a=mono(rd(f)); i=int(np.argmax(np.abs(a)>np.abs(a).max()*.08)); a=a[i:i+int(7*SR)]; a=lp(hp(a,32),900); T.append(st(fade(norm(np.tanh(norm(a)*1.5),.8),.02,2.5)))
C['amb.thunder']=T; IDX={}; L=[]; pos=0; G=int(.06*SR)
for k,v in C.items():
    for a in v: IDX.setdefault(k,[]).append([round(pos/SR,5),round(len(a)/SR,5)]); L+=[a,np.zeros((G,2))]; pos+=len(a)+G
sf.write('out_wx.wav',np.concatenate(L).astype(np.float32),SR,subtype='PCM_16'); subprocess.run(['ffmpeg','-y','-v','error','-i','out_wx.wav','-c:a','libvorbis','-q:a','3','wx.ogg'],check=True); json.dump(IDX,open('wx.json','w'),separators=(',',':')); print(IDX,os.path.getsize('wx.ogg')//1024,'KB')
