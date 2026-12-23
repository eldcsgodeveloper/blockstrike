"""How to turn every weapon model side on, muzzle to the left and sights up, for the menu's studio -> Content/Data/poses.json"""
import json,base64,numpy as np
V='export/vm/'; ITEMS='ak g3 m4 g36 awp r700 deagle karambit m9 butterfly flip stiletto bowie he flash nade'.split()
def pts(rows,Ms=None):
    P=[];W=[]
    for n,r in enumerate(rows):
        p=np.frombuffer(base64.b64decode(r['p']),'<f4').reshape(-1,3).astype('f8'); i=np.frombuffer(base64.b64decode(r['i']),'<u4').reshape(-1,3)
        if not len(i): continue
        t=p[i]; a=np.linalg.norm(np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]),axis=1); P.append(t.mean(1)); W.append(a)
    return np.concatenate(P)[:,[0,2,1]],np.concatenate(W) # as Unreal has them
def frame(P,W):
    c=(P*W[:,None]).sum(0)/W.sum(); Q=P-c; w,v=np.linalg.eigh((Q*W[:,None]).T@Q); A=v[:,::-1].T # long, tall, thin
    sk=[np.cbrt((W*(Q@a)**3).sum()/W.sum()) for a in A]; return c,A,sk
out={}
for k in ITEMS:
    c,A,sk=frame(*pts(json.load(open(V+f'tp_{k}.json')))); J=json.load(open(V+k+'.json')); vis=J['rigid']; c0=[q for q in J['clips'] if q['name']=='idle'][0]; vb=np.frombuffer(base64.b64decode(c0['vis']),'u1')[:len(vis)]
    c1,B,sb=frame(*pts([r for r,v in zip(vis,vb) if v]))
    if k in ITEMS[:7]:
        fwd=np.sign(B[0]@np.array([0,-1.,0])) # camera space: ahead is -z, which is -y here
        up=np.sign(B[1]@np.array([0,0,1.])); f=fwd*(1 if sb[0]*sk[0]>0 else -1)*A[0]; u=up*(1 if sb[1]*sk[1]>0 else -1)*A[1]
    else: f=A[0]*np.sign(-sk[0] or 1); u=A[1]*np.sign(sk[1] or 1)
    # rows of R: screen axes. x away from the camera, y right, z up; muzzle goes to -y
    y=-f; z=u; x=np.cross(y,z); R=np.stack([x,y,z])
    if k=='deagle': a=np.radians(-24); R=np.array([[1,0,0],[0,np.cos(a),-np.sin(a)],[0,np.sin(a),np.cos(a)]])@R
    assert abs(np.linalg.det(R)-1)<1e-6
    m=R; t=np.trace(m)
    K=np.array([[m[0,0]-m[1,1]-m[2,2],0,0,0],[m[0,1]+m[1,0],m[1,1]-m[0,0]-m[2,2],0,0],[m[0,2]+m[2,0],m[1,2]+m[2,1],m[2,2]-m[0,0]-m[1,1],0],[m[2,1]-m[1,2],m[0,2]-m[2,0],m[1,0]-m[0,1],t]])/3; w,v=np.linalg.eigh(K,UPLO='L'); q=v[:,-1]
    out[k]=[round(float(a),5) for a in q]; print(k,'skew',np.round(sk,3),np.round(sb,3),out[k])
    rows=json.load(open(V+f'tp_{k}.json')); P=np.concatenate([np.frombuffer(base64.b64decode(r['p']),'<f4').reshape(-1,3)[np.unique(np.frombuffer(base64.b64decode(r['i']),'<u4'))] for r in rows if len(r['i'])])[:,[0,2,1]].astype('f8'); S=P@R.T; lo,hi=S.min(0),S.max(0); mid=R.T@((lo+hi)/2)
    out[k]+=[round(float(v)*100,3) for v in mid]+[round(float(v)*50,3) for v in hi-lo]; S=S-(lo+hi)/2; print('  half',out[k][-3:])
    if k in('ak','awp','deagle','m4','r700','g36','g3','karambit'):
        import matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
        if 'fig' not in globals(): fig,ax=plt.subplots(2,4,figsize=(16,6)); ax=ax.ravel(); n=0
        ax[n].plot(S[:,1],S[:,2],',k'); ax[n].set_aspect('equal'); ax[n].set_title(k); n+=1
json.dump(out,open('BlockStrikeUE/Content/Data/poses.json','w')); fig.savefig('/tmp/poses.png',dpi=60)
