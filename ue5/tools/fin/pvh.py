import cv2,numpy as np
a=cv2.imread('out/holes.png',-1).astype('f4'); bg=cv2.resize(cv2.imread('/home/claude/ue/Import2/Textures/white_plaster_02_diff.jpg'),(2048,2048)).astype('f4')*1.1; k=a[...,3:]/255; n=cv2.imread('out/holes_n.png').astype('f4')/127.5-1; l=(n[...,0]*.75+n[...,1]*-.5+n[...,2]*-.42)/.75; l=1*(1-k[...,0])+l*k[...,0]
cv2.imwrite('/tmp/q.jpg',np.clip(cv2.resize((a[...,:3]*k+bg*(1-k))*l[...,None],(1400,1400),interpolation=3),0,255).astype('u1'))
