"""Turns a sector built in Blender into geometry, light maps and probes.

usage: bake.py geom <sector>              evaluate, unwrap, save <sector>.npz + <sector>.json + <sector>_set.blend
       bake.py light <sector> <spp> [group...]   one light map per light group, white lights
       bake.py probe <sector> <i> <n>     panoramas of the scene at every probe (i-th of n shares)
"""
import sys
from kit import *
import time

ATLAS = dict(flat=4096, town=4096, plant=4096, outer=4096)
DENS = dict(flat=95.0, town=13.0, plant=34.0, outer=10.0)          # texels per metre before fitting
GROUPS = ('key', 'env', 'prac')


def srgb(a):
    a = np.asarray(a, np.float64)
    return np.where(a <= .04045, a / 12.92, ((a + .055) / 1.055) ** 2.4)


_avg = {}


def average(k):
    """Mean colour of a material and how much of it is there (cut-outs)."""
    from PIL import Image
    c, a = np.array([1.0, 1, 1]), 1.0
    if k['alb']:
        if k['alb'] not in _avg:
            im = Image.open(k['alb'])
            al = np.asarray(im.convert('RGBA').resize((64, 64), Image.BOX), np.float64) / 255
            _avg[k['alb']] = (srgb(al[..., :3]), al[..., 3])
        p, q = _avg[k['alb']]
        w = q[..., None] + 1e-4
        c = (p * w).sum((0, 1)) / w.sum((0, 1))
        a = float(q.mean())
    if k['opa']:
        o = np.asarray(Image.open(k['opa']).convert('L').resize((64, 64), Image.BOX), np.float64) / 255
        a = float(o.mean())
        if k['alb']:
            c = (_avg[k['alb']][0] * (o[..., None] + 1e-4)).sum((0, 1)) / (o + 1e-4).sum()
    g = c.mean()
    c = (g + (c - g) * k['sat']) * np.array(k['tint'])
    if k['metal'] and k['metal'] > .5:
        c = c * .6 + .1
    return np.clip(c, 0, .92), a


def key_of(k):
    """Two materials that look the same become one."""
    return json.dumps([k[x] for x in ('alb', 'nor', 'rgh', 'met', 'opa', 'emap', 'scale', 'rot', 'tint', 'sat', 'rm', 'ra', 'nstr', 'metal', 'emit', 'es', 'group', 'cut', 'two', 'glass', 'scroll', 'blink', 'wear')] + [k.get('orm'), k.get('shift'), bool(k.get('mul'))], sort_keys=True)


def collect():
    """Every object as plain arrays in world space."""
    dg = bpy.context.evaluated_depsgraph_get()
    canon, names, order = {}, {}, []
    objs = []
    for o in bpy.data.objects:
        if o.type not in ('MESH', 'CURVE') or 'sector' not in o:
            continue
        e = o.evaluated_get(dg)
        me = e.to_mesh()
        if me is None or not len(me.polygons):
            continue
        me.calc_loop_triangles()
        n = len(me.loop_triangles)
        tv, tl = np.empty(n * 3, np.int32), np.empty(n * 3, np.int32)
        me.loop_triangles.foreach_get('vertices', tv)
        me.loop_triangles.foreach_get('loops', tl)
        mi = np.empty(n, np.int32)
        me.loop_triangles.foreach_get('material_index', mi)
        co = np.empty(len(me.vertices) * 3, np.float32)
        me.vertices.foreach_get('co', co)
        cn = np.empty(len(me.loops) * 3, np.float32)
        me.corner_normals.foreach_get('vector', cn)
        uv = np.zeros(len(me.loops) * 2, np.float32)
        if me.uv_layers.active:
            me.uv_layers.active.uv.foreach_get('vector', uv)
        M = np.array(o.matrix_world)
        co = co.reshape(-1, 3) @ M[:3, :3].T + M[:3, 3]
        N = np.linalg.inv(M[:3, :3]).T
        cn = cn.reshape(-1, 3) @ N.T
        cn /= np.linalg.norm(cn, axis=1, keepdims=True) + 1e-12
        if np.linalg.det(M[:3, :3]) < 0:
            tv, tl = tv.reshape(-1, 3)[:, ::-1].ravel(), tl.reshape(-1, 3)[:, ::-1].ravel()
        ids = []
        for s in (o.material_slots or []):
            nm = s.material.name if s.material else None
            if nm not in REG:
                nm = 'none'
                REG.setdefault('none', dict(REG[next(iter(REG))], name='none', alb=None, nor=None, rgh=None, met=None, opa=None, emap=None, tint=[.5, .5, .5]))
            if nm not in names:
                k = key_of(REG[nm])
                if k not in canon:
                    canon[k] = len(order)
                    order.append(nm)
                names[nm] = canon[k]
            ids.append(names[nm])
        ids = np.array(ids or [0], np.int32)
        d = o.get('dens')
        size = float((co.max(0) - co.min(0)).max())
        if d is None:
            d = .55 if 'model' in o else 1.0
        objs.append(dict(name=o.name, p=co[tv].astype(np.float64), n=cn[tl], uv=uv.reshape(-1, 2)[tl], m=ids[np.clip(mi, 0, len(ids) - 1)], probe=o.get('probe', ''), part=o.get('part', ''), dens=float(d), nolm='nolm' in o, size=size))
        e.to_mesh_clear()
    return objs, [REG[n] for n in order]


def unwrapped(shapes, n=3):
    """The charts of every mesh, made by n helpers; one that no longer gets on is started again behind its last mesh."""
    import pickle, subprocess, tempfile
    d = tempfile.mkdtemp(dir=OUT)
    src = d + '/in'
    pickle.dump(shapes, open(src, 'wb'), 4)
    out = [None] * len(shapes)
    run = {}

    def start(k):
        run[k] = [subprocess.Popen([sys.executable, os.path.dirname(os.path.abspath(__file__)) + '/unwrap_part.py', src, f'{d}/{k}', str(run[k][1] if k in run else k), str(n)], stdout=subprocess.DEVNULL),
                  run[k][1] if k in run else k, time.time(), run[k][3] if k in run else 0]
    for k in range(n):
        start(k)
    while run:
        time.sleep(.5)
        for k in list(run):
            pr, nxt, last, at = run[k]
            over = pr.poll()
            if os.path.exists(f'{d}/{k}') and os.path.getsize(f'{d}/{k}') > at:
                with open(f'{d}/{k}', 'rb') as f:
                    f.seek(at)
                    while True:
                        try:
                            j, uv, w, h = pickle.load(f)
                        except (EOFError, pickle.UnpicklingError):
                            break
                        out[j] = (uv, w, h)
                        at, nxt, last = f.tell(), j + n, time.time()
                run[k] = [pr, nxt, last, at]
            if over is None and time.time() - last < 25:
                continue
            if over is None:
                pr.kill()
                pr.wait()
                os.truncate(f'{d}/{k}', at)
            if nxt < len(shapes):
                if over is None or over == 0:
                    start(k)
                else:
                    raise RuntimeError(f'unwrap helper {k} failed at {nxt}')
            else:
                del run[k]
    import shutil
    shutil.rmtree(d)
    return out


def unwrap(objs, mats, size, dens):
    """A light map rectangle for every object, then all of them on one page."""
    use = np.array([bool(k['lit'] and not k['glass'] and not k['cut'] and not k.get('mul')) for k in mats])
    jobs = []
    for i, o in enumerate(objs):
        o['lm'] = None
        if o['nolm'] or o['part']:
            continue
        t = use[o['m']]
        if t.any():
            jobs.append((i, np.repeat(t, 3)))
    area = 0
    for i, t in jobs:
        q = objs[i]['p'][t].reshape(-1, 3, 3)
        area += np.linalg.norm(np.cross(q[:, 1] - q[:, 0], q[:, 2] - q[:, 0]), axis=1).sum() / 2 * objs[i]['dens'] ** 2
    dens = min(dens, math.sqrt(size * size * .60 / max(area, 1e-6)))
    t0 = time.time()
    for attempt in range(8):
        rects, shapes = [], []
        for i, t in jobs:
            o = objs[i]
            p = o['p'][t]
            k = dens * o['dens']
            q = np.round(p * 20000).astype(np.int64)
            _, first, inv = np.unique(np.concatenate([q, np.round(o['n'][t] * 64).astype(np.int64)], 1), axis=0, return_index=True, return_inverse=True)
            inv = inv.ravel()
            V = (p[first] * k).astype(np.float32)
            I = inv.reshape(-1, 3).astype(np.uint32)
            shapes.append((V, I))
        for (i, t), (uv, w, h) in zip(jobs, unwrapped(shapes)):
            objs[i]['lm'] = (t, uv)
            rects.append((h, w, i))
        rects.sort(reverse=True)
        # shelves
        x = y = sh = 0
        pad = 1
        for h, w, i in rects:
            if x + w + pad > size:
                x, y, sh = 0, y + sh + pad, 0
            objs[i]['at'] = (x, y)
            x += w + pad
            sh = max(sh, h)
        high = max(y + sh, max(w for _, w, _ in rects)) / size
        print(f'unwrap: dens {dens:.2f}/m, {len(rects)} rects, filled {high:.2f}, {"ok" if high <= 1 else "too big"}, {time.time() - t0:.0f}s', flush=True)
        if high <= 1:
            break
        dens *= min(.97, .985 / math.sqrt(high))
    else:
        raise RuntimeError('the light map does not fit')
    for o in objs:
        lm = np.full((len(o['p']), 2), -1.0)
        if o['lm'] is not None:
            t, uv = o['lm']
            lm[t] = (uv + np.array(o['at']) + .0) / size
        o['luv'] = lm
    return dens


def geom(sector):
    import importlib
    mod = importlib.import_module(sector)
    C.reset(16, 256, 256)
    mod.build()
    if sector == 'flat':
        pass
    t0 = time.time()
    objs, mats = collect()
    print(sector, 'objects', len(objs), 'triangles', sum(len(o['m']) for o in objs), 'materials', len(mats), f'{time.time() - t0:.0f}s', flush=True)
    dens = unwrap(objs, mats, ATLAS[sector], DENS[sector])
    pn = sorted({o['probe'] for o in objs})
    qn = sorted({o['part'] for o in objs})
    cat = lambda k: np.concatenate([o[k] for o in objs])
    np.savez(f'{OUT}/{sector}.npz', p=cat('p').astype(np.float32), n=cat('n').astype(np.float32), uv=cat('uv').astype(np.float32), luv=cat('luv').astype(np.float32), m=cat('m'),
             probe=np.concatenate([np.full(len(o['m']), pn.index(o['probe']), np.int32) for o in objs]), part=np.concatenate([np.full(len(o['m']), qn.index(o['part']), np.int32) for o in objs]),
             size=np.concatenate([np.full(len(o['m']), o['size'], np.float32) for o in objs]))
    lights = []
    bpy.context.view_layer.update()
    for l in LIGHTS:
        q = {k: v for k, v in l.items() if k != 'o'}
        if 'o' in l:
            o = l['o']
            R = o.matrix_world.to_3x3()
            q['c'] = tuple(o.matrix_world.translation)
            q['power'] = o.data.energy
            if o.data.type == 'AREA':
                sx, sy = o.data.size, (o.data.size_y if o.data.shape == 'RECTANGLE' else o.data.size)
                q.update(ux=tuple(R @ Vector((sx / 2, 0, 0))), uz=tuple(R @ Vector((0, sy / 2, 0))), n=tuple(R @ Vector((0, 0, -1))))
            else:
                q['radius'] = o.data.shadow_soft_size
        lights.append(q)
    json.dump(dict(mats=mats, avg=[[list(c), a] for c, a in map(average, mats)], solids=[s for s in SOLID if s['sector'] == sector], lights=lights, probes=[p for p in PROBES if p['sector'] == sector], probe_names=pn, part_names=qn, atlas=ATLAS[sector], dens=dens),
              open(f'{OUT}/{sector}.json', 'w'))
    print('saved', f'{time.time() - t0:.0f}s', flush=True)


def scene(sector, textured=False):
    """The bake scene: one mesh for what carries a light map, one for the rest that only casts shadows."""
    d = np.load(f'{OUT}/{sector}.npz')
    J = json.load(open(f'{OUT}/{sector}.json'))
    s = C.reset(16, 256, 256)
    for g in list(bpy.context.view_layer.lightgroups):
        pass
    ms = []
    for k, (c, a) in zip(J['mats'], J['avg']):
        m = bpy.data.materials.new('b_' + k['name'])
        m.use_nodes = True
        nt = m.node_tree
        nt.nodes.clear()
        out = nt.nodes.new('ShaderNodeOutputMaterial')
        lit = k['es'] and max(k['emit']) > 0
        em = None
        if lit:
            em = nt.nodes.new('ShaderNodeEmission')
            em.inputs['Color'].default_value = (1, 1, 1, 1)
            em.inputs['Strength'].default_value = 0.0
            em.name = 'glow'
        df = nt.nodes.new('ShaderNodeBsdfDiffuse')
        df.inputs['Color'].default_value = (*c, 1)
        if textured and k['alb'] and not k['glass']:
            im = nt.nodes.new('ShaderNodeTexImage')
            im.image = bpy.data.images.load(k['alb'], check_existing=True)
            uv = nt.nodes.new('ShaderNodeUVMap')
            uv.uv_map = 'uv'
            nt.links.new(uv.outputs[0], im.inputs[0])
            mx = nt.nodes.new('ShaderNodeMix')
            mx.data_type = 'RGBA'
            mx.blend_type = 'MULTIPLY'
            mx.inputs[0].default_value = 1
            nt.links.new(im.outputs[0], mx.inputs[6])
            mx.inputs[7].default_value = (*k['tint'], 1)
            nt.links.new(mx.outputs[2], df.inputs['Color'])
        sh = df.outputs[0]
        if k['glass']:
            tr = nt.nodes.new('ShaderNodeBsdfTransparent')
            tr.inputs[0].default_value = (*k['glass'], 1)
            sh = tr.outputs[0]
        elif k['cut'] and a < .97:
            tr = nt.nodes.new('ShaderNodeBsdfTransparent')
            tl = nt.nodes.new('ShaderNodeBsdfTranslucent')
            tl.inputs[0].default_value = (*c, 1)
            m2 = nt.nodes.new('ShaderNodeMixShader')
            m2.inputs[0].default_value = .35
            nt.links.new(sh, m2.inputs[1])
            nt.links.new(tl.outputs[0], m2.inputs[2])
            m1 = nt.nodes.new('ShaderNodeMixShader')
            m1.inputs[0].default_value = a
            nt.links.new(tr.outputs[0], m1.inputs[1])
            nt.links.new(m2.outputs[0], m1.inputs[2])
            sh = m1.outputs[0]
        if em:
            ad = nt.nodes.new('ShaderNodeAddShader')
            nt.links.new(sh, ad.inputs[0])
            nt.links.new(em.outputs[0], ad.inputs[1])
            sh = ad.outputs[0]
        nt.links.new(sh, out.inputs['Surface'])
        ms.append(m)
    lit3 = d['luv'][:, 0].reshape(-1, 3).min(1) >= 0
    pn = J['part_names']
    hide = np.array([n == 'door_plant' for n in pn])[d['part']] | np.array([bool(k.get('mul')) for k in J['mats']])[d['m']]      # marks only darken what they lie on
    obs = []
    for nm, sel in (('lit', lit3), ('rest', ~lit3 & ~hide)):
        idx = np.nonzero(sel)[0]
        if not len(idx):
            obs.append(None)
            continue
        v3 = (idx[:, None] * 3 + np.arange(3)).ravel()
        me = bpy.data.meshes.new(nm)
        me.vertices.add(len(v3))
        me.vertices.foreach_set('co', d['p'][v3].ravel())
        me.loops.add(len(v3))
        me.loops.foreach_set('vertex_index', np.arange(len(v3), dtype=np.int32))
        me.polygons.add(len(idx))
        me.polygons.foreach_set('loop_start', np.arange(0, len(v3), 3, dtype=np.int32))
        for m in ms:
            me.materials.append(m)
        me.polygons.foreach_set('material_index', d['m'][idx].astype(np.int32))
        me.polygons.foreach_set('use_smooth', np.ones(len(idx), bool))
        l = me.uv_layers.new(name='lm')
        l.uv.foreach_set('vector', np.clip(d['luv'][v3], 0, 1).astype(np.float32).ravel())
        if textured:
            U = d['uv'][v3].copy()
            mk = np.repeat(d['m'][idx], 3)
            sc = np.array([k['scale'] for k in J['mats']])[mk]
            ro = np.radians(np.array([k['rot'] for k in J['mats']]))[mk]
            sf = np.array([(k.get('shift') or [0, 0]) for k in J['mats']], np.float64)[mk]
            x, y = U[:, 0] * sc, U[:, 1] * sc
            U = np.stack([x * np.cos(ro) - y * np.sin(ro) + sf[:, 0], x * np.sin(ro) + y * np.cos(ro) + sf[:, 1]], 1).astype(np.float32)
            l2 = me.uv_layers.new(name='uv')
            l2.uv.foreach_set('vector', U.ravel())
        me.update()
        me.validate()
        me.normals_split_custom_set(d['n'][v3].astype(np.float32))
        me.uv_layers['lm'].active = True
        obs.append(link(bpy.data.objects.new(nm, me)))
    # lights
    for l in J['lights']:
        if l['kind'] == 'point':
            o = C.point(l['name'], l['c'], l['power'], (1, 1, 1), l['group'], l.get('radius', .05))
        else:
            sx, sz = 2 * Vector(l['ux']).length, 2 * Vector(l['uz']).length
            p = Vector(l['c'])
            if l['kind'] == 'window':
                ld = bpy.data.lights.new(l['name'], 'AREA')
                ld.shape, ld.size, ld.size_y = 'RECTANGLE', sx, sz
                if sector == 'flat':
                    ld.cycles.is_portal = True
                    ld.energy = 1
                else:
                    ld.energy = math.pi * sx * sz * .8        # a panel as bright as the sky
                o = link(bpy.data.objects.new(l['name'], ld))
                x, n = Vector(l['ux']).normalized(), Vector(l['n']).normalized()
                z = -n
                y = z.cross(x).normalized()
                x = y.cross(z)
                R = Matrix((x, y, z)).transposed()
                o.matrix_world = Matrix.Translation(p) @ R.to_4x4()
            else:
                o = C.area(l['name'], sx, sz, l['c'], tuple(p + Vector(l['n'])), l['power'], (1, 1, 1), l['group'])
                x, n = Vector(l['ux']).normalized(), Vector(l['n']).normalized()
                z = -n
                y = z.cross(x).normalized()
                R = Matrix((x, y, z)).transposed()
                o.matrix_world = Matrix.Translation(p) @ R.to_4x4()
        o['grp'] = l['group']
        o['portal'] = int(l['kind'] == 'window' and sector == 'flat')
    # sky: white above, the ground's share below
    w = s.world
    nt = w.node_tree
    nt.nodes.clear()
    bg, ou, tc, sp, rp = (nt.nodes.new(x) for x in ('ShaderNodeBackground', 'ShaderNodeOutputWorld', 'ShaderNodeTexCoord', 'ShaderNodeSeparateXYZ', 'ShaderNodeValToRGB'))
    nt.links.new(tc.outputs['Generated'], sp.inputs[0])
    mp = nt.nodes.new('ShaderNodeMapRange')
    mp.inputs[1].default_value, mp.inputs[2].default_value = -.06, .06
    nt.links.new(sp.outputs[2], mp.inputs[0])
    nt.links.new(mp.outputs[0], rp.inputs[0])
    lo = .28 if sector == 'flat' else .10
    rp.color_ramp.elements[0].color = (lo, lo, lo, 1)
    rp.color_ramp.elements[1].color = (1, 1, 1, 1)
    nt.links.new(rp.outputs[0], bg.inputs[0])
    nt.links.new(bg.outputs[0], ou.inputs[0])
    bg.name = 'sky'
    if sector != 'plant':
        ld = bpy.data.lights.new('sun', 'SUN')
        ld.angle = math.radians(1.2)
        o = link(bpy.data.objects.new('sun', ld))
        o.rotation_euler = Vector(SUN).to_track_quat('Z', 'Y').to_euler()
        ld.energy = math.pi            # a surface facing it is as bright as under the white sky
        o['grp'], o['portal'] = ('prac' if sector in ('town', 'outer') else 'key'), 0          # in the flat no lamp uses 'key'
    return s, J, obs, ms


SUN = (-.52, -.50, .69)


def select_group(s, J, ms, g):
    for o in bpy.data.objects:
        if o.type == 'LIGHT':
            o.hide_render = not (o.get('grp') == g or (o.get('portal') and g == 'env'))
    s.world.node_tree.nodes['sky'].inputs[1].default_value = 1.0 if g == 'env' and J['probes'] and J['probes'][0]['sector'] != 'plant' else 0.0
    for k, m in zip(J['mats'], ms):
        n = m.node_tree.nodes.get('glow')
        if n:
            n.inputs['Strength'].default_value = k['es'] if k['group'] == g and not any(k['blink']) else 0.0
            c = np.array(k['emit'], float)
            n.inputs['Color'].default_value = (*([float(c.max())] * 3), 1)


def light(sector, spp, groups):
    s, J, obs, ms = scene(sector)
    n = J['atlas']
    img = bpy.data.images.new('target', n, n, float_buffer=True, alpha=True, is_data=True)
    for m in ms:
        t = m.node_tree.nodes.new('ShaderNodeTexImage')
        t.image = img
        m.node_tree.nodes.active = t
        t.select = True
    o = obs[0]
    for q in bpy.data.objects:
        q.select_set(False)
    o.select_set(True)
    bpy.context.view_layer.objects.active = o
    c = s.cycles
    c.samples = spp
    c.use_adaptive_sampling = False
    c.use_denoising = False
    c.max_bounces, c.diffuse_bounces, c.glossy_bounces, c.transparent_max_bounces = 7, 6, 0, 12
    c.sample_clamp_indirect = 4.0
    b = s.render.bake
    b.margin = 0
    b.use_clear = True
    for g in groups:
        select_group(s, J, ms, g)
        t0 = time.time()
        img.generated_color = (0, 0, 0, 0)
        pf = {'DIRECT', 'INDIRECT'}
        if (sector, g) in (('town', 'prac'), ('outer', 'prac'), ('flat', 'key')):
            pf = {'INDIRECT'}                # the sun itself is cast while playing
        bpy.ops.object.bake(type='DIFFUSE', pass_filter=pf, margin=0, use_clear=True)
        a = np.empty(n * n * 4, np.float32)
        img.pixels.foreach_get(a)
        a = a.reshape(n, n, 4)
        np.save(f'{OUT}/{sector}_{g}.npy', a[..., :4].astype(np.float16))
        print(sector, g, f'{time.time() - t0:.0f}s mean {a[..., :3][a[..., 3] > .5].mean():.4f} covered {(a[..., 3] > .5).mean():.3f}', flush=True)


def probe(sector, i, n, spp=96):
    s, J, obs, ms = scene(sector, True)
    c = s.cycles
    c.samples = spp
    c.use_adaptive_sampling = False
    c.use_denoising = False
    c.max_bounces, c.diffuse_bounces = 6, 5
    c.sample_clamp_indirect = 4.0
    cd = bpy.data.cameras.new('pano')
    cd.type = 'PANO'
    cd.panorama_type = 'EQUIRECTANGULAR'
    cam = link(bpy.data.objects.new('pano', cd))
    s.camera = cam
    cam.rotation_euler = (math.radians(90), 0, 0)
    s.render.resolution_x, s.render.resolution_y = 384, 192
    s.render.image_settings.file_format = 'OPEN_EXR'
    s.render.image_settings.color_depth = '32'
    s.render.film_transparent = True             # where the sky is seen, pack_world.py puts it in
    for o in bpy.data.objects:
        if o.type == 'LIGHT':
            o.visible_camera = sector == 'plant' and o.get('grp') == 'env'       # lamps shine by themselves while playing
    for g in GROUPS:
        select_group(s, J, ms, g)
        for k, p in enumerate(J['probes']):
            f = f'{OUT}/pr_{sector}_{k}_{g}.exr'
            if k % n != i:
                continue
            cam.location = p['at']
            s.render.filepath = f
            bpy.ops.render.render(write_still=True)
    print(sector, 'probes done', flush=True)


def solids(sector):
    """Only the colliders anew."""
    import importlib
    mod = importlib.import_module(sector)
    C.reset(16, 256, 256)
    mod.build()
    J = json.load(open(f'{OUT}/{sector}.json'))
    J['solids'] = [q for q in SOLID if q['sector'] == sector]
    json.dump(J, open(f'{OUT}/{sector}.json', 'w'))
    print(sector, 'solids', len(J['solids']), flush=True)


if __name__ == '__main__':
    cmd, sector = sys.argv[1], sys.argv[2]
    if cmd == 'solids':
        solids(sector)
    elif cmd == 'geom':
        geom(sector)
    elif cmd == 'light':
        light(sector, int(sys.argv[3]), sys.argv[4:] or GROUPS)
    elif cmd == 'probe':
        probe(sector, int(sys.argv[3]), int(sys.argv[4]))
