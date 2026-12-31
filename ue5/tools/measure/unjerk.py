"""Takes single-frame flips out of the first-person moves, without moving a hand: a forearm that spins round its own axis is slowed down and the wrist takes up the difference; a thumb that goes the long way round goes the short way."""
import numpy as np,json,shutil,os
import smooth as S
from scipy.ndimage import gaussian_filter1d
B='/tmp/VM_before/'
def mul(a,b): x1,y1,z1,w1=np.moveaxis(a,-1,0); x2,y2,z2,w2=np.moveaxis(b,-1,0); return np.stack([w1*x2+x1*w2+y1*z2-z1*y2,w1*y2-x1*z2+y1*w2+z1*x2,w1*z2+x1*y2-y1*x2+z1*w2,w1*w2-x1*x2-y1*y2-z1*z2],-1)
inv=lambda q:q*np.array([-1,-1,-1,1.])
def aa(ax,an): return np.concatenate([ax*np.sin(an/2)[:,None],np.cos(an/2)[:,None]],1)
def cont(q):
    q=q.copy()
    for i in range(1,len(q)):
        if (q[i]*q[i-1]).sum()<0: q[i]*=-1
    return q
def slerp(a,b,t):
    d=(a*b).sum(); b=b if d>0 else -b; d=min(1,abs(d)); th=np.arccos(d); return a if th<1e-5 else (np.sin((1-t)*th)*a+np.sin(t*th)*b)/np.sin(th)
def twist(b,arm,hand,sig):
    "b: frames x bones x 7. The arm's own spin, smoothed; the hand stays where it is"
    A=S.nq(b[:,arm,3:]); H=S.nq(b[:,hand,3:]); ax=b[:,hand,:3]; ax=ax/np.linalg.norm(ax,axis=1,keepdims=True); r=np.zeros(len(b))
    for i in range(1,len(b)): # how far it has spun since the frame before, about its own length
        d=mul(inv(A[i-1:i]),A[i:i+1])[0]; r[i]=2*np.arctan2((d[:3]*ax[i]).sum(),d[3]); r[i]=(r[i]+np.pi)%(2*np.pi)-np.pi
    s=np.cumsum(r); w=np.pad(s,12,mode='edge'); g=gaussian_filter1d(w,sig)[12:-12]; hot=np.convolve(np.abs(r)>np.radians(9),np.ones(9),'same')>0; k=gaussian_filter1d(hot.astype(float),2.); k[0]=k[-1]=0; e=(g-s)*np.clip(k*1.3,0,1); q=aa(ax,e)
    b[:,arm,3:]=mul(A,q); b[:,hand,3:]=mul(inv(q),H); return np.degrees(np.abs(r).max()),np.degrees(np.abs(np.diff(s+e)).max())
def short(b,bone,lim,pad):
    q=cont(S.nq(b[:,bone,3:])); st=S.ang(q[:-1],q[1:]); h=np.where(st>lim)[0]; was=st.max()
    while len(h):
        i=h[0]; j=i
        while j+1<len(st) and st[j+1:j+4].max(initial=0)>lim: j+=1
        a,z=max(0,i-pad),min(len(q)-1,j+1+pad); qa,qz=q[a].copy(),q[z].copy()
        for f in range(a+1,z): t=(f-a)/(z-a); q[f]=slerp(qa,qz,t*t*(3-2*t))
        q=cont(q); h=h[h>=z]
    b[:,bone,3:]=q; return was,S.ang(q[:-1],q[1:]).max()
if __name__=='__main__':
    if not os.path.isdir(B): shutil.copytree(S.D,B)
    n=S.BN.index
    JOB={'deagle':[('draw','s','LeftHandThumb1'),('reload','s','LeftHandThumb1'),('reloade','s','LeftHandThumb1')],
         'awp':[(c,'t','Right') for c in('fire','reload','reloade','inspect','draw')],'r700':[(c,'t','Right') for c in('fire','reload','reloade','inspect')]+[(c,'s','RightHand') for c in('reload','reloade')],
         'm4':[('inspect','t','Right')],'g36':[('inspect','t','Right')]}
    for k,L in JOB.items():
        raw=bytearray(open(B+k+'.bin','rb').read()); Np=len(S.J[k]['parts'])
        for c,how,bone in L:
            at,fr=S.J[k]['clips'][c][:2]; o=at+S.Nb*12; b=np.frombuffer(bytes(raw[o:o+fr*S.Nb*28]),'<f4').reshape(fr,S.Nb,7).astype(float)
            r=twist(b,n(bone+'ForeArm'),n(bone+'Hand'),2.6) if how=='t' else short(b,n(bone),14 if bone!='RightHand' else 12,3); raw[o:o+fr*S.Nb*28]=b.astype('<f4').tobytes(); print(k,c,bone,'fastest turn %.0f > %.0f deg a frame'%r)
        open(S.D+k+'.bin','wb').write(raw)
