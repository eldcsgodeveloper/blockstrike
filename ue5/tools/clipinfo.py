"""Stride facts of every soldier move: length, natural speed, when the left foot lands, gun pitch."""
import json,struct,numpy as np,sys
def load(p):
    d=open(p,'rb').read(); n=struct.unpack('<I',d[12:16])[0]; J=json.loads(d[20:20+n]); B=d[20+n+8:]; return J,B
T={5126:('<f4',4),5123:('<u2',2),5125:('<u4',4),5121:('u1',1),5122:('<i2',2),5120:('i1',1)}; N={'SCALAR':1,'VEC3':3,'VEC4':4,'MAT4':16}
def acc(J,B,i):
    a=J['accessors'][i]; v=J['bufferViews'][a['bufferView']]; t,s=T[a['componentType']]; c=N[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); x=np.frombuffer(B,t,a['count']*c,o).reshape(-1,c).astype('f8')
    if a.get('normalized'): x=x/{'<i2':32767,'u1':255,'<u2':65535,'i1':127}[t]
    return x
def R(q): x,y,z,w=q; return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
def run(path):
    J,B=load(path); nodes=J['nodes']; par={c:i for i,n in enumerate(nodes) for c in n.get('children',[])}; nm={n.get('name'):i for i,n in enumerate(nodes)}
    out={}
    for A in J['animations']:
        ch={}; tmax=0
        for c in A['channels']:
            s=A['samplers'][c['sampler']]; t=acc(J,B,s['input'])[:,0]; v=acc(J,B,s['output']); ch[(c['target']['node'],c['target']['path'])]=(t,v); tmax=max(tmax,t[-1])
        F=int(round(tmax*30))+1; P={k:[] for k in('LeftFoot','RightFoot','Hips','LeftToeBase','RightToeBase','RightHand','LeftHand')}; G=[]
        for f in range(F):
            t=f/30; W={}
            def M(i):
                if i in W: return W[i]
                n=nodes[i]; tr=np.array(n.get('translation',[0,0,0]),float); q=np.array(n.get('rotation',[0,0,0,1]),float); sc=np.array(n.get('scale',[1,1,1]),float)
                if 'matrix' in n: m=np.array(n['matrix']).reshape(4,4).T; W[i]=(M(par[i]) if i in par else np.eye(4))@m; return W[i]
                for p in('translation','rotation','scale'):
                    if (i,p) in ch:
                        tt,v=ch[(i,p)]; k=min(np.searchsorted(tt,t,'right')-1,len(tt)-1); k=max(k,0); k2=min(k+1,len(tt)-1); u=0 if k2==k else min(1,(t-tt[k])/(tt[k2]-tt[k])); a,b=v[k],v[k2]
                        if p=='rotation' and a@b<0: b=-b
                        x=a*(1-u)+b*u
                        if p=='translation': tr=x
                        elif p=='rotation': q=x/np.linalg.norm(x)
                        else: sc=x
                m=np.eye(4); m[:3,:3]=R(q)*sc; m[:3,3]=tr; W[i]=(M(par[i]) if i in par else np.eye(4))@m; return W[i]
            for k in P: P[k].append(M(nm[k])[:3,3].copy())
        P={k:np.array(v) for k,v in P.items()}; out[A['name']]=(tmax,P)
    return out
o=run(sys.argv[1] if len(sys.argv)>1 else 'export/T.glb')
for k,(t,P) in o.items():
    L,Rr=P['LeftFoot'],P['RightFoot']; h=min(L[:,1].min(),Rr[:,1].min()); dt=1/30
    # stance: lowest 40% of heights; ground speed is the mean of the planted foot's motion
    v=[]
    for X in(L,Rr):
        g=np.gradient(X,dt,axis=0); m=X[:,1]<np.percentile(X[:,1],40); v.append(g[m].mean(0))
    v=np.mean(v,0); ph=int(np.argmax((L-P['Hips'])@np.array([-v[0],0,-v[2]])))/max(1,len(L)-1) if np.linalg.norm(v)>.2 else 0
    print(f"{k:28s} len {t:.3f} speed x {-v[0]:.2f} z {-v[2]:.2f} leftfwd {ph:.2f} hips {P['Hips'][0].round(2)} drift {(P['Hips'][-1]-P['Hips'][0]).round(2)} floor {h:.3f}")
if len(sys.argv)>2:
    for k,ax in (('walk',(0,1)),('back',(0,1)),('left',(1,0)),('right',(1,0)),('run',(0,1)),('cwalk',(0,1)),('pwalk',(0,1)),('prun',(0,1)),('pleft',(1,0)),('pright',(1,0))):
        P=o[k][1]; d=(P['LeftFoot']-P['RightFoot'])[:-1]; s=d[:,0]*ax[0]+d[:,2]*ax[1]; F=np.fft.fft(s)[1]; ph=(-np.angle(F)/(2*np.pi))%1
        print('PHASE',k,'len %.3f peak(L ahead along axis) %.3f amp %.2f'%(o[k][0],ph,s.max()-s.min()), 'top foot back speed %.2f'%max(abs(np.gradient(P['LeftToeBase'],1/30,axis=0)[P['LeftToeBase'][:,1]<P['LeftToeBase'][:,1].min()+.03][:,2]).mean(),abs(np.gradient(P['LeftToeBase'],1/30,axis=0)[P['LeftToeBase'][:,1]<P['LeftToeBase'][:,1].min()+.03][:,0]).mean()))
    P=o['throw'][1]; z=np.gradient(P['RightHand'],1/30,axis=0)[:,2]; print('throw hand z speed',[round(float(v),1) for v in z[::3]], 'y',P['RightHand'][::3,1].round(2))
