import sys; sys.argv=['x']
from bodylib import *
for n in ('ct_a','t_a'):
    g=Glb(n)
    for k in g.prims:
        d=g.get(k); P=toB(d['P']); print(n,k,len(P),len(d['I']),P.min(0).round(1),P.max(0).round(1))
ib=g.acc(g.j['skins'][0]['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1); bp=toB(np.linalg.inv(ib)[:,:3,3])
for b,p in zip(g.bones,bp):
    if 'Left' in b and any(q in b for q in('Foot','Toe','Leg','Arm','Hand')) and not any(q in b for q in ('Index','Thumb','Ring','Pinky','Middle')): print(b,p.round(1))
