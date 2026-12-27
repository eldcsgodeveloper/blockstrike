"""the grenades' own moves: the arm as recorded, the hand closed round the body until it lets go"""
from nadegrip import *
OUT=pickle.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'nadegrips.pkl'),'rb')); RH=[b for b in UN]; BIG=float(world(N0['nade']['idle'].sc,N0['nade']['idle'].pos[0],N0['nade']['idle'].rot[0])[2][HB][0]/BP[2][HB][0]) # these arms were recorded larger than the knives' arms
def redo(k):
    rot,PP=OUT[k]; p0,q0=PP[0]; O={}
    for n,c in N0[k].items():
        c=c.copy(); vis=c.pv[:,0]>.5; go=int(np.argmin(vis)) if not vis.all() else 10**6
        for f in range(c.F):
            t=np.clip((f-go+2)/4,0,1); t=t*t*(3-2*t) # opens as it leaves
            for b in RH: c.rot[f,b]=slerp(rot[b],c.rot[f,b],t)
            P,Q,S=world(c.sc,c.pos[f],c.rot[f]); c.pp[f,0]=P[HB]+qr(Q[HB],p0*BIG); c.pr[f,0]=qm(Q[HB],q0)
        O[n]=fair(c)
    return O
def bake():
    for k in OUT: IX[k]['scale']=round(SZ[k]*BIG,4); save(k,redo(k)); print(k,IX[k]['scale'])
if __name__=='__main__':
    bake(); from PIL import Image; T=[]
    for k in OUT:
        SCALE[k]=IX[k]['scale']; kit.gun=gs; O=load(k)
        for n,f in(('idle',0),('throw',7),('draw',8)): T.append(draw(k,O[n],f,W=800,H=450))
    Image.fromarray(np.vstack([np.hstack(T[i:i+3]) for i in range(0,len(T),3)])).save('/tmp/o.jpg')
