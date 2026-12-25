import re
f='/mnt/user-data/uploads/Games/BlockStrikeUE/Saved/shots_log.txt'; m=None; R=[]
for l in open(f,errors='ignore'):
    if x:=re.search(r'map (\w+) built',l): m=dict(n=x[1],T=0,CT=0,k=[],p=[],why={},len=[]); R.append(m)
    if x:=re.search(r'round \d+ to (\w+), (.*?), (\d+) s in',l): m[x[1]]+=1; m['why'][x[2]]=m['why'].get(x[2],0)+1; m['len'].append(int(x[3]))
    if x:=re.search(r'planted (\d+) s',l): m['p'].append(int(x[1]))
    if x:=re.search(r'kill (\S+) > (\S+), .* (\d+) m',l): m['k'].append(int(x[3]))
for m in R:
    if m['len']: print(m['n'],'T',m['T'],'CT',m['CT'],m['why'],'plants',m['p'],'kill m',sum(m['k'])//max(1,len(m['k'])),'len',m['len'])
