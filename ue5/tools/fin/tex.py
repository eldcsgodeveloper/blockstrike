"""1.10.0 surfaces: ivy with ragged edges, containers with real rust, posters. Writes into fin/out."""
import numpy as np,cv2,math,random,sys
import cairocffi as cairo
O='/home/claude/ue/fin/out/'; G='/home/claude/ue/Import2/Textures/'
def noise(h,w,cy,cx,seed,oct=5,pers=.55):
    r=np.random.default_rng(seed); a=np.zeros((h,w),'f4'); k=1.; t=0
    for o in range(oct):
        ny,nx=max(2,int(cy*2**o)),max(2,int(cx*2**o)); g=r.random((ny,nx),'f4'); g=np.pad(g,((2,2),(2,2)),'wrap'); 
        M=np.array([[nx/w,0,2-.5+nx/w*.5],[0,ny/h,2-.5+ny/h*.5]],'f4'); a+=k*cv2.warpAffine(g,M,(w,h),flags=cv2.INTER_CUBIC|cv2.WARP_INVERSE_MAP,borderMode=cv2.BORDER_WRAP); t+=k; k*=pers
    return a/t
def ss(x,a,b): t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)
def ivy():
    S=2048; cells=[(0,0,1024,2003,4.5,1),(1024,0,1024,1202,2.7,2),(1024,1204,1024,802,1.8,3)]
    col=cairo.ImageSurface(cairo.FORMAT_ARGB32,S,S); nor=cairo.ImageSurface(cairo.FORMAT_ARGB32,S,S); c=cairo.Context(col); n=cairo.Context(nor)
    LOBE=[(0,-.12),(.30,-.30),(.52,-.10),(.36,.10),(.58,.36),(.26,.42),(0,1.0)]
    def leaf(x,y,s,a,tone,tilt,k):
        P=LOBE+[(-u,v) for u,v in LOBE[-2:0:-1]]
        for q,off,rgba in ((c,(.12*s,.16*s),(0,0,0,.42)),(c,(0,0),None),(n,(0,0),'n')):
            q.save(); q.translate(x+off[0],y+off[1]); q.rotate(a); q.scale(s,s*(.82+.3*k)); q.move_to(*P[0])
            for i in range(len(P)): 
                p,r=P[i],P[(i+1)%len(P)]; m=((p[0]+r[0])/2*(.86 if i%2 else 1.04),(p[1]+r[1])/2); q.curve_to(p[0]*.7+m[0]*.3,p[1]*.7+m[1]*.3,m[0],m[1],*r)
            q.close_path()
            if rgba=='n':
                nx,ny=tilt; q.set_source_rgba(.5+.5*nx,.5-.5*ny,.5+.5*math.sqrt(max(.1,1-nx*nx-ny*ny)),1); q.fill()
            elif rgba: q.set_source_rgba(*rgba); q.fill()
            else:
                g=cairo.LinearGradient(-.5,0,.5,.9); g.add_color_stop_rgba(0,*[v*.72 for v in tone],1); g.add_color_stop_rgba(.5,*tone,1); g.add_color_stop_rgba(1,*[min(1,v*1.22) for v in tone],1); q.set_source(g); q.fill_preserve(); q.clip()
                q.set_source_rgba(min(1,tone[0]*1.9),min(1,tone[1]*1.65),tone[2]*1.8,.62); q.set_line_width(.045)
                for u,v in ((0,1),(.5,.33),(-.5,.33),(.44,-.12),(-.44,-.12)): q.move_to(0,-.05); q.line_to(u,v); q.stroke()
            q.restore()
    for X,Y,W,H,m,seed in cells:
        R=random.Random(seed*7); px=W/2.3; nz=noise(H,W,H/W*3.2,3.2,seed*11,4)
        yy,xx=np.mgrid[0:H,0:W].astype('f4'); u=xx/W; v=yy/H
        # thick in the middle, thin and hanging in strands at the edges; nothing touches the border of the picture
        edge=np.minimum(np.minimum(u,1-u)/.30,np.minimum(v/.16,(1-v)/.30)); D=ss(np.clip(edge,0,1)*.62+nz*.75,.50,.74)
        D*=ss(np.minimum(np.minimum(u,1-u)*W,np.minimum(v,1-v)*H),26,60)
        for q in (c,n): q.save(); q.rectangle(X,Y,W,H); q.clip()
        # stems first
        for _ in range(int(9*m)):
            x,y=R.uniform(.15,.85)*W,R.uniform(.55,.95)*H; c.move_to(X+x,Y+y)
            for _ in range(26): x+=R.gauss(0,9); y-=R.uniform(8,22); c.line_to(X+x,Y+y)
            c.set_source_rgba(.17,.12,.075,1); c.set_line_width(R.uniform(2,5)); c.stroke()
        L=[]
        while len(L)<int(410*2.3*m):
            x,y=R.uniform(0,W),R.uniform(0,H)
            if R.random()<D[int(y),int(x)]: L.append((x,y))
        L.sort(key=lambda p:R.random()+p[1]/H*.25)
        for i,(x,y) in enumerate(L):
            k=i/len(L); old=R.random(); b=.42+.62*k; t=(.155,.235,.075) if old<.55 else (.20,.29,.09) if old<.86 else (.30,.36,.13) if old<.965 else (.36,.25,.10)
            t=[v_*b*R.uniform(.82,1.2) for v_ in t]; a=R.gauss(0,.65); leaf(X+x,Y+y,R.uniform(17,33),a,t,(R.gauss(0,.33),R.gauss(-.12,.3)),R.random())
        for q in (c,n): q.restore()
    def arr(s): a=np.frombuffer(s.get_data(),'u1').reshape(S,S,4).copy(); return a
    a=arr(col); al=a[...,3].astype('f4'); al=np.where(arr(nor)[...,3]>120,255,np.where(al>200,255,0)).astype('u1'); al=cv2.GaussianBlur(al,(0,0),.7)
    rgb=a[...,:3].astype('f4'); w=(al>128).astype('f4')[...,None]; f=rgb*w; ww=w.copy()   # colour runs on under the cut edge
    for s in (2,6,20): g=cv2.GaussianBlur(f,(0,0),s); h=cv2.GaussianBlur(ww,(0,0),s); h=h.reshape(S,S,1); f=np.where(ww>0,f,np.where(h>1e-3,g/np.maximum(h,1e-3),0)); ww=np.where(h>1e-3,1,ww).astype('f4')
    cv2.imwrite(O+'ivy2.png',np.dstack([np.clip(f,0,255).astype('u1'),al])); b=arr(nor)[...,:3]; b[al<100]=(255,128,128); cv2.imwrite(O+'ivy2_n.png',b)
def rusty(name,ribs,base,seed,amount,txt=None):
    S=1024; yy,xx=np.mgrid[0:S,0:S].astype('f4')/S; ph=(xx*ribs)%1; prof=ss(ph,.06,.18)-ss(ph,.56,.68); slope=np.gradient(prof,axis=1)*S/ribs
    img=np.ones((S,S,3),'f4')*np.array(base[::-1],'f4'); sh=.80+.20*prof-.10*np.clip(-slope,-1,1); big=noise(S,S,4,4,seed); mid=noise(S,S,18,18,seed+1); fine=noise(S,S,90,90,seed+2,3); drip=noise(S,S,2,60,seed+3,4)
    img*=(sh*(.86+.28*big)*(.94+.12*fine))[...,None]; img*=(1-.30*ss(drip,.52,.74)*ss(yy,.02,.4))[...,None]
    q=mid*.55+fine*.30+big*.25+.05*(1-prof)+.05*ss(yy,.7,1.)+.04*ss(yy,.08,0); t0=np.percentile(q,100-7*amount); src=ss(q,t0,t0+.02)   # chips, more at the ribs' feet and rims
    run=np.zeros_like(src); r=src.copy(); 
    for i in range(1,90): r=np.roll(r,1,0)*.955; run=np.maximum(run,r) if i%2 else run
    run=cv2.GaussianBlur(run*(.4+.6*ss(noise(S,S,3,120,seed+5,3),.4,.6)),(0,0),1.2)*.55
    ru=np.stack([np.full((S,S),v,'f4') for v in (.035,.105,.27)],-1)*(.55+.9*fine)[...,None]+np.stack([np.full((S,S),v,'f4') for v in (.02,.07,.16)],-1)*(ss(mid,.5,.7))[...,None]
    img=img*(1-run[...,None]*.55)+ru*1.6*run[...,None]*.55; img=img*(1-src[...,None])+ru*src[...,None]
    out=np.clip(img,0,1); cv2.imwrite(O+name+'.jpg',(out**(1/1.0)*255).astype('u1'),[1,93])
    h=prof*1.0-src*.03+fine*.02; gx=(np.roll(h,-1,1)-np.roll(h,1,1))*9; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*9; nz=1/np.sqrt(gx*gx+gy*gy+1); cv2.imwrite(O+name+'_n.png',np.dstack([(nz*.5+.5)*255,(gy*nz*.5+.5)*255,(-gx*nz*.5+.5)*255]).clip(0,255).astype('u1'))
    ro=np.clip(.55+.18*fine+.3*src+.12*run,0,1); cv2.imwrite(O+name+'_arm.jpg',np.dstack([(1-src)*.25*255,ro*255,(.85+.15*prof)*255]).astype('u1'),[1,92])
def posters():
    """three faded bills, pasted over each other, from pictures of our own maps"""
    P='/mnt/user-data/uploads/Games/BlockStrikeUE/Saved/Shots/'; A=cv2.imread(G+'x_2b44b40b41.png',cv2.IMREAD_UNCHANGED); A=cv2.resize(A,(4096,2048),interpolation=cv2.INTER_LANCZOS4); X,Y=2048,1024
    cell=np.zeros((1024,1024,4),'f4')
    def put(src,crop,w,h,x,y,ang,ink,paper,seed,style):
        im=cv2.imread(P+src).astype('f4')/255; H_,W_=im.shape[:2]; a,b,c_,d=crop; im=im[int(b*H_):int(d*H_),int(a*W_):int(c_*W_)]; pw,ph=int(w*.88),int(h*.58); r=im.shape[1]/im.shape[0]; t=pw/ph
        if r>t: k=int(im.shape[0]*t); o=(im.shape[1]-k)//2; im=im[:,o:o+k]
        else: k=int(im.shape[1]/t); im=im[:k]
        im=cv2.resize(im,(pw,ph),interpolation=cv2.INTER_AREA); g=cv2.cvtColor(im,cv2.COLOR_BGR2GRAY); g=np.clip((g-g.min())/(np.percentile(g,98)-g.min()+1e-4),0,1)[...,None]
        pap=np.array(paper[::-1],'f4'); inkc=np.array(ink[::-1],'f4'); pic=(inkc*(1-g)+pap*g)*.72+np.clip(im*1.15,0,1)*pap*.42
        s=np.ones((h,w,3),'f4')*pap; ox,oy=int(w*.06),int(h*(.055 if style else .20)); s[oy:oy+ph,ox:ox+pw]=pic
        sf=cairo.ImageSurface(cairo.FORMAT_ARGB32,w,h); q=cairo.Context(sf); q.set_source_rgba(0,0,0,1); q.select_font_face('DejaVu Sans',0,1); R=random.Random(seed)
        ty=oy+ph+h*.075 if style else h*.13; word={0:'SCARLINE',1:'HARBOR',2:'HANOK'}[seed%3]; q.set_font_size(10); e=q.text_extents(word); fs=10*w*.84/e[2]; fs=min(fs,h*.12); q.set_font_size(fs); e=q.text_extents(word); q.move_to(w*.5-e[2]/2-e[0],ty); q.show_text(word)
        q.set_font_size(h*.030); yy=(ty if style else oy+ph)+h*.055
        for l in (['LIVE AT THE OLD FOUNDRY','FRI 14  SAT 15','DOORS 20:00'],['CARGO & PASSENGERS','DAILY SAILINGS','QUAY 7'],['THE LAST TRAM','A FILM IN TWO PARTS','NOW SHOWING'])[seed%3]: e=q.text_extents(l); q.move_to(w*.5-e[2]/2,yy); q.show_text(l); yy+=h*.044
        m=np.frombuffer(sf.get_data(),'u1').reshape(h,-1,4)[:,:w,3].astype('f4')[...,None]/255; s=s*(1-m*.9)+inkc*m*.9
        # weather: sun has taken the ink, water has run, corners and strips are gone
        n1,n2,n3=noise(h,w,5,4,seed+40),noise(h,w,24,18,seed+41,4),noise(h,w,3,30,seed+42,3); s=s*(1-.45*ss(n1,.45,.7)[...,None])+pap*.96*.45*ss(n1,.45,.7)[...,None]; s*=(.80+.34*n2)[...,None]; s*=(1-.28*ss(n3,.55,.75))[...,None]
        fold=np.zeros((h,w),'f4'); [cv2.line(fold,(0,int(h*z)),(w,int(h*z)+R.randint(-3,3)),1,2) for z in (.33,.66)]; cv2.line(fold,(w//2,0),(w//2+3,h),1,2); s*=(1-.22*cv2.GaussianBlur(fold,(0,0),1.2))[...,None]
        yy_,xx_=np.mgrid[0:h,0:w].astype('f4'); d=np.minimum(np.minimum(xx_,w-xx_)/w,np.minimum(yy_,h-yy_)/h); tear=ss(d*2.1+n1*.55+n2*.42,.44,.462); core=ss(d*2.1+n1*.55+n2*.42,.462,.50); s=s*core[...,None]+np.array([.80,.86,.89],'f4')*(1-core[...,None])
        M=cv2.getRotationMatrix2D((w/2,h/2),ang,1); M[0,2]+=x-w/2; M[1,2]+=y-h/2; S_=cv2.warpAffine(s,M,(1024,1024)); al=cv2.warpAffine(tear,M,(1024,1024)); shd=np.roll(cv2.GaussianBlur(al,(0,0),7),(7,5),(0,1))*.5
        a0=cell[...,3:]; k=np.maximum(a0,shd[...,None]); cell[...,:3]=cell[...,:3]*(1-shd[...,None]*(1-al[...,None])); cell[...,3:]=k; cell[...,:3]=cell[...,:3]*(1-al[...,None])+S_*al[...,None]; cell[...,3]=np.maximum(cell[...,3],al)
    put('walk_dunes_13.png',(.05,.0,.85,.85),400,560,250,330,-2.2,(.20,.06,.05),(.80,.74,.60),33,1); put('walk_harbor_night_09.png',(.2,0,1,.9),380,530,740,360,2.6,(.05,.10,.20),(.74,.76,.72),34,0); put('walk_hanok_08.png',(0,0,.8,1),350,480,470,720,-.8,(.10,.09,.08),(.78,.70,.50),35,1)
    o=np.clip(cell*255,0,255).astype('u1'); A[Y:Y+1024,X:X+1024]=o; cv2.imwrite(O+'decals2.png',A)
if __name__=='__main__':
    for f in sys.argv[1:] or ['ivy','rust','posters']:
        if f=='ivy': ivy()
        if f=='rust': rusty('cont2',14,(.74,.74,.72),5,1.0)
        if f=='posters': posters()
