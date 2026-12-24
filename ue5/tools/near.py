"""TP_ meshes at full detail: the first-person geometry moved into the frame of the far-away models (hand held). -> Import9"""
import json,struct,numpy as np,sys
def glb(f):
    d=open(f,'rb').read(); n=struct.unpack('<I',d[12:16])[0]; j=json.loads(d[20:20+n]); b=d[28+n:]; out=[]
    T={5120:'i1',5121:'u1',5122:'<i2',5123:'<u2',5125:'<u4',5126:'<f4'}; S={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}
    def acc(i):
        a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; t=np.dtype(T[a['componentType']]); k=S[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); st=v.get('byteStride') or t.itemsize*k
        return np.ndarray((a['count'],k),t,b,o,(st,t.itemsize)).astype('f8')*(1/np.iinfo(t).max if a.get('normalized') else 1)
    def mat(q):
        if 'matrix' in q: return np.array(q['matrix'],'f8').reshape(4,4).T
        M=np.eye(4); x,y,z,w=q.get('rotation',[0,0,0,1]); R=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]]); M[:3,:3]=R*np.array(q.get('scale',[1,1,1])); M[:3,3]=q.get('translation',[0,0,0]); return M
    def walk(i,P):
        q=j['nodes'][i]; M=P@mat(q)
        if 'mesh' in q:
            for p in j['meshes'][q['mesh']]['primitives']: v=acc(p['attributes']['POSITION']); out.append((q.get('name'),v@M[:3,:3].T+M[:3,3]))
        for c in q.get('children',[]): walk(c,M)
    for r in j['scenes'][0]['nodes']: walk(r,np.eye(4))
    return out
def fit(X,Y): H=np.c_[X,np.ones(len(X))]; A,*_=np.linalg.lstsq(H,Y,rcond=None); e=np.abs(H@A-Y).max(); return A,e
if __name__=='__main__':
    import base64
    for k in 'ak g3 m4 g36 awp r700 deagle karambit m9 butterfly flip stiletto bowie'.split():
        pre='/home/claude/blockstrike/guns/'+('' if k in 'ak g3 m4 g36 awp r700 deagle'.split() else 'k_')+k
        N=glb(pre+'.glb'); F=glb(pre+'_far.glb'); J=json.load(open(f'export/vm/{k}.json'))['rigid']; T=json.load(open(f'export/vm/tp_{k}.json'))
        P=lambda r: np.frombuffer(base64.b64decode(r['p']),'<f4').reshape(-1,3).astype('f8')
        for nm,G,D in (('near',N,J),('far',F,T)):
            r=[]
            for i,d in enumerate(D):
                p=P(d)
                for n,v in G:
                    if len(v)==len(p) and len(p)>8:
                        A,e=fit(v,p); r.append((i,n,len(p),round(e*1000,3),round(float(np.linalg.det(A[:3])),4),A[3].round(3).tolist()))
            print(k,nm,len(G),len(D),r)
