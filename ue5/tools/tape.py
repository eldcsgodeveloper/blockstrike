"""Reads a recorded match (*.tape). python3 tape.py file.tape  -> who did what, where they stood; --json for everything. Same order as FBSDemo::Turn in BSDemo.cpp."""
import struct,sys,zlib,json,collections
class R:
    def __init__(s,b): s.b=b; s.i=0
    def u(s,f): v=struct.unpack_from('<'+f,s.b,s.i); s.i+=struct.calcsize('<'+f); return v if len(v)>1 else v[0]
    def s(s): n=s.u('B'); v=s.b[s.i:s.i+n].decode('utf8','replace'); s.i+=n; return v
def load(p):
    d=open(p,'rb').read(); m,n=struct.unpack('<II',d[:8]); assert m==0x31524353,'not a tape'; r=R(zlib.decompress(d[8:])); assert len(r.b)==n
    t=dict(map=r.s(),version=r.s(),at=r.u('q'))
    t['men']=[dict(name=r.s(),bot=r.u('B')==1) for _ in range(r.u('i'))]; t['fins']=[r.s() for _ in range(r.u('i'))]
    t['rounds']=[dict(zip(('from','to','planted','won','t','ct','bx','by','bz'),r.u('fffBBBfff'))) for _ in range(r.u('i'))]
    t['kills']=[dict(zip(('t','by','man','gun','team','head'),r.u('fBBBBB'))) for _ in range(r.u('i'))]
    t['events']=[dict(zip(('t','what','by','head','x','y','z'),r.u('fBBBfff'))) for _ in range(r.u('i'))]
    S=[]
    for _ in range(r.u('i')): a,b=r.u('fB'); S.append((a,b))
    N=sum(b for _,b in S); who=r.b[r.i:r.i+N]; r.i+=N; C={}
    for k,f in (('held','B'),('bits','B'),('shots','B'),('fin','B'),('glare','B'),('x','h'),('y','h'),('z','h'),('yaw','h'),('pitch','h')):
        L=r.u('%d%s'%(N,f)); last=collections.defaultdict(int); o=[]
        for w,v in zip(who,L):
            e=last[w]+v; e=e&255 if f=='B' else (e+32768)%65536-32768; last[w]=e; o.append(e)
        C[k]=o
    t['snaps']=[]; j=0
    for a,b in S: t['snaps'].append((a,[dict(who=who[q],**{k:C[k][q] for k in C}) for q in range(j,j+b)])); j+=b
    assert r.i==n,(r.i,n); return t
if __name__=='__main__':
    t=load(sys.argv[1])
    if '--json' in sys.argv: json.dump(t,sys.stdout); sys.exit()
    N=[m['name']+('' if not m['bot'] else ' (bot)') for m in t['men']]; print(t['map'],t['version'],len(t['rounds']),'rounds',len(t['snaps']),'pictures')
    for i,q in enumerate(t['rounds']):
        print('\nround %d  T %d - %d CT  %.0f s  won by %s%s'%(i+1,q['t'],q['ct'],q['to']-q['from'],{0:'T',1:'CT'}.get(q['won'],'?'),'  planted at %.0f s'%(q['planted']-q['from']) if q['planted']>0 else ''))
        P=[s for s in t['snaps'] if q['from']<=s[0]<=q['to']]
        for k in [k for k in t['kills'] if q['from']<=k['t']<=q['to']+3]:
            s=min(P,key=lambda s:abs(s[0]-k['t'])) if P else None; at={m['who']:(m['x']/100,m['y']/100) for m in s[1]} if s else {}
            print('  %3.0f s  %s > %s%s  gun %d  from %s to %s'%(k['t']-q['from'],N[k['by']],N[k['man']],' head' if k['head'] else '',k['gun'],'%.0f,%.0f'%at.get(k['by'],(0,0)),'%.0f,%.0f'%at.get(k['man'],(0,0))))
        for w,m in enumerate(t['men']):
            if m['bot']: continue
            L=[(s[0]-q['from'],x) for s in P for x in s[1] if x['who']==w and not x['bits']&2]
            if L: print('  ',N[w],'walked',' '.join('%.0f:%.0f,%.0f'%(L[k][0],L[k][1]['x']/100,L[k][1]['y']/100) for k in range(0,len(L),200)))
