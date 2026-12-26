import numpy as np,cv2,ctypes
L=ctypes.CDLL('/tmp/paint.so'); P=ctypes.c_void_p
def paint(f,R=6,q=8.,k=2):
    """f: BGR bytes. Works at 1/k size: strokes are wider than a pixel anyway."""
    H,W=f.shape[:2]; s=cv2.resize(f,(W//k,H//k),interpolation=cv2.INTER_AREA) if k>1 else f; s=np.ascontiguousarray(s); h,w=s.shape[:2]
    g=cv2.cvtColor(s,cv2.COLOR_BGR2GRAY).astype('f4'); x=cv2.Sobel(g,5,1,0); y=cv2.Sobel(g,5,0,1); E=cv2.GaussianBlur(x*x,(0,0),5); G=cv2.GaussianBlur(y*y,(0,0),5); F=cv2.GaussianBlur(x*y,(0,0),5)
    d=np.sqrt((E-G)**2+4*F*F); a=.5*np.arctan2(2*F,E-G)+np.pi/2; A=np.where(E+G>1e-3,d/(E+G+1e-3),0)
    o=np.empty_like(s); L.paint(s.ctypes.data_as(P),o.ctypes.data_as(P),np.ascontiguousarray(a,'f4').ctypes.data_as(P),np.ascontiguousarray(A,'f4').ctypes.data_as(P),w,h,R,ctypes.c_float(q))
    return cv2.resize(o,(W,H),interpolation=cv2.INTER_CUBIC) if k>1 else o
