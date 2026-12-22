#!/usr/bin/env python3
"""Build a Block Strike release in an updates repo folder:
   make_release.py <repo_dir> <version> [--core] [--notes "text"] [--launcher N]
Copies the game page (and the server core with --core) into releases/<version>/ and writes latest.json with SHA-256 hashes."""
import hashlib, json, os, shutil, sys, re
args = sys.argv[1:]
repo, ver = args[0], args[1]
assert re.fullmatch(r'\d+\.\d+\.\d+', ver)
core = '--no-core' not in args   # always ship the server too: without it, updated players fall back to the server from their original download
notes = args[args.index('--notes') + 1] if '--notes' in args else ''
launcher = int(args[args.index('--launcher') + 1]) if '--launcher' in args else 2
here = os.path.dirname(os.path.abspath(__file__)); pc = os.path.dirname(here)
src = {'game': os.path.join(pc, 'public', 'index.html'), 'core': os.path.join(pc, 'core.js')}
page = open(src['game']).read()
assert f"const GAME_VERSION = '{ver}'" in page, 'GAME_VERSION in index.html does not match'

out = os.path.join(repo, 'releases', ver); os.makedirs(out, exist_ok=True)
files = {}
for k in (['game', 'core'] if core else ['game']):
    name = 'index.html' if k == 'game' else 'core.js'
    shutil.copyfile(src[k], os.path.join(out, name))
    files[k] = {'path': f'releases/{ver}/{name}', 'sha256': hashlib.sha256(open(src[k], 'rb').read()).hexdigest()}
man = {'version': ver, 'launcher': launcher, 'notes': notes, 'files': files, 'zip': ''}
old = os.path.join(repo, 'latest.json')
if os.path.exists(old): man['zip'] = json.load(open(old)).get('zip', '')
json.dump(man, open(old, 'w'), indent=1)
print(json.dumps(man, indent=1))
