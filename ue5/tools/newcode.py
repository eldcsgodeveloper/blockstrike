"""newcode.py WORD coins   makes a code that works at once, without an update: the code goes to the private list, its fingerprint to the repo (ue5/codes.json)"""
import hashlib,json,secrets,sys,os
w,n=sys.argv[1].upper(),int(sys.argv[2]); A='ABCDEFGHJKLMNPQRTUVWXY346789'; c=w+'-'+'-'.join(''.join(secrets.choice(A) for _ in range(5)) for _ in range(2))
h=hashlib.sha1(('scarline:'+c).encode()).digest()
for _ in range(200000): h=hashlib.sha1(h).digest()
p='/home/claude/ue/stick/codes_private.json'; L=json.load(open(p)); L.append(c); json.dump(L,open(p,'w'))
f='/home/claude/blockstrike/ue5/codes.json'; J=json.load(open(f)) if os.path.exists(f) else {}; J[h.hex().upper()]=dict(mark='code:'+secrets.token_hex(5),coins=n); json.dump(J,open(f,'w'),indent=1); print(c)
