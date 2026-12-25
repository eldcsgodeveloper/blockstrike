"""the full weapon with a 2048 picture of its shadows, worn edges and grime, for Unreal: python3 bake2.py ak m4 k_karambit ..."""
import sys, importlib; sys.path.insert(0, '../knives'); from gunlib import *
OUT = '/tmp/hd'
for n in sys.argv[1:]:
    reset()
    if n.startswith('k_'): import knives; getattr(knives, n[2:])()
    else: importlib.import_module(n).build()
    finish(n, OUT, 2048, 8, 0)
