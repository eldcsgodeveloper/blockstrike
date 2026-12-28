import cairocffi as C, numpy as np, math, cv2
from PIL import Image
S=2; W,H=1024*S,512*S
sf=C.ImageSurface(C.FORMAT_ARGB32,W,H); c=C.Context(sf); c.scale(S,S)
def img(p):
    im=Image.open(p).convert('RGBA'); a=np.array(im).astype('u4'); al=a[...,3:]; b=(a[...,:3]*al//255)[...,::-1]; z=np.ascontiguousarray(np.concatenate([b,al],2).astype('u1')); return C.ImageSurface.create_for_data(bytearray(z.tobytes()),C.FORMAT_ARGB32,im.width,im.height)
def put(p,x,y,s,r):
    c.save(); c.translate(x,y); c.rotate(math.radians(r)); 
    q=img(p); k=s/q.get_width()
    for i in range(6): # a soft shadow
        c.save(); c.translate(5+i,7+i*1.6); c.scale(k,k); c.translate(-q.get_width()/2,-q.get_height()/2); c.set_source_rgba(0,0,0,.10); c.mask_surface(q); c.restore()
    c.scale(k,k); c.set_source_surface(q,-q.get_width()/2,-q.get_height()/2); c.get_source().set_filter(C.FILTER_BEST); c.paint(); c.restore()
D='out/'
put(D+'st_hanok.png',668,176,236,22); put(D+'st_skull.png',352,170,236,-22); put(D+'st_scarline.png',512,128,232,-2)
# the pouch
x0,x1,y0,y1=318,706,150,500
c.save(); c.translate(512,330); c.rotate(math.radians(-3)); c.translate(-512,-330)
def pouch():
    c.new_path(); n=26; st=(x1-x0)/n
    c.move_to(x0,y0+8)
    for i in range(n): c.line_to(x0+st*(i+.5),y0); c.line_to(x0+st*(i+1),y0+8)
    c.curve_to(x1-9,y0+110,x1-9,y1-110,x1,y1-8)
    for i in range(n): c.line_to(x1-st*(i+.5),y1); c.line_to(x1-st*(i+1),y1-8)
    c.curve_to(x0+9,y1-110,x0+9,y0+110,x0,y0+8); c.close_path()
for i in range(8): c.save(); c.translate(0,3+i*1.5); pouch(); c.set_source_rgba(0,0,0,.07); c.fill(); c.restore()
pouch(); g=C.LinearGradient(x0,0,x1,0)
for t,v in((0,.10),(.06,.24),(.16,.13),(.42,.17),(.55,.30),(.66,.15),(.9,.10),(.96,.20),(1,.07)): g.add_color_stop_rgb(t,v,v*.98,v*.97)
c.set_source(g); c.fill_preserve(); c.clip()
# ember diagonal
c.save(); c.move_to(x0-20,410); c.line_to(x1+20,300); c.line_to(x1+20,y1+20); c.line_to(x0-20,y1+20); c.close_path(); g=C.LinearGradient(x0,300,x1,500); g.add_color_stop_rgb(0,.55,.12,.03); g.add_color_stop_rgb(.5,1,.42,.08); g.add_color_stop_rgb(1,.50,.10,.03); c.set_source(g); c.fill(); c.restore()
c.move_to(x0-20,410); c.line_to(x1+20,300); c.set_line_width(5); c.set_source_rgb(1,.86,.6); c.stroke()
# folds of the foil
rs=np.random.RandomState(4)
for i in range(46):
    x=rs.uniform(x0,x1); y=rs.uniform(y0+30,y1-30); L=rs.uniform(30,120); a=rs.uniform(-.5,.5)+math.pi/2*(rs.rand()<.55)
    c.move_to(x,y); c.curve_to(x+L*.3*math.cos(a),y+L*.3*math.sin(a)+6,x+L*.7*math.cos(a),y+L*.7*math.sin(a)-6,x+L*math.cos(a),y+L*math.sin(a)); w=rs.uniform(1,5); c.set_line_width(w); c.set_source_rgba(1,1,1,.05) if rs.rand()<.5 else c.set_source_rgba(0,0,0,.10); c.stroke()
# crimped ends
for ya,yb in((y0,y0+40),(y1-40,y1)):
    for i in range(40):
        x=x0+(x1-x0)*i/40; c.rectangle(x,ya,(x1-x0)/80,yb-ya); c.set_source_rgba(1,1,1,.10); c.fill(); c.rectangle(x+(x1-x0)/80,ya,(x1-x0)/80,yb-ya); c.set_source_rgba(0,0,0,.22); c.fill()
def txt(s,x,y,sz,col,bold=True,sp=0):
    c.select_font_face('Barlow Condensed' if 1 else 'sans',C.FONT_SLANT_NORMAL,C.FONT_WEIGHT_BOLD); c.set_font_size(sz); w=sum(c.text_extents(q)[4]+sp for q in s)-sp; x-=w/2; c.set_source_rgba(*col)
    for q in s: c.move_to(x,y); c.show_text(q); x+=c.text_extents(q)[4]+sp
txt('SCARLINE',512,262,62,(.95,.93,.88,1),sp=7); txt('STICKER PACK ONE',512,298,23,(1,.72,.42,1),sp=6)
txt('14',512,452,104,(.06,.05,.05,.92)); 
# light across
g=C.LinearGradient(x0,y0,x1,y1)
for t,a in((0,.16),(.2,0),(.46,0),(.53,.20),(.58,.03),(.62,.12),(.68,0),(1,0)): g.add_color_stop_rgba(t,1,1,1,a)
c.set_source(g); c.paint(); c.restore()
a=np.frombuffer(sf.get_data(),'u1').reshape(H,W,4).astype('f4'); al=np.maximum(a[...,3:],1); rgb=np.clip(a[...,:3]*255/al,0,255)[...,::-1]; o=np.concatenate([rgb,a[...,3:]],2).astype('u1')
Image.fromarray(o).resize((1024,512),Image.LANCZOS).save('ui/case_stickers1.png')
im=Image.open('ui/case_stickers1.png'); bg=Image.new('RGBA',im.size,(24,20,20,255)); bg.alpha_composite(im); bg.convert('RGB').save('/tmp/pack.jpg',quality=90)
