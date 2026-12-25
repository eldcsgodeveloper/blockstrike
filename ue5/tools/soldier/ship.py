"""Puts the soldiers made by worn.py into the game's files: same skeleton and clips as before (soldier/before), new surfaces, faces smoothed, pictures under their own names."""
import json,struct,numpy as np,cv2,os,sys
U='/home/claude/ue/'; O=U+'BlockStrikeUE/Import/'; S='/tmp/sol2/out/'; CT={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}; NC={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
def rd(f):
    b=open(f,'rb').read(); n=struct.unpack('<I',b[12:16])[0]; return json.loads(b[20:20+n]),bytearray(b[28+n:])
def acc(j,B,i):
    a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; d=np.dtype(CT[a['componentType']]); k=NC[a['type']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); s=v.get('byteStride',0) or d.itemsize*k
    r=np.lib.stride_tricks.as_strided(np.frombuffer(bytes(B),'u1',offset=o,count=s*(a['count']-1)+d.itemsize*k),(a['count'],d.itemsize*k),(s,1)).copy().view(d).reshape(a['count'],k); return r
def smooth(P,N,U_,J,W,I):
    """each triangle becomes four that follow the curve its normals describe"""
    e=np.sort(np.concatenate([I[:,[0,1]],I[:,[1,2]],I[:,[2,0]]]),1); u,inv=np.unique(e,axis=0,return_inverse=True); inv=inv.reshape(3,-1).T; a,b=u[:,0],u[:,1]; pa,pb,na,nb=P[a],P[b],N[a],N[b]; m=(pa+pb)/2; d=pb-pa
    m=m+((d*na).sum(1)[:,None]*na*-1+(d*nb).sum(1)[:,None]*nb)/8; n=na+nb; n/=np.linalg.norm(n,axis=1,keepdims=True).clip(1e-9); k=len(P); w=np.zeros((len(u),70),'f4'); r=np.arange(len(u))[:,None]; np.add.at(w,(r,J[a]),W[a]/2); np.add.at(w,(r,J[b]),W[b]/2); jj=np.argsort(-w,1)[:,:4]; ww=np.take_along_axis(w,jj,1); ww/=ww.sum(1,keepdims=True)
    x,y,z=inv[:,0]+k,inv[:,1]+k,inv[:,2]+k; I2=np.concatenate([np.stack([I[:,0],x,z],1),np.stack([x,I[:,1],y],1),np.stack([z,y,I[:,2]],1),np.stack([x,y,z],1)])
    return np.concatenate([P,m]).astype('f4'),np.concatenate([N,n]).astype('f4'),np.concatenate([U_,(U_[a]+U_[b])/2]).astype('f4'),np.concatenate([J,jj]),np.concatenate([W,ww]).astype('f4'),I2
def ship(t,name):
    j,B=rd(U+f'soldier/before/Soldier_{t}.glb'); g,G=rd(S+name+'.glb'); jn=[j['nodes'][i]['name'] for i in j['skins'][0]['joints']]; gn=[g['nodes'][i]['name'] for i in g['skins'][0]['joints']]; ib0=acc(j,B,j['skins'][0]['inverseBindMatrices']); ib1=acc(g,G,g['skins'][0]['inverseBindMatrices']); mp=np.array([jn.index(q) for q in gn]); print(t,'same rest pose',np.abs(ib0[mp]-ib1).max())
    def add(a,ct,ty,mm=False):
        while len(B)%4: B.append(0)
        a=np.ascontiguousarray(a); j['bufferViews'].append(dict(buffer=0,byteOffset=len(B),byteLength=a.nbytes)); B.extend(a.tobytes()); d=dict(bufferView=len(j['bufferViews'])-1,componentType=ct,count=len(a),type=ty)
        if mm: d.update(min=a.min(0).tolist(),max=a.max(0).tolist())
        j['accessors'].append(d); return len(j['accessors'])-1
    new={g['materials'][p['material']]['name']:p for p in g['meshes'][0]['primitives']}; tot=0
    for nd in j['nodes']:
        if 'mesh' not in nd: continue
        p=j['meshes'][nd['mesh']]['primitives'][0]; m=j['materials'][p['material']]['name']
        if m not in new: nd.pop('mesh'); nd.pop('skin',None); print('  left out',m); continue
        A=new[m]['attributes']; P,N,T,J,W=(acc(g,G,A[k]) for k in('POSITION','NORMAL','TEXCOORD_0','JOINTS_0','WEIGHTS_0')); I=acc(g,G,new[m]['indices']).reshape(-1,3).astype(int); J=mp[J.astype(int)]
        if m=='Skin': P,N,T,J,W,I=smooth(P,N,T,J,W.astype('f4'),I)
        tot+=len(I); p['attributes']=dict(POSITION=add(P.astype('<f4'),5126,'VEC3',True),NORMAL=add(N.astype('<f4'),5126,'VEC3'),TEXCOORD_0=add(T.astype('<f4'),5126,'VEC2'),JOINTS_0=add(J.astype('u1'),5121,'VEC4'),WEIGHTS_0=add(W.astype('<f4'),5126,'VEC4')); p['indices']=add(I.astype('<u4').ravel()[:,None],5125,'SCALAR')
    j['buffers']=[dict(byteLength=len(B))]
    # drop what nothing points at any more
    used=set(); [used.update([p['indices'],*p['attributes'].values()]) for i,q in enumerate(j['meshes']) if any(n.get('mesh')==i for n in j['nodes']) for p in q['primitives']]; used.add(j['skins'][0]['inverseBindMatrices']); [used.update((s['input'],s['output'])) for a in j['animations'] for s in a['samplers']]; [used.add(s['inverseBindMatrices']) for s in j['skins']]
    keepm=sorted({n['mesh'] for n in j['nodes'] if 'mesh' in n}); mm={a:i for i,a in enumerate(keepm)}; nb=bytearray(); nv=[]; na=[]; am={}
    for i in sorted(used):
        a=dict(j['accessors'][i]); x=acc(j,B,i)
        while len(nb)%4: nb.append(0)
        nv.append(dict(buffer=0,byteOffset=len(nb),byteLength=x.nbytes)); nb.extend(x.tobytes()); a['bufferView']=len(nv)-1; a.pop('byteOffset',None); am[i]=len(na); na.append(a)
    j['meshes']=[j['meshes'][i] for i in keepm]
    for n in j['nodes']:
        if 'mesh' in n: n['mesh']=mm[n['mesh']]
    for q in j['meshes']:
        for p in q['primitives']: p['indices']=am[p['indices']]; p['attributes']={k:am[v] for k,v in p['attributes'].items()}
    for s in j['skins']: s['inverseBindMatrices']=am[s['inverseBindMatrices']]
    for a in j['animations']:
        for s in a['samplers']: s['input']=am[s['input']]; s['output']=am[s['output']]
    for k in('images','textures','samplers'): j.pop(k,None)
    while len(nb)%4: nb.append(0)
    j['accessors']=na; j['bufferViews']=nv; j['buffers']=[dict(byteLength=len(nb))]; s=json.dumps(j,separators=(',',':')).encode(); s+=b' '*(-len(s)%4); b=struct.pack('<III',0x46546C67,2,28+len(s)+len(nb))+struct.pack('<II',len(s),0x4E4F534A)+s+struct.pack('<II',len(nb),0x004E4942)+bytes(nb)
    open(O+f'Meshes/Soldier_{t}.glb','wb').write(b); open(U+f'export/{t}.glb','wb').write(b); print('  triangles',tot,len(b)//1000,'KB'); l=t.lower(); q=[cv2.IMWRITE_JPEG_QUALITY,95]
    for a,k in(('col','c'),('nor','n'),('orm','a')):
        x=cv2.imread(S+f'{name}_{a}.png'); x=cv2.resize(x,(2048,2048),interpolation=cv2.INTER_AREA) if k=='a' else cv2.LUT(x,(255*(np.arange(256)/255)**.86).round().astype('u1')) if k=='c' else x; cv2.imwrite(O+f'Textures/s_{l}_kit_{k}.jpg',x,q); cv2.imwrite(O+f'Textures/s_{l}_skin_{k}.jpg',cv2.imread(S+f'{name}_h{a}.webp'),q)
    cv2.imwrite(O+f'Textures/s_{l}_kit_k.png',cv2.resize(cv2.imread(S+f'{name}_kind.png',-1),(2048,2048),interpolation=cv2.INTER_AREA)); return json.load(open(S+name+'_mm.json'))['mm']
if __name__=='__main__':
    M=json.load(open(O+'manifest.json')); m=M['materials']
    for t,n in(('CT','ct_a'),('T','t_a')):
        mm=ship(t,n); l=t.lower(); m[f'S_{t}_Kit'].update(map=f's_{l}_kit_c',nor=f's_{l}_kit_n',arm=f's_{l}_kit_a',mask=f's_{l}_kit_k',wear=mm); m[f'S_{t}_Skin'].update(map=f's_{l}_skin_c',nor=f's_{l}_skin_n',arm=f's_{l}_skin_a',face=1)
        for k in('Eyebrows','Eyelashes'): m.pop(f'S_{t}_{k}',None)
    json.dump(M,open(O+'manifest.json','w'))
