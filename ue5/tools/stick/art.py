"""The Scarline sticker pack: fourteen, and the two signatures. 1024 px each: colour with a cut edge, and what the light does on it (red: hologram, green: foil)"""
import cairocffi as cairo,numpy as np,cv2,math,sys,os
N=1024
def hx(h,a=1.): h=int(h,16); return ((h>>16&255)/255,(h>>8&255)/255,(h&255)/255,a)
class D:
    def __init__(s):
        s.s=cairo.ImageSurface(cairo.FORMAT_ARGB32,N,N); s.c=cairo.Context(s.s); s.f=cairo.ImageSurface(cairo.FORMAT_ARGB32,N,N); s.e=cairo.Context(s.f)
        for q in(s.c,s.e): q.translate(N/2,N/2); q.scale(.92,.92); q.set_line_join(cairo.LINE_JOIN_ROUND); q.set_line_cap(cairo.LINE_CAP_ROUND)
    def path(s,P,close=True,q=None):
        q=q or s.c; q.new_path()
        for i,p in enumerate(P):
            if len(p)==2: (q.move_to if i==0 else q.line_to)(*p)
            else: q.curve_to(*p)
        if close: q.close_path()
    def paint(s,fill=None,line=None,w=8,grad=None):
        q=s.c
        if grad:
            (x0,y0,x1,y1),st=grad[:2]; g=cairo.LinearGradient(x0,y0,x1,y1) if len(grad)==2 else cairo.RadialGradient(x0,y0,grad[2],x0,y0,x1)
            for i,c in enumerate(st): g.add_color_stop_rgba(i/(len(st)-1),*hx(c))
            q.set_source(g); q.fill_preserve()
        elif fill: q.set_source_rgba(*hx(*fill) if isinstance(fill,tuple) else hx(fill)); q.fill_preserve()
        if line: q.set_source_rgba(*hx(*line) if isinstance(line,tuple) else hx(line)); q.set_line_width(w); q.stroke_preserve()
        q.new_path()
    def poly(s,P,fill=None,line=None,w=8,grad=None,close=True): s.path(P,close); s.paint(fill,line,w,grad)
    def mir(s,P,fill,line=None,w=6,dark=.82):   # both halves, the right one in shade
        for sg in(1,-1):
            c=hx(fill); c=tuple(v*(1 if sg<0 else dark) for v in c[:3]); h='%02x%02x%02x'%tuple(int(v*255) for v in c); s.poly([tuple(v*sg if i%2==0 else v for i,v in enumerate(p)) for p in P],h,line,w)
    def circ(s,x,y,r,fill=None,line=None,w=8,grad=None): s.c.new_path(); s.c.arc(x,y,r,0,2*math.pi); s.c.close_path(); s.paint(fill,line,w,grad)
    def text(s,t,x,y,size,font='Anton',fill='ffffff',line=None,w=10,arc=None,sp=0,slant=0,wmax=None):
        q=s.c; q.save(); q.select_font_face(font); q.set_font_size(size); W=q.text_extents(t)[4]+sp*(len(t)-1)
        if wmax and W>wmax: size*=wmax/W; q.set_font_size(size); W=wmax
        def glyphs(mode):
            if arc:
                R=arc; a=-W/2/abs(R)
                for ch in t:
                    A=q.text_extents(ch)[4]; b=a+A/2/abs(R); q.save(); q.translate(x+abs(R)*math.sin(b),y+(R-R*math.cos(b))); q.rotate(b if R>0 else -b); q.move_to(-A/2,0); q.text_path(ch); mode(); q.restore(); a+=(A+sp)/abs(R)
            else:
                q.save(); q.translate(x-W/2,y); q.transform(cairo.Matrix(1,0,-slant,1,0,0)); cx=0
                for ch in t: q.move_to(cx,0); q.text_path(ch); cx+=q.text_extents(ch)[4]+sp
                q.restore(); mode()
        if line: glyphs(lambda:(q.set_source_rgba(*hx(line)),q.set_line_width(w),q.stroke()))
        glyphs(lambda:(q.set_source_rgba(*hx(fill)),q.fill())); q.restore()
    def fx(s,kind,draw):
        q=s.e; q.set_source_rgba(*((1,0,0,1) if kind=='holo' else (0,1,0,1))); q.set_operator(cairo.OPERATOR_ADD); draw(q); q.set_operator(cairo.OPERATOR_OVER)
def arr(sf): return np.frombuffer(sf.get_data(),'u1').reshape(N,N,4).copy()
def finish(d,name,border=26,edge=(238,240,242)):
    a=arr(d.s).astype('f4'); al=a[...,3]; k=cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(2*border+1,)*2); S=cv2.dilate(al.astype('u1'),k); S=cv2.morphologyEx(S,cv2.MORPH_CLOSE,cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(71,71)))
    cn,_=cv2.findContours((S>128).astype('u1'),cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_NONE); S=np.zeros((N,N),'u1'); cv2.drawContours(S,cn,-1,255,-1,cv2.LINE_AA); S=cv2.GaussianBlur(S,(0,0),1.6).astype('f4'); S=np.clip((S-110)/36,0,1)
    rgb=a[...,:3]+(1-al[...,None]/255)*np.array(edge,'f4'); r=np.random.default_rng(3); n=cv2.resize(r.random((256,256),'f4'),(N,N),interpolation=cv2.INTER_CUBIC); rgb*=(.975+.04*n+.02*r.random((N,N),'f4'))[...,None]
    rgb=np.where(S[...,None]>0,rgb,np.array(edge,'f4')); f=arr(d.f); fx=np.dstack([np.zeros((N,N),'u1'),f[...,1],f[...,2]])
    yy,xx=np.mgrid[0:N,0:N].astype('f4')/N; t=(xx*.9+yy*.7)*2.2; rb=np.stack([.5+.5*np.cos(6.283*(t+o)) for o in(.67,.33,0)],-1); u=rgb/255; hm=(f[...,2:3]/255.)*.30; gm=(f[...,1:2]/255.)*(np.exp(-((xx*.8+yy*.6-.62)/.05)**2)+.6*np.exp(-((xx*.8+yy*.6-.80)/.02)**2))[...,None]*.55; u=1-(1-u)*(1-rb*hm)*(1-gm)
    os.makedirs('ui',exist_ok=True); cv2.imwrite(f'ui/st_{name}.png',cv2.resize(np.dstack([np.clip(u,0,1)*255,S*255]).astype('u1'),(512,512),interpolation=cv2.INTER_AREA)); os.makedirs('out',exist_ok=True); cv2.imwrite(f'out/st_{name}.png',np.dstack([np.clip(rgb,0,255),S*255]).astype('u1')); cv2.imwrite(f'out/st_{name}_e.png',fx)
INK='14161a'
def cinder():
    d=D(); F=[(-30,-430),(60,-360,230,-250,215,-60),(300,-130,300,-190,285,-235),(400,-110,430,60,370,215),(300,400,120,440,0,440),(-140,440,-320,390,-375,190),(-420,20,-330,-90,-265,-170),(-262,-100,-240,-60,-190,-30),(-215,-200,-130,-330,-30,-430)]
    d.poly(F,line=INK,w=30,grad=((0,-430,0,440),['ffd65a','ff8a1f','e2361a','8d1410'])); I=[(-10,-215),(60,-130,150,-70,120,70),(170,40,190,0,190,-30),(260,90,250,250,130,330),(60,370,-90,370,-160,310),(-270,210,-220,70,-150,10),(-140,60,-120,80,-85,95),(-110,-40,-70,-140,-10,-215)]
    d.poly(I,grad=((0,-215,0,350),['fff6c8','ffe066','ffb02e'])); S=[(-150,175),(-95,55),(10,85),(120,40),(178,150),(150,270),(40,345),(-90,325)]; d.poly(S,'2a2524',INK,16)
    for P,c in(([(-150,175),(-95,55),(-40,170)],'57504c'),([(-95,55),(10,85),(-40,170)],'6c645f'),([(10,85),(120,40),(70,190),(-40,170)],'4b4542'),([(120,40),(178,150),(70,190)],'3a3533'),([(-150,175),(-40,170),(-90,325)],'3f3936'),([(-40,170),(70,190),(40,345),(-90,325)],'2c2726'),([(178,150),(150,270),(40,345),(70,190)],'211d1c')): d.poly(P,c)
    d.poly([(-120,118),(-20,160),(10,215),(100,235),(150,290)],line='ff8a1f',w=17,close=False); d.poly([(-120,118),(-20,160),(10,215),(100,235),(150,290)],line='fff0b0',w=6,close=False); finish(d,'cinder')
def foundry():
    d=D(); q=d.c; T=16; P=[]
    for i in range(T):
        a=2*math.pi*i/T
        for r,o in((372,-.115),(445,-.075),(445,.075),(372,.115)): P.append((r*math.sin(a+o),-r*math.cos(a+o)))
    d.poly(P,line=INK,w=24,grad=((-300,-400,300,400),['8c949c','cfd5da','6a727a','3d434a'])); d.circ(0,0,326,'1b1e22',INK,14); d.circ(0,0,300,None,'e08a2e',9)
    for sg in(1,-1):
        q.save(); q.rotate(sg*.72); d.poly([(-23,-150),(23,-150),(27,265),(-27,265)],line=INK,w=14,grad=((-25,0,25,0),['8a5a34','c98d55','6d4425'])); d.poly([(-118,-242),(82,-242),(118,-205),(118,-150),(-118,-150),(-140,-195)],line=INK,w=14,grad=((0,-242,0,-150),['e6eaee','9aa3ab','4e565d'])); q.restore()
    d.poly([(-95,18),(95,18),(70,150),(-70,150)],line=INK,w=14,grad=((-95,0,95,0),['4a5057','8b939b','30353a'])); d.poly([(-88,18),(-40,-8),(40,-8),(88,18),(40,34),(-40,34)],line=INK,w=10,grad=((0,-10,0,34),['fff3b8','ffb02e'])); d.poly([(60,30),(105,66),(94,120),(108,165),(86,205),(78,160),(66,110)],line=INK,w=8,grad=((0,30,0,270),['ffe27a','ff8a1f','d13a17'])); d.text('OLD FOUNDRY',0,-352+75,58,'Barlow Condensed ExtraBold','f1ede2',arc=277,sp=6); d.text('EST. 1887',-8,250,40,'Barlow Condensed ExtraBold','e08a2e',arc=-262,sp=7); finish(d,'foundry')
def harbor():
    d=D(); d.circ(0,0,418,line=INK,w=22,grad=((0,-418,0,418),['16324a','1f5673','12293c'])); d.c.save(); d.c.arc(0,0,404,0,7); d.c.clip()
    for i in range(5): y=95+i*66; P=[(-460,y)]; [P.append((-460+j*92+30,y-34,-460+j*92+62,y-34,-460+j*92+92,y)) for j in range(10)]; d.poly(P+[(460,500),(-460,500)],['2a7d94','1f667e','185369','124257','0d3346'][i])
    d.circ(170,-190,86,'f3e2b0'); d.circ(205,-215,78,'1c4a66'); d.c.restore()
    for w,c in((92,INK),(60,'e9ecee')):
        q=d.c; q.set_source_rgba(*hx(c)); q.set_line_width(w); q.new_path(); q.move_to(0,-215); q.line_to(0,300); q.stroke(); q.move_to(-150,-130); q.line_to(150,-130); q.stroke(); q.arc(0,60,245,.12*math.pi,.88*math.pi); q.stroke(); q.arc(0,-275,58,0,7); q.set_line_width(w*.62); q.stroke()
    for sg in(1,-1): d.poly([(sg*292,60),(sg*170,118),(sg*262,220)],'e9ecee',INK,16)
    R=[(-140,-250),(-40,-160,140,-120,60,-10),(-10,80,-150,60,-60,170),(20,250,150,200,170,330)]
    for w,c in((46,INK),(27,'d8a14a')): d.path(R,False); d.c.set_source_rgba(*hx(c)); d.c.set_line_width(w); d.c.stroke()
    d.path(R,False); d.c.set_dash([10,16]); d.c.set_source_rgba(*hx('8a5c1f')); d.c.set_line_width(20); d.c.set_line_cap(cairo.LINE_CAP_BUTT); d.c.stroke(); d.c.set_dash([]); d.c.set_line_cap(cairo.LINE_CAP_ROUND)
    d.poly([(-330,285),(330,285),(385,345),(330,405),(-330,405),(-385,345)],'d8402b',INK,18); d.text('NIGHT SHIFT',0,386,104,'Anton','fff6e6',sp=8,wmax=560); finish(d,'harbor')
def fox():
    d=D(); K=INK
    d.mir([(60,-120),(330,-455),(392,-60),(235,40)],'c9803a',K,20); d.mir([(130,-120),(305,-345),(330,-90),(230,-20)],'5a2f1d'); d.mir([(165,-110),(290,-280),(300,-100),(228,-45)],'e7b98a')
    H=[(0,-205),(120,-175),(262,-10),(300,120),(150,215),(62,365),(0,405)]; d.mir(H,'e39a4c',K,20); d.mir([(0,-205),(70,-190),(96,-40),(48,95),(0,120)],'f3b469'); d.mir([(96,-40),(262,-10),(150,75),(48,95)],'cf7f35'); d.mir([(300,120),(150,75),(110,190),(150,215)],'fbe9cf'); d.mir([(150,75),(48,95),(40,240),(110,190)],'fff6e6'); d.mir([(0,120),(48,95),(40,240),(62,365),(0,405)],'f6dcb8'); d.mir([(40,240),(110,190),(150,215),(62,365)],'e9c69a')
    d.mir([(84,22),(205,-4),(176,62),(110,72)],K); d.mir([(108,30),(186,12),(166,54),(120,60)],'ffd23f',dark=1); d.mir([(141,16),(156,14),(154,60),(142,61)],K,dark=1); d.poly([(-58,300),(58,300),(34,352),(0,372),(-34,352)],K); d.poly([(-34,310),(4,310),(-12,326)],'6b7078'); d.poly([(0,372),(0,405)],line=K,w=9,close=False)
    d.poly([(-6,-170),(26,-60),(-10,-30),(18,60)],line='7a2c14',w=15,close=False); finish(d,'dunes')
def tiger():
    d=D(); K=INK
    d.circ(0,20,430,line=K,w=20,grad=((0,-400,0,440),['1f4d57','12333c'])); 
    for i in range(24): a=i*math.pi/12; d.poly([(300*math.cos(a),20+300*math.sin(a)),(418*math.cos(a-.05),20+418*math.sin(a-.05)),(418*math.cos(a+.05),20+418*math.sin(a+.05))],'2b6873')
    d.mir([(150,-215),(250,-330),(345,-290),(330,-165),(262,-90)],'e8812a',K,18); d.mir([(210,-215),(262,-280),(312,-255),(300,-180)],'f7d9c4')
    H=[(0,-275),(130,-255),(262,-150),(318,30),(285,190),(170,310),(0,350)]; d.mir(H,'f0902f',K,20,.88); d.mir([(0,60),(95,95),(215,60),(285,190),(170,310),(0,350)],'fff3e0',None,6,.9); d.mir([(60,-105),(190,-120),(215,-30),(110,5)],'fff3e0',None,6,.9)
    for P in([(0,-262),(24,-262),(34,-150),(0,-105)],[(60,-252),(118,-240),(92,-160)],[(255,-120),(170,-150),(268,-70)],[(306,0),(205,0),(312,50)],[(300,120),(205,130),(280,175)],[(240,240),(170,205),(205,275)],[(0,-85),(40,-100),(30,-55),(0,-40)]): d.mir(P,K,dark=1)
    d.mir([(62,-22),(125,-78),(205,-40),(130,8)],K,dark=1); d.mir([(82,-24),(128,-62),(184,-38),(130,-6)],'d8e34a',dark=1); d.mir([(118,-54),(138,-56),(138,-10),(120,-10)],K,dark=1)
    d.poly([(-70,88),(70,88),(40,140),(0,160),(-40,140)],'c2434a',K,12); d.poly([(0,160),(0,205)],line=K,w=12,close=False); d.poly([(-130,190),(-70,245,-20,230,0,205),(20,230,70,245,130,190)],line=K,w=13,close=False); d.poly([(-92,214),(0,216),(92,214),(60,290),(0,308),(-60,290)],'7c1622',K,12); 
    for sg in(1,-1): d.poly([(sg*70,218),(sg*34,222),(sg*50,272)],'fffaf0',K,7); [d.poly([(sg*105,y),(sg*(330+i*8),y-22+i*26)],line='fffaf0',w=5,close=False) for i,y in enumerate((130,148,166))]
    finish(d,'hanok')
def tram():
    d=D(); K=INK; d.poly([(-400,430),(-400,-60),(-400,-330,-200,-440,0,-440),(200,-440,400,-330,400,-60),(400,430)],line=K,w=22,grad=((0,-440,0,430),['151c3a','3a3566','a2576a','f0a05c'])); d.circ(200,-255,72,'fbeec4'); [d.circ(x,y,r,'fff8e2') for x,y,r in((-250,-250,5),(-120,-350,6),(60,-380,4),(-310,-120,4),(300,-110,5),(-20,-300,3))]
    d.c.save(); d.path([(-392,424),(-392,-60),(-392,-330,-200,-432,0,-432),(200,-432,392,-330,392,-60),(392,424)]); d.c.clip()
    for x,h,w in((-370,190,90),(-270,280,80),(-185,220,70),(215,260,80),(300,180,100)): d.poly([(x,430),(x,430-h),(x+w*.5,430-h-24),(x+w,430-h),(x+w,430)],'1d1a33')
    d.poly([(-400,430),(-110,150),(110,150),(400,430)],'2b2438'); d.c.restore()
    d.poly([(-40,-300),(0,-345),(40,-300)],line=K,w=13,close=False); d.poly([(0,-300),(0,-225)],line=K,w=13,close=False); d.poly([(-150,-195),(-125,-228),(125,-228),(150,-195)],'7c2017',K,14)
    d.poly([(-185,300),(-205,-90),(-175,-198),(175,-198),(205,-90),(185,300)],line=K,w=20,grad=((-200,0,200,0),['e2503a','c43a28','8f2419'])); d.poly([(-190,60),(190,60),(184,235),(-184,235)],'f2e4c4',K,10)
    d.poly([(-165,-85),(-145,-160),(-10,-160),(-10,35),(-172,35)],line=K,w=12,grad=((0,-160,0,35),['ffe9a0','ffb547'])); d.poly([(165,-85),(145,-160),(10,-160),(10,35),(172,35)],line=K,w=12,grad=((0,-160,0,35),['ffd981','e8963a'])); d.poly([(-70,-222),(70,-222),(70,-178),(-70,-178)],'14161a','f2c14e',6); d.text('LAST',0,-186,38,'Barlow Condensed ExtraBold','ffcf4d',sp=4)
    d.circ(0,148,54,'fff7d6',K,13); d.circ(0,148,34,'ffe27a'); [d.circ(sg*128,150,25,'fff7d6',K,9) for sg in(1,-1)]; d.poly([(-205,300),(205,300),(170,352),(-170,352)],'2a2d33',K,14); d.poly([(-420,350),(420,350),(420,440),(-420,440)],K); d.text('THE LAST TRAM',0,427,78,'Anton','f0a05c',sp=9,wmax=780); finish(d,'tram')
def eye():
    d=D(); K=INK; d.poly([(0,-430),(455,350),(-455,350)],line=K,w=30,grad=((0,-430,0,350),['0f6f63','0b3c40'])); d.poly([(0,-352),(388,312),(-388,312)],line='6fe0c2',w=9)
    E=[(-255,110),(-140,-60,140,-60,255,110),(140,260,-140,260,-255,110)]; d.poly(E,'f6f3e6',K,20); d.c.save(); d.path(E); d.c.clip(); d.circ(0,100,112,line=K,w=12,grad=((0,100,112,0),['ffd23f','ff7a1f','a3260f'],0)); 
    for i in range(36): a=i*math.pi/18; d.poly([(52*math.cos(a),100+52*math.sin(a)),(100*math.cos(a),100+100*math.sin(a))],line=('6b1a0a',.55),w=4,close=False)
    d.circ(0,100,46,K); d.c.restore(); 
    for a in(0,1,2,3): x,y=[(1,0),(0,1),(-1,0),(0,-1)][a]; d.poly([(x*22,100+y*22),(x*150,100+y*150)],line='ff3b2f',w=9,close=False)
    d.circ(0,100,82,None,'ff3b2f',7); d.circ(-26,74,13,'ffffff')
    for i in range(-3,4): x=i*62; d.poly([(x*1.0,-28-abs(i)*-12),(x*1.22,-82+abs(i)*20)],line=K,w=13,close=False)
    d.text('EYES UP',0,296,96,'Anton','eafff8',sp=14,wmax=400); d.fx('holo',lambda q:(q.move_to(0,-430),q.line_to(455,350),q.line_to(-455,350),q.close_path(),q.fill())); finish(d,'eye')
def onetap():
    d=D(); K=INK; r=np.random.default_rng(5); P=[]
    for i in range(26): a=i*2*math.pi/26; R=(440 if i%2 else 318)*r.uniform(.88,1.05); P.append((R*math.cos(a),R*math.sin(a)))
    d.poly(P,line=K,w=22,grad=((0,-430,0,430),['ffe14d','ff9d1f'])); P=[(p[0]*.8,p[1]*.8) for p in P]; d.poly(P,'fff8df')
    d.c.save(); d.c.rotate(-.62); d.poly([(-205,-62),(90,-62),(90,62),(-205,62)],line=K,w=18,grad=((0,-62,0,62),['7d5514','ffe08a','c98f2a','6d4710'])); d.poly([(-240,-70),(-205,-70),(-205,70),(-240,70)],line=K,w=16,grad=((0,-70,0,70),['7d5514','ffe08a','6d4710'])); d.poly([(90,-56),(180,-56,255,-24,292,0),(255,24,180,56,90,56)],line=K,w=18,grad=((0,-56,0,56),['8d3d20','f0a070','74301a'])); d.poly([(-190,-24),(80,-24)],line=('ffffff',.75),w=9,close=False); d.c.restore()
    d.poly([(-385,150),(395,95),(405,275),(-375,330)],'d6261c',K,22); d.c.save(); d.c.rotate(-.0705); d.text('ONE TAP',-8,285,190,'Anton','ffffff',K,24,sp=10,wmax=690); d.c.restore(); finish(d,'onetap')
def claw():
    d=D(); K=INK; d.poly([(-330,-400),(330,-400),(360,-60),(330,190,150,370,0,440),(-150,370,-330,190,-360,-60)],line=K,w=26,grad=((0,-400,0,440),['33373e','17191d'])); d.poly([(-285,-355),(285,-355),(312,-60),(285,160,130,320,0,385),(-130,320,-285,160,-312,-60)],line='ff7a1f',w=8)
    for i,(x,y,k) in enumerate(((-150,10,.92),(10,-10,1.06),(165,-30,.9))):
        P=[(x+110*k,y-300*k),(x+30*k,y-190*k,x-70*k,y+40*k,x-120*k,y+300*k),(x+5*k,y+150*k,x+95*k,y-60*k,x+150*k,y-262*k),(x+138*k,y-285*k,x+125*k,y-296*k,x+110*k,y-300*k)]; d.poly(P,line=K,w=22,grad=((0,-300,0,300),['fff3b0','ffb02e','ff6a1f','b51f12'])); d.poly([(x+118*k,y-250*k),(x+50*k,y-120*k,x-20*k,y+60*k,x-70*k,y+190*k)],line=('fff9dc',.8),w=8,close=False); d.fx('foil',lambda q,P=P:(q.move_to(*P[0]),q.curve_to(*P[1]),q.curve_to(*P[2]),q.close_path(),q.fill()))
    finish(d,'claw')
def smoke():
    d=D(); K=INK; C=[(-255,-60,150),(-130,-190,165),(60,-235,175),(230,-120,160),(285,50,130),(-300,95,120),(0,-40,240),(150,70,170),(-150,90,165)]
    for x,y,r in C: d.circ(x,y,r+13,K)
    for x,y,r in C: d.circ(x,y,r,'cfd6db')
    for x,y,r in C: d.circ(x-r*.13,y-r*.16,r*.80,('eef2f4',.9))
    for x,y,r in((-60,-160,90),(120,-150,95),(-190,-70,80)): d.circ(x,y,r,('ffffff',.65))
    d.c.save(); d.c.translate(0,235); d.poly([(-92,-125),(92,-125),(92,185),(-92,185)],line=K,w=20,grad=((-92,0,92,0),['3f5a3c','8bab7c','2f452d'])); d.poly([(-92,-70),(92,-70),(92,-30),(-92,-30)],'f2f0e6',K,8); d.poly([(-60,-178),(60,-178),(60,-125),(-60,-125)],'8a9299',K,16); d.poly([(60,-165),(135,-150),(122,40),(98,40)],'aab2b8',K,14); d.circ(-98,-160,34,None,'d8b24a',13); d.text('M18',0,110,86,'Black Ops One','f2f0e6'); d.c.restore()
    for sg in(1,-1): d.poly([(sg*50,-115),(sg*175,-160),(sg*160,-80),(sg*80,-62)],K); d.poly([(sg*82,-104),(sg*152,-128),(sg*142,-90),(sg*92,-78)],'ff5a2a')
    d.poly([(-120,-5),(-60,40),(-20,5),(25,42),(70,2),(125,30)],line=K,w=20,close=False); finish(d,'smoke')
def defused():
    d=D(); K=INK; d.circ(0,0,425,line=K,w=24,grad=((0,-425,0,425),['1d6fb8','0c3563'])); d.circ(0,0,385,None,'bfe3ff',8)
    for i in(-1,0,1): d.poly([(-150+i*105,-150),(-48+i*105,-150),(-48+i*105,150),(-150+i*105,150)] if 0 else [(i*108-50,-140),(i*108+50,-140),(i*108+50,170),(i*108-50,170)],line=K,w=14,grad=((i*108-50,0,i*108+50,0),['b3432f','ee8a66','8b2c1c']))
    d.poly([(-172,-75),(172,-75),(172,-35),(-172,-35)],'2a2d33',K,8); d.poly([(-172,80),(172,80),(172,120),(-172,120)],'2a2d33',K,8); d.poly([(-128,-68),(128,-68),(128,62),(-128,62)],'101316',K,14); d.text('0.01',0,38,112,'Barlow Condensed ExtraBold','58ff8a',sp=6)
    for (x,y),c,b in(((-108,-140),'e33b2f',(-200,-300,-40,-330,-30,-235)),((108,-140),'2f8cff',(200,-300,60,-340,40,-240)),((0,-140),'f7d13a',(20,-200,-10,-220,0,-232))):
        for w,q in((30,K),(17,c)): d.poly([(x,y),b],line=q,w=w,close=False)
    d.c.save(); d.c.translate(4,-255); d.c.rotate(.12)
    for sg in(1,-1): d.poly([(sg*4,0),(sg*22,-20),(sg*34,-70),(sg*8,-112),(sg*2,-60)],'dfe5ea',K,10); d.poly([(sg*4,4),(sg*34,30),(sg*92,8)],line=K,w=36,close=False); d.poly([(sg*4,4),(sg*34,30),(sg*92,8)],line='f28a1f',w=19,close=False)
    d.c.restore(); d.poly([(-400,215),(400,215),(350,335),(-350,335)],'f7f4ea',K,20); d.text('DEFUSED',0,322,116,'Anton','0c3563',sp=16,wmax=600); finish(d,'defused')
def ace():
    d=D(); K=INK; d.poly([(-285,-430),(285,-430),(318,-397),(318,397),(285,430),(-285,430),(-318,397),(-318,-397)],line=K,w=22,grad=((-300,-400,300,400),['fdfcf7','e6e2d6'])); d.poly([(-280,-392),(280,-392),(280,392),(-280,392)],line='c9a24a',w=7)
    S=[(0,-250),(70,-130,235,-60,235,70),(235,190,85,205,40,125),(45,190,75,235,110,262),(-110,262),(-75,235,-45,190,-40,125),(-85,205,-235,190,-235,70),(-235,-60,-70,-130,0,-250)]; d.poly(S,line=K,w=14,grad=((0,-250,0,262),['3a3f47','0c0d10']))
    r=np.random.default_rng(2)
    for x,y in((-105,40),(100,30),(0,-90),(-8,75),(20,190)):
        P=[((34 if i%2 else 20)*r.uniform(.8,1.2)*math.cos(i*math.pi/7)+x,(34 if i%2 else 20)*r.uniform(.8,1.2)*math.sin(i*math.pi/7)+y) for i in range(14)]; d.poly(P,'c9ced4'); d.circ(x,y,14,K)
    for sg in(1,-1): d.c.save(); d.c.scale(sg,sg); d.text('A',-228,-285,118,'Anton',K); d.c.save(); d.c.translate(-228,-238); d.c.scale(.12,.12); d.poly(S,K); d.c.restore(); d.c.restore()
    d.text('FIVE DOWN',-40,358,62,'Anton','a87c22',sp=5,wmax=330); d.fx('foil',lambda q:(q.rectangle(-285,-397,570,794),q.set_line_width(16),q.stroke())); d.fx('foil',lambda q:(q.rectangle(-215,300,350,70),q.fill())); finish(d,'ace')
def scar():
    d=D(); K=INK; im=cv2.imread('/home/claude/ue/BlockStrikeUE/Import/UI/logo_word.png',-1); sc=cv2.imread('/home/claude/ue/BlockStrikeUE/Import/UI/logo_scar.png',-1)
    d.poly([(-470,-190),(430,-262),(470,190),(-430,262)],line=K,w=24,grad=((-470,-200,470,200),['2a2d34','101216','2a2d34'])); d.poly([(-436,-160),(400,-226),(436,160),(-400,226)],line='ff7a1f',w=7)
    for i in range(-9,10): d.c.save(); d.path([(-436,-160),(400,-226),(436,160),(-400,226)]); d.c.clip(); d.poly([(i*95-60,-300),(i*95+60,300)],line=('ffffff',.045),w=30,close=False); d.c.restore()
    for a in(im,sc):
        h,w=a.shape[:2]; p=a.astype('f4'); p[...,:3]*=p[...,3:]/255; b=p.astype('u1').copy(); s=cairo.ImageSurface.create_for_data(bytearray(b.tobytes()),cairo.FORMAT_ARGB32,w,h,w*4); d.c.save(); k=830/w*1.18; d.c.rotate(-.078); d.c.scale(k,k); d.c.set_source_surface(s,-w/2,-h/2); d.c.paint(); d.c.restore()
    d.fx('holo',lambda q:(q.move_to(-470,-190),q.line_to(430,-262),q.line_to(470,190),q.line_to(-430,262),q.close_path(),q.fill())); finish(d,'scarline')
def skull():
    d=D(); K='1c1206'; G=['fff6cf','f2c14e','b57a17','ffe28a','8a5510']
    H=[(0,-215),(150,-215),(275,-110),(285,50),(215,135),(190,200),(150,262),(0,280)]
    d.poly([(-240,-255),(-290,-430),(-160,-335),(-95,-465),(0,-350),(95,-465),(160,-335),(290,-430),(240,-255),(0,-215)],line=K,w=22,grad=((-290,-430,290,-215),G))
    for x,y in((-290,-430),(-95,-465),(95,-465),(290,-430)): d.circ(x,y,24,'d6261c',K,10)
    for sg in(1,-1):
        d.path([(p[0]*sg,p[1]) for p in H]); d.paint(None,K,22,((0,-215,sg*290,280),['fff1b8','eab944','a86c14'] if sg<0 else ['e9b23c','a36712','5f3a08']))
        d.poly([(sg*0,-215),(sg*150,-215),(sg*120,-120),(0,-90)],'ffe9a0' if sg<0 else 'd49a2c'); d.poly([(sg*150,-215),(sg*275,-110),(sg*200,-60),(sg*120,-120)],'f0c04a' if sg<0 else 'b57a17'); d.poly([(sg*285,50),(sg*215,135),(sg*165,80),(sg*225,10)],'d9a032' if sg<0 else '7d4e0e')
        d.poly([(sg*52,-40),(sg*175,-62),(sg*205,30),(sg*140,84),(sg*66,62)],K); d.poly([(sg*120,-5),(sg*150,-12),(sg*152,16),(sg*124,20)],'ff5a1f')
    d.poly([(0,70),(42,140),(0,128),(-42,140)],K); d.poly([(-150,185),(150,185),(140,240),(-140,240)],K)
    for i in range(-3,4): d.poly([(i*40-15,192),(i*40+15,192),(i*40+13,234),(i*40-13,234)],'ffe9a0' if i<0 else 'd49a2c')
    d.poly([(-28,-200),(12,-140),(-20,-95),(18,-40)],line='7c1a0a',w=16,close=False)
    d.poly([(-400,295),(400,295),(440,365),(400,435),(-400,435),(-440,365)],line=K,w=22,grad=((0,295,0,435),['3a2608','1c1206'])); d.text('LAST ONE STANDING',0,408,96,'Anton','f2c14e',sp=5,wmax=730)
    def f(q): [ (q.move_to(sg*0,-215),[q.line_to(sg*p[0],p[1]) for p in H],q.close_path(),q.fill()) for sg in(1,-1)]; q.move_to(-240,-255); [q.line_to(*p) for p in((-290,-430),(-160,-335),(-95,-465),(0,-350),(95,-465),(160,-335),(290,-430),(240,-255),(0,-215))]; q.fill(); q.rectangle(-370,325,740,90); q.fill()
    d.fx('foil',f); finish(d,'skull',edge=(150,205,240))
def sign(name,who,font,size,slant,flour,tint):
    """signed in silver paint on a hologram, with the name of the game and the year set small beneath, as at the big events"""
    d=D(); q=d.c; q.select_font_face(font); q.set_font_size(size); e=q.text_extents(who); k=930/e[2]; 
    def pathto(c):
        c.save(); c.rotate(-.13); c.translate(-e[2]*k/2-e[0]*k,60); c.scale(k,k); c.select_font_face(font); c.set_font_size(size); c.move_to(0,0); c.text_path(who); c.restore(); c.save(); c.rotate(-.13); c.move_to(*flour[0]); [c.curve_to(*p) for p in flour[1:]]; c.restore()
    for w,col in((92,'0d0f14'),(76,'15181f')): pathto(q); q.set_source_rgba(*hx(col)); q.set_line_width(w); q.stroke_preserve(); q.fill()
    pathto(q); h=cairo.LinearGradient(-430,-260,430,300); [h.add_color_stop_rgba(i/8,*hx(c)) for i,c in enumerate(['1b6b8f','5a2bb0','a11f7a','c2452a','a8851c','2b8f55','1b6b8f','4a2bb0','8f1f6a'])]; q.set_source(h); q.set_line_width(58); q.stroke_preserve(); q.set_source_rgba(*hx(tint)); q.set_line_width(24); q.stroke_preserve(); q.new_path()
    g=cairo.LinearGradient(-300,-200,300,250); [g.add_color_stop_rgba(i/6,*hx(c)) for i,c in enumerate(['ffffff','b9c4cf','f7fafc','8f9aa6','ffffff','aab5c0','f3f6f8'])]; 
    c=q; c.save(); c.rotate(-.13); c.translate(-e[2]*k/2-e[0]*k,60); c.scale(k,k); c.select_font_face(font); c.set_font_size(size); c.move_to(0,0); c.text_path(who); c.restore(); c.set_source(g); c.set_line_width(5); c.stroke_preserve(); c.fill()
    c.save(); c.rotate(-.13); c.move_to(*flour[0]); [c.curve_to(*p) for p in flour[1:]]; c.restore(); c.set_source(g); c.set_line_width(11); c.stroke()
    c.save(); c.rotate(-.13); c.translate(0,0); d.poly([(-60,262),(440,262),(420,336),(-80,336)],'0d0f14','0d0f14',22); d.poly([(-60,262),(-18,262),(-38,336),(-80,336)],'ff7a1f'); d.text('SCARLINE',92,321,60,'Barlow Condensed ExtraBold','ffffff',sp=3,wmax=196); d.text('DEV 2026',312,321,60,'Barlow Condensed ExtraBold','ff9d4a',sp=3,wmax=186); c.restore()
    def f(c): pathto(c); c.set_line_width(80); c.stroke_preserve(); c.fill()
    d.fx('holo',f); d.fx('foil',lambda c:(pathto(c),c.set_line_width(10),c.stroke())); finish(d,name,14,(20,22,27))
ALL=dict(cinder=cinder,foundry=foundry,harbor=harbor,dunes=fox,hanok=tiger,tram=tram,eye=eye,onetap=onetap,claw=claw,smoke=smoke,defused=defused,ace=ace,scarline=scar,skull=skull,young=lambda:sign('young','Youngpugger','Mrs Saint Delafield',300,0,[(-250,215),(-30,150,260,150,450,70),(300,175,60,200,-90,240)],'5a2bff'),gould=lambda:sign('gould','G0ouldy','Nothing You Could Do',235,0,[(-380,190),(-100,120,200,120,440,40),(280,150,20,180,-70,225)],'e0185f'))
if __name__=='__main__':
    for n in sys.argv[1:] or ALL: ALL[n]()
    I=[]
    for n in ALL:
        a=cv2.imread(f'ui/st_{n}.png',-1); a=cv2.resize(a,(420,420),interpolation=cv2.INTER_AREA).astype('f4'); k=a[...,3:]/255; I.append((a[...,:3]*k+np.array([92,84,80])*(1-k)).astype('u1'))
    cv2.imwrite('/tmp/st.jpg',np.vstack([np.hstack(I[i:i+4]) for i in range(0,16,4)]))
