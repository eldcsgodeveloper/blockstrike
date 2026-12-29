cd /home/claude/ue; python3 lux4.py >/dev/null && timeout 280 node luxview.mjs "$@" 2>&1 | grep -av "proxy\|google\|host\|Allowed\|README\|domains" | cut -c1-500
python3 - "$@" <<'P'
from PIL import Image,ImageDraw
import sys
W=Image.new('RGB',(1840,5000)); y=5
for i in open('/tmp/lux_list.txt').read().split():
    if '__' in i: continue
    h=0
    for t in (0,1): a=Image.open(f'/tmp/lux_{i}_{t}.jpg'); W.paste(a,(t*920,y)); h=a.height
    ImageDraw.Draw(W).text((6,y+3),i,fill=(255,255,0)); y+=h+8
W.crop((0,0,1840,min(y,5000))).save('/tmp/o.jpg')
P
