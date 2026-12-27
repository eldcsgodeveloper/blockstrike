"""all six knives into the game's data"""
from karfix import *
import pickle
r,_=pickle.load(open('kargrip.pkl','rb'))
for b in [x for f in FN[1:] for x in JN[f]]: K['idle'].rot[:,b]=r[b]
import karclips
O={n:resize(c) for n,c in karclips.O.items()}; O['idle']=resize(K['idle'])
import bladeclips
def put(k,O):
    IX[k]['scale']=SCALE[k]; save(k,O)
if __name__=='__main__':
    put('karambit',O)
    for k,f in bladeclips.ALL.items(): put(k,f())
    print({k:(IX[k].get('scale'),{a:b[1] for a,b in IX[k]['clips'].items()}) for k in SCALE})
    sheet('karambit',O['idle'],[0],'/tmp/k0.jpg',cols=1,W=640,H=360); sheet('karambit',O['inspect'],list(range(0,148,10)),'/tmp/k1.jpg',cols=5,W=400,H=225)
