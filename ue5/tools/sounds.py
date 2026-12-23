import json,subprocess,os
s=open('/home/claude/game/index.html').read(); i=s.index('SNDX = ')+7; d,_=json.JSONDecoder().raw_decode(s[i:])
O='/home/claude/ue/BlockStrikeUE/Import/Sounds/'; os.makedirs(O,exist_ok=True); g=['ak','m4','awp','deagle']
want={'guns_own':['own.'+k for k in g],'guns_world':['near.'+k for k in g]+['far.'+k for k in g],'hands':['hand.rel_'+k for k in g]+['hand.dry','hand.bolt_awp','hand.zoom'],'foley':['foot.concrete','foot.metal','foot.wood','foot.land_hard','body.hit','body.head','body.kill','body.hurt','body.die','imp.rock','imp.metal','imp.wood','imp.case','blade.swish','blade.stab','blade.clink','blade.draw','ui.click','ui.switch'],'ambience':['amb.sea','amb.wind'],'wx':['amb.rain']}
n=0
for b,ks in want.items():
    for k in ks:
        if k not in d[b]: print('no',k); continue
        for q,(t,l) in enumerate(d[b][k]):
            mono=['-ac','1'] if not k.startswith('own') and not k.startswith('amb') else []
            subprocess.run(['ffmpeg','-v','error','-y','-ss',str(t),'-t',str(l),'-i',f'/home/claude/game/snd/{b}.ogg','-ar','48000','-c:a','pcm_s16le',*mono,O+f"{k.replace('.','_')}_{q}.wav"],check=True); n+=1
print(n,'sounds')
