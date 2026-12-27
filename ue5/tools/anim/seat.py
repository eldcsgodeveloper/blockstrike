"""tries many seats in the palm and keeps the one where every finger finds its place"""
import sys,itertools
from nades import *
import nades,grips,grip
full=dict(PIECE)
def thin(n):
    for b in full: PIECE[b]=(full[b][0][::n],full[b][1][::n])
def score(rot,bar):
    c=0
    for f in FN:
        js=JN[f]
        for b,v in pts(rot,js): d=bar.d(v).min(); c+=9*max(0,-d-.05)+3*max(0,d)*(.3,.7,1)[js.index(b)]
        for i,b in enumerate(js): pass
    pal=bar.d(full[HB][0]).min(); return c+14*max(0,-pal-.25)+4*max(0,pal)
lastbar=[None]; Bar0=grip.Bar
class Spy(Bar0):
    def __init__(s,*a): Bar0.__init__(s,*a); lastbar[0]=s
grip.Bar=Spy
_c=grip.close
def quick(k,cen,axis,edge,**w): w['verbose']=False; return _c(k,cen,axis,edge,**w)
def run(k):
    best=None; thin(6); nade=k in ND
    if nade:
        R0__=nades.Round
        class R2(R0__):
            def __init__(s,*a): R0__.__init__(s,*a); lastbar[0]=s
        nades.Round=R2; nades.close=quick
    G=itertools.product((8.4,9.2,10.),(.4,.9,1.4),(0.,1.2,2.4)) if nade else itertools.product((7.4,8.2,9.),(0.,.5,1.),(0.,))
    base_=dict(grips.SET.get(k,{}))
    def one(fw,dp,up):
        if nade: nades.HOW[k]=(nades.HOW[k][0],fw,up); nades.DEEP=dp; return hold_(k)
        a=dict(m9=(3.1,1.0,16,(2.6,2.6,.6)),bowie=(2.9,.6,16,(2.6,2.6,.6)),butterfly=(2.35,-.4,16,(3.2,1.7,.4)),flip=(2.35,.4,16,(3.2,1.6,.2)),stiletto=(2.2,.2,16,(3.2,1.6,.3)))[k]; s=grips.G_(k,fw=fw,deep=a[0]+dp,along=a[1],tilt=a[2],th=a[3]); grips.SET[k]=s; r=quick(k,**s); return r
    for u in G:
        try: r=one(*u); c=score(r[0],lastbar[0])
        except Exception as e: print(k,u,e); continue
        if best is None or c<best[0]: best=(c,u); print(k,'seat',u,'%.2f'%c,flush=True)
    thin(1); r=one(*best[1]); print(k,'BEST',best[1],'%.2f'%score(r[0],lastbar[0]),{f:[round(float(lastbar[0].d(v).min()),2) for b,v in pts(r[0],JN[f])] for f in FN},'thumb',[round(float(lastbar[0].d(v).min()),2) for b,v in pts(r[0],TH)],'palm',round(float(lastbar[0].d(full[HB][0]).min()),2),flush=True)
    pickle.dump((best[1],r,None if nade else grips.SET[k]),open(f'seat_{k}.pkl','wb'))
if __name__=='__main__':
    for k in sys.argv[1:]: run(k)
