"""changes to the shells of the maps: ragged ivy, round posts, a lower skyline; and the two new props"""
import json,struct,sys,os,numpy as np
CT={'f4':5126,'u4':5125,'u2':5123,'u1':5121}; N={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}; TY={1:'SCALAR',2:'VEC2',3:'VEC3',4:'VEC4'}; I2='/home/claude/ue/Import2/Meshes/'
def read(f):
    b=open(f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; g=json.loads(b[20:20+n]); B=b[28+n:]; out=[]
    def acc(i):
        a=g['accessors'][i]; v=g['bufferViews'][a['bufferView']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); t={5126:'f4',5125:'u4',5123:'u2',5121:'u1'}[a['componentType']]; c=N[a['type']]; st=v.get('byteStride'); w=c*np.dtype(t).itemsize
        if st and st!=w: r=np.frombuffer(B,'u1',a['count']*st-(st-w),o); r=np.stack([r[k*st:k*st+w] for k in range(a['count'])]).tobytes(); return np.frombuffer(r,t).reshape(-1,c).copy(),a.get('normalized',False)
        return np.frombuffer(B,t,a['count']*c,o).reshape(-1,c).copy(),a.get('normalized',False)
    for m in g['meshes']: out.append([m['name'],[[g['materials'][p['material']]['name'],{k:acc(v) for k,v in p['attributes'].items()},acc(p['indices'])[0].ravel() if 'indices' in p else np.arange(g['accessors'][p['attributes']['POSITION']]['count'])] for p in m['primitives']]])
    return out,g
def write(f,ms):
    B=bytearray(); g=dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[])],nodes=[],meshes=[],materials=[],accessors=[],bufferViews=[]); mi={}
    def put(a,nm=False,tgt=34962):
        t=[k for k in CT if np.dtype(k)==a.dtype][0]; a2=a if a.ndim==2 else a[:,None]
        while len(B)%4: B.append(0)
        g['bufferViews'].append(dict(buffer=0,byteOffset=len(B),byteLength=a.nbytes,target=tgt)); B.extend(a.tobytes()); d=dict(bufferView=len(g['bufferViews'])-1,componentType=CT[t],count=len(a),type=TY[a2.shape[1]])
        if nm: d['normalized']=True
        if tgt==34962 and a2.shape[1]==3 and t=='f4': d['min']=a2.min(0).tolist(); d['max']=a2.max(0).tolist()
        g['accessors'].append(d); return len(g['accessors'])-1
    for n,P in ms:
        L=[]
        for m,A,I in P:
            if not len(I): continue
            if m not in mi: mi[m]=len(mi); g['materials'].append(dict(name=m,pbrMetallicRoughness=dict()))
            L.append(dict(attributes={k:put(a,q) for k,(a,q) in A.items()},indices=put(I.astype('u4'),tgt=34963),material=mi[m]))
        if L: g['meshes'].append(dict(name=n,primitives=L)); g['nodes'].append(dict(name=n,mesh=len(g['meshes'])-1)); g['scenes'][0]['nodes'].append(len(g['nodes'])-1)
    while len(B)%4: B.append(0)
    g['buffers']=[dict(byteLength=len(B))]; j=json.dumps(g,separators=(',',':')).encode(); j+=b' '*(-len(j)%4)
    open(f,'wb').write(struct.pack('<III',0x46546C67,2,28+len(j)+len(B))+struct.pack('<II',len(j),0x4E4F534A)+j+struct.pack('<II',len(B),0x004E4942)+bytes(B))
CELL={4.5:(0,0,1024,2003),2.7:(1024,0,1024,1202),1.8:(1024,1204,1024,802)}
def ivy(A,I):
    P,U=A['POSITION'][0],A['TEXCOORD_0'][0]; k=0
    T=I.reshape(-1,3); used=set(); Q=[]
    for i in range(0,len(T),2): Q.append(np.unique(T[i:i+2]))
    for ix in Q:
        if ix[0] in used: continue
        used.update(ix.tolist()); p,u=P[ix],U[ix]; h=1-u[:,1].min(); H=min(CELL,key=lambda z:abs(z-(p[:,1].max()-p[:,1].min()))); x,y,w,hh=CELL[H]; r=np.random.default_rng(int(abs(p.sum()*97))%99991); fl=r.random()<.5
        c=p.mean(0); wide=1.16+.14*r.random(); s=p-c; s[:,[0,2]]*=wide; s[:,1]*=1.04; n=A['NORMAL'][0][ix][0]; P[ix]=(c+s+n*np.float32(.012+.02*r.random())).astype('f4')
        v=(u[:,1]-u[:,1].min())/max(h,1e-6); uu=1-u[:,0] if fl else u[:,0]; U[ix]=np.stack([(x+uu*w)/2048,(y+v*hh)/2048],1)
def posts(A,I):
    """every box becomes a steel post with a round head"""
    P=A['POSITION'][0]; T=I.reshape(-1,3); out={k:[] for k in A}; idx=[]; b=0; Sg=16; tot=0
    for i in range(0,len(T),12):
        p=P[np.unique(T[i:i+12])]; lo,hi=p.min(0),p.max(0); 
        c=(lo+hi)/2; r=(hi-lo)[[0,2]].min()/2; long=(hi-lo)[[0,2]].max()/2
        if long>r*1.6 or (hi-lo)[1]<.3:   # not a post: leave it as it is
            ix=T[i:i+12].ravel(); 
            for k in A: out[k].append(A[k][0][ix])
            idx.append(np.arange(36)+b); b+=36; continue
        tot+=1; R=r*.92; y0,y1=lo[1],hi[1]; prof=[(R*1.0,y0,0),(R*1.0,y1-R*.75,0),(R*.94,y1-R*.42,.35),(R*.72,y1-R*.16,.72),(R*.38,y1-R*.03,.95),(.0005,y1,1.)]
        a=np.linspace(0,2*np.pi,Sg+1); V,Nn,Uv=[],[],[]
        for rr,yy,up in prof: V+=[(c[0]+rr*np.cos(t),yy,c[2]+rr*np.sin(t)) for t in a]; f=np.sqrt(1-up*up); Nn+=[(f*np.cos(t),up,f*np.sin(t)) for t in a]; Uv+=[(t/6.283,yy) for t in a]
        m=Sg+1; F=[]
        for j in range(len(prof)-1):
            for s in range(Sg): q=j*m+s; F+=[q,q+m,q+1,q+1,q+m,q+m+1]
        V=np.array(V,'f4'); out['POSITION'].append(V); out['NORMAL'].append(np.array(Nn,'f4')); out['TEXCOORD_0'].append(np.array(Uv,'f4'))
        for k in A:
            if k not in('POSITION','NORMAL','TEXCOORD_0'): out[k].append(np.repeat(A[k][0][T[i,0]][None],len(V),0))
        idx.append(np.array(F)+b); b+=len(V)
    print('posts',tot,'of',len(T)//12); return {k:(np.concatenate(v).astype(A[k][0].dtype),A[k][1]) for k,v in out.items()},np.concatenate(idx)
def onland(A,I):
    P=A['POSITION'][0]; T=I.reshape(-1,3); c=P[T].mean(1); return T[(c[:,0]>-7)&(c[:,0]<93)&(c[:,2]>-7)&(c[:,2]<69)&(P[T][:,:,1].max(1)<16)].ravel()
def skyline(A,I,top):
    P=A['POSITION'][0]; T=I.reshape(-1,3); keep=[]; n=0
    for i in range(0,len(T),12):
        p=P[np.unique(T[i:i+12])]
        if p[:,1].min()<top: keep.append(T[i:i+12])
        else: n+=1
    print('skyline boxes gone',n,'left',len(keep)); return np.concatenate(keep).ravel()
if __name__=='__main__':
    O='/home/claude/ue/fin/out/'
    for m in ('W_foundry_0','W_harbor_night_0','W_dunes_0'):
        ms,g=read((I2 if 'dunes' not in m else '/home/claude/ue/Import6/Meshes/')+m+'.glb')
        for name,P in ms:
            for p in P:
                if p[0]=='M_plain_77' and 'foundry' in m: ivy(p[1],p[2]); p[0]='M_ivy2'
                if p[0]=='M_plain_49': p[1],p[2]=posts(p[1],p[2])
                if p[0]=='M_plain_54' and 'harbor' in m: p[2]=p[2][:0]
                if p[0]=='M_green_metal_rust_2' and 'harbor' in m: p[2]=onland(p[1],p[2])
                if p[0] in('M_concrete_layers_02_1','M_concrete_layers_02_2','M_concrete_layers_02_5'): p[0]=p[0].replace('concrete_layers_02','dado'); p[1]['TEXCOORD_0'][0][:]*=np.array([4/2.6,1.8/2.6],'f4')
        if 'harbor' in m: import port; ms+=port.build()
        write(O+m+'.glb',ms); print(m,os.path.getsize(O+m+'.glb'),0)
    L=[]
    for n in ('adoor','vending'):
        ms,g=read(f'/tmp/props/out/{n}.glb'); p=ms[0][1][0]; L.append(['P_'+n,[['M_'+n+'_2',{k:p[1][k] for k in('POSITION','NORMAL','TEXCOORD_0')},p[2]]]])
    write(O+'Fix_0.glb',L)
