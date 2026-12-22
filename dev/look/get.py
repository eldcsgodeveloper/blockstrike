import sys,json,os,subprocess,concurrent.futures as cf
B='https://dl.polyhaven.org/file/ph-assets/Models/'
def dl(u,p):
    os.makedirs(os.path.dirname(p),exist_ok=True)
    if os.path.exists(p) and os.path.getsize(p)>200: return True
    r=subprocess.run(['curl','-s','-f','-o',p,u]); return r.returncode==0
def one(i):
    d=f'/tmp/ph/raw/{i}'; g=f'{d}/{i}.gltf'
    if not dl(f'{B}gltf/1k/{i}/{i}_1k.gltf',g): return f'{i} MISSING'
    j=json.load(open(g)); miss=[]
    for b in j['buffers']:
        n=b['uri'].split('/')[-1]
        if not any(dl(f'{B}gltf/{r}/{i}/{n}',f'{d}/{b["uri"]}') for r in ('8k','4k','1k','2k')): miss.append(n)
    for im in j.get('images',[]):
        n=im['uri'].split('/')[-1]; e=n.split('.')[-1]
        if not any(dl(f'{B}{e2}/1k/{i}/{n}',f'{d}/{im["uri"]}') for e2 in (e,'jpg','png')): miss.append(n)
    t=0;mn=[9e9]*3;mx=[-9e9]*3
    for m in j['meshes']:
        for p in m['primitives']:
            t+=j['accessors'][p['indices']]['count']//3; a=j['accessors'][p['attributes']['POSITION']]
            mn=[min(x,y) for x,y in zip(mn,a['min'])]; mx=[max(x,y) for x,y in zip(mx,a['max'])]
    return f"{i}: {t} tris, {len(j['nodes'])} nodes {[n.get('name') for n in j['nodes']][:6]}, size {[round(b-a,2) for a,b in zip(mn,mx)]} {'MISS '+str(miss) if miss else ''}"
with cf.ThreadPoolExecutor(8) as ex:
    for r in ex.map(one,sys.argv[1:]): print(r)
