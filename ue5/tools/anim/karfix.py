"""the karambit at its true size, still hung on the index finger"""
from grip import *
s_=SCALE['karambit']
def resize(c):
    c=c.copy()
    for f in range(c.F):
        P,Q,S=world(c.sc,c.pos[f],c.rot[f]); W=P[HB]+qr(Q[HB],C); h=qr(qc(c.pr[f,0]),W-c.pp[f,0]); c.pp[f,0]=W-qr(c.pr[f,0],h*s_)
    return c
def grip_():
    """middle, ring and little finger close on the handle, the thumb rests on it by the ring; the index stays in the ring"""
    c=resize(K['idle']); P,Q,S=world(c.sc,c.pos[0],c.rot[0]); p,q=qr(qc(Q[HB]),c.pp[0,0]-P[HB]),qm(qc(Q[HB]),c.pr[0,0]); c0,a0,e0,_=spec('karambit'); cen=p+qr(q,c0)*s_; a=qr(q,a0); e=qr(q,e0)
    print('grip at',np.round([cen@FWD,cen@PAL,cen@ACR],2),'axis',np.round([a@FWD,a@PAL,a@ACR],2),'edge',np.round([e@FWD,e@PAL,e@ACR],2))
    return close('karambit',cen,a,e,rot=c.rot[0],free=('Index',),thumb=None)
if __name__=='__main__':
    import pickle,t1; from PIL import Image
    r,PP=grip_(); pickle.dump((r,PP),open('kargrip.pkl','wb')); t1.show('karambit',r,PP,'/tmp/o.jpg')
