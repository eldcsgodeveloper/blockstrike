"""Rounds of real players, made into something a bot can follow: the way he went, where he stopped and which way he looked, and every place a kill was made from. Same rules as FBSPlays::Learn in BSPlays.cpp.
python3 plays.py out.json *.tape"""
import sys,math,json,collections,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import tape
def base(m):
    for s in('_scars','_night','_rain','_snow'): m=m[:-len(s)] if m.endswith(s) else m
    return m
def learn(t,out):
    S=t['snaps']; M=t['men']; key=base(t['map']); P=out.setdefault(key,{'plays':[],'angles':[]})
    for r in t['rounds']:
        for w,m in enumerate(M):
            if m['bot']: continue
            L=[(a,x) for a,s in S if r['from']<=a<=r['to'] for x in s if x['who']==w]
            L=[(a,x) for i,(a,x) in enumerate(L) if not x['bits']&2]
            if len(L)<120: continue
            team=1 if L[0][1]['bits']&128 else 0; Z=L[0][1]['z']; end=L[-1][0]
            ks=[k for k in t['kills'] if k['by']==w and k['man']!=w and r['from']<=k['t']<=end+.1]
            for k in ks:
                a,x=min(L,key=lambda q:abs(q[0]-k['t'])); P['angles']+=[[x['x'],x['y'],round(x['yaw']*360/65536),k['gun']]]
            # where he stood still: a second and more
            st=[]; i=0
            while i<len(L):
                j=i
                while j+1<len(L) and math.hypot(L[j+1][1]['x']-L[i][1]['x'],L[j+1][1]['y']-L[i][1]['y'])<70: j+=1
                d=L[j][0]-L[i][0]
                if d>=1.2 and L[i][0]-r['from']>1.5:
                    ys=[x['yaw']*2*math.pi/65536 for _,x in L[i:j+1]]; yaw=math.degrees(math.atan2(sum(map(math.sin,ys)),sum(map(math.cos,ys))))
                    got=sum(L[i][0]-.5<=k['t']<=L[j][0]+1 for k in ks); st.append((i,d,yaw,got))
                i=max(j,i)+1
            early=[s for s in st if L[s[0]][0]-r['from']<40]
            lived=end-r['from']
            if not early or (not ks and lived<22): continue
            i,d,yaw,got=max(early,key=lambda s:(s[3],s[1]))
            pts=[]; 
            for a,x in L[:i+1]:
                if not pts or math.hypot(x['x']-pts[-1][0],x['y']-pts[-1][1])>260: pts.append((x['x'],x['y']))
            e=(L[i][1]['x'],L[i][1]['y'])
            if math.hypot(e[0]-pts[-1][0],e[1]-pts[-1][1])>40: pts.append(e)
            if len(pts)<4: continue
            P['plays'].append({'t':team,'g':L[i][1]['held'],'k':len(ks),'h':round(min(d,15),1),'y':round(yaw),'at':round(L[i][0]-r['from'],1),'p':[c for q in pts[1:] for c in q]})
if __name__=='__main__':
    out={}
    for f in sys.argv[2:]: learn(tape.load(f),out)
    json.dump(out,open(sys.argv[1],'w'),separators=(',',':'))
    for k,v in out.items(): print(k,len(v['plays']),'plays (T %d, CT %d)'%(sum(p['t']==0 for p in v['plays']),sum(p['t']==1 for p in v['plays'])),len(v['angles']),'angles, kills in them',sum(p['k'] for p in v['plays']),'reach their place after %.0f s, stay %.1f s'%(sorted(p['at'] for p in v['plays'])[len(v['plays'])//2],sorted(p['h'] for p in v['plays'])[len(v['plays'])//2]))
