import sys, importlib; from gunlib import *
n = sys.argv[1]; m = importlib.import_module(n); reset(); m.build(); finish(n, '/tmp/guns/out', 1024, 32, 3200)
