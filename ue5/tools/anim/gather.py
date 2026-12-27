import pickle,os
g={};st={}
for k in('m9','bowie','butterfly','flip','stiletto'):
    u,r,s=pickle.load(open(f'seat_{k}.pkl','rb')); g[k]=r; st[k]=s
pickle.dump((g,st),open('grips.pkl','wb'))
n={k:pickle.load(open(f'seat_{k}.pkl','rb'))[1] for k in('he','flash','nade') if os.path.exists(f'seat_{k}.pkl')}
pickle.dump(n,open('nadegrips.pkl','wb')); print(list(n))
