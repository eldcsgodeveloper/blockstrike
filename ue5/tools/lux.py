"""The Masterworks collection: finishes built for this engine (true depth, woven and engraved surfaces, metal that answers the eye). Writes Setup/lux.json and adds the skins."""
import json
PRE='''float h1(float2 p){ float3 q = frac(p.xyx * .1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); }
float2 h2(float2 p){ float3 q = frac(p.xyx * float3(.1031, .1030, .0973)); q += dot(q, q.yzx + 33.33); return frac((q.xx + q.yz) * q.zy); }
float vn(float2 p){ float2 i = floor(p), f = frac(p); f = f * f * f * (f * (f * 6 - 15) + 10); return lerp(lerp(h1(i), h1(i + float2(1,0)), f.x), lerp(h1(i + float2(0,1)), h1(i + float2(1,1)), f.x), f.y); }
float fbm(float2 p){ float a = .5, s = 0; [loop] for (int i = 0; i < 5; i++){ s += a * vn(p); p = float2(p.x * 1.6 - p.y * 1.2, p.x * 1.2 + p.y * 1.6) + 7.3; a *= .5; } return s / .97; }
float2 rt(float2 p, float a){ float s, c; sincos(a, s, c); return float2(c * p.x - s * p.y, s * p.x + c * p.y); }
float3 film(float x){ return .5 + .5 * cos(6.2832 * (x * float3(1, 1.18, 1.42) + float3(0, .33, .67))); }
float2 v2(float2 p, out float2 id, out float2 cen){ float2 i = floor(p), f = p - i; float a = 9, b = 9; id = i; cen = 0; [loop] for (int y = -1; y <= 1; y++) [loop] for (int x = -1; x <= 1; x++){ float2 g = float2(x, y), r = g + h2(i + g) * .86 + .07 - f; float d = dot(r, r); if (d < a){ b = a; a = d; id = i + g; cen = r; } else if (d < b) b = d; } return sqrt(float2(a, b)); }
'''
# each: the helpers it needs beyond PRE, then the body. In: p (gun units), px (size of a pixel in them), v (eye, along / across / out), T, K, C0..C3, V. Out: col, Emi, Ro, Me, sl (slope), Ct (clear coat)
D={}
D['damascus']=('''float lay(float2 p){ float2 w = float2(fbm(p * 1.7), fbm(p * 1.7 + 19)); return (p.y * 1.3 + p.x * .22 + fbm(p * float2(1.1, 2.1) + w * 1.9) * 2.1 + .35 * vn(p * 7)) * 13; }
float bl(float2 p){ float q = lay(p), t = abs(frac(q) - .5) * 2; return smoothstep(.36, .64, t); }''',
'''float s = q.bl(p), aa = saturate(1 - px * 26); s = lerp(.5, s, aa); float e = .004; float2 g = float2(q.bl(p + float2(e, 0)) - s, q.bl(p + float2(0, e)) - s) * aa;
col = lerp(C1, C0, s) * (.86 + .28 * q.vn(p * float2(9, 46))); Ro = lerp(.46, .17, s) + .06 * q.vn(p * 60); Me = 1; sl = clamp(g * .16, -.3, .3); sl.y += (q.h1(floor(p * float2(14, 620))) - .5) * .05 * s; Ct = .12;''')
D['carbon']=('',
'''float2 g = p * 15 * max(V.x, .1), i = floor(g), u = g - i; bool wp = frac((i.x + i.y) / 4) < .5; float d = wp ? u.x : u.y, along = wp ? u.y : u.x; float aa = saturate(1.25 - px * 24);
float2 dir = wp ? float2(0, 1) : float2(1, 0), ac = float2(dir.y, dir.x); float strand = q.vn(float2(d * 26 + dot(i, float2(17, 31)), along * 2.5)); sl = (ac * ((d - .5) * 1.0 + (strand - .5) * .3) + dir * (along - .5) * .3) * aa;
float shine = pow(saturate(1 - abs(dot(normalize(v.xy + 1e-4), dir))), 3) * saturate(length(v.xy) * 1.6); float thread = step(.86, q.h1(float2(wp ? i.x : i.y, wp ? 3 : 7))) * V.y; float3 fib = lerp(C0, C1, thread);
col = lerp(C0 * 1.4, fib * (.55 + .5 * strand) + fib * shine * 2.6, aa) * lerp(1, smoothstep(.5, .36, abs(d - .5)) * .7 + .3, aa); Ro = .34; Me = .35; Ct = 1;''')
D['opal']=('',
'''col = C0; float3 fire = 0; float2 id, ce; [loop] for (int l = 0; l < 3; l++){ float dp = .018 + l * .034; float2 o = p - v.xy / max(v.z, .32) * dp; float2 w = float2(q.fbm(o * 3.1 + l * 9), q.fbm(o * 3.1 + 40 + l * 5)); float2 r = q.v2((o + w * .22) * (8.5 - l * 1.9) + l * 13.7, id, ce);
 float2 rn = q.h2(id + l * 7), f = q.rt(float2(1, 0), rn.x * 6.2832); float turn = dot(v.xy, f) * 1.15 + rn.y; float on = smoothstep(.36, .74, q.vn(o * 2.6 + l * 21) + .28 * sin(turn * 6.2832 + rn.x * 9)); float grain = .55 + .45 * sin(dot(ce, f) * 46 + rn.x * 20 + turn * 9);
 float3 hue = lerp(q.film(turn * .55 + rn.x * .5 + V.y), C2, .12); fire += hue * hue * on * grain * smoothstep(0, .16, r.y - r.x) * (1 - l * .24); }
col = C0 + fire * .62; Emi = fire * .11; Ro = .24; Me = 0; Ct = 1; sl = 0;''')
D['deepfield']=('',
'''col = C0; Emi = 0; float2 V2 = v.xy / max(v.z, .3); [loop] for (int l = 0; l < 4; l++){ float dp = .03 + l * .075; float2 o = p - V2 * dp; float n = q.fbm(o * (1.5 + l * .5) + l * 11.3 + T * .004), m = q.fbm(o * 3.4 - l * 5.1 + n * 1.7); float c = smoothstep(.4, .86, n * .62 + m * .5); float dust = smoothstep(.42, .7, q.fbm(o * 2.7 + 60 + l * 3));
 float3 h = lerp(lerp(C1, C2, saturate(m * 1.9 - .45)), C3, smoothstep(.62, .92, m * n * 2.1)); Emi += h * c * c * dust * (.62 - l * .1); }
[loop] for (int s = 0; s < 3; s++){ float dp = .02 + s * .1; float2 o = (p - V2 * dp) * (15 + s * 11), i = floor(o), r = q.h2(i + s * 31); float d = length(o - i - .15 - r * .7), k = q.h1(i * 1.7 + s); float b = step(.8, k) * (.55 + .45 * sin(T * (1 + k * 2) + k * 50)); float w = max(.035 + .05 * (k - .8) * 5, px * 20); Emi += lerp(C3, float3(.75, .86, 1), r.x) * b * smoothstep(w, 0, d) * (1.7 - s * .4); }
Ro = .2; Me = 0; Ct = 1; sl = 0;''')
D['waves']=('',
'''float2 g = p * 7 * max(V.x, .1); float2 best = 0; float bd = 9; float row = floor(g.y * 2); [loop] for (int k = -1; k <= 2; k++){ float y = row - 1 + k; float off = frac(y * .5) * 1.0; float2 c = float2(floor(g.x - off + .5) + off, y * .5); float d = length(g - c); if (d < .5 && bd > 8){ bd = d; best = c; } }
if (bd > 8) bd = .5; float aa = saturate(1.3 - px * 30), r = bd * 2, ring = r * 4 - .02, w = .5 - abs(frac(ring) - .5); float wire = smoothstep(.17, .07, w) * aa; float id = floor(ring); float rnd = q.h1(best * 3.1);
float3 en = lerp(C1, C2, saturate(id / 3 + (rnd - .5) * .35)); en *= .72 + .5 * q.vn(p * 90) * .5 + .12 * rnd; en = lerp(lerp(C1, C2, .45), en, aa); col = lerp(en, C0, wire); Ro = lerp(.16, .24, wire); Me = wire; Ct = lerp(1, .3, wire);
float2 out2 = (g - best) / max(bd, .01); float side = frac(ring) < .5 ? -1 : 1; sl = out2 * side * smoothstep(.02, .11, w) * smoothstep(.24, .12, w) * .7 * aa;''')
D['titanium']=('',
'''float a = (p.x - V.z) / max(V.w, .1); float n = q.fbm(p * float2(1.4, 3.2)); float t = saturate(a + (n - .5) * .34 + (1 - v.z) * .16);
float3 s0 = float3(.56, .53, .5), s1 = float3(.72, .46, .13), s2 = float3(.42, .1, .3), s3 = float3(.05, .1, .52), s4 = float3(.08, .42, .72); float q4 = t * 4; col = q4 < 1 ? lerp(s0, s1, q4) : q4 < 2 ? lerp(s1, s2, q4 - 1) : q4 < 3 ? lerp(s2, s3, q4 - 2) : lerp(s3, s4, q4 - 3);
float br = lerp(.5, q.vn(p * float2(4, 120)), saturate(1.7 - px * 150)), b2 = lerp(.5, q.vn(p * float2(9, 300) + 31), saturate(1.7 - px * 370)), b3 = lerp(.5, q.vn(p * float2(16, 700) + 77), saturate(1.7 - px * 860)); float bw = (br - .5) * .3 + (b2 - .5) * .4 + (b3 - .5) * .3; col *= 1 + bw * .13; Ro = .24 + bw * .1; Me = 1; sl = float2(0, bw * .12); Ct = .1;''')
D['guilloche']=('''float ros(float2 p, float S){ float2 g = p * S; g.x += floor(g.y / .866) * .5; float2 i = float2(floor(g.x), floor(g.y / .866)); float best = 9; float2 bc = 0; [loop] for (int y = -1; y <= 1; y++) [loop] for (int x = -1; x <= 1; x++){ float2 c = i + float2(x, y) + .5; float2 w = float2(c.x - c.y * .5 + .25, c.y * .866); float2 r = p * S - w; float d = dot(r, r); if (d < best){ best = d; bc = r; } } float a = atan2(bc.y, bc.x), r = sqrt(best); return sin(r * 62 + sin(a * 12) * 2.6) * .5 + sin(r * 62 - sin(a * 12) * 2.6) * .5; }''',
'''float S = 5.2 * max(V.x, .1), e = .0011, aa = saturate(1.35 - px * S * 26); float h = q.ros(p, S); sl = float2(q.ros(p + float2(e, 0), S) - h, q.ros(p + float2(0, e), S) - h) / e * .00115 * aa; sl = clamp(sl, -.5, .5);
col = lerp(C0, C1, saturate(.5 - h * .5) * .55 * aa) * (.93 + .14 * q.vn(p * 5)); Ro = .17 + .07 * q.vn(p * 40); Me = 1; Ct = .35;''')
D['meteorite']=('',
'''float2 id, ce; float2 w = float2(q.vn(p * 2.2), q.vn(p * 2.2 + 9)) * .1; float tone = 0, edge = 1, pick = 0; float2 tilt = 0; float aa = saturate(1.4 - px * 60);
[loop] for (int k = 0; k < 4; k++){ float an = .35 + k * .7854 + (k == 2 ? .2 : 0); float2 r = q.rt(p + w * .4, an); float nb = 11 + k * 3; float y = r.y * nb, b = floor(y); float wd = .2 + .6 * q.h1(float2(b, k * 17)); float x0 = r.x * 1.6 + q.h1(float2(b, k)) * 40; float on = step(.42 + k * .06, q.h1(float2(floor(x0), b + k * 71))); float d = abs(frac(y) - .5) - wd * .5; float m = smoothstep(.05, 0, d) * on; if (m > .5){ float rr = q.h1(float2(b * 3.7 + floor(x0), k + 5)); tone = lerp(tone, .35 + .65 * rr, m); tilt = q.rt(float2(1, 0), rr * 6.28) * .11; edge = saturate(-d * 14); pick = k; } }
float flash = pow(saturate(1 - length(v.xy * .7 - tilt * 5)), 3); tone = lerp(.55, tone, aa); col = lerp(C1, C0, tone) * (1.25 + .9 * flash) * lerp(1, .55 + .45 * edge, aa) * (.9 + .2 * q.vn(p * 70)); Ro = lerp(.42, .2, tone); Me = 1; sl = tilt * aa; Ct = .25;''')
D['jade']=('''float cl(float2 p){ float2 w = float2(q_fbm(p * 1.1), q_fbm(p * 1.1 + 13)); float2 g = p * 1.5 + w * .9; float s = 0; [loop] for (int i = 0; i < 2; i++){ float2 id, ce; float2 r = v2(g * (1.35 + i) + i * 5.3, id, ce); float a = atan2(ce.y, ce.x), rr = length(ce); s = max(s, smoothstep(.58, .5, rr) * (.55 + .45 * sin(rr * 21 - a * (h1(id) > .5 ? 1 : -1) * 1.0 + h1(id) * 6)) * (1 - i * .25)); } return s; }'''.replace('q_fbm','fbm'),
'''float h = q.cl(p), e = .0035, aa = saturate(1.3 - px * 22); sl = float2(q.cl(p + float2(e, 0)) - h, q.cl(p + float2(0, e)) - h) / e * -.022 * aa; sl = clamp(sl, -.55, .55);
float n = q.fbm(p * 2.3), vein = smoothstep(.44, .5, n) * smoothstep(.56, .5, n), cloud = q.fbm(p * 5.5 + 8); col = lerp(C0, C1, saturate(cloud * 1.5 - .35)); col = lerp(col, C2, vein * .45 + smoothstep(.62, .85, cloud) * .4); col *= .62 + .55 * lerp(.6, h, aa); Emi = col * pow(1 - v.z, 2) * .22 + C1 * .012; Ro = .2 + .1 * cloud; Me = 0; Ct = .9;''')
D['abalone']=('',
'''float2 g = p * 6.2; g.x += floor(g.y * 1.6) * .37; float2 id, ce; float2 r = q.v2(float2(g.x, g.y * 1.6), id, ce); float gap = smoothstep(.03, .09, r.y - r.x); float2 rn = q.h2(id); float2 f = q.rt(float2(1, 0), rn.x * 6.28); float bands = q.fbm(q.rt(p * 5 + rn * 9, rn.y * 6.28) * float2(1, 3.4)); float t = bands * 1.7 + dot(v.xy, f) * .95 + rn.y * .4;
float3 pe = lerp(q.film(t * .8 + V.y), C1, .3); pe = pe * pe * 1.05 + .05; float lines = .8 + .2 * sin(bands * 90); col = lerp(C0, pe * lines, gap); Emi = pe * gap * .02; Ro = lerp(.3, .2, gap); Me = .45 * gap; sl = ce * .16 * gap - (1 - gap) * normalize(ce + 1e-4) * .35; Ct = 1;''')
# second go, after seeing them in the engine
D['carbon']=('',
'''float2 g = p * 40 * max(V.x, .1), i = floor(g), u = g - i; bool wp = frac((i.x + i.y) / 4) < .5; float d = wp ? u.x : u.y, along = wp ? u.y : u.x; float aa = saturate(1.35 - px * 70);
float2 dir = wp ? float2(0, 1) : float2(1, 0), ac = float2(dir.y, dir.x); float strand = q.vn(float2(d * 9 + dot(i, float2(17, 31)), along * 1.5)); sl = (ac * ((d - .5) * .7 + (strand - .5) * .25) + dir * (along - .5) * .25) * aa;
float shine = pow(saturate(1 - abs(dot(normalize(v.xy + float2(.31, .17)), dir))), 2); float tow = wp ? i.x : i.y; float thread = (frac(tow / 26) < .035 ? 1 : 0) * V.y; float3 fib = lerp(C0, C1 * .55, thread);
float3 near = fib * (.5 + .4 * strand) * (.55 + 2.1 * shine) * (smoothstep(.5, .3, abs(d - .5)) * .7 + .3); float3 far = C0 * (1 + .35 * sin((g.x + g.y) * 1.5708)); col = lerp(far, near, aa) * .8; Ro = .36; Me = .3; Ct = 1;''')
D['opal']=('''float3 pal(float t, float3 a, float3 b, float3 c, float3 d){ t = frac(t) * 4; return t < 1 ? lerp(a, b, smoothstep(0, 1, t)) : t < 2 ? lerp(b, c, smoothstep(0, 1, t - 1)) : t < 3 ? lerp(c, d, smoothstep(0, 1, t - 2)) : lerp(d, a, smoothstep(0, 1, t - 3)); }''',
'''float3 fire = 0; float2 id, ce; [loop] for (int l = 0; l < 3; l++){ float dp = .012 + l * .024; float2 o = p - v.xy / max(v.z, .32) * dp; float2 w = float2(q.fbm(o * 4.1 + l * 9), q.fbm(o * 4.1 + 40 + l * 5)); float2 r = q.v2((o + w * .2) * (11 - l * 2.4) + l * 13.7, id, ce);
 float2 rn = q.h2(id + l * 7), f = q.rt(float2(1, 0), rn.x * 6.2832); float turn = dot(v.xy, f) * 1.05 + rn.y; float on = smoothstep(.5, .92, q.vn(o * 3.3 + l * 21) * .75 + .3 + .26 * sin(turn * 6.2832 + rn.x * 9)); float grain = .8 + .2 * sin(dot(ce, f) * 40 + rn.x * 20 + turn * 9);
 float3 hue = q.pal(turn * .3 + rn.x * .22 + q.fbm(o * 1.3) * .9 + V.y, float3(.05, .42, .85), float3(.06, .72, .62), float3(.16, .80, .42), float3(.42, .26, .88)); if (rn.x > .88) hue = float3(1.0, .40, .10); hue = lerp(hue, hue * C2 * 1.5, .35); fire += hue * hue * on * grain * smoothstep(0, .2, r.y - r.x) * (1 - l * .22); }
float milk = q.fbm(p * 2.2 + 5); col = C0 * (.75 + .6 * milk) + fire * .5; Emi = fire * .06; Ro = .2; Me = 0; Ct = 1;''')
D['deepfield']=('',
'''col = C0; float3 E0 = 0; float2 V2 = v.xy / max(v.z, .3); [loop] for (int l = 0; l < 4; l++){ float dp = .03 + l * .075; float2 o = p - V2 * dp; float a = q.fbm(o * (1.5 + l * .5) + l * 11.3 + T * .004), m = q.fbm(o * 3.4 - l * 5.1 + a * 1.7), fine = q.fbm(o * 9 + m * 3 + l * 7); float c = smoothstep(.5, .86, a * .55 + m * .4 + fine * .14); float dust = smoothstep(.40, .62, q.fbm(o * 2.7 + 60 + l * 3 + fine * .3));
 float3 h = lerp(C1, C2, smoothstep(.44, .72, m)); h = lerp(h, C3, smoothstep(.72, .98, c) * smoothstep(.5, .72, fine) * .55); E0 += h * c * dust * (.5 - l * .08); }
E0 = E0 / (1 + dot(E0, float3(.5, .5, .5))); [loop] for (int s = 0; s < 3; s++){ float dp = .02 + s * .1; float2 o = (p - V2 * dp) * (24 + s * 16), i = floor(o), r = q.h2(i + s * 31); float d = length(o - i - .2 - r * .6), k = q.h1(i * 1.7 + s); float b = step(.82, k) * (.55 + .45 * sin(T * (1 + k * 2) + k * 50)); float w = max(.03 + .4 * pow((k - .82) * 5.5, 6) * .35, px * 26); E0 += lerp(C3, float3(.7, .85, 1), r.x) * b * smoothstep(w, 0, d) * (1.3 - s * .35); }
Emi = E0 * .8; Ro = .16; Me = 0; Ct = 1;''')
D['guilloche']=('''float ros(float2 p, float S){ float2 g = p * S; float a = atan2(g.y, g.x), r = length(g); float k = floor(r / 6.2832 * 1.0), n = 36; return sin(r + sin(a * n + (frac(k * .5) < .25 ? 0 : 3.14159)) * 1.5); }''',
'''if (V.y < .5){ // engine turned: rows of overlapping spots, each brushed round its own middle
 float S = 15 * max(V.x, .1); float2 g = p * S, c0 = floor(g), best = float2(9, 9); float2 bid = 0; [loop] for (int y = 1; y >= -1; y--) [loop] for (int x = 1; x >= -1; x--){ float2 c = c0 + float2(x, y) + .5; c.x += frac(c.y * .5) < .5 ? .25 : -.25; float2 r = g - c; if (length(r) < .74){ best = r; bid = c; } }
 float aa = saturate(1.5 - px * S * 2.6), r = length(best); float2 rd = best / max(r, .02), ld = normalize(v.xy * 1.6 + float2(.42, .8)); float bow = pow(abs(dot(rd, ld)), 5), ring = q.vn(float2(r * 34, q.h1(bid) * 90)); float edge = smoothstep(.74, .6, r);
 float t = (.16 + 1.05 * bow) * (.72 + .5 * ring) * lerp(.55, 1, edge); col = lerp(C1, C0, saturate(lerp(.5, t, aa))) ; sl = rd * ((ring - .5) * .16 + smoothstep(.55, .74, r) * .22) * aa; Ro = .24 + .1 * ring; Me = 1; Ct = .3; }
else { // a rose engine's pattern, cut as fine wavy rings round one point and laid bare in bright metal
 float2 c = float2(V.z, V.w), z = p - c; float S = 150 * max(V.x, .1), e = .0012, aa = saturate(1.5 - px * S * .42); float h = q.ros(z, S); sl = clamp(float2(q.ros(z + float2(e, 0), S) - h, q.ros(z + float2(0, e), S) - h) / e * .0032 * aa, -.42, .42);
 float a = atan2(z.y, z.x), fl = pow(abs(cos(a * 1 + dot(v.xy, float2(1.7, 1.1)) + .6)), 6); col = lerp(C1, C0, saturate(lerp(.62, .3 + .55 * smoothstep(-.5, .6, h), aa) + fl * .4)); Ro = .2; Me = 1; Ct = .5; }''')
D['abalone']=('''float3 pal(float t, float3 a, float3 b, float3 c, float3 d){ t = frac(t) * 4; return t < 1 ? lerp(a, b, smoothstep(0, 1, t)) : t < 2 ? lerp(b, c, smoothstep(0, 1, t - 1)) : t < 3 ? lerp(c, d, smoothstep(0, 1, t - 2)) : lerp(d, a, smoothstep(0, 1, t - 3)); }''',
'''float2 g = p * 7; g.x += q.fbm(p * 2) * .8; float t0 = q.fbm(p * float2(2.2, 4.5) + 3), t1 = q.fbm(p * float2(5, 11) + t0 * 2.6); float rib = t0 * 3.1 + t1 * 1.5 + dot(v.xy, float2(.8, .55)) * .9; float3 pe = q.pal(rib * .5 + V.y, float3(.16, .42, .62), float3(.22, .66, .60), float3(.62, .74, .58), float3(.62, .40, .60)) * 1.15;
float band = frac(rib * 3.2), seam = smoothstep(0, .12, band) * smoothstep(1, .8, band); float glint = pow(q.vn(p * float2(26, 60) + rib * 4), 2); col = pe * pe * (.42 + .5 * seam) * (.7 + .8 * glint); col = lerp(C0, col, smoothstep(.22, .36, t0 + t1 * .3)); Emi = col * .03; Ro = .2 + .1 * (1 - seam); Me = .55; sl = float2(.5, .86) * (seam - .6) * .07; Ct = 1;''')
# ---- older finishes made again with real depth: the same names and colours, drawn live instead of from a picture
D['scales']=('',
'''float S = V.x; float2 g = p * S * float2(1, -1); float2 best = 0; float bd = 9; float row = floor(g.y * 2); [loop] for (int k = -1; k <= 2; k++){ float y = row - 1 + k; float off = frac(y * .5); float2 c = float2(floor(g.x - off + .5) + off, y * .5); float l = length(g - c); if (l < .5 && bd > 8){ bd = l; best = c; } } if (bd > 8) bd = .5;
float2 d = (g - best) * 2; float t = bd * 2, aa = saturate(1.35 - px * S * 2.2), k0 = q.h1(best * 3.1), k2 = q.h1(best * 3.1 + 7.7), rim = smoothstep(.80, .87, t) * smoothstep(.985, .95, t), gap = smoothstep(.955, .99, t); float big = q.fbm(p * 1.7 + 3); float rib = sin(atan2(d.x, d.y + 1.5) * 38) * (1 - rim) * smoothstep(.2, .6, d.y + .3) * saturate(1.5 - px * S * 14);
col = lerp(C0, C1, saturate(-.05 + .4 * k0 + .6 * big + d.y * .55)); col = lerp(col, C2, rim * .85) * (.86 + .12 * rib); col = lerp(col, C3, gap * aa); float under = smoothstep(.1, -.45, d.y); col *= 1 - .8 * under * aa; Ro = .19 + .16 * k2; Me = 1; Ct = .35;
sl = float2(1, -1) * (d * float2(.62, .50) * smoothstep(0, .6, t) * (1 - gap) + (float2(k0, k2) - .5) * .30 + float2(rib * .06, -.12) + d / max(t, .05) * rim * .30) * aa;''')
D['porcelain']=('''float ink(float2 p){ float2 w = float2(fbm(p * 1.3 + 2), fbm(p * 1.3 + 31)); float sw = sin(p.x * 4.6 + w.x * 4.5); float y = p.y * 4.2 + sw * abs(sw) * 1.15 + w.y * 2.6; float f = abs(frac(y) - .5) * 2; float th = .16 + .55 * smoothstep(.35, .75, fbm(p * float2(2.2, 3.4) + w * 1.5 + 11)); float br = (vn(p * float2(5, 44) + w * 6) - .5) * .16 + (vn(p * float2(12, 130) + w * 9) - .5) * .08; float thin = smoothstep(.055, .02, abs(f - th - .17)) * smoothstep(.4, .6, fbm(p * 2.1 + 71)); return max(smoothstep(th + .05, th - .05, f + br), thin * .8); }''',
'''float m = q.ink(p * V.x), e = .003; float mx = q.ink((p + float2(e, 0)) * V.x), my = q.ink((p + float2(0, e)) * V.x); float pool = q.fbm(p * 7 * V.x + 5), edge = m * (1 - m) * 4; float3 blue = lerp(C2, C1, saturate(pool * 1.5 - .15 + edge * .5)); col = lerp(C0 * (.93 + .1 * q.fbm(p * 3)), blue, m * (.82 + .18 * pool));
float2 id, ce; float2 r = q.v2(p * 17 * V.x + q.vn(p * 26) * .5, id, ce), r2 = q.v2(p * 41 * V.x + 9, id, ce); float ln = smoothstep(.035 + px * 20, 0, r.y - r.x) * .5 * saturate(1.6 - px * 90) + smoothstep(.03 + px * 46, 0, r2.y - r2.x) * .2 * saturate(1.6 - px * 190); col = lerp(col, col * float3(.52, .47, .42), ln); Ro = .1; Me = 0; Ct = 1; sl = float2(mx - m, my - m) * -.05 / e * .06 + (float2(q.vn(p * 11), q.vn(p * 11 + 50)) - .5) * .05;''')
D['fieldpaint']=('''float ly(float2 p, float s, float style){ float2 w = float2(fbm(p * s * .8 + 3), fbm(p * s * .8 + 27)) - .5; float a = fbm(p * s + w * 1.5); return lerp(a, a * .55 + fbm(p * s * 4.3 + w * 3 + 9) * .45, style); }''',
'''float S = V.x, st = V.y, so = V.z; float gr = (q.vn(p * 420) - .5) * saturate(1.7 - px * 480) + (q.vn(p * 190 + 9) - .5) * .7 * saturate(1.7 - px * 220); float a = q.ly(p, S, st), b = q.ly(p + 17.3, S * 1.15, st), c = q.ly(p - 31.7, S * .8, st); float wd = so + px * S; float ma = smoothstep(-wd, wd, a - .50 + gr * so * 1.7), mb = smoothstep(-wd, wd, b - .545 + gr * so * 1.7), mc = smoothstep(-wd, wd, c - .565 + gr * so * 1.7);
col = lerp(C0, C1, ma); col = lerp(col, C2, mb); col = lerp(col, C3, mc * V.w); float fade = q.fbm(p * 1.6 + 60); col *= .82 + .36 * fade; col *= 1 + gr * .1; float ed = (ma * (1 - ma) + mb * (1 - mb) + mc * (1 - mc)) * 4; float hand = q.vn(p * 9 + 3); Ro = .62 - .13 * hand + .1 * ed; Me = 0; Ct = 0; sl = float2(ddx(ma + mb + mc) * fy.y - ddy(ma + mb + mc) * fx.y, ddy(ma + mb + mc) * fx.x - ddx(ma + mb + mc) * fy.x) / det * -.0011; sl = clamp(sl, -.12, .12) + (float2(q.vn(p * 300), q.vn(p * 300 + 70)) - .5) * .12 * saturate(1.7 - px * 340);''')
D['tiles']=('',
'''float2 g = p * float2(V.x, V.x * V.y); float row = floor(g.y); g.x += frac(row * .5) * V.z; float2 i = floor(g), u = g - i - .5, a = .5 - abs(u); a.y /= V.y; float d = min(a.x, a.y), aw = px * V.x, aa = saturate(1.4 - aw * 5); float gw = .034, k = q.h1(i), k2 = q.h1(i + 3.3), gl = V.w;
float chip = (q.vn(p * V.x * 9) - .5) * .05 * (1 - gl); float body = smoothstep(gw - aw, gw + aw + .012, d + chip), bev = body * smoothstep(gw + .085, gw + .01, d); float pit = q.fbm(p * V.x * 5 + k * 20), band = step(.86, q.h1(float2(floor(row / 1), 4.7))) * step(.5, gl); float3 cl = lerp(C0, C1, saturate(k * 1.1 + (pit - .5) * lerp(1.1, .35, gl))); cl = lerp(cl, C2, band); cl *= lerp(1, .74, bev * gl) * (1 - (1 - gl) * .28 * smoothstep(.45, .7, q.fbm(p * V.x * 1.3 + 9)));
float3 gt = C3 * (.75 + .5 * q.vn(p * V.x * 30)); col = lerp(gt, cl, lerp(.9, body, aa)); Ro = lerp(.9, lerp(.78 - pit * .15, .09, gl), body); Me = 0; Ct = body * gl; float2 dir = a.x < a.y ? float2(sign(u.x), 0) : float2(0, sign(u.y)); sl = (dir * bev * .62 + (float2(k, k2) - .5) * .15 * body * gl + (float2(q.vn(p * V.x * 22), q.vn(p * V.x * 22 + 40)) - .5) * .5 * (1 - gl)) * aa;''')
D['hivecell']=('''float4 hx(float2 p){ float2 s = float2(1, 1.7320508), a = p / s, b = (p - s * .5) / s; float2 ia = floor(a) + .5, ib = floor(b) + .5; float2 ra = p - ia * s, rb = p - s * .5 - ib * s; return dot(ra, ra) < dot(rb, rb) ? float4(ra, ia) : float4(rb, ib + 77.5); }
float hd(float2 r){ r = abs(r); return .5 - max(r.x, r.x * .5 + r.y * .8660254); }''',
'''float S = V.x; float4 h = q.hx(p * S); float d = q.hd(h.xy), aw = px * S, aa = saturate(1.4 - aw * 4), k = q.h1(h.zw); float wall = smoothstep(.085 + aw, .085 - aw, d); float2 V2 = v.xy / max(v.z, .35); float4 b = q.hx(p * S - V2 * .30); float bd = q.hd(b.xy), kb = q.h1(b.zw), pul = .55 + .45 * sin(T * (.7 + kb) + kb * 40); float glow = smoothstep(.5, .06, length(b.xy)) * (.25 + .9 * step(.55, kb)) * pul; float honey = q.fbm(p * S * 2.2 + V2 * .3);
float3 deep = lerp(C2, C1, glow * (.6 + .6 * honey)); col = lerp(deep * .5, C0 * (.8 + .4 * k), wall); Emi = C1 * glow * glow * (1 - wall) * 1.15 * aa + C1 * .05 * (1 - aa); Ro = lerp(.12, .32, wall); Me = wall; Ct = 1 - wall * .6; float2 r = abs(h.xy), n2 = r.x > r.x * .5 + r.y * .8660254 ? float2(sign(h.x), 0) : float2(sign(h.x) * .5, sign(h.y) * .866); sl = n2 * smoothstep(.02, .06, d) * wall * .7 * aa;''')
D['beams']=('',
'''col = C0; Ro = .1; Me = 0; Ct = 1; float2 V2 = v.xy / max(v.z, .35); [loop] for (int k = 0; k < 9; k++){ float r = q.h1(float2(k, 3.1)), r2 = q.h1(float2(k, 8.7)), a = (r - .5) * 1.5 + (frac(k * .33334) < .1 ? 1.2 : 0), dp = .015 + .02 * k; float2 o = p - V2 * dp, nn = float2(-sin(a), cos(a)); float d = abs(frac(dot(o, nn) * .8 + r2 + T * .004 * (r - .5)) - .5) / .8; float3 c = frac(k * .5) > .25 ? C1 : C2; float w = max(.0022, px * .8); float dash = .75 + .25 * sin(dot(o, float2(cos(a), sin(a))) * 9 + T * (1 + r * 2)); Emi += (c * .0022 / (d + .0035) * .55 + lerp(c, 1, .75) * smoothstep(w * 1.7, w * .4, d) * 1.6) * dash * (1 - k * .07); }
float2 g = p * 26 - V2 * 6; float2 l = abs(frac(g) - .5); float gd = smoothstep(.5 - .05 - px * 26, .5, max(l.x, l.y)) * saturate(1.3 - px * 60); Emi += lerp(C1, C2, .5) * gd * .07;''')
D['facets']=('',
'''float2 s = float2(V.x, V.x * 1.5); float2 w = p; w.x += w.y * .55; float2 id, ce; float2 r = q.v2(w * s, id, ce); float k = q.h1(id), k2 = q.h1(id + 5.5), aw = px * V.x; float e = r.y - r.x, ln = smoothstep(.0, .012 + aw * 1.6, e); float2 f = q.rt(float2(1, 0), k2 * 6.28); float ramp = saturate(dot(ce, f) * .8 + .5); float3 a = k < .3 ? C0 : k < .56 ? C1 : k < .82 ? C2 : C3; float gr = (q.vn(p * 420) - .5) * saturate(1.7 - px * 480);
float mist = smoothstep(.25, .9, ramp + gr * .5); col = lerp(a, a * .55 + C1 * .12, mist * .7); col = lerp(col * .7, col, ln); col *= .86 + .28 * q.fbm(p * 1.5 + 8); Ro = .5 - .1 * q.vn(p * 8) + (1 - ln) * .2; Me = 0; Ct = 0; sl = normalize(ce + 1e-4) * (1 - smoothstep(.0, .035, e)) * .22 * saturate(1.4 - aw * 5) + (float2(q.vn(p * 300), q.vn(p * 300 + 70)) - .5) * .1 * saturate(1.7 - px * 340);''')
D['phosphor']=('',
'''float2 V2 = v.xy / max(v.z, .35); float2 o = p - V2 * .02; float bar = q.vn(float2(o.x * 1.3, floor(o.y * 46) * .7 + floor(T * 3) * 1.7)); o.x += (bar > .82 ? (bar - .82) * .9 : 0); float2 g = o * float2(150, 90), i = floor(g), u = g - i; float aa = saturate(1.5 - px * 190); float tick = floor(T * 9); float n = q.h1(floor(o * float2(75, 45)) + tick * 3.7), sig = smoothstep(.30, .75, q.fbm(o * float2(1.6, 5) + float2(tick * .02, 0)));
float3 tri = frac(i.x / 3) < .3 ? float3(1, .12, .16) : frac(i.x / 3) < .6 ? float3(.12, 1, .22) : float3(.16, .22, 1); float dot_ = smoothstep(.5, .3, abs(u.x - .5)) * smoothstep(.55, .3, abs(u.y - .5)); float lum = n * (.16 + .5 * sig); float3 pic = lerp(C1 * lum, C2 * (.5 + lum), smoothstep(.60, .72, q.fbm(o * float2(2.4, 9) + 21 + tick * .01))); col = C0 * .6; Emi = pic * lerp(.42, tri * dot_ * 1.9, aa) * (.75 + .25 * sin(o.y * 280 + T * 5) * saturate(1.5 - px * 300)); Ro = .3; Me = 0; Ct = .45;''')
# id: design, V, colours (the old ones kept unless a better set is given)
REDO=dict(awp_dragon=('scales',(12,0,0,0),'4a2606 e0a02a ffe9ae 120604'),
 m4_cobalt=('porcelain',(1.15,0,0,0),'e9ece8 0c2468 2f62c4 000000'),de_cobalt=('porcelain',(1.5,0,0,0),'e9ece8 0c2468 2f62c4 000000'),
 ak_desert=('fieldpaint',(2.3,0,.018,1),'b99a68 7d6442 d9c59a 4d3f2c'),m4_arctic=('fieldpaint',(2.6,0,.02,.8),'dfe4e6 a3adb4 c3cacf 5d666d'),m4_sand=('fieldpaint',(3.2,1,.05,1),'b89d6c 8a7048 d9c799 6a5638'),
 de_sand=('fieldpaint',(3.6,1,.05,1),'b09463 7f6740 d2bf90 5d4c30'),awp_smoke=('fieldpaint',(3.4,1,.06,1),'5d6367 33373a 85898b 23262a'),
 de_urban=('facets',(4.6,0,0,0),'5a5f64 2b2e32 8b9094 41464b'),
 ak_brick=('tiles',(5.2,2.9,.5,0),'7a3322 a8583c 7a3322 a39a8c'),awp_tile=('tiles',(8.6,1.9,.5,1),'e6e3da d2cec2 1d3f86 8d8a82'),de_mosaic=('tiles',(13,1,0,1),'14574c 3aa58c e6d8b0 b9ab84'),de_terra=('tiles',(8.6,1,0,.35),'a4532f c98a5c e8dabb cfc0a2'),
 awp_hive=('hivecell',(13,0,0,0),'39424f 2fb4f0 04101e 000000'),awp_laser=('beams',(1,0,0,0),'05050d ff3f9a 31c6f0 000000'),ak_static=('phosphor',(1,0,0,0),'15141c b9b6d6 ff4fa0 000000'))
import lux2,lux3; D.update(lux2.D); REDO.update(lux2.R); D.update(lux3.D)
BODY='''struct LX {
%s%s
}; LX q; float3 C0 = c0.rgb, C1 = c1.rgb, C2 = c2.rgb, C3 = c3.rgb; float2 p = U * (Q.zw - Q.xy) + Q.xy; float2 fx = ddx(p), fy = ddy(p); float px = max(length(fx), length(fy));
float3 n = normalize(N), Px = ddx(Pw), Py = ddy(Pw); float det = fx.x * fy.y - fx.y * fy.x; det = abs(det) < 1e-12 ? 1e-12 : det; float3 Tx = (Px * fy.y - Py * fx.y) / det, Ty = (Py * fx.x - Px * fy.x) / det; Tx = normalize(Tx - n * dot(Tx, n) + 1e-7); Ty = normalize(Ty - n * dot(Ty, n) - Tx * dot(Ty, Tx) + 1e-7);
float3 w = normalize(Vw), v = float3(dot(w, Tx), dot(w, Ty), saturate(dot(w, n))); float3 col = 0; float2 sl = 0; Emi = 0; Ro = .4; Me = 0; Ct = 0;
{ %s }
Nn = normalize(n - (Tx * sl.x + Ty * sl.y)); return max(col, 0);'''
json.dump({k:BODY%(PRE,a,b) for k,(a,b) in D.items()},open('BlockStrikeUE/Setup/lux.json','w'))
def lin(h): return [round(((v/255+.055)/1.055)**2.4 if v>10 else v/255/12.92,5) for v in bytes.fromhex(h)]
# id, weapon, name, rarity, material, colours, V
L=[('mw_m4_carbon','m4','Twill','blue','carbon','1b1d20 c8a24a 000000 000000',(1,1,0,1)),
('mw_dg_titan','deagle','Torch Line','blue','titanium','8f8a86 000000 000000 000000',(1,0,3.2,1.35)),
('mw_ak_turned','ak','Engine Turned','blue','guilloche','cfd2d6 33363b 000000 000000',(1,0,0,1)),
('mw_awp_meteor','awp','Fallen Iron','purple','meteorite','c3c6c8 4b4c4f 000000 000000',(1,0,0,1)),
('mw_m4_wave','m4','Great Wave','purple','waves','e0b050 08254f 1f6f92 000000',(1,0,0,1)),
('mw_dg_rose','deagle','Rose Engine','pink','guilloche','ecbfa4 94574a 000000 000000',(1,1,3.75,8.98)),
('mw_awp_jade','awp','Imperial Jade','pink','jade','0e5a3a 3f9a6a cfe6c4 000000',(1,0,0,1)),
('mw_ak_deep','ak','Deep Field','red','deepfield','020308 17369c 86307f ffd9a0',(1,0,0,1)),
('mw_awp_opal','awp','Black Opal','red','opal','05060a 000000 36c0a8 000000',(1,0,0,1)),
('mw_kar_damascus','karambit','Damascus','gold','damascus','c9ccd0 2b2d31 000000 000000',(1,0,0,1)),
('mw_m9_damascus','m9','Damascus','gold','damascus','cfc2ae 33291f 000000 000000',(1,0,0,1)),
('mw_bf_abalone','butterfly','Abalone','gold','abalone','0b0d10 bfe3e0 000000 000000',(1,0,0,1)),
('mw_st_opal','stiletto','White Opal','gold','opal','59646c 000000 ffd8c0 000000',(1,.35,0,1)),
('mw_fl_titan','flip','Torch Line','gold','titanium','8f8a86 000000 000000 000000',(1,0,0,1)),
('mw_bo_meteor','bowie','Fallen Iron','gold','meteorite','b9bdc4 3c4048 000000 000000',(1,0,0,1))]
F='BlockStrikeUE/Content/Data/skins.json'; J=json.load(open(F)); S=[s for s in J['skins'] if not s['id'].startswith('mw_')]; J['cases']=[c for c in J['cases'] if c['id']!='masters']
ref={}
for s in S:
    if s.get('q') and s['id'] not in REDO and s['w'] not in ref: ref[s['w']]=s
print({w:(r['q'],r['b']) for w,r in ref.items()})
for i,(id,w,nm,r,fx,cs,V) in enumerate(L):
    q=ref[w]['q'];V=list(V)
    if fx=='titanium': V[2]=q[0]+(q[2]-q[0])*.04; V[3]=(q[2]-q[0])*.92
    S.append(dict(id=id,w=w,name=nm,r=r,cs='masters',anim=False,coat=1.0,rel=1,wear=.05,fx='lx_'+fx,c=sum([lin(c) for c in cs.split()],[]),v=V,q=q,b=ref[w]['b'],off=[0,0]))
for s in S:
    if s['id'] in REDO: fx,V,cs=REDO[s['id']]; s.update(fx='lx_'+fx,c=sum([lin(c) for c in cs.split()],[]),v=lux2.place(V,ref[s['w']]['q']),q=ref[s['w']]['q'],b=ref[s['w']]['b'],off=[0,0],coat=1.0)
S=[s for s in S if not s['id'].startswith('lu_')]; J['cases']=[c for c in J['cases'] if c['id']!='lucid']; ref['kestrel']=ref['m9']; g0=max(i for i,s in enumerate(S) if s['id'].startswith('mw_'))+1
S[g0:g0]=[dict(id=id,w=w,name=nm,r=r,cs='lucid',anim=fx not in ('homework','zen','origami'),coat=1.0,rel=1,wear=.02,fx='lx_'+fx,c=sum([lin(c) for c in cs.split()],[]),v=lux3.place(V,ref[w]['q']),q=ref[w]['q'],b=ref[w]['b'],off=[0,0]) for id,w,nm,r,fx,cs,V in lux3.L]
assert not set(REDO)-{s['id'] for s in S}
J['skins']=S; J['cases'].insert(1 if J['cases'][0]['id']=='stickers1' else 0,dict(id='masters',name='Masterworks',col='d8c79a')); J['cases'].insert(0,dict(id='lucid',name='Lucid',col='9a6cff')); json.dump(J,open(F,'w'),separators=(',',':')); print(len(S))
