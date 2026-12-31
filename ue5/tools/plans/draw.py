from plan import *
A='/home/claude/ue/BlockStrikeUE/Content/Data/Fonts/'
f=lambda n,s:ImageFont.truetype(A+n,s)
H1=f('BarlowCondensed_700Bold.ttf',54);H2=f('BarlowCondensed_600SemiBold.ttf',30);T=f('Barlow_500Medium.ttf',26);N=f('BarlowCondensed_700Bold.ttf',22)
C={'#':(24,26,29),'c':(120,104,78),'C':(150,122,80),'W':(196,120,60),'H':(86,142,214),'r':(136,176,226),'L':(240,214,90)}
S=19
for m,(name,ed) in P.items():
    g,j=base(m); n=new(g,ed); h,w=len(g),len(g[0]); y0=130; W=w*S*2+140; items=[e for e in ed if e[5]]; rows=(len(items)+1)//2
    im=Image.new('RGB',(W,y0+h*S+90+rows*40+90),(13,14,16)); d=ImageDraw.Draw(im)
    d.text((40,24),name,font=H1,fill=(255,255,255))
    dt=reach(n,'T')
    for q,(gg,x0,t) in enumerate(((g,40,'NOW'),(n,w*S+100,'PLAN'))):
        d.text((x0,92),t,font=H2,fill=(242,192,106))
        for y in range(h):
            for x in range(w):
                c=gg[y][x]; k=g[y][x]; col=C.get(c,(74,78,82))
                if c in 'AB' or (q and False): col=(118,74,66)
                if c=='T': col=(140,116,60)
                if c=='U': col=(64,92,124)
                if q and k=='#' and c=='.': col=(84,170,104)
                d.rectangle([x0+x*S,y0+y*S,x0+x*S+S-2,y0+y*S+S-2],fill=col)
        for s in j['sites']:
            zs=[(x,y) for y in range(h) for x in range(w) if g[y][x]==s['name']]; X,Y=x0+(min(x for x,_ in zs)+1.3)*S,y0+(max(y for _,y in zs)-.7)*S; d.text((X,Y),s['name'],font=H1,fill=(255,255,255),anchor='mm',stroke_width=3,stroke_fill=(13,14,16))
    USED=[(w*S+100+s['x']/2*S,y0+s['z']/2*S) for s in j['sites']]
    for i,e in enumerate(items):
        cx=w*S+100+((e[1]+e[3]+1)/2)*S; cy=y0+((e[2]+e[4]+1)/2)*S; ang=[(0,-1),(1,0),(0,1),(-1,0)]
        s0=[(x0b,y0b) for x0b,y0b in USED]; best=None
        for ax,ay in ang:
            X=cx+ax*((e[3]-e[1]+1)/2*S+24); Y=cy+ay*((e[4]-e[2]+1)/2*S+24)
            dd=min([abs(X-u)+abs(Y-v) for u,v in s0]+[999]); 
            if best is None or dd>best[0]+20: best=(min(dd,60),X,Y)
        _,X,Y=best; USED.append((X,Y)); d.line([X,Y,cx,cy],fill=(255,255,255),width=2)
        d.ellipse([X-15,Y-15,X+15,Y+15],fill=(255,255,255)); d.text((X,Y),str(i+1),font=N,fill=(13,14,16),anchor='mm')
        a,b=40+(i%2)*(W//2),y0+h*S+26+(i//2)*40
        d.text((a,b),'%d  %s'%(i+1,e[5]),font=T,fill=(227,223,211))
    vs='How much of the site you see from one spot:    '+'      '.join('%s  %d%% now, %d%% in the plan'%(s['name'],seen(g,s),seen(n,s)) for s in j['sites'])
    b=y0+h*S+40+rows*40; d.text((40,b),vs,font=T,fill=(242,192,106))
    x=40; b+=46
    for t,c in(('Raised',C['H']),('Steps',C['r']),('Ladder',C['L']),('Long structure',C['W']),('Opened up',(84,170,104)),('Crates',C['C']),('CT start',(64,92,124)),('T start',(140,116,60))):
        d.rectangle([x,b+6,x+20,b+26],fill=c); d.text((x+28,b),t,font=T,fill=(179,176,164)); x+=60+d.textlength(t,font=T)
    im.save('/mnt/user-data/outputs/map-plan-%s.png'%name.lower())
