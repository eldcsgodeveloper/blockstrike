"""Grenades: held in a closed hand, spoon under the thumb. Keeps the recorded swing of the arm, changes the hand."""
from nadegrip import *
DEEP=0.
HOW=dict(he=(-1.6,8.7,1.5),flash=(-1.0,8.2,.5),nade=(-2.0,8.5,1.0)) # where the middle of the body is on its axis, how far out it lies, up the hand
def hold_(k):
    e,a,c=lathe(k); v,n=surf(k); x=(v-c)@a; out=v-c-np.outer(x,a); rho=np.linalg.norm(out,axis=1)
    if np.median(rho[x>np.percentile(x,85)])>np.median(rho[x<np.percentile(x,40)]): a=-a; x=-x # the fuze is the thin end
    s=SZ[k]; mid,fw,up=HOW[k]; xs=np.arange(x.min()+.3,x.max(),.4); r=np.array([np.percentile(rho[np.abs(x-b)<.35],62) for b in xs]); R0_=np.percentile(r,75); R_=R0_*s; bd=(x<xs[r>R0_*.8].max()-.6)&(x>xs[r>R0_*.8].min()+1); far=np.percentile(rho[bd],99.6); sp=out[bd&(rho>far-.12)].mean(0)
    th=np.radians(26); A=-ACR*np.cos(th)+FWD*np.sin(th); cen=FWD*fw+PAL*(1.42+DEEP+R_)-ACR*up; Dn=-FWD*.85+PAL*.55; q=m2q(frame(A,Dn-A*(Dn@A))@frame(a,sp-a*(sp@a)).T); o=c+a*mid; p=cen-qr(q,o)*s
    body=Round(cen,A,(xs-mid)*s,r*s); d=V_n(Dn-A*(Dn@A)); rot,PP=close(k,cen,A,d,thumb=cen+A*1.6+d*(R_+1.1)+PAL*.6,shape=([(p,q)],body)); return rot,PP
def V_n(x): return x/np.linalg.norm(x)
if __name__=='__main__':
    out={}; T=[]
    for k in ND: out[k]=hold_(k); show(k,*out[k],'/tmp/q.jpg'); T.append(np.asarray(Image.open('/tmp/q.jpg').resize((1200,525))))
    pickle.dump(out,open('nadegrips.pkl','wb')); Image.fromarray(np.vstack(T)).save('/tmp/o.jpg')
