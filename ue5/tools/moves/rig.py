"""Our two soldiers offline: skeleton, clips, skinning, and a quick picture of any pose with the gun in his hand. glTF space: x his left, y up, z ahead, metres."""
import sys,struct,json,numpy as np,ctypes
sys.path.insert(0,'/home/claude/ue/anim'); sys.path.insert(0,'/home/claude/ue')
def qm(a,b):
    a=np.asarray(a,'f8'); b=np.asarray(b,'f8'); ax,ay,az,aw=np.moveaxis(a,-1,0); bx,by,bz,bw=np.moveaxis(b,-1,0)
    return np.stack([aw*bx+ax*bw+ay*bz-az*by,aw*by-ax*bz+ay*bw+az*bx,aw*bz+ax*by-ay*bx+az*bw,aw*bw-ax*bx-ay*by-az*bz],-1)
def qr(q,v): q=np.asarray(q,'f8'); v=np.asarray(v,'f8'); u=q[...,:3]; t=2*np.cross(u,v); return v+q[...,3:4]*t+np.cross(u,t)
def qc(q): return np.asarray(q)*np.array([-1,-1,-1,1.])
def qn(q): return q/np.linalg.norm(q,axis=-1,keepdims=True)
def ax(a,deg):
    a=np.asarray(a,'f8'); a=a/np.linalg.norm(a); h=np.radians(np.asarray(deg,'f8'))/2; return np.concatenate([a*np.sin(h)[...,None],np.cos(h)[...,None]],-1)
def between(a,b):
    a=a/np.linalg.norm(a,axis=-1,keepdims=True); b=b/np.linalg.norm(b,axis=-1,keepdims=True); a,b=np.broadcast_arrays(a,b); return qn(np.concatenate([np.cross(a,b),(1+(a*b).sum(-1))[...,None]+1e-9],-1))
def slerp(a,b,t):
    a=np.asarray(a,'f8'); b=np.asarray(b,'f8'); d=(a*b).sum(-1,keepdims=True); b=np.where(d<0,-b,b); d=np.abs(d).clip(0,1); th=np.arccos(d); s=np.sin(th); t=np.asarray(t,'f8'); t=t[...,None] if t.ndim else t
    return qn(np.where(s<1e-4,a*(1-t)+b*t,(np.sin((1-t)*th)*a+np.sin(t*th)*b)/np.maximum(s,1e-9)))
CTY={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4',5122:'<i2'}; NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def rd(f):
    b=open(f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); B=b[28+n:]
    def A(i):
        a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; d=np.dtype(CTY[a['componentType']]); k=NC[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); s=v.get('byteStride',0) or d.itemsize*k
        return np.lib.stride_tricks.as_strided(np.frombuffer(B,'u1',offset=o,count=s*(a['count']-1)+d.itemsize*k),(a['count'],d.itemsize*k),(s,1)).copy().view(d).reshape(a['count'],k)
    return j,A
class Rig:
    def __init__(s,t):
        s.t=t; j,A=rd(f'/home/claude/ue/export/{t}.glb'); jb,Ab=rd(f'/home/claude/ue/soldier/before/Soldier_{t}.glb'); nd=jb['nodes']; par={c:i for i,n in enumerate(nd) for c in n.get('children',[])}; sk=jb['skins'][0]['joints']
        order=[]; 
        def walk(i):
            if i in sk: order.append(i)
            for c in nd[i].get('children',[]): walk(c)
        for i in range(len(nd)):
            if i not in par: walk(i)
        s.N=[nd[i]['name'] for i in order]; s.I={n:i for i,n in enumerate(s.N)}; s.par=[s.I.get(nd[par[i]]['name'],-1) if i in par else -1 for i in order]
        s.T0=np.array([nd[i].get('translation',[0,0,0]) for i in order],'f8'); s.nodes=nd; s.jb=jb; s.Ab=Ab; s.clips={}
        jn=[nd[i]['name'] for i in sk]; ib=Ab(jb['skins'][0]['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype('f8'); G=np.linalg.inv(ib); s.ref_P=np.zeros((len(s.N),3)); s.ref_Q=np.zeros((len(s.N),4)); s.ref_Q[:,3]=1
        from scipy.spatial.transform import Rotation as Ro
        for k,n in enumerate(jn): m=G[k]; s.ref_P[s.I[n]]=m[:3,3]; s.ref_Q[s.I[n]]=Ro.from_matrix(m[:3,:3]/np.linalg.norm(m[:3,:3],axis=0)).as_quat()
        for a in jb['animations']:
            c={}; tm=0
            for ch in a['channels']:
                n=nd[ch['target']['node']]['name']; q=a['samplers'][ch['sampler']]; c[(n,ch['target']['path'])]=(Ab(q['input'])[:,0],Ab(q['output']).astype('f8')); tm=max(tm,c[(n,ch['target']['path'])][0][-1])
            s.clips[a['name']]=(c,tm)
        s.j=j; s.A=A; s.V=None
    def sample(s,name,fps=60):
        c,L=s.clips[name]; F=int(round(L*fps))+1; T=np.minimum(np.arange(F)/fps,L); q=np.zeros((F,len(s.N),4)); q[...,3]=1; hp=np.tile(s.T0[s.I['Hips']],(F,1))
        for i,n in enumerate(s.N):
            if (n,'rotation') in c:
                t,v=c[(n,'rotation')]; k=np.clip(np.searchsorted(t,T,'right')-1,0,max(0,len(t)-2)); k2=np.minimum(k+1,len(t)-1); u=np.where(k2>k,(T-t[k])/np.maximum(t[k2]-t[k],1e-6),0).clip(0,1); q[:,i]=slerp(v[k],v[k2],u)
            if n=='Hips' and (n,'translation') in c: t,v=c[(n,'translation')]; hp=np.stack([np.interp(T,t,v[:,d]) for d in range(3)],1)
        return q,hp
    def fk(s,q,hp):
        F=len(q); P=np.zeros((F,len(s.N),3)); Q=np.zeros((F,len(s.N),4))
        for i in range(len(s.N)):
            a=s.par[i]
            if a<0: P[:,i]=hp; Q[:,i]=q[:,i]
            else: P[:,i]=P[:,a]+qr(Q[:,a],np.broadcast_to(s.T0[i],(F,3))); Q[:,i]=qm(Q[:,a],q[:,i])
        return P,Q
    def local(s,Q):
        q=np.zeros_like(Q)
        for i in range(len(s.N)): a=s.par[i]; q[:,i]=Q[:,i] if a<0 else qm(qc(Q[:,a]),Q[:,i])
        return qn(q)
    # --- picture
    def mesh(s):
        if s.V is None:
            j,A=s.j,s.A; L=[]
            for n in j['nodes']:
                if 'mesh' not in n: continue
                sk=j['skins'][n['skin']]; jn=np.array([s.I[j['nodes'][i]['name']] for i in sk['joints']]); ib=A(sk['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1).astype('f8')
                for p in j['meshes'][n['mesh']]['primitives']:
                    a=p['attributes']; W=A(a['WEIGHTS_0']); W=W.astype('f8')/(255 if W.dtype==np.uint8 else 65535 if W.dtype==np.uint16 else 1); L.append((A(a['POSITION']).astype('f8'),A(a['NORMAL']).astype('f8'),A(p['indices']).reshape(-1,3).astype('i4'),A(a['JOINTS_0']).astype(int),W,ib,jn,j['materials'][p['material']]['name']))
            s.V=L
        return s.V
COL={'CT':(98,118,145),'T':(130,72,55)}
_g=None
def gun(k):
    global _g
    if _g is None: j,A=rd('/home/claude/ue/Import5/Meshes/Guns_0.glb'); _g={n['name']:[(A(p['attributes']['POSITION']).astype('f8'),A(p['attributes']['NORMAL']).astype('f8'),A(p['indices']).reshape(-1,3).astype('i4')) for p in j['meshes'][n['mesh']]['primitives']] for n in j['nodes'] if 'mesh' in n and n.get('name','').startswith('TP_')}
    return _g['TP_'+k]
R=ctypes.CDLL('/home/claude/ue/anim/ras.so')
def q2m(q): x,y,z,w=np.moveaxis(np.asarray(q),-1,0); return np.stack([np.stack([1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],-1),np.stack([2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],-1),np.stack([2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)],-1)],-2)
def draw(rig,P,Q,yaw=40,W=300,H=400,g='ak',at=None,dist=3.4,fov=38,ground=True,extra=()):
    """yaw: where the camera stands, degrees round from straight ahead toward his left"""
    T=[]
    for V,N,I,J,Wt,ib,jn,m in rig.mesh():
        M=np.zeros((len(jn),3,4)); r=q2m(Q[jn]); M[:,:3,:3]=r@ib[:,:3,:3]; M[:,:3,3]=np.einsum('nab,nb->na',r,ib[:,:3,3])+P[jn]; m4=np.einsum('vk,vkab->vab',Wt,M[J]); v=np.einsum('vab,vb->va',m4[:,:,:3],V)+m4[:,:,3]; n=np.einsum('vab,vb->va',m4[:,:,:3],N); T.append((v,n,I,np.array((205,150,120) if m=='Skin' else (60,58,55) if 'oot' in m or 'love' in m else COL[rig.t])))
    if g:
        h=rig.I['RightHand']
        for v,n,I in gun(g): T.append((qr(Q[h],v)+P[h],qr(Q[h],n),I,np.array((235,195,70))))
    T+=list(extra)
    c=np.array([P[rig.I['Hips']][0],.95,P[rig.I['Hips']][2]]) if at is None else np.asarray(at,'f8'); a=np.radians(yaw); d=np.array([np.sin(a),.12,np.cos(a)]); d/=np.linalg.norm(d); eye=c+d*dist; f=-d; r=np.cross(f,[0,1,0]); r/=np.linalg.norm(r); u=np.cross(r,f)
    if ground:
        gx=[]; gi=[]; 
        for i in range(-6,7):
            for k in range(-6,7):
                if (i+k)%2: continue
                o=len(gx); gx+=[[i*.5,0,k*.5],[i*.5+.5,0,k*.5],[i*.5+.5,0,k*.5+.5],[i*.5,0,k*.5+.5]]; gi+=[[o,o+1,o+2],[o,o+2,o+3]]
        T.append((np.array(gx),np.tile([0,1.,0],(len(gx),1)),np.array(gi,'i4'),np.array((92,96,100))))
    img=np.full((H,W,3),(44,50,57),'u1'); z=np.zeros((H,W),'f4'); K=H/2/np.tan(np.radians(fov/2)); L1=np.array([.5,.8,.35]); L1/=np.linalg.norm(L1)
    for v,n,I,col in T:
        w=v-eye; x,y,dd=w@r,w@u,w@f; iz=np.where(dd>.05,1/np.maximum(dd,.05),-1.); s=np.stack([W/2+x*K*iz,H/2-y*K*iz,iz],1).astype('f4'); b=.38+.72*(n@L1).clip(0,1)+.12*(n@-f).clip(0,1); cc=(b[:,None]*col).astype('f4'); I=np.ascontiguousarray(I,'i4')
        R.ras(s.ctypes.data_as(ctypes.c_void_p),cc.ctypes.data_as(ctypes.c_void_p),I.ctypes.data_as(ctypes.c_void_p),len(I),W,H,img.ctypes.data_as(ctypes.c_void_p),z.ctypes.data_as(ctypes.c_void_p))
    return img
def label(im,t):
    import cv2; im=im.copy(); cv2.putText(im,t,(5,14),0,.42,(255,255,255),1,cv2.LINE_AA); return im
def sheet(rows,path,W=300,H=400):
    import cv2; n=max(len(r) for r in rows); im=np.vstack([np.hstack(list(r)+[np.zeros((H,W,3),'u1')]*(n-len(r))) for r in rows]); cv2.imwrite(path,im[:,:,::-1],[1,86])
if __name__=='__main__':
    r=Rig('CT'); print(r.N[:12],len(r.N)); rows=[]
    for n in('idle','run','cidle','dieB'):
        q,hp=r.sample(n); P,Q=r.fk(q,hp); print(n,len(q),(P[0,r.I['LeftFoot']]).round(3)); rows.append([label(draw(r,P[int(k*(len(q)-1))],Q[int(k*(len(q)-1))]),f'{n} {k}') for k in(0,.25,.5,.75,1)])
    sheet(rows,'/tmp/s.jpg')
