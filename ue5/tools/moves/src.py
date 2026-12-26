"""Unreal's own soldier moves (Saved/mocap.bin, stage 'mocap'), turned into the soldiers' space: x his left, y up, z ahead, metres. Rotations xyzw."""
import gzip,struct,json,numpy as np
import sys; sys.path.insert(0,'/home/claude/ue/anim')
_d=gzip.open('/home/claude/ue/moves/mocap.bin').read(); _n=struct.unpack('<I',_d[:4])[0]; H=json.loads(_d[4:4+_n]); F=np.frombuffer(_d,'<f4',offset=4+_n)
def conv(a): # ..,7 -> pos, rot
    a=np.asarray(a,'f8'); p=a[...,[0,2,1]]/100; q=np.stack([-a[...,3],-a[...,5],-a[...,4],a[...,6]],-1); return p,q/np.linalg.norm(q,axis=-1,keepdims=True)
NAMES=list(H['clips'])
def clip(n):
    c=H['clips'][n]; B=c['bones']; a=F[c['at']:c['at']+c['frames']*len(B)*7].reshape(c['frames'],len(B),7); p,q=conv(a); return dict(P=p,Q=q,B={b:i for i,b in enumerate(B)},len=c['length'],n=c['frames'])
REF={b:conv(v) for b,v in H['ref'].items()}
if __name__=='__main__':
    print(len(NAMES)); c=clip('MF_Rifle_Jog_Fwd'); print(list(c['B'])[:40]); 
    for b in('root','pelvis','spine_01','spine_05','head','hand_r','hand_l','foot_l','ball_l','calf_l','thigh_l','ik_hand_gun','weapon_r'): print(b,REF[b][0].round(3) if b in REF else None)
    for n in NAMES:
        c=clip(n); r=c['P'][:,c['B']['root']]; q=c['Q'][:,c['B']['root']]; d=r[-1]-r[0]; f=c['P'][:,c['B']['foot_l']]; h=c['P'][:,c['B']['pelvis']]; z=f[:,1]; lows=((z[1:-1]<z[:-2])&(z[1:-1]<=z[2:])).sum()
        print('%-34s len %.2f frames %d add %s root move %s v %.2f pelvisY %.2f-%.2f rootyaw %.0f lows %d'%(n,c['len'],c['n'],H['clips'][n]['additive'][-6:],d.round(2),np.linalg.norm(d)/c['len'],h[:,1].min(),h[:,1].max(),np.degrees(2*np.arctan2(q[-1,1],q[-1,3])-2*np.arctan2(q[0,1],q[0,3])),lows))
