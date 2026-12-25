"""What Scars adds to a map: a boarded-up gap, what is left of it, and what is left of a crate. -> ImportC/Meshes/Scars_0.glb"""
import sys,os,random,json,struct; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from kit import *
exec('import base64\n'+open('/home/claude/ue/pack.py').read().split('def glb(')[1].join(['def glb(','']).split('MAT={}; USED=set()')[0])
P='S_plank'; C='wooden_military_crate_1'; S='K_metal'; R=random.Random(5); K.clear()
def plank(m,a,b,w,t,mat=P,jag=(0,0),lift=0):
    """a board from a to b (metres, x along the gap, y up), w wide, t thick; jag: how splintered each end is"""
    a,b=np.array(a,'f8'),np.array(b,'f8'); d=b-a; L=np.linalg.norm(d); d/=L; k=len(m.L); n=5
    def end(x,s,j): return [x+s*(R.random()*j if j else 0) for _ in range(n+1)]
    A,B=end(0,1,jag[0]),end(L,-1,jag[1]); Y=np.linspace(-w/2,w/2,n+1); u0,v0=R.random()*2,R.random()*2
    for i in range(n):
        y0,y1=Y[i],Y[i+1]; sh=(A[i] if jag[0] else 0,A[i+1] if jag[0] else 0,B[i+1] if jag[1] else L,B[i] if jag[1] else L)
        q=[(sh[0],y0),(sh[3],y0),(sh[2],y1),(sh[1],y1)]
        for z,sn in ((t/2,1),(-t/2,-1)):
            V=[(x,y,z) for x,y in q]; V=V if sn>0 else V[::-1]; m.add(mat,V,np.tile([0,0,sn],(4,1)),[[(y+v0)/1.1,(x+u0)/1.1] for x,y,_ in V],[[0,1,2],[0,2,3]])
        for e,(p,r) in enumerate(((q[0],q[3]),(q[2],q[1]))): V=[(*p,-t/2),(*p,t/2),(*r,t/2),(*r,-t/2)]; m.add(mat,V,np.tile([-1 if e==0 else 1,0,0],(4,1)),[[v[1]/1.1+u0,v[2]/1.1] for v in V],[[0,1,2],[0,2,3]])
    for y,sn in ((-w/2,-1),(w/2,1)):
        i=0 if sn<0 else n; V=[(A[i],y,-t/2),(B[i],y,-t/2),(B[i],y,t/2),(A[i],y,t/2)]; V=V if sn<0 else V[::-1]; m.add(mat,V,np.tile([0,sn,0],(4,1)),[[v[2]/1.1+v0,(v[0]+u0)/1.1] for v in V],[[0,1,2],[0,2,3]])
    z=np.array([0,0,1.]) if abs(d[2])<.9 else np.array([1.,0,0]); 
    if lift: z=np.array([0,1.,0])
    y=np.cross(z,d); y/=np.linalg.norm(y); z=np.cross(d,y); m.tf(np.stack([d,y,z],1),tuple(a),since=k)
def board():
    m=new('S_board')
    for x in (-.93,.93): plank(m,(x,0,-.06),(x,2.42,-.06),.11,.11)
    plank(m,(0,0,-.07),(.02,2.38,-.07),.1,.08); y=.03
    while y<2.28: w=R.uniform(.17,.25); t=R.uniform(-.035,.035); plank(m,(-1.0,y+w/2-t,.02+R.uniform(0,.008)),(1.0,y+w/2+t,.02+R.uniform(0,.008)),w,.032); y+=w+R.uniform(.008,.045)
    plank(m,(-.9,.25,.062),(.88,1.95,.062),.17,.035); plank(m,(-.2,1.2,.06),(.97,.9,.066),.15,.03)
    for x in (-.93,.93,0):
        for yy in np.arange(.14,2.3,.215): k=len(m.L); lathe(m,S,[(.012,0),(.012,.006),(0,.009)],seg=6); m.tf(rx(math.pi/2),(x+R.uniform(-.02,.02),yy,.04),since=k)
def rest():
    m=new('S_boardrest'); plank(m,(-.93,0,-.06),(-.93,1.5,-.06),.11,.11,jag=(0,.25)); plank(m,(.93,0,-.06),(.95,.8,-.06),.11,.11,jag=(0,.3))
    for y,l,s in ((.25,.35,-1),(.62,.28,-1),(1.05,.42,-1),(.18,.3,1),(.5,.24,1)): plank(m,(s*1.,y,.02),(s*(1.-l),y+R.uniform(-.08,.05),.03),.2,.032,jag=(0,.2))
    for x,z,a,l,h in ((-.3,.5,.3,1.3,.02),(.4,.35,-.5,1.1,.03),(.1,-.45,.12,1.5,.02),(-.45,-.6,1.2,.7,.025),(.5,.75,.9,.8,.05),(.05,.15,-.25,.9,.055)): plank(m,(x-l/2*math.cos(a),h,z-l/2*math.sin(a)),(x+l/2*math.cos(a),h+R.uniform(0,.05),z+l/2*math.sin(a)),.19,.03,jag=(.22,.22),lift=1)
def crate():
    m=new('S_craterest')
    for i in range(15):
        a=R.uniform(0,6.28); l=R.uniform(.35,.95); r=R.uniform(0,.5); q=R.uniform(0,6.28); x,z=r*math.cos(q),r*math.sin(q); h=.02+.012*i; plank(m,(x-l/2*math.cos(a),h,z-l/2*math.sin(a)),(x+l/2*math.cos(a),h+R.uniform(-.01,.09),z+l/2*math.sin(a)),R.uniform(.09,.16),.025,jag=(.18*(R.random()<.7),.2),lift=1)
    for i in range(3): a=R.uniform(0,6.28); x=.45*math.cos(a*2+i); plank(m,(x,.02,.3-.3*i),(x+.18,R.uniform(.2,.3),.3-.32*i),.12,.026,jag=(0,.2),lift=1)
if __name__=='__main__':
    os.makedirs('/home/claude/ue/ImportC/Meshes',exist_ok=True); board(); rest(); crate(); names=[P,C,S]; glb('/home/claude/ue/ImportC/Meshes/Scars_0.glb',[(n,[(names.index(p[0]),*p[1:]) for p in m.prims()]) for n,m in K.items()],['M_'+n for n in names]); print({k:sum(len(q[5]) for q in m.L) for k,m in K.items()})
    M=json.load(open('/home/claude/ue/Import8a/maps.json')); print(('M_'+P in M['materials']),('M_K_metal' in M['materials'])); M['materials']['M_S_plank']=dict(M['materials']['M_K_wood'],color=[2.6,1.95,1.35]); M['files']=[f for f in M['files'] if f!='Scars_0.glb']+['Scars_0.glb']; json.dump(M,open('/home/claude/ue/ImportC/maps.json','w'))
