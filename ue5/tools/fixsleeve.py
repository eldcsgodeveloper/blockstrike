"""The upper end of the sleeves was partly tied to the chest, which stays behind when the arm moves away: tie it to the upper arm."""
import json,struct,numpy as np,sys,os
os.makedirs('Import7/Meshes',exist_ok=True)
for side in ('T','CT'):
    d=bytearray(open(f'{sys.argv[1]}/VM_{side}.glb','rb').read()); n=struct.unpack('<I',d[12:16])[0]; J=json.loads(d[20:20+n]); o=28+n; jn=J['skins'][0]['joints']; nm=[J['nodes'][i]['name'] for i in jn]; bad={i for i,k in enumerate(nm) if any(q in k for q in('Spine','Shoulder','Neck','Head','Hips','Jaw')) and 'Hand' not in k}; L,R=nm.index('LeftArm'),nm.index('RightArm')
    for p in J['meshes'][0]['primitives']:
        def V(a,t,c): v=J['bufferViews'][J['accessors'][a]['bufferView']]; return np.frombuffer(d,t,J['accessors'][a]['count']*c,o+v['byteOffset']).reshape(-1,c).copy(),o+v['byteOffset']
        P,_=V(p['attributes']['POSITION'],'<f4',3); j,ja=V(p['attributes']['JOINTS_0'],'<u2',4); w,_=V(p['attributes']['WEIGHTS_0'],'<f4',4)
        la=P[(np.isin(j,[nm.index('LeftHand')])&(w>.5)).any(1)][:,0].mean(); own=np.where(P[:,0]*la>0,L,R); m=np.isin(j,list(bad))&(w>0); print(side,'moved',m.sum(),'weights'); j=np.where(m,own[:,None],j).astype('<u2'); d[ja:ja+j.nbytes]=j.tobytes()
    open(f'Import7/Meshes/VM_{side}.glb','wb').write(d)
