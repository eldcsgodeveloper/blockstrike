import pickle,sys
from fit import *
O=pickle.load(open('/tmp/O.pkl','rb')); r=Rig('CT'); rows=[]; bx=np.array([[x,y,z] for x in(-.12,.12) for y in(0,.12) for z in(.38,.56)]); bi=np.array([[0,1,3],[0,3,2],[4,6,7],[4,7,5],[0,4,5],[0,5,1],[2,3,7],[2,7,6],[0,2,6],[0,6,4],[1,5,7],[1,7,3]],'i4'); BOMB=(bx,np.tile([0,.9,.4],(8,1)),bi,np.array((200,60,60))); W,H=int(sys.argv[3]) if len(sys.argv)>3 else 230,300; K=[float(x) for x in (sys.argv[4] if len(sys.argv)>4 else '0,.07,.14,.21,.28,.35,.42,.5').split(',')]; yaw=float(sys.argv[5]) if len(sys.argv)>5 else 55; ds=float(sys.argv[6]) if len(sys.argv)>6 else 3.9
for n in sys.argv[1].split(','): q,hp=O[n]; rows.append(show(r,q,hp,K,n,yaw=yaw,W=W,H=H,dist=ds,extra=[BOMB] if n in('plant','defuse') else [],at=[0,.62,.12] if n in('plant','defuse') else None,g=None if n[0] in 'kd' or n=='plant' else 'deagle' if n[0]=='p' else 'ak'))
sheet(rows,sys.argv[2],W,H)
