"""export/holds.json -> BSHolds.inc: where the left hand sits on each gun (in the right hand's space), its way through a reload, and the fingers."""
import json,math
H=json.load(open('export/holds.json')); H['r700']['rl']=H['awp']['rl']
def P(a): return [a[0]*100,a[2]*100,a[1]*100]
def Q(a): return [-a[0],-a[2],-a[1],a[3]]
F=lambda v:','.join('%.4ff'%x for x in v)
names=list(H['ak']['f'])
o=['// made by pack_holds.py from the browser game: do not edit','static const TCHAR* HoldFingers[] = { %s };'%', '.join('TEXT("%s")'%n for n in names),'constexpr int32 HoldSteps = 31;','struct FBSHold { float Rest[7]; float Way[HoldSteps][7]; float Fingers[%d][4]; };'%len(names),'static const FBSHold Holds[] = {']
for k in ['ak','g3','m4','g36','awp','r700','deagle']:
    v=H[k]; R=lambda a:F(P(a[:3])+Q(a[3:]))
    # each way is kept as a difference from its own rest so the first and last steps meet it exactly
    o.append('\t{ { %s },\n\t{ %s },\n\t{ %s } },'%(R(v['rest']),', '.join('{ %s }'%R(a) for a in ([v['rest']]+v['rl'][1:-1]+[v['rest']])),', '.join('{ %s }'%F(Q(v['f'][n])) for n in names)))
o.append('};')
open('BlockStrikeUE/Source/BlockStrike/BSHolds.inc','w').write('\n'.join(o)+'\n')
