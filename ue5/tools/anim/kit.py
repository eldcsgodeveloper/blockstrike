"""Workbench for first-person moves. All in the space the hands were recorded in: x right, -y ahead, z up, cm."""
import json,struct,numpy as np,ctypes,sys,os
sys.path.insert(0,'/home/claude/ue'); from geo import meshes,rd
UE='/home/claude/ue/'; D=UE+'BlockStrikeUE/Content/Data/VM/'; IX=json.load(open(D+'index.json')); BN=IX['bones']; PA=IX['parent']; NB=len(BN); BI={b:i for i,b in enumerate(BN)}
def qm(a,b): # hamilton, xyzw
    ax,ay,az,aw=np.moveaxis(np.asarray(a,'f8'),-1,0); bx,by,bz,bw=np.moveaxis(np.asarray(b,'f8'),-1,0)
    return np.stack([aw*bx+ax*bw+ay*bz-az*by,aw*by-ax*bz+ay*bw+az*bx,aw*bz+ax*by-ay*bx+az*bw,aw*bw-ax*bx-ay*by-az*bz],-1)
def qr(q,v): q=np.asarray(q,'f8'); v=np.asarray(v,'f8'); u=q[...,:3]; t=2*np.cross(u,v); return v+q[...,3:4]*t+np.cross(u,t)
def qc(q): return np.asarray(q)*[-1,-1,-1,1]
def ax(a,deg): a=np.asarray(a,'f8'); a=a/np.linalg.norm(a); h=np.radians(deg)/2; return np.r_[a*np.sin(h),np.cos(h)]
def qn(q): return q/np.linalg.norm(q,axis=-1,keepdims=True)
def between(a,b):
    a=a/np.linalg.norm(a); b=b/np.linalg.norm(b); w=1+a@b
    if w<1e-6: p=np.cross(a,[1,0,0]); p=p if np.linalg.norm(p)>1e-3 else np.cross(a,[0,1,0]); return np.r_[p/np.linalg.norm(p),0]
    return qn(np.r_[np.cross(a,b),w])
def slerp(a,b,t):
    a=np.asarray(a,'f8'); b=np.asarray(b,'f8'); d=(a*b).sum(-1,keepdims=True); b=np.where(d<0,-b,b); d=np.abs(d).clip(0,1); th=np.arccos(d); s=np.sin(th); t=np.asarray(t)[...,None] if np.ndim(t) else t
    return qn(np.where(s<1e-4,a*(1-t)+b*t,(np.sin((1-t)*th)*a+np.sin(t*th)*b)/np.maximum(s,1e-9)))
class Clip: # scale NB,3; pos F,NB,3; rot F,NB,4; pp F,NP,3; pr F,NP,4; pv F,NP
    def copy(s): c=Clip(); [setattr(c,k,getattr(s,k).copy()) for k in('sc','pos','rot','pp','pr','pv')]; return c
    F=property(lambda s:len(s.pos))
def load(k):
    raw=np.fromfile(D+k+'.bin','<f4'); e=IX[k]; n=len(e['parts']); O={}
    for nm,a in e['clips'].items():
        o,f=int(a[0])//4,int(a[1]); c=Clip(); c.sc=raw[o:o+NB*3].reshape(NB,3).astype('f8'); o+=NB*3; q=raw[o:o+f*NB*7].reshape(f,NB,7).astype('f8'); o+=f*NB*7; p=raw[o:o+f*n*8].reshape(f,n,8).astype('f8'); c.pos=q[...,:3].copy(); c.rot=qn(q[...,3:]); c.pp=p[...,:3].copy(); c.pr=qn(p[...,3:7]); c.pv=p[...,7].copy(); O[nm]=c
    return O
def save(k,O):
    b=bytearray(); C={}
    for nm,c in O.items():
        C[nm]=[len(b),c.F]; b+=c.sc.astype('<f4').tobytes()+np.concatenate([c.pos,c.rot],-1).astype('<f4').tobytes()+np.concatenate([c.pp,c.pr,c.pv[...,None]],-1).astype('<f4').tobytes()
    open(D+k+'.bin','wb').write(bytes(b)); IX[k]['clips']=C; json.dump(IX,open(D+'index.json','w'))
def world(sc,pos,rot):
    P=np.zeros((NB,3)); Q=np.zeros((NB,4)); S=np.ones((NB,3))
    for i in range(NB):
        a=PA[i]
        if a<0: P[i],Q[i],S[i]=pos[i],rot[i],sc[i]
        else: P[i]=P[a]+qr(Q[a],S[a]*pos[i]); Q[i]=qm(Q[a],rot[i]); S[i]=S[a]*sc[i]
    return P,Q,S
_arm={}
def arm(side):
    if side not in _arm:
        j,A=rd(UE+f'Import10/Meshes/VM_{side}.glb'); p=j['meshes'][0]['primitives'][0]; at=p['attributes']; sk=j['skins'][0]; ib=A(sk['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype('f8'); S=np.diag([100,100,100,1.])[:,[0,2,1,3]]; ib=np.array([S@m@np.linalg.inv(S) for m in ib]); nm=[j['nodes'][i]['name'] for i in sk['joints']]
        V=A(at['POSITION'])[:,[0,2,1]].astype('f8')*100; N=A(at['NORMAL'])[:,[0,2,1]].astype('f8'); _arm[side]=(V,N,A(p['indices']).reshape(-1,3).astype('i4'),A(at['JOINTS_0']).astype(int),A(at['WEIGHTS_0']).astype('f8'),ib,[BI.get(n,-1) for n in nm])
    return _arm[side]
def q2m(q): x,y,z,w=q; return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
def skin(side,P,Q,S):
    V,N,I,J,W,ib,mp=arm(side); M=np.zeros((len(mp),4,4))
    for i,b in enumerate(mp):
        T=np.eye(4)
        if b>=0: T[:3,:3]=q2m(Q[b])*S[b]; T[:3,3]=P[b]
        M[i]=T@ib[i]
    m=np.einsum('vk,vkab->vab',W,M[J]); v=np.einsum('vab,vb->va',m[:,:3,:3],V)+m[:,:3,3]; n=np.einsum('vab,vb->va',m[:,:3,:3],N); return v,n/np.linalg.norm(n,axis=1,keepdims=True).clip(1e-9),I
_gm=None
def gun(k):
    global _gm
    if _gm is None: _gm=meshes(UE+'Import3/Meshes/Guns_0.glb')
    out=[]
    for p in IX[k]['parts']:
        L=[]
        for v,i,m in _gm[p]:
            v=v.astype('f8'); f=i.astype('i4'); n=np.zeros_like(v); g=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]]); [np.add.at(n,f[:,c],g) for c in range(3)]
            col=np.array([150,95,55] if 'wood' in m.lower() else [205,205,215] if any(w in m.lower() for w in('blade','fin','steel')) else [70,72,78]); L.append((v,n/np.linalg.norm(n,axis=1,keepdims=True).clip(1e-12),f,col))
        out.append(L)
    return out
R=ctypes.CDLL(UE+'anim/ras.so')
def draw(k,c,f,side='T',W=640,H=360,view=None,fov=91.5):
    """one frame as the game shows it"""
    P,Q,S=world(c.sc,c.pos[f],c.rot[f]); v,n,I=skin(side,P,Q,S); T=[(v,n,I,np.array([122,118,92]))]
    for i,L in enumerate(gun(k)):
        if c.pv[f,i]>.5:
            for gv,gn,gf,col in L: T.append((qr(c.pr[f,i],gv)+c.pp[f,i],qr(c.pr[f,i],gn),gf,col))
    img=np.full((H,W,3),(58,66,74),'u1'); z=np.zeros((H,W),'f4'); K=W/2/np.tan(np.radians(fov/2)); L1=np.array([-.5,.45,.75]); L1/=np.linalg.norm(L1); L2=np.array([.8,.4,.1]); L2/=np.linalg.norm(L2)
    for v,n,I,col in T:
        if view is not None: v=qr(view[0],v)+view[1]; n=qr(view[0],n)
        d=-v[:,1]; iz=np.where(d>2,1/np.maximum(d,2),-1.); s=np.stack([W/2+v[:,0]*K*iz,H/2-v[:,2]*K*iz,iz],1).astype('f4'); nn=np.where(((n*v).sum(1)>0)[:,None],-n,n); b=.32+.62*np.abs(nn@L1).clip(0,1)*(nn@L1>0)+.25*(nn@L2).clip(0,1); cc=(b[:,None]*col).astype('f4'); I=np.ascontiguousarray(I,'i4')
        R.ras(s.ctypes.data_as(ctypes.c_void_p),cc.ctypes.data_as(ctypes.c_void_p),I.ctypes.data_as(ctypes.c_void_p),len(I),W,H,img.ctypes.data_as(ctypes.c_void_p),z.ctypes.data_as(ctypes.c_void_p))
    return img
def sheet(k,c,frames,path,cols=4,side='T',W=480,H=270):
    from PIL import Image,ImageDraw
    n=len(frames); r=(n+cols-1)//cols; im=Image.new('RGB',(W*cols,H*r))
    for i,f in enumerate(frames): t=Image.fromarray(draw(k,c,f,side,W,H)); ImageDraw.Draw(t).text((6,4),f'{f} {f/30:.2f}s',fill=(255,255,0)); im.paste(t,(i%cols*W,i//cols*H))
    im.save(path,quality=88)
