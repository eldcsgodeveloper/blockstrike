# quick look at the hang of the clothes: python3 drape_t.py out.jpg ct_a grow bend comp puff
import sys; A=sys.argv[1:]; sys.argv=['x']
import soldiers as S
from bodylib import *
import cv2, time
def shot(objs, path, views=((.35,1.0,4.0,60),(3.5,1.0,4.0,60),(.5,1.3,2.0,60),(1.6,.75,2.6,60))):
    sc=bpy.context.scene
    for o in objs: o.data.transform(Matrix.Scale(.01,4)); o.data.shade_smooth(); m=bpy.data.materials.new('g'); m.diffuse_color=(.5,.5,.48,1); m.use_nodes=True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.3,.3,.29,1); m.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.9; o.data.materials.clear(); o.data.materials.append(m); o.hide_render=False
    l=bpy.data.lights.new('s','SUN'); l.energy=3.4; l.angle=.03; s=bpy.data.objects.new('s',l); s.rotation_euler=(.9,.25,.75); sc.collection.objects.link(s); w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; w.node_tree.nodes['Background'].inputs[0].default_value=(.55,.62,.75,1); w.node_tree.nodes['Background'].inputs[1].default_value=.7; T=[]
    for a,z,d,lens in views:
        cam=bpy.data.cameras.new('c'); cam.lens=lens; q=bpy.data.objects.new('c',cam); sc.collection.objects.link(q); v=Vector((math.sin(a),-math.cos(a),.08)).normalized(); q.location=Vector((0,-.03,z))+v*d; q.rotation_euler=(-v).to_track_quat('-Z','Y').to_euler(); sc.camera=q; sc.render.engine='CYCLES'; sc.cycles.samples=12; sc.cycles.use_denoising=False; sc.render.resolution_x=460; sc.render.resolution_y=700; sc.view_settings.view_transform='Standard'; sc.render.filepath='/tmp/sol2/_d.png'; bpy.ops.render.render(write_still=True); T.append(cv2.imread('/tmp/sol2/_d.png'))
    cv2.imwrite(path,np.hstack(T),[1,90])
if __name__=='__main__':
    n=A[1]; reset(); g=Glb(n); ks=list(g.prims); top=[k for k in ks if k in('Fatigue shirt','Techwear jacket')]; bot=[k for k in ks if k in('Fatigue pants','Cargo pants')]; t0=time.time()
    kw=dict(eval('dict(%s)'%A[2])) if len(A)>2 else {}
    sh,pn=obj(g,top),obj(g,bot); SH=drape(sh,lambda p:1.0,kw.pop('gs',.08),**kw); PN=drape(pn,S.PUFF if hasattr(S,'PUFF') else (lambda p:1.5+.6*max(0,1-abs(p[2]-34)/14)),kw.pop('gp',.12) if 'gp' in kw else .12,**kw)
    for o in (sh,pn): bpy.data.objects.remove(o)
    H=[]
    if '-f' in A:
        FOLD.clear(); bp=toB(np.linalg.inv(g.acc(g.j['skins'][0]['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1))[:,:3,3])
        for i,o in enumerate((SH,PN)): mod(o,'SUBSURF',levels=2); apply_all(o); folds(o,g.bones,bp,1+i)
        for h,P0,P1 in FOLD: setco(h,P1)
    print('sim',time.time()-t0,len(SH.data.vertices),len(PN.data.vertices)); shot([SH,PN],A[0])
