# Runs inside Unreal: imports what the browser game exported. The maps themselves are put together by the game (BSWorld.cpp) from Content/Data.
import json, os, traceback, math
import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()).replace('\\', '/')
IMP = ROOT + 'Import/'
MAN = json.load(open(IMP + 'manifest.json'))
MAPS = json.load(open(IMP + 'maps.json')) if os.path.exists(IMP + 'maps.json') else {'materials': {}, 'files': []}
MAN['materials'] = {k: v for k, v in MAN['materials'].items() if v.get('gun') or v.get('skin') or k.startswith('S_')}
MAN['materials'].update(MAPS['materials'])
VM = json.load(open(IMP + 'vm.json')) if os.path.exists(IMP + 'vm.json') else {'materials': {}, 'files': [], 'arms': []}
MAN['materials'].update({k: dict(color=c, rough=r, metal=m, vc=False, em=[0, 0, 0], ns=1, clear=0, two=False, mode='opaque', win=False, opacity=1) for k, c, r, m in (('V_cut_1', [.36, .035, .02], .42, 0), ('V_cut_2', [.42, .43, .45], .33, 1))})
MAN['materials'].update({**VM['materials'], **{k: v for k, v in MAN['materials'].items() if k.startswith('V_arms')}})
# the case that finishes come in
MAN['materials'].update({'V_crate_' + k: dict(color=c, rough=r, metal=m, vc=False, em=[0, 0, 0], ns=.5, clear=0, two=False, mode='opaque', win=False, room=False, opacity=1, gun=1, mask='crate_mask') for k, c, r, m in (('poly', [.0242, .0252, .0262], .7, .05), ('dark', [.0091, .0091, .0103], .8, 0), ('foam', [.0091, .0091, .0103], .95, 0), ('rubber', [.0091, .0091, .0103], .8, 0), ('steel', [.1144, .1248, .1384], .5, .84), ('bright', [.3763, .3663, .3325], .4, .95), ('trim', [.1248, .1329, .1441], .5, .3))})
MAN['materials']['V_crate_floor'] = dict(color=[.016, .0165, .017], rough=.42, metal=.1, vc=False, em=[0, 0, 0], ns=1, clear=0, two=False, mode='opaque', win=False, room=False, opacity=1)
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
REP = {'errors': [], 'notes': []}

def note(s):
    REP['notes'].append(str(s)); unreal.log('BLOCKSTRIKE ' + str(s))

def stage(name):
    def deco(fn):
        def run(*a, **k):
            try:
                r = fn(*a, **k); note(name + ' done'); return r
            except Exception:
                REP['errors'].append(name + '\n' + traceback.format_exc()); unreal.log_error('BLOCKSTRIKE ' + name + ' ' + traceback.format_exc())
            finally:
                json.dump(REP, open(ROOT + 'Saved/import_report.json', 'w'), indent=1)
        return run
    return deco

def simple_import(files, dest):
    tasks = []
    for f in files:
        t = unreal.AssetImportTask(); t.set_editor_property('filename', f); t.set_editor_property('destination_path', dest); t.set_editor_property('automated', True); t.set_editor_property('replace_existing', True); t.set_editor_property('save', False); tasks.append(t)
    TOOLS.import_asset_tasks(tasks)

@stage('textures')
def textures():
    d = IMP + 'Textures/'; new = [f for f in sorted(os.listdir(d)) if 'retex' in only or any(o.startswith('tex:') and f.startswith(o[4:]) for o in only) or not EAL.does_asset_exist('/Game/BS/Tex/' + f.rsplit('.', 1)[0])]; note('new textures %d' % len(new))
    for i in range(0, len(new), 40): simple_import([d + f for f in new[i:i + 40]], '/Game/BS/Tex'); [EAL.save_asset('/Game/BS/Tex/' + f.rsplit('.', 1)[0], False) for f in new[i:i + 40]]; unreal.SystemLibrary.collect_garbage()
    nor, lin = {'d_flat', 'holes_n'}, {'d_arm', 'fx', 'd_weave'}
    for m in MAN['materials'].values():
        if m.get('nor'): nor.add(m['nor'])
        for k in ('arm', 'rgh', 'mask'):
            if m.get(k): lin.add(m[k])
    n = 0
    for f in new:
        name = f.rsplit('.', 1)[0]; t = EAL.load_asset('/Game/BS/Tex/' + name)
        if not t:
            REP['errors'].append('no texture ' + name); continue
        n += 1
        if name.startswith('sky_'): EAL.save_loaded_asset(t, False); continue
        if name in nor:
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property('srgb', False); t.set_editor_property('flip_green_channel', True)
        elif name == 'fx':
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7); t.set_editor_property('srgb', False)
        elif name in lin:
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS); t.set_editor_property('srgb', False)
        else:
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT); t.set_editor_property('srgb', True)
        EAL.save_loaded_asset(t, False)
    note('textures %d' % n)

@stage('masks')
def masks():
    """the wear and shadow pictures of the weapons"""
    d = IMP + 'Textures/'; L = [f for f in sorted(os.listdir(d)) if f.endswith('_mask.png') and (not ONE or f[:-9] in ONE)]; simple_import([d + f for f in L], '/Game/BS/Tex')
    for f in L: t = EAL.load_asset('/Game/BS/Tex/' + f[:-4]); t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS); t.set_editor_property('srgb', False); EAL.save_loaded_asset(t, False)
    note('masks %d' % len(L))

@stage('sounds')
def sounds():
    d = IMP + 'Sounds/'; ask = [o[4:] for o in only if o.startswith('snd:')]; fs = [f for f in sorted(os.listdir(d)) if not ask or any(f.startswith(q) for q in ask)]
    for i in range(0, len(fs), 60): simple_import([d + f for f in fs[i:i + 60]], '/Game/BS/Sounds')
    for f in os.listdir(d):
        s = EAL.load_asset('/Game/BS/Sounds/' + f[:-4])
        if s and f.startswith('amb_') and 'thunder' not in f: s.set_editor_property('looping', True)
    EAL.save_directory('/Game/BS/Sounds')

def lin(h): return [((v / 255 + .055) / 1.055) ** 2.4 if v > 10 else v / 255 / 12.92 for v in ((h >> 16) & 255, (h >> 8) & 255, h & 255)]
# the browser game's materials: colour, then the colour of its worn edges and how worn they are
GUNMAT = {k: (lin(c), lin(e), w) for k, (c, e, w) in dict(steel=(0x5f6368, 0x8d9095, .75), blued=(0x2b2e33, 0x7d8188, .7), brass=(0xc79a4a, 0xf0d79a, .5), copper=(0xb06a42, 0xe0a070, .5), worn=(0x63666a, 0xa2a5a8, .7), poly=(0x2b2c2d, 0x5a5955, .35), rubber=(0x18181a, 0x3c3c3e, .3), anod=(0x37383a, 0x85857f, .55), green=(0x4a5838, 0x7d8a62, .4), glass=(0x3a7cc8, 0, 0), hole=(0x050505, 0, 0), stainless=(0xbab9b5, 0xe2e1dc, .45), dsteel=(0x3d4045, 0x90949a, .7), kevlar=(0x2f3130, 0x5b5e5c, .4), bright=(0xa5a39c, 0xd8d6cf, .4), satin=(0xb9bdc0, 0xf0f2f3, .35), edge=(0xe9ebec, 0xffffff, 0), g10=(0x2a2b2d, 0x6a6b6c, .4), leather=(0x6d3f22, 0xa87a4c, .5), leatherb=(0x4d2b17, 0x8f6238, .5), horn=(0xb08a68, 0xb98a58, .25), scopeb=(0x232425, 0x6c6c6a, .4)).items()}
def gunmat(d):
    """which of them this is, by its colour; plain white ones are the wood and the bakelite, which bring their own picture"""
    c = d['color']
    if min(c) > .98: return ('akwood', lin(0xc98a4c), .45) if d.get('clear') or d['rough'] < .5 else ('bake', lin(0x8a5238), .4) if d['rough'] < .58 else ('akwood', lin(0xc98a4c), .45)
    k = min(GUNMAT, key=lambda q: sum(abs(x - y) for x, y in zip(GUNMAT[q][0], c))); return (k,) + GUNMAT[k][1:]
NOISE = 'struct Q { float h(float2 p) { return frac(sin(dot(p, float2(41.3, 289.1))) * 43758.5); } float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); } }; Q q; '
# what a gun's surface is like up close, in millimetres (p) and with the width of a pixel (w): every layer fades out before it gets finer than the picture, so nothing breaks up into blocks
DETAIL = 'struct DT { float h(float2 p) { float3 q = frac(p.xyx * .1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); } float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); } float at(float2 p, float2 c, float w) { return (n(p / c + 7.3) - .5) * saturate(1.6 - w / min(c.x, c.y) * 1.3); } float hair(float2 p, float w) { float s = 0; [loop] for (int k = 0; k < 3; k++) { float sn, cs; sincos(k * 1.13 + .22, sn, cs); float2 r = float2(p.x * cs + p.y * sn, p.y * cs - p.x * sn) / float2(24, 3.1), c = floor(r), f = r - c; float a = h(c + k * 17.7); float y = .5 + (h(c + 3.1) - .5) * .5 + (f.x - .5) * (h(c + 9.2) - .5) * .5, d = abs(f.y - y) * 3.1, o = .05 + w * .55; s += step(.7, a) * smoothstep(o + w * .5 + .02, o * .4, d) * min(1, .16 / max(w, .02)) * smoothstep(0, .25, f.x) * smoothstep(1, .7, f.x) * h(c + 5.7); } return saturate(s); } float brush(float2 p, float w) { return at(p, float2(44, 1.3), w) * .07 + at(p, float2(24, .55), w) * .33 + at(p + 31, float2(12, .24), w) * .6; } float hand(float2 p) { return n(p / 41) * .5 + n(p / 15 + 5) * .32 + n(p / 5.5 + 9) * .18 - .5; } }; DT q2; float2 mm = U0 * 250; float w = max(length(ddx(mm)), length(ddy(mm))) * .75; '
def gun_master(name, coat):
    path = '/Game/BS/Materials/' + name
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset(name, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType; F1, F2, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT2, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_CLEAR_COAT if coat else unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    def E(c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a_, v in k.items(): e.set_editor_property(a_, v)
        return e
    def T(pn, default, st, x, y, uv=None):
        e = E(unreal.MaterialExpressionTextureSampleParameter2D, x, y, parameter_name=pn, texture=EAL.load_asset('/Game/BS/Tex/' + default), sampler_type=st)
        if uv: MEL.connect_material_expressions(uv, '', e, 'UVs')
        return e
    def S(n, v, y): return E(unreal.MaterialExpressionScalarParameter, -1500, y, parameter_name=n, default_value=v)
    def V(n, v, y): return E(unreal.MaterialExpressionVectorParameter, -1500, y, parameter_name=n, default_value=unreal.LinearColor(*v, 1))
    def custom(code, ins, x, y, out):
        c = E(unreal.MaterialExpressionCustom, x, y, code=code, output_type=out); L = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in ins: MEL.connect_material_expressions(e[0], e[1], c, nm)
        return c
    uv0 = E(unreal.MaterialExpressionTextureCoordinate, -1800, 0, coordinate_index=0); uv1 = E(unreal.MaterialExpressionTextureCoordinate, -1800, 700, coordinate_index=1)
    Map = T('Map', 'd_white', ST.SAMPLERTYPE_COLOR, -1500, -400); Nor = T('Nor', 'd_flat', ST.SAMPLERTYPE_NORMAL, -1500, -100); Arm = T('Arm', 'd_arm', ST.SAMPLERTYPE_MASKS, -1500, 200); Mask = T('Mask', 'ak_mask', ST.SAMPLERTYPE_MASKS, -1500, 500, uv1)
    BR, GR, SC, PB = S('Brush', 0.0, 1120), S('Grain', .3, 1180), S('Scratch', .5, 1240), S('Pebble', 0.0, 1300)
    # how worn and how dirty this spot is; x: bare edge, y: grime, z: uneven handling
    wear = custom(NOISE + DETAIL + 'float z = q2.n(mm / 6.5) * .5 + q2.n(mm / 1.9) * .3 + q2.n(mm / .7) * .2 - .5; float e = smoothstep(.50, .80, M.g + z * .40 * smoothstep(.1, .4, M.g)) * K; float d = smoothstep(.9, .25, M.b + z * .2) * D; return float3(e, d, q2.hair(mm, w));', [('U', (uv1, '')), ('U0', (uv0, '')), ('M', (Mask, 'RGB')), ('K', (S('Edge', .7, 700), '')), ('D', (S('Dirt', .6, 760), ''))], -1000, 500, F3)
    col = custom(DETAIL + 'float3 c = lerp(T, float3(0.5858, 0.5858, 0.5858), V) * C; c *= 1 + V * (q2.hand(mm) * .10 + q2.brush(mm, w) * Br * .30 + q2.at(mm, float2(.42, .42), w) * Gr * .22); c *= lerp(float3(1, 1, 1), float3(.42, .39, .35), W.y); return lerp(c, G, saturate(W.x + W.z * Sc * .22));', [('U0', (uv0, '')), ('Br', (BR, '')), ('Gr', (GR, '')), ('Sc', (SC, '')), ('T', (Map, 'RGB')), ('C', (V('Color', (1, 1, 1), -700), '')), ('W', (wear, '')), ('G', (V('EdgeColor', (.27, .28, .3), -560), '')), ('V', (S('Even', 0.0, 840), ''))], -600, -300, F3)
    MEL.connect_material_property(col, '', P.MP_BASE_COLOR)
    MEL.connect_material_property(custom(DETAIL + 'float g = lerp(A.g * R, R, V); g += q2.hand(mm) * .11 + V * (q2.brush(mm, w) * Br * .34 + q2.at(mm, float2(.42, .42), w) * Gr * .3); return clamp(lerp(g, .92, W.y * .6) - W.x * .12 - W.z * Sc * .16, .06, 1);', [('Br', (BR, '')), ('Gr', (GR, '')), ('Sc', (SC, '')), ('A', (Arm, 'RGB')), ('R', (S('Rough', 1.0, 320), '')), ('W', (wear, '')), ('V', (S('Even', 0.0, 840), '')), ('U0', (uv0, ''))], -600, 100, F1), '', P.MP_ROUGHNESS)
    MEL.connect_material_property(custom('return lerp(lerp(M, M * A.b, B), max(M, E), W.x);', [('M', (S('Metal', 1.0, 380), '')), ('A', (Arm, 'RGB')), ('B', (S('MetalMap', 0.0, 440), '')), ('E', (S('EdgeMetal', .9, 480), '')), ('W', (wear, ''))], -600, 250, F1), '', P.MP_METALLIC)
    MEL.connect_material_property(custom(DETAIL + 'float2 g = 0; float f = Pb * saturate(1.7 - w / .8 * 1.3); if (f > .001) { float o = .16, a = q2.n(mm / .8), b = q2.n(mm / 1.7 + 4); g = float2(q2.n((mm + float2(o, 0)) / .8) - a + (q2.n((mm + float2(o, 0)) / 1.7 + 4) - b) * .7, q2.n((mm + float2(0, o)) / .8) - a + (q2.n((mm + float2(0, o)) / 1.7 + 4) - b) * .7) * f * 1.5; } return normalize(float3(N.xy * K - g, max(N.z, .02)));', [('U0', (uv0, '')), ('Pb', (PB, '')), ('N', (Nor, 'RGB')), ('K', (S('Ns', 1.0, 0), ''))], -600, -100, F3), '', P.MP_NORMAL)
    MEL.connect_material_property(custom('return clamp(pow(M.r, 1.3) * 1.05, 0, 1);', [('M', (Mask, 'RGB'))], -600, 400, F1), '', P.MP_AMBIENT_OCCLUSION)
    inv = E(unreal.MaterialExpressionEyeAdaptationInverse, -1000, 900); MEL.connect_material_property(custom('float s = smoothstep(-.2, .9, R.z) * .3 + exp(-pow((R.z - .78) / .15, 2)); return C * (F + Gl * s * M.r * (1 - W.y)) * I;', [('C', (col, '')), ('I', (inv, '')), ('F', (S('Fill', 0.0, 900), '')), ('Gl', (S('Gleam', 0.0, 960), '')), ('R', (E(unreal.MaterialExpressionReflectionVectorWS, -1000, 980), '')), ('M', (Mask, 'RGB')), ('W', (wear, ''))], -400, 800, F3), '', P.MP_EMISSIVE_COLOR)
    if coat: MEL.connect_material_property(custom('return C * (1 - W.x) * (1 - W.y * .7);', [('C', (S('Coat', .35, 1000), '')), ('W', (wear, ''))], -600, 600, F1), '', P.MP_CUSTOM_DATA0); MEL.connect_material_property(S('CoatRough', .3, 1060), '', P.MP_CUSTOM_DATA1)
    for u in ('used_with_instanced_static_meshes', 'used_with_nanite'):
        try: m.set_editor_property(u, True)
        except Exception: note('usage ' + u)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); return m

WORN = """struct WN { float h(float2 p) { float3 q = frac(p.xyx * .1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); } float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); } }; WN g;
Ro = R; Me = M; if (K <= .001) return B;
float3 a = abs(N); float up = smoothstep(.55, .8, a.z); float2 q = a.z > .7 ? P.xy : a.x > a.y ? P.yz : P.xz; float w = max(length(ddx(P)), length(ddy(P)));
float big = g.n(q / 71 + 3.1) * .6 + g.n(q / 23 + 8.7) * .4, mid = g.n(q / 7.3) * .6 + g.n(q / 2.9 + 5) * .4, fine = lerp(g.n(q / .8 + 2), .5, saturate(w / .5)); mid = lerp(mid, .5, saturate(w / 5));
float3 c = B * (1 + (big - .5) * .55 * K) * (1 + (mid - .5) * .22 * K) * (1 + (fine - .5) * .16 * K);
float st = g.n(float2(q.x / 2.6, q.y / 95 + 4)) * .65 + g.n(float2(q.x / .9, q.y / 60)) * .35; st = lerp(st, .5, saturate(w / 2.2)); st = smoothstep(.56, .82, st) * (1 - up) * K; c *= 1 - st * .42;
float lum = dot(c, float3(.3, .6, .1)), gr = smoothstep(46, 0, P.z + (big - .5) * 60 + (mid - .5) * 24) * (1 - up * .5) * K; c = lerp(c, float3(.115, .092, .066) * (.7 + .6 * mid), gr * .55);
float ch = big * .34 + mid * .46 + fine * .20 + st * .06 + gr * .05, k = smoothstep(.655, .675 + w * .02, ch) * K, rim = smoothstep(.625, .655, ch) * (1 - k) * K;
c = lerp(c * (1 + rim * .25), Un * (.55 + .9 * fine), k * .92); if (Mt > .5) c = lerp(c, Un * .8, st * .22);
Ro = clamp(lerp(R + (mid - .5) * .22 * K + st * .1 + gr * .25, .88, k), .08, 1); Me = M * (1 - k) * (1 - gr * .7) * (1 - st * .3); return c;"""
def master(name, blend, gun=False, sway=False, skin=False, decal=False):
    path = '/Game/BS/Materials/' + name
    if EAL.does_asset_exist(path):
        m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else:
        m = TOOLS.create_asset(name, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode', blend)
    if blend == unreal.BlendMode.BLEND_MASKED: m.set_editor_property('two_sided', True); m.set_editor_property('opacity_mask_clip_value', 0.4)
    if decal: m.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    P = unreal.MaterialProperty
    def ex(c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    ST = unreal.MaterialSamplerType
    def tex(pn, default, st, x, y, uv=None):
        e = ex(unreal.MaterialExpressionTextureSampleParameter2D, x, y, parameter_name=pn, texture=EAL.load_asset('/Game/BS/Tex/' + default), sampler_type=st)
        if uv: MEL.connect_material_expressions(uv, '', e, 'UVs')
        return e
    def scalar(pn, v, x, y): return ex(unreal.MaterialExpressionScalarParameter, x, y, parameter_name=pn, default_value=v)
    def vec(pn, v, x, y): return ex(unreal.MaterialExpressionVectorParameter, x, y, parameter_name=pn, default_value=unreal.LinearColor(*v, 1))
    def op(c, a, ao, b, bo, x, y):
        e = ex(c, x, y); MEL.connect_material_expressions(a, ao, e, 'A'); MEL.connect_material_expressions(b, bo, e, 'B'); return e
    MUL, ADD = unreal.MaterialExpressionMultiply, unreal.MaterialExpressionAdd
    def lerp(a, ao, b, bo, t, to, x, y):
        e = ex(unreal.MaterialExpressionLinearInterpolate, x, y); MEL.connect_material_expressions(a, ao, e, 'A'); MEL.connect_material_expressions(b, bo, e, 'B'); MEL.connect_material_expressions(t, to, e, 'Alpha'); return e
    if decal:
        t = tex('Map', 'hole', ST.SAMPLERTYPE_COLOR, -600, 0); MEL.connect_material_property(t, 'RGB', P.MP_BASE_COLOR); MEL.connect_material_property(t, 'A', P.MP_OPACITY); MEL.connect_material_property(scalar('Rough', 0.95, -600, 300), '', P.MP_ROUGHNESS)
        MEL.recompile_material(m); EAL.save_loaded_asset(m, False); return m
    Map = tex('Map', 'd_white', ST.SAMPLERTYPE_COLOR, -1200, -300); Nor = tex('Nor', 'd_flat', ST.SAMPLERTYPE_NORMAL, -1200, 0); Arm = tex('Arm', 'd_arm', ST.SAMPLERTYPE_MASKS, -1200, 300)
    base = op(MUL, Map, 'RGB', vec('Color', (1, 1, 1), -1200, -550), '', -850, -350)
    rough = op(MUL, Arm, 'G', scalar('Rough', 1.0, -1200, 560), '', -850, 250); metal = op(MUL, Arm, 'B', scalar('Metal', 1.0, -1200, 660), '', -850, 400)
    if gun:
        uv1 = ex(unreal.MaterialExpressionTextureCoordinate, -1500, 800, coordinate_index=1); mask = tex('Mask', 'ak_mask', ST.SAMPLERTYPE_MASKS, -1200, 800, uv1)
        # red: shade baked into corners, green: worn edges, blue: grime
        def ss(lo, hi, ch, x, y):
            s = ex(unreal.MaterialExpressionSmoothStep, x, y, const_min=lo, const_max=hi); MEL.connect_material_expressions(mask, ch, s, 'Value'); return s
        dirt = op(MUL, ss(0.9, 0.25, 'B', -950, 900), '', scalar('Dirt', 0.6, -1200, 1050), '', -800, 900); edge = op(MUL, ss(0.4, 0.66, 'G', -950, 1100), '', scalar('Edge', 0.6, -1200, 1150), '', -800, 1100)
        dark = op(MUL, base, '', ex(unreal.MaterialExpressionConstant3Vector, -850, -150, constant=unreal.LinearColor(0.42, 0.39, 0.35, 1)), '', -650, -200)
        base = lerp(base, '', dark, '', dirt, '', -500, -300); base = lerp(base, '', vec('EdgeColor', (0.36, 0.36, 0.37), -850, -600), '', edge, '', -350, -300)
        MEL.connect_material_property(mask, 'R', P.MP_AMBIENT_OCCLUSION)
    elif not skin:
        vc = ex(unreal.MaterialExpressionVertexColor, -1200, -800); one = ex(unreal.MaterialExpressionConstant3Vector, -1200, -950, constant=unreal.LinearColor(1, 1, 1, 1))
        paint = lerp(one, '', vc, '', scalar('VC', 0.0, -1200, -700), '', -850, -800); base = op(MUL, base, '', paint, '', -600, -350)
        pi = ex(unreal.MaterialExpressionPerInstanceCustomData3Vector, -850, -950, const_default_value=unreal.LinearColor(1, 1, 1, 1)); base = op(MUL, base, '', pi, '', -480, -420)
        if blend != unreal.BlendMode.BLEND_TRANSLUCENT:
            # rain: open ground and tops go darker and shinier, with puddles in the low spots
            wet = ex(unreal.MaterialExpressionCollectionParameter, -1200, 1000, collection=EAL.load_asset('/Game/BS/Materials/MPC_World'), parameter_name='Wet'); wp = ex(unreal.MaterialExpressionWorldPosition, -1200, 1100); wn = ex(unreal.MaterialExpressionVertexNormalWS, -1200, 1200)
            c = ex(unreal.MaterialExpressionCustom, -850, 1050, code='if (K <= 0) return 0; float2 q = P.xy * .0042; float2 i = floor(q), f = frac(q); f = f*f*(3-2*f); float4 h = frac(sin(float4(dot(i,float2(127.1,311.7)),dot(i+float2(1,0),float2(127.1,311.7)),dot(i+float2(0,1),float2(127.1,311.7)),dot(i+1,float2(127.1,311.7))))*43758.5); float n = lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y); q = P.xy*.013; i = floor(q); f = frac(q); f = f*f*(3-2*f); h = frac(sin(float4(dot(i,float2(12.9,78.2)),dot(i+float2(1,0),float2(12.9,78.2)),dot(i+float2(0,1),float2(12.9,78.2)),dot(i+1,float2(12.9,78.2))))*43758.5); n = n*.7 + .3*lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y); float up = saturate(N.z*4-3); return float2(up * K, up * K * smoothstep(.52,.62,n) * step(P.z, 12)).x * .55 + .45 * up * K * smoothstep(.5,.62,n) * step(P.z, 12);', output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1)
            ins = []
            for nm in ('K', 'P', 'N'):
                q = unreal.CustomInput(); q.set_editor_property('input_name', nm); ins.append(q)
            c.set_editor_property('inputs', ins)
            for nm, e in (('K', wet), ('P', wp), ('N', wn)): MEL.connect_material_expressions(e, '', c, nm)
            base = op(MUL, base, '', lerp(ex(unreal.MaterialExpressionConstant, -700, 950, r=1.0), '', ex(unreal.MaterialExpressionConstant, -700, 1000, r=0.42), '', c, '', -600, 1000), '', -400, -420)
            rough = lerp(rough, '', ex(unreal.MaterialExpressionConstant, -700, 300, r=0.03), '', c, '', -500, 250)
    if not gun and not skin and blend == unreal.BlendMode.BLEND_OPAQUE:
        # paint and steel that have stood outside: uneven colour, streaks from the rain, dirt off the ground, chips down to what is under the paint. By place in the world, so no two are alike. Worn 0 costs nothing
        c = ex(unreal.MaterialExpressionCustom, -350, 1500, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, code=WORN); c.set_editor_property('inputs', [])
        L = []
        for nm in ('B', 'R', 'M', 'K', 'Mt', 'Un', 'P', 'N'): q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        X = []
        for nm in ('Ro', 'Me'): xo = unreal.CustomOutput(); xo.set_editor_property('output_name', nm); xo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT1); X.append(xo)
        c.set_editor_property('inputs', L); c.set_editor_property('additional_outputs', X)
        for nm, e, o_ in (('B', base, ''), ('R', rough, ''), ('M', metal, ''), ('K', scalar('Worn', 0.0, -850, 1500), ''), ('Mt', scalar('WornM', 1.0, -850, 1580), ''), ('Un', vec('WornC', (.16, .062, .025), -850, 1660), 'RGB'), ('P', ex(unreal.MaterialExpressionWorldPosition, -850, 1800), ''), ('N', ex(unreal.MaterialExpressionVertexNormalWS, -850, 1900), '')): MEL.connect_material_expressions(e, o_, c, nm)
        MEL.connect_material_property(c, 'return', P.MP_BASE_COLOR); base, rough, metal = c, (c, 'Ro'), (c, 'Me')
    nout = (Nor, 'RGB')
    if skin:
        # cloth: a ripstop weave that shows from near, and a soft light edge where the eye grazes the fibres. Hard and bare parts are left alone by their roughness
        tc = ex(unreal.MaterialExpressionTextureCoordinate, -1700, 1300); wuv = op(MUL, tc, '', scalar('WTile', 80.0, -1700, 1400), '', -1500, 1300); wv = tex('Weave', 'd_weave' if EAL.does_asset_exist('/Game/BS/Tex/d_weave') else 'd_arm', ST.SAMPLERTYPE_MASKS, -1200, 1300, wuv)
        c = ex(unreal.MaterialExpressionCustom, -850, 1300, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT3, code='float cl = smoothstep(.62, .8, Ro) * (1 - Me) * K; float2 w = (Wv.rg * 2 - 1) * float2(1, -1); float3 n = normalize(float3(N.xy + w * .75 * cl, N.z)); float g = 1 - saturate(dot(Vn, Vc)); Col = B * lerp(1, .62 + .5 * Wv.b, cl) * (1 + 1.1 * g * g * g * cl); return n;')
        L = []
        for nm in ('N', 'Wv', 'K', 'Ro', 'Me', 'B', 'Vn', 'Vc'): q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        xo = unreal.CustomOutput(); xo.set_editor_property('output_name', 'Col'); xo.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        c.set_editor_property('inputs', L); c.set_editor_property('additional_outputs', [xo])
        for nm, e, o_ in (('N', Nor, 'RGB'), ('Wv', wv, 'RGB'), ('K', scalar('WK', 0.0, -1200, 1550), ''), ('Ro', rough, ''), ('Me', metal, ''), ('B', base, ''), ('Vn', ex(unreal.MaterialExpressionVertexNormalWS, -1200, 1650), ''), ('Vc', ex(unreal.MaterialExpressionCameraVectorWS, -1200, 1750), '')): MEL.connect_material_expressions(e, o_, c, nm)
        MEL.connect_material_property(c, 'Col', P.MP_BASE_COLOR); nout = (c, 'return')
    elif not isinstance(rough, tuple): MEL.connect_material_property(base, '', P.MP_BASE_COLOR)
    [MEL.connect_material_property(*(e_ if isinstance(e_, tuple) else (e_, '')), p_) for e_, p_ in ((rough, P.MP_ROUGHNESS), (metal, P.MP_METALLIC))]; MEL.connect_material_property(nout[0], nout[1], P.MP_NORMAL)
    if gun or skin:
        # what is held right in front of the eyes never goes quite black: a little light of its own, measured against the picture's exposure
        inv = ex(unreal.MaterialExpressionEyeAdaptationInverse, -500, 500); fill = op(MUL, inv, '', scalar('Fill', 0.0, -500, 600), '', -300, 500); MEL.connect_material_property(op(MUL, base, '', fill, '', -150, 450), '', P.MP_EMISSIVE_COLOR)
    if not gun and not skin:
        MEL.connect_material_property(op(MUL, op(MUL, vec('Glow', (0, 0, 0), -850, 500), '', scalar('GlowK', 0.0, -850, 650), '', -600, 500), '', op(MUL, paint, '', ex(unreal.MaterialExpressionCollectionParameter, -850, 760, collection=EAL.load_asset('/Game/BS/Materials/MPC_World'), parameter_name='GlowK'), '', -600, 700), '', -450, 500), '', P.MP_EMISSIVE_COLOR)
    if blend == unreal.BlendMode.BLEND_MASKED: MEL.connect_material_property(Map, 'A', P.MP_OPACITY_MASK)
    if sway:
        m.set_editor_property('two_sided', True)
        # wind: cloth moves as a whole (Sway above 0), plants bend more the higher up (below 0). A material of its own, because moving surfaces cost more to draw
        c = ex(unreal.MaterialExpressionCustom, -500, 1300, code='float a = T * 1.25 + dot(P.xy, float2(.006, .0045)), b = T * 2.9 + dot(P.xy, float2(.021, .017)); float M = K > 0 ? 1 : saturate(L.z / 45); return float3(sin(a) + .4 * sin(b), cos(a * .8) + .4 * cos(b * 1.1), (K > 0 ? .5 : 0) * sin(a * 1.4 + 1)) * abs(K) * M;'); c.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        L = []
        for nm in ('T', 'P', 'L', 'K'): q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in (('T', ex(unreal.MaterialExpressionTime, -800, 1300)), ('P', ex(unreal.MaterialExpressionWorldPosition, -800, 1400, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)), ('L', ex(unreal.MaterialExpressionLocalPosition, -800, 1500)), ('K', scalar('Sway', 2.0, -800, 1600))): MEL.connect_material_expressions(e, '', c, nm)
        MEL.connect_material_property(c, '', P.MP_WORLD_POSITION_OFFSET)
    if blend == unreal.BlendMode.BLEND_TRANSLUCENT:
        m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); MEL.connect_material_property(op(MUL, Map, 'A', scalar('Opacity', 1.0, -850, 800), '', -600, 800), '', P.MP_OPACITY)
    if skin: MEL.set_base_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, True) if hasattr(MEL, 'set_base_material_usage') else m.set_editor_property('used_with_skeletal_mesh', True)
    if not skin and not decal:
        for u in ('used_with_instanced_static_meshes', 'used_with_nanite'):
            try: m.set_editor_property(u, True)
            except Exception: note('usage ' + u)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); return m

# what a soldier is made of up close, in millimetres (p) with the width of a pixel (w): threads that go over and under each other, coarse nylon, pebbled leather, ribbed knitting
CLOTH = 'struct CL { float h(float2 p) { float3 q = frac(p.xyx * .1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); } float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); } float f(float c, float w) { return saturate(1.7 - w / c * 3.2); } float twill(float2 p) { float2 q = p + (n(p * .35) - .5) * .5; float a = abs(frac((q.x + q.y) / 1.15) - .5) * 2, b = abs(frac((q.x - q.y) / .62) - .5) * 2; float2 g = abs(frac(q / 7.5) - .5) * 7.5; float r = smoothstep(.62, .2, 3.75 - max(g.x, g.y)); return a * .62 + b * .22 + r * .55; } float cord(float2 p) { float2 q = p / 1.45, i = floor(q), u = frac(q) - .5; float o = fmod(abs(i.x + i.y), 2); float a = cos(u.x * 3.1416) * (.55 + .45 * cos(u.y * 3.1416)), b = cos(u.y * 3.1416) * (.55 + .45 * cos(u.x * 3.1416)); return lerp(a, b, o) * (.8 + .4 * h(i)); } float leaf(float2 p) { float2 q = p / 1.5, i = floor(q), u = frac(q); float d = 8, e = 8; for (int y = -1; y < 2; y++) for (int x = -1; x < 2; x++) { float2 c = float2(x, y), o = float2(h(i + c), h(i + c + 17.3)); float r = length(c + o - u); if (r < d) { e = d; d = r; } else e = min(e, r); } return saturate((e - d) * 2.6); } float knit(float2 p) { float2 q = p / float2(3.4, 2.6); float u = abs(frac(q.x) - .5) * 2; return (1 - u * u) * .7 + .5 * abs(frac(q.y + u * .5) - .5); } float all(float2 p, float4 k, float w) { return k.x * twill(p) * f(1.15, w) * .5 + k.y * cord(p) * f(1.45, w) * .8 + k.z * leaf(p) * f(1.5, w) * .5 + k.w * knit(p) * f(3.4, w) * 1.3; } }; CL q3; float kn = min(Kd.r, Kd.b); float4 kk = float4(Kd.r - kn, Kd.g, Kd.b - kn, kn); float2 mm = U * lerp(Ms.y, Ms.x, step(.5, Ka)); float w = max(length(ddx(mm)), length(ddy(mm))); '
def soldier_master(name, face):
    """clothes and kit (face False), or a head: light that goes a little way into the skin, pores up close"""
    path = '/Game/BS/Materials/' + name
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset(name, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    P = unreal.MaterialProperty; ST = unreal.MaterialSamplerType; F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    if face: m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_SUBSURFACE_PROFILE)
    def E(c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a_, v in k.items(): e.set_editor_property(a_, v)
        return e
    def T(pn, default, st, y): return E(unreal.MaterialExpressionTextureSampleParameter2D, -1500, y, parameter_name=pn, texture=EAL.load_asset('/Game/BS/Tex/' + default), sampler_type=st)
    def S(n, v, y): return E(unreal.MaterialExpressionScalarParameter, -1500, y, parameter_name=n, default_value=v)
    def custom(code, ins, x, y, out):
        c = E(unreal.MaterialExpressionCustom, x, y, code=code, output_type=out); L = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in ins: MEL.connect_material_expressions(e[0], e[1], c, nm)
        return c
    uv = E(unreal.MaterialExpressionTextureCoordinate, -1800, 0, coordinate_index=0); Map = T('Map', 'd_white', ST.SAMPLERTYPE_COLOR, -400); Nor = T('Nor', 'd_flat', ST.SAMPLERTYPE_NORMAL, -100); Arm = T('Arm', 'd_arm', ST.SAMPLERTYPE_MASKS, 200)
    C = E(unreal.MaterialExpressionVectorParameter, -1500, -650, parameter_name='Color', default_value=unreal.LinearColor(1, 1, 1, 1)); R, Me = S('Rough', 1.0, 700), S('Metal', 1.0, 760); vn, vc = E(unreal.MaterialExpressionVertexNormalWS, -1500, 900), E(unreal.MaterialExpressionCameraVectorWS, -1500, 1000)
    if face:
        PORE = 'struct SK { float h(float2 p) { float3 q = frac(p.xyx * .1031); q += dot(q, q.yzx + 33.33); return frac((q.x + q.y) * q.z); } float n(float2 p) { float2 i = floor(p), f = frac(p); f = f * f * (3 - 2 * f); return lerp(lerp(h(i), h(i + float2(1, 0)), f.x), lerp(h(i + float2(0, 1)), h(i + 1), f.x), f.y); } float p(float2 x) { return smoothstep(.45, .85, n(x / .55)) + .5 * n(x / .3 + 9) + .5 * smoothstep(.5, .8, n(x / float2(1.3, .8) + 3)); } }; SK q3; float2 mm = U * float2(205, 384); float w = max(length(ddx(mm)), length(ddy(mm))); float a = saturate(1.7 - w / .5 * 1.6); '
        col = custom(PORE + 'return T * C * (1 - .10 * a * (q3.p(mm) - .6));', [('U', (uv, '')), ('T', (Map, 'RGB')), ('C', (C, ''))], -700, -400, F3); MEL.connect_material_property(col, '', P.MP_BASE_COLOR)
        MEL.connect_material_property(custom(PORE + 'float2 g = 0; if (a > .01) { float o = .12, c = q3.p(mm); g = float2(q3.p(mm + float2(o, 0)) - c, q3.p(mm + float2(0, o)) - c) * a * .34; } return normalize(float3(N.xy + g * float2(1, 1), N.z));', [('U', (uv, '')), ('N', (Nor, 'RGB'))], -700, 0, F3), '', P.MP_NORMAL)
        MEL.connect_material_property(custom(PORE + 'return clamp(A.g * R * .92 + a * .14 * (q3.p(mm) - .6), .2, 1);', [('U', (uv, '')), ('A', (Arm, 'RGB')), ('R', (R, ''))], -700, 250, F1), '', P.MP_ROUGHNESS)
        MEL.connect_material_property(E(unreal.MaterialExpressionConstant, -700, 400, r=0.0), '', P.MP_METALLIC); MEL.connect_material_property(E(unreal.MaterialExpressionConstant, -700, 450, r=.42), '', P.MP_SPECULAR); MEL.connect_material_property(S('Sss', .85, 820), '', P.MP_OPACITY)
    else:
        Kd = T('Mask', 'd_arm', ST.SAMPLERTYPE_MASKS, 450); Ms = E(unreal.MaterialExpressionVectorParameter, -1500, 1100, parameter_name='MmPer', default_value=unreal.LinearColor(3000, 4500, 0, 0)); K = [('U', (uv, '')), ('Kd', (Kd, 'RGB')), ('Ka', (Kd, 'A')), ('Ms', (Ms, ''))]
        # the low spots between threads are darker; cloth and wool catch light along their edge
        col = custom(CLOTH + 'float v = q3.all(mm, kk, w); float s = kk.x * .5 * q3.f(1.15, w) + kk.y * .5 * q3.f(1.45, w) + kk.z * .3 * q3.f(1.5, w) + kk.w * .7 * q3.f(3.4, w); float g = 1 - saturate(dot(Vn, Vc)); return T * C * (1 + (v - s) * .55) * (1 + (kk.x * .9 + kk.w * 1.3 + kk.y * .3) * g * g * g);', K + [('T', (Map, 'RGB')), ('C', (C, '')), ('Vn', (vn, '')), ('Vc', (vc, ''))], -700, -400, F3); MEL.connect_material_property(col, '', P.MP_BASE_COLOR)
        MEL.connect_material_property(custom(CLOTH + 'float2 g = 0; if (w < 2) { float o = .1, c = q3.all(mm, kk, w); g = float2(q3.all(mm + float2(o, 0), kk, w) - c, q3.all(mm + float2(0, o), kk, w) - c) * 1.9; } return normalize(float3(N.xy - g, N.z));', K + [('N', (Nor, 'RGB'))], -700, 0, F3), '', P.MP_NORMAL)
        MEL.connect_material_property(custom('return clamp(A.g * R, .06, 1);', [('A', (Arm, 'RGB')), ('R', (R, ''))], -700, 250, F1), '', P.MP_ROUGHNESS); MEL.connect_material_property(custom('return A.b * M;', [('A', (Arm, 'RGB')), ('M', (Me, ''))], -700, 330, F1), '', P.MP_METALLIC); MEL.connect_material_property(custom('return A.r;', [('A', (Arm, 'RGB'))], -700, 400, F1), '', P.MP_AMBIENT_OCCLUSION)
        MEL.connect_material_property(custom('return lerp(.5, .28, saturate(K.r + K.g));', [('K', (Kd, 'RGB'))], -700, 470, F1), '', P.MP_SPECULAR)
    inv = E(unreal.MaterialExpressionEyeAdaptationInverse, -1000, 1200); # from a few metres on he keeps a little light of his own and a thin edge in his side's colour, measured against the picture's exposure: lost in the sun, just enough in the shade
    see = E(unreal.MaterialExpressionVectorParameter, -1500, 1300, parameter_name='See', default_value=unreal.LinearColor(.8, .85, 1, 1)); wp, cp = E(unreal.MaterialExpressionWorldPosition, -1500, 1400), E(unreal.MaterialExpressionCameraPositionWS, -1500, 1500)
    MEL.connect_material_property(custom('float far = smoothstep(350, 1100, distance(W, Cp)), g = 1 - saturate(dot(Vn, Vc)); return (C * (F + SeeK * far) + See * SeeE * far * g * g) * I;', [('C', (col, '')), ('I', (inv, '')), ('F', (S('Fill', 0.0, 1200), '')), ('W', (wp, '')), ('Cp', (cp, '')), ('Vn', (vn, '')), ('Vc', (vc, '')), ('See', (see, 'RGB')), ('SeeK', (S('SeeK', .14, 1600), '')), ('SeeE', (S('SeeE', .065, 1660), ''))], -400, 800, F3), '', P.MP_EMISSIVE_COLOR)
    MEL.set_base_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, True) if hasattr(MEL, 'set_base_material_usage') else m.set_editor_property('used_with_skeletal_mesh', True)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); return m

def world_materials():
    """the sky, rain and snow, and one place for numbers every material reads"""
    p = '/Game/BS/Materials/MPC_World'
    if not EAL.does_asset_exist(p):
        c = TOOLS.create_asset('MPC_World', '/Game/BS/Materials', unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew()); L = []
        for n, v in (('Wet', 0.0), ('GlowK', 1.0)):
            q = unreal.CollectionScalarParameter(); q.set_editor_property('parameter_name', n); q.set_editor_property('default_value', v); L.append(q)
        c.set_editor_property('scalar_parameters', L); EAL.save_loaded_asset(c, False)
    P = unreal.MaterialProperty
    def fresh(n):
        path = '/Game/BS/Materials/' + n
        if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m); return m
        return TOOLS.create_asset(n, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    def custom(m, code, ins, x, y, out=unreal.CustomMaterialOutputType.CMOT_FLOAT3):
        c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, x, y); c.set_editor_property('code', code); c.set_editor_property('output_type', out); L = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in ins: MEL.connect_material_expressions(e, '', c, nm)
        return c
    def E(m, c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    m = fresh('M_Sky'); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True); m.set_editor_property('is_sky', True)
    d = custom(m, 'float s, c; sincos(Yaw, s, c); float3 d = -V; return float3(d.x*c - d.y*s, d.x*s + d.y*c, d.z);', [('V', E(m, unreal.MaterialExpressionCameraVectorWS, -1000, 0)), ('Yaw', E(m, unreal.MaterialExpressionScalarParameter, -1000, 150, parameter_name='Yaw', default_value=0.0))], -700, 0)
    t = E(m, unreal.MaterialExpressionTextureSampleParameterCube, -450, 0, parameter_name='Sky', texture=EAL.load_asset('/Game/BS/Tex/sky_sunflowers'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); MEL.connect_material_expressions(d, '', t, 'UVs')
    a = E(m, unreal.MaterialExpressionMultiply, -200, 0); MEL.connect_material_expressions(t, 'RGB', a, 'A'); MEL.connect_material_expressions(E(m, unreal.MaterialExpressionScalarParameter, -450, 250, parameter_name='Gain', default_value=1.0), '', a, 'B')
    b = E(m, unreal.MaterialExpressionMultiply, -50, 0); MEL.connect_material_expressions(a, '', b, 'A'); MEL.connect_material_expressions(E(m, unreal.MaterialExpressionVectorParameter, -200, 250, parameter_name='Tint', default_value=unreal.LinearColor(1, 1, 1, 1)), '', b, 'B')
    pano = E(m, unreal.MaterialExpressionTextureObjectParameter, -450, 450, parameter_name='Pano', texture=EAL.load_asset('/Game/BS/Tex/pano_alpine') or EAL.load_asset('/Game/BS/Tex/d_white')); num = lambda n_, v_, y_: E(m, unreal.MaterialExpressionScalarParameter, -450, y_, parameter_name=n_, default_value=v_)
    # painted mountains along the horizon of some maps
    far = custom(m, 'if (Pk <= 0) return Sky; float3 d = -normalize(V); float e = asin(clamp(d.z, -1, 1)) / Top; if (e < 0 || e >= 1) return Sky; float2 uv = float2(frac(.5 - atan2(d.y, -d.x) / 6.2831853), 1 - e); float4 p = Pano.SampleLevel(PanoSampler, uv, 0); return lerp(Sky, p.rgb * Pk, p.a);', [('Sky', b), ('V', E(m, unreal.MaterialExpressionCameraVectorWS, -1000, 400)), ('Pano', pano), ('Top', num('PanoTop', .35, 550)), ('Pk', num('PanoK', 0.0, 620))], 100, 0)
    MEL.connect_material_property(far, '', P.MP_EMISSIVE_COLOR); MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    for n, code, col, op in (
        # a card per drop, wrapped in a box around the camera; rain is a thin upright streak that faces the viewer, snow a flake that drifts
        ('M_Rain', 'float3 box = float3(1800,1800,1400), h = R.xyz * box; h.z -= T * (1500 + 500*R.w); h.xy += T * float2(90, 40); float3 w = h - C; w = w - box * floor(w / box) - box * .5; w.z += 200; float3 v = normalize(w); float3 side = normalize(cross(v, float3(0,0,1))); float3 o = w + side * (U.x - .5) * .55 + float3(.06,.03,-1) * (U.y - .5) * 42; return C + o - P;', (0.75, 0.8, 0.85), 0.16),
        ('M_Snow', 'float3 box = float3(2000,2000,1100), h = R.xyz * box; h.z -= T * (95 + 70*R.w); h.xy += float2(sin(T*.7 + R.w*6.3), cos(T*.6 + R.x*6.3)) * 30 + T * float2(70, 30); float3 w = h - C; w = w - box * floor(w / box) - box * .5; w.z += 150; float3 v = normalize(w), s = normalize(cross(v, float3(0,0,1))), u = cross(s, v); float z = 1.1 + 1.1 * R.w; return C + w + s * (U.x - .5) * z + u * (U.y - .5) * z - P;', (0.9, 0.93, 1.0), 0.75)):
        m = fresh(n); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT if n == 'M_Rain' else unreal.MaterialShadingModel.MSM_DEFAULT_LIT); m.set_editor_property('two_sided', True); m.set_editor_property('used_with_instanced_static_meshes', True)
        ab = E(m, unreal.MaterialExpressionPerInstanceCustomData3Vector, -900, 0); w4 = E(m, unreal.MaterialExpressionPerInstanceCustomData, -900, 150, data_index=3); r4 = E(m, unreal.MaterialExpressionAppendVector, -700, 0); MEL.connect_material_expressions(ab, '', r4, 'A'); MEL.connect_material_expressions(w4, '', r4, 'B')
        off = custom(m, code, [('R', r4), ('T', E(m, unreal.MaterialExpressionTime, -900, 250)), ('C', E(m, unreal.MaterialExpressionCameraPositionWS, -900, 350)), ('U', E(m, unreal.MaterialExpressionTextureCoordinate, -900, 450)), ('P', E(m, unreal.MaterialExpressionWorldPosition, -900, 550, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS))], -450, 200)
        MEL.connect_material_property(off, '', P.MP_WORLD_POSITION_OFFSET); c = E(m, unreal.MaterialExpressionConstant3Vector, -450, -200, constant=unreal.LinearColor(*col, 1)); MEL.connect_material_property(c, '', P.MP_EMISSIVE_COLOR if n == 'M_Rain' else P.MP_BASE_COLOR)
        soft = custom(m, 'float2 q = abs(U - .5) * 2; return ' + ('(1-q.x)*(1-q.y*q.y)' if n == 'M_Rain' else 'smoothstep(1, .2, length(q))') + ' * %.2f;' % op, [('U', E(m, unreal.MaterialExpressionTextureCoordinate, -700, 700))], -450, 700, unreal.CustomMaterialOutputType.CMOT_FLOAT1); MEL.connect_material_property(soft, '', P.MP_OPACITY)
        MEL.recompile_material(m); EAL.save_loaded_asset(m, False)

INST = {}
@stage('materials')
def materials():
    B = unreal.BlendMode; world_materials()
    M = {'opaque': master('M_Surf', B.BLEND_OPAQUE), 'masked': master('M_Masked', B.BLEND_MASKED), 'translucent': master('M_Trans', B.BLEND_TRANSLUCENT), 'gun': gun_master('M_Gun', False), 'guncoat': gun_master('M_GunCoat', True), 'skin': master('M_Skin', B.BLEND_OPAQUE, skin=True), 'skinmask': master('M_SkinMask', B.BLEND_MASKED, skin=True), 'wear': soldier_master('M_Wear', False), 'face': soldier_master('M_Face', True)}
    master('M_BulletHole', B.BLEND_TRANSLUCENT, decal=True)
    SWAY = {'opaque': master('M_SurfSway', B.BLEND_OPAQUE, sway=True), 'masked': master('M_MaskedSway', B.BLEND_MASKED, sway=True)}
    for name, d in MAN['materials'].items():
        soldier = name.startswith('S_')
        par = M['wear'] if d.get('wear') else M['face'] if d.get('face') else M['guncoat' if d.get('clear') else 'gun'] if d.get('gun') else (M['skin'] if d['mode'] == 'opaque' else M['skinmask']) if soldier or d.get('skin') else M[d['mode']]
        moves = 3.0 if name == 'M_K_cloth' else -2.2 if d['mode'] == 'masked' and any(k in name for k in ('grass', 'weed', 'plant', 'fern', 'shrub', 'leaves', 'bush', 't_olive', 't_broad', 't_pine', 't_tree', 't_firsnow')) and 'potted' not in name else 0
        if moves: par = SWAY[d['mode']]
        path = '/Game/BS/Materials/I/MI_' + name
        if EAL.does_asset_exist(path) and 'rematerial' not in only and not (name.startswith(('S_CT', 'S_T_', 'V_arms')) and ('soldiers' in only or 'skins' in only)) and not (d.get('gun') and 'regun' in only) and name in MAPS['materials'] and 'materials' not in only and not d.get('redo'): INST[name] = EAL.load_asset(path); continue
        mi = EAL.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset('MI_' + name, '/Game/BS/Materials/I', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, par)
        for pn, k in (('Map', 'map'), ('Nor', 'nor'), ('Arm', 'arm'), ('Mask', 'mask')):
            if k == 'arm' and not d.get('arm') and d.get('rgh'): d['arm'] = d['rgh']
            if d.get(k):
                t = EAL.load_asset('/Game/BS/Tex/' + d[k])
                if t: MEL.set_material_instance_texture_parameter_value(mi, pn, t)
        c = d['color']; rough, metal = d['rough'], d['metal'] if not (d.get('surf') and not d.get('arm')) else 0
        if d.get('win'): c, rough = [0.012, 0.015, 0.018], 0.06
        MEL.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(c[0], c[1], c[2], 1))
        MEL.set_material_instance_scalar_parameter_value(mi, 'Rough', rough); MEL.set_material_instance_scalar_parameter_value(mi, 'Metal', metal if d.get('arm') or not d.get('map') or d.get('gun') else metal)
        if moves: MEL.set_material_instance_scalar_parameter_value(mi, 'Sway', moves)
        if d.get('gun'):
            kind, ec, ek = gunmat(d)
            if kind in ('stainless', 'bright') and '_fin_' not in name: MEL.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(c[0] * .62, c[1] * .62, c[2] * .64, 1))  # pins and levers: bare steel, not chrome
            # even: no picture, only the detail below. then roughness, brushing, grain, hairlines, pebbling
            LOOK = dict(steel=(.34, .12, .5, .5, 0), blued=(.31, .1, .25, .8, 0), dsteel=(.38, .12, .6, .45, 0), worn=(.45, .2, .8, .6, 0), anod=(.43, 0, .7, .55, 0), stainless=(.31, .5, 0, .22, 0), bright=(.32, .6, 0, .3, 0), satin=(.28, .55, 0, .2, 0), edge=(.17, .5, 0, .1, 0), brass=(.27, .2, .1, .35, 0), copper=(.33, .3, .1, .6, 0), scopeb=(.4, 0, .5, .5, 0), poly=(.6, 0, .4, .35, .36), rubber=(.82, 0, .3, 0, .45), g10=(.62, .3, .5, .2, .16), kevlar=(.56, 0, .4, .3, .7), green=(.55, 0, .4, .4, .4)).get(kind)
            if kind in ('steel', 'dsteel', 'worn', 'anod'): MEL.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(*[x * dict(steel=.92, dsteel=.9, worn=.85, anod=.92)[kind] for x in c], 1))
            if LOOK and d.get('surf') != 1: MEL.set_material_instance_scalar_parameter_value(mi, 'Rough', LOOK[0]); [MEL.set_material_instance_scalar_parameter_value(mi, q_, v_) for q_, v_ in zip(('Brush', 'Grain', 'Scratch', 'Pebble'), LOOK[1:])]
            else: LOOK = None; [MEL.set_material_instance_scalar_parameter_value(mi, q_, v_) for q_, v_ in (('Brush', 0), ('Grain', 0), ('Scratch', .35), ('Pebble', 0))]
            MEL.set_material_instance_scalar_parameter_value(mi, 'Gleam', dict(steel=.40, blued=.55, dsteel=.40, anod=.36, worn=.3, scopeb=.4).get(kind, 0.0))  # a line of sky along the curves, also in the shade
            bare = kind in ('steel', 'blued', 'worn', 'anod', 'dsteel', 'stainless', 'bright', 'scopeb', 'brass', 'copper', 'satin', 'edge')
            for pn, v in (('Ns', 0 if LOOK else d['ns']), ('Edge', ek), ('Dirt', (.45 if bare or not LOOK else .15) if ek else 0), ('EdgeMetal', .9 if bare else 0), ('MetalMap', 0), ('Coat', d.get('clear') or 0), ('CoatRough', .3), ('Even', 1 if LOOK else 0)): MEL.set_material_instance_scalar_parameter_value(mi, pn, v)
            MEL.set_material_instance_vector_parameter_value(mi, 'EdgeColor', unreal.LinearColor(*ec, 1))
        if d.get('gun') or d.get('skin'): MEL.set_material_instance_scalar_parameter_value(mi, 'Fill', 0.06 if d.get('skin') and 'arms' in name else 0.025 if d.get('gun') else 0.0)
        if soldier or d.get('skin'):
            for pn, v in (('WTile', 26.0 if 'arms' in name else 78.0), ('WK', 1.0 if 'arms' in name or name.endswith('Kit') else 0.0)): MEL.set_material_instance_scalar_parameter_value(mi, pn, v)
        if not d.get('gun') and not soldier and not d.get('skin'):
            MEL.set_material_instance_scalar_parameter_value(mi, 'VC', 1.0 if d['vc'] else 0.0)
            if d['mode'] == 'translucent': MEL.set_material_instance_scalar_parameter_value(mi, 'Opacity', d['opacity'])
            e = d.get('em')
            if e and max(e) > 1 and not d.get('emap'): MEL.set_material_instance_vector_parameter_value(mi, 'Glow', unreal.LinearColor(e[0] / max(e), e[1] / max(e) * 0.82, e[2] / max(e) * 0.6, 1)); MEL.set_material_instance_scalar_parameter_value(mi, 'GlowK', float(d.get('glow') or 9.0))
        if name.startswith('S_') and ('_ct' in name.lower() or '_t_' in name.lower() or name.lower().endswith('_t')): MEL.set_material_instance_vector_parameter_value(mi, 'See', unreal.LinearColor(*((.55, .78, 1.0) if '_ct' in name.lower() else (1.0, .74, .48)), 1))
        if d.get('worn'):
            k_, m_, u_ = d['worn']; MEL.set_material_instance_scalar_parameter_value(mi, 'Worn', k_); MEL.set_material_instance_scalar_parameter_value(mi, 'WornM', m_); MEL.set_material_instance_vector_parameter_value(mi, 'WornC', unreal.LinearColor(*u_, 1))
        if d.get('wear'): MEL.set_material_instance_vector_parameter_value(mi, 'MmPer', unreal.LinearColor(d['wear'][0], d['wear'][1], 0, 0))
        MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False); INST[name] = mi
    note('materials %d' % len(INST))

def glb(f, dest, nanite=True):
    p = unreal.InterchangeGenericAssetsPipeline()
    c = p.get_editor_property('common_meshes_properties'); c.set_editor_property('recompute_normals', False); c.set_editor_property('use_full_precision_u_vs' if hasattr(c, 'use_full_precision_u_vs') else 'use_full_precision_uvs', True)
    q = p.get_editor_property('mesh_pipeline'); q.set_editor_property('build_nanite', nanite); q.set_editor_property('collision', False)
    a = unreal.ImportAssetParameters(); a.set_editor_property('is_automated', True); a.set_editor_property('replace_existing', True); a.set_editor_property('override_pipelines', [unreal.SoftObjectPath(p.get_path_name())])
    im = unreal.InterchangeManager.get_interchange_manager_scripted(); src = unreal.InterchangeManager.create_source_data(f)
    r = im.import_asset(dest, src, a); note('import %s -> %s' % (os.path.basename(f), type(r).__name__))

def assets(folder, cls):
    out = []
    for p in EAL.list_assets(folder, True, False):
        a = EAL.load_asset(p)
        if isinstance(a, cls): out.append(a)
    return out

def dress(mesh):
    """gives every slot of a static mesh our material of the same name"""
    for i, s in enumerate(mesh.get_editor_property('static_materials')):
        n = str(s.get_editor_property('imported_material_slot_name')); n = n if n in INST else str(s.get_editor_property('material_slot_name'))
        if n in INST: mesh.set_material(i, INST[n])
        else: REP['errors'].append('slot %s on %s' % (n, mesh.get_name()))

@stage('map meshes')
def map_meshes():
    ask = [o[5:] for o in only if o.startswith('glbs:')]
    for f in MAPS['files']:
        d = '/Game/BS/Mesh/Raw_' + f[:-4]; done = ROOT + 'Saved/Imported/' + f + '.txt'; key = '%d' % os.path.getsize(IMP + 'Meshes/' + f)
        if ask and not any(f.startswith(q) for q in ask): continue
        if os.path.exists(done) and open(done).read() == key and 'remesh' not in only: continue
        glb(IMP + 'Meshes/' + f, d); n = 0
        for m in assets(d, unreal.StaticMesh):
            nm = m.get_name(); dress(m); bs = m.get_editor_property('body_setup'); mats = [str(x.get_editor_property('imported_material_slot_name')) for x in m.get_editor_property('static_materials')]
            if bs: bs.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            if any(MAN['materials'].get(q, {}).get('mode') == 'translucent' for q in mats):
                ns = m.get_editor_property('nanite_settings'); ns.set_editor_property('enabled', False); m.set_editor_property('nanite_settings', ns)
            to = '/Game/BS/Mesh/' + nm
            if EAL.does_asset_exist(to): EAL.delete_asset(to)
            EAL.save_loaded_asset(m, False); EAL.rename_asset(d + '/' + nm, to); n += 1
        for p in EAL.list_assets(d, True, False): EAL.delete_asset(p)
        os.makedirs(ROOT + 'Saved/Imported', exist_ok=True); open(done, 'w').write(key); note('%s: %d meshes' % (f, n)); json.dump(REP, open(ROOT + 'Saved/import_report.json', 'w'), indent=1); unreal.SystemLibrary.collect_garbage()

@stage('rooms')
def rooms():
    """every window shows a room: walls, a door, shelves or a picture, curtains. Worked out per pixel, there is nothing behind the glass."""
    m = fresh_material('M_Room', unreal.BlendMode.BLEND_OPAQUE); P = unreal.MaterialProperty
    def E(c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def custom(code, ins, x, y, out):
        c = E(unreal.MaterialExpressionCustom, x, y); c.set_editor_property('code', code); c.set_editor_property('output_type', out); L = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in ins: MEL.connect_material_expressions(e, '', c, nm)
        return c
    W = E(unreal.MaterialExpressionWorldPosition, -900, 0); C = E(unreal.MaterialExpressionCameraPositionWS, -900, 100); N = E(unreal.MaterialExpressionVertexNormalWS, -900, 200); U = E(unreal.MaterialExpressionTextureCoordinate, -900, 300); VC = E(unreal.MaterialExpressionVertexColor, -900, 400)
    look = custom(ROOM_HLSL, [('Wp', W), ('Cp', C), ('Np', N), ('Uv', U), ('Vc', VC), ('Li', E(unreal.MaterialExpressionScalarParameter, -900, 500, parameter_name='Lit', default_value=0.0))], -500, 0, unreal.CustomMaterialOutputType.CMOT_FLOAT4)
    rgb = E(unreal.MaterialExpressionComponentMask, -250, 0, r=True, g=True, b=True, a=False); MEL.connect_material_expressions(look, '', rgb, ''); hole = E(unreal.MaterialExpressionComponentMask, -250, 150, r=False, g=False, b=False, a=True); MEL.connect_material_expressions(look, '', hole, '')
    inv = E(unreal.MaterialExpressionEyeAdaptationInverse, -250, 300)
    MEL.connect_material_property(custom('return c * I * saturate(I * .6) * .85;', [('c', rgb), ('I', inv)], 0, 0, unreal.CustomMaterialOutputType.CMOT_FLOAT3), '', P.MP_EMISSIVE_COLOR)
    MEL.connect_material_property(custom('float d = .3 * (.35 + .4 * smoothstep(.36, .5, max(abs(Uv.x - .5), abs(Uv.y - .5)))) * (1 - h); return float3(.24, .19, .12) * d;', [('Uv', U), ('h', hole)], 0, 150, unreal.CustomMaterialOutputType.CMOT_FLOAT3), '', P.MP_BASE_COLOR)
    MEL.connect_material_property(custom('return lerp(.07, 1, h);', [('h', hole)], 0, 300, unreal.CustomMaterialOutputType.CMOT_FLOAT1), '', P.MP_ROUGHNESS)
    MEL.connect_material_property(custom('return .5 * (1 - h);', [('h', hole)], 0, 400, unreal.CustomMaterialOutputType.CMOT_FLOAT1), '', P.MP_SPECULAR)
    try: m.set_editor_property('used_with_nanite', True); m.set_editor_property('used_with_instanced_static_meshes', True)
    except Exception: note('room usage flags')
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    for name, d in MAN['materials'].items():
        lit = d.get('mode') == 'opaque' and not d.get('map') and not d.get('em_') and d['color'] == [1, 1, 1] and d['rough'] < .2 and not d.get('win') and not d.get('metal')
        if (d.get('win') or lit) and not d.get('gun'):
            mi = EAL.load_asset('/Game/BS/Materials/I/MI_' + name)
            if mi: MEL.set_material_instance_parent(mi, m); MEL.set_material_instance_scalar_parameter_value(mi, 'Lit', .75 if lit and d['rough'] < .13 else 0.); MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False); note('rooms behind ' + name)

def fresh_material(n, blend):
    path = '/Game/BS/Materials/' + n
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset(n, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode', blend); return m

ROOM_HLSL = """struct FR { float H(float3 p) { return frac(sin(dot(p, float3(12.9898, 78.233, 37.719))) * 43758.5453); } }; FR r;
float3 vRP = Wp.xzy * .01, cam = Cp.xzy * .01, rN = normalize(Np.xzy), rV = normalize(vRP - cam), rT = normalize(float3(rN.z, 0, -rN.x) + 1e-5), g = 0, day = float3(.30, .33, .38) * 1.05; float hole = 0;
if (abs(rN.y) >= .5) return 0;
float3 cell = floor(vRP * float3(.5, .33, .5) - rN * .05 + .001); float h1 = r.H(cell), h2 = r.H(cell + 7.1), h3 = r.H(cell + 13.7), lit = max(Li, step(.93, h3));
float3 Q = float3((Uv.x - .5) * 1.15, (Uv.y - .5) * 1.4 * UPV, 0), D = float3(dot(rV, rT), rV.y, max(-dot(rV, rN), .04)); D += (step(0, D) * 2 - 1) * 1e-4;
float dp = 1.7 + h2 * 1.4; float3 lo = float3(-1.25, -1.45, 0), hi = float3(1.25, 1.05, dp), t3 = (lerp(lo, hi, step(0, D)) - Q) / D;
float t = min(t3.x, min(t3.y, t3.z)); float3 X = Q + D * t;
float3 wall = lerp(float3(.62, .55, .44), lerp(float3(.42, .52, .54), float3(.60, .42, .34), step(.5, h2)), step(.4, h1)), c = wall;
if (t == t3.y) c = D.y < 0 ? float3(.24, .17, .12) * (.8 + .4 * step(.5, frac(X.x * 2.5))) : float3(.66, .64, .60);
else if (t == t3.z) { float2 q = X.xy - float2((h1 - .5) * 1.1, 0);
  if (h2 < .4) c = lerp(c, (abs(q.x) < .34 && q.y < .62) ? float3(.10, .08, .07) : float3(.34, .24, .16), step(abs(q.x), .4) * step(q.y, .68));
  else if (h2 < .7) { float2 f = abs(q - float2(0, .2)); if (f.x < .3 && f.y < .22) c = (f.x < .26 && f.y < .18) ? lerp(float3(.30, .38, .36), float3(.55, .42, .28), smoothstep(-.1, .1, q.y - .2 + sin(q.x * 9) * .06)) : float3(.20, .14, .09); }
  else if (abs(q.x) < .62 && q.y < .7) { float s = frac(q.y * 2.6), b = r.H(float3(floor(q.x * 11), floor(q.y * 2.6), h3)); c = s < .1 ? float3(.30, .20, .12) : s < .35 + b * .5 ? lerp(float3(.45, .2, .14), float3(.2, .32, .38), b) : float3(.12, .09, .07); } }
float fall = exp(-X.z * .75) * (.55 + .45 * smoothstep(-1.4, .2, X.y)); g = c * day * fall * .62;
float3 lamp = X - float3(0, .85, dp * .5); g += lit * c * float3(1, .72, .42) * (.32 + 1.1 / (1 + 2.4 * dot(lamp, lamp)));
float3 K = Q + D * (.1 / D.z); float fold = .72 + .28 * sin(K.x * 46 + sin(K.y * 3 + h1 * 9) * .9), op = .12 + h3 * .5; float3 cl = lerp(float3(.70, .64, .52), lerp(float3(.50, .26, .20), float3(.42, .48, .42), step(.6, h1)), step(.45, h1)) * fold;
if (h2 > .25 && abs(K.x - (h1 - .5) * .3) > op) g = cl * (day * .42 + lit * float3(.5, .33, .18)); else if (h2 <= .25 && K.y > .1 - h3 * .7) g = float3(.62, .58, .48) * (.6 + .4 * step(.25, frac(K.y * 14))) * (day * .4 + lit * float3(.45, .3, .16));
if (r.H(cell + 3.3) > .91) { float2 q = Uv.xy - float2(.3 + h1 * .4, .35 + h2 * .3); float an = atan2(q.y, q.x), k = floor(an * 2.1), rr = .10 + .16 * r.H(float3(k, h1, h2)), l = length(q * float2(1, 1.2)); hole = step(l, rr); float cr = smoothstep(.012, 0, abs(frac(an * 2.1 + sin(l * 23 + k * 2) * .16 + h3) - .5) * l) * step(l, rr + .22) * (1 - hole); g += cr * smoothstep(rr + .22, rr, l) * day * .16; }
return float4(g, hole);""".replace('UPV', '-1')

@stage('guns')
def guns():
    """weapons part by part, and the first-person arms"""
    n = 0
    for f in ['Guns_%s.glb' % k for k in ONE] if ONE else VM['files'] if 'arms' not in only else []:
        d = '/Game/BS/Mesh/Raw_' + f[:-4]; glb(IMP + 'Meshes/' + f, d, False)
        for m in assets(d, unreal.StaticMesh):
            name = m.get_name(); name = name if name.startswith(('FP_', 'TP_')) else 'FP_%s_0' % f[5:-4]; dress(m); to = '/Game/BS/Mesh/' + name # a file with one mesh in it: Unreal names the mesh after the file
            if EAL.does_asset_exist(to): EAL.delete_asset(to)
            EAL.save_loaded_asset(m, False); EAL.rename_asset(m.get_path_name().split('.')[0], to); n += 1
        for p in EAL.list_assets(d, True, False): EAL.delete_asset(p)
    note('gun parts %d' % n)
    for f in VM['arms'] if not ONE else []:
        d = '/Game/BS/Mesh/Arms_' + f[:-4]; glb(IMP + 'Meshes/' + f, d); ms = assets(d, unreal.SkeletalMesh); note('arms %s: %s' % (f, [(m.get_name(), m.get_path_name()) for m in ms]))
        for m in ms:
            L = [x.copy() for x in m.get_editor_property('materials')]
            for s in L:
                q = str(s.get_editor_property('imported_material_slot_name')); q = q if q in INST else str(s.get_editor_property('material_slot_name'))
                if q in INST: s.set_editor_property('material_interface', INST[q])
                else: REP['errors'].append('arms slot ' + q)
            m.set_editor_property('materials', L); EAL.save_loaded_asset(m, False); to = '/Game/BS/Mesh/' + f[:-4]
            if m.get_path_name().split('.')[0] != to:
                if EAL.does_asset_exist(to): EAL.delete_asset(to)
                EAL.rename_asset(m.get_path_name().split('.')[0], to)

@stage('near')
def near():
    """what others carry, what lies on the ground and what the menu shows: the same detail as in your own hands, with lighter steps for further away"""
    SMS = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem); n = 0
    d = '/Game/BS/Mesh/Raw_Near'; [glb(IMP + 'Meshes/' + f, d, False) for f in (['Near_%s.glb' % k for k in ONE] or json.load(open(IMP + 'near.json')))]
    for m in assets(d, unreal.StaticMesh):
        name = m.get_name(); name = name if name.startswith('TP_') else 'TP_' + name.replace('Near_', ''); dress(m); to = '/Game/BS/Mesh/' + name; o = unreal.StaticMeshReductionOptions(); L = []
        for pct, size in ((1.0, 1.0), (0.4, 0.3), (0.13, 0.12), (0.05, 0.04)): L.append(unreal.StaticMeshReductionSettings(percent_triangles=pct, screen_size=size))
        o.set_editor_property('reduction_settings', L); o.set_editor_property('auto_compute_lod_screen_size', False); SMS.set_lods(m, o)
        if EAL.does_asset_exist(to): EAL.delete_asset(to)
        EAL.save_loaded_asset(m, False); EAL.rename_asset(m.get_path_name().split('.')[0], to); n += 1
        if n < 3: REP['notes'].append('%s steps: %s' % (name, [SMS.get_number_verts(m, i) for i in range(SMS.get_lod_count(m))]))
    for p in EAL.list_assets(d, True, False): EAL.delete_asset(p)
    for k in ('awp', 'r700', 'kestrel', 'm4'): # left behind by an older version of this stage
        for q in ('Near_', 'Guns_'):
            if EAL.does_asset_exist('/Game/BS/Mesh/' + q + k): note('gone %s%s %s' % (q, k, EAL.delete_asset('/Game/BS/Mesh/' + q + k)))
    note('near guns %d' % n)

@stage('lens')
def lens():
    """scope glass: dark, with the green and violet of its coating, drawn from both sides. The rear one faces forward in the model and used to be skipped, so the painted tube showed through"""
    P = unreal.MaterialProperty; O = unreal.CustomMaterialOutputType; path = '/Game/BS/Materials/M_Lens'
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset('M_Lens', '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('two_sided', True)
    N = MEL.create_material_expression(m, unreal.MaterialExpressionPixelNormalWS, -900, 0); V = MEL.create_material_expression(m, unreal.MaterialExpressionCameraVectorWS, -900, 150)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -500, 0); c.set_editor_property('output_type', O.CMOT_FLOAT3); L = []
    for nm in ('N', 'V'): q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
    c.set_editor_property('inputs', L); c.set_editor_property('code', 'float k = saturate(abs(dot(normalize(N), V))); return lerp(lerp(float3(.13, .04, .20), float3(.018, .075, .075), smoothstep(.2, .65, k)), float3(.006, .016, .026), smoothstep(.65, .95, k));')
    MEL.connect_material_expressions(N, '', c, 'N'); MEL.connect_material_expressions(V, '', c, 'V'); MEL.connect_material_property(c, '', P.MP_BASE_COLOR)
    for v, p in ((.75, P.MP_METALLIC), (.05, P.MP_ROUGHNESS)): e = MEL.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 200); e.set_editor_property('r', v); MEL.connect_material_property(e, '', p)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); n = 0
    for p in EAL.list_assets('/Game/BS/Mesh', False, False):
        k = p.split('/')[-1].split('.')[0]
        if not k.startswith(('FP_awp', 'FP_r700', 'TP_awp', 'TP_r700')): continue
        x = EAL.load_asset(p); L = x.get_editor_property('static_materials'); hit = False
        for i, sl in enumerate(L):
            q = sl.get_editor_property('material_interface'); q = q.get_name() if q else ''
            if q.endswith(('V_awp_7', 'V_r700_7')) or q == 'M_Lens': x.set_material(i, m); hit = True; n += 1
        if hit: EAL.save_loaded_asset(x, False)
    note('scope lenses %d' % n)

@stage('stickers')
def stickers():
    """stickers for guns: one material that knows foil and hologram, one instance for each design, and the patches that lie on the guns"""
    d = IMP + 'Stickers/'; new = [f for f in sorted(os.listdir(d)) if f.endswith('.png')]; simple_import([d + f for f in new], '/Game/BS/Tex')
    for f in new:
        t = EAL.load_asset('/Game/BS/Tex/' + f[:-4])
        if f.endswith('_e.png'): t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS); t.set_editor_property('srgb', False)
        else: t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7)
        EAL.save_loaded_asset(t, False)
    P = unreal.MaterialProperty; O = unreal.CustomMaterialOutputType; path = '/Game/BS/Materials/M_Sticker'
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset('M_Sticker', '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_MASKED); m.set_editor_property('opacity_mask_clip_value', 0.45); m.set_editor_property('tangent_space_normal', False)
    def E(c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def custom(code, ins, x, y, out):
        c = E(unreal.MaterialExpressionCustom, x, y, code=code, output_type=out); L = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in ins: MEL.connect_material_expressions(e[0], e[1], c, nm)
        return c
    uv = E(unreal.MaterialExpressionTextureCoordinate, -1400, 0); a = E(unreal.MaterialExpressionTextureSampleParameter2D, -1100, 0, parameter_name='Art', texture=EAL.load_asset('/Game/BS/Tex/st_ace')); b = E(unreal.MaterialExpressionTextureSampleParameter2D, -1100, 300, parameter_name='Foil', texture=EAL.load_asset('/Game/BS/Tex/st_ace_e'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    N = E(unreal.MaterialExpressionVertexNormalWS, -1100, 600); V = E(unreal.MaterialExpressionCameraVectorWS, -1100, 700)
    # the colours of a hologram run with the angle it is seen from, over a fine pressed pattern
    holo = custom('float3 n = normalize(N); float g = abs(frac((U.x * .7 + U.y) * 22) - .5) * 2, k = dot(V, normalize(float3(.31, .52, .79))) * 2.2 + dot(n, V) * 1.6 + (U.x + U.y * .6) * 1.1 + g * .09; float3 h = saturate(abs(frac(k + float3(0, .667, .333)) * 6 - 3) - 1); return lerp(C, lerp(C, h * (.35 + .65 * dot(C, .333)) + C * .45, .42), M.r);', [('C', (a, 'RGB')), ('M', (b, 'RGB')), ('U', (uv, '')), ('N', (N, '')), ('V', (V, ''))], -600, 0, O.CMOT_FLOAT3)
    MEL.connect_material_property(holo, '', P.MP_BASE_COLOR); MEL.connect_material_property(a, 'A', P.MP_OPACITY_MASK)
    MEL.connect_material_property(custom('return saturate(M.r * .30 + M.g * .62);', [('M', (b, 'RGB'))], -600, 250, O.CMOT_FLOAT1), '', P.MP_METALLIC); MEL.connect_material_property(custom('return lerp(.5, .33, saturate(M.r + M.g));', [('M', (b, 'RGB'))], -600, 350, O.CMOT_FLOAT1), '', P.MP_ROUGHNESS); MEL.connect_material_property(N, '', P.MP_NORMAL)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    for f in new:
        k = f[:-4]
        if k.endswith('_e'): continue
        q = '/Game/BS/Materials/MI_' + k; mi = EAL.load_asset(q) if EAL.does_asset_exist(q) else TOOLS.create_asset('MI_' + k, '/Game/BS/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m); MEL.set_material_instance_texture_parameter_value(mi, 'Art', EAL.load_asset('/Game/BS/Tex/' + k)); MEL.set_material_instance_texture_parameter_value(mi, 'Foil', EAL.load_asset('/Game/BS/Tex/' + k + '_e')); MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
    d = '/Game/BS/Mesh/Raw_St'; glb(IMP + 'Meshes/Stickers_0.glb', d, False); n = 0
    for x in assets(d, unreal.StaticMesh):
        name = x.get_name(); x.set_material(0, m); to = '/Game/BS/Mesh/' + name
        if EAL.does_asset_exist(to): EAL.delete_asset(to)
        EAL.save_loaded_asset(x, False); EAL.rename_asset(d + '/' + name, to); n += 1
    for p in EAL.list_assets(d, True, False): EAL.delete_asset(p)
    note('sticker patches %d' % n)

@stage('crate')
def crate():
    """the case that is opened in the store, and the light that comes out of it"""
    path = '/Game/BS/Materials/M_CaseRay'
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset('M_CaseRay', '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    X = lambda c, y, **k: (lambda e: ([e.set_editor_property(a, v) for a, v in k.items()], e)[1])(MEL.create_material_expression(m, c, -900, y))
    ins = (('U', X(unreal.MaterialExpressionTextureCoordinate, 0)), ('C', X(unreal.MaterialExpressionVectorParameter, 150, parameter_name='Color', default_value=unreal.LinearColor(1, 1, 1, 1))), ('K', X(unreal.MaterialExpressionScalarParameter, 300, parameter_name='K', default_value=0.0)), ('T', X(unreal.MaterialExpressionTime, 400)), ('I', X(unreal.MaterialExpressionEyeAdaptationInverse, 500)))
    c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -500, 0); c.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property('code', NOISE + 'float a = q.n(float2(U.x * 9 + T * .55, T * .2)), b = q.n(float2(U.x * 23 - T * .8, 7 + T * .3)); float r = .25 + .75 * a * (.45 + .55 * b); float e = saturate(1 - U.y); return C.rgb * K * r * (pow(e, 2.6) * .62 + pow(e, 14) * .9) * I;')
    L = []
    for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
    c.set_editor_property('inputs', L)
    for nm, e in ins: MEL.connect_material_expressions(e, '', c, nm)
    MEL.connect_material_property(c, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR); MEL.recompile_material(m); EAL.save_loaded_asset(m, False); INST['V_crate_ray'] = m
    d = '/Game/BS/Mesh/Raw_Crate'; glb(IMP + 'Meshes/Crate_0.glb', d, False)
    for q in assets(d, unreal.StaticMesh):
        name = q.get_name(); dress(q); to = '/Game/BS/Mesh/' + name
        if EAL.does_asset_exist(to): EAL.delete_asset(to)
        EAL.save_loaded_asset(q, False); EAL.rename_asset(d + '/' + name, to); note('crate ' + name)
    for p in EAL.list_assets(d, True, False): EAL.delete_asset(p)

@stage('cases')
def cases():
    d = '/Game/BS/Mesh/Raw_Case'; glb(IMP + 'Meshes/Cases.glb', d, False)
    for m in assets(d, unreal.StaticMesh):
        n = m.get_name(); to = '/Game/BS/Mesh/' + n
        if EAL.does_asset_exist(to): EAL.delete_asset(to)
        m.set_material(0, EAL.load_asset('/Game/BS/Materials/M_Brass')); EAL.save_loaded_asset(m, False); EAL.rename_asset(d + '/' + n, to)
    for p in EAL.list_assets(d, True, False): EAL.delete_asset(p)

@stage('fx')
def fx_materials():
    """smoke, fire, dust, blood and marks. The flight of a particle is worked out by the graphics card from the numbers it started with."""
    P = unreal.MaterialProperty; B = unreal.BlendMode; F1, F3, F4 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT4
    def E(m, c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def fresh(n, blend, lit):
        path = '/Game/BS/Materials/' + n
        if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
        else: m = TOOLS.create_asset(n, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
        m.set_editor_property('blend_mode', blend); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_DEFAULT_LIT if lit else unreal.MaterialShadingModel.MSM_UNLIT); return m
    def custom(m, code, ins, x, y, out):
        c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, x, y); c.set_editor_property('code', code); c.set_editor_property('output_type', out); L = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in ins: MEL.connect_material_expressions(e, '', c, nm)
        return c
    def quad(m, i, y):
        """four numbers of the particle, from the i-th on"""
        a = E(m, unreal.MaterialExpressionPerInstanceCustomData3Vector, -1500, y, data_index=i); b = E(m, unreal.MaterialExpressionPerInstanceCustomData, -1500, y + 80, data_index=i + 3); c = E(m, unreal.MaterialExpressionAppendVector, -1250, y); MEL.connect_material_expressions(a, '', c, 'A'); MEL.connect_material_expressions(b, '', c, 'B'); return c
    def common(m):
        m.set_editor_property('two_sided', True); m.set_editor_property('used_with_instanced_static_meshes', True); m.set_editor_property('disable_depth_test', False)
        try: m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_PER_VERTEX_NON_DIRECTIONAL)
        except Exception: note('per-vertex smoke light not set'); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
        wp = E(m, unreal.MaterialExpressionWorldPosition, -900, 900, world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
        return E(m, unreal.MaterialExpressionTime, -900, 500), E(m, unreal.MaterialExpressionTextureCoordinate, -900, 600), E(m, unreal.MaterialExpressionCameraPositionWS, -900, 700), wp, E(m, unreal.MaterialExpressionTextureObject, -900, 800, texture=EAL.load_asset('/Game/BS/Tex/fx'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    m = fresh('M_Fx', B.BLEND_ALPHA_COMPOSITE, True); T, U, C, W, Tex = common(m); q = [quad(m, i * 4, -900 + i * 200) for i in range(6)]
    move = custom(m, """float age = T - aP.w, u = age / max(aV.w, .001); if (aV.w <= 0 || age < 0 || u >= 1) return C - View.ViewForward * 5000 - P;
float dr = max(aK.w, .01), e = exp(-dr * age); float3 p = aP.xyz + aV.xyz * (1 - e) / dr; p.z -= .5 * aK.z * age * age; float3 vel = aV.xyz * e; vel.z -= aK.z * age;
if (p.z < aE.z) { p.z = aE.z; vel *= .02; }
float sz = lerp(aS.x, aS.y, 1 - (1 - u) * (1 - u)); float2 q = float2(U.x - .5, .5 - U.y) * sz; float3 R = View.ViewRight, Y = View.ViewUp, o;
if (aE.y > 0) { float v = length(vel); float3 ax = v > 1e-4 ? vel / v : R, at = p * 100 + ax * q.x * (1 + aE.y * v) * 100, to = C - at, sd = normalize(cross(ax, to) + 1e-4); float far = length(to), hw = aS.z == 0 ? far * .017 + .3 : min(abs(q.y) * 100, far * .008); return at + sd * sign(q.y) * hw - P; }
{ float s, c; sincos(aS.z + aS.w * age, s, c); o = R * (c * q.x - s * q.y) + Y * (s * q.x + c * q.y); }
float3 w = p * 100, d = C - w; float L = length(d); return w + o * 100 + d / max(L, 1) * min(L * .4, 20) - P;""", [('aP', q[0]), ('aV', q[1]), ('aS', q[2]), ('aK', q[3]), ('aE', q[5]), ('T', T), ('U', U), ('C', C), ('P', W)], -500, 400, F3)
    MEL.connect_material_property(move, '', P.MP_WORLD_POSITION_OFFSET)
    look = custom(m, """float age = T - aP.w, u = saturate(age / max(aV.w, .001)); float n = floor(aC.a / 10), al = aC.a - n * 10, f = n > 1 ? pow(u, .62) * (n - 1) : 0, tw = n < 1 ? 2 : 1; float2 uv = saturate(U) * .98 + .01;
float f0 = floor(f), f1 = min(f0 + 1, max(n - 1, 0)); float2 a = (aK.xy + float2(fmod(f0, 8), floor(f0 / 8)) + uv * tw) / 16, b = (aK.xy + float2(fmod(f1, 8), floor(f1 / 8)) + uv * tw) / 16; float2 dx = ddx(U) * tw / 16, dy = ddy(U) * tw / 16;
float4 t = lerp(Tex.SampleGrad(TexSampler, a, dx, dy), Tex.SampleGrad(TexSampler, b, dx, dy), frac(f)); t.a *= al * (1 - smoothstep(aE.w < 0 ? 0 : .55, 1, u)); return t;""", [('aP', q[0]), ('aV', q[1]), ('aK', q[3]), ('aC', q[4]), ('aE', q[5]), ('T', T), ('U', U), ('Tex', Tex)], -500, -300, F4)
    fade = E(m, unreal.MaterialExpressionDepthFade, -500, 100, fade_distance_default=14.0)
    cov = custom(m, 'return t.a * F * (aE.w > .5 ? 0 : 1);', [('t', look), ('F', fade), ('aE', q[5])], -150, 100, F1); MEL.connect_material_property(cov, '', P.MP_OPACITY)
    MEL.connect_material_property(custom(m, 'return aC.rgb * (.45 + .85 * t.r) * a;', [('t', look), ('a', cov), ('aC', q[4])], -150, -300, F3), '', P.MP_BASE_COLOR)
    inv = E(m, unreal.MaterialExpressionEyeAdaptationInverse, -150, 300)
    fire = custom(m, 'float h = t.g, u = saturate((Tm - aP.w) / max(aV.w, .001)); float3 c = float3(smoothstep(.04, .5, h) * 1.5, pow(max(h, 0), 1.6) * .95, pow(max(h, 0), 4.5) * .4); return c * aE.x * (aE.w > .5 ? 1 - u * u : 1) * t.a * F * .8;', [('t', look), ('aE', q[5]), ('aP', q[0]), ('aV', q[1]), ('Tm', T), ('F', fade)], -150, -100, F3)
    g = E(m, unreal.MaterialExpressionMultiply, 100, -100); MEL.connect_material_expressions(fire, '', g, 'A'); MEL.connect_material_expressions(inv, '', g, 'B'); MEL.connect_material_property(g, '', P.MP_EMISSIVE_COLOR); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, 100, 200, r=1.0), '', P.MP_ROUGHNESS); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, 100, 260, r=0.0), '', P.MP_SPECULAR)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    # a smoke grenade's cloud: thickness, shade, a random number, size in metres, turn and spin
    m = fresh('M_Cloud', B.BLEND_TRANSLUCENT, True); T, U, C, W, Tex = common(m); a = quad(m, 0, -500); b = E(m, unreal.MaterialExpressionPerInstanceCustomData, -1500, -200, data_index=4); c = E(m, unreal.MaterialExpressionPerInstanceCustomData, -1500, -100, data_index=5); op = E(m, unreal.MaterialExpressionObjectPositionWS, -1500, 100)
    piv = E(m, unreal.MaterialExpressionTransformPosition, -1300, 100, transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_INSTANCE, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD); MEL.connect_material_expressions(E(m, unreal.MaterialExpressionConstant3Vector, -1500, 0, constant=unreal.LinearColor(0, 0, 0, 1)), '', piv, '')
    move = custom(m, 'if (A.x < .01) return C - View.ViewForward * 5000 - P; float s, c; sincos(Rt + Sp * T, s, c); float2 q = float2(U.x - .5, .5 - U.y) * A.w * 100 * (.55 + .45 * saturate(A.x * 1.7)); return O + View.ViewRight * (c * q.x - s * q.y) + View.ViewUp * (s * q.x + c * q.y) + float3(sin(T * .5 + A.z * 40), cos(T * .4 + A.z * 70), sin(T * .3 + A.z * 20)) * 6 - P;', [('A', a), ('Rt', b), ('Sp', c), ('O', piv), ('T', T), ('U', U), ('C', C), ('P', W)], -500, 400, F3); MEL.connect_material_property(move, '', P.MP_WORLD_POSITION_OFFSET)
    look = custom(m, 'float f = 6 + floor(A.z * 14); float2 uv = (float2(0, 8) + float2(fmod(f, 8), floor(f / 8)) + saturate(U) * .98 + .01) / 16; return Tex.SampleGrad(TexSampler, uv, ddx(U) / 16, ddy(U) / 16);', [('A', a), ('U', U), ('Tex', Tex)], -500, -200, F4)
    fade = E(m, unreal.MaterialExpressionDepthFade, -500, 100, fade_distance_default=30.0); near = custom(m, 'return smoothstep(10, 70, length(C - P));', [('C', C), ('P', E(m, unreal.MaterialExpressionWorldPosition, -900, 1000))], -500, 250, F1)
    MEL.connect_material_property(custom(m, 'return saturate(t.a * A.x * 1.6) * F * N;', [('t', look), ('A', a), ('F', fade), ('N', near)], -150, 100, F1), '', P.MP_OPACITY); MEL.connect_material_property(custom(m, 'return float3(.78, .78, .77) * (.5 + .4 * A.y + .25 * t.r);', [('t', look), ('A', a)], -150, -200, F3), '', P.MP_BASE_COLOR)
    MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, 100, 200, r=1.0), '', P.MP_ROUGHNESS); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, 100, 260, r=0.0), '', P.MP_SPECULAR); MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    # marks on walls: sixteen pictures on one sheet
    m = fresh('M_Mark', B.BLEND_TRANSLUCENT, True); m.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL)
    cell = E(m, unreal.MaterialExpressionVectorParameter, -900, 200, parameter_name='Cell', default_value=unreal.LinearColor(0, 0, 0, 0)); uv = custom(m, 'return (saturate(U) + C.xy) * .25;', [('U', E(m, unreal.MaterialExpressionTextureCoordinate, -900, 0)), ('C', cell)], -650, 0, unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    a = E(m, unreal.MaterialExpressionTextureSample, -400, 0, texture=EAL.load_asset('/Game/BS/Tex/holes')); b = E(m, unreal.MaterialExpressionTextureSample, -400, 300, texture=EAL.load_asset('/Game/BS/Tex/holes_n'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL); MEL.connect_material_expressions(uv, '', a, 'UVs'); MEL.connect_material_expressions(uv, '', b, 'UVs')
    MEL.connect_material_property(a, 'RGB', P.MP_BASE_COLOR); MEL.connect_material_property(a, 'A', P.MP_OPACITY); MEL.connect_material_property(b, 'RGB', P.MP_NORMAL); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, -200, 500, r=0.85), '', P.MP_ROUGHNESS); MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    for i in range(16):
        path = '/Game/BS/Materials/MI_Mark_%d' % i; mi = EAL.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset('MI_Mark_%d' % i, '/Game/BS/Materials', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, m); MEL.set_material_instance_vector_parameter_value(mi, 'Cell', unreal.LinearColor(i % 4, i // 4, 0, 0)); MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
    m = fresh('M_Crack', B.BLEND_TRANSLUCENT, True); m.set_editor_property('material_domain', unreal.MaterialDomain.MD_DEFERRED_DECAL); a = E(m, unreal.MaterialExpressionTextureSample, -400, 0, texture=EAL.load_asset('/Game/BS/Tex/crack')); MEL.connect_material_property(a, 'RGB', P.MP_BASE_COLOR); MEL.connect_material_property(a, 'A', P.MP_OPACITY); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, -200, 300, r=0.35), '', P.MP_ROUGHNESS); MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    # the flash on a gun in your own hands: a picture off the same sheet on a card that hangs at the barrel, gone where it is seen edge on
    m = fresh('M_Flash', B.BLEND_ADDITIVE, False); m.set_editor_property('two_sided', True); Tex = E(m, unreal.MaterialExpressionTextureObject, -900, 400, texture=EAL.load_asset('/Game/BS/Tex/fx'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    f = custom(m, 'float4 t = Tex.SampleLevel(TexSampler, (C.xy + saturate(float2(U.x, U.y)) * 1.96 + .02) / 16, 0); float h = t.g; float3 c = float3(smoothstep(.04, .5, h) * 1.5, pow(max(h, 0), 1.5) * .85, pow(max(h, 0), 4) * .4); return c * t.a * H * lerp(smoothstep(.04, .5, abs(dot(N, V))), 1, Ln);', [('Ln', E(m, unreal.MaterialExpressionScalarParameter, -900, 750, parameter_name='Line', default_value=0.0)), ('U', E(m, unreal.MaterialExpressionTextureCoordinate, -900, 0)), ('C', E(m, unreal.MaterialExpressionVectorParameter, -900, 100, parameter_name='Tile', default_value=unreal.LinearColor(8, 8, 0, 0))), ('H', E(m, unreal.MaterialExpressionScalarParameter, -900, 250, parameter_name='Heat', default_value=5.0)), ('Tex', Tex), ('N', E(m, unreal.MaterialExpressionVertexNormalWS, -900, 550)), ('V', E(m, unreal.MaterialExpressionCameraVectorWS, -900, 650))], -500, 0, F3)
    g = E(m, unreal.MaterialExpressionMultiply, -150, 0); MEL.connect_material_expressions(f, '', g, 'A'); MEL.connect_material_expressions(E(m, unreal.MaterialExpressionEyeAdaptationInverse, -500, 300), '', g, 'B'); MEL.connect_material_property(g, '', P.MP_EMISSIVE_COLOR); MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    m = fresh('M_Brass', B.BLEND_OPAQUE, True); m.set_editor_property('used_with_instanced_static_meshes', True); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant3Vector, -300, 0, constant=unreal.LinearColor(0.72, 0.5, 0.2, 1)), '', P.MP_BASE_COLOR); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, -300, 150, r=1.0), '', P.MP_METALLIC); MEL.connect_material_property(E(m, unreal.MaterialExpressionConstant, -300, 250, r=0.3), '', P.MP_ROUGHNESS); MEL.recompile_material(m); EAL.save_loaded_asset(m, False)

@stage('studio')
def studio():
    """the wall behind a weapon in the menu: a soft pool of light in the colour of its rarity"""
    path = '/Game/BS/Materials/M_Studio'
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset('M_Studio', '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided', True)
    uv = MEL.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -900, 0); t = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -900, 200); t.set_editor_property('parameter_name', 'Tint'); t.set_editor_property('default_value', unreal.LinearColor(.1, .1, .09, 1))
    inv = MEL.create_material_expression(m, unreal.MaterialExpressionEyeAdaptationInverse, -900, 400)
    c = MEL.create_material_expression(m, unreal.MaterialExpressionCustom, -500, 0); c.set_editor_property('output_type', unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property('code', 'float2 p = U - .5; float r = length(p * float2(1.5, 1.9)); float g = exp(-r * r * 5.2); float3 k = lerp(float3(.012, .0125, .013), T.rgb * .11 + .008, .75); float3 o = float3(.0035, .0037, .004) + k * g + T.rgb * .03 * exp(-pow(length((p + float2(0, -.32)) * float2(1.1, 4.5)) * 2.1, 2)); o *= .55; o += (frac(sin(dot(floor(U * 2600), float2(12.9898, 78.233))) * 43758.5) - .5) * .00022; return max(o, 0) * I;')
    L = []
    for nm in ('U', 'T', 'I'): q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
    c.set_editor_property('inputs', L)
    for nm, e in (('U', uv), ('T', t), ('I', inv)): MEL.connect_material_expressions(e, '', c, nm)
    MEL.connect_material_property(c, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR); MEL.recompile_material(m); EAL.save_loaded_asset(m, False)

@stage('ui')
def ui():
    d = IMP + 'UI/'; new = [f for f in sorted(os.listdir(d)) if 'reui' in only or any(o.startswith('pic:') and o[4:] in f for o in only) or ('recards' in only and f.startswith('map_')) or not EAL.does_asset_exist('/Game/BS/UI/' + f[:-4])]; note('new pictures %d' % len(new))
    for i in range(0, len(new), 40):
        simple_import([d + f for f in new[i:i + 40]], '/Game/BS/UI')
        for f in new[i:i + 40]:
            t = EAL.load_asset('/Game/BS/UI/' + f[:-4])
            if not t: REP['errors'].append('no picture ' + f); continue
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_BC7); t.set_editor_property('srgb', True); t.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_UI); t.set_editor_property('never_stream', True)
            if f.startswith(('st_', 'rank_', 'cinder')): t.set_editor_property('mip_gen_settings', unreal.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE); t.set_editor_property('filter', unreal.TextureFilter.TF_TRILINEAR)
            EAL.save_loaded_asset(t, False)
        unreal.SystemLibrary.collect_garbage()

@stage('finishes')
def finishes():
    """weapon finishes: two pictures each, laid along the weapon by the third set of picture coordinates"""
    d = IMP + 'Skins/'; pick = open(IMP + 'Skins/_only.txt').read().split() if os.path.exists(IMP + 'Skins/_only.txt') else None; new = [f for f in sorted(os.listdir(d)) if f.endswith('.jpg') and (pick is None or f[:-6] in pick) and ('refinish' in only or not EAL.does_asset_exist('/Game/BS/Skins/' + f[:-4]))]; note('new finishes %d' % len(new))
    for i in range(0, len(new), 40):
        simple_import([d + f for f in new[i:i + 40]], '/Game/BS/Skins')
        for f in new[i:i + 40]:
            t = EAL.load_asset('/Game/BS/Skins/' + f[:-4])
            if not t: REP['errors'].append('no finish ' + f); continue
            if f.endswith('_b.jpg'): t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS); t.set_editor_property('srgb', False)
            EAL.save_loaded_asset(t, False)
        unreal.SystemLibrary.collect_garbage(); json.dump(REP, open(ROOT + 'Saved/import_report.json', 'w'), indent=1)
    P = unreal.MaterialProperty; path = '/Game/BS/Materials/M_Finish'
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
    else: m = TOOLS.create_asset('M_Finish', '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    def E(c, x, y, **k):
        e = MEL.create_material_expression(m, c, x, y)
        for a, v in k.items(): e.set_editor_property(a, v)
        return e
    def S(n, v, y): return E(unreal.MaterialExpressionScalarParameter, -1200, y, parameter_name=n, default_value=v)
    def custom(code, ins, x, y, out):
        c = E(unreal.MaterialExpressionCustom, x, y, code=code, output_type=out); L = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        c.set_editor_property('inputs', L)
        for nm, e in ins: MEL.connect_material_expressions(e[0], e[1], c, nm)
        return c
    ST = unreal.MaterialSamplerType; F1, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT1, unreal.CustomMaterialOutputType.CMOT_FLOAT3
    uv = E(unreal.MaterialExpressionTextureCoordinate, -1500, 0, coordinate_index=2); uv1 = E(unreal.MaterialExpressionTextureCoordinate, -1500, 400, coordinate_index=1); first = new[0][:-6] if new else [a for a in EAL.list_assets('/Game/BS/Skins', False, False)][0].split('.')[-1][:-2]
    a = E(unreal.MaterialExpressionTextureSampleParameter2D, -1200, 0, parameter_name='A', texture=EAL.load_asset('/Game/BS/Skins/%s_a' % first), sampler_type=ST.SAMPLERTYPE_COLOR); b = E(unreal.MaterialExpressionTextureSampleParameter2D, -1200, 250, parameter_name='B', texture=EAL.load_asset('/Game/BS/Skins/%s_b' % first), sampler_type=ST.SAMPLERTYPE_MASKS); k = E(unreal.MaterialExpressionTextureSampleParameter2D, -1200, 500, parameter_name='Mask', texture=EAL.load_asset('/Game/BS/Tex/ak_mask'), sampler_type=ST.SAMPLERTYPE_MASKS)
    fl = custom('return float2(U.x, 1 - U.y);', [('U', (uv, ''))], -1350, 0, unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    for t, q in ((a, fl), (b, fl), (k, uv1)): MEL.connect_material_expressions(q, '', t, 'UVs')
    wear = S('Wear', 0.2, 800)
    F2 = unreal.CustomMaterialOutputType.CMOT_FLOAT2
    # paint chips off along the edges and grime settles in the corners, both unevenly
    uvm = E(unreal.MaterialExpressionTextureCoordinate, -1500, 600, coordinate_index=0)
    edge = custom(DETAIL + 'float z = q2.n(mm / 6.5) * .5 + q2.n(mm / 1.9) * .3 + q2.n(mm / .7) * .2 - .5; float e = smoothstep(.50, .80, M.g + z * .40 * smoothstep(.1, .4, M.g)) * min(.95, .06 + W * 1.25); return float3(e, smoothstep(.9, .25, M.b + z * .2) * (.2 + W * .4), q2.hair(mm, w) * (.05 + W * 1.1));', [('M', (k, 'RGB')), ('U0', (uvm, '')), ('W', (wear, ''))], -800, 500, F3)
    metal = custom(DETAIL + 'return float2(q2.brush(mm, w) * Br * smoothstep(.4, .8, B.b), q2.hand(mm));', [('U0', (uvm, '')), ('Br', (S('Brush', 0.0, 1160), '')), ('B', (b, 'RGB'))], -800, 640, F2)
    MEL.connect_material_property(custom('return lerp(C * (1 + D.x * .09 + D.y * .05) * lerp(float3(1, 1, 1), float3(.42, .39, .35), E.y), float3(.26, .265, .275), saturate(E.x + E.z * .3));', [('D', (metal, '')), ('C', (a, 'RGB')), ('E', (edge, ''))], -400, 0, F3), '', P.MP_BASE_COLOR)
    MEL.connect_material_property(custom('return clamp(lerp(lerp(B.g + D.x * .13 + D.y * .08, .36, E.x), .92, E.y * .5) - E.z * .1, .07, 1);', [('D', (metal, '')), ('B', (b, 'RGB')), ('E', (edge, ''))], -400, 250, F1), '', P.MP_ROUGHNESS); MEL.connect_material_property(custom('return lerp(B.b, .9, E.x);', [('B', (b, 'RGB')), ('E', (edge, ''))], -400, 350, F1), '', P.MP_METALLIC); MEL.connect_material_property(custom('return clamp(pow(M.r, 1.3) * 1.05, 0, 1);', [('M', (k, 'RGB'))], -400, 420, F1), '', P.MP_AMBIENT_OCCLUSION)
    inv = E(unreal.MaterialExpressionEyeAdaptationInverse, -800, 900)
    MEL.connect_material_property(custom('return C * B.r * 1.1 * G * I;', [('C', (a, 'RGB')), ('B', (b, '')), ('G', (S('Glow', 0.0, 900), '')), ('I', (inv, ''))], -400, 450, F3), '', P.MP_EMISSIVE_COLOR)
    # relief: the slope is read from the picture itself, a texel to each side, so it is smooth and the same size at any distance. Half a millimetre at most
    bo = E(unreal.MaterialExpressionTextureObjectParameter, -1200, 1300, parameter_name='B', texture=EAL.load_asset('/Game/BS/Skins/%s_b' % first), sampler_type=ST.SAMPLERTYPE_MASKS)
    h = custom('float2 e = 1.3 / float2(2048, 656); float2 dx = ddx(U), dy = ddy(U); float l = max(0, log2(max(length(dx * float2(2048, 656)), length(dy * float2(2048, 656))))); float2 g = float2(Texture2DSampleLevel(X, XSampler, U + float2(e.x, 0), l).r - Texture2DSampleLevel(X, XSampler, U - float2(e.x, 0), l).r, Texture2DSampleLevel(X, XSampler, U + float2(0, e.y), l).r - Texture2DSampleLevel(X, XSampler, U - float2(0, e.y), l).r) / (2 * e) * R * .026 * (1 - E.x); float3 px = ddx(P), py = ddy(P), n = normalize(N), r1 = cross(py, n), r2 = cross(n, px); float det = dot(px, r1); float3 o = abs(det) * n - sign(det) * (dot(g, dx) * r1 + dot(g, dy) * r2); return normalize(o + n * 1e-6);', [('X', (bo, '')), ('U', (fl, '')), ('R', (S('Relief', 1.0, 1000), '')), ('E', (edge, '')), ('P', (E(unreal.MaterialExpressionWorldPosition, -800, 1100), '')), ('N', (E(unreal.MaterialExpressionVertexNormalWS, -800, 1200), ''))], -400, 700, F3)
    m.set_editor_property('tangent_space_normal', False); MEL.connect_material_property(h, '', P.MP_NORMAL); MEL.connect_material_property(custom('return C * (1 - E.x) * (1 - E.y * .6);', [('C', (S('Coat', 0.4, 1100), '')), ('E', (edge, ''))], -400, 860, F1), '', P.MP_CUSTOM_DATA0); MEL.connect_material_property(E(unreal.MaterialExpressionConstant, -400, 900, r=0.14), '', P.MP_CUSTOM_DATA1)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False)

@stage('moving finishes')
def moving():
    """finishes that move: the browser game's own shaders, translated (Setup/fx.json)"""
    P = unreal.MaterialProperty; O = unreal.CustomMaterialOutputType
    for k, code in json.load(open(ROOT + 'Setup/fx.json')).items():
        path = '/Game/BS/Materials/M_Move_' + k
        if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
        else: m = TOOLS.create_asset('M_Move_' + k, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
        m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_CLEAR_COAT); m.set_editor_property('tangent_space_normal', False)
        def E(c, x, y, **q):
            e = MEL.create_material_expression(m, c, x, y)
            for a, v in q.items(): e.set_editor_property(a, v)
            return e
        def custom(code, ins, x, y, out, more=()):
            c = E(unreal.MaterialExpressionCustom, x, y, code=code, output_type=out); L = []; X = []
            for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
            for nm, t in more: q = unreal.CustomOutput(); q.set_editor_property('output_name', nm); q.set_editor_property('output_type', t); X.append(q)
            c.set_editor_property('inputs', L)
            if X: c.set_editor_property('additional_outputs', X)
            for nm, e in ins: MEL.connect_material_expressions(e[0], e[1], c, nm)
            return c
        def vec(n, y):
            v = E(unreal.MaterialExpressionVectorParameter, -1200, y, parameter_name=n, default_value=unreal.LinearColor(0.5, 0.5, 0.5, 1)); j = E(unreal.MaterialExpressionAppendVector, -950, y); MEL.connect_material_expressions(v, '', j, 'A'); MEL.connect_material_expressions(v, 'A', j, 'B'); return (j, '')
        uv = E(unreal.MaterialExpressionTextureCoordinate, -1200, -100, coordinate_index=2); N = E(unreal.MaterialExpressionVertexNormalWS, -1200, 1000); W = E(unreal.MaterialExpressionWorldPosition, -1200, 1100); q = vec('Q', 800)
        n = custom(code, [('U', (uv, '')), ('T', (E(unreal.MaterialExpressionTime, -1200, 0), '')), ('K', (E(unreal.MaterialExpressionScalarParameter, -1200, 60, parameter_name='Kills', default_value=0.0), ''))] + [(c, vec(c, 120 + i * 100)) for i, c in enumerate(('C0', 'C1', 'C2', 'C3', 'V', 'B', 'Off'))] + [('Q', q), ('N', (N, '')), ('Vw', (E(unreal.MaterialExpressionCameraVectorWS, -1200, 1200), ''))], -600, 0, O.CMOT_FLOAT3, [('Emi', O.CMOT_FLOAT3), ('Ro', O.CMOT_FLOAT1), ('Me', O.CMOT_FLOAT1), ('Bh', O.CMOT_FLOAT1)])
        mk = E(unreal.MaterialExpressionTextureSampleParameter2D, -1200, 1350, parameter_name='Mask', texture=EAL.load_asset('/Game/BS/Tex/ak_mask'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS); MEL.connect_material_expressions(E(unreal.MaterialExpressionTextureCoordinate, -1400, 1350, coordinate_index=1), '', mk, 'UVs')
        MEL.connect_material_property(custom('return C * lerp(float3(1, 1, 1), float3(.45, .42, .39), smoothstep(.9, .25, M.b) * .45);', [('C', (n, 'return')), ('M', (mk, 'RGB'))], -200, -200, O.CMOT_FLOAT3), '', P.MP_BASE_COLOR); MEL.connect_material_property(custom('return clamp(pow(M.r, 1.3) * 1.05, 0, 1);', [('M', (mk, 'RGB'))], -200, -100, O.CMOT_FLOAT1), '', P.MP_AMBIENT_OCCLUSION); MEL.connect_material_property(n, 'Ro', P.MP_ROUGHNESS); MEL.connect_material_property(n, 'Me', P.MP_METALLIC)
        g = E(unreal.MaterialExpressionMultiply, -200, 300); MEL.connect_material_expressions(n, 'Emi', g, 'A'); MEL.connect_material_expressions(E(unreal.MaterialExpressionEyeAdaptationInverse, -400, 400), '', g, 'B'); MEL.connect_material_property(g, '', P.MP_EMISSIVE_COLOR)
        h = custom('float2 f = U * (Q.zw - Q.xy), ux = ddx(f), uy = ddy(f); float3 px = ddx(P), py = ddy(P), n = normalize(N), r1 = cross(py, n), r2 = cross(n, px); float k = sqrt((dot(px, px) + dot(py, py)) / max(1e-9, dot(ux, ux) + dot(uy, uy))), d = dot(px, r1); float3 g = sign(d) * (ddx(H) * r1 + ddy(H) * r2) * k; return normalize(max(abs(d), 1e-9) * n - clamp(g, -abs(d) * .55, abs(d) * .55));', [('U', (uv, '')), ('Q', q), ('P', (W, '')), ('N', (N, '')), ('H', (n, 'Bh'))], -200, 600, O.CMOT_FLOAT3); MEL.connect_material_property(h, '', P.MP_NORMAL)
        MEL.connect_material_property(E(unreal.MaterialExpressionScalarParameter, -200, 900, parameter_name='Coat', default_value=0.8), '', P.MP_CUSTOM_DATA0); MEL.connect_material_property(E(unreal.MaterialExpressionConstant, -200, 1000, r=0.12), '', P.MP_CUSTOM_DATA1)
        MEL.recompile_material(m); EAL.save_loaded_asset(m, False)

@stage('masterworks')
def lux():
    """finishes made for this engine (Setup/lux.json, written by tools/lux.py): depth under glass, weaves, engraving, metal that answers the eye"""
    P = unreal.MaterialProperty; O = unreal.CustomMaterialOutputType; import hashlib; rec = ROOT + 'Saved/lux_done.json'; done = json.load(open(rec)) if os.path.exists(rec) else {}; made = 0
    for k, code in json.load(open(ROOT + 'Setup/lux.json')).items():
        path = '/Game/BS/Materials/M_Move_lx_' + k; h = hashlib.md5(code.encode()).hexdigest()
        if EAL.does_asset_exist(path) and done.get(k, h) == h: done[k] = h; continue # only what is new or changed
        done[k] = h; made += 1
        if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
        else: m = TOOLS.create_asset('M_Move_lx_' + k, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
        m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_CLEAR_COAT); m.set_editor_property('tangent_space_normal', False)
        def E(c, x, y, **q):
            e = MEL.create_material_expression(m, c, x, y)
            for a, v in q.items(): e.set_editor_property(a, v)
            return e
        def custom(code, ins, x, y, out, more=()):
            c = E(unreal.MaterialExpressionCustom, x, y, code=code, output_type=out); L = []; X = []
            for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
            for nm, t in more: q = unreal.CustomOutput(); q.set_editor_property('output_name', nm); q.set_editor_property('output_type', t); X.append(q)
            c.set_editor_property('inputs', L)
            if X: c.set_editor_property('additional_outputs', X)
            for nm, e in ins: MEL.connect_material_expressions(e[0], e[1], c, nm)
            return c
        def vec(n, y):
            v = E(unreal.MaterialExpressionVectorParameter, -1200, y, parameter_name=n, default_value=unreal.LinearColor(0.5, 0.5, 0.5, 1)); j = E(unreal.MaterialExpressionAppendVector, -950, y); MEL.connect_material_expressions(v, '', j, 'A'); MEL.connect_material_expressions(v, 'A', j, 'B'); return (j, '')
        uv = E(unreal.MaterialExpressionTextureCoordinate, -1200, -100, coordinate_index=2)
        n = custom(code, [('U', (uv, '')), ('T', (E(unreal.MaterialExpressionTime, -1200, 0), '')), ('c0', vec('C0', 120)), ('c1', vec('C1', 220)), ('c2', vec('C2', 320)), ('c3', vec('C3', 420)), ('V', vec('V', 520)), ('Q', vec('Q', 800)), ('N', (E(unreal.MaterialExpressionVertexNormalWS, -1200, 1000), '')), ('Pw', (E(unreal.MaterialExpressionWorldPosition, -1200, 1100), '')), ('Vw', (E(unreal.MaterialExpressionCameraVectorWS, -1200, 1200), ''))], -600, 0, O.CMOT_FLOAT3, [('Emi', O.CMOT_FLOAT3), ('Ro', O.CMOT_FLOAT1), ('Me', O.CMOT_FLOAT1), ('Ct', O.CMOT_FLOAT1), ('Nn', O.CMOT_FLOAT3)])
        mk = E(unreal.MaterialExpressionTextureSampleParameter2D, -1200, 1350, parameter_name='Mask', texture=EAL.load_asset('/Game/BS/Tex/ak_mask'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS); MEL.connect_material_expressions(E(unreal.MaterialExpressionTextureCoordinate, -1400, 1350, coordinate_index=1), '', mk, 'UVs')
        MEL.connect_material_property(custom('return C * lerp(float3(1, 1, 1), float3(.45, .42, .39), smoothstep(.9, .25, M.b) * .45);', [('C', (n, 'return')), ('M', (mk, 'RGB'))], -200, -200, O.CMOT_FLOAT3), '', P.MP_BASE_COLOR); MEL.connect_material_property(custom('return clamp(pow(M.r, 1.3) * 1.05, 0, 1);', [('M', (mk, 'RGB'))], -200, -100, O.CMOT_FLOAT1), '', P.MP_AMBIENT_OCCLUSION); MEL.connect_material_property(n, 'Ro', P.MP_ROUGHNESS); MEL.connect_material_property(n, 'Me', P.MP_METALLIC)
        g = E(unreal.MaterialExpressionMultiply, -200, 300); MEL.connect_material_expressions(n, 'Emi', g, 'A'); MEL.connect_material_expressions(E(unreal.MaterialExpressionEyeAdaptationInverse, -400, 400), '', g, 'B'); MEL.connect_material_property(g, '', P.MP_EMISSIVE_COLOR)
        MEL.connect_material_property(n, 'Nn', P.MP_NORMAL); MEL.connect_material_property(n, 'Ct', P.MP_CUSTOM_DATA0); MEL.connect_material_property(E(unreal.MaterialExpressionConstant, -200, 1000, r=0.06), '', P.MP_CUSTOM_DATA1)
        MEL.recompile_material(m); EAL.save_loaded_asset(m, False)
    json.dump(done, open(rec, 'w')); note('lux made %d' % made)

@stage('gloves')
def gloves():
    P = unreal.MaterialProperty; O = unreal.CustomMaterialOutputType; ST = unreal.MaterialSamplerType
    for k, code in json.load(open(ROOT + 'Setup/gloves.json')).items():
        path = '/Game/BS/Materials/M_Glove_' + k
        if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m)
        else: m = TOOLS.create_asset('M_Glove_' + k, '/Game/BS/Materials', unreal.Material, unreal.MaterialFactoryNew())
        def E(c, x, y, **q):
            e = MEL.create_material_expression(m, c, x, y)
            for a, v in q.items(): e.set_editor_property(a, v)
            return e
        Map = E(unreal.MaterialExpressionTextureSampleParameter2D, -1400, -300, parameter_name='Map', texture=EAL.load_asset('/Game/BS/Tex/d_white'), sampler_type=ST.SAMPLERTYPE_COLOR); Nor = E(unreal.MaterialExpressionTextureSampleParameter2D, -1400, 0, parameter_name='Nor', texture=EAL.load_asset('/Game/BS/Tex/d_flat'), sampler_type=ST.SAMPLERTYPE_NORMAL)
        b = E(unreal.MaterialExpressionMultiply, -1100, -300); MEL.connect_material_expressions(Map, 'RGB', b, 'A'); MEL.connect_material_expressions(E(unreal.MaterialExpressionVectorParameter, -1400, -500, parameter_name='Color', default_value=unreal.LinearColor(1, 1, 1, 1)), '', b, 'B')
        ins = [('U', E(unreal.MaterialExpressionTextureCoordinate, -1400, 300, coordinate_index=1)), ('A', E(unreal.MaterialExpressionTextureCoordinate, -1400, 400, coordinate_index=2)), ('Base', b), ('T', E(unreal.MaterialExpressionTime, -1400, 500)), ('N', E(unreal.MaterialExpressionVertexNormalWS, -1400, 600)), ('Vw', E(unreal.MaterialExpressionCameraVectorWS, -1400, 700))]
        c = E(unreal.MaterialExpressionCustom, -700, 0, code=code, output_type=O.CMOT_FLOAT3); L = []; X = []
        for nm, _ in ins: q = unreal.CustomInput(); q.set_editor_property('input_name', nm); L.append(q)
        for nm, t in (('Emi', O.CMOT_FLOAT3), ('Ro', O.CMOT_FLOAT1), ('Me', O.CMOT_FLOAT1)): q = unreal.CustomOutput(); q.set_editor_property('output_name', nm); q.set_editor_property('output_type', t); X.append(q)
        c.set_editor_property('inputs', L); c.set_editor_property('additional_outputs', X)
        for nm, e in ins: MEL.connect_material_expressions(e, '', c, nm)
        r = E(unreal.MaterialExpressionMultiply, -300, 200); MEL.connect_material_expressions(c, 'Ro', r, 'A'); MEL.connect_material_expressions(E(unreal.MaterialExpressionScalarParameter, -500, 300, parameter_name='Rough', default_value=0.8), '', r, 'B')
        g = E(unreal.MaterialExpressionMultiply, -300, 400); MEL.connect_material_expressions(c, 'Emi', g, 'A'); MEL.connect_material_expressions(E(unreal.MaterialExpressionEyeAdaptationInverse, -500, 450), '', g, 'B')
        MEL.connect_material_property(c, 'return', P.MP_BASE_COLOR); MEL.connect_material_property(r, '', P.MP_ROUGHNESS); MEL.connect_material_property(c, 'Me', P.MP_METALLIC); MEL.connect_material_property(g, '', P.MP_EMISSIVE_COLOR); MEL.connect_material_property(Nor, 'RGB', P.MP_NORMAL)
        MEL.set_base_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, True) if hasattr(MEL, 'set_base_material_usage') else m.set_editor_property('used_with_skeletal_mesh', True)
        MEL.recompile_material(m); EAL.save_loaded_asset(m, False)

@stage('soldiers')
def soldiers(fresh=True):
    clips = ['rj0', 'rj1', 'rj2', 'rj3', 'rj4', 'rj5', 'rj6', 'rj7', 'rw0', 'rw1', 'rw2', 'rw3', 'rw4', 'rw5', 'rw6', 'rw7', 'pj0', 'pj1', 'pj2', 'pj3', 'pj4', 'pj5', 'pj6', 'pj7', 'pw0', 'pw1', 'pw2', 'pw3', 'pw4', 'pw5', 'pw6', 'pw7', 'kj0', 'kj1', 'kj2', 'kj3', 'kj4', 'kj5', 'kj6', 'kj7', 'kw0', 'kw1', 'kw2', 'kw3', 'kw4', 'kw5', 'kw6', 'kw7', 'ridle', 'pidle', 'kidle', 'rc0', 'rc1', 'rc2', 'rc3', 'rc4', 'rc5', 'rc6', 'rc7', 'rcidle', 'pc0', 'pc1', 'pc2', 'pc3', 'pc4', 'pc5', 'pc6', 'pc7', 'pcidle', 'plant', 'defuse', 'rjump', 'pjump', 'hitB', 'hitH', 'hit1', 'hit2', 'hit3', 'hit4', 'dBack', 'dGut', 'dSpinL', 'dSpinR', 'dLeft', 'dRight', 'throw', 'dieF', 'dieB']
    for t in ('CT', 'T'):
        d = '/Game/BS/Soldiers/' + t
        if fresh:
            # over an existing soldier Unreal leaves the moves out: start clean
            for q in sorted(EAL.list_assets(d, True, False), key=lambda q: (0 if '/A_' in q else 1 if 'Physics' in q else 3 if 'Skeleton' in q else 2)): EAL.delete_asset(q)
            unreal.SystemLibrary.collect_garbage(); note('cleared %s, left %s' % (t, EAL.list_assets(d, True, False))); glb(IMP + 'Meshes/Soldier_%s.glb' % t, d)
        if fresh and EAL.does_asset_exist(d + '/SK_' + t): note('old one gone: %s' % EAL.delete_asset(d + '/SK_' + t))
        for m in assets(d, unreal.SkeletalMesh) if fresh or 'skins' in only else []:
            ms = [x.copy() for x in m.get_editor_property('materials')]
            for s in ms:
                n = 'S_%s_%s' % (t, str(s.get_editor_property('imported_material_slot_name')))
                if n not in INST: n = 'S_%s_%s' % (t, str(s.get_editor_property('material_slot_name')))
                if n in INST: s.set_editor_property('material_interface', INST[n])
                else: REP['errors'].append('soldier slot ' + n)
            m.set_editor_property('materials', ms); b = m.get_bounds(); note('soldier %s %s origin %s extent %s' % (t, m.get_name(), b.origin, b.box_extent))
            EAL.save_loaded_asset(m, False)
            if fresh:
                try:
                    ed = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem); note('lods %s %s' % (t, ed.regenerate_lod(m, 3, True, False))); EAL.save_loaded_asset(m, False)
                except Exception: note('no lods: ' + traceback.format_exc()[-300:])
        got = []
        for a in assets(d, unreal.AnimSequence):
            n = a.get_name(); tail = n[len('Soldier_' + t):].lstrip('_') if n.startswith('Soldier_' + t) else n.split('_')[-1]
            if n.startswith('A_%s_' % t): got.append(tail); continue
            if tail in clips:
                to = '%s/A_%s_%s' % (d, t, tail)
                if EAL.does_asset_exist(to): EAL.delete_asset(to)
                EAL.save_loaded_asset(a, False); EAL.rename_asset(a.get_path_name().split('.')[0], to); got.append(tail)
            else: note('clip not recognised ' + n)
        for a in assets(d, unreal.AnimSequence):
            if a.get_name().startswith('A_%s_' % t) and a.get_name()[len('A_%s_' % t):] not in clips: EAL.delete_asset(a.get_path_name().split('.')[0]) # moves of an older version
        note('clips %s %s missing %s' % (t, len(got), [c for c in clips if c not in got]))

@stage('tools')
def tools():
    """small things held in the first person: the cutters"""
    d = '/Game/BS/Mesh/Raw_Tool'; glb(IMP + 'Meshes/Tool_0.glb', d, False)
    for m in assets(d, unreal.StaticMesh):
        name = m.get_name(); dress(m); to = '/Game/BS/Mesh/' + name
        if EAL.does_asset_exist(to): EAL.delete_asset(to)
        EAL.save_loaded_asset(m, False); EAL.rename_asset(d + '/' + name, to); note('tool ' + name)
    for p in EAL.list_assets(d, True, False): EAL.delete_asset(p)

@stage('mocap')
def mocap():
    # reads the soldier moves that come with Unreal (Templates) into Saved/mocap.bin, for tools/moves to fit to our own men
    import shutil, gzip, struct
    src = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.engine_dir()), '..', 'Templates', 'TemplateResources', 'High', 'Characters', 'Content', 'Mannequins')
    dst = ROOT + 'Content/Characters/Mannequins'; mine = not os.path.exists(ROOT + 'Content/Characters')
    if mine:
        for k in ('Anims', 'Meshes'): shutil.copytree(os.path.join(src, k), dst + '/' + k)
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/Game/Characters'], True)
    X = unreal.AnimPoseExtensions; AL = unreal.AnimationLibrary; out = {}; data = bytearray(); ref = None
    opt = unreal.AnimPoseEvaluationOptions(); opt.set_editor_property('evaluation_type', unreal.AnimDataEvalType.RAW)
    try: opt.set_editor_property('should_retarget', False)
    except Exception: pass
    for path in EAL.list_assets('/Game/Characters/Mannequins/Anims', True, False):
        a = EAL.load_asset(path)
        if not isinstance(a, unreal.AnimSequence): continue
        try:
            n = AL.get_num_frames(a); L = AL.get_sequence_length(a); F = max(2, int(round(L * 60)) + 1); at = len(data) // 4; names = None
            for f in range(F):
                P = X.get_anim_pose_at_time(a, min(L, f / 60.0), opt)
                if names is None: names = [str(b) for b in X.get_bone_names(P)]
                for b in names:
                    t = X.get_bone_pose(P, b, unreal.AnimPoseSpaces.WORLD); q = t.rotation; v = t.translation; data.extend(struct.pack('<7f', v.x, v.y, v.z, q.x, q.y, q.z, q.w))
                if ref is None: ref = {b: [float(c) for t in [X.get_ref_bone_pose(P, b, unreal.AnimPoseSpaces.WORLD)] for c in (t.translation.x, t.translation.y, t.translation.z, t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w)] for b in names}
            out[a.get_name()] = dict(frames=F, length=L, keys=n, at=at, bones=names, additive=str(a.get_editor_property('additive_anim_type')))
        except Exception: REP['errors'].append('mocap ' + path + ' ' + traceback.format_exc()[-300:])
    h = json.dumps(dict(clips=out, ref=ref)).encode()
    with gzip.open(ROOT + 'Saved/mocap.bin', 'wb', 5) as g: g.write(struct.pack('<I', len(h)) + h + bytes(data))
    note('mocap %d clips %d floats' % (len(out), len(data) // 4))
    if mine:
        try: note('copies gone %s' % EAL.delete_directory('/Game/Characters'))
        except Exception: note('copies stay')
        unreal.SystemLibrary.collect_garbage(); shutil.rmtree(ROOT + 'Content/Characters', ignore_errors=True)

@stage('level')
def level():
    # one empty level: the game builds every map in it
    path = '/Game/BS/Maps/Arena'
    if not EAL.does_asset_exist(path): LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); LES.new_level(path); LES.save_current_level()

os.makedirs(ROOT + 'Saved', exist_ok=True)
flag = ROOT + 'Setup/rebuild_map.txt'; only = open(flag).read().split() if os.path.exists(flag) else []
if 'all' in only: only = []
ONE = [o[4:] for o in only if o.startswith('one:')]   # one:m4 brings in just that weapon again (files Guns_m4.glb, Near_m4.glb, m4_mask.png)
def want(n): return not only or n in only
if want('textures') or 'retex' in only or any(o.startswith('tex:') for o in only): textures()
if 'masks' in only: masks()
if 'sounds' in only or any(o.startswith('snd:') for o in only) or not EAL.does_directory_exist('/Game/BS/Sounds'): sounds()
if want('materials') or want('maps') or 'guns' in only or 'arms' in only or 'soldiers' in only or 'skins' in only or 'regun' in only or 'near' in only or 'tools' in only or 'crate' in only: materials()
if want('maps'): map_meshes()
if 'rooms' in only or 'rematerial' in only or not only: rooms()
if 'fx' in only: fx_materials()
if 'moving' in only: moving()
if 'lux' in only: lux()
if 'gloves' in only: gloves()
if 'studio' in only or not EAL.does_asset_exist('/Game/BS/Materials/M_Studio'): studio()
if 'ui' in only or any(o.startswith('pic:') for o in only) or 'reui' in only or 'recards' in only: ui()
if 'finishes' in only or 'refinish' in only: finishes()
if 'guns' in only or 'arms' in only: guns()
if 'near' in only: near()
if 'cases' in only: cases()
if 'crate' in only: crate()
if 'stickers' in only: stickers()
if 'lens' in only: lens()
if 'tools' in only: tools()
if 'mocap' in only: mocap()
if 'soldiers' in only: soldiers()
elif 'clips' in only or 'skins' in only: soldiers(False)
if want('level') or want('maps'): level()
try: EAL.save_directory('/Game/BS', True, True)
except Exception: REP['errors'].append(traceback.format_exc())
REP['finished'] = True; json.dump(REP, open(ROOT + 'Saved/import_report.json', 'w'), indent=1)
note('ALL DONE, errors: %d' % len(REP['errors']))
unreal.SystemLibrary.quit_editor()
