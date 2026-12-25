import glob
"""Moves where the teams start, without touching a wall (measure/spawns.py says why: defenders have to be able to reach both sites first). Rewrites only the T and U letters of a map's grid. Boxes: first and last square, both included."""
import json,collections
D='/home/claude/ue/BlockStrikeUE/Content/Data/Maps/'
MOVE=dict(harbor_night=((13,27,17,29),(32,1,36,3)),foundry=((2,15,5,17),(40,17,43,19)),hanok=((22,33,26,35),(17,2,20,3)),souk=((29,27,31,30),(20,11,23,13)),villa=((15,27,18,29),(28,3,31,5)),tube=((29,26,32,28),(6,6,12,7)),alpine_snow=((19,26,20,31),(19,1,21,4)))
for m,(t,c) in MOVE.items():
    d=json.load(open(D+m+'.json')); G=[list(r) for r in d['grid']]; W,H=d['w'],d['h']; h=d['height']
    for L in 'TU':
        cells=[(x,y) for y in range(H) for x in range(W) if G[y][x]==L]; near=collections.Counter(G[y+b][x+a] for x,y in cells for a,b in((1,0),(-1,0),(0,1),(0,-1)) if G[y+b][x+a] not in 'TU#ABCDcd'); f=near.most_common(1)[0][0]
        for x,y in cells: G[y][x]=f
    n=[]
    for L,b in (('T',t),('U',c)):
        k=0
        for y in range(b[1],b[3]+1):
            for x in range(b[0],b[2]+1):
                if G[y][x] not in '#ABCDcd' and h[y*W+x]<.1: G[y][x]=L; k+=1
        n.append(k)
    assert min(n)>=6,(m,n)
    d['grid']=[''.join(r) for r in G]; json.dump(d,open(D+m+'.json','w'),separators=(',',':')); print(m,n)

# posts that defenders reach before the attackers: Harbor's old ones at B were on the far side of it
f=[p for p in glob.glob('/home/claude/ue/BlockStrikeUE/Content/Data/Maps/harbor_night.json')][0]; d=json.load(open(f))
d['ai']['cthold']['B']=[{'p':[29,11],'l':[13,19]},{'p':[31,17],'l':[13,19]},{'p':[25,5],'l':[13,19]}]
json.dump(d,open(f,'w'),separators=(',',':'))
# Foundry's middle posts are reached after the attackers get there: those men go straight to a site instead
f=D+'foundry.json'; d=json.load(open(f)); d['ai']['cthold']['mid']=[]; json.dump(d,open(f,'w'),separators=(',',':'))
