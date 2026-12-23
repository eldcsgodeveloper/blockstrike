import sys,os,zipfile,zlib,glob
SRC=sys.argv[1]; OUT='/mnt/user-data/outputs/parts/'; [os.remove(p) for p in glob.glob(OUT+'*.zip')]; F=[]
for r,_,fs in os.walk(SRC):
    for f in fs: p=os.path.join(r,f); d=open(p,'rb').read(); F.append((len(zlib.compress(d,6)),p,'Import/'+p[len(SRC)+1:]))
F.sort(reverse=True); B=[]
for s,p,a in F:
    for b in B:
        if b[0]+s<23.5e6: b[0]+=s; b[1].append((p,a)); break
    else: B.append([s,[(p,a)]])
for i,b in enumerate(B):
    with zipfile.ZipFile(OUT+f'{SRC}_{i}.zip','w',zipfile.ZIP_DEFLATED,compresslevel=6) as Z: [Z.write(p,a) for p,a in b[1]]
    print(i,os.path.getsize(OUT+f'{SRC}_{i}.zip'))
