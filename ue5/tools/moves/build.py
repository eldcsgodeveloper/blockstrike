"""Every soldier move of the Unreal game, for both men. python3 build.py [look]  -> Import/Meshes/Soldier_*.glb with the clips, Source/BlockStrike/BSMoves.inc with their facts."""
import sys,json,struct,numpy as np,os
from fit import *
DIR=['Fwd','Fwd_Right','Right','Bwd_Right','Bwd','Bwd_Left','Left','Fwd_Left']; ID=np.array([0,0,0,1.])
def mean_q(Q): q=np.where((Q*Q[:1]).sum(-1,keepdims=True)<0,-Q,Q).mean(0); return q/np.linalg.norm(q)
def bas(r,name,g,hold):
    """how he carries the gun: chest and head against the world, the hand against the chest"""
    q,hp,_,_=fit(r,name,g,hold=hold); P,Q=r.fk(q,hp); I=r.I; c=mean_q(Q[:,I['Spine2']]); f,u=gun_axes(g); fw=qr(Q[:,I['RightHand']],f).mean(0); up=qr(Q[:,I['RightHand']],u).mean(0)
    yaw=np.degrees(np.arctan2(fw[0],fw[2])); fix=ax([0,1,0],-yaw); off=qr(qc(Q[:,I['Spine2']]),P[:,I['RightHand']]-P[:,I['Spine2']]).mean(0); L=np.array([mean_q(q[:,i]) for i in range(len(r.N))])
    return dict(chest=c,off=off,head=mean_q(Q[:,I['Head']]),L=L,hand=qm(basis(np.array([0,0,1.]),np.array([0,1.,0])),qc(basis(f,u))),lead=qr(c,off))
def upper(r,q,hp,b,dev=.5,sway=.3,drop=0.,lean=0.,pitch=0.,look=0.):
    """hips and legs as they are; the back, arms and gun on the aim, moving with the hips"""
    I=r.I; P,Q=r.fk(q,hp); s=Q[:,I['Spine2']]; d=qm(s,qc(mean_q(s))); d=np.where(d[:,3:]<0,-d,d); D=slerp(np.tile(ID,(len(q),1)),d,dev); chest=qm(D,qm(ax([1,0,0],lean),b['chest'])); hip=Q[:,I['Hips']]
    for n in range(len(r.N)):
        if r.N[n].startswith(('Left','Right')) and not any(k in r.N[n] for k in('Leg','Foot','Toe')) or r.N[n] in('Jaw','Neck'): q[:,n]=b['L'][n]
    # the back shares the turn between hips and chest
    ref=[r.ref_Q[I[k]] for k in('Hips','Spine','Spine1','Spine2')]; dh=qm(hip,qc(ref[0])); dc=qm(chest,qc(ref[3])); W={'Hips':hip}
    for k,n in enumerate(('Spine','Spine1','Spine2')): W[n]=qm(slerp(dh,dc,(.3,.68,1.)[k]),ref[k+1]); a='Hips' if n=='Spine' else ('Spine','Spine1')[k-1]; q[:,I[n]]=qm(qc(W[a]),W[n])
    P,Q=r.fk(qn(q),hp); D2=slerp(np.tile(ID,(len(q),1)),d,sway); to=P[:,I['Spine2']]+qr(chest,b['off'])+np.array([0,-drop,0]); hq=qm(D2,qm(ax([1,0,0],-pitch),b['hand'])); ik(P,Q,I,'RightArm','RightForeArm','RightHand',to); Q[:,I['RightHand']]=hq
    hd=qm(D2,qm(ax([1,0,0],look),b['head'])); Q[:,I['Neck']]=qm(slerp(qm(Q[:,I['Spine2']],qc(r.ref_Q[I['Spine2']])),qm(hd,qc(r.ref_Q[I['Head']])),.45),r.ref_Q[I['Neck']]); Q[:,I['Head']]=hd
    q2=r.local(Q)
    for i,n in enumerate(r.N):
        if n in('Neck','Head','RightArm','RightForeArm','RightHand'): q[:,i]=q2[:,i]
    return qn(q),hp
def legs(r,q,hp,dy=0.,wide=0.,toe=0.,fwd=0.,pitch=0.,stride=1.,both=None):
    """moves the hips and lets the legs bend for it; the feet stay on their paths. both: x,z shifts of left and right foot"""
    I=r.I; P,Q=r.fk(q,hp); T={}
    for s,k in(('Left',1),('Right',-1)):
        t=P[:,I[s+'Foot']].copy(); m=t.mean(0); t[:,0]=m[0]+(t[:,0]-m[0])*stride+k*wide; t[:,2]=m[2]+(t[:,2]-m[2])*stride
        if both: t[:,0]+=both[0 if k>0 else 2]; t[:,2]+=both[1 if k>0 else 3]
        T[s]=(t,qm(ax([0,1,0],k*toe),Q[:,I[s+'Foot']]),Q[:,I[s+'ToeBase']])
    hp=hp+np.array([0,dy,fwd]); q=q.copy(); q[:,I['Hips']]=qm(ax([1,0,0],pitch),q[:,I['Hips']]); P,Q=r.fk(q,hp)
    for s in('Left','Right'):
        t,fq,tq=T[s]; k=1 if s=='Left' else -1; ik(P,Q,I,s+'UpLeg',s+'Leg',s+'Foot',t,pole=np.array([k*.22,.1,1.])); Q[:,I[s+'Foot']]=fq
    knees(r,P,Q); q2=r.local(Q)
    for i,n in enumerate(r.N):
        if any(k in n for k in('UpLeg','Leg','Foot')): q[:,i]=q2[:,i]
    return qn(q),hp
def gait(r,q,hp,name):
    """cycles in the clip, and where in it the left foot lands"""
    P,_=r.fk(q,hp); d=DIR.index(name.split('_',3)[-1] if name.count('_')>2 else name); a=np.radians(d*45); v=np.array([-np.sin(a),0,np.cos(a)]); y=(P[:,r.I['LeftFoot']]-P[:,r.I['RightFoot']])@v; y=y[:-1]-y[:-1].mean(); S=np.fft.rfft(y); n=int(np.abs(S[1:8]).argmax()+1); top=((-np.angle(S[n])/(2*np.pi))%1)/n
    z=P[:-1,r.I['LeftFoot']]@v; g=np.gradient(z)*60; h=P[:-1,r.I['LeftFoot'],1]; low=h<np.percentile(h,30); return n,top,float(-np.median(g[low]))
def loop(q,hp,k=6):
    """the last frames lead back into the first"""
    F=len(q); w=np.linspace(0,1,k+1)[1:]; w=w*w*(3-2*w)
    dq=qm(qc(q[-1]),q[0]); dq=np.where(dq[:,3:]<0,-dq,dq); dh=hp[0]-hp[-1]
    for i in range(k): j=F-k+i; q[j]=qm(q[j],slerp(np.tile(ID,(q.shape[1],1)),dq,w[i])); hp[j]=hp[j]+dh*w[i]
    return qn(q),hp
def make(t):
    r=Rig(t); O={}; I=r.I; B=bas(r,'MF_Rifle_Walk_Fwd','ak','rifle'); Bi=bas(r,'MF_Rifle_Idle_ADS','ak','rifle'); Bp=bas(r,'MF_Pistol_Idle_ADS','deagle','pistol'); BB=dict(B); BB['chest']=slerp(B['chest'],Bi['chest'],.35); BB['off']=B['off']; BP=dict(Bp); BP['chest']=qm(ax([1,0,0],7),Bp['chest'])
    def put(n,q,hp,cyc=0,lead=0.,v=0.,L=None): O[n]=dict(q=q,hp=hp,cyc=cyc,lead=lead,v=v)
    for w,cl,g,b in(('r','Rifle','ak',BB),('p','Pistol','deagle',BP),('k','Unarmed',None,None)):
        for m,mv in(('j','Jog'),('w','Walk')):
            for d,dn in enumerate(DIR):
                n=f'MF_{cl}_{mv}_{dn}'; q,hp,_,L=fit(r,n,g,hold={'r':'rifle','p':'pistol','k':'pistol'}[w]); cy,le,v=gait(r,q,hp,dn)
                if w=='r' and m=='w': q,hp=legs(r,q,hp,dy=.055)
                if b: q,hp=upper(r,q,hp,b,dev=.45 if m=='j' else .7,sway=.25 if m=='j' else .5,drop=.035 if m=='j' else 0,lean=4 if m=='j' and d in(0,1,7) else 0)
                q,hp=loop(q,hp); put(w+m+str(d),q,hp,cy,le,v)
    # standing: knees soft, left foot ahead, the gun in the shoulder
    for w,n,g,b in(('r','MF_Rifle_Idle_ADS','ak',BB),('p','MF_Pistol_Idle_ADS','deagle',BP)):
        q,hp,_,_=fit(r,n,g,hold='rifle' if w=='r' else 'pistol'); q,hp=q[:361],hp[:361]; q,hp=legs(r,q,hp,dy=-.05,toe=7,both=(.03,.13,-.05,-.13)); b2=dict(b); b2['chest']=slerp(b['chest'],(Bi if w=='r' else Bp)['chest'],.45); q,hp=upper(r,q,hp,b2,dev=1.,sway=1.); q,hp=loop(q,hp,40); put(w+'idle',q,hp)
    # the knife: a guard, blade hand ahead, left hand up by the chest
    q=O['pidle']['q'].copy(); hp=O['pidle']['hp'].copy(); P,Q=r.fk(q,hp); hq=Q[:,I['RightHand']].copy(); s=P[:,I['Spine2']]; ik(P,Q,I,'RightArm','RightForeArm','RightHand',s+[-.14,-.10,.36],pole=[-.6,-1,-.2]); Q[:,I['RightHand']]=qm(ax([0,1,0],14),qm(ax([1,0,0],8),hq)); ik(P,Q,I,'LeftArm','LeftForeArm','LeftHand',s+[.17,-.03,.27],pole=[.7,-1,-.1]); Q[:,I['LeftHand']]=qm(Q[:,I['LeftForeArm']],qm(ID,qm(qc(r.ref_Q[I['LeftForeArm']]),r.ref_Q[I['LeftHand']])))
    q=r.local(Q)
    for f in range(len(q)): fingers(r,q[f],'Left',.35)
    put('kidle',q,hp); c=mean_q(Q[:,I['Spine2']]); BK=dict(chest=qm(ax([1,0,0],5),c),off=qr(qc(Q[:,I['Spine2']]),P[:,I['RightHand']]-s).mean(0),head=mean_q(Q[:,I['Head']]),L=np.array([mean_q(q[:,i]) for i in range(len(r.N))]),hand=mean_q(Q[:,I['RightHand']]))
    for d in range(8): o=O[f'kw{d}']; o['q'],o['hp']=upper(r,o['q'],o['hp'],BK,dev=.7,sway=.5)
    # low: the walks again with the hips down
    for w,cl,g,b in(('r','Rifle','ak',BB),('p','Pistol','deagle',BP)):
        low=.60
        for d,dn in enumerate(DIR):
            q,hp,_,_=fit(r,f'MF_{cl}_Walk_{dn}',g,hold='rifle' if w=='r' else 'pistol'); cy,le,v=gait(r,q,hp,dn); y=hp[:,1].mean(); q,hp=legs(r,q,hp,dy=low-y,wide=.035,pitch=14,stride=.82,fwd=-.05); q,hp=upper(r,q,hp,b,dev=.5,sway=.4,lean=2); q,hp=loop(q,hp); put(w+'c'+str(d),q,hp,cy,le,v*.82)
        O[w+'cidle']=kneel(r,b,g,w)
    O['plant']=work(r,True); O['defuse']=work(r,False)
    for n,s in(('jump',None),):
        for w,cl,b in(('r','Rifle',BB),('p','Rifle',BP)):
            qs=[];hs=[]
            for c in('MM_Rifle_Jump_Start','MM_Rifle_Jump_Apex','MM_Rifle_Jump_Fall_Loop'):
                q,hp,_,_=fit(r,c); 
                if 'Loop' in c: q,hp=q[:40],hp[:40]
                qs.append(q);hs.append(hp)
            q=np.concatenate(qs); hp=np.concatenate(hs); hp[:,1]=hp[:,1].clip(.93,1.02); 
            k=np.ones(9)/9; hp=np.stack([np.convolve(np.pad(hp[:,i],4,'edge'),k,'valid') for i in range(3)],1); q,hp=upper(r,q,hp,b,dev=.5,sway=.4); put(w+'jump',q,hp)
    for n,s in(('hitB','MM_HitReact_Back_Med_01'),('hitH','MM_HitReact_Front_Hvy_01'),('hit1','MM_HitReact_Front_Lgt_01'),('hit2','MM_HitReact_Front_Lgt_02'),('hit3','MM_HitReact_Front_Med_01'),('hit4','MM_HitReact_Front_Med_02')): q,hp,_,_=fit(r,s); put(n,q,hp)
    for n,s in(('dBack','MM_Death_Back_01'),('dGut','MM_Death_Front_01'),('dSpinL','MM_Death_Front_02'),('dSpinR','MM_Death_Front_03'),('dLeft','MM_Death_Left_01'),('dRight','MM_Death_Right_01')): q,hp,_,_=fit(r,s,None,hold='dead'); put(n,q,hp)
    return r,O
def pose(r,hips,hq,feet,chest,head,hands,base):
    """one frame from where things are: hips, chest and head turns (degrees: pitch, yaw, roll), feet and hands (place, turn)"""
    I=r.I; q=base.copy()[None]; hp=np.array([hips],'f8'); E=lambda e: qm(ax([0,1,0],e[1]),qm(ax([1,0,0],e[0]),ax([0,0,1],e[2]))); q[:,I['Hips']]=qm(E(hq),r.ref_Q[I['Hips']]); W=qm(E(hq),ID); C=E(chest); a=q[:,I['Hips']]
    for k,n in enumerate(('Spine','Spine1','Spine2')): w=qm(slerp(E(hq),C,(.33,.68,1.)[k]),r.ref_Q[I[n]]); q[:,I[n]]=qm(qc(a),w); a=w[None] if w.ndim==1 else w
    q=qn(q); P,Q=r.fk(q,hp); Q[:,I['Neck']]=qm(slerp(C,E(head),.5),r.ref_Q[I['Neck']]); Q[:,I['Head']]=qm(E(head),r.ref_Q[I['Head']])
    for s,k in(('Left',1),('Right',-1)):
        p,e,pole=feet[s][:3]; ik(P,Q,I,s+'UpLeg',s+'Leg',s+'Foot',np.array([p],'f8'),pole=np.array(pole,'f8')); Q[:,I[s+'Foot']]=qm(E(e),r.ref_Q[I[s+'Foot']]); Q[:,I[s+'ToeBase']]=qm(E(feet[s][3] if len(feet[s])>3 else e),r.ref_Q[I[s+'ToeBase']])
    knees(r,P,Q); q=r.local(Q); P,Q=r.fk(q,hp)
    if hands:
        for s,k in(('Left',1),('Right',-1)):
            p,hqq,pole=hands[s]; ik(P,Q,I,s+'Arm',s+'ForeArm',s+'Hand',np.array([p],'f8'),pole=np.array(pole,'f8')); Q[:,I[s+'Hand']]=hqq
        q=r.local(Q)
    return qn(q)[0],hp[0]
KF=lambda r,x=.13:{'Left':([x,r.ref_P[r.I['LeftFoot']][1],.30],(0,8,0),(.18,.3,1)),'Right':([-.15,.125,-.30],(62,-12,0),(-.10,-1,.55),(8,-12,0))}
def kneel(r,b,g,w):
    """down on the right knee, left foot ahead, gun in the shoulder; breathing"""
    base=b['L']; F=241; q=[];hp=[]
    for f in range(F):
        s=np.sin(2*np.pi*f/(F-1)); s2=np.sin(4*np.pi*f/(F-1)+1); a,h=pose(r,[-.01+.004*s,.535+.003*s2,-.07],(6,-14,0),KF(r),(14+.7*s2,-10+.5*s,0),(0,0,0),None,base); q.append(a);hp.append(h)
    q=np.array(q);hp=np.array(hp); I=r.I; P,Q=r.fk(q,hp); b2=dict(b); b2['chest']=slerp(b['chest'],mean_q(Q[:,I['Spine2']]),.35); q,hp=upper(r,q,hp,b2,dev=1.,sway=.8); return dict(q=q,hp=hp,cyc=0,lead=0,v=0)
def fingers(r,q,side,curl,index=None,thumb=None):
    """curl 0 open .. 1 fist, about the axis the grip poses bend round"""
    I=r.I
    for f in('Index','Middle','Ring','Pinky'):
        c=index if f=='Index' and index is not None else curl
        for j,m in((1,62),(2,85),(3,50)): b=f'{side}Hand{f}{j}'; i=I[b]; h=I[side+'Hand']; pn=np.cross(r.ref_P[I[side+'HandIndex1']]-r.ref_P[h],r.ref_P[I[side+'HandPinky1']]-r.ref_P[h])*(-1 if side=='Left' else 1); a=np.cross(r.ref_P[I[b[:-1]+str(j+1)]]-r.ref_P[i],pn); q[i]=qm(r0(r,i),ax(qr(qc(r.ref_Q[i]),a/np.linalg.norm(a)),c*m))
    return q
def r0(r,i): a=r.par[i]; return qm(qc(r.ref_Q[a]),r.ref_Q[i])
def work(r,plant):
    """on one knee over the bomb. plant: takes it out, sets it down, arms it, shuts it (3.2 s). defuse: opens it, works on the wires (5 s)"""
    L=3.2 if plant else 5.; F=int(L*30)*2+1; base=r.sample('pidle')[0][0]; I=r.I; q=[];hp=[]; rs=np.random.RandomState(4)
    def key(t,ks): # smooth keys
        T=[k[0] for k in ks]; V=np.array([k[1] for k in ks],'f8'); i=min(max(np.searchsorted(T,t,'right')-1,0),len(T)-2); u=np.clip((t-T[i])/(T[i+1]-T[i]),0,1); u=u*u*(3-2*u); return V[i]*(1-u)+V[i+1]*u
    def hq(side,down,turn,roll=0): # palm down hand: fingers ahead and down
        k=1 if side=='Left' else -1; f=qr(ax([0,1,0],turn),qr(ax([1,0,0],down),np.array([0,0,1.]))); up=qr(ax([0,1,0],turn),qr(ax([1,0,0],down),qr(ax([0,0,1],roll*k),np.array([0,1.,0])))); B=basis(f,up); i=I[side+'Hand']; m=I[side+'HandMiddle1']; rf=r.ref_P[m]-r.ref_P[i]; c=np.cross(r.ref_P[I[side+'HandIndex1']]-r.ref_P[i],r.ref_P[I[side+'HandPinky1']]-r.ref_P[i])*k; return qm(B,qm(qc(basis(rf,c/np.linalg.norm(c))),r.ref_Q[i]))
    by=.13; bz=.47
    for n in range(F):
        t=n/60
        if plant:
            low=key(t,[(0,.0),(.5,1),(3.0,1),(3.2,.92)]); lh=key(t,[(0,(.16,.42,.30)),(.35,(.13,.40,.34)),(.75,(.12,by+.10,bz)),(1.2,(.135,by+.07,bz-.01)),(2.7,(.135,by+.07,bz-.01)),(2.85,(.11,by+.13,bz)),(3.2,(.11,by+.12,bz))])
            tap=0.
            for k in range(2,8):
                u=(t-k*.42)/.085; tap+=np.exp(-u*u) if t<2.8 else 0
            j=int(max(0,(t-.2)/.42)); dx=[0,.02,-.015,.01,-.02,.015,0,0,0][min(j,8)]; rh=key(t,[(0,(-.16,.42,.28)),(.35,(-.10,.40,.34)),(.75,(-.10,by+.11,bz)),(1.0,(-.05,by+.13,bz-.02)),(2.65,(-.05,by+.13,bz-.02)),(2.85,(-.06,by+.16,bz+.02)),(3.0,(-.06,by+.10,bz+.02)),(3.2,(-.09,by+.16,bz-.02))])+np.array([dx if 1<t<2.6 else 0,-.028*tap,0]); ci=key(t,[(0,(.35,.35)),(.75,(.45,.45)),(1.0,(.12,.75)),(2.65,(.12,.75)),(2.85,(.1,.12)),(3.2,(.2,.2))]); nod=3*tap; bend=34+22*low
        else:
            low=1; wob=np.sin(t*2.3)*.5+np.sin(t*5.1+1)*.3; cut=sum(np.exp(-((t-k)/.10)**2) for k in(2.8,)) ; tw=np.sin(t*2*np.pi/.7); lh=np.array([.10,by+.09,bz+.0])+np.array([.006*np.sin(t*1.7),.004*np.sin(t*3.1),.006*np.cos(t*1.3)]); rh=key(t,[(0,(-.09,.30,.36)),(.45,(-.05,by+.12,bz-.02)),(2.5,(-.045,by+.11,bz)),(2.75,(-.01,by+.10,bz+.02)),(3.0,(-.05,by+.13,bz-.02)),(5,(-.05,by+.12,bz-.01))])+np.array([.007*tw,.005*np.sin(t*9),.008*np.cos(t*2*np.pi/.7)]); ci=np.array([.45+.2*cut,.6]); nod=2*wob; bend=57+2*wob
        s=np.sin(2*np.pi*t/3.); y=.535+.004*s; h=[-.0,y-.035,-.0]; ch=(bend,-4+1.5*s,1.5*np.sin(t*1.9)); hd=((52 if plant else 58)+nod,-3+2*np.sin(t*1.1),2*np.sin(t*.8)); tl=12*np.sin(t*2*np.pi/.7) if not plant else 0
        a,hh=pose(r,h,(24,-10,0),KF(r,.19),ch,hd,{'Left':(lh+[0,.0,-.10],hq('Left',28,-28,18),(.9,-.5,-.5)),'Right':(rh+[0,.03,-.115],hq('Right',38,22,10+tl),(-.9,-.5,-.5))},base)
        a=fingers(r,a,'Left',.45); a=fingers(r,a,'Right',float(ci[1]),float(ci[0])); q.append(a);hp.append(hh)
    return dict(q=np.array(q),hp=np.array(hp),cyc=0,lead=0,v=0)
KEEP=('throw','dieF','dieB')
def ship(t,r,O):
    """the man as he is, with the new clips instead of the old"""
    f=f'/home/claude/ue/BlockStrikeUE/Import/Meshes/Soldier_{t}.glb'; b=open(f'/home/claude/ue/export/{t}.glb','rb').read(); n=struct.unpack('<I',b[12:16])[0]; j=json.loads(b[20:20+n]); B=bytearray(b[28+n:]); ni={x['name']:i for i,x in enumerate(j['nodes'])}; j['animations']=[a for a in j['animations'] if a['name'] in KEEP]
    def add(a,ty,mm=False):
        while len(B)%4: B.append(0)
        a=np.ascontiguousarray(a.astype('<f4')); j['bufferViews'].append(dict(buffer=0,byteOffset=len(B),byteLength=a.nbytes)); B.extend(a.tobytes()); d=dict(bufferView=len(j['bufferViews'])-1,componentType=5126,count=len(a),type=ty)
        if mm: d.update(min=[float(a.min())],max=[float(a.max())])
        j['accessors'].append(d); return len(j['accessors'])-1
    ends=('_End','Eye','4')
    for k,o in O.items():
        q,hp=o['q'],o['hp']; F=len(q); T=np.append(np.arange(0,(F-1)/60-1e-4,1/30),(F-1)/60); x=T*60; a=np.minimum(x.astype(int),F-2); u=x-a; Q=slerp(q[a],q[a+1],np.broadcast_to(u[:,None],(len(T),q.shape[1]))); H=hp[a]*(1-u)[:,None]+hp[a+1]*u[:,None]; ta=add(T[:,None],'SCALAR',True); t2=add(np.array([[0.],[T[-1]]]),'SCALAR',True); A=dict(name=k,channels=[],samplers=[])
        def ch(node,path,ti,v): A['samplers'].append(dict(input=ti,output=add(v,'VEC4' if path=='rotation' else 'VEC3'),interpolation='LINEAR')); A['channels'].append(dict(sampler=len(A['samplers'])-1,target=dict(node=ni[node],path=path)))
        ch('Hips','translation',ta,H)
        for i,n in enumerate(r.N):
            if n not in ni: continue
            v=Q[:,i].copy()
            for z in range(1,len(v)):
                if v[z]@v[z-1]<0: v[z]=-v[z]
            if np.abs(v-v[:1]).max()<2e-4: ch(n,'rotation',t2,v[[0,-1]])
            else: ch(n,'rotation',ta,v)
        j['animations'].append(A)
    # leave out what nothing points at
    CTB={5121:1,5123:2,5125:4,5126:4,5122:2}; used=set()
    for m in j['meshes']:
        for p in m['primitives']: used.update([p['indices'],*p['attributes'].values()])
    for s in j['skins']: used.add(s['inverseBindMatrices'])
    for a in j['animations']:
        for s in a['samplers']: used.update((s['input'],s['output']))
    nb=bytearray(); nv=[]; na=[]; am={}
    for i in sorted(used):
        a=dict(j['accessors'][i]); v=j['bufferViews'][a['bufferView']]; o=v.get('byteOffset',0)+a.get('byteOffset',0); L=CTB[a['componentType']]*NC[a['type']]*a['count']
        while len(nb)%4: nb.append(0)
        nv.append(dict(buffer=0,byteOffset=len(nb),byteLength=L)); nb.extend(B[o:o+L]); a['bufferView']=len(nv)-1; a.pop('byteOffset',None); am[i]=len(na); na.append(a)
    for m in j['meshes']:
        for p in m['primitives']: p['indices']=am[p['indices']]; p['attributes']={k:am[v] for k,v in p['attributes'].items()}
    for s in j['skins']: s['inverseBindMatrices']=am[s['inverseBindMatrices']]
    for a in j['animations']:
        for s in a['samplers']: s['input']=am[s['input']]; s['output']=am[s['output']]
    while len(nb)%4: nb.append(0)
    j['accessors']=na; j['bufferViews']=nv; j['buffers']=[dict(byteLength=len(nb))]; s=json.dumps(j,separators=(',',':')).encode(); s+=b' '*(-len(s)%4); open(f,'wb').write(struct.pack('<III',0x46546C67,2,28+len(s)+len(nb))+struct.pack('<II',len(s),0x4E4F534A)+s+struct.pack('<II',len(nb),0x004E4942)+bytes(nb)); print(t,len(j['animations']),'clips',os.path.getsize(f)//1000,'KB')
if __name__=='__main__':
    import pickle
    for t in('CT','T'):
        r,O=make(t)
        if 'ship' in sys.argv: ship(t,r,O)
        if t=='CT':
            pickle.dump({k:(o['q'],o['hp']) for k,o in O.items()},open('/tmp/O.pkl','wb')); I=['idle']+[]; L=['// made by tools/moves/build.py: how many strides a clip holds, where in it the left foot is furthest ahead (part of the clip), metres a second','struct FBSGait { const TCHAR* Name; int32 Strides; float Lead, Speed; };','static const FBSGait Gaits[] = {']
            for k,o in O.items():
                if o['cyc']: L.append('\t{ TEXT("%s"), %d, %.4ff, %.2ff },'%(k,o['cyc'],o['lead'],o['v']))
            open('/home/claude/ue/BlockStrikeUE/Source/BlockStrike/BSMoves.inc','w').write('\n'.join(L+['};',''])); json.dump(list(O),open('/home/claude/ue/moves/names.json','w'))
            if 'ship' not in sys.argv: break
