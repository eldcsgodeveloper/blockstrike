"""How everybody else is seen holding a knife: the first-person grip (fingers and place of the handle) carried over to the soldiers' right hand -> BSKnives.inc. python3 tphold.py [picture]"""
import sys,os; pic=sys.argv[1:]; sys.argv=['x']
import kestrel as ks_; from kestrel import *   # brings kit, grip, blades, GR
import pickle; from geo import rd,meshes
kr,kp=pickle.load(open('kargrip.pkl','rb')); r,PP=pickle.load(open('kestrelgrip.pkl','rb')); G=dict(GR); G['karambit']=(kr,kp); G['kestrel']=(r,PP)
KN='karambit m9 butterfly flip stiletto bowie kestrel'.split(); Z='/home/claude/ue/ImportH/Meshes/'
FPm={}; TPm={}
for f in('Guns_0','Guns_1','Guns_kestrel'): FPm.update(meshes(Z+f+'.glb'))
for f in('Near_0','Near_1','Near_kestrel'): TPm.update(meshes(Z+f+'.glb'))
sys.path.insert(0,'/home/claude/ue/moves'); os.chdir('/home/claude/ue/moves'); import rig as RG_; from rig import Rig
so=Rig('CT'); O=pickle.load(open('/tmp/O.pkl','rb')); q0,h0=O['kidle']; P0,Q0=so.fk(q0,h0)
# both hands stretched the same way: how much bigger one is than the other
def span(P,ix): return np.mean([np.linalg.norm(P[ix['RightHand%s1'%f]]-P[ix['RightHand']]) for f in('Index','Middle','Ring','Pinky')])
a=span(P0[0],so.I)*100; b=span(world(I.sc,I.pos[0],I.rot[0])[0],BI); ratio=a/b; print('hand %.2f cm there, %.2f here, ratio %.3f'%(a,b,ratio))
def sw(q): q=np.asarray(q); return np.stack([-q[...,0],-q[...,2],-q[...,1],q[...,3]],-1) # Unreal's hand to the picture's, and back
OUT={}
for k in KN:
    rot,pp=G[k]; p,q=pp[0]; L=FPm['FP_%s_0'%k]; T=TPm['TP_'+k]
    # the same pieces in both files: find how the one lies to the other
    best=None
    for v,i,m in L:
        for w,j,n in T:
            if m==n and len(v)==len(w) and len(v)>30:
                X=np.c_[v,np.ones(len(v))]; A_f,*_=np.linalg.lstsq(X,w,rcond=None); e=np.abs(X@A_f-w).max()
                if best is None or (e,-len(v))<best[0]: best=((e,-len(v)),A_f)
    A_f=best[1]; M=A_f[:3].T; t=A_f[3]; s=np.cbrt(abs(np.linalg.det(M))); R=M/s; assert best[0][0]<.02 and np.linalg.det(R)>0,(k,best[0],np.linalg.det(M))
    c0,_,_,_=spec(k); there=M@c0+t; want=ratio*(qr(q,c0*SCALE[k])+p); H=q2m(q)@R.T; at=want-H@there; OUT[k]=(at,m2q(H),[rot[BI[n]] for n in ks_.BN if n.startswith('RightHand') and n!='RightHand']); print(k,'fit %.4f size there %.3f here %.3f'%(best[0][0],s,SCALE[k]*ratio),at.round(1))
FN_=[n for n in ks_.BN if n.startswith('RightHand') and n!='RightHand']
c=lambda v:', '.join('%.4ff'%x for x in v)
open('/home/claude/ue/BlockStrikeUE/Source/BlockStrike/BSKnives.inc','w').write('// made by tools/anim/tphold.py: how a soldier holds each knife. place and turn of the knife in the right hand, then the fingers\nstatic const TCHAR* KnifeFingers[] = { '+', '.join('TEXT("%s")'%n for n in FN_)+' };\nstruct FBSFist { float At[3]; float Turn[4]; float Fingers[%d][4]; };\nstatic const FBSFist Fists[] = {\n'%len(FN_)+''.join('\t{ { %s }, { %s }, { %s } }, // %s\n'%(c(a_),c(t_),', '.join('{ %s }'%c(f) for f in f_),k) for k,(a_,t_,f_) in OUT.items())+'};\n')
if pic:
    RG_.gun('ak'); rows=[]
    for k in KN:
        at,tn,fi=OUT[k]; Gm=[]
        for v,i,m in TPm['TP_'+k]:
            w=(qr(tn,v)+at)[:,[0,2,1]]/100; f=i.astype('i4'); n=np.zeros_like(w); g=np.cross(w[f[:,1]]-w[f[:,0]],w[f[:,2]]-w[f[:,0]]); [np.add.at(n,f[:,x],-g) for x in range(3)]; Gm.append((w,n/np.linalg.norm(n,axis=1,keepdims=True).clip(1e-12),f))
        RG_._g['TP_'+k]=Gm; row=[]
        for cl in('kidle','kj0'):
            q_,h_=O[cl]; q_=q_[:1].copy()
            for n,f in zip(FN_,fi):
                if n in so.I: q_[0,so.I[n]]=sw(f)
            P,Q=so.fk(q_,h_[:1])
            for y in((0,55,-60) if cl=='kidle' else (20,-60)): row.append(RG_.label(RG_.draw(so,P[0],Q[0],yaw=y,W=300,H=230,g=k,at=P[0][so.I['RightHand']],dist=1.1,ground=False),f'{k} {cl} {y}'))
        rows.append(row)
    RG_.sheet(rows,pic[0],300,230)
