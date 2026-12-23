
from PIL import Image, ImageDraw, ImageFont
import numpy as np
C='/tmp/ph/Cairo%5B.ttf'; L='/tmp/ph/Lalezar-.ttf'; A='/tmp/ph/ArefRuqa.ttf'
def F(p,s):
    f=ImageFont.truetype(p,s,layout_engine=ImageFont.Layout.RAQM)
    if p==C: f.set_variation_by_axes([850,0])
    return f
W=[('مقهى السلام','#1d4a3a','#f3e3b8',A),('صيدلية','#f2f0e6','#1d7a45',C),('مخبز','#b5451f','#fff0d0',L),('بقالة','#e0b23a','#5a1a12',L),('خياط','#24406a','#f0ead8',A),('حلاق','#f0ead8','#a32a24',L),('هواتف','#17305e','#ffd84a',C),('مطعم','#7a1f1a','#ffe6a8',L)]
im=Image.new('RGB',(1024,1024))
def fit(p,t,w,h):
    s=110
    while True:
        f=F(p,s); b=f.getbbox(t,direction='rtl',language='ar')
        if b[2]-b[0]<w and b[3]-b[1]<h or s<24: return f,b
        s-=4
for i,(t,b,c,p) in enumerate(W):
    q=Image.new('RGB',(512,128),b); d=ImageDraw.Draw(q); d.rectangle((5,5,506,122),outline=c,width=3); f,bb=fit(p,t,400,88); d.text((256-(bb[0]+bb[2])/2,64-(bb[1]+bb[3])/2),t,c,f,direction='rtl',language='ar'); im.paste(q,((i%2)*512,(i//2)*128))
a=np.asarray(im).astype(np.float32); R=np.random.default_rng(3); n=np.asarray(Image.fromarray(R.integers(0,255,(90,90),np.uint8)).resize((1024,1024),3)).astype(np.float32)[...,None]/255; n2=np.asarray(Image.fromarray(R.integers(0,255,(12,240),np.uint8)).resize((1024,1024),3)).astype(np.float32)[...,None]/255
dust=np.array([196,176,138],np.float32); k=np.clip((n-.45)*.4,0,.25)+np.clip((n2-.6)*.7,0,.25); a=a*.88*(1-k)+dust*k
a=a[:512]; Image.fromarray(np.concatenate([a,a]).clip(0,255).astype(np.uint8)).save('env/souk_signs.webp',quality=86)
