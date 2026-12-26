"""First-person work on the bomb: 'plant' (takes it out, sets it down, arms it on the keypad, 3.2 s) and 'defuse' (cutters, 5 s). Set 'bomb': parts P_charge, FP_cut_0, FP_cut_1."""
import sys
sys.path.insert(0,'/home/claude/ue/moves')
from author import *
import rig as RG
_r=RG.Rig('CT'); M=np.array([[-1,0,0],[0,0,-1],[0,1,0]],'f8'); SW=np.array([[1,0,0],[0,0,1],[0,1,0]],'f8')
from scipy.spatial.transform import Rotation as Ro
def kq(q): return Ro.from_matrix(M@Ro.from_quat(q).as_matrix()@SW).as_quat() # a bone's turn in the world, from the soldier's space to this one
def lq(q): return np.array([-q[0],-q[2],-q[1],q[3]])
def frame(f,b): f=f/np.linalg.norm(f); b=b-f*(b@f); b/=np.linalg.norm(b); return np.stack([np.cross(f,b),f,b],1)
def back(n):
    """which way the back of a hand faces in the rest pose"""
    h,a,b=[_r.ref_P[_r.I[x]] for x in(n,n+'Index1',n+'Pinky1')]; c=np.cross(a-h,b-h); c/=np.linalg.norm(c); return c if n[0]=='L' else -c
def hand(side,f,bk):
    """the hand's turn when the fingers point along f and the back of the hand faces bk"""
    n={'R':'Right','L':'Left'}[side]+'Hand'; i=_r.I[n]; rf=M@(_r.ref_P[_r.I[n+'Middle1']]-_r.ref_P[i]); rb=M@back(n); return Ro.from_matrix(frame(np.asarray(f,'f8'),np.asarray(bk,'f8'))@frame(rf,rb).T@Ro.from_quat(kq(_r.ref_Q[i])).as_matrix()).as_quat()
def bend(b):
    """the axis a finger bone bends round toward the palm, in its own space"""
    i=_r.I[b]; k=_r.I[b[:-1]+str(int(b[-1])+1)]; h=b[:b.index('Hand')+4]; d=_r.ref_P[k]-_r.ref_P[i]; a=np.cross(d,-back(h)); return RG.qr(RG.qc(_r.ref_Q[i]),a/np.linalg.norm(a))
def curl(rot,side,c,index=None,thumb=.4):
    n={'R':'Right','L':'Left'}[side]+'Hand'
    def put(b,deg): i=_r.I[b]; rot[BI[b]]=lq(RG.qm(RG.qm(RG.qc(_r.ref_Q[_r.par[i]]),_r.ref_Q[i]),RG.ax(bend(b),deg)))
    for g in('Index','Middle','Ring','Pinky'):
        k=index if g=='Index' and index is not None else c
        for j,m in((1,62),(2,85),(3,50)): put(f'{n}{g}{j}',k*m)
    for j,m in((2,30),(3,40)): put(f'{n}Thumb{j}',thumb*m)
G0=load('ak')['idle']; REST=world(G0.sc,G0.pos[0],G0.rot[0])
def tip(sc,pos,rot,b): return world(sc,pos,rot)[0][BI[b]]
def make(plant):
    L=3.2 if plant else 5.; n=int(round(L*30))+1; c=base(G0,n); c.pp=np.zeros((n,3,3)); c.pr=np.zeros((n,3,4)); c.pr[...,3]=1; c.pv=np.zeros((n,3))
    # the bomb's place and tilt before the eye
    B=Keys([(0,2,-46,-66,0,-10,0),(.36,2,-52,-23,3,-52,0),(.52,2,-53,-22,0,-48,0),(.78,4,-54,-26,0,-44,0),(.86,4,-54,-25.4,0,-44,0),(2.62,4,-54,-25.6,0,-44,0),(2.86,4,-54,-26.8,0,-43,0),(3.0,4,-54,-27,0,-43,0),(3.2,2,-58,-42,0,-40,0)]) if plant else Keys([(0,4,-50,-58,0,-30,0),(.42,4,-53,-25,0,-45,0),(1,4,-53,-25,0,-45,0),(5,4,-53,-25.3,0,-45,0)])
    for f in range(n):
        t=f/30; b=B(t); q=eul(b[3],b[4],b[5]); at=lambda p:b[:3]+qr(q,np.asarray(p,'f8')); d=lambda v:qr(q,np.asarray(v,'f8'))
        if plant:
            c.pp[f,0]=b[:3]; c.pr[f,0]=q; c.pv[f,0]=1; c.sc=c.sc
            # left hand holds the tray by its edge, then rests on the blocks
            u=np.clip((t-.8)/.3,0,1); u=u*u*(3-2*u); lw=at([-23.5,11,3])*(1-u)+at([-22.5,13,11])*u; lf=d([.5,-.83,.1])*(1-u)+d([.28,-.93,-.12])*u; lb=d([-.45,-.1,.9])*(1-u)+d([-.25,-.1,1])*u
            if t>2.86: k=(t-2.86)/.34; lw=lw+np.array([-10*k,10*k,-26*k*k])
            arm_to(c.sc,c.pos[f],c.rot[f],REST,'L',lw,hand('L',lf,lb),pole=(-.5,.4,-1)); curl(c.rot[f],'L',.55*(1-u)+.22*u,thumb=.2)
            keys=[(-9.3,3.6),(-11.8,2.4),(-6.7,4.8),(-9.3,2.4),(-11.8,4.8),(-6.7,3.6)]; ts=[k*.42 for k in range(2,7)]
            j=min(range(len(ts)),key=lambda i:abs(ts[i]-t-.03)); nx=np.array(keys[j]); a=np.exp(-((t-ts[j])/.075)**2)
            grab=np.clip((t-.60)/.2,0,1); grab=grab*grab*(3-2*grab); ff=d([-.50,-.80,-.34]); fb=d([.18,-.45,.87]); H=hand('R',ff,fb)
            hold=at([23.5,11,3]); Hh=hand('R',d([-.5,-.83,.1]),d([.45,-.1,.9])); HH=slerp(Hh,H,grab); fg=(.55+.35*grab,.55*(1-grab)-.12*grab,.2+.6*grab)
            press=at([nx[0],nx[1],13.4-1.9*a]); W0=press-ff/np.linalg.norm(ff)*17
            def place(W): arm_to(c.sc,c.pos[f],c.rot[f],REST,'R',W,HH,pole=(.6,.4,-1)); curl(c.rot[f],'R',*fg)
            place(W0); e=press-tip(c.sc,c.pos[f],c.rot[f],'RightHandIndex4'); W=hold*(1-grab)+(W0+e)*grab
            if t>2.58: # one flat push on the board, then away
                k=np.clip((t-2.58)/.17,0,1); k=k*k*(3-2*k); pr=np.exp(-((t-2.84)/.07)**2); W2=at([3,15.5,18.5-2.6*pr]); HH=slerp(HH,hand('R',d([-.30,-.92,-.22]),d([0,-.2,1])),k); W=W*(1-k)+W2*k; fg=(fg[0]*(1-k)+.12*k,-.12*(1-k)+.1*k,.8-.5*k)
                if t>2.92: k=(t-2.92)/.28; W=W+np.array([12*k,10*k,-26*k*k])
            c.rot[f]=np.where(np.array([BN[i].startswith('Right') for i in range(NB)])[:,None],G0.rot[0],c.rot[f]); c.pos[f]=np.where(np.array([BN[i].startswith('Right') for i in range(NB)])[:,None],G0.pos[0],c.pos[f]); place(W)
        else:
            c.pp[f,0]=b[:3]; c.pr[f,0]=q; c.pv[f,0]=1; wob=np.array([.35*np.sin(t*2.1)+.18*np.sin(t*5.3),.3*np.sin(t*1.7+1),.25*np.sin(t*2.6+2)])
            lw=at([-22.5,13,11])+wob*.3; arm_to(c.sc,c.pos[f],c.rot[f],REST,'L',lw,hand('L',d([.28,-.93,-.12]),d([-.25,-.1,1])),pole=(-.5,.4,-1)); curl(c.rot[f],'L',.24+.03*np.sin(t*2.2),thumb=.2)
            # three wires, one after the other; between them he draws back and looks for the next
            wires=[(2.13,0),(4.88,0)]; s=max(np.exp(-((t-x)/.10)**2) for x,_ in wires); tgt=Keys([(0,10,4,24,0,0,0),(.9,8,-1,17,0,0,0),(1.3,7.2,-3.2,15.2,0,0,0),(1.75,6.6,-2.2,14.0,0,0,0),(2.35,6.6,-2.2,14.0,0,0,0),(2.85,7.5,.6,17.5,0,0,0),(3.3,4.6,1.6,14.2,0,0,0),(3.7,5.0,1.2,14.0,0,0,0),(4.05,5,3.6,16.5,0,0,0),(4.55,2.4,4.8,12.8,0,0,0),(5,2.4,4.8,12.8,0,0,0)])(t)[:3]
            tipw=at(tgt)+wob*(1-.8*s)*.8; up=np.clip((t-.1)/.6,0,1); up=up*up*(3-2*up); tipw=tipw+np.array([14,14,-24])*(1-up); jaw=np.array([-.74+.04*np.sin(t*1.3),-.56,-.38]); jaw/=np.linalg.norm(jaw); bk=np.array([.12,.22,.97]); bk-=jaw*(bk@jaw); bk/=np.linalg.norm(bk); F0=np.cross(bk,jaw); th=np.radians(38); F=F0*np.cos(th)+jaw*np.sin(th); C=tipw-jaw*4.2
            op=(1-s)*(8+3*np.sin(t*2.7)); W=C-jaw*11.4-F*8.0+bk*3.3; arm_to(c.sc,c.pos[f],c.rot[f],REST,'R',W,hand('R',F,bk),pole=(.6,.4,-1)); curl(c.rot[f],'R',.8+.08*s,.7+.1*s,.25+.25*s)
            X=np.cross(jaw,bk); q0=Ro.from_matrix(np.stack([X,jaw,bk],1)).as_quat()
            for k in(0,1): c.pp[f,1+k]=C; c.pr[f,1+k]=qm(q0,ax([0,0,1],(1 if k else -1)*op)); c.pv[f,1+k]=1
    import arms
    for s in('Left','Right'): c,a,_=arms.redo(c,s,18. if s=='Right' and not plant else 0.); print('plant' if plant else 'defuse',s,'lean',a.min().round(),a.max().round())
    return fair(c)
def cutter():
    """two halves, 17 cm: y along the jaws, z up; the pivot at the origin"""
    out={}
    def tube(pts,r,n=10,flat=1.):
        pts=np.array(pts,'f8'); V=[];F_=[]
        for i,p in enumerate(pts):
            d=pts[min(i+1,len(pts)-1)]-pts[max(i-1,0)]; d/=np.linalg.norm(d); a=np.cross(d,[0,0,1]); a/=np.linalg.norm(a); b=np.cross(a,d); rr=r[i] if hasattr(r,'__len__') else r
            V+=[p+a*np.cos(t)*rr+b*np.sin(t)*rr*flat for t in np.linspace(0,2*np.pi,n,endpoint=False)]
        for i in range(len(pts)-1):
            for k in range(n): a,b=i*n+k,i*n+(k+1)%n; F_+=[[a,b,a+n],[b,b+n,a+n]]
        for e,o in((0,1),(len(pts)-1,0)):
            c=len(V); V.append(pts[e]); F_+=[[c,e*n+(k+1)%n,e*n+k] if o else [c,e*n+k,e*n+(k+1)%n] for k in range(n)]
        return np.array(V),np.array(F_)
    for k,s in((0,1),(1,-1)):
        z=.0
        grip=tube([(s*.7,-1.2,z),(s*1.5,-2.6,z),(s*2.15,-5,z),(s*2.1,-8,z),(s*1.6,-10.8,z),(s*1.35,-11.6,z)],[.42,.62,.72,.74,.68,.4],12,.72)
        jaw=tube([(s*.75,-1.4,z),(s*.35,-.4,z),(-s*.05,.4,z),(-s*.62,1.2,z),(-s*.72,2.4,z),(-s*.18,4.3,z)],[.42,.7,.78,.62,.52,.12],10,.62); pin=tube([(0,0,-.62),(0,0,.62)] if 0 else [(0,-.45,.5),(0,.45,.5)],[.42,.42],10,.3)
        out[k]=[('V_cut_1',)+grip,('V_cut_2',)+jaw]+([('V_cut_2',)+pin] if k==0 else [])
    return out
def glb(path):
    C=cutter(); mats=['V_cut_1','V_cut_2']; j=dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0,1])],nodes=[],meshes=[],materials=[dict(name=m) for m in mats],accessors=[],bufferViews=[]); B=bytearray()
    def add(a,ct,ty,mm=0):
        while len(B)%4: B.append(0)
        j['bufferViews'].append(dict(buffer=0,byteOffset=len(B),byteLength=a.nbytes)); B.extend(a.tobytes()); d=dict(bufferView=len(j['bufferViews'])-1,componentType=ct,count=len(a),type=ty)
        if mm: d.update(min=a.min(0).tolist(),max=a.max(0).tolist())
        j['accessors'].append(d); return len(j['accessors'])-1
    for k in(0,1):
        P=[]
        for m in mats:
            L=[x for x in C[k] if x[0]==m]; V=[];I=[];o=0
            for _,v,f in L: V.append(v);I.append(f+o);o+=len(v)
            v=np.vstack(V)[:,[0,2,1]]/100; f=np.vstack(I)[:,[0,2,1]]; n=np.zeros_like(v); g=np.cross(v[f[:,1]]-v[f[:,0]],v[f[:,2]]-v[f[:,0]]); [np.add.at(n,f[:,c],g) for c in range(3)]; n/=np.linalg.norm(n,axis=1,keepdims=True).clip(1e-12)
            ce=np.vstack([np.repeat(x.mean(0)[None],len(x),0) for x in V])[:,[0,2,1]]/100
            if ((v-ce)*n).sum()<0: f=f[:,[0,2,1]]; n=-n
            P.append(dict(attributes=dict(POSITION=add(v.astype('<f4'),5126,'VEC3',1),NORMAL=add(n.astype('<f4'),5126,'VEC3'),TEXCOORD_0=add(np.stack([v[:,0]*30,v[:,2]*30],1).astype('<f4'),5126,'VEC2')),indices=add(f.astype('<u4').ravel()[:,None],5125,'SCALAR'),material=mats.index(m)))
        j['meshes'].append(dict(name=f'FP_cut_{k}',primitives=P)); j['nodes'].append(dict(name=f'FP_cut_{k}',mesh=k))
    while len(B)%4: B.append(0)
    j['buffers']=[dict(byteLength=len(B))]; s=json.dumps(j).encode(); s+=b' '*(-len(s)%4); open(path,'wb').write(struct.pack('<III',0x46546C67,2,28+len(s)+len(B))+struct.pack('<II',len(s),0x4E4F534A)+s+struct.pack('<II',len(B),0x004E4942)+bytes(B))
import kit
def parts():
    glb(UE+'BlockStrikeUE/Import/Meshes/Tool_0.glb')
    if kit._gm is None: kit._gm=meshes(UE+'Import3/Meshes/Guns_0.glb')
    kit._gm['P_charge']=meshes(UE+'Import2/Meshes/Props_1.glb')['P_charge']; kit._gm.update({k:[(v,i,'wood' if 'cut_1' in m else 'blade') for v,i,m in L] for k,L in meshes(UE+'BlockStrikeUE/Import/Meshes/Tool_0.glb').items()})
    IX['bomb']=dict(parts=['P_charge','FP_cut_0','FP_cut_1'],clips={})
if __name__=='__main__':
    parts(); O=dict(plant=make(True),defuse=make(False)); O['idle']=O['plant'].copy()
    for k in('pos','rot','pp','pr','pv'): setattr(O['idle'],k,getattr(O['idle'],k)[:1])
    from PIL import Image
    sheet('bomb',O['plant'],[9,14,20,25,32,38,50,85,92],'/tmp/p.jpg',cols=3,W=640,H=360); sheet('bomb',O['defuse'],[8,30,43,60,82,138],'/tmp/q.jpg',cols=3,W=640,H=360)
    a,b=Image.open('/tmp/p.jpg'),Image.open('/tmp/q.jpg'); W=Image.new('RGB',(a.width,a.height+b.height)); W.paste(a,(0,0)); W.paste(b,(0,a.height)); W.save('/tmp/a.jpg',quality=88)
    if 'save' in sys.argv: save('bomb',O)
