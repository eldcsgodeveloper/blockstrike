#!/bin/bash
# packs code, settings and data into one file the build script unpacks. usage: code.sh "<rebuild stages or empty>" "<maps to photograph>"
cd /home/claude/ue/BlockStrikeUE; rm -f Setup/rebuild_map.txt Setup/tour.txt
[ -n "$1" ] && printf "%s" "$1" > Setup/rebuild_map.txt; printf "%s\r\n" "${2:-harbor_night}" > Setup/tour.txt
O=/mnt/user-data/outputs/parts; mkdir -p $O; N=code_$(date +%H%M%S).zip; true || rm -f $O/code_*.zip; zip -qr $O/$N BlockStrikeUE.uproject Source Config Content/Data Setup/build_map.py Setup/fx.json Setup/lux.json Setup/gloves.json Setup/tour.txt $( [ -n "$1" ] && echo Setup/rebuild_map.txt ) ; ls -la $O/$N; unzip -l $O/$N | grep -i epic && echo STOP
