import cv2,sys,numpy as np,glob
S='/mnt/user-data/uploads/Games/BlockStrikeUE/Saved/Shots/'
for m in sys.argv[1:]:
    I=[cv2.resize(cv2.imread(S+f'walk_{m}_{i:02d}.png'),(640,360),interpolation=cv2.INTER_AREA) for i in range(20)]
    cv2.imwrite(f'/tmp/w_{m}.jpg',np.vstack([np.hstack(I[k:k+4]) for k in range(0,20,4)]),[1,88])
