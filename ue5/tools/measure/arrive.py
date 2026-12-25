"""When each side reaches the places it wants: attackers at the end of each route, defenders at each post."""
import sys
from spawns import *
for m in sys.argv[1:]:
    d,W,H,g,h,T,C=load(m); cell=lambda p:int(p[1]//2)*W+int(p[0]//2)
    c=field(h,W,H,C); t=field(h,W,H,T); print(m)
    for S,L in d['ai']['cthold'].items(): print('  CT',S,[ '%.1f (T %.1f)'%(c[cell(p['p'])],t[cell(p['p'])]) for p in L])
    for S,L in d['ai']['routes'].items():
        for r in L:
            x=t[cell(r[0])]
            for p,q in zip(r,r[1:]): x+=field(h,W,H,[cell(p)])[cell(q)]
            print('  T',S,r,'%.1f'%x)
