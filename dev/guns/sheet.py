import sys, importlib; from gunlib import *
n = sys.argv[1]; m = importlib.import_module(n); reset(); m.build(); L = m.SPEC['muzzle']; c = L/2; z = 45 if n == 'deagle' else -40
if n == 'deagle': render(f'/tmp/guns/{n}_a.jpg', [((c, -900, z), (c, 0, z), 420), ((c, 900, z), (c, 0, z), 420), ((520, -420, 230), (c, 0, 50), None)], 1700, 900)
else: render(f'/tmp/guns/{n}_a.jpg', [((c, -2000, 0), (c, 0, z), L*1.06), ((c, 2000, 0), (c, 0, z), L*1.06), ((180, -520, 240), (430, 0, 0), 470)])
print(n, len(PARTS), 'parts', sum(len(o.data.polygons) for o, *_ in PARTS), 'triangles')
