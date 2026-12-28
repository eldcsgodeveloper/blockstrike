from nades import *
o=pickle.load(open('nadegrips.pkl','rb')); print('scales',np.abs(I.sc-1).max())
for k in ND:
    rot,PP=o[k]; P,Q,S=world(I.sc,I.pos[0],rot); v,n,_=skin('T',P,Q,S); inh=qr(qc(Q[HB]),v-P[HB])
    for f in FN:
        for b,pv in pts(rot,JN[f]):
            real=inh[own==b]; print(k,BN[b],'skin differs by mean %.2f max %.2f'%(np.linalg.norm(real-pv,axis=1).mean(),np.linalg.norm(real-pv,axis=1).max())) if k=='nade' else 0
    # truth: how deep does real skin go into the real mesh
    kv,kn=knife(k); p,q=PP[0]; g=qr(q,kv*SZ[k])+p; gn=qr(q,kn); t=cKDTree(g); fs=np.isin(own,[b for f in FN for b in JN[f]+tail(JN[f][-1])]); d,i=t.query(inh[fs]); s=((inh[fs]-g[i])*gn[i]).sum(1); print(k,'deepest',round(float(s.min()),2),'share inside',(s<-.05).mean().round(2),{BN[b]:round(float(s[own[fs]==b].min()),2) for b in np.unique(own[fs])})
print([BN[b] for b in tail(JN['Middle'][-1])],{BN[b]:int((own==b).sum()) for b in range(NB) if 'RightHandMiddle' in BN[b]})
