"""The arm behind each left hand, worked out again: the hand stays exactly where it was recorded, the forearm follows its line, leans only as far as it must to keep the elbow below the picture, and no turn is left in the wrist.
python3 arms.py [ak m4 ...]: reads ue/vm_arms (the clips as they were), writes Content/Data/VM. Run it last: after bake.py and thumb.py, copy the fresh clips to ue/vm_arms first."""
import sys,shutil,os; sys.path.insert(0,'/home/claude/ue/anim')
from kit import *; from author import twist,fair
from scipy.ndimage import gaussian_filter1d
from scipy.spatial.transform import Rotation as Ro
SRC='/home/claude/ue/vm_arms/'; RIF='ak g3 m4 g36 awp r700'.split()
_,_,_,_,_,ib,mp=arm('T'); BD={b:np.linalg.inv(ib[i]) for i,b in enumerate(mp) if b>=0}
def bind(b): R=BD[b][:3,:3]; return Ro.from_matrix(R/np.linalg.norm(R,axis=0)).as_quat(),BD[b][:3,3]
def side(s):
    global SH,UP,FO,HA,QU,PU,QF,PF,QH,PH,A0,U0,DOWN,HOME
    SH,UP,FO,HA=[BI[s+n] for n in('Shoulder','Arm','ForeArm','Hand')]; (QU,PU),(QF,PF),(QH,PH)=bind(UP),bind(FO),bind(HA); A0=(PH-PF)/np.linalg.norm(PH-PF); U0=(PF-PU)/np.linalg.norm(PF-PU)
    m=1. if s=='Left' else -1.; DOWN=np.array([.22*m,-.42,.88]); DOWN/=np.linalg.norm(DOWN); HOME=np.array([-20.*m,14.,-40.])
KX=1/np.tan(np.radians(45.75)); DEEP=.80; side('Left')
def lean(W,hd,L):
    """degrees the forearm must lean from the hand's own line until the elbow is out of sight"""
    q=np.cross(hd,DOWN); q/=np.linalg.norm(q); top=np.degrees(np.arccos(np.clip(hd@DOWN,-1,1)))
    for a in np.arange(0,min(top,42)+.1,1.):
        E=W-qr(ax(q,a),hd)*L
        if E[1]>-6 or -E[2]/-E[1]*KX>DEEP or abs(E[0])/-E[1]*KX>1.25: return a
    return min(top,42.)
def redo(c,s='Left',least=0.):
    side(s); n=c.F; o=c.copy(); w=[world(c.sc,c.pos[f],c.rot[f]) for f in range(n)]; P0,Q0,_=w[0]; L=np.linalg.norm(P0[HA]-P0[FO]); LU=np.linalg.norm(P0[FO]-P0[UP])
    dh=[qm(Q[HA],qc(QH)) for _,Q,_ in w]; hd=np.array([qr(q,A0) for q in dh]); W=np.array([P[HA] for P,_,_ in w]); a=np.array([max(least,lean(W[f],hd[f],L)) for f in range(n)])
    if n>8: a=gaussian_filter1d(a,2.2,mode='nearest')
    for f,(P,Q,S) in enumerate(w):
        q=np.cross(hd[f],DOWN); sw=ax(q,a[f]) if np.linalg.norm(q)>1e-4 and a[f]>.01 else np.array([0,0,0,1.]); d=qr(sw,hd[f]); E=W[f]-d*L; body=qm(sw,dh[f]); qf=qm(body,QF)
        u=HOME-E; u/=np.linalg.norm(u); A=E+u*LU; qu=qm(qm(between(qr(body,U0),-u),body),QU)
        o.pos[f,UP]=qr(qc(Q[SH]),A-P[SH])/S[SH]; o.rot[f,UP]=qm(qc(Q[SH]),qu); o.rot[f,FO]=qm(qc(qu),qf); o.rot[f,HA]=qm(qc(qf),Q[HA])
    fair(o); e=0
    for f in range(0,n,3): P,Q,_=world(o.sc,o.pos[f],o.rot[f]); e=max(e,np.linalg.norm(P[HA]-W[f]),np.linalg.norm(P[FO]-(W[f]-0))*0)
    return o,a,e
import rack
RACK={('ak','reload'):[(46,53,59,71)],('ak','reloade'):[(46,53,59,71)],('ak','draw'):[(3,11,18,29)],('m4','reload'):[(54,64,72,86)],('m4','reloade'):[(54,64,72,86)]}
if __name__=='__main__':
    if not os.path.isdir(SRC): shutil.copytree(D,SRC)
    old=json.load(open(SRC+'index.json'))
    for k in sys.argv[1:] or RIF:
        shutil.copy(SRC+k+'.bin',D+k+'.bin'); IX[k]['clips']=old[k]['clips']; O=load(k); N={}
        for nm,c in O.items():
            for t in RACK.get((k,nm),()): getattr(rack,k)(c,*t)
            N[nm],a,e=redo(c); print(k,nm,'lean %.0f to %.0f, hand moved %.4f cm'%(a.min(),a.max(),e))
        save(k,N)
