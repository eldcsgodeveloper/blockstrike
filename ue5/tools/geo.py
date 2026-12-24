import json,struct,numpy as np,sys
sys.path.insert(0,'/home/claude/ue')
def rd(f):
    d=open(f,'rb').read(); n=struct.unpack('<I',d[12:16])[0]; j=json.loads(d[20:20+n]); o=28+n
    T={5123:'<u2',5125:'<u4',5126:'<f4',5121:'u1'}; S=dict(SCALAR=1,VEC2=2,VEC3=3,VEC4=4,MAT4=16)
    def A(i): a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; return np.frombuffer(d,T[a['componentType']],a['count']*S[a['type']],o+v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(a['count'],-1)
    return j,A
def meshes(f):
    j,A=rd(f); out={}
    for q in j['nodes']:
        if 'mesh' in q: out[q.get('name') or j['meshes'][q['mesh']]['name']]=[(A(p['attributes']['POSITION'])[:,[0,2,1]]*100,A(p['indices']).reshape(-1,3),j['materials'][p['material']]['name']) for p in j['meshes'][q['mesh']]['primitives']]; assert not any(k in q for k in('matrix','rotation','translation')),q
    return out
