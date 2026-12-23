"""White outlines of every weapon and the kill feed's signs -> Import/UI/ic_*.png"""
import os,numpy as np,cairocffi as C
from PIL import Image
O='/tmp/z2/Import/UI/'; os.makedirs(O,exist_ok=True)
SRC=dict(ak='def_ak',g3='ak_g3',m4='def_m4',g36='m4_36',awp='def_awp',r700='awp_r7',deagle='def_deagle',karambit='def_karambit',m9='def_m9',butterfly='def_butterfly',flip='def_flip',stiletto='def_stiletto',bowie='def_bowie')
for k,f in SRC.items():
    p='export/thumbs/'+f+'.webp'
    if not os.path.exists(p): print('none',p); continue
    a=np.array(Image.open(p).convert('RGBA'))[...,3]; y,x=np.where(a>60); a=a[y.min():y.max()+1,x.min():x.max()+1]; h=96; w=round(a.shape[1]*h/a.shape[0]); 
    if w>384: h=round(h*384/w); w=384
    m=np.array(Image.fromarray(a).resize((w,h),Image.LANCZOS)); W=np.zeros((h+8,w+8,4),'u1'); W[...,:3]=255; W[4:-4,4:-4,3]=m; Image.fromarray(W).save(O+f'ic_{k}.png'); print(k,W.shape)
def icon(n,draw,w=96,h=96):
    s=C.ImageSurface(C.FORMAT_ARGB32,w,h); c=C.Context(s); c.set_source_rgba(1,1,1,1); c.set_line_width(7); c.set_line_cap(C.LINE_CAP_ROUND); c.set_line_join(C.LINE_JOIN_ROUND); draw(c); a=np.frombuffer(bytes(s.get_data()),'u1').reshape(h,w,4)[...,3]; W=np.full((h,w,4),255,'u1'); W[...,3]=a; Image.fromarray(W).save(O+f'ic_{n}.png')
def head(c): # a head in a sight
    c.arc(48,40,15,0,7); c.fill(); c.move_to(20,86); c.curve_to(22,62,36,60,48,60); c.curve_to(60,60,74,62,76,86); c.close_path(); c.fill(); c.set_line_width(5); c.arc(48,40,28,0,7); c.stroke()
    for x,y,X,Y in((48,2,48,18),(48,62,48,70),(10,40,26,40),(70,40,86,40)): c.move_to(x,y); c.line_to(X,Y); c.stroke()
def smoke(c):
    for x,y,r in((30,58,20),(52,44,24),(70,60,18),(48,66,18)): c.arc(x,y,r,0,7); c.fill()
def wall(c):
    c.rectangle(40,8,16,80); c.fill(); c.move_to(4,48); c.line_to(30,48); c.stroke(); c.move_to(66,48); c.line_to(90,48); c.stroke(); c.move_to(78,36); c.line_to(91,48); c.line_to(78,60); c.stroke()
def noscope(c):
    c.arc(48,48,34,0,7); c.stroke(); c.move_to(48,22); c.line_to(48,74); c.move_to(22,48); c.line_to(74,48); c.stroke(); c.set_line_width(10); c.move_to(16,80); c.line_to(80,16); c.stroke()
def air(c):
    for y in(36,60,84): c.move_to(22,y); c.line_to(48,y-24); c.line_to(74,y); c.stroke()
def he(c): c.arc(46,58,28,0,7); c.fill(); c.rectangle(36,14,20,18); c.fill(); c.move_to(56,18); c.curve_to(76,18,80,34,80,50); c.stroke()
def can(c): c.rectangle(32,28,32,60); c.fill(); c.rectangle(39,10,18,14); c.fill(); c.move_to(58,14); c.curve_to(74,16,76,28,76,42); c.stroke()
def flash(c): can(c); c.set_operator(C.OPERATOR_CLEAR); [ (c.arc(48,y,5,0,7),c.fill()) for y in(42,58,74)]; c.set_operator(C.OPERATOR_OVER)
def c4(c): c.rectangle(12,34,72,42); c.fill(); c.set_operator(C.OPERATOR_CLEAR); c.rectangle(24,44,30,12); c.fill(); c.arc(68,50,5,0,7); c.fill(); c.set_operator(C.OPERATOR_OVER); c.move_to(26,32); c.curve_to(26,12,58,12,58,32); c.stroke()
def skull(c): c.arc(48,40,30,0,7); c.fill(); c.rectangle(32,60,32,24); c.fill(); c.set_operator(C.OPERATOR_CLEAR); c.arc(36,42,8,0,7); c.fill(); c.arc(60,42,8,0,7); c.fill(); [ (c.rectangle(x,72,3,14),c.fill()) for x in(40,47,54)]; c.set_operator(C.OPERATOR_OVER)
for n,f in dict(head=head,smoke_through=smoke,wall=wall,noscope=noscope,air=air,he=he,flash=flash,nade=can,c4=c4,skull=skull).items(): icon(n,f)
F=sorted(os.listdir(O)); S=Image.new('RGB',(1500,620),(40,44,48)); x=y=10
for f in F:
    if not f.startswith('ic_'): continue
    im=Image.open(O+f); 
    if x+im.width>1490: x=10; y+=115
    S.paste(im,(x,y),im); x+=im.width+12
S.save('/tmp/ic.png')
