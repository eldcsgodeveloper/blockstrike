"""Looking a gun over: raised, turned to one side, then the other. Both hands stay on it unless told to let go."""
from author import *
import pickle
import gzip
G=pickle.load(gzip.open(os.path.dirname(os.path.abspath(__file__))+'/gun0.pkl.gz')); MZ=json.load(open(UE+'BlockStrikeUE/Content/Data/muzzles.json'))
def look(k,rows,piv,left=None,spin=None,spin_ax=None,spin_c=None,loose=None):
    """rows: t, x,y,z, yaw,pitch,roll of the gun about piv. left: keys for the left hand on its own (cm, turn), with a first extra number 0 on the gun .. 1 free. spin: (t, degrees) about the trigger"""
    I=G[k]['idle']; R0=world(I.sc,I.pos[0],I.rot[0]); P0,Q0,_=R0; hr,hl=BI['RightHand'],BI['LeftHand']; piv=np.asarray(piv,'f8'); ky=Keys(rows); n=int(round(rows[-1][0]*30))+1; c=base(I,n); lk=Keys(left) if left else None; sp=Keys(spin) if spin else None; lo=Keys(loose) if loose else None
    for f in range(n):
        v=ky(f/30); q=eul(*v[3:6]); T=lambda p:piv+v[:3]+qr(q,p-piv)
        arm_to(c.sc,c.pos[f],c.rot[f],R0,'R',T(P0[hr]),qm(q,Q0[hr])); W,H=T(P0[hl]),qm(q,Q0[hl])
        if lk is not None:
            u=lk(f/30); fr=np.clip(u[0],0,1); W=W*(1-fr)+(P0[hl]+u[1:4])*fr; H=slerp(H,qm(eul(*u[4:7]),Q0[hl]),fr)
        arm_to(c.sc,c.pos[f],c.rot[f],R0,'L',W,H)
        if loose is not None:
            o=float(np.clip(lo(f/30)[0],0,1))
            for b in FO: c.rot[f,b]=slerp(I.rot[0,b],OPEN[b],o)
        for i in range(c.pp.shape[1]):
            pp,pr=I.pp[0,i],I.pr[0,i]
            if sp is not None: s=ax(spin_ax,sp(f/30)[0]); pp=spin_c+qr(s,pp-spin_c); pr=qm(s,pr)
            c.pp[f,i]=T(pp); c.pr[f,i]=qm(q,pr)
    return fair(c)
KR=pickle.load(gzip.open(os.path.dirname(os.path.abspath(__file__))+'/kar0.pkl.gz')); OPEN=KR['inspect'].rot[48]; FO=[BI[b] for b in BN if b.startswith(('RightHandMiddle','RightHandRing','RightHandPinky','RightHandThumb'))]
def rifle(k,far=0.,s=1.):
    I=G[k]['idle']; P0=world(I.sc,I.pos[0],I.rot[0])[0]; piv=P0[[BI['RightHand'],BI['LeftHand']]].mean(0)+[2,0,3]
    A=dict(L=(-7,-6-far,9,-44,-16,34),R=(-13,-15-far,8,50,-16,-30))
    L,R=A['L'],A['R']; w=lambda a,d:tuple(np.add(a,d))
    return look(k,[(0,0,0,0,0,0,0),(.16,.4,.5,-1.2,2,2,-3),(.62,)+L,(.85,)+w(L,(.4,0,-.5,-2,-1.5,3)),(1.75,)+w(L,(-.6,0,.6,3,2,-4)),(2.3,)+R,(2.55,)+w(R,(-.4,0,-.5,3,1.5,-5)),(3.45,)+w(R,(.5,0,.6,-3,-2,3)),(3.95,.6,-1,-1.5,-2,5,3),(4.12,0,.4,-.5,1,-1,-.6),(4.3,0,0,0,0,0,0)],piv)
O={k:rifle(k,far=f) for k,f in dict(ak=0,g3=3,m4=2,g36=0,awp=8,r700=8).items()}
def pistol():
    k='deagle'; I=G[k]['idle']; P0=world(I.sc,I.pos[0],I.rot[0])[0]; piv=P0[BI['RightHand']]+[0,-6,3]; q=I.pr[0,0]; sd=qr(q,np.array(MZ[k]['fp'][9:12])); c=P0[BI['RightHandIndex2']]*.45+P0[BI['RightHandIndex3']]*.55
    L=(-5,-3,9,-58,-14,24); w=lambda a,d:tuple(np.add(a,d))
    rows=[(0,0,0,0,0,0,0),(.14,.4,.6,-1.2,2,3,-3),(.5,)+L,(.72,)+w(L,(.4,0,-.4,-2,-2,3)),(1.4,)+w(L,(-.4,0,.5,3,2,-3)),(1.72,-3,-3,6,-8,-6,4),(2.5,-3,-3,6.4,-6,-8,2),(2.62,-2.8,-2.2,5,-4,4,2),(2.76,-3.2,-3,7,4,-16,-14),(3.0,-6,-6,9,46,-12,-34),(3.6,-5.6,-5.6,8.6,42,-10,-30),(4.0,.5,-.8,-1.4,-3,5,3),(4.14,0,.3,-.4,1,-1,0),(4.3,0,0,0,0,0,0)]
    left=[(0,0,0,0,0,0,0,0),(.2,.6,-4,3,-6,-10,10,10),(.45,1,-10,8,-16,-16,16,20),(3.7,1,-10,8,-16,-16,16,20),(3.95,1,-6,3,-9,-8,8,8),(4.2,0,0,0,0,0,0,0),(4.3,0,0,0,0,0,0,0)]
    return look(k,rows,piv,left,spin=[(0,0),(1.6,0),(1.75,-40),(2.45,-1020),(2.58,-1080),(4.3,-1080)],spin_ax=sd,spin_c=c,loose=[(0,0),(1.58,0),(1.74,1),(2.44,1),(2.6,0),(4.3,0)])
O['deagle']=pistol()
if __name__=='__main__':
    from PIL import Image
    fr=[0,10,18,30,52,60,70,85,103,118,124,128]; T=[]
    for k in sys.argv[1:] or ['ak']: sheet(k,O[k],fr if k!='deagle' else [0,8,16,30,42,50,54,57,60,63,66,70,75,80,85,95,108,116,122,128],'/tmp/q.jpg',W=400,H=225); T.append(Image.open('/tmp/q.jpg').copy())
    W=Image.new('RGB',(1600,sum(t.height for t in T))); H=0
    for t in T: W.paste(t,(0,H)); H+=t.height
    W.save('/tmp/o.jpg',quality=85)
