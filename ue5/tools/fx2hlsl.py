"""the browser game's moving finishes (GLSL) as Unreal custom nodes (HLSL). Checked with dxc."""
import json,re,subprocess,os
J=json.load(open('export/skins/skins.json')); fx=J['fx']; lib=J['lib']
def close(s,i): # index after the bracket that closes the one at i
    d=0
    for k in range(i,len(s)):
        if s[k] in '([': d+=1
        elif s[k] in ')]':
            d-=1
            if d==0: return k+1
    raise ValueError
def args(s):
    d=0; r=['']
    for c in s:
        if c in '([': d+=1
        if c in ')]': d-=1
        if c==',' and d==0: r.append('')
        else: r[-1]+=c
    return r
def conv(s):
    s=re.sub(r'//[^\n]*','',s)
    # matrix times vector
    i=0
    while True: # rot(a) * vector
        m=re.search(r'\brot\(',s[i:])
        if not m: break
        a0=i+m.start(); e=close(s,i+m.end()-1); r=re.match(r'\s*\*\s*',s[e:])
        if not r or s[:a0].endswith('mat2 '): i=a0+4; continue
        b=e+r.end(); q=re.match(r'[A-Za-z_]\w*',s[b:]); f=b+(q.end() if q else 0)
        if f<len(s) and s[f]=='(': f=close(s,f)
        call=s[a0:e]; s=s[:a0]+f'mul({s[b:f]}, {call})'+s[f:]; i=a0+4
    while True:
        m=re.search(r'\bmat2\(',s)
        if not m: break
        e=close(s,m.end()-1); a=s[m.end():e-1]; r=re.match(r'\s*\*\s*',s[e:])
        if not r: s=s[:m.start()]+'float2x2('+a+')'+s[e:]; continue
        b=e+r.end(); q=re.match(r'[A-Za-z_]\w*',s[b:]); f=b+(q.end() if q else 0)
        if f<len(s) and s[f]=='(': f=close(s,f)
        s=s[:m.start()]+f'mul({s[b:f]}, float2x2({a}))'+s[f:]
    for n in '234':
        i=0
        while True:
            m=re.search(rf'\bvec{n}\(',s[i:])
            if not m: break
            a0=i+m.start(); p=i+m.end()-1; e=close(s,p); A=args(s[p+1:e-1])
            if len(A)==1: s=s[:a0]+f'((float{n})({A[0]}))'+s[e:]; i=a0+3
            else: s=s[:a0]+f'float{n}('+s[p+1:]; i=a0+3
        s=re.sub(rf'\bvec{n}\b',f'float{n}',s)
    s=re.sub(r'\bmat2\b','float2x2',s)
    for a,b in (('mix','lerp'),('fract','frac'),('dFdx','ddx'),('dFdy','ddy'),('mod','gmod')): s=re.sub(rf'\b{a}\(',b+'(',s)
    # atan with two arguments
    i=0
    while True:
        m=re.search(r'\batan\(',s[i:])
        if not m: break
        p=i+m.end()-1; e=close(s,p); two=len(args(s[p+1:e-1]))==2; s=s[:i+m.start()]+('atan2' if two else 'atan')+s[p:]; i=i+m.start()+5
    s=re.sub(r'\bhalf\b','half_',s); return s
L=[l for l in lib.split('\n') if l.strip() and not l.startswith('uniform') and 'fxBump' not in l and not l.startswith('//')]
HELP='\n'.join(conv(l) for l in L); MOD='float gmod(float a, float b){ return a - b * floor(a / b); } float2 gmod(float2 a, float b){ return a - b * floor(a / b); } float2 gmod(float2 a, float2 b){ return a - b * floor(a / b); } float3 gmod(float3 a, float b){ return a - b * floor(a / b); }'
def node(name):
    return f"""struct FL {{ float uT, uK; float3 uC0, uC1, uC2, uC3; float4 uV, uB; float2 uOff, vFx; float3 vNormal, vViewPosition;
{MOD}
{HELP}
void run(float2 p, inout float3 col, inout float3 emi, inout float ro, inout float me, inout float bh) {{ {conv(fx[name])} }} }}; FL l;
l.uT = T; l.uK = K; l.uC0 = C0.rgb; l.uC1 = C1.rgb; l.uC2 = C2.rgb; l.uC3 = C3.rgb; l.uV = V; l.uB = B; l.uOff = Off.xy; float2 p = float2(lerp(Q.x, Q.z, U.x), lerp(Q.y, Q.w, U.y)); l.vFx = p; l.vNormal = N; l.vViewPosition = Vw;
float3 col = .5; Emi = 0; Ro = .4; Me = .2; Bh = 0; l.run(p, col, Emi, Ro, Me, Bh); col = saturate(col); Ro = clamp(Ro, .04, 1); return col;"""
OUT={}; bad=0; os.makedirs('/tmp/fxh',exist_ok=True)
for k in fx:
    if k=='ice': continue
    c=node(k); t=f"cbuffer G {{ float T, K; float4 C0, C1, C2, C3, V, B, Off, Q; float3 N, Vw; }};\nfloat3 Node(float2 U, out float3 Emi, out float Ro, out float Me, out float Bh) {{\n{c}\n}}\nfloat4 main(float2 uv : TEXCOORD0) : SV_Target {{ float3 e; float a, b, h; float3 c = Node(uv, e, a, b, h); return float4(c + e, a + b + h); }}"
    open(f'/tmp/fxh/{k}.hlsl','w').write(t); r=subprocess.run(['/tmp/dxc/bin/dxc','-T','ps_6_0','-E','main','-HV','2021','-Fo','/dev/null',f'/tmp/fxh/{k}.hlsl'],capture_output=True,text=True,env={**os.environ,'LD_LIBRARY_PATH':'/tmp/dxc/lib'})
    if r.returncode: bad+=1; print(k,[l for l in r.stderr.split('\n') if 'error' in l][:3])
    else: OUT[k]=c
json.dump(OUT,open('BlockStrikeUE/Setup/fx.json','w')); print(len(OUT),'ok',bad,'bad')

# ---- gloves: the same designs over the glove's own cloth, colours baked in
BX=json.load(open('export/skins/glovebox.json')) if os.path.exists('export/skins/glovebox.json') else [0,0,1,1]; PT=J['pt']; PL='\n'.join(conv(l) for l in J['ptlib'].split('\n') if l.strip() and not l.startswith('//')); G={}
lin=lambda x: 'float3(%s)'%', '.join('%.5f'%(((v/255+.055)/1.055)**2.4 if v>10 else v/255/12.92) for v in (int(x[i:i+2],16) for i in (1,3,5)))
for s in J['skins']:
    if s['w']!='glove': continue
    nm=s.get('pt') or s['fx']; pat=PT.get(nm) or fx.get(nm); c=s['c']; C=[lin(c[min(i,len(c)-1)]) for i in range(4)]; v=(s.get('v') or [.4,.5,.5,.5])+[0]*4; o=s.get('off') or [3.7,9.1]; z=s.get('gz') or 1
    code=f"""struct FL {{ float uT, uK, uW; float3 uC0, uC1, uC2, uC3; float4 uV, uB; float2 uOff, vFx; float3 vNormal, vViewPosition;
{MOD}
{HELP}
{PL}
void run(float2 p, float2 n, inout float3 col, inout float3 emi, inout float ro, inout float me, inout float bh, inout float gl) {{ {{ {conv(pat)} }} }} }}; FL l;
l.uT = T; l.uK = 3; l.uW = 0; l.uC0 = {C[0]}; l.uC1 = {C[1]}; l.uC2 = {C[2]}; l.uC3 = {C[3]}; l.uV = float4({v[0]}, {v[1]}, {v[2]}, {v[3]}); l.uOff = float2({o[0]}, {o[1]}); l.uB = float4({BX[0]+o[0]:.4f}, {BX[1]+o[1]:.4f}, {BX[2]+o[0]:.4f}, {BX[3]+o[1]:.4f}); l.vFx = U + l.uOff; l.vNormal = N; l.vViewPosition = Vw;
float3 col = .5, e = 0; float r = .4, m = .2, bh = 0, gl = 0, g = smoothstep(.35, .65, A.x); l.run(l.vFx * {z}, (l.vFx - l.uB.xy) / (l.uB.zw - l.uB.xy), col, e, r, m, bh, gl);
float kd = clamp(dot(Base, float3(.3, .59, .11)) / {s.get('lum') or .055}, .45, 1.55); Emi = e * g * .85; Ro = lerp(1, lerp(.45, 1, saturate(r * 1.3)), g); Me = m * .45 * g; return lerp(Base, saturate(col) * kd * .92, g);"""
    t=f"cbuffer G {{ float T; float3 N, Vw; }};\nfloat3 Node(float2 U, float2 A, float3 Base, out float3 Emi, out float Ro, out float Me) {{\n{code}\n}}\nfloat4 main(float4 uv : TEXCOORD0) : SV_Target {{ float3 e; float a, b; float3 c = Node(uv.xy, uv.zw, uv.xyz, e, a, b); return float4(c + e, a + b); }}"
    open(f'/tmp/fxh/{s["id"]}.hlsl','w').write(t); r=subprocess.run(['/tmp/dxc/bin/dxc','-T','ps_6_0','-E','main','-HV','2021','-Fo','/dev/null',f'/tmp/fxh/{s["id"]}.hlsl'],capture_output=True,text=True,env={**os.environ,'LD_LIBRARY_PATH':'/tmp/dxc/lib'})
    if r.returncode: print(s['id'],[l for l in r.stderr.split('\n') if 'error' in l][:4])
    else: G[s['id']]=code
json.dump(G,open('BlockStrikeUE/Setup/gloves.json','w')); print(len(G),'gloves')
