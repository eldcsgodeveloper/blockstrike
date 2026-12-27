from grip import *
def relp(c,f,i,j):
    r=qm(qc(c.pr[f,i]),c.pr[f,j]); return qr(qc(c.pr[f,i]),c.pp[f,j]-c.pp[f,i]),r
def fit(k,i,j):
    M=[];B=[];AX=[];idle=relp(PRE[k]['idle'],0,i,j); A=[]
    for nm in('draw','inspect'):
        c=PRE[k][nm]
        for f in range(c.F):
            p,q=relp(c,f,i,j); d=qm(q,qc(idle[1])); d=d if d[3]>0 else -d; an=2*np.arctan2(np.linalg.norm(d[:3]),d[3]); A.append((nm,f,np.degrees(an),d[:3]/max(1e-9,np.linalg.norm(d[:3]))))
            if an>.2: M.append(np.eye(3)-q2m(d)); B.append(p-q2m(d)@idle[0]); AX.append(d[:3]/np.linalg.norm(d[:3]))
    C,res,*_=np.linalg.lstsq(np.concatenate(M),np.concatenate(B),rcond=None); u=AX[0]
    for a in AX: u=u+a*np.sign(a@u)
    u/=np.linalg.norm(u); return C,u,[(n,f,round(a*np.sign(x@u))) for n,f,a,x in A],res
if __name__=='__main__':
    for k,i,j in(('butterfly',1,0),('butterfly',1,2),('butterfly',0,1),('flip',0,1),('stiletto',0,1),('flip',1,0)):
        C,u,A,res=fit(k,i,j); s=spec(k); print(k,i,j,'pivot',C.round(2),'axis',u.round(3),res.round(3)); print('  draw',[a for n,f,a in A if n=='draw']); print('  insp',[a for n,f,a in A if n=='inspect'][::3])
    for k in('butterfly','flip','stiletto'): print(k,'spec',[np.round(x,2) for x in spec(k)]); [print('  part',i,np.concatenate([g[0] for g in L_]).min(0).round(1),np.concatenate([g[0] for g in L_]).max(0).round(1)) for i,L_ in enumerate(gun(k))]
