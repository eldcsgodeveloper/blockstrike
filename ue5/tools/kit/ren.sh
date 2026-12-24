cd /home/claude/ue && python3 kit/render.py "$@" 2>&1 | grep -i "error\|Trace\|line " | head
