# Runs inside Unreal: imports what the browser game exported and builds Harbor at night.
import json, os, traceback, math
import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()).replace('\\', '/')
IMP = ROOT + 'Import/'
MAN = json.load(open(IMP + 'manifest.json'))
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
    d = IMP + 'Textures/'
    simple_import([d + f for f in sorted(os.listdir(d))], '/Game/BS/Tex')
    nor, lin = {'d_flat'}, {'d_arm'}
    for m in MAN['materials'].values():
        if m.get('nor'): nor.add(m['nor'])
        for k in ('arm', 'rgh', 'mask'):
            if m.get(k): lin.add(m[k])
    n = 0
    for f in sorted(os.listdir(d)):
        name = f.rsplit('.', 1)[0]; t = EAL.load_asset('/Game/BS/Tex/' + name)
        if not t:
            REP['errors'].append('no texture ' + name); continue
        n += 1
        if name in nor:
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property('srgb', False); t.set_editor_property('flip_green_channel', True)
        elif name in lin:
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS); t.set_editor_property('srgb', False)
        else:
            t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_DEFAULT); t.set_editor_property('srgb', True)
        EAL.save_loaded_asset(t, False)
    note('textures %d' % n)

@stage('sounds')
def sounds():
    d = IMP + 'Sounds/'; simple_import([d + f for f in sorted(os.listdir(d))], '/Game/BS/Sounds')
    for f in os.listdir(d):
        s = EAL.load_asset('/Game/BS/Sounds/' + f[:-4])
        if s and f.startswith('amb_'): s.set_editor_property('looping', True)
    EAL.save_directory('/Game/BS/Sounds')

def master(name, blend, gun=False, skin=False, decal=False):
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
        base = op(MUL, base, '', lerp(one, '', vc, '', scalar('VC', 0.0, -1200, -700), '', -850, -800), '', -600, -350)
    MEL.connect_material_property(base, '', P.MP_BASE_COLOR); MEL.connect_material_property(rough, '', P.MP_ROUGHNESS); MEL.connect_material_property(metal, '', P.MP_METALLIC); MEL.connect_material_property(Nor, 'RGB', P.MP_NORMAL)
    if not gun and not skin:
        MEL.connect_material_property(op(MUL, vec('Glow', (0, 0, 0), -850, 500), '', scalar('GlowK', 0.0, -850, 650), '', -600, 500), '', P.MP_EMISSIVE_COLOR)
    if blend == unreal.BlendMode.BLEND_MASKED: MEL.connect_material_property(Map, 'A', P.MP_OPACITY_MASK)
    if blend == unreal.BlendMode.BLEND_TRANSLUCENT:
        m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING); MEL.connect_material_property(op(MUL, Map, 'A', scalar('Opacity', 1.0, -850, 800), '', -600, 800), '', P.MP_OPACITY)
    if skin: MEL.set_base_material_usage(m, unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, True) if hasattr(MEL, 'set_base_material_usage') else m.set_editor_property('used_with_skeletal_mesh', True)
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); return m

INST = {}
@stage('materials')
def materials():
    B = unreal.BlendMode
    M = {'opaque': master('M_Surf', B.BLEND_OPAQUE), 'masked': master('M_Masked', B.BLEND_MASKED), 'translucent': master('M_Trans', B.BLEND_TRANSLUCENT), 'gun': master('M_Gun', B.BLEND_OPAQUE, gun=True), 'skin': master('M_Skin', B.BLEND_OPAQUE, skin=True), 'skinmask': master('M_SkinMask', B.BLEND_MASKED, skin=True)}
    master('M_BulletHole', B.BLEND_TRANSLUCENT, decal=True)
    for name, d in MAN['materials'].items():
        soldier = name.startswith('S_')
        par = M['gun'] if d.get('gun') else (M['skin'] if d['mode'] == 'opaque' else M['skinmask']) if soldier or d.get('skin') else M[d['mode']]
        path = '/Game/BS/Materials/I/MI_' + name
        mi = EAL.load_asset(path) if EAL.does_asset_exist(path) else TOOLS.create_asset('MI_' + name, '/Game/BS/Materials/I', unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, par)
        for pn, k in (('Map', 'map'), ('Nor', 'nor'), ('Arm', 'arm'), ('Mask', 'mask')):
            if d.get(k):
                t = EAL.load_asset('/Game/BS/Tex/' + d[k])
                if t: MEL.set_material_instance_texture_parameter_value(mi, pn, t)
        c = d['color']; rough, metal = d['rough'], d['metal']
        if d.get('win'): c, rough = [0.012, 0.015, 0.018], 0.06
        if 'plain_5' in name: c, rough = [0.004, 0.011, 0.016], 0.08   # the sea
        MEL.set_material_instance_vector_parameter_value(mi, 'Color', unreal.LinearColor(c[0], c[1], c[2], 1))
        MEL.set_material_instance_scalar_parameter_value(mi, 'Rough', rough); MEL.set_material_instance_scalar_parameter_value(mi, 'Metal', metal if d.get('arm') or not d.get('map') or d.get('gun') else metal)
        if not d.get('gun') and not soldier and not d.get('skin'):
            MEL.set_material_instance_scalar_parameter_value(mi, 'VC', 1.0 if d['vc'] else 0.0)
            e = d.get('em')
            if e and max(e) > 1 and not d.get('emap'): MEL.set_material_instance_vector_parameter_value(mi, 'Glow', unreal.LinearColor(e[0] / max(e), e[1] / max(e) * 0.82, e[2] / max(e) * 0.6, 1)); MEL.set_material_instance_scalar_parameter_value(mi, 'GlowK', 9.0)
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

HARBOR = []
@stage('harbor meshes')
def harbor():
    for q in range(5): glb(IMP + 'Meshes/Harbor_%d.glb' % q, '/Game/BS/Mesh/Harbor')
    lo, hi = [1e9] * 3, [-1e9] * 3
    for m in assets('/Game/BS/Mesh/Harbor', unreal.StaticMesh):
        dress(m); bs = m.get_editor_property('body_setup')
        if bs: bs.set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        nm = m.get_name(); flat = any(k in nm for k in ('decals', 'plain_3_', 'plain_4_', 'lamp_glass'))
        if flat:
            ns = m.get_editor_property('nanite_settings'); ns.set_editor_property('enabled', False); m.set_editor_property('nanite_settings', ns)
        EAL.save_loaded_asset(m, False); b = m.get_bounding_box()
        if b.max.x - b.min.x < 5000:
            for k, v in enumerate((b.min.x, b.min.y, b.min.z)): lo[k] = min(lo[k], v)
            for k, v in enumerate((b.max.x, b.max.y, b.max.z)): hi[k] = max(hi[k], v)
        HARBOR.append(m)
    note('harbor pieces %d, bounds %s %s, expected 0..%d by 0..%d' % (len(HARBOR), [int(v) for v in lo], [int(v) for v in hi], MAN['size'][0] * 100, MAN['size'][1] * 100))

@stage('guns')
def guns():
    d = '/Game/BS/Mesh/Raw_Guns'; glb(IMP + 'Meshes/Guns.glb', d, False); n = 0
    for m in assets(d, unreal.StaticMesh):
        name = m.get_name(); dress(m); to = '/Game/BS/Mesh/' + name
        if name in ('FP_ak_gun', 'TP_ak'): b = m.get_bounding_box(); note('gun part %s %s %s' % (name, b.min, b.max))
        if EAL.does_asset_exist(to): EAL.delete_asset(to)
        EAL.save_loaded_asset(m, False); EAL.rename_asset(d + '/' + name, to); n += 1
    note('gun parts %d' % n)

@stage('soldiers')
def soldiers(fresh=True):
    clips = ['idle', 'walk', 'back', 'left', 'right', 'run', 'cidle', 'cwalk', 'reload', 'dieF', 'dieB', 'pidle', 'pwalk', 'prun', 'pleft', 'pright', 'throw', 'air']
    for t in ('CT', 'T'):
        d = '/Game/BS/Soldiers/' + t
        if fresh: glb(IMP + 'Meshes/Soldier_%s.glb' % t, d)
        if fresh and EAL.does_asset_exist(d + '/SK_' + t) and EAL.does_asset_exist(d + '/Soldier_' + t): EAL.delete_asset(d + '/SK_' + t)
        for m in assets(d, unreal.SkeletalMesh) if fresh or 'skins' in only else []:
            ms = [x.copy() for x in m.get_editor_property('materials')]
            for s in ms:
                n = 'S_%s_%s' % (t, str(s.get_editor_property('imported_material_slot_name')))
                if n not in INST: n = 'S_%s_%s' % (t, str(s.get_editor_property('material_slot_name')))
                if n in INST: s.set_editor_property('material_interface', INST[n])
                else: REP['errors'].append('soldier slot ' + n)
            m.set_editor_property('materials', ms); b = m.get_bounds(); note('soldier %s %s origin %s extent %s' % (t, m.get_name(), b.origin, b.box_extent))
            EAL.save_loaded_asset(m, False)
            if m.get_name() != 'SK_' + t: EAL.rename_asset(m.get_path_name().split('.')[0], d + '/SK_' + t)
        got = []
        for a in assets(d, unreal.AnimSequence):
            n = a.get_name(); tail = n[len('Soldier_' + t):].lstrip('_') if n.startswith('Soldier_' + t) else n.split('_')[-1]
            if n.startswith('A_%s_' % t): got.append(tail); continue
            if tail in clips:
                to = '%s/A_%s_%s' % (d, t, tail)
                if EAL.does_asset_exist(to): EAL.delete_asset(to)
                EAL.save_loaded_asset(a, False); EAL.rename_asset(a.get_path_name().split('.')[0], to); got.append(tail)
            else: note('clip not recognised ' + n)
        note('clips %s %s missing %s' % (t, len(got), [c for c in clips if c not in got]))

@stage('level')
def level():
    LES = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem); EAS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem); path = '/Game/BS/Maps/Harbor'
    if EAL.does_asset_exist(path):
        LES.load_level(path); EAS.destroy_actors([a for a in EAS.get_all_level_actors() if not isinstance(a, unreal.WorldSettings)])
    else: LES.new_level(path)
    V, Ro, Cc, Cr = unreal.Vector, unreal.Rotator, unreal.CollisionChannel, unreal.CollisionResponseType
    def spawn(cls, at=(0, 0, 0), rot=(0, 0, 0), label=None, folder=None):   # rot: pitch, yaw, roll
        a = EAS.spawn_actor_from_class(cls, V(*at), Ro(roll=rot[2], pitch=rot[0], yaw=rot[1]))
        if label: a.set_actor_label(label)
        if folder: a.set_folder_path(folder)
        return a
    for m in HARBOR:
        a = spawn(unreal.StaticMeshActor, label=m.get_name(), folder='Harbor'); c = a.static_mesh_component; c.set_static_mesh(m)
        # what you see stops bullets, plain boxes stop feet
        c.set_collision_enabled(unreal.CollisionEnabled.QUERY_ONLY); c.set_collision_response_to_all_channels(Cr.ECR_IGNORE); n = m.get_name()
        if not any(k in n for k in ('decals', 'grass', 'weed')): c.set_collision_response_to_channel(Cc.ECC_VISIBILITY, Cr.ECR_BLOCK)
        if 'plain_5_' in n: a.set_actor_location(V(0, 0, -2), False, False); c.set_cast_shadow(False)
    cube = EAL.load_asset('/Engine/BasicShapes/Cube'); W, H = MAN['size']
    for i, (x0, y0, z0, x1, y1, z1) in enumerate(MAN['boxes'] + [[-20, -2, -20, W + 20, 0, H + 20]]):
        a = spawn(unreal.StaticMeshActor, ((x0 + x1) * 50, (z0 + z1) * 50, (y0 + y1) * 50), label='Block_%03d' % i, folder='Collision'); a.tags = ['Block']; a.set_actor_scale3d(V(x1 - x0, z1 - z0, y1 - y0)); c = a.static_mesh_component; c.set_static_mesh(cube); a.set_actor_hidden_in_game(True); c.set_visibility(False); c.set_cast_shadow(False)
        c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS); c.set_collision_response_to_all_channels(Cr.ECR_BLOCK); c.set_collision_response_to_channel(Cc.ECC_VISIBILITY, Cr.ECR_IGNORE); c.set_collision_response_to_channel(Cc.ECC_CAMERA, Cr.ECR_IGNORE)
    for i, (x, y, z) in enumerate(MAN['lamps']):
        a = spawn(unreal.PointLight, (x * 100, z * 100, y * 100 - 45), label='Lamp_%03d' % i, folder='Lamps'); c = a.point_light_component; c.set_mobility(unreal.ComponentMobility.MOVABLE); roof = y > 5
        for k, v in (('intensity_units', unreal.LightUnits.LUMENS), ('intensity', 750.0 if roof else 640.0), ('attenuation_radius', 1700.0 if roof else 1300.0), ('source_radius', 22.0 if roof else 12.0), ('light_color', unreal.Color(r=255, g=238, b=214, a=255) if roof else unreal.Color(r=255, g=216, b=170, a=255)), ('cast_shadows', True), ('volumetric_scattering_intensity', 1.4)): c.set_editor_property(k, v)
    moon = spawn(unreal.DirectionalLight, (0, 0, 3000), (-38, -118, 0), 'Moon'); c = moon.light_component if hasattr(moon, 'light_component') else moon.get_component_by_class(unreal.DirectionalLightComponent); c.set_mobility(unreal.ComponentMobility.MOVABLE)
    for k, v in (('intensity', 3.2), ('light_color', unreal.Color(r=150, g=184, b=255, a=255)), ('atmosphere_sun_light', True), ('light_source_angle', 0.6), ('volumetric_scattering_intensity', 1.2)): c.set_editor_property(k, v)
    spawn(unreal.SkyAtmosphere, label='Sky'); s = spawn(unreal.SkyLight, (0, 0, 1500), label='SkyLight').get_component_by_class(unreal.SkyLightComponent); s.set_mobility(unreal.ComponentMobility.MOVABLE); s.set_editor_property('real_time_capture', True); s.set_editor_property('intensity', 4.5)
    f = spawn(unreal.ExponentialHeightFog, (0, 0, 0), label='Fog').get_component_by_class(unreal.ExponentialHeightFogComponent)
    for k, v in (('fog_density', 0.022), ('fog_height_falloff', 0.12), ('enable_volumetric_fog', True), ('volumetric_fog_scattering_distribution', 0.35), ('volumetric_fog_extinction_scale', 1.3), ('volumetric_fog_distance', 7000.0)):
        try: f.set_editor_property(k, v)
        except Exception: note('fog option ' + k)
    pp = spawn(unreal.PostProcessVolume, label='Look'); pp.set_editor_property('unbound', True); st = pp.get_editor_property('settings')
    for k, v in (('auto_exposure_min_brightness', -0.6), ('auto_exposure_max_brightness', 2.6), ('auto_exposure_bias', 0.1), ('auto_exposure_speed_up', 4.0), ('auto_exposure_speed_down', 2.5), ('bloom_intensity', 0.35), ('vignette_intensity', 0.3), ('motion_blur_amount', 0.0), ('film_grain_intensity', 0.12), ('ambient_occlusion_intensity', 0.6)):
        try: st.set_editor_property('override_' + k, True); st.set_editor_property(k, v)
        except Exception: note('look option ' + k)
    pp.set_editor_property('settings', st); n = {}
    for t, L in MAN['spawns'].items():
        for x, z in L:
            yaw = math.degrees(math.atan2(H / 2 - z, W / 2 - x)); a = spawn(unreal.PlayerStart, (x * 100, z * 100, 92), (0, yaw, 0), 'Spawn_%s_%d_%d' % (t, x, z), 'Spawns'); a.set_editor_property('player_start_tag', t); n[t] = n.get(t, 0) + 1
    note('actors %d spawns %s lamps %d' % (len(EAS.get_all_level_actors()), n, len(MAN['lamps']))); LES.save_current_level()

os.makedirs(ROOT + 'Saved', exist_ok=True)
flag = ROOT + 'Setup/rebuild_map.txt'; only = open(flag).read().split() if os.path.exists(flag) else []
if 'all' in only: only = []
def want(n): return not only or n in only
if want('textures'): textures()
if want('sounds'): sounds()
if want('materials') or want('harbor') or want('guns') or want('soldiers') or 'skins' in only: materials()
if want('harbor'): harbor()
if want('guns'): guns()
if want('soldiers'): soldiers()
elif 'clips' in only or 'skins' in only: soldiers(False)
if want('level'):
    if not HARBOR: HARBOR.extend(assets('/Game/BS/Mesh/Harbor', unreal.StaticMesh))
    level()
try: EAL.save_directory('/Game/BS', True, True)
except Exception: REP['errors'].append(traceback.format_exc())
REP['finished'] = True; json.dump(REP, open(ROOT + 'Saved/import_report.json', 'w'), indent=1)
note('ALL DONE, errors: %d' % len(REP['errors']))
unreal.SystemLibrary.quit_editor()
