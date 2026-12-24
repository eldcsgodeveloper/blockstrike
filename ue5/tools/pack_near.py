"""TP_<k> at the full detail of the first-person guns (exact copies moved into the third-person frame) -> Import9. Same material names as Import3."""
s=open('pack_vm.py').read(); s=s.replace("O='Import3/'\"","O='Import9/'\"").replace("rmtree('Import3'","rmtree('Import9'").replace("OUT='BlockStrikeUE/Content/Data/VM/'","OUT='/tmp/vmtrash/'").replace("open(V+f'tp_{k}.json')","open(V+f'tp_{k}.json')")
a=s.index("    T=json.load(open(V+f'tp_{k}.json'))"); b=s.index('FILES=[]')
new='''    T=json.load(open(V+f'tp_{k}.json')); old=[q for q in (prim(r,k) for r in T) if len(q[6])]
    if k in('he','flash','nade'): continue
    pre=G+('k_' if k in 'karambit m9 butterfly flip stiletto bowie'.split() else '')+k; frames=[]; use=[]; own=[{},{}]; nam={}
    for g,D in ((rglb(pre+'.glb'),J['rigid']),(rglb(pre+'_far.glb'),T)):
        best=None
        for i,d in enumerate(D):
            p=arr(d['p'],'<f4',3).astype('f8')
            for n,v in g:
                if len(v)==len(p) and len(p)>20:
                    A,e=fit(v,p)
                    if e<1e-5:
                        if D is J['rigid'] and i not in use: use.append(i); nam[i]=n
                        Q=np.eye(4); Q[:3,:3]=A[:3].T; Q[:3,3]=A[3]; own[0 if D is J['rigid'] else 1][n]=Q
                        if best is None or len(p)>best[0]: best=(len(p),A)
        M=np.eye(4); M[:3,:3]=best[1][:3].T; M[:3,3]=best[1][3]; frames.append(M)
    P_=[]
    for i in use:
        C_=own[1].get(nam[i],frames[1])@np.linalg.inv(own[0].get(nam[i],frames[0])) if k=='butterfly' and nam[i] in own[1] else frames[1]@np.linalg.inv(frames[0]); N_=np.linalg.inv(C_[:3,:3]).T
        r=dict(J['rigid'][i]); p=arr(r['p'],'<f4',3); n=arr(r['q'],'<f4',3); p2=(p@C_[:3,:3].T+C_[:3,3]).astype('<f4'); n2=n@N_.T; n2=(n2/(np.linalg.norm(n2,axis=1,keepdims=True)+1e-12)).astype('<f4')
        r['p']=base64.b64encode(p2.tobytes()).decode(); r['q']=base64.b64encode(n2.tobytes()).decode(); r['det']=bool(r['det'])!=(np.linalg.det(C_[:3,:3])<0); q=prim(r,k)
        if len(q[6]): P_.append(q)
    a0=np.concatenate([q[1] for q in old]); a1=np.concatenate([q[1] for q in P_]); print('  ',k,len(P_),'parts',sum(len(q[6]) for q in P_),'tris, box off by mm',np.abs(np.r_[a0.min(0)-a1.min(0),a0.max(0)-a1.max(0)]).max().round(4)*1000)
    MS.append((f'TP_{k}',P_))
'''
s=s[:a]+new+s[b:]; s=s.replace("ship('Guns',MS)","MS=[m for m in MS if m[0].startswith('TP_')]; ship('Near',MS)"); s=s[:s.index('# ---- the arms')]
from near import glb as rglb,fit
exec(s)
import json; V3=json.load(open('Import3/vm.json')); V5=json.load(open('Import5/vm.json')); used={n[0] for _,L in MS for n in L}; print('names missing',[u for u in used if u not in V5['materials']],[u for u in used if u not in V3['materials']]); print({MAT[u]['mode'] for u in used},FILES)
json.dump(FILES,open('Import9/near.json','w'))
