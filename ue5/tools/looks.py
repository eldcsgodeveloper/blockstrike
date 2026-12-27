"""One line per map: sky, sun, fog, lamps, exposure. Writes Content/Data/looks.json."""
import json,math,os
SK=json.load(open('sky/sky.json')); FLIP,OFF=1,0
def D(i): 
    p=f'export/maps/{i}.data.json'; return json.load(open(p)) if os.path.exists(p) else None
SH=dict(harbor='harbor_night',alpine='alpine_snow',tramline='tramline_rain')
def hx(s): return [round((int(s[i:i+2],16)/255)**2.2,4) for i in (1,3,5)]
L=dict(
 dunes=dict(sky='sunflowers',skyK=1.1,sun=11,sunEl=44,sunCol=hx('#ffe6c2'),fog=.012,fogCol=hx('#c9b48c'),air=.6,evMin=1.6,evMax=4.4,temp=6350),
 souk=dict(sky='kloofendal_43d_clear',skyK=1.0,sun=13,sunEl=46,sunCol=hx('#ffe9c8'),fog=.01,fogCol=hx('#cdb990'),air=.5,evMin=1.7,evMax=4.6,temp=6350),
 storm=dict(sky='kloofendal_28d_misty',skyK=1.0,skyTint=[1.0,.62,.32],sun=4.5,sunEl=34,sunSize=3,sunCol=hx('#ffc684'),fog=.11,fogFall=.03,fogCol=hx('#d99a55'),air=1.6,evMin=1.2,evMax=3.8,sat=.9,lamp=700),
 harbor=dict(sky='overcast_soil',skyK=1.9,sun=1.6,sunEl=48,sunSize=6,sunCol=hx('#eef2f8'),fog=.02,fogCol=hx('#9aa6b0'),air=.8,evMin=1.0,evMax=3.6,sat=.88,wet=.25,temp=6700),
 harbor_night=dict(sky='kloppenheim_02',skyK=.32,sun=1.7,sunEl=34,sunCol=[.35,.53,1.0],fog=.022,fogCol=hx('#1b2536'),air=1.3,evMin=-.6,evMax=2.6,bias=.1,lamp=700,lampCol=hx('#ffd8aa'),lampReach=1300,wet=.35),
 alpine=dict(sky='snow_field',skyK=1.7,sun=5,sunEl=30,sunSize=1.5,sunCol=hx('#ffeed6'),fog=.012,fogCol=hx('#c3cdd8'),air=.5,evMin=2.2,evMax=4.6,sat=.9,lamp=500),
 alpine_snow=dict(sky='mud_road',skyK=1.5,sun=.8,sunEl=50,sunSize=8,sunCol=hx('#e8f0fa'),fog=.06,fogFall=.03,fogCol=hx('#c2ccd8'),air=1.0,evMin=1.7,evMax=4.0,sat=.82,fall='snow',lamp=600,temp=6900),
 villa=dict(sky='kloofendal_48d_partly_cloudy',skyK=1.0,sun=12,sunEl=46,sunCol=hx('#ffe8c8'),fog=.01,fogCol=hx('#b9c4cf'),air=.5,evMin=1.6,evMax=4.5),
 foundry=dict(sky='wasteland_clouds',skyK=1.0,sun=8,sunEl=24,sunCol=hx('#ffc98e'),fog=.022,fogCol=hx('#a8a08a'),air=1.3,evMin=1.0,evMax=4.0,lamp=700,lampCol=hx('#ffcf96')),
 tramline=dict(sky='kloofendal_overcast',skyK=1.7,sun=2.5,sunEl=36,sunSize=4,sunCol=hx('#f2ecdf'),fog=.028,fogCol=hx('#8f979c'),air=1.1,evMin=1.0,evMax=3.6,sat=.82),
 tramline_rain=dict(sky='mud_road',skyK=.85,sun=.35,sunEl=55,sunSize=8,sunCol=hx('#dfe7f0'),fog=.05,fogFall=.05,fogCol=hx('#6f7a83'),air=1.2,evMin=.4,evMax=2.8,sat=.78,wet=1.0,fall='rain',temp=6900,lamp=600),
 hanok=dict(sky='belfast_sunset',skyK=.6,sun=2.2,sunEl=11,sunSize=1.5,sunCol=hx('#ff9a66'),fog=.024,fogCol=hx('#5a4e66'),air=1.3,evMin=-.2,evMax=2.8,lamp=420,lampCol=hx('#ffb26a'),lampReach=1000,glow=1.4),
 castle=dict(sky='table_mountain_2',skyK=1.0,sun=9,sunEl=26,sunCol=hx('#ffd9a4'),fog=.02,fogCol=hx('#a9b3bb'),air=1.0,evMin=1.2,evMax=4.2,lamp=500,lampCol=hx('#ffa552'),lampReach=900),
 office=dict(fog=.004,fogCol=[0,0,0],air=.6,evMin=.4,evMax=3.0,lamp=620,lampCol=hx('#fff4e6'),lampReach=900,lampDrop=12,lampSize=40,temp=6400),
 tube=dict(fog=.012,fogCol=[0,0,0],air=1.0,evMin=.2,evMax=2.8,lamp=560,lampCol=hx('#ffeccb'),lampReach=950,lampDrop=15,lampSize=40),
 killhouse=dict(fog=.008,fogCol=[0,0,0],air=.8,evMin=.4,evMax=3.0,lamp=1100,lampCol=hx('#fff0d8'),lampReach=1500,lampDrop=20,lampSize=30),
)
L['harbor_night']['lamp']=430; L['office']['lamp']=470; L['tube']['lamp']=480
L['alpine_snow'].update(evMin=.5,evMax=3.0)
for k,q,b in (('dunes',2.6,.45),('souk',2.6,.45),('storm',1.8,.3),('villa',2.4,.4),('castle',2.2,.4),('foundry',2.2,.4),('alpine',1.6,.2),('harbor',1.4,.3),('tramline',1.4,.3),('hanok',1.6,.3),('alpine_snow',2.2,.6),('tramline_rain',1.4,.2)): L[k]['skyLight']=q; L[k].setdefault('bias',b)
for k in ('dunes','souk','villa','castle','foundry'): L[k]['sun']=round(L[k]['sun']*.62,2); L[k]['skyLight']=3.2; L[k]['evMin']-=.6
for k,e,b,q in (('alpine',1.2,.5,2.4),('alpine_snow',.5,.6,2.4),('harbor',.2,.5,2.2),('tramline',.2,.5,2.2),('tramline_rain',-.6,.6,2.4),('storm',.6,.45,2.4)): L[k].update(evMin=e,bias=b,skyLight=q)
L['hanok'].update(evMin=-1.0,bias=.7,lamp=600,skyLight=2.2)
L['alpine'].update(pano='pano_alpine',panoTop=20,panoK=1.5)
L['villa'].update(pano='pano_villa',panoTop=11,panoK=1.0)
# the mood of each place: tint of its shadows and of its light, contrast, how much colour is left
MOOD=dict(dunes=([.90,.98,1.13],[1.05,1.0,.93],1.09,.88,6050),souk=([.90,.97,1.14],[1.06,1.0,.91],1.09,.92,6050),storm=([.98,.96,.98],[1.06,1.0,.88],1.1,.86,6500),
 harbor=([.90,.99,1.10],[1.0,1.0,.99],1.1,.84,6350),harbor_night=([.86,.98,1.16],[1.07,1.0,.90],1.1,.94,6400),alpine=([.90,.98,1.13],[1.04,1.0,.95],1.08,.88,6400),alpine_snow=([.91,.99,1.10],[1.0,1.0,1.0],1.08,.82,6500),
 villa=([.91,.98,1.12],[1.05,1.0,.93],1.08,.93,6250),foundry=([.90,1.0,1.09],[1.08,1.0,.87],1.12,.86,6400),tramline=([.92,1.0,1.06],[1.02,1.0,.95],1.12,.78,6350),tramline_rain=([.88,1.0,1.10],[1.03,1.0,.93],1.12,.78,6350),
 hanok=([.92,.96,1.12],[1.05,1.0,.92],1.07,.82,6400),castle=([.91,.98,1.11],[1.06,1.0,.91],1.09,.9,6350),office=([.93,1.0,1.06],[1.02,1.0,.97],1.08,.88,6300),tube=([.91,1.01,1.05],[1.04,1.0,.92],1.09,.88,6350),killhouse=([.92,1.0,1.06],[1.04,1.0,.94],1.1,.86,6350))
for k,(sh,hi,con,sat,tmp) in MOOD.items(): L[k].update(shTone=sh,hiTone=hi,con=con,sat=sat,temp=tmp)
for k in ('dunes','souk'): L[k]['sunCol']=hx('#fff0dc'); L[k]['fogCol']=hx('#c4b89c')
for k in L: L[k]['lift']=.74
for k in ('dunes','souk','villa','castle','foundry'): L[k]['skyLight']=2.8; L[k]['sun']=round(L[k]['sun']*1.08,2)
# one treatment for every map: the same contrast and the same soft shade; each keeps only its own tint. Lamps that burn by day are nearly out
for k,v in L.items():
    out='sky' in v; v.update(con=1.08,lift=.64 if out else .68,toe=.49,sat=min(.93,max(.86,v['sat']))); 
    if out: v.update(leak=.03,bounce=1.3)
    v['shTone']=[round(1+(c-1)*.8,3) for c in v['shTone']]
for k,g in dict(dunes=.008,souk=.010,villa=.012,storm=.5,harbor=.35,alpine=.35,alpine_snow=.6,foundry=.35,tramline=.4,hanok=1.0).items(): L[k]['glow']=g
L['storm'].update(fog=.07,air=1.2); L['tramline'].update(fog=.012,air=.7,lift=.74,con=1.12,leak=.01); L['tramline_rain'].update(fog=.02,air=.8,lift=.74,con=1.13,leak=.01); L['foundry'].update(fog=.012,air=.9,lift=.72,con=1.11,leak=.015); L['hanok'].update(fog=.015,air=.9,lift=.70,con=1.1,leak=.015); L['castle'].update(fog=.012,air=.7,lift=.70,con=1.1,leak=.02); L['souk'].update(leak=.05,skyLight=3.2)
L['duel']=dict(L['dunes']); L['dunes_scars']=dict(L['dunes'])

# 1.9.0: a film grade and shafts on the four Ranked maps. shaft: glow of the sun running down past what hides it; sunFog: how much the haze shows the sun's beams
dn=dict(con=1.13,sat=.98,shTone=[.90,.975,1.13],miTone=[1.01,1.0,.985],hiTone=[1.065,1.0,.905],satSh=.92,satHi=1.04,slope=.9,toe=.53,temp=6250,sunFog=3.2,air=.9,airAhead=.62,shaft=.35,shaftFrom=.8,shaftCol=[1.0,.82,.55],shaftDark=.8,bloom=.45)
L['dunes'].update(dn); L['duel'].update(dn); L['dunes_scars'].update(dn)
L['foundry'].update(con=1.16,sat=.97,shTone=[.88,.99,1.10],miTone=[1.015,1.0,.97],hiTone=[1.10,1.0,.84],satSh=.88,satHi=1.05,slope=.9,toe=.53,sunFog=3.5,air=1.2,airAhead=.65,shaft=.5,shaftFrom=.7,shaftCol=[1.0,.70,.38],shaftDark=.75,lampFog=2.4,bloom=.5)
L['harbor_night'].update(con=1.13,sat=1.0,shTone=[.86,.99,1.15],miTone=[.985,1.0,1.02],hiTone=[1.10,1.0,.86],satSh=.9,satHi=1.08,slope=.9,toe=.52,sunFog=3.0,airAhead=.6,lampFog=3.2,shaft=.25,shaftFrom=.3,shaftCol=[.45,.62,1.0],shaftDark=.85,bloom=.6)
L['hanok'].update(con=1.14,sat=.98,shTone=[.90,.96,1.13],miTone=[1.01,.995,1.0],hiTone=[1.10,1.0,.86],satSh=.92,satHi=1.05,slope=.9,toe=.53,sunFog=4.5,air=1.1,airAhead=.68,shaft=.6,shaftFrom=.5,shaftCol=[1.0,.56,.30],shaftDark=.75,lampFog=2.2,bloom=.55)
# second pass: peach light instead of yellow, and Dunes an hour before sunset
dn=dict(sunEl=25,sun=8.6,sunCol=hx('#ffd3a0'),sunSize=.8,skyTint=[1.04,.96,.90],skyK=1.0,fog=.016,fogCol=hx('#c8ab8c'),temp=5950,con=1.12,sat=.93,shTone=[.90,.985,1.12],miTone=[1.015,.995,.995],hiTone=[1.07,.988,.925],evMin=.7,skyLight=3.0,lift=.60,sunFog=5.0,air=1.2,airAhead=.7,shaft=.4,shaftFrom=.7,shaftCol=[1.0,.74,.46],shaftDark=.7)
L['dunes'].update(dn); L['duel'].update(dn); L['dunes_scars'].update(dn)
L['foundry'].update(temp=6050,con=1.13,sat=.92,miTone=[1.01,.995,.995],hiTone=[1.08,.985,.90],fog=.018,sunFog=5.5,air=1.4,lift=.68)
L['harbor_night'].update(hiTone=[1.06,.99,.92],fog=.03,lampFog=5.0,sunFog=4.5)
L['hanok'].update(shaft=.26,shaftFrom=.9,sunFog=3.2,shaftDark=.85,con=1.12)
# third pass: half the haze, so nobody can hide in the sun; the sky keeps its blue
dn=dict(skyTint=[1.0,.975,.97],skyK=1.12,fog=.013,sunFog=2.4,air=.9,shaft=.2,shaftDark=.82,evMin=.8,sat=.95,temp=5900,hiTone=[1.06,.988,.94])
L['dunes'].update(dn); L['duel'].update(dn); L['dunes_scars'].update(dn)
L['foundry'].update(fog=.015,sunFog=2.8,air=1.1,shaft=.28)
L['harbor_night'].update(lampFog=3.6,fog=.026)
# fourth: the shafts come back half way
dn=dict(sunFog=3.4,air=1.0,shaft=.27,shaftDark=.78)
L['dunes'].update(dn); L['duel'].update(dn); L['dunes_scars'].update(dn); L['foundry'].update(sunFog=3.9,air=1.2,shaft=.36)
for k,v in L.items():
    d=D(SH.get(k,k).replace('_scars',''))
    if v.get('sky') and d:
        s=d['sun']; yaw=math.degrees(math.atan2(s[2],s[0])); v['sunYaw']=round(yaw,2); u=SK[v['sky']]['u']; v['skyYaw']=round(FLIP*(u-.5)*360+OFF-yaw,2)
json.dump(L,open('BlockStrikeUE/Content/Data/looks.json','w'),indent=1)
