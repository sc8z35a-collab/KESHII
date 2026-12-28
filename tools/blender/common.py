"""Shared helpers for the path-traced environments.

Blender space: x right, y away from the viewer, z up (metres).
Game space:    x right, y up, z towards the viewer  ->  game = (bx, bz, -by)
"""
import bpy, bmesh, math, os, json, random
import numpy as np
from mathutils import Vector, Matrix, Euler

SRC = os.environ.get('KESHII_SRC', '/tmp/claude-0/s/409333587856/scratchpad/assets_src')
OUT = os.environ.get('KESHII_OUT', '/tmp/claude-0/s/409333587856/scratchpad/render')
os.makedirs(OUT, exist_ok=True)


# ---------------------------------------------------------------- scene setup
def reset(samples=64, w=960, h=406, groups=('key', 'env', 'prac')):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    try:
        bpy.ops.preferences.addon_enable(module='io_scene_gltf2')
    except Exception:
        pass
    s = bpy.context.scene
    s.render.engine = 'CYCLES'
    c = s.cycles
    c.device = 'CPU'
    c.samples = samples
    c.use_adaptive_sampling = True
    c.adaptive_threshold = 0.02
    c.use_denoising = True
    c.denoiser = 'OPENIMAGEDENOISE'
    c.max_bounces = 8
    c.diffuse_bounces = 5
    c.glossy_bounces = 4
    c.transmission_bounces = 4
    c.sample_clamp_indirect = 6.0
    c.sample_clamp_direct = 0.0
    c.blur_glossy = 0.6
    c.caustics_reflective = False
    c.caustics_refractive = False
    s.render.resolution_x, s.render.resolution_y = w, h
    s.render.resolution_percentage = 100
    s.render.use_persistent_data = True
    s.view_settings.view_transform = 'AgX'
    s.view_settings.look = 'None'
    s.world = bpy.data.worlds.new('world')
    s.world.use_nodes = True
    vl = bpy.context.view_layer
    for g in groups:
        vl.lightgroups.add(name=g)
    return s


def world_hdri(path, strength=1.0, rot=0.0, group='env', tint=(1, 1, 1), cam=None, cam_tint=None):
    """cam: separate brightness for what the camera sees directly (background plate) versus what lights the set."""
    w = bpy.context.scene.world
    nt = w.node_tree
    nt.nodes.clear()
    tc = nt.nodes.new('ShaderNodeTexCoord')
    mp = nt.nodes.new('ShaderNodeMapping')
    mp.inputs['Rotation'].default_value[2] = math.radians(rot)
    im = nt.nodes.new('ShaderNodeTexEnvironment')
    im.image = bpy.data.images.load(path, check_existing=True)
    nt.links.new(tc.outputs['Generated'], mp.inputs['Vector'])
    nt.links.new(mp.outputs['Vector'], im.inputs['Vector'])

    def bg(st, ti):
        mul = nt.nodes.new('ShaderNodeVectorMath')
        mul.operation = 'MULTIPLY'
        mul.inputs[1].default_value = ti
        nt.links.new(im.outputs['Color'], mul.inputs[0])
        n = nt.nodes.new('ShaderNodeBackground')
        n.inputs['Strength'].default_value = st
        nt.links.new(mul.outputs[0], n.inputs['Color'])
        return n
    out = nt.nodes.new('ShaderNodeOutputWorld')
    lit = bg(strength, tint)
    if cam is None:
        nt.links.new(lit.outputs[0], out.inputs['Surface'])
    else:
        seen = bg(cam, cam_tint or tint)
        lp = nt.nodes.new('ShaderNodeLightPath')
        mx = nt.nodes.new('ShaderNodeMixShader')
        nt.links.new(lp.outputs['Is Camera Ray'], mx.inputs[0])
        nt.links.new(lit.outputs[0], mx.inputs[1])
        nt.links.new(seen.outputs[0], mx.inputs[2])
        nt.links.new(mx.outputs[0], out.inputs['Surface'])
    w.lightgroup = group


def world_color(col, strength=1.0, group='env'):
    w = bpy.context.scene.world
    nt = w.node_tree
    nt.nodes.clear()
    bg = nt.nodes.new('ShaderNodeBackground')
    bg.inputs['Color'].default_value = (*col, 1)
    bg.inputs['Strength'].default_value = strength
    out = nt.nodes.new('ShaderNodeOutputWorld')
    nt.links.new(bg.outputs[0], out.inputs['Surface'])
    w.lightgroup = group


# ---------------------------------------------------------------- materials
class Mat:
    """Tiny node-graph builder so scene scripts stay readable."""

    def __init__(self, name):
        self.m = bpy.data.materials.new(name)
        self.m.use_nodes = True
        self.nt = self.m.node_tree
        self.nt.nodes.clear()
        self.out = self.n('ShaderNodeOutputMaterial')

    def n(self, kind, **kw):
        nd = self.nt.nodes.new(kind)
        for k, v in kw.items():
            if hasattr(nd, k):
                setattr(nd, k, v)
        return nd

    def link(self, a, b):
        self.nt.links.new(a, b)

    def val(self, sock, v):
        if hasattr(v, 'is_output') or isinstance(v, bpy.types.NodeSocket):
            self.link(v, sock)
        elif isinstance(v, (tuple, list)) and len(v) == 3 and len(getattr(sock, 'default_value', [0] * 3)) == 4:
            sock.default_value = (*v, 1)
        else:
            sock.default_value = v

    # textures -----------------------------------------------------------
    def uv(self, scale=1.0, rot=0.0, off=(0, 0, 0), world=False):
        tc = self.n('ShaderNodeTexCoord')
        mp = self.n('ShaderNodeMapping')
        mp.inputs['Scale'].default_value = (scale, scale, scale) if not isinstance(scale, (tuple, list)) else scale
        mp.inputs['Rotation'].default_value[2] = math.radians(rot)
        mp.inputs['Location'].default_value = off
        self.link(tc.outputs['Object' if world else 'UV'], mp.inputs['Vector'])
        return mp.outputs['Vector']

    def tex(self, path, vec, color=False, box=False):
        im = self.n('ShaderNodeTexImage')
        im.image = bpy.data.images.load(path, check_existing=True)
        im.image.colorspace_settings.name = 'sRGB' if color else 'Non-Color'
        im.interpolation = 'Cubic' if False else 'Linear'
        if box:
            im.projection = 'BOX'
            im.projection_blend = 0.2
        self.link(vec, im.inputs['Vector'])
        return im.outputs['Color']

    def noise(self, vec=None, scale=5.0, detail=6.0, rough=0.55, dist=0.0):
        nd = self.n('ShaderNodeTexNoise')
        nd.inputs['Scale'].default_value = scale
        nd.inputs['Detail'].default_value = detail
        nd.inputs['Roughness'].default_value = rough
        nd.inputs['Distortion'].default_value = dist
        if vec is None:
            vec = self.n('ShaderNodeTexCoord').outputs['Object']
        self.link(vec, nd.inputs['Vector'])
        return nd.outputs[0]

    # math ----------------------------------------------------------------
    def math(self, op, a, b=0.0, c=None, clamp=False):
        nd = self.n('ShaderNodeMath', operation=op, use_clamp=clamp)
        self.val(nd.inputs[0], a)
        self.val(nd.inputs[1], b)
        if c is not None:
            self.val(nd.inputs[2], c)
        return nd.outputs[0]

    def ramp(self, f, lo, hi, a=0.0, b=1.0):
        nd = self.n('ShaderNodeMapRange')
        nd.interpolation_type = 'SMOOTHSTEP'
        nd.clamp = True
        self.val(nd.inputs[0], f)
        nd.inputs[1].default_value = lo
        nd.inputs[2].default_value = hi
        nd.inputs[3].default_value = a
        nd.inputs[4].default_value = b
        return nd.outputs[0]

    def mix(self, f, a, b, mode='MIX'):
        nd = self.n('ShaderNodeMix')
        nd.data_type = 'RGBA'
        nd.blend_type = mode
        nd.clamp_factor = True
        ins = {}
        for s in nd.inputs:
            ins.setdefault(s.name, []).append(s)
        fac = [s for s in nd.inputs if s.name == 'Factor' and s.type == 'VALUE'][0]
        ca = [s for s in nd.inputs if s.name == 'A' and s.type == 'RGBA'][0]
        cb = [s for s in nd.inputs if s.name == 'B' and s.type == 'RGBA'][0]
        self.val(fac, f)
        self.val(ca, a if not isinstance(a, (tuple, list)) else (*a[:3], 1))
        self.val(cb, b if not isinstance(b, (tuple, list)) else (*b[:3], 1))
        return [s for s in nd.outputs if s.type == 'RGBA'][0]

    def mixf(self, f, a, b):
        nd = self.n('ShaderNodeMix')
        nd.data_type = 'FLOAT'
        fac = [s for s in nd.inputs if s.name == 'Factor' and s.type == 'VALUE'][0]
        ca = [s for s in nd.inputs if s.name == 'A' and s.type == 'VALUE'][0]
        cb = [s for s in nd.inputs if s.name == 'B' and s.type == 'VALUE'][0]
        self.val(fac, f)
        self.val(ca, a)
        self.val(cb, b)
        return [s for s in nd.outputs if s.type == 'VALUE'][0]

    def gray(self, col):
        nd = self.n('ShaderNodeRGBToBW')
        self.link(col, nd.inputs[0])
        return nd.outputs[0]

    def normal_map(self, col, strength=1.0):
        nd = self.n('ShaderNodeNormalMap')
        nd.inputs['Strength'].default_value = strength
        self.link(col, nd.inputs['Color'])
        return nd.outputs[0]

    def bump(self, h, dist=0.001, strength=1.0, normal=None):
        nd = self.n('ShaderNodeBump')
        nd.inputs['Distance'].default_value = dist
        nd.inputs['Strength'].default_value = strength
        self.val(nd.inputs['Height'], h)
        if normal is not None:
            self.link(normal, nd.inputs['Normal'])
        return nd.outputs[0]

    def ao(self, dist=0.05, inside=False):
        nd = self.n('ShaderNodeAmbientOcclusion')
        nd.samples = 6
        nd.inside = inside
        nd.inputs['Distance'].default_value = dist
        return nd.outputs['AO']

    def up(self):
        g = self.n('ShaderNodeNewGeometry')
        s = self.n('ShaderNodeSeparateXYZ')
        self.link(g.outputs['Normal'], s.inputs[0])
        return s.outputs[2]

    def pos(self):
        g = self.n('ShaderNodeNewGeometry')
        s = self.n('ShaderNodeSeparateXYZ')
        self.link(g.outputs['Position'], s.inputs[0])
        return s.outputs

    # surfaces ------------------------------------------------------------
    def bsdf(self, base=(0.8, 0.8, 0.8), rough=0.5, metal=0.0, normal=None, spec=0.5, sss=0.0, coat=0.0,
             coat_rough=0.1, emit=None, emit_strength=0.0, trans=0.0, ior=1.45, alpha=1.0, finish=True):
        b = self.n('ShaderNodeBsdfPrincipled')
        self.val(b.inputs['Base Color'], base)
        self.val(b.inputs['Roughness'], rough)
        self.val(b.inputs['Metallic'], metal)
        self.val(b.inputs['IOR'], ior)
        if 'Specular IOR Level' in b.inputs:
            self.val(b.inputs['Specular IOR Level'], spec)
        if normal is not None:
            self.link(normal, b.inputs['Normal'])
        if sss:
            self.val(b.inputs['Subsurface Weight'], sss)
        if coat:
            self.val(b.inputs['Coat Weight'], coat)
            self.val(b.inputs['Coat Roughness'], coat_rough)
        if emit is not None:
            self.val(b.inputs['Emission Color'], emit)
            self.val(b.inputs['Emission Strength'], emit_strength)
        if trans:
            self.val(b.inputs['Transmission Weight'], trans)
        if not (isinstance(alpha, float) and alpha == 1.0):
            self.val(b.inputs['Alpha'], alpha)
        if finish:
            self.link(b.outputs[0], self.out.inputs['Surface'])
        return b.outputs[0]


def ph(name, part):
    d = f'{SRC}/tex/{name}'
    for e in ('jpg', 'png'):
        if os.path.exists(f'{d}/{part}.{e}'):
            return f'{d}/{part}.{e}'
    raise FileNotFoundError(f'{d}/{part}')


def acg(name, part):
    d = f'{SRC}/acg/{name}'
    for f in sorted(os.listdir(d)):
        if part.lower() in f.lower() and f.lower().endswith(('.jpg', '.png')):
            return f'{d}/{f}'
    raise FileNotFoundError(f'{d} {part}')


def textured(name, src, scale=1.0, kind='ph', tint=(1, 1, 1), bright=1.0, rough_add=0.0, rough_mul=1.0, metal=None,
             nstr=1.0, dust=0.0, dust_col=(0.32, 0.29, 0.25), grime=0.0, grime_col=(0.05, 0.04, 0.03),
             rust=0.0, rust_src='rusty_metal_05', leak=0.0, rot=0.0, spec=0.5, coat=0.0):
    """PBR set + optional dust on top faces, grime in crevices, rust creeping from edges, leak streaks."""
    m = Mat(name)
    v = m.uv(scale, rot)
    f = (lambda p: ph(src, p)) if kind == 'ph' else (lambda p: acg(src, {'diff': 'Color', 'nor': 'NormalGL', 'rough': 'Roughness',
                                                                          'metal': 'Metalness', 'disp': 'Displacement'}[p]))
    col = m.tex(f('diff'), v, True)
    if tint != (1, 1, 1) or bright != 1.0:
        col = m.mix(1.0, col, tuple(t * bright for t in tint), 'MULTIPLY')
    try:
        r = m.gray(m.tex(f('rough'), v))
    except FileNotFoundError:
        r = 0.5
    r = m.math('ADD', m.math('MULTIPLY', r, rough_mul), rough_add, clamp=True)
    try:
        n = m.normal_map(m.tex(f('nor'), v), nstr)
    except FileNotFoundError:
        n = None
    if metal is None:
        try:
            mt = m.gray(m.tex(f('metal'), v))
        except FileNotFoundError:
            mt = 0.0
    else:
        mt = metal
    if rust > 0:
        v2 = m.uv(scale * 1.3, rot + 37)
        rc = m.tex(ph(rust_src, 'diff'), v2, True)
        rr = m.gray(m.tex(ph(rust_src, 'rough'), v2))
        nz = m.noise(scale=9.0, detail=9, rough=0.62)
        a = m.math('SUBTRACT', 1.0, m.ao(0.03))
        mask = m.ramp(m.math('ADD', nz, m.math('MULTIPLY', a, 0.35)), 0.78 - 0.42 * rust, 0.92 - 0.42 * rust)
        col = m.mix(mask, col, rc)
        r = m.mixf(mask, r, rr)
        mt = m.mixf(mask, mt, 0.0)
    if leak > 0:
        lk = m.gray(m.tex(acg('Leaking012A', 'Opacity'), m.uv(scale * 0.7, 0)))
        col = m.mix(m.math('MULTIPLY', lk, leak), col, (0.09, 0.05, 0.025))
    if grime > 0:
        a = m.math('SUBTRACT', 1.0, m.ao(0.04))
        nz = m.noise(scale=22.0, detail=7)
        g = m.math('MULTIPLY', m.ramp(m.math('ADD', a, m.math('MULTIPLY', nz, 0.45)), 0.35, 0.95), grime)
        col = m.mix(g, col, grime_col)
        r = m.mixf(m.math('MULTIPLY', g, 0.6), r, 0.75)
    if dust > 0:
        nz = m.noise(scale=30.0, detail=8, rough=0.65)
        d = m.math('MULTIPLY', m.ramp(m.up(), 0.55, 0.98), m.ramp(nz, 0.35, 0.7))
        d = m.math('MULTIPLY', d, dust)
        col = m.mix(d, col, dust_col)
        r = m.mixf(d, r, 0.95)
        mt = m.mixf(d, mt, 0.0)
    m.bsdf(col, r, mt, n, spec=spec, coat=coat)
    return m.m


def plain(name, col, rough=0.5, metal=0.0, **kw):
    m = Mat(name)
    m.bsdf(col, rough, metal, **kw)
    return m.m


def emissive(name, col, strength):
    m = Mat(name)
    e = m.n('ShaderNodeEmission')
    e.inputs['Color'].default_value = (*col, 1)
    e.inputs['Strength'].default_value = strength
    m.link(e.outputs[0], m.out.inputs['Surface'])
    return m.m


# ---------------------------------------------------------------- geometry
def link(o):
    bpy.context.scene.collection.objects.link(o)
    return o


def box_uv(o, offset=(0.0, 0.0)):
    """World-metre box-projected UVs: 1 UV unit = 1 m."""
    me = o.data
    bm = bmesh.new()
    bm.from_mesh(me)
    uv = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax = max(range(3), key=lambda i: abs(n[i]))
        for l in f.loops:
            c = l.vert.co
            if ax == 0:
                u, v = c.y, c.z
            elif ax == 1:
                u, v = c.x, c.z
            else:
                u, v = c.x, c.y
            l[uv].uv = (u + offset[0], v + offset[1])
    bm.to_mesh(me)
    bm.free()
    return o


def box(name, size, loc, mat, bevel=0.002, seg=2, rot=(0, 0, 0), uvoff=None):
    if PROXY:
        bevel = 0
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
    if bevel > 0:
        bmesh.ops.bevel(bm, geom=bm.edges[:], offset=min(bevel, min(size) * 0.49), segments=seg, profile=0.5, affect='EDGES')
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(name, me))
    o.location = loc
    o.rotation_euler = [math.radians(a) for a in rot]
    me.materials.append(mat)
    if uvoff is None:
        random.seed(name)
        uvoff = (random.random(), random.random())
    box_uv(o, uvoff)
    smooth(o)
    return o


def cut_box(o, size, loc):
    """Boolean a box-shaped hole through an object."""
    me = bpy.data.meshes.new('cutter')
    c = bpy.data.objects.new('cutter', me)
    bpy.context.scene.collection.objects.link(c)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
    bm.to_mesh(me)
    bm.free()
    c.location = loc
    md = o.modifiers.new('hole', 'BOOLEAN')
    md.operation = 'DIFFERENCE'
    md.object = c
    md.solver = 'EXACT'
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    new = bpy.data.meshes.new_from_object(o.evaluated_get(dg))
    o.modifiers.clear()
    o.data = new
    bpy.data.objects.remove(c)
    box_uv(o)
    return o


def smooth(o, ang=35):
    o.data.set_sharp_from_angle(angle=math.radians(ang)) if hasattr(o.data, 'set_sharp_from_angle') else None
    return o


def cyl(name, r, h, loc, mat, rot=(0, 0, 0), seg=48, bevel=0.001, r2=None):
    if PROXY:
        bevel, seg = 0, min(seg, 40 if r > 0.03 else 14)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=r if r2 is None else r2, depth=h)
    if bevel > 0:
        es = [e for e in bm.edges if e.is_boundary or (len(e.link_faces) == 2 and e.calc_face_angle(0) > 0.9)]
        bmesh.ops.bevel(bm, geom=es, offset=bevel, segments=2, profile=0.5, affect='EDGES')
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(name, me))
    o.location = loc
    o.rotation_euler = [math.radians(a) for a in rot]
    me.materials.append(mat)
    box_uv(o)
    smooth(o)
    return o


def tube(name, pts, r, mat, seg=20, cyclic=False, bez=True):
    cu = bpy.data.curves.new(name, 'CURVE')
    cu.dimensions = '3D'
    cu.bevel_depth = r
    cu.bevel_resolution = 1 if PROXY else max(2, seg // 6)
    cu.resolution_u = 4 if PROXY else 10
    if bez:
        sp = cu.splines.new('BEZIER')
        sp.bezier_points.add(len(pts) - 1)
        for bp, p in zip(sp.bezier_points, pts):
            bp.co = p
            bp.handle_left_type = bp.handle_right_type = 'AUTO'
    else:
        sp = cu.splines.new('POLY')
        sp.points.add(len(pts) - 1)
        for bp, p in zip(sp.points, pts):
            bp.co = (*p, 1)
    sp.use_cyclic_u = cyclic
    o = link(bpy.data.objects.new(name, cu))
    cu.materials.append(mat)
    return o


def plane(name, sx, sy, loc, mat, rot=(0, 0, 0), sub=1):
    bm = bmesh.new()
    bmesh.ops.create_grid(bm, x_segments=sub, y_segments=sub, size=0.5)
    for v in bm.verts:
        v.co = Vector((v.co.x * sx, v.co.y * sy, v.co.z))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    o = link(bpy.data.objects.new(name, me))
    o.location = loc
    o.rotation_euler = [math.radians(a) for a in rot]
    me.materials.append(mat)
    box_uv(o)
    return o


def model(name, loc, rot=(0, 0, 0), scale=1.0, only=None, pick=None):
    """Import a Poly Haven glTF. `only` keeps objects whose name contains the string; `pick` keeps one by index."""
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=f'{SRC}/mdl/{name}/{name}.gltf')
    new = [o for o in bpy.data.objects if o not in before]
    ms = [o for o in new if o.type == 'MESH']
    if only is not None:
        ms = [o for o in ms if only.lower() in o.name.lower()]
    if pick is not None:
        ms = [sorted(ms, key=lambda o: o.name)[pick]]
    root = link(bpy.data.objects.new(name + '_root', None))
    keep = set(ms)
    for o in new:
        if o not in keep:
            continue
        mw = o.matrix_world.copy()
        o.parent = root
        o.matrix_world = mw
    for o in list(new):
        if o not in keep:
            bpy.data.objects.remove(o, do_unlink=True)
    root.location = loc
    root.rotation_euler = [math.radians(a) for a in rot]
    root.scale = (scale,) * 3
    bpy.context.view_layer.update()
    return root, ms


def bounds(objs):
    pts = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
    lo = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    hi = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    return lo, hi


# ---------------------------------------------------------------- lights and cameras
AREAS = []
POINTS = []
PROXY = False      # True: build plain, unbevelled stand-ins for the engine's projection mesh


def area(name, sx, sy, loc, target, power, col, group, visible=False, spread=180):
    ld = bpy.data.lights.new(name, 'AREA')
    ld.shape = 'RECTANGLE'
    ld.size, ld.size_y = sx, sy
    ld.energy = power
    ld.color = col
    ld.spread = math.radians(spread)
    o = link(bpy.data.objects.new(name, ld))
    o.location = loc
    d = Vector(target) - Vector(loc)
    o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
    o.lightgroup = group
    o.visible_camera = visible
    AREAS.append(o)
    return o


def point(name, loc, power, col, group, radius=0.02):
    ld = bpy.data.lights.new(name, 'POINT')
    ld.energy = power
    ld.color = col
    ld.shadow_soft_size = radius
    o = link(bpy.data.objects.new(name, ld))
    o.location = loc
    o.lightgroup = group
    POINTS.append(o)
    return o


def spot(name, loc, target, power, col, group, angle=60, blend=0.6, radius=0.03):
    ld = bpy.data.lights.new(name, 'SPOT')
    ld.energy = power
    ld.color = col
    ld.spot_size = math.radians(angle)
    ld.spot_blend = blend
    ld.shadow_soft_size = radius
    o = link(bpy.data.objects.new(name, ld))
    o.location = loc
    o.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    o.lightgroup = group
    return o


def camera(name, loc, pitch, yaw, hfov, dof=None, fstop=8.0):
    cd = bpy.data.cameras.new(name)
    cd.sensor_fit = 'HORIZONTAL'
    cd.angle = math.radians(hfov)
    cd.clip_start = 0.01
    cd.clip_end = 200
    o = link(bpy.data.objects.new(name, cd))
    o.location = loc
    o.rotation_euler = Euler((math.radians(90 + pitch), 0, math.radians(-yaw)), 'XYZ')
    if dof:
        cd.dof.use_dof = True
        cd.dof.focus_distance = dof
        cd.dof.aperture_fstop = fstop
    bpy.context.scene.camera = o
    return o


def g(v):
    """Blender -> game coordinates."""
    return [float(v[0]), float(v[2]), float(-v[1])]


# ---------------------------------------------------------------- output
def render_png(path, w=None, h=None, samples=None, exposure=0.0):
    s = bpy.context.scene
    if w:
        s.render.resolution_x, s.render.resolution_y = w, h
    if samples:
        s.cycles.samples = samples
    s.view_settings.exposure = exposure
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGBA' if s.render.film_transparent else 'RGB'
    s.render.filepath = path
    bpy.ops.render.render(write_still=True)


def render_exr(path, w, h, samples, passes=True):
    """Multilayer EXR: denoised combined + per light group + depth/normal."""
    s = bpy.context.scene
    s.render.resolution_x, s.render.resolution_y = w, h
    s.cycles.samples = samples
    vl = bpy.context.view_layer
    vl.use_pass_z = passes
    vl.use_pass_normal = passes
    if hasattr(s.render.image_settings, 'media_type'):
        s.render.image_settings.media_type = 'MULTI_LAYER_IMAGE'
    s.render.image_settings.file_format = 'OPEN_EXR_MULTILAYER'
    s.render.image_settings.color_depth = '16'
    s.render.image_settings.exr_codec = 'ZIP'
    s.render.filepath = path
    bpy.ops.render.render(write_still=True)


def pano_exr(path, loc, w, h, samples):
    """Equirectangular light probe (all light groups). Image centre looks along +Y, right of centre is +X."""
    cd = bpy.data.cameras.new('pano')
    cd.type = 'PANO'
    cd.panorama_type = 'EQUIRECTANGULAR'
    cd.clip_start = 0.002
    o = link(bpy.data.objects.new('pano', cd))
    o.location = loc
    o.rotation_euler = Euler((math.radians(90), 0, 0), 'XYZ')
    old = bpy.context.scene.camera
    bpy.context.scene.camera = o
    render_exr(path, w, h, samples)
    bpy.context.scene.camera = old


WIDE = ((-95.0, 125.0), (-90.0, 50.0))          # degrees sideways and up that the player can turn to see


def wide_exr(path, loc, w, samples):
    """What lies around, above and below the plates, from the same nodal point: an equirectangular window."""
    (a, b), (c, d) = WIDE
    cd = bpy.data.cameras.new('wide')
    cd.type = 'PANO'
    cd.panorama_type = 'EQUIRECTANGULAR'
    cd.longitude_min, cd.longitude_max, cd.latitude_min, cd.latitude_max = (math.radians(x) for x in (a, b, c, d))
    cd.clip_start = 0.01
    o = link(bpy.data.objects.new('wide', cd))
    o.location = loc
    o.rotation_euler = Euler((math.radians(90), 0, 0), 'XYZ')
    old = bpy.context.scene.camera
    bpy.context.scene.camera = o
    render_exr(path, w, int(round(w * (d - c) / (b - a) / 4)) * 4, samples, passes=False)
    bpy.context.scene.camera = old


def export_meta(path, cam, extra=None):
    """Camera and rectangular lights in game space."""
    bpy.context.view_layer.update()
    mw = cam.matrix_world
    s = bpy.context.scene
    r = {
        'cam': {
            'pos': g(mw.translation),
            'right': g(mw.to_3x3() @ Vector((1, 0, 0))),
            'up': g(mw.to_3x3() @ Vector((0, 1, 0))),
            'fwd': g(mw.to_3x3() @ Vector((0, 0, -1))),
            'hfov': math.degrees(cam.data.angle),
            'aspect': s.render.resolution_x / s.render.resolution_y,
        },
        'areas': [],
    }
    for o in AREAS:
        ld = o.data
        m = o.matrix_world
        rad = ld.energy / (math.pi * ld.size * ld.size_y)
        r['areas'].append({
            'name': o.name, 'group': o.lightgroup, 'pos': g(m.translation),
            'ux': g(m.to_3x3() @ Vector((ld.size * 0.5, 0, 0))),
            'uy': g(m.to_3x3() @ Vector((0, ld.size_y * 0.5, 0))),
            'n': g(m.to_3x3() @ Vector((0, 0, -1))),
            'radiance': [rad * c for c in ld.color],
        })
    r['points'] = [{'name': o.name, 'group': o.lightgroup, 'pos': g(o.matrix_world.translation), 'radius': o.data.shadow_soft_size,
                    # radiant intensity (W/sr), checked against a Cycles render
                    'intensity': [o.data.energy / (4 * math.pi) * c for c in o.data.color]} for o in POINTS]
    if extra:
        r.update(extra)
    json.dump(r, open(path, 'w'), indent=1)
    return r


def export_proxy(path, eye, near=1.9, min_size=0.007, skip=()):
    """Triangles of everything close to the player, for projecting the plate and for depth."""
    import struct
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    V, I = [], []
    for o in bpy.context.scene.objects:
        if o.type not in ('MESH', 'CURVE') or o.name.split('.')[0] in skip:
            continue
        ev = o.evaluated_get(dg)
        me = ev.to_mesh()
        if me is None or not me.vertices:
            continue
        co = np.empty(len(me.vertices) * 3, np.float32)
        me.vertices.foreach_get('co', co)
        co = co.reshape(-1, 3)
        mw = np.array(o.matrix_world)
        co = co @ mw[:3, :3].T + mw[:3, 3]
        lo, hi = co.min(0), co.max(0)
        if sorted(hi - lo)[1] < min_size or np.linalg.norm(np.clip(eye, lo, hi) - eye) > near:
            ev.to_mesh_clear()
            continue
        me.calc_loop_triangles()
        t = np.empty(len(me.loop_triangles) * 3, np.int32)
        me.loop_triangles.foreach_get('vertices', t)
        base = sum(len(v) for v in V)
        V.append(np.stack([co[:, 0], co[:, 2], -co[:, 1]], 1).astype(np.float32))
        I.append(t.astype(np.uint32) + base)
        ev.to_mesh_clear()
    v, i = np.concatenate(V), np.concatenate(I)
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sII', b'KPRX', len(v), len(i)) + v.astype('<f4').tobytes() + i.astype('<u4').tobytes())
    print('proxy', path, len(v), 'verts', len(i) // 3, 'tris')


# ---------------------------------------------------------------- ageing
def aged(m, col, r, mt, age, scale=1.0, mold=0.0, stain=0.0, rust=0.0, dust=0.0, grime=0.0, rust_src='rusty_metal_05',
         seed=0.0, stain_center=None, stain_radius=0.3):
    """Layer wear on top of an existing (colour, roughness, metalness) triple. Returns the new triple."""
    if age <= 0:
        return col, r, mt
    tc = m.n('ShaderNodeNewGeometry').outputs['Position']
    ofs = m.n('ShaderNodeVectorMath', operation='ADD')
    m.link(tc, ofs.inputs[0])
    ofs.inputs[1].default_value = (seed * 3.7, seed * 1.9, seed * 2.3)
    p = ofs.outputs[0]
    cav = m.math('SUBTRACT', 1.0, m.ao(0.05))
    if grime > 0:
        nz = m.noise(p, scale=14 * scale, detail=9, rough=0.62)
        g_ = m.ramp(m.math('ADD', nz, m.math('MULTIPLY', cav, 0.55)), 0.86 - 0.42 * grime * age, 1.12 - 0.42 * grime * age)
        col = m.mix(m.math('MULTIPLY', g_, 0.85), col, (0.045, 0.034, 0.022))
        r = m.mixf(m.math('MULTIPLY', g_, 0.7), r, 0.72)
        mt = m.mixf(m.math('MULTIPLY', g_, 0.8), mt, 0.0)
    if rust > 0:
        v2 = m.uv(2.1, 23)
        rc = m.tex(ph(rust_src, 'diff'), v2, True)
        rr = m.gray(m.tex(ph(rust_src, 'rough'), v2))
        nz = m.noise(p, scale=7.5 * scale, detail=11, rough=0.66, dist=0.35)
        k = m.ramp(m.math('ADD', nz, m.math('MULTIPLY', cav, 0.5)), 0.83 - 0.38 * rust * age, 0.95 - 0.38 * rust * age)
        halo = m.ramp(m.math('ADD', nz, m.math('MULTIPLY', cav, 0.5)), 0.72 - 0.38 * rust * age, 0.95 - 0.38 * rust * age)
        col = m.mix(m.math('MULTIPLY', halo, 0.55), col, (0.16, 0.065, 0.02))
        col = m.mix(k, col, rc)
        r = m.mixf(halo, r, rr)
        mt = m.mixf(k, mt, 0.0)
    if stain > 0:
        nz = m.noise(p, scale=9 * scale, detail=8, rough=0.6, dist=1.2)
        s_ = m.ramp(nz, 0.66 - 0.18 * stain * age, 0.72 - 0.18 * stain * age)
        if stain_center is not None:
            d = m.n('ShaderNodeVectorMath', operation='DISTANCE')
            m.link(tc, d.inputs[0])
            d.inputs[1].default_value = stain_center
            s_ = m.math('MULTIPLY', s_, m.ramp(d.outputs['Value'], stain_radius, stain_radius * 0.25))
        col = m.mix(m.math('MULTIPLY', s_, 0.88), col, (0.045, 0.008, 0.004))
        r = m.mixf(m.math('MULTIPLY', s_, 0.6), r, 0.45)
        mt = m.mixf(s_, mt, 0.0)
    if mold > 0:
        nz = m.noise(p, scale=5.5 * scale, detail=5, rough=0.5)
        fine = m.noise(p, scale=95 * scale, detail=6, rough=0.7)
        k = m.math('MULTIPLY', m.ramp(m.math('ADD', nz, m.math('MULTIPLY', cav, 0.35)), 0.66 - 0.2 * mold * age, 0.86 - 0.2 * mold * age),
                   m.ramp(fine, 0.42, 0.62))
        col = m.mix(m.math('MULTIPLY', k, 0.9), col, (0.022, 0.036, 0.016))
        r = m.mixf(k, r, 0.95)
        mt = m.mixf(k, mt, 0.0)
    if dust > 0:
        nz = m.noise(p, scale=38 * scale, detail=9, rough=0.7)
        d = m.math('MULTIPLY', m.ramp(m.up(), 0.45, 0.95), m.ramp(nz, 0.62 - 0.4 * dust * age, 0.86 - 0.3 * dust * age))
        d = m.math('MULTIPLY', d, min(1.0, 0.95 * dust * age))
        col = m.mix(d, col, (0.27, 0.245, 0.21))
        r = m.mixf(d, r, 0.97)
        mt = m.mixf(d, mt, 0.0)
    return col, r, mt


def surf(name, src, kind='ph', scale=1.0, tint=(1, 1, 1), bright=1.0, rough_mul=1.0, rough_add=0.0, metal=None, nstr=1.0,
         rot=0.0, spec=0.5, coat=0.0, age=0.0, scratches=0.0, prints=0.0, sat=1.0, post=None, **wear):
    """Main look-dev material: scanned PBR set, handling marks, then ageing layers."""
    m = Mat(name)
    v = m.uv(scale, rot)
    parts = {'diff': 'Color', 'nor': 'NormalGL', 'rough': 'Roughness', 'metal': 'Metalness'}
    f = (lambda p: ph(src, p)) if kind == 'ph' else (lambda p: acg(src, parts[p]))
    col = m.tex(f('diff'), v, True)
    if sat != 1.0:
        hs = m.n('ShaderNodeHueSaturation')
        hs.inputs['Saturation'].default_value = sat
        m.link(col, hs.inputs['Color'])
        col = hs.outputs[0]
    col = m.mix(1.0, col, tuple(t * bright for t in tint), 'MULTIPLY')
    try:
        r = m.gray(m.tex(f('rough'), v))
    except FileNotFoundError:
        r = 0.5
    r = m.math('ADD', m.math('MULTIPLY', r, rough_mul), rough_add, clamp=True)
    try:
        n = m.normal_map(m.tex(f('nor'), v), nstr)
    except FileNotFoundError:
        n = None
    if metal is None:
        try:
            mt = m.gray(m.tex(f('metal'), v))
        except FileNotFoundError:
            mt = 0.0
    else:
        mt = metal
    if scratches > 0:
        sc = m.gray(m.tex(acg('Scratches005', 'Color'), m.uv(2.6, rot + 12)))
        r = m.math('ADD', r, m.math('MULTIPLY', sc, 0.35 * scratches), clamp=True)
    if prints > 0:
        fp = m.gray(m.tex(acg('Fingerprints002', 'Color'), m.uv(3.1, rot + 61)))
        sm = m.gray(m.tex(acg('Smear005', 'Color'), m.uv(1.2, rot + 8)))
        r = m.math('ADD', r, m.math('MULTIPLY', m.math('ADD', fp, m.math('MULTIPLY', sm, 0.7)), 0.22 * prints), clamp=True)
    col, r, mt = aged(m, col, r, mt, age, **wear)
    if post is not None:
        col, r, mt, n = post(m, col, r, mt, n)
    m.bsdf(col, r, mt, n, spec=spec, coat=coat)
    return m.m


def puddle(cx, cy, radius, squash=1.5, tint=0.30):
    """post hook: standing water inside a noisy blob, darker, mirror smooth and flat."""
    def f(m, col, r, mt, n):
        x, y, z = m.pos()
        dx, dy = m.math('SUBTRACT', x, cx), m.math('MULTIPLY', m.math('SUBTRACT', y, cy), squash)
        d = m.math('SQRT', m.math('ADD', m.math('MULTIPLY', dx, dx), m.math('MULTIPLY', dy, dy)))
        nz = m.math('SUBTRACT', m.noise(scale=9, detail=6), 0.5)
        e = m.math('ADD', d, m.math('MULTIPLY', nz, radius * 1.5))
        k = m.ramp(e, radius * 1.03, radius * 0.97)
        damp = m.ramp(e, radius * 1.45, radius * 0.95)
        dark = m.mix(1.0, col, (tint, tint * 0.93, tint * 0.84), 'MULTIPLY')
        col = m.mix(m.math('MULTIPLY', damp, 0.75), col, dark)
        r = m.mixf(m.math('MULTIPLY', damp, 0.5), r, 0.35)
        r = m.mixf(k, r, 0.015)
        g_ = m.n('ShaderNodeNewGeometry').outputs['Normal']
        if n is not None:
            mx = m.n('ShaderNodeMix', data_type='VECTOR')
            m.link(k, mx.inputs[0])
            m.link(n, mx.inputs[4])
            m.link(g_, mx.inputs[5])
            n = mx.outputs[1]
        return col, r, mt, n
    return f
