#!/bin/bash
# puts an update on GitHub: publish.sh <folder holding latest.json, *.manifest and packs/>. One commit on its own branch (ue5-update), so old packs don't pile up in the history.
set -e
IN=$1; V=$(python3 -c "import json,sys;print(json.load(open('$IN/latest.json'))['version'])"); W=$(mktemp -d); REPO=/home/claude/blockstrike
python3 - "$IN" "$W" <<'P'
import json,sys,os,shutil
i,w=sys.argv[1:]; j=json.load(open(i+'/latest.json')); os.makedirs(w+'/packs')
for f in ['latest.json',j['manifest']]+['packs/'+p for p in j['packs']]:
    d=open(f'{i}/{f}','rb').read(); assert d,f; assert b'ClientSecret' not in d and b'EpicKeys' not in d,f; open(f'{w}/{f}','wb').write(d)
print(j['version'],len(j['packs']),'packs',round(sum(os.path.getsize(w+'/packs/'+p) for p in j['packs'])/1e6,1),'MB')
P
cat > $W/README.md <<R
Update files for the Scarline (the Unreal game that was Block Strike UE5). The game's own Update button reads \`latest.json\` here. Made by \`ue5/tools/publish.sh\` on the main branch; not for hand editing.
R
cd $W; git init -q -b ue5-update; git add -A; git -c user.name="$(git -C $REPO config user.name)" -c user.email="$(git -C $REPO config user.email)" commit -qm "Scarline $V"
git remote add origin "$(git -C $REPO remote get-url origin)"; git push -q -f origin ue5-update; cd /; rm -rf $W; echo published $V
