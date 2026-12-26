"""Puts every sound where its picture is: walks each shot's own clock the way the game did."""
import json
J=json.load(open('edit.json')); R={s['name']:s for s in json.load(open('../BlockStrikeUE/Content/Data/reel.json'))['shots']}
def clock(s,n=200):
    sp=s.get('speed',[0,1]); T=[]; t=0
    for f in range(n):
        o=f/60; p=sp[1]
        for i in range(0,len(sp)-3,2):
            if o>=sp[i]: q=min(1,max(0,(o-sp[i])/(sp[i+2]-sp[i]))); q=q*q*(3-2*q); p=sp[i+1]+(sp[i+3]-sp[i+1])*q
        t+=p/60; T.append(t)
    return T
G={0:'ak',2:'m4',4:'awp'}; E=[]
for c in J['shots']:
    n=c['shot']; s=R[n]; T=clock(s); at=J['cuts'][n]
    def when(t):
        f=next((i for i,x in enumerate(T) if x>=t),1e9); q=(f-c['from'])/c['rate']/60; return at+q if 0<=q<c['len']-.01 else None
    k=0; fl=[]
    for m in s.get('men',[]):
        for f in m.get('fire',[]):
            w=when(f)
            if w is None: continue
            g=G[m['gun']]; E.append(dict(kind='shot',take=f"near_{g}_{k%(2 if g=='awp' else 3)}",at=w,gain={'ak':.75,'m4':.7,'awp':1.25}[g],pan=-.25 if g=='ak' else .25 if g=='m4' else 0)); k+=1; fl.append(round((w-at)*60))
            if g=='awp': E.append(dict(kind='x',take='tail_alley_awp_0',at=w,gain=.8)); E.append(dict(kind='x',take='hand_bolt_awp_0',at=w+.25,gain=.5,cut=.35))
        if m.get('dieAt'):
            w=when(m['dieAt'])
            if w: E+= [dict(kind='x',take='far_awp_0',at=w-.02,gain=.7,pan=.5),dict(kind='x',take='body_hit_0',at=w,gain=1.),dict(kind='x',take='body_die_1',at=w+.05,gain=.5),dict(kind='x',take='body_drop_0',at=w+.52,gain=.8)]
    if fl: c['flash']=fl
    H=s.get('hits',[])
    for i in range(0,len(H),7):
        w=when(H[i])
        if w: E+=[dict(kind='x',take=f'imp_rock_{(i//7)%5}',at=w,gain=.9,pan=-.4),dict(kind='x',take=f'far_ak_{(i//7)%3}',at=w,gain=.55,pan=.4)]
    if n=='walk': E.append(dict(kind='steps',at=at+.15,n=5,every=.40,gain=.75))
    if 'beepEvery' in s and n in('pulse','hands','last'):
        ev=s['beepEvery']; off=s.get('beepOff',99); i=0
        while i*ev<min(off,9):
            w=when(max(i*ev,.017))
            if w is not None: E.append(dict(kind='beep',at=w,gain=1. if n!='last' else .9+.05*i))
            i+=1
    if n=='hands': E+=[dict(kind='x',take='hand_dry_0',at=at+.30,gain=.6),dict(kind='x',take='hand_dry_0',at=at+.95,gain=.45)]
    if n=='eye': E.append(dict(kind='breath',at=at+.1,gain=1.))
    if n=='steel': E+=[dict(kind='x',take='hand_zoom_0',at=at+.12,gain=.9)]
    if n=='brass': E+=[dict(kind='x',take='imp_case_%d'%(i%3),at=at+.10+.17*i,gain=.55,pan=.4*(-1)**i) for i in range(4)]
    if n=='last': E+=[dict(kind='x',take='hand_zoom_0',at=at+.2,gain=.5),dict(kind='x',take='blade_clink_0',at=at+(2.2*60-c['from'])/60-.03,gain=1.)]
J['events']=E; json.dump(J,open('edit.json','w'),indent=1); print(len(E),[ (e['kind'],round(e['at'],2)) for e in E if e['kind']=='beep'])
