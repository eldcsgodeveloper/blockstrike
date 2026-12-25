#!/bin/bash
# send.sh NAME "stages" 'tour': packs code + setup texts into parts/NAME.zip
cd /home/claude/ue; rm -f /mnt/user-data/outputs/parts/*.zip; ./code.sh "$2" "$3" >/dev/null; cd BlockStrikeUE
F=$(ls /mnt/user-data/outputs/parts/code_*.zip); zip -q $F Setup/notes.txt Setup/oldest.txt; mv $F /mnt/user-data/outputs/parts/$1.zip; unzip -l /mnt/user-data/outputs/parts/$1.zip | grep -i "epic\|\.key" && echo STOP; ls -la /mnt/user-data/outputs/parts/$1.zip
