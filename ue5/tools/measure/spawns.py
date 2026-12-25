import json,subprocess,heapq,sys,itertools
import numpy as np
D='../BlockStrikeUE/Content/Data/Maps/'
def field(h,W,H,src):
    T=np.full(W*H,1e9); q=[(0,s) for s in src]
    for s in src:T[s]=0
    heapq.heapify(q)
    while q:
        m,b=heapq.heappop(q)
        if m>T[b]:continue
        x,y=b%W,b//W
        for dy in(-1,0,1):
            for dx in(-1,0,1):
                if not dx and not dy:continue
                X,Y=x+dx,y+dy
                if not(0<=X<W and 0<=Y<H):continue
                c=Y*W+X
                if h[c]>.45 or (dx and dy and (h[y*W+X]>.45 or h[Y*W+x]>.45)):continue
                n=m+(2**.5 if dx and dy else 1)*2/6
                if n<T[c]-1e-6:T[c]=n;heapq.heappush(q,(n,c))
    return T
def rush(d,T,C):
    s=f"{d['w']} {d['h']}\n"+' '.join(map(str,d['height']))+f"\n{len(T)} {' '.join(map(str,T))}\n{len(C)} {' '.join(map(str,C))}\n"
    return float(subprocess.run(['./contact'],input=s,capture_output=True,text=True).stdout.split()[1])
def load(m):
    d=json.load(open(D+m+'.json')); W,H=d['w'],d['h']; g=''.join(d['grid']); h=d['height']
    return d,W,H,g,h,[i for i,c in enumerate(g) if c=='T'],[i for i,c in enumerate(g) if c=='U']
def stat(d,W,H,g,h,T,C,F):
    a=[min(F[s][i] for i in X) for X in(T,C) for s in 'AB']; return a
if __name__=='__main__':
  for m in sys.argv[1:]:
    d,W,H,g,h,T,C=load(m); F={}
    for s in 'AB': F[s]=field(h,W,H,[i for i,c in enumerate(g) if c==s and h[i]<.45])
    a=stat(d,W,H,g,h,T,C,F); print(m,'now: T to A %.1f B %.1f | CT to A %.1f B %.1f | rush %.1f'%(*a,rush(d,T,C)))
    ct=np.mean([(i%W,i//W) for i in C],0); tt=np.mean([(i%W,i//W) for i in T],0)
    def boxes(c0,lim):
        o=[]
        for w,k in((7,2),(4,3),(3,4),(2,6)):
            for y in range(H-k):
                for x in range(W-w):
                    c=[(y+j)*W+x+i for j in range(k) for i in range(w)]
                    if all(h[i]<.1 and g[i] in ',;.wkTU' for i in c):
                        mv=np.hypot(x+w/2-c0[0],y+k/2-c0[1])
                        if mv<=lim:o.append((mv,c))
        return o
    BT,BC=boxes(tt,14),boxes(ct,14); st=lambda c:[min(F[s][i] for i in c) for s in 'AB']
    ST=[(mv,c,*st(c)) for mv,c in BT];SC=[(mv,c,*st(c)) for mv,c in BC]; R=[]
    for t in ST:
        for c in SC:
            ea,eb=t[2]-c[2],t[3]-c[3]
            cost=sum(max(0,1.2-e)*3+max(0,e-3.5)*1.5 for e in(ea,eb))+abs(ea-eb)*.5+(t[0]+c[0])*.12+max(0,6-min(t[2],t[3]))*1.5
            R.append((cost,t,c))
    R.sort(key=lambda r:r[0]); best=[]; r0=rush(d,T,C)
    for cost,t,c in R[:400]:
        r=rush(d,t[1],c[1])
        best.append((cost+max(0,4.5-r)*3,r,t,c))
    best.sort(key=lambda b:b[0])
    for cost,r,t,c in best[:3]:
        p=lambda k:(k[0]%W,k[0]//W,k[-1]%W,k[-1]//W)
        print('   cost %.1f T box %s CT box %s : T to A %.1f B %.1f | CT to A %.1f B %.1f | rush %.1f'%(cost,p(t[1]),p(c[1]),t[2],t[3],c[2],c[3],r))
