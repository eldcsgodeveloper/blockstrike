import sys
from nades import *
T=[]
for k in sys.argv[1:]:
    b,(rot,PP),st=pickle.load(open(f'seat_{k}.pkl','rb')); show(k,rot,PP,'/tmp/q.jpg'); T.append(np.asarray(Image.open('/tmp/q.jpg').resize((960,420))))
if len(T)%2: T.append(T[0]*0)
Image.fromarray(np.vstack([np.hstack(T[i:i+2]) for i in range(0,len(T),2)])).save('/tmp/o.jpg')
