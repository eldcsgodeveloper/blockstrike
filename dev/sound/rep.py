import pickle; from lib import *
B=pickle.load(open('out/B.pkl','rb'))
for b,N in B.items():
    for n,v in N.items():
        x=v[0]; m=x.mean(1) if x.ndim>1 else x; w=m[:int(.3*SR)]; pk=np.abs(m).max(); at=np.abs(m).argmax()/SR*1000
        print(f'{b}.{n:12s} x{len(v)} {len(x)/SR:5.2f}s pk@{at:6.1f}ms rms300 {db(np.sqrt((w**2).mean())):6.1f}',bands(m[:int(.4*SR)]), 'end %.3f'%np.abs(m[-200:]).max())
