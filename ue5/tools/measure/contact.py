import json,glob,subprocess,os
D='../BlockStrikeUE/Content/Data/Maps/'
for f in sorted(glob.glob(D+'*.json')):
    d=json.load(open(f)); 
    if d['id'].startswith('kill') : continue
    W,H=d['w'],d['h']; g=''.join(d['grid']); h=d['height']; T=[i for i,c in enumerate(g) if c=='T' ];C=[i for i,c in enumerate(g) if c=='U']
    if not T or not C: print(d['id'],'no spawns',sorted(set(g))); continue
    cell=lambda p:int(p[1]//2)*W+int(p[0]//2)
    s=f"{W} {H}\n"+' '.join(map(str,h))+f"\n{len(T)} {' '.join(map(str,T))}\n{len(C)} {' '.join(map(str,C))}\n"
    lab=[]; ai=d.get('ai') or {}
    for S in ('A','B'):
        for k,r in enumerate(ai.get('routes',{}).get(S,[])):
            hold=[cell(x['p']) for q in (S,'mid') for x in ai['cthold'].get(q,[])]
            if not hold: continue
            s+=f"{len(r)} {' '.join(str(cell(p)) for p in r)}\n{len(hold)} {' '.join(map(str,hold))}\n"; lab.append(S+str(k+1))
    o=subprocess.run(['./contact'],input=s,capture_output=True,text=True).stdout.strip().split('\n'); r=o[0].split()
    p=lambda i:f'({int(i)%W},{int(i)//W})'
    print(f"{d['id']:14}{W}x{H} open {int(r[5])*4:5} m2  both rush: {r[1]:>5}s T at {p(r[2])} CT at {p(r[3])}"); 
    for l,x in zip(lab,o[1:]): print('     ',l,x)
