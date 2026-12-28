"""The kestrel: a talon held in the closed fist with the blade out by the little finger, towards the floor.  python3 kestrel.py grip | pics <clip> | bake"""
import sys; ARG=sys.argv[1:]; sys.argv=sys.argv[:1]
import kit
from kit import *
KS='kestrel'; IX.setdefault(KS,dict(parts=['FP_kestrel_0'],clips={}))
_old=kit.gun; NEWG=meshes(UE+'ImportH/Meshes/Guns_kestrel.glb')['FP_kestrel_0']; _have={}
def gun2(k):
    if k!=KS: return _old(k)
    if k not in _have:
        L=[]
        for v,i,m in NEWG:
            v=v.astype('f8'); f=i.astype('i4'); n=np.zeros_like(v); g_=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]]); [np.add.at(n,f[:,c],g_) for c in range(3)]
            L.append((v,n/np.linalg.norm(n,axis=1,keepdims=True).clip(1e-12),f,np.array([205,205,215] if 'fin' in m else [90,92,98])))
        _have[k]=[L]
    return _have[k]
kit.gun=gun2
import pickle
import grip; from grip import *
grip.gun=gun2
grip.PRE[KS]={'idle':PRE['m9']['idle'].copy()}; SCALE[KS]=.78
M_=np.array(json.load(open(UE+'anim/kestrel_frame.json'))); unit=1. # workshop millimetres (x across, y up, z = -along) to the part's own space
_P=lambda u,v,x=0.:(M_[:3,:3]@np.array([-x*0-0*x,v,-u])+M_[:3,3])[[0,2,1]]*100
def V(a): a=np.asarray(a,'f8'); return a/np.linalg.norm(a)
A0,E0=V(_P(100,0)-_P(0,0)),V(_P(0,-10)-_P(0,0)); GL=9.6
SPEC[KS]=(_P(62,.8),A0,E0,GL)
import blades; from blades import move as _m,GR,SET,RG
A_=V(ACR*np.cos(np.radians(8))-FWD*np.sin(np.radians(8))); E_=V(FWD-A_*(FWD@A_)); CEN=FWD*7.7+PAL*2.9-ACR*.2
SET[KS]=dict(cen=CEN,axis=A_,edge=FWD)
def grip_():
    top=CEN-A_*5.6 # the pommel, by the thumb
    return close(KS,CEN,A_,FWD,thumb=top+PAL*.9+FWD*.4)
if ARG and ARG[0]=='grip':
    import t1; r,PP=grip_(); pickle.dump((r,PP),open('kestrelgrip.pkl','wb')); t1.show(KS,r,PP,'/tmp/o.jpg')
if __name__=='__main__' and ARG and ARG[0]!='grip':
    r,PP=pickle.load(open(UE+'anim/kestrelgrip.pkl','rb')); GR[KS]=(r,PP)
    # the shared mover, told where this grip's point and edge look
    F1=frame(A_,E_); N1=np.cross(A_,E_); blades.F0=F1; blades.N_=N1; blades.A_=A_; blades.E_=E_
    blades.RG=(10.5,-37.,-8.5); blades.RA=(-.52,-.42,-.74); blades.RE=(-.6,-.45,.66)
    def opened(k):
        q=r.copy(); finger(q,'Index',(16,26,16),-5)
        for f,b,s in(('Middle',(18,30,18),0),('Ring',(24,34,20),4),('Pinky',(26,34,20),10)): finger(q,f,b,s)
        for t in TH: q[t]=slerp(r[t],OP[t],.75)
        return q
    blades.opened=opened; kit.gun=t1gs=lambda k: [[(v*SCALE[k],n,f,c) for v,n,f,c in L_] for L_ in gun2(k)]
    M=lambda keys,F=None:_m(KS,keys,F)
    exec(open(UE+'anim/kestrel_moves.py').read())
    if ARG[0]=='bake':
        IX[KS]['scale']=SCALE[KS]; save(KS,O); print({a:b[1] for a,b in IX[KS]['clips'].items()})
    else:
        for nm in ARG[1:]:
            c=O[nm]; n=min(c.F,20) if nm!='inspect' else 24; sheet(KS,c,[int(round(i)) for i in np.linspace(0,c.F-1,n)],f'/tmp/{nm}.jpg',cols=5 if nm!='inspect' else 6,W=400,H=225)
