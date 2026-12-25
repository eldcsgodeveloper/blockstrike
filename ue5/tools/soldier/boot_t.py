import sys; sys.argv=['x']
import boots as B
from bodylib import *
from drape_t import shot
reset(); g=Glb('ct_a'); KIT.clear(); B.boots_on(g,'bootK'); sh=obj(g,['Shoes','Boot shafts']); 
for v in sh.data.vertices: v.co.x+=60
L=[k[0] for k in KIT]
for o in L: act(o); bpy.ops.object.shade_auto_smooth(angle=math.radians(45)); apply_all(o)
print('tris',sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in L)); shot(L+[sh],'/tmp/bt.jpg',((.6,.12,1.5,60),(2.4,.12,1.5,60),(1.5,.12,1.5,60),(0,.12,2.6,50)))
