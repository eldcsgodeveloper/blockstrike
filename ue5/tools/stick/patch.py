"""four places per gun for a sticker, on both sides: a grid laid onto the real surface, for the gun in the hands (FP_) and the one others see (TP_)"""
import bpy,pickle,json
from frame import *
P=load(); F=pickle.load(open('frames.pkl','rb')); mm=.0012
# where in the side view (pixels of the sheet), how wide in mm, turned by how much
ROW={}; y=0
SL=dict(ak=[(254,49,48,5),(400,69,43,5),(503,79,39,5),(92,64,70,3)],g3=[(300,350,40,4),(404,356,38,4),(575,334,40,4),(62,338,60,4)],m4=[(260,640,44,3),(334,622,47,3),(490,641,44,3),(768,612,31,3)],g36=[(262,810,46,5),(355,862,40,5),(476,832,44,5),(664,850,33,5)],awp=[(152,1124,62,3),(405,1102,47,3),(543,1098,43,3),(326,1141,38,3)],r700=[(88,1382,76,4),(226,1388,56,4),(395,1366,46,4),(556,1377,38,4)],deagle=[(118,1513,29,28),(176,1546,30,28),(86,1530,28,28),(58,1560,36,28)])
def simil(A,B):
    """B = s R A + t, mirrored if it must be"""
    a,b=A.mean(0),B.mean(0); U,S,Vt=np.linalg.svd((B-b).T@(A-a)/len(A)); R=U@Vt; s=S.sum()/((A-a)**2).sum(1).mean(); return s,R,b-s*R@a
OUT=[]; REP={}
for k in SL:
    V,T=tri(P['TP_'+k]); c,f,u,s,a0,a1,q0,q1=F[k]; H_=int((q1-q0)/mm)+20; ROW[k]=y; flip=k in('m4','awp')
    fp=[n for n in P if n.startswith(f'FP_{k}_')]; fp.sort()
    # the same pieces in both: by material and number of points
    tp={}; [tp.setdefault((m,len(v)),v) for m,v,i in P['TP_'+k]]; A=[];B=[]
    for m,v,i in P[fp[0]]:
        if (m,len(v)) in tp and sum(1 for x in P['TP_'+k] if (x[0],len(x[1]))==(m,len(v)))==1: A.append(tp[(m,len(v))]); B.append(v)
    sc,R,t=simil(np.concatenate(A),np.concatenate(B)); err=np.abs(sc*np.concatenate(A)@R.T+t-np.concatenate(B)).max(); print(k,'match',len(A),'scale',round(sc,4),'mirror',np.linalg.det(R)<0,'off by',err.round(4))
    trees={'TP_'+k:BVHTree.FromPolygons([tuple(v) for v in V],[tuple(x) for x in T.tolist()])}
    for n in fp: v,i=tri(P[n]); trees[n]=BVHTree.FromPolygons([tuple(x) for x in v],[tuple(x) for x in i.tolist()])
    for j,(px,py,w,rot) in enumerate(SL[k]):
        base=c+f*(a0-.01+px*mm)+u*(q1+.01-(py-y)*mm); U=-u if flip else u; ang=np.radians(rot)*(1 if not flip else 1)
        for space in('TP','FP'):
            Q=lambda p:p if space=='TP' else sc*R@p+t; D=lambda d:d if space=='TP' else R@d; k_=1 if space=='TP' else sc
            names=['TP_'+k] if space=='TP' else fp; best=None
            for n in names:
                VV,II,NN,UU=[],[],[],[]; ok=0
                for side in(1,-1):
                    nrm=D(s)*side; up=D(U); # turned with the gun's own line
                    fw=D(f); up=np.cos(ang)*up+np.sin(ang)*fw; up/=np.linalg.norm(up); nrm=nrm/np.linalg.norm(nrm); nrm-=up*(nrm@up); nrm/=np.linalg.norm(nrm); rt=np.cross(up,nrm); M=26; h=w*.0005*k_; pts=np.full((M+1,M+1,3),np.nan); ns=np.zeros((M+1,M+1,3))
                    for a in range(M+1):
                        for b in range(M+1):
                            o=Q(base)+rt*h*(2*b/M-1)+up*h*(1-2*a/M)+nrm*.12*k_; r=trees[n].ray_cast(mathutils.Vector(o),mathutils.Vector(-nrm),.24*k_)
                            if r[0] is None: continue
                            if space=='FP':   # another part lies over it
                                near=min((x[3] for x in (trees[m].ray_cast(mathutils.Vector(o),mathutils.Vector(-nrm),.24*k_) for m in names) if x[0] is not None),default=9)
                                if r[3]>near+.0008*k_: continue
                            q=np.array(r[1]); q*=np.sign(q@nrm) or 1
                            if q@nrm<.38: continue
                            pts[a,b]=np.array(r[0]); ns[a,b]=q
                    d=(pts-Q(base))@nrm; md=np.nanmedian(d) if np.isfinite(d).any() else 0; good=np.isfinite(d)&(np.abs(d-md)<.0075*k_); ok+=good.sum(); g0=len(VV); idx=np.full((M+1,M+1),-1)
                    for a in range(M+1):
                        for b in range(M+1):
                            if good[a,b]: idx[a,b]=len(VV); VV.append(pts[a,b]+nrm*.00045*k_); q=ns[a,b]*.75+nrm*.25; NN.append(q/np.linalg.norm(q)); UU.append((b/M,a/M))
                    for a in range(M):
                        for b in range(M):
                            q=[idx[a,b],idx[a+1,b],idx[a+1,b+1],idx[a,b+1]]
                            if min(q)<0: continue
                            z=[(np.array(VV[i])-Q(base))@nrm for i in q]
                            if max(z)-min(z)>.0028*k_: continue
                            II+=[q[0],q[1],q[2],q[0],q[2],q[3]]
                if best is None or len(II)>len(best[3]): best=(n,VV,NN,II,UU,ok)
            n,VV,NN,II,UU,ok=best; REP[f'{k} {j} {space}']=(n,round(len(II)/6/(2*26*26),2)); OUT.append([f'ST_{n}_{j}',[['M_St',{'POSITION':(np.array(VV,'f4'),False),'NORMAL':(np.array(NN,'f4'),False),'TEXCOORD_0':(np.array(UU,'f4'),False)},np.array(II)]]])
    y+=H_+6
write('Stickers_0.glb',OUT); json.dump([o[0] for o in OUT],open('stickmesh.json','w')); [print(a,b) for a,b in REP.items()]
