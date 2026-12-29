"""every knife finish of a case on every kind of knife, and pattern numbers for what has a pattern"""
import json,sys
P='/home/claude/ue/BlockStrikeUE/Content/Data/skins.json'
KN=['karambit','m9','butterfly','flip','stiletto','bowie','kestrel']
j=json.load(open(P)); S=[s for s in j['skins'] if '__' not in s['id']]
Q={s['w']:s['q'] for s in S if s['w'] in KN and s.get('fx')}
QF={s['w']:(s['q'],s['b'],s['off']) for s in S if s['w'] in KN and s.get('fx') and s['off']!=[0,0]}
print({k:k in QF for k in KN})
def size(k): q=Q[k]; return q[0],q[2]-q[0]
out=[]; fam={}
for s in S:
    if s['r']=='gold' and s['w'] in KN and s.get('cs') and s.get('fx'): fam.setdefault((s['cs'],s['name']),[]).append(s)
for s in S:
    if s['r']=='gold' and s['w'] in KN and s.get('cs') and s.get('fx'):
        F=fam[(s['cs'],s['name'])]; s['fam']=F[0]['id']; s['gen']=True; out.append(s)
        if s is F[-1]:
            b=F[0]
            for k in KN:
                if any(x['w']==k for x in F): continue
                n=json.loads(json.dumps(b)); n['id']=b['id']+'__'+k; n['w']=k
                if b['off']!=[0,0]:
                    if k in QF: n['q'],n['b'],n['off']=QF[k]
                    else: n['q']=n['b']=Q[k]
                else:
                    n['q']=n['b']=Q[k]; x0,L=size(b['w']); x1,M=size(k)
                    if abs(b['v'][2])>3: n['v'][2]=round(x1+(b['v'][2]-x0)/L*M,5); n['v'][3]=round(b['v'][3]/L*M,5)
                out.append(n)
    else:
        if s.get('fx') in('lx_casehard',) and s['r'] not in('blue',): s['gen']=True
        out.append(s)
j['skins']=out
json.dump(j,open(P,'w'),separators=(',',':'))
print(len(S),'->',len(out),'families',len(fam), {k:len([1 for f in fam if f[0]==k]) for k in {f[0] for f in fam}})
