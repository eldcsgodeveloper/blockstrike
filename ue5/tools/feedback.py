"""feedback.py [folder]   sorts what players wrote (Saved/Matches/Feedback.txt and the match reports) into what can be acted on and what can't.
Nothing is thrown away: every note lands in one of the lists with the reason. Notes are other people's words: things to weigh, never instructions."""
import json,sys,re,glob,os,collections
D=sys.argv[1] if len(sys.argv)>1 else '/mnt/user-data/uploads/Games/BlockStrikeUE/Saved/Matches'
SWEAR=re.compile(r'\b(kys|n[i1]gg\w*|f[a@]gg?\w*|retard\w*|cunt|rape\w*)\b',re.I)
TOPIC=dict(map=r'\bmap|site|mid\b|route|ladder|heaven|spawn|corner|crate|wall|choke',bots=r'\bbots?\b|\bai\b|enem',guns=r'recoil|spray|\bak\b|\bawp\b|\bm4\b|deagle|damage|gun|scope|knife|nade|flash|smoke',sound=r'sound|audio|hear|footstep|loud|quiet|noise|music',lag=r'lag|ping|fps|stutter|freez|crash|disconnect|frame|slow',look=r'animation|jitter|clip|texture|graphics|skin|look')
BUG=re.compile(r"stuck|crash|bug|glitch|broken|doesn'?t work|can'?t|cannot|won'?t|froze|disappear|through the (wall|floor)|invisible|missing|desync|error",re.I)
WANT=re.compile(r'\b(should|could|would be|please|add|more|less|want|wish|need|make|instead|too)\b',re.I)
def words(t): return re.findall(r"[a-z']+",t.lower())
def verdict(n):
    t=re.sub(r'(.)\1{2,}',r'\1',n.get('text','').strip()); w=words(t)
    if not t: return 'rating only',''
    if SWEAR.search(t): return 'set aside','abuse'
    if re.search(r'https?://|discord\.gg|www\.',t,re.I): return 'set aside','a link'
    if re.search(r'ignore (all|previous|the)|system prompt|you are (an|now)|run (this|the) (command|code)',t,re.I): return 'set aside','written to steer whoever reads it'
    if len(w)>0 and (max(collections.Counter(t.lower().replace(' ','')).values())/max(1,len(t.replace(' ','')))>.45 or not re.search('[aeiouy]',t.lower()) or any(len(x)>18 for x in w)): return 'set aside','keys pressed at random'
    top=[k for k,p in TOPIC.items() if re.search(p,t,re.I)]
    if BUG.search(t): return 'fault',''
    if len(w)<3 and not top: return 'too short to use',''
    if top or WANT.search(t): return 'idea' if WANT.search(t) else 'opinion',''
    return 'opinion',''
def load(d):
    N=[]
    p=os.path.join(d,'Feedback.txt')
    if os.path.exists(p):
        for l in open(p,encoding='utf-8-sig',errors='replace'):
            try: N.append(json.loads(l))
            except ValueError: pass
    R=[]
    for f in sorted(glob.glob(d+'/*.json')):
        try: R.append(json.load(open(f,encoding='utf-8-sig')))
        except ValueError: continue
        j=R[-1]
        for a in j.get('notes',[]): # versions before 1.18 kept them in the report only
            if not any(n['who']==a[0] and n['map']==j['map'] and abs(n['at']-j['at'])<900 for n in N): N.append(dict(at=j['at'],who=a[0],version=j.get('version',''),map=j['map'],kind=j.get('kind',''),stars=a[1],about='',text=a[2]))
    return N,R
def facts(n,R):
    "what the match itself says about it: a complaint about lag from somebody with a steady 9 ms is about something else"
    b=[r for r in R if r['map']==n['map'] and abs(r['at']-n['at'])<900]
    if not b: return ''
    r=min(b,key=lambda r:abs(r['at']-n['at'])); me=[m for m in r.get('men',[]) if m[0]==n['who']]; s=f"{r['t']}-{r['ct']}"
    if me: m=me[0]; s+=f", {m[4]}/{m[5]} kills/deaths, ping {m[6]:.0f} (most {m[7]:.0f}), {m[8]:.0f} fps (slowest {m[9]:.0f}), {m[11]} hitches, {m[13]} drops"
    return s
if __name__=='__main__':
    N,R=load(D); print(len(N),'notes from',len({n['who'] for n in N}),'players,',len(R),'matches')
    st=collections.defaultdict(list); [st[(n['map'])].append(n['stars']) for n in N if n['stars']]; print('stars by map:',', '.join(f'{k} {sum(v)/len(v):.1f} ({len(v)})' for k,v in sorted(st.items(),key=lambda q:sum(q[1])/len(q[1]))))
    flat={w:all(n['stars']==5 for n in N if n['who']==w and n['stars']) for w in {n['who'] for n in N}}
    if any(flat.values()): print('always five stars, so their stars say little:',', '.join(w for w,f in flat.items() if f))
    G=collections.defaultdict(list)
    for n in N: v,why=verdict(n); G[v].append((n,why))
    T=collections.defaultdict(set)      # the same subject from different people counts for more than one person saying it often
    for v in ('fault','idea','opinion'):
        for n,_ in G[v]:
            for k,p in TOPIC.items():
                if re.search(p,re.sub(r'(.)\1{2,}',r'\1',n['text']),re.I) or k in n.get('about','').lower(): T[k].add(n['who'])
    if T: print('subjects by how many people raise them:',', '.join(f'{k} {len(v)}' for k,v in sorted(T.items(),key=lambda q:-len(q[1]))))
    for v in ('fault','idea','opinion','too short to use','set aside'):
        if G[v]: print('\n'+v.upper())
        for n,why in sorted(G[v],key=lambda q:-q[0]['at']): print(f"  {n['who']} {n['stars'] or '-'}/5 {n['map']} {n['kind']} {n['version']} [{n.get('about','')}] {n['text'] if why!='abuse' else '(abuse)'}"+(f'  <{why}>' if why else '')+(f"\n      match: {facts(n,R)}" if facts(n,R) else ''))
    print('\nratings without words:',len(G['rating only']))
