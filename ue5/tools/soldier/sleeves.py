"""First-person sleeves and gloves in the soldiers' own cloth: v_t_c.jpg, v_ct_c.jpg."""
import sys,glob,json,ctypes; sys.path.insert(0,'/home/claude/ue/soldier'); import ship as s, paint as p, numpy as np, cv2
O=s.O
def go(t,src,arm,who,cl,gl):
    f=lambda n:cv2.imread(glob.glob(s.U+'Import3/Textures/'+n+'*')[0])[...,::-1]; a=f(src).astype(np.float32); k=cv2.resize(f(arm),(2048,2048)).astype(np.float32); px=2048
    j,B=s.rd(s.U+f'Import10/Meshes/VM_{t}.glb'); q=j['meshes'][0]['primitives'][0]; A=q['attributes']; P=s.acc(j,B,A['POSITION'])*100; U=s.acc(j,B,A['TEXCOORD_0']); I=s.acc(j,B,q['indices']).reshape(-1,3).astype(int)
    X,ids=p.raster(px,U[I],P[I],np.arange(len(I))); M=(ids>=0).astype(np.uint8); Q=np.ascontiguousarray(X.reshape(-1,3)*np.float32(1))
    def fbm(sx,sz,o,r,sd): b=np.empty(px*px,np.float32); p.L_.fbm(p.fp(Q),p.fp(M),ctypes.c_long(px*px),*(ctypes.c_float(v) for v in(sx,sx,sz)),o,ctypes.c_float(r),sd,p.fp(b)); return b.reshape(px,px)
    from scipy.sparse import coo_matrix; from scipy.sparse.csgraph import connected_components
    _,wd=np.unique(P.round(3),axis=0,return_inverse=True); wd=wd.ravel(); F=wd[I]; n=wd.max()+1; _,lb=connected_components(coo_matrix((np.ones(len(F)*2),(np.r_[F[:,0],F[:,1]],np.r_[F[:,1],F[:,2]])),(n,n)),directed=False); lt=lb[F[:,0]]; ok=np.zeros(lb.max()+1,bool)
    for q_ in np.unique(lt):
        v=np.abs(P[np.unique(I[lt==q_])][:,0]); ok[q_]=v.min()<37 or v.max()<51.5
    print(t,'sleeve pieces',ok.sum(),'of',len(ok),'triangles',ok[lt].sum(),len(lt)); sl=np.where(ids>=0,ok[lt[np.maximum(ids,0)]],0).astype(np.float32); sl=cv2.dilate(sl,np.ones((3,3)))[...,None]; pal=p.PAL[who]; big,mid=fbm(14,14,4,.55,1),fbm(2.2,2.2,4,.55,2); c0,c1,wc=p.h(pal[cl][0]),p.h(pal[cl][1]),p.h(pal[cl][2]); u=np.clip((big-.35)/.3,0,1)[...,None]; c=c0*(1-u)+c1*u
    for i,(cc,sc,th,st) in enumerate(p.CAMO.get(who,{}).get(cl,[])): v=fbm(sc*1.1,sc*.7,5,.56,30+i); m=np.clip((v-th)/.014+.5,0,1)[...,None]; c=c*(1-m)+p.h(cc)*m
    c=c*(1+.10*(big-.5)+.18*(mid-.5))[...,None]; d=np.clip((mid-.52)*3,0,.3)[...,None]; c=c*(1-d)+wc*d
    L=a.mean(2); m=M>0; g=m&(sl[...,0]<.1); lum=L/max(1,np.median(L[m&(sl[...,0]>.9)])); lum=np.clip(cv2.GaussianBlur(lum,(0,0),1.5),.6,1.15) if not p.CAMO.get(who,{}).get(cl) else 1.0+0*L
    gg=a/a[g].mean(0)*p.h(pal[gl][0])*1.25; gg=np.clip(gg,0,255); out=gg*(1-sl)+c*lum[...,None]*sl; out=p.dilate(out.astype(np.float32),M,8); cv2.imwrite(O+f'Textures/v_{t.lower()}_c.jpg',out.clip(0,255).astype(np.uint8)[...,::-1],[cv2.IMWRITE_JPEG_QUALITY,94]); return out
if __name__=='__main__':
    T=[go('T','x_2de69626a2','x_b4b6f21504','t_a','cloC','glovK'),go('CT','x_7292f088d1','x_cb1ff0aad2','ct_a','cloA','glovT')]
    M=json.load(open(O+'manifest.json')); v=json.load(open(s.U+'Import3/vm.json'))['materials']
    for n,x in(('V_arms_arms_1','v_t_c'),('V_arms_arms_2','v_ct_c')): M['materials'][n]=dict(v[n],map=x)
    json.dump(M,open(O+'manifest.json','w')); cv2.imwrite('/tmp/o.jpg',np.hstack([cv2.resize(x.clip(0,255).astype(np.uint8),(1000,1000)) for x in T])[...,::-1])
