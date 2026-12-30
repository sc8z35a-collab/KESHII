"""Building kit of the walkable world: materials the engine can draw, geometry helpers, colliders, lights and probes.

Everything is modelled in Blender space (x right, y away, z up, metres); the game sees (x, z, -y). The world origin is the
floor of the glass house on the table at home.
"""
import bpy, bmesh, math, os, sys, json, random
import numpy as np
from mathutils import Vector, Matrix, Euler

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'blender'))
import common as C
from common import SRC, ph, acg, link, Mat

OUT = os.environ.get('KESHII_WORLD', '/tmp/claude-0/s/409333587856/scratchpad/world')
os.makedirs(OUT, exist_ok=True)

REG = {}          # material name -> what the engine needs to know
SOLID = []        # colliders: centre, 3x3 axes, half size, kind
LIGHTS = []       # name, group, shape
PROBES = []       # name, place, room box
SECTOR = ['']     # which part of the world is being built


# ------------------------------------------------------------------------------------------------ materials
def _find(src, kind, part):
    if kind == 'own':                    # the owner's pictures, see own_tex.py
        p = f'{SRC}/own/{src}/{part}.jpg'
        return p if os.path.exists(p) else None
    try:
        return ph(src, part) if kind == 'ph' else acg(src, {'diff': 'Color', 'nor': 'NormalGL', 'rough': 'Roughness', 'metal': 'Metalness', 'ao': 'AmbientOcclusion', 'op': 'Opacity', 'emit': 'Emission'}[part])
    except FileNotFoundError:
        return None


def mat(name, src=None, kind='acg', scale=1.0, tint=(1, 1, 1), bright=1.0, rm=1.0, ra=0.0, metal=None, nstr=1.0, rot=0.0, sat=1.0, emit=None, es=0.0,
        group='key', wear=None, cut=False, two=False, glass=None, res=1024, img=None, coat=0.0, lit=True, emap=False, scroll=0.0, blink=None, mul=False):
    """A surface. `src`: scanned set; `img`: path of a colour picture instead. `wear`: how it ages. `glass`: tint of a clear pane."""
    if name in REG:
        return bpy.data.materials[name]
    k = dict(name=name, scale=scale, rot=rot, tint=[t * bright for t in tint], sat=sat, rm=rm, ra=ra, nstr=nstr, metal=0.0 if metal is None else metal, emit=list(emit or (0, 0, 0)), es=es,
             group=group, wear=wear or {}, cut=cut, two=two, glass=glass, res=res, coat=coat, lit=lit, alb=None, nor=None, rgh=None, met=None, opa=None, emap=None, scroll=scroll, blink=list(blink or (0, 0, 0)), mul=mul)
    if src:
        k['alb'], k['nor'], k['rgh'] = _find(src, kind, 'diff'), _find(src, kind, 'nor'), _find(src, kind, 'rough')
        if metal is None:
            k['met'] = _find(src, kind, 'metal')
        if cut:
            k['opa'] = _find(src, kind, 'op')
        if emap:
            k['emap'] = _find(src, kind, 'emit')
    if img:
        k['alb'] = img
    REG[name] = k
    m = Mat(name)
    v = m.uv(scale, rot)
    col = tuple(k['tint'])
    if k['alb']:
        col = m.tex(k['alb'], v, True)
        if sat != 1.0:
            hs = m.n('ShaderNodeHueSaturation')
            hs.inputs['Saturation'].default_value = sat
            m.link(col, hs.inputs['Color'])
            col = hs.outputs[0]
        col = m.mix(1.0, col, tuple(k['tint']), 'MULTIPLY')
    if mul:                              # a mark: darkens what lies below
        tr = m.n('ShaderNodeBsdfTransparent')
        if k['alb']:
            m.link(col, tr.inputs[0])
        else:
            tr.inputs[0].default_value = (*col, 1)
        m.link(tr.outputs[0], m.out.inputs['Surface'])
        m.m['kit'] = name
        return m.m
    r = min(1.0, max(0.02, ra if not k['rgh'] else ra))
    if k['rgh']:
        r = m.math('ADD', m.math('MULTIPLY', m.gray(m.tex(k['rgh'], v)), rm), ra, clamp=True)
    n = m.normal_map(m.tex(k['nor'], v), nstr) if k['nor'] else None
    mt = m.gray(m.tex(k['met'], v)) if k['met'] else k['metal']
    a = 1.0
    if cut and k['opa']:
        a = m.gray(m.tex(k['opa'], v))
    if glass:
        b = m.bsdf(tuple(glass), 0.02, 0.0, None, trans=1.0, ior=1.12)
        tr = m.n('ShaderNodeBsdfTransparent')
        tr.inputs[0].default_value = (*glass, 1)
        lp = m.n('ShaderNodeLightPath')
        mx = m.n('ShaderNodeMixShader')
        gl = m.n('ShaderNodeBsdfGlossy')
        gl.inputs['Roughness'].default_value = 0.02
        fr = m.n('ShaderNodeFresnel')
        m.link(fr.outputs[0], mx.inputs[0])
        m.link(tr.outputs[0], mx.inputs[1])
        m.link(gl.outputs[0], mx.inputs[2])
        m.link(mx.outputs[0], m.out.inputs['Surface'])
    else:
        e = emit
        if emap and k['emap']:
            e = m.tex(k['emap'], v, True)
        m.bsdf(col, r, mt, n, coat=coat, emit=e, emit_strength=es, alpha=a)
    m.m['kit'] = name
    return m.m


def plain(name, col, rough=0.5, metal=0.0, **kw):
    kw.pop('coat', None)
    return mat(name, None, tint=col, ra=rough, metal=metal, **{k: v for k, v in kw.items() if k in ('emit', 'es', 'group', 'wear', 'two', 'lit')})


def glow(name, col, strength, group='key'):
    return mat(name, None, tint=(0, 0, 0), ra=0.5, emit=col, es=strength, group=group)


def pane(name, tint=(0.92, 0.96, 0.95)):
    return mat(name, None, glass=tint, tint=tint, ra=0.03)


# The factory and the pit were modelled for the path tracer. Their scripts call these; the wear becomes something the engine paints.
def _surf(name, src, kind='ph', scale=1.0, tint=(1, 1, 1), bright=1.0, rough_mul=1.0, rough_add=0.0, metal=None, nstr=1.0, rot=0.0, spec=0.5, coat=0.0, age=0.0, scratches=0.0,
          prints=0.0, sat=1.0, post=None, **wear):
    w = {a: wear.get(a, 0.0) for a in ('grime', 'rust', 'stain', 'mold', 'dust', 'seed')}
    if wear.get('stain_center') is not None:
        w['at'], w['r'] = list(wear['stain_center']), wear.get('stain_radius', 0.3)
    w['base'] = float(age) if age < 0.999 else 0.0
    return mat(name, src, kind, scale, tint, bright, rough_mul, rough_add, metal, nstr, rot, sat, wear=w, res=1024)


def _textured(name, src, scale=1.0, kind='ph', tint=(1, 1, 1), bright=1.0, rough_add=0.0, rough_mul=1.0, metal=None, nstr=1.0, rot=0.0, **kw):
    return mat(name, src, kind, scale, tint, bright, rough_mul, rough_add, metal, nstr, rot)


def _emissive(name, col, strength):
    return glow(name, col, strength, 'prac')


def patch_common():
    C.surf, C.textured, C.plain, C.emissive = _surf, _textured, plain, _emissive


# ------------------------------------------------------------------------------------------------ geometry
def room(o, name):
    """Which probe lights it."""
    o['probe'] = name
    return o


ROOM = ['']


_N = [0]


def _done(o, solid, kind, dens=None, nolm=False):
    _N[0] += 1                           # counting the scene's objects anew each time takes longer than making them
    o['sector'], o['probe'], o['order'] = SECTOR[0], ROOM[0], _N[0]
    if dens:
        o['dens'] = dens
    if nolm:
        o['nolm'] = 1
    if solid:
        collide(o, kind)
    return o


def collide(o, kind='wall', shrink=0.0):
    """The box round an object, in its own axes."""
    m = Matrix.LocRotScale(o.location, o.rotation_euler, o.scale)
    lo = Vector(o.bound_box[0])
    hi = Vector(o.bound_box[6])
    c = m @ ((lo + hi) * 0.5)
    r = m.to_3x3()
    ax = [r @ Vector(v) for v in ((1, 0, 0), (0, 1, 0), (0, 0, 1))]
    h = [(hi[i] - lo[i]) * 0.5 * ax[i].length - shrink for i in range(3)]
    SOLID.append(dict(c=tuple(c), ax=[tuple(a.normalized()) for a in ax], h=h, kind=kind, sector=SECTOR[0], name=o.name.split('.')[0]))


def block(c, size, kind='wall', yaw=0.0, name='block'):
    """A collider without a picture."""
    a = math.radians(yaw)
    SOLID.append(dict(c=tuple(c), ax=[(math.cos(a), math.sin(a), 0), (-math.sin(a), math.cos(a), 0), (0, 0, 1)], h=[s * 0.5 for s in size], kind=kind, sector=SECTOR[0], name=name))


_CUBE = np.array([(x, y, z) for x in (-.5, .5) for y in (-.5, .5) for z in (-.5, .5)])
_FACES = [(0, 1, 3, 2), (6, 7, 5, 4), (0, 4, 5, 1), (3, 7, 6, 2), (0, 2, 6, 4), (1, 5, 7, 3)]
_AXES = [(1, 2), (1, 2), (0, 2), (0, 2), (0, 1), (0, 1)]
_LOOP = np.array([v for f in _FACES for v in f])
_UA, _VA = np.array([a for a, _ in _AXES for _ in range(4)]), np.array([b for _, b in _AXES for _ in range(4)])
_OFF = {}


def _raw(name, co, faces, uv, loc, rot, m):
    me = bpy.data.meshes.new(name)
    me.from_pydata(co, [], faces)
    me.uv_layers.new(name='UVMap').data.foreach_set('uv', np.asarray(uv, np.float32).ravel())
    me.materials.append(m)
    o = link(bpy.data.objects.new(name, me))
    o.location = loc
    o.rotation_euler = [math.radians(a) for a in rot]
    return o


def box(name, size, loc, m, bevel=0.002, seg=1, rot=(0, 0, 0), solid=None, kind='wall', dens=None, uvoff=None, nolm=False):
    if bevel:
        o = C.box(name, size, loc, m, bevel, seg, rot, uvoff)
    else:                                # the plain ones by the thousand
        if uvoff is None:
            uvoff = _OFF.get(name)
            if uvoff is None:
                r = random.Random(name)
                uvoff = _OFF[name] = (r.random(), r.random())
        co = _CUBE * np.array(size)
        c = co[_LOOP]
        i = np.arange(24)
        o = _raw(name, co.tolist(), _FACES, np.stack([c[i, _UA] + uvoff[0], c[i, _VA] + uvoff[1]], 1), loc, rot, m)
    if solid is None:
        solid = sorted(size)[1] > 0.02 and max(size) > 0.03
    return _done(o, solid, kind, dens, nolm)


def cyl(name, r, h, loc, m, rot=(0, 0, 0), seg=24, bevel=0.001, r2=None, solid=False, kind='wall', dens=None):
    return _done(C.cyl(name, r, h, loc, m, rot, seg, bevel, r2), solid, kind, dens)


def tube(name, pts, r, m, seg=8, cyclic=False, bez=True, solid=False, res=4):
    o = C.tube(name, pts, r, m, seg, cyclic, bez)
    o.data.bevel_resolution = max(1, seg // 4 - 1) if seg > 4 else 0
    o.data.resolution_u = res
    return _done(o, solid, 'wall')


def quad(name, sx, sy, loc, m, rot=(0, 0, 0), sub=1, dens=None, uv=None, solid=False, kind='floor'):
    """A flat piece. uv: (u0, v0, u1, v1) of a picture spread over it instead of metres."""
    n = sub + 1
    g = [(i / sub - .5, j / sub - .5) for j in range(n) for i in range(n)]
    F = [(j * n + i, j * n + i + 1, (j + 1) * n + i + 1, (j + 1) * n + i) for j in range(sub) for i in range(sub)]
    c = np.array(g)[np.array(F).ravel()]
    t = c * np.array((sx, sy)) if not uv else np.array(uv[:2]) + (c + .5) * (np.array(uv[2:]) - np.array(uv[:2]))
    return _done(_raw(name, [(x * sx, y * sy, 0.0) for x, y in g], F, t, loc, rot, m), solid, kind, dens)


def mesh(name, verts, faces, m, uvs=None, smooth=None, solid=False, kind='wall', dens=None, nolm=False, mats=None):
    """Raw geometry; uvs per corner in face order, else projected in metres."""
    me = bpy.data.meshes.new(name)
    me.from_pydata([tuple(v) for v in verts], [], [tuple(f) for f in faces])
    for x in (mats or [m]):
        me.materials.append(x)
    o = link(bpy.data.objects.new(name, me))
    if uvs is not None:
        me.uv_layers.new(name='UVMap').data.foreach_set('uv', np.asarray(uvs, np.float32).ravel())
    else:
        C.box_uv(o)
    if smooth is not None:
        for p in me.polygons:
            p.use_smooth = True
        me.set_sharp_from_angle(angle=math.radians(smooth))
    return _done(o, solid, kind, dens, nolm)


def lathe(name, prof, loc, m, seg=32, smooth=40, solid=False, rot=(0, 0, 0)):
    """Turned shape: prof is [(radius, height)...] from bottom to top."""
    V, F, U = [], [], []
    n = len(prof)
    for i in range(seg):
        a = 2 * math.pi * i / seg
        V += [(r * math.cos(a), r * math.sin(a), z) for r, z in prof]
    s = [0]
    for (a, b), (c, d) in zip(prof, prof[1:]):
        s.append(s[-1] + math.hypot(c - a, d - b))
    R = max(r for r, _ in prof)
    for i in range(seg):
        j = (i + 1) % seg
        for k in range(n - 1):
            if prof[k][0] < 1e-6 and prof[k + 1][0] < 1e-6:
                continue
            F.append((i * n + k, j * n + k, j * n + k + 1, i * n + k + 1))
            u0, u1 = i / seg * 2 * math.pi * R, (i + 1) / seg * 2 * math.pi * R
            U += [(u0, s[k]), (u1, s[k]), (u1, s[k + 1]), (u0, s[k + 1])]
    o = mesh(name, V, F, m, U, smooth)
    o.location, o.rotation_euler = loc, [math.radians(a) for a in rot]
    if solid:
        collide(o, solid if isinstance(solid, str) else 'wall')
    return o


def soft(name, size, loc, m, r=0.05, puff=0.0, rot=(0, 0, 0), sub=3, solid=True, kind='soft', wrinkle=0.0, seed=1):
    """A cushion: a rounded, slightly blown up box with creases."""
    n = [max(2, min(14, int(s / 0.06))) for s in size]
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.subdivide_edges(bm, edges=bm.edges[:], cuts=5 if sub > 2 else 3, use_grid_fill=True)
    rnd = np.random.default_rng(abs(seed))
    ph_ = rnd.uniform(0, 6.28, 8)
    h = Vector([s * 0.5 for s in size])
    for v in bm.verts:
        p = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
        q = Vector([max(-h[i] + r, min(h[i] - r, p[i])) for i in range(3)])
        d = p - q
        if d.length > 1e-9:
            p = q + d.normalized() * r
        k = (1 - (2 * p.x / size[0]) ** 2) * (1 - (2 * p.y / size[1]) ** 2)
        p.z += math.copysign(puff * max(0, k), p.z)
        if wrinkle:
            p.z += wrinkle * math.sin(p.x * 31 + ph_[0] + 2 * math.sin(p.y * 13 + ph_[1])) * math.sin(p.y * 23 + ph_[2])
        v.co = p
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(m)
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(name, me))
    C.box_uv(o, (random.random(), random.random()))
    o.location, o.rotation_euler = loc, [math.radians(a) for a in rot]
    return _done(o, solid, kind)


def cloth(name, x0, x1, y, z0, z1, m, folds=9, depth=0.045, axis='x', rows=5, seed=0):
    """A hanging curtain along x (or y)."""
    n = folds * 8
    rnd = random.Random(seed)
    a0, a1 = rnd.uniform(0, 6), rnd.uniform(0, 6)
    V, F, U = [], [], []
    for k in range(rows + 1):
        z = z0 + (z1 - z0) * k / rows
        for i in range(n + 1):
            t = i / n
            d = math.sin(t * folds * 2 * math.pi + a0 + 0.5 * math.sin(k * 0.6 + t * 5)) * depth * (1.0 - 0.45 * k / rows)
            x = x0 + (x1 - x0) * t + 0.012 * math.sin(k * 1.1 + i + a1)
            V.append((x, y + d, z) if axis == 'x' else (y + d, x, z))
    w = abs(x1 - x0) * 1.7
    for k in range(rows):
        for i in range(n):
            a = k * (n + 1) + i
            F.append((a, a + 1, a + n + 2, a + n + 1))
            U += [(i / n * w, (z1 - z0) * k / rows), ((i + 1) / n * w, (z1 - z0) * k / rows), ((i + 1) / n * w, (z1 - z0) * (k + 1) / rows), (i / n * w, (z1 - z0) * (k + 1) / rows)]
    return mesh(name, V, F, m, U, 80)


_LIB = {}


def _load(name, only, pick, skip, tris, res):
    """Imports a scanned object once, thinned; later copies share its meshes."""
    key = (name, only, pick, tuple(skip or ()), tris)
    if key in _LIB:
        return _LIB[key]
    old = set(bpy.data.objects)
    root, ms = C.model(name, (0, 0, 0), (0, 0, 0), 1.0, only, pick)
    ms = [o for o in ms if not o.name.startswith('Icosphere') and (not skip or not any(s.lower() in o.name.lower() for s in skip))]      # the importer draws bones as balls
    lo, hi = C.bounds(ms)
    total = sum(sum(len(p.vertices) - 2 for p in o.data.polygons) for o in ms)
    for o in ms:
        for s in o.material_slots:
            _gltf(s.material, name, res)
        if total > tris:
            d = o.modifiers.new('dec', 'DECIMATE')
            d.ratio = tris / total
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    out = []
    for o in ms:
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), depsgraph=dg)
        me.transform(o.matrix_world)
        me.name = 'lib_' + name
        out.append(me)
    for o in list(bpy.data.objects):
        if o not in old:
            bpy.data.objects.remove(o, do_unlink=True)
    _LIB[key] = (out, lo, hi)
    return _LIB[key]


def model(name, loc, rot=(0, 0, 0), scale=1.0, tris=4000, only=None, pick=None, solid=True, kind='wall', ground=True, dens=None, res=512, boxes=None, skip=None):
    """A scanned object, thinned to about `tris` triangles, standing on `loc`."""
    data, lo, hi = _load(name, only, pick, skip, tris, res)
    root = link(bpy.data.objects.new(name + '_root', None))
    ms = []
    for me in data:
        o = link(bpy.data.objects.new(name, me))
        o.parent = root
        _done(o, False, kind, dens)
        o['model'] = name
        ms.append(o)
    off = Vector(((lo.x + hi.x) * 0.5, (lo.y + hi.y) * 0.5, lo.z)) if ground else Vector((0, 0, 0))
    root.location = Vector(loc) - Euler([math.radians(a) for a in rot]).to_matrix() @ (off * scale)
    root.rotation_euler = [math.radians(a) for a in rot]
    root.scale = (scale,) * 3
    if solid:
        R = Euler([math.radians(a) for a in rot]).to_matrix()
        for b in (boxes or [(0, 0, 0, 1, 1, 1)]):      # in shares of the bounding box: x0 y0 z0 x1 y1 z1
            c = Vector([lo[i] + (hi[i] - lo[i]) * (b[i] + b[i + 3]) * 0.5 for i in range(3)])
            h = [(hi[i] - lo[i]) * (b[i + 3] - b[i]) * 0.5 * scale for i in range(3)]
            SOLID.append(dict(c=tuple(root.location + R @ (c * scale)), ax=[tuple(R @ Vector(a)) for a in ((1, 0, 0), (0, 1, 0), (0, 0, 1))], h=h, kind=kind, sector=SECTOR[0], name=name))
    return root, ms


def _gltf(m, name, res):
    """Reads the pictures of an imported material into the registry."""
    if m is None or m.name in REG:
        return
    k = dict(name=m.name, scale=1.0, rot=0.0, tint=[1, 1, 1], sat=1.0, rm=1.0, ra=0.0, nstr=1.0, metal=0.0, emit=[0, 0, 0], es=0.0, group='key', wear={}, cut=False, two=False, glass=None, res=res, coat=0.0,
             lit=True, alb=None, nor=None, rgh=None, met=None, opa=None, emap=None, scroll=0.0, orm=None, blink=[0, 0, 0])
    d = f'{SRC}/mdl/{name}/{name}.gltf'
    j = json.load(open(d))
    base = m.name.split('.')[0]
    g = next((x for x in j.get('materials', []) if x['name'] == m.name), None) or next((x for x in j.get('materials', []) if x['name'].split('.')[0] == base), j['materials'][0])
    uri = lambda t: os.path.join(os.path.dirname(d), j['images'][j['textures'][t['index']]['source']]['uri'].replace('%20', ' '))
    p = g.get('pbrMetallicRoughness', {})
    if 'baseColorTexture' in p:
        k['alb'] = uri(p['baseColorTexture'])
    if 'baseColorFactor' in p:
        k['tint'] = p['baseColorFactor'][:3]
    if 'metallicRoughnessTexture' in p:
        k['orm'] = uri(p['metallicRoughnessTexture'])
    else:
        k['ra'], k['metal'], k['rm'] = p.get('roughnessFactor', 0.5), p.get('metallicFactor', 0.0), 0.0
    if 'normalTexture' in g:
        k['nor'] = uri(g['normalTexture'])
    if g.get('alphaMode', 'OPAQUE') != 'OPAQUE':
        k['cut'] = 'glass' not in base.lower()
        if not k['cut']:
            k['glass'] = [0.9, 0.95, 0.95]
    k['two'] = bool(g.get('doubleSided'))
    REG[m.name] = k


# ------------------------------------------------------------------------------------------------ light and places
def lamp(name, sx, sy, loc, target, power, col, group='key', real=True):
    """A rectangular light for the bake; `real`: the engine also lights moving things with it."""
    o = C.area(name, sx, sy, loc, target, power, (1, 1, 1), group)
    if real:
        LIGHTS.append(dict(kind='rect', name=name, o=o, group=group, col=col, sector=SECTOR[0], probe=ROOM[0]))
    o['sector'] = SECTOR[0]
    return o


def bulb(name, loc, power, col, group='key', radius=0.04, real=True):
    o = C.point(name, loc, power, (1, 1, 1), group, radius)
    if real:
        LIGHTS.append(dict(kind='point', name=name, o=o, group=group, col=col, sector=SECTOR[0], probe=ROOM[0]))
    o['sector'] = SECTOR[0]
    return o


def probe(name, loc, lo, hi):
    """A place from which reflections and ambient light are taken; lo..hi is the box of the room."""
    PROBES.append(dict(name=name, at=tuple(loc), lo=tuple(lo), hi=tuple(hi), sector=SECTOR[0]))


# ------------------------------------------------------------------------------------------------ walls with holes
def wall(name, a, b, z0, z1, th, m_in, m_out=None, holes=(), kind='wall', dens=None, edge=None):
    """An upright wall from a to b (its middle line). holes: (along0, along1, low, high). Left side of a->b gets m_in."""
    a, b = Vector((*a, 0)), Vector((*b, 0))
    d = b - a
    L = d.length
    d.normalize()
    n = Vector((-d.y, d.x, 0))
    xs = sorted({0.0, L, *[h[0] for h in holes], *[h[1] for h in holes]})
    zs = sorted({z0, z1, *[h[2] for h in holes], *[h[3] for h in holes]})
    full = [[not any(h[0] - 1e-6 <= (x0 + x1) / 2 <= h[1] + 1e-6 and h[2] - 1e-6 <= (q0 + q1) / 2 <= h[3] + 1e-6 for h in holes) for q0, q1 in zip(zs, zs[1:])] for x0, x1 in zip(xs, xs[1:])]
    V, F, U, S = [], [], [], []
    m_out = m_out or m_in
    edge = edge or m_in
    ms = [m_in, m_out, edge]

    def face(p, uv, slot):
        i = len(V)
        V.extend(p)
        F.append(tuple(range(i, i + 4)))
        U.extend(uv)
        S.append(slot)
    P = lambda x, z, s: a + d * x + n * (th / 2 * s) + Vector((0, 0, z))
    for i, (x0, x1) in enumerate(zip(xs, xs[1:])):
        for j, (q0, q1) in enumerate(zip(zs, zs[1:])):
            if not full[i][j]:
                continue
            face([P(x1, q0, 1), P(x0, q0, 1), P(x0, q1, 1), P(x1, q1, 1)], [(-x1, q0), (-x0, q0), (-x0, q1), (-x1, q1)], 0)
            face([P(x0, q0, -1), P(x1, q0, -1), P(x1, q1, -1), P(x0, q1, -1)], [(x0, q0), (x1, q0), (x1, q1), (x0, q1)], 1)
            nb = lambda u, w: 0 <= u < len(full) and 0 <= w < len(zs) - 1 and full[u][w]
            if not nb(i - 1, j):
                face([P(x0, q0, 1), P(x0, q0, -1), P(x0, q1, -1), P(x0, q1, 1)], [(0, q0), (th, q0), (th, q1), (0, q1)], 2)
            if not nb(i + 1, j):
                face([P(x1, q0, -1), P(x1, q0, 1), P(x1, q1, 1), P(x1, q1, -1)], [(0, q0), (th, q0), (th, q1), (0, q1)], 2)
            if not nb(i, j + 1):
                face([P(x0, q1, 1), P(x0, q1, -1), P(x1, q1, -1), P(x1, q1, 1)], [(x0, 0), (x0, th), (x1, th), (x1, 0)], 2)
            if not nb(i, j - 1):
                face([P(x0, q0, -1), P(x0, q0, 1), P(x1, q0, 1), P(x1, q0, -1)], [(x0, 0), (x0, th), (x1, th), (x1, 0)], 2)
    o = mesh(name, V, F, None, U, None, False, kind, dens, mats=ms)
    for p, s in zip(o.data.polygons, S):
        p.material_index = s
    # colliders: whole columns first, then what is left over and under the holes
    ang = math.degrees(math.atan2(d.y, d.x))
    for i, (x0, x1) in enumerate(zip(xs, xs[1:])):
        j = 0
        while j < len(zs) - 1:
            if not full[i][j]:
                j += 1
                continue
            e = j
            while e + 1 < len(zs) - 1 and full[i][e + 1]:
                e += 1
            q = a + d * ((x0 + x1) / 2)
            block((q.x, q.y, (zs[j] + zs[e + 1]) / 2), (x1 - x0, th, zs[e + 1] - zs[j]), kind, ang, name)
            j = e + 1
    return o


def skirting(a, b, z, m, h=0.06, t=0.008, holes=()):
    """Skirting board on the left side of a->b."""
    a, b = Vector((*a, 0)), Vector((*b, 0))
    d = b - a
    L = d.length
    d.normalize()
    n = Vector((-d.y, d.x, 0))
    x = 0.0
    for h0, h1 in sorted(holes) + [(L, L)]:
        if h0 - x > 0.02:
            c = a + d * ((x + h0) / 2) + n * (t / 2)
            box('skirt', (h0 - x, t, h), (c.x, c.y, z + h / 2), m, 0.0015, 1, (0, 0, math.degrees(math.atan2(d.y, d.x))), solid=False)
        x = h1


def frame(name, a, b, z0, z1, m, w=0.03, depth=0.12, sill=False, off=0.0):
    """Casing round an opening from a to b."""
    a, b = Vector((*a, 0)), Vector((*b, 0))
    d = (b - a)
    L = d.length
    d.normalize()
    ang = math.degrees(math.atan2(d.y, d.x))
    n = Vector((-d.y, d.x, 0)) * off
    for s, p in ((-1, a), (1, b)):
        c = p + d * (-s * w / 2) + n
        box(name, (w, depth, z1 - z0), (c.x, c.y, (z0 + z1) / 2), m, 0.002, 1, (0, 0, ang), solid=False)
    c = (a + b) / 2 + n
    box(name, (L, depth, w), (c.x, c.y, z1 - w / 2), m, 0.002, 1, (0, 0, ang), solid=False)
    if sill:
        box(name, (L, depth, w), (c.x, c.y, z0 + w / 2), m, 0.002, 1, (0, 0, ang), solid=False)


def sash(name, a, b, z0, z1, m, g, n=2, w=0.045, t=0.03, bars=0, solid=True, gap=0.0, off=0.0):
    """Sliding window: n panes with frames, each on its own rail."""
    a, b = Vector((*a, 0)), Vector((*b, 0))
    d = b - a
    L = d.length
    d.normalize()
    q = Vector((-d.y, d.x, 0))
    ang = math.degrees(math.atan2(d.y, d.x))
    pw = L / n + w * 0.5
    for i in range(n):
        x = (i + 0.5) * L / n
        x = max(pw / 2, min(L - pw / 2, x))
        c = a + d * x + q * ((i % 2 - 0.5) * (t + 0.006) + off)
        for s in (-1, 1):
            e = c + d * (s * (pw - w) / 2)
            box(name, (w, t, z1 - z0), (e.x, e.y, (z0 + z1) / 2), m, 0.0025, 1, (0, 0, ang), solid=False)
        for z in (z0 + w / 2, z1 - w / 2):
            box(name, (pw - 2 * w, t, w), (c.x, c.y, z), m, 0.0025, 1, (0, 0, ang), solid=False)
        for k in range(bars):
            z = z0 + (z1 - z0) * (k + 1) / (bars + 1)
            box(name, (pw - 2 * w, t * 0.8, 0.02), (c.x, c.y, z), m, 0.002, 1, (0, 0, ang), solid=False)
        box(name + '_glass', (pw - 2 * w + 0.01, 0.005, z1 - z0 - 2 * w + 0.01), (c.x, c.y, (z0 + z1) / 2), g, 0, 1, (0, 0, ang), solid=False)
    if solid:
        c = (a + b) / 2
        block((c.x, c.y, (z0 + z1) / 2), (L, 0.06, z1 - z0), 'glass', ang, name)


def picture(path, w, h, fn):
    """Draws a picture with PIL once; fn(draw, image)."""
    if not os.path.exists(path):
        from PIL import Image, ImageDraw
        im = Image.new('RGB', (w, h))
        fn(ImageDraw.Draw(im), im)
        im.save(path)
    return path
