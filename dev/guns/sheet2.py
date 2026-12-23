import sys, importlib; from gunlib import *
n = sys.argv[1]; m = importlib.import_module(n); reset(); m.build(); L = m.SPEC['muzzle']; c = L/2; z = -45
render(f'/tmp/guns/{n}_a.jpg', [((c, -2000, 0), (c, 0, z), L*1.06), ((c, 2000, 0), (c, 0, z), L*1.06), ((c-260, 620, 260), (c-20, 0, -20), None)], 1700, 640)
print(n, len(PARTS), 'parts', sum(len(o.data.polygons) for o, *_ in PARTS), 'triangles')
