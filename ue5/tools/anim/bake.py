from kit import *
import karclips,gunclips
save('karambit',karclips.O)
for k,c in gunclips.O.items(): L=dict(gunclips.G[k]); L['inspect']=c; save(k,L)
print({k:{a:b[1] for a,b in IX[k]['clips'].items()} for k in('ak','deagle','karambit')})
