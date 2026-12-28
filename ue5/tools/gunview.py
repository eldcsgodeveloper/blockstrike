"""flat pictures of luxview laid on the outline of the weapon: python3 gunview.py out.jpg id..."""
import sys,json,numpy as np,cv2
from geo import rd
S={s['id']:s for s in json.load(open('BlockStrikeUE/Content/Data/skins.json'))['skins']}; C={}
def tris(w):
    if w in C: return C[w]
    for f in ('Near_0','Near_1','Near_kestrel'):
        j,A=rd(f'ImportH/Meshes/{f}.glb')
        for q in j['nodes']:
            if q.get('name')==f'TP_{w}': C[w]=[A(p['attributes']['TEXCOORD_2'])[A(p['indices']).reshape(-1,3)] for p in j['meshes'][q['mesh']]['primitives'] if 'fin' in j['materials'][p['material']]['name']]; return C[w]
T=[]
for i in sys.argv[2:]:
    for t in (0,1):
        a=cv2.imread(f'/tmp/lux_{i}_{t}.jpg'); h,w=a.shape[:2]; m=np.zeros((h+300,w+200),'u1')
        for t_ in tris(S[i]['w']):
            for q in np.round(np.stack([t_[...,0]*w+50,(1-t_[...,1])*h+100],-1)).astype('i4'): cv2.fillConvexPoly(m,q,255)
        b=cv2.copyMakeBorder(a,100,200,50,150,cv2.BORDER_REPLICATE); e=cv2.morphologyEx(m,cv2.MORPH_GRADIENT,np.ones((3,3),'u1')); b=np.where(m[...,None]>0,b,40); b[e>0]=b[e>0]//2; T.append(b[60:h+180])
W=max(x.shape[1] for x in T); R=[np.hstack([T[k],T[k+1]]) for k in range(0,len(T),2)]; cv2.imwrite(sys.argv[1],np.vstack(R))
