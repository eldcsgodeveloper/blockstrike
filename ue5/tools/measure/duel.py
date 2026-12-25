"""Gun duels as the game computes them (BSCharacter::Fire). A man who holds the trigger, tracks a standing target and makes up for part of the pattern."""
import numpy as np, math, sys
G=dict(ak=dict(n=30,i=.1,d=36,base=.12,ps=1,yaw=3.2,fall=.98),m4=dict(n=25,i=.09,d=33,base=.09,ps=.74,yaw=2.2,fall=.98),deagle=dict(n=7,i=.24,d=38,base=.35,ps=0,yaw=0,fall=.92,semi=1))
def pat(g,s):
    p=9.5*(1-math.exp(-s/4.2))*g['ps']; y=.25*math.sin(s*1.7)*min(1,g['ps']) if s<7 else g['yaw']*math.sin((s-7)*.42); return p,y
def run(g,dist,comp,grow,aim=(0,-.25),N=4000,jit=.18,rng=np.random.default_rng(1)):
    # aim: at the chest; target: head circle r .11 at +.42 above chest point, body .2 x .33 ellipse box
    T=[];H=0;S=0
    for _ in range(N):
        hp=100;t=0;s=0
        for k in range(g['n']):
            p,y=pat(g,s); q=pat(g,max(0,s-1))
            inac=g['base']+(s*1.5 if g.get('semi') else min(s,12)*grow); r=inac*math.sqrt(rng.random()); a=rng.random()*2*math.pi
            ey=p*(1-comp)+math.sin(a)*r+rng.normal(0,jit); ex=y*(1-comp)+math.cos(a)*r+rng.normal(0,jit)
            Y=math.tan(math.radians(ey))*dist; X=math.tan(math.radians(ex))*dist; S+=1
            m=0
            if X*X+(Y-.45)**2<.0121: m=4
            elif abs(X)<.2 and -.35<Y<.32: m=1
            elif abs(X)<.17 and -1.1<Y<=-.35: m=.75
            if m: hp-=round(g['d']*m*g['fall']**(dist/12)); H+=1
            if hp<=0: T.append(t);break
            t+=g['i']; s=s+1 if not g.get('semi') else max(0,s+1-3.2*g['i'])
    return len(T)/N, (np.median(T) if T else 9), H/S
if __name__=='__main__':
    for grow in (.06,.03):
        print('random growth per shot',grow)
        for w in G:
            for d in (8,15,25,40):
                print(f'{w:7}{d:3} m',*['comp %d%%: kill %3d%% in %.2fs hits %2d%%'%(c*100,*(lambda r:(r[0]*100,r[1],r[2]*100))(run(G[w],d,c,grow,N=700))) for c in (0,.6,.9)],sep=' | ')
