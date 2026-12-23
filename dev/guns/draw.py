# Pull-out animations: how each gun comes up into view. Keyed on an empty in Blender, with its easing curves, and sampled 40 times a second.
# Place: metres in the player's view (x right, y up, z towards the eye). Turn: radians (x muzzle up, y muzzle left, z top to the left).
# A key is [time, x, y, z, rx, ry, rz, easing into the next key]
import bpy, json, math, sys
KEYS = {
  # up from the left hip muzzle down, the left hand rips the charging handle, the bolt slams, back to the shoulder
  'ak': [[0, -.10, -.36, .10, -.95, .55, .55, 'OUT'], [.24, -.035, .012, -.035, .17, .02, -.28, 'IO'], [.40, -.045, .05, -.045, .13, -.05, -.40, 'IO'], [.53, -.03, .042, .0, .20, -.03, -.43, 'IN'], [.585, -.048, .05, -.062, .085, -.06, -.36, 'IO'], [.70, -.03, .036, -.03, .10, -.03, -.26, 'IO'], [1.0, .003, -.006, .006, -.018, .008, .018, 'IO'], [1.12, 0, 0, 0, 0, 0, 0, 'IO']],
  # comes up with the cocking handle locked back; an open hand slaps it down and the bolt flies home
  'g3': [[0, -.06, -.38, .12, -.80, .60, .35, 'OUT'], [.26, -.03, .012, -.03, .12, .04, -.18, 'IO'], [.42, -.045, .045, -.05, .15, -.02, -.33, 'IN'], [.50, -.045, .012, -.045, .06, -.02, -.24, 'OUT'], [.60, -.04, .036, -.06, .13, -.02, -.27, 'IO'], [.98, .003, -.007, .007, -.02, .006, .016, 'IO'], [1.12, 0, 0, 0, 0, 0, 0, 'IO']],
  # swung up level, a finger hooks the lever under the carrying handle and lets it snap
  'g36': [[0, .16, -.34, .10, .70, -.55, -.60, 'OUT'], [.25, -.015, .018, -.03, .11, -.04, -.14, 'IO'], [.40, -.04, .028, -.055, .09, .02, -.26, 'IO'], [.53, -.03, .022, .005, .15, .03, -.29, 'IN'], [.585, -.042, .030, -.068, .06, .01, -.22, 'IO'], [.70, -.03, .02, -.035, .08, .0, -.15, 'IO'], [.95, .003, -.006, .007, -.018, .005, .016, 'IO'], [1.08, 0, 0, 0, 0, 0, 0, 'IO']],
  # off the sling at the right shoulder, muzzle up, then a palm strike under the magazine to seat it
  'm4': [[0, .17, -.34, .12, .85, -.60, -.55, 'OUT'], [.26, -.015, .02, -.03, .10, -.05, -.16, 'IO'], [.40, -.03, .052, -.045, .19, -.07, -.36, 'IN'], [.445, -.028, .078, -.045, .25, -.06, -.40, 'OUT'], [.56, -.03, .046, -.04, .15, -.06, -.31, 'IO'], [.88, .003, -.007, .008, -.022, .006, .02, 'IO'], [1.0, 0, 0, 0, 0, 0, 0, 'IO']],
  # from the holster: whipped up with a flick, the slide racked over the top, pushed out into both hands
  'deagle': [[0, .10, -.36, .17, -1.25, .45, -.55, 'OUT'], [.20, -.02, .02, .03, .38, .06, -.10, 'IO'], [.33, -.04, .06, .01, .25, .12, -.24, 'IO'], [.45, -.035, .05, .055, .33, .13, -.27, 'IN'], [.50, -.045, .058, -.03, .16, .10, -.21, 'IO'], [.64, -.02, .03, -.015, .10, .05, -.10, 'IO'], [.84, .002, -.006, -.012, -.03, .005, .015, 'IO'], [.95, 0, 0, 0, 0, 0, 0, 'IO']],
  # heavy: heaved up from the right, sinks under its own weight, the bolt is cracked to check the chamber
  'awp': [[0, .22, -.40, .14, -.60, -.75, .70, 'OUT'], [.36, -.02, .028, -.03, .11, .03, -.06, 'IO'], [.52, -.075, .012, -.05, .035, .075, .06, 'IO'], [.66, -.085, .018, -.022, .06, .085, .10, 'IO'], [.80, -.08, .012, -.068, .02, .07, .06, 'IO'], [.92, -.06, .01, -.045, .03, .05, .04, 'IO'], [1.18, .003, -.010, .008, -.022, .005, -.012, 'IO'], [1.32, 0, 0, 0, 0, 0, 0, 'IO']],
  # comes up with the bolt open; it is driven home and locked as the stock finds the shoulder
  'r700': [[0, .20, -.38, .12, .70, -.55, .45, 'OUT'], [.32, -.10, .03, -.06, .10, .10, .17, 'IO'], [.52, -.12, .025, -.055, .06, .12, .20, 'IN'], [.655, -.115, .015, -.095, .0, .10, .15, 'IO'], [.78, -.11, .018, -.07, .035, .09, .19, 'IO'], [.90, -.07, .012, -.045, .03, .05, .09, 'IO'], [1.12, .003, -.008, .008, -.02, .004, -.012, 'IO'], [1.26, 0, 0, 0, 0, 0, 0, 'IO']],
}
FPS = 40; out = {}
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; sc.render.fps = 200
for g, ks in KEYS.items():
    o = bpy.data.objects.new(g, None); sc.collection.objects.link(o); o.rotation_mode = 'XYZ'
    for k in ks: o.location = k[1:4]; o.rotation_euler = k[4:7]; o.keyframe_insert('location', frame=k[0]*200); o.keyframe_insert('rotation_euler', frame=k[0]*200)
    act = o.animation_data.action; fc = act.fcurves if hasattr(act, 'fcurves') else [c for l in act.layers for s in l.strips for b in s.channelbags for c in b.fcurves]
    for c in fc:
        for kp, k in zip(c.keyframe_points, ks):
            e = k[7]
            if e == 'IO': kp.interpolation = 'BEZIER'
            elif e == 'OUT': kp.interpolation = 'QUART'; kp.easing = 'EASE_OUT'
            else: kp.interpolation = 'CUBIC'; kp.easing = 'EASE_IN'
            kp.handle_left_type = kp.handle_right_type = 'AUTO_CLAMPED'
        c.update()
    T = ks[-1][0]; n = math.ceil(T*FPS); S = []
    ch = {(c.data_path, c.array_index): c for c in fc}
    for i in range(n+1):
        f = min(T, i/FPS)*200; S.append([round(ch[p, a].evaluate(f)*1000) for p in ('location', 'rotation_euler') for a in range(3)])
    out[g] = dict(T=T, b=[v for s in S for v in s])
s = json.dumps(out, separators=(',', ':')); open(sys.argv[-1], 'w').write(s); print(len(s), {g: len(v['b'])//6 for g, v in out.items()})
