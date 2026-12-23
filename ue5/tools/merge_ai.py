"""adds what the bots and bullets need to every map file: routes, places to hold, cover that bullets get through, what the ground is made of"""
import json,os
for d in ('Import2/Data/Maps/','BlockStrikeUE/Content/Data/Maps/'):
    for f in sorted(os.listdir(d)):
        m=json.load(open(d+f)); k=f[:-5]
        p=f'export/maps/{k}.pen.json'; a=f'export/maps/{k}.ai.json'
        if os.path.exists(p):
            r=json.load(open(p)); n=sorted(set(r['sf'])); m['pen']=[x for q in r['pen'] for x in q]; m['surfs']=n; m['surf']=''.join(chr(97+n.index(s)) for s in r['sf'])
        if k.startswith('killhouse'):
            W,H=m['w'],m['h']; G=m['grid']; m['pen']=[x for z in range(H) for i in range(W) for x in ([z*W+i,72,0] if G[z][i]=='C' else [z*W+i,50,0] if G[z][i]=='c' else [z*W+i,66,0] if G[z][i]=='#' and 0<i<W-1 and 0<z<H-1 else [])]; m['surfs']=['concrete']; m['surf']='a'*(W*H)
        if os.path.exists(a): m['ai']=json.load(open(a))
        if k=='alpine_snow': m['surfs']=['snow' if s=='sand' else s for s in m['surfs']]
        json.dump(m,open(d+f,'w'),separators=(',',':')); print(f,len(m.get('pen',[]))//3,m.get('surfs'),'ai' in m)
