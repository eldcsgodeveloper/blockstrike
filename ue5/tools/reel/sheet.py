import cv2,numpy as np,sys
D='/mnt/user-data/uploads/Games/BlockStrikeUE/Saved/Shots/'
L=sys.argv[1].split(','); C=4; W=np.zeros((len(L)*270,C*480,3),'u1')
for r,n in enumerate(L):
    c=cv2.VideoCapture(D+f'reel_{n}.mjpg'); F=[]
    while True:
        o,f=c.read()
        if not o: break
        F.append(cv2.resize(f,(480,270),interpolation=cv2.INTER_AREA))
    print(n,len(F),f.shape if f is not None else '')
    for i in range(C): x=F[min(len(F)-1,int((i+.4)/C*len(F)))].copy(); cv2.putText(x,f'{n} {i}',(6,264),0,.5,(0,0,255),1); W[r*270:r*270+270,i*480:i*480+480]=x
cv2.imwrite('/tmp/s.jpg',W,[1,88])
