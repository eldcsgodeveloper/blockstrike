"""The SCARLINE mark: own letterforms, cut in two by a bullet's line. mark(W, cut, slip, ...) returns premultiplied layers: letters above, letters below, the line."""
import cairocffi as C, numpy as np, math
H=100.; S=23.; G=17.           # letter height, stroke, gap
def poly(*p): return [list(p)]
def letters():
    """each: (width, list of closed polygons, y down, 0..100)"""
    c=15.
    L={}
    s=S
    L['S']=(62,[[(c,0),(62,0),(62,s),(s+4,s),(s,s+4),(s,34),(s+5,39),(62-c,39),(62,39+c),(62,H-c),(62-c,H),(0,H),(0,H-s),(62-s-4,H-s),(62-s,H-s-4),(62-s,67),(62-s-5,62),(c,62),(0,62-c),(0,c)]])
    L['C']=(60,[[(c,0),(60,0),(60,s),(s+5,s),(s,s+5),(s,H-s-5),(s+5,H-s),(60,H-s),(60,H),(c,H),(0,H-c),(0,c)]])
    L['A']=(68,[[(21,0),(47,0),(68,H),(68-s-1.5,H),(68-s-5,78),(s+5,78),(s+1.5,H),(0,H)],[(34,21),(27,59),(41,59)]])
    L['R']=(63,[[(0,0),(63-c,0),(63,c),(63,46),(63-10,57),(63-6,61),(63,H),(63-s-1,H),(63-s-7,66),(s,66),(s,H),(0,H)],[(s,s),(s,45),(63-s-4,45),(63-s,41),(63-s,s+4),(63-s-4,s)]])
    L['L']=(54,[[(0,0),(s,0),(s,H-s),(54,H-s),(54,H),(0,H)]])
    L['I']=(s,[[(0,0),(s,0),(s,H),(0,H)]])
    L['N']=(66,[[(0,0),(s+1,0),(66-s,58),(66-s,0),(66,0),(66,H),(66-s-1,H),(s,42),(s,H),(0,H)]])
    L['E']=(56,[[(0,0),(56,0),(56,s),(s,s),(s,39),(51,39),(51,39+s-1),(s,39+s-1),(s,H-s),(56,H-s),(56,H),(0,H)]])
    return L
LET=letters(); WORD='SCARLINE'; KERN={'AR':-3,'CA':-6,'LI':-10}
def layout():
    x=0; out=[]
    for i,ch in enumerate(WORD):
        w,P=LET[ch]; out.append((x,P)); x+=w+G+KERN.get(WORD[i:i+2],0)
    return out,x-G
PL,WIDE=layout()
TILT=math.tan(math.radians(-3.4)); MIDY=53.
def yline(x): return MIDY+(x-WIDE/2)*TILT
def surf(w,h): s=C.ImageSurface(C.FORMAT_ARGB32,w,h); return s,C.Context(s)
def arr(s): s.flush(); return np.frombuffer(bytes(s.get_data()),np.uint8).reshape(s.get_height(),s.get_width(),4).copy()
def word(c):
    for x,P in PL:
        for p in P:
            for i,(a,b) in enumerate(p): (c.move_to if i==0 else c.line_to)(x+a,b)
            c.close_path()
def masks(w,h,k,cx,cy,gap=5.2,slip=0.,upto=1.):
    """alpha masks (h,w float32) of upper and lower half; k: pixels per unit; the cut reaches from the left up to the share 'upto' of the word"""
    R=[]
    for side in(0,1):
        s,c=surf(w,h); c.translate(cx,cy); c.scale(k,k); c.translate(-WIDE/2,-H/2)
        xe=-40+(WIDE+80)*upto; g=gap/2
        # half plane; beyond the cut both halves meet without gap
        c.save(); d=-1 if side==0 else 1
        c.move_to(-400,yline(-400)+d*g); c.line_to(xe,yline(xe)+d*g); c.line_to(xe+14,yline(xe+14)); c.line_to(WIDE+400,yline(WIDE+400)); c.line_to(WIDE+400,yline(0)+d*400); c.line_to(-400,yline(0)+d*400); c.close_path(); c.clip()
        c.translate(slip*(1 if side else -1),slip*TILT*(1 if side else -1))
        c.set_fill_rule(C.FILL_RULE_EVEN_ODD); word(c); c.set_source_rgba(1,1,1,1); c.fill(); c.restore()
        R.append(arr(s)[...,3].astype('f4')/255)
    return R
def scar(w,h,k,cx,cy,x0=-46.,x1=None,thick=2.1):
    """the hot line itself, thin at both ends"""
    x1=WIDE+46 if x1 is None else x1
    s,c=surf(w,h); c.translate(cx,cy); c.scale(k,k); c.translate(-WIDE/2,-H/2)
    n=60; up=[]; dn=[]
    for i in range(n+1):
        t=i/n; x=x0+(x1-x0)*t; e=min(1,t*5)*min(1,(1-t)*5); th=thick/2*(.12+.88*e**.7)
        up.append((x,yline(x)-th)); dn.append((x,yline(x)+th))
    for i,p in enumerate(up+dn[::-1]): (c.move_to if i==0 else c.line_to)(*p)
    c.close_path(); c.set_source_rgba(1,1,1,1); c.fill(); return arr(s)[...,3].astype('f4')/255
if __name__=='__main__':
    import cv2
    w,h=1920,700; k=2.35; a,b=masks(w,h,k,w/2,h/2,slip=2.2); l=scar(w,h,k,w/2,h/2)
    im=np.zeros((h,w,3),'f4')+np.array([14,13,12],'f4')/255
    ink=np.array([.83,.88,.91],'f4')[::1]
    m=np.maximum(a,b)[...,None]; im=im*(1-m)+m*ink
    hot=np.array([.23,.62,.96],'f4'); gl=cv2.GaussianBlur(l,(0,0),14)*1.4+cv2.GaussianBlur(l,(0,0),4)*.5
    im=im+gl[...,None]*hot*.55; im=im*(1-l[...,None])+l[...,None]*np.array([.62,.86,1.],'f4')
    cv2.imwrite('/tmp/logo.png',(im.clip(0,1)*255).astype('u1'))
