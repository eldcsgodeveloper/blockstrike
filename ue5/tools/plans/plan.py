import json,random
from collections import deque
from PIL import Image,ImageDraw,ImageFont
D='/home/claude/ue/BlockStrikeUE/Content/Data/'
import glob
Fp=[f for f in glob.glob(D+'Fonts/*') if 'SemiCondensed' in f or 'Condensed' in f]; 
def font(s,b=False):
    c=[f for f in glob.glob(D+'Fonts/*.ttf') if ('Bold' in f or 'SemiBold' in f)==b] or glob.glob(D+'Fonts/*.ttf'); return ImageFont.truetype(sorted(c)[0],s)
# edits: (kind, x0,y0,x1,y1) kinds: o open, w long solid structure, h raised platform, r steps up, l ladder, b boost crates, c cubby
P={
'souk':('Souk',[('w',33,10,36,10,'Long covered stall'),('h',35,5,39,6,'CT heaven over A'),('r',33,5,34,5,''),('l',40,7,40,7,'Ladder'),('c',41,11,41,12,'Cubby'),('w',8,21,8,24,'Long wall through B'),('c',2,24,2,25,'Rat spot'),('b',13,17,13,17,'Boost')]),
'storm':('Sandstorm',[('w',33,8,33,14,'Long wall splits A'),('o',37,18,38,28,'New T route to A'),('o',35,27,38,28,''),('c',40,11,40,12,'Rat spot'),('b',28,8,28,8,'Boost'),('w',6,13,7,13,'Long truck in B'),('h',7,8,11,8,'CT heaven over B'),('r',6,8,6,8,''),('c',1,14,1,15,'Rat spot in B')]),
'foundry':('Foundry',[('o',38,15,38,16,'CT entrance to middle'),('w',36,15,36,16,'Screen, no view into spawn'),('w',22,7,26,7,'Casting line'),('h',29,4,30,6,'CT heaven over A'),('l',29,7,29,7,'Ladder'),('c',19,2,20,2,'Rat spot'),('w',25,28,29,28,'Ladle on rails'),('c',34,30,34,31,'Cubby'),('b',21,24,21,24,'Boost')]),
'hanok':('Hanok',[('w',33,14,35,15,'Pavilion: no view across A'),('h',34,9,38,10,'CT heaven over A'),('r',39,9,39,10,''),('c',41,13,41,14,'Cubby'),('o',30,22,31,26,'New T alley to A'),('w',8,14,8,18,'Long hall: no view across B'),('c',2,18,2,19,'Rat spot'),('l',11,12,11,12,'Ladder to roof'),('h',10,11,11,11,'Roof over B')]),
}
SOL='#wW'
def base(m):
    j=json.load(open(D+'Maps/%s.json'%m)); return [list(r) for r in j['grid']],j
def new(g,ed):
    g=[r[:] for r in g]
    for k,x0,y0,x1,y1,_ in ed:
        for y in range(y0,y1+1):
            for x in range(x0,x1+1):
                g[y][x]={'o':'.','c':'.','w':'W','h':'H','r':'r','l':'L','b':'C'}[k]
    return g
def seen(g,s):
    X,Y=int(s['x']/2),int(s['z']/2);h,w=len(g),len(g[0])
    c=[(x,y) for y in range(Y-7,Y+8) for x in range(X-7,X+8) if 0<=y<h and 0<=x<w and g[y][x] not in '#cCW']
    def see(a,b):
        n=int(max(abs(a[0]-b[0]),abs(a[1]-b[1]))*3)+1
        return all(g[int(round(a[1]+(b[1]-a[1])*i/n))][int(round(a[0]+(b[0]-a[0])*i/n))] not in '#CW' for i in range(n+1))
    R=random.Random(1); v=[see(*R.sample(c,2)) for _ in range(6000)]; return round(100*sum(v)/len(v))
def reach(g,ch):
    h,w=len(g),len(g[0]); d={(x,y):0 for y in range(h) for x in range(w) if g[y][x]==ch}; q=deque(d)
    while q:
        x,y=q.popleft()
        for a,b in((1,0),(-1,0),(0,1),(0,-1)):
            n=(x+a,y+b)
            if n not in d and g[n[1]][n[0]] not in '#cCW': d[n]=d[(x,y)]+1; q.append(n)
    return d
if __name__=='__main__':
    S=15
    for m,(name,ed) in P.items():
        g,j=base(m); n=new(g,ed)
        for k,x0,y0,x1,y1,t in ed:
            was={g[y][x] for y in range(y0,y1+1) for x in range(x0,x1+1)}
            print(m,k,t,(x0,y0,x1,y1),'was',''.join(sorted(was)))
        d=reach(n,'T'); lost=[(x,y) for y in range(len(n)) for x in range(len(n[0])) if n[y][x] not in '#cCW' and (x,y) not in d]
        print('  cut off:',lost); print('  seen', [(s['name'],seen(g,s),'->',seen(n,s)) for s in j['sites']])
        for s in j['sites']:
            k=(int(s['x']/2),int(s['z']/2)); near=lambda q:min((v for (x,y),v in q.items() if abs(x-k[0])+abs(y-k[1])<4),default=None)
            print('  to',s['name'],'T',near(reach(g,'T')),near(d),'CT',near(reach(g,'U')),near(reach(n,'U')))
