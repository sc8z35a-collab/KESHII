"""Real-time props: carton, tools, press ram, lift cage, fly, things on the desk.

usage: python3 props.py mesh            -> OUT/props.kmsh   (positions in game space, vertex-baked occlusion)
       python3 props.py pics [name]     -> OUT/pic_<name>.png  (shop pictures, transparent background)
"""
import sys, os, struct
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import common
from common import *
from mathutils.bvhtree import BVHTree
from mathutils import Matrix

MATS = ['card', 'edge', 'steel', 'steel2', 'red', 'plastic', 'cloth', 'paper', 'rust', 'green', 'sheet', 'crumb', 'fly', 'dark', 'tape', 'glow', 'noodle']
M = {}


def mat(n, tint=(1, 1, 1), glow=0.0):
    k = (n, tuple(round(t, 3) for t in tint), glow)
    if k not in M:
        m = bpy.data.materials.new(f'{n}|{k[1]}|{glow}')
        m['mat'], m['tint'], m['glow'] = MATS.index(n), list(tint), glow
        M[k] = m
    return M[k]


GROUP = {}
CUR = [None]


def group(n):
    CUR[0] = n
    GROUP[n] = []


def add(o):
    GROUP[CUR[0]].append(o)
    return o


def B(size, loc, m, bevel=0.0008, seg=2, rot=(0, 0, 0)):
    return add(box(CUR[0], size, loc, m, bevel, seg, rot, (0, 0)))


def dense(size, loc, m, cuts):
    """Box with enough vertices to bulge."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    e = [x for x in bm.edges if abs(x.verts[0].co.z - x.verts[1].co.z) < 0.5]
    bmesh.ops.subdivide_edges(bm, edges=e, cuts=cuts, use_grid_fill=True)
    for v in bm.verts:
        v.co = Vector((v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]))
    me = bpy.data.meshes.new(CUR[0])
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(CUR[0], me))
    me.materials.append(m)
    o.location = loc
    box_uv(o)
    smooth(o)
    return add(o)


def C(r, h, loc, m, rot=(0, 0, 0), seg=40, bevel=0.0006, r2=None):
    return add(cyl(CUR[0], r, h, loc, m, rot, seg, bevel, r2))


def T(pts, r, m, seg=10, cyclic=False, bez=True):
    return add(tube(CUR[0], pts, r, m, seg, cyclic, bez))


def poly(points, th, m, bevel=0.0004, loc=(0, 0, 0), rot=(0, 0, 0), seg=2):
    """Prism from a 2D outline in the blender xz plane, thickness along y."""
    bm = bmesh.new()
    a = [bm.verts.new((x, -th / 2, z)) for x, z in points]
    b = [bm.verts.new((x, th / 2, z)) for x, z in points]
    bm.faces.new(a)
    bm.faces.new(b[::-1])
    n = len(points)
    for i in range(n):
        bm.faces.new((a[i], b[i], b[(i + 1) % n], a[(i + 1) % n]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    if bevel > 0:
        e = [x for x in bm.edges if len(x.link_faces) == 2 and x.calc_face_angle(0) > 0.6]
        bmesh.ops.bevel(bm, geom=e, offset=bevel, segments=seg, profile=0.5, affect='EDGES')
    me = bpy.data.meshes.new(CUR[0])
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(CUR[0], me))
    me.materials.append(m)
    o.location, o.rotation_euler = loc, [math.radians(a) for a in rot]
    box_uv(o)
    smooth(o)
    return add(o)


def ell(r, loc, m, rot=(0, 0, 0), u=24, v=14, f=None):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=u, v_segments=v, radius=1.0)
    for w in bm.verts:
        c = w.co.copy()
        k = f(c) if f else 1.0
        w.co = Vector((c.x * r[0] * k, c.y * r[1] * k, c.z * r[2] * k))
    me = bpy.data.meshes.new(CUR[0])
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(CUR[0], me))
    me.materials.append(m)
    o.location, o.rotation_euler = loc, [math.radians(a) for a in rot]
    box_uv(o)
    return add(o)


def grid(nx, ny, f, m, closed_uv=None):
    bm = bmesh.new()
    vs = [[bm.verts.new(f(i / nx, j / ny)) for i in range(nx + 1)] for j in range(ny + 1)]
    for j in range(ny):
        for i in range(nx):
            bm.faces.new((vs[j][i], vs[j][i + 1], vs[j + 1][i + 1], vs[j + 1][i]))
    uv = bm.loops.layers.uv.verify()
    bm.verts.index_update()
    for fc in bm.faces:
        for l in fc.loops:
            k = l.vert.index
            i, j = k % (nx + 1), k // (nx + 1)
            l[uv].uv = (i / nx, j / ny) if closed_uv is None else (i / nx * closed_uv[0], j / ny * closed_uv[1])
    me = bpy.data.meshes.new(CUR[0])
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(CUR[0], me))
    me.materials.append(m)
    return add(o)


def nz(*a):
    from mathutils import noise
    return noise.noise(Vector(a))


def build():
    rnd = random.Random(3)
    card, edge = mat('card'), mat('edge')
    steel, steel2 = mat('steel'), mat('steel2')
    dark = mat('dark')

    # ---- carton: lies on the stand; blender x = width, y = up the slope, z = out of the stand
    W, L, H, t = 0.180, 0.156, 0.0245, 0.0017
    group('carton')
    B((W, L, t), (0, 0, t / 2), card, 0.0004)
    for s in (-1, 1):
        B((t, L, H), (s * (W / 2 - t / 2), 0, H / 2), card, 0.0004)
        B((W, t, H), (0, s * (L / 2 - t / 2), H / 2), card, 0.0004)
        # rolled-over side flaps leave the corrugation visible along the rim
        B((t * 0.9, L - 0.004, H * 0.92), (s * (W / 2 - 1.45 * t), 0, H * 0.46 + 0.0004), card, 0.0003)
        B((t * 1.9, L - 0.001, 0.0006), (s * (W / 2 - t), 0, H + 0.0001), edge, 0.0002)
    B((W - 0.004, 0.0009, H * 0.72), (0, 0, H * 0.36), card, 0.0002)                # divider between the rows
    # ---- lid, hinged at the upper edge (origin on the hinge), folded flat open; +y continues up the slope
    group('lid')
    dense((W + 0.0008, L + 0.001, t), (0, (L + 0.001) / 2, 0), card, 14)
    B((W - 0.010, t, 0.0195), (0, L + 0.0012, 0.0195 / 2), card, 0.0004)
    for s in (-1, 1):
        B((t, L - 0.012, 0.014), (s * (W / 2 - 3.2 * t), L / 2, 0.007), card, 0.0004)
    # ---- tape: unit strip, x 0..1 is pulled out along the lid
    group('tape')
    tp = mat('tape')
    grid(24, 4, lambda u, v: (u, (v - 0.5), 0.0), tp, (1, 1))
    # ---- dispatch label
    group('label')
    B((0.046, 0.030, 0.0003), (0, 0, 0.00015), mat('paper', (1.0, 0.99, 0.96)), 0.0001)
    ink = mat('dark', (0.4, 0.4, 0.4))
    x = -0.017
    while x < 0.017:
        w = rnd.choice((0.0004, 0.0007, 0.0011))
        B((w, 0.013, 0.0001), (x + w / 2, 0.004, 0.00034), ink, 0)
        x += w + rnd.choice((0.0005, 0.0008))
    B((0.006, 0.006, 0.0001), (-0.017, -0.0095, 0.00034), ink, 0)
    B((0.0036, 0.0036, 0.0001), (-0.017, -0.0095, 0.00037), mat('paper'), 0)

    # ---- scissors: pivot at the origin, blades toward +z (up), one half each
    for k, nm in enumerate(('scissor_a', 'scissor_b')):
        s = 1 if k == 0 else -1
        group(nm)
        red = mat('plastic', (0.62, 0.045, 0.035))
        blade = [(s * -0.0052, -0.012), (s * 0.0052, -0.010), (s * 0.0060, 0.004), (s * 0.0056, 0.030), (s * 0.0040, 0.056), (s * 0.0012, 0.0760), (s * -0.0004, 0.0785), (s * -0.0012, 0.060), (s * -0.0018, 0.012), (s * -0.0050, 0.004)]
        poly(blade, 0.0014, steel, 0.0003, (0, 0.0008 * s, 0))
        poly([(s * -0.0046, -0.011), (s * 0.0040, -0.012), (s * -0.0020, -0.032), (s * -0.0110, -0.036)], 0.0044, red, 0.0014, (0, 0.0008 * s, 0), seg=3)
        ring = [(s * (-0.0165 + 0.0112 * math.cos(a) * (1 + 0.10 * math.sin(a))), 0.0008 * s, -0.0530 + (0.0180 if s > 0 else 0.0215) * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 25)[:-1]]
        T(ring, 0.0034, red, 14, True)
        if k == 0:
            C(0.0042, 0.0052, (0, 0, 0), steel2, (90, 0, 0), 28, 0.0006)
            B((0.0062, 0.0008, 0.0009), (0, -0.0028, 0), dark, 0.0001, rot=(0, 35, 0))

    # ---- snap-off knife: the tip of the blade is the origin, the handle goes up and back (+z)
    group('knife')
    yel = mat('plastic', (0.80, 0.50, 0.03))
    poly([(-0.0045, 0.0105), (0.0045, 0.0), (0.0045, 0.050), (-0.0045, 0.050)], 0.0006, steel, 0.0001)
    for i in range(3):
        B((0.0104, 0.0007, 0.00016), (0, 0, 0.018 + 0.0075 * i), dark, 0, rot=(0, 49, 0))
    poly([(-0.0062, 0.034), (0.0062, 0.030), (0.0092, 0.040), (0.0098, 0.090), (0.0085, 0.160), (-0.0085, 0.160), (-0.0098, 0.090), (-0.0088, 0.044)], 0.0098, yel, 0.0026, seg=4)
    poly([(-0.0030, 0.036), (0.0030, 0.036), (0.0030, 0.146), (-0.0030, 0.146)], 0.0106, steel2, 0.0004)
    B((0.0078, 0.0030, 0.018), (0, -0.0062, 0.074), dark, 0.0010, 3)
    for i in range(6):
        B((0.0070, 0.0009, 0.0007), (0, -0.0078, 0.068 + 0.0024 * i), dark, 0.0002)
        B((0.0205, 0.0088, 0.0012), (0, 0, 0.104 + 0.0055 * i), yel, 0.0004)

    # ---- folded cloth, origin at its centre bottom
    group('cloth')
    cl = mat('cloth')
    for k in range(3):
        a, b, h = 0.090 - 0.004 * k, 0.070 - 0.003 * k, 0.0042

        def f(u, v, k=k, a=a, b=b, h=h):
            x, y = (u - 0.5) * a, (v - 0.5) * b
            e = min(1.0, min(u, 1 - u) * 14, min(v, 1 - v) * 11)
            r = math.sqrt(max(0.0, 1 - (1 - e) ** 2))
            return (x + 0.0016 * nz(y * 60, k * 3.1, 1.0), y + 0.0016 * nz(x * 60, k * 2.3, 5.0),
                    k * h + h * r + 0.0024 * nz(x * 38, y * 38, k * 4.0) * e + 0.0008 * nz(x * 150, y * 150, k) + 0.0035 * abs(nz(x * 16, y * 16, 9.0)) * e)
        grid(52, 42, f, cl, (a, b))

        def g_(u, v, k=k, a=a, b=b, h=h):
            p = f(u, 0 if v < 0.5 else 1)
            return p
        # skirts hide the open edge
        for side in range(4):
            n = 52 if side % 2 == 0 else 42

            def sk(u, v, side=side, f=f, k=k, h=h):
                p = f(*((u, 0) if side == 0 else (1, u) if side == 1 else (1 - u, 1) if side == 2 else (0, 1 - u)))
                return (p[0], p[1], k * h * 0.9 + (p[2] - k * h * 0.9) * v)
            grid(n, 1, sk, cl, (a, 0.004))

    # ---- press ram: its lower face is z = 0
    group('ram')
    B((0.142, 0.122, 0.024), (0, 0, 0.012), steel2, 0.0016, 3)
    B((0.110, 0.092, 0.014), (0, 0, 0.031), mat('red'), 0.0030, 3)
    C(0.017, 0.36, (0, 0, 0.21), steel, seg=56, bevel=0.0005)
    C(0.024, 0.010, (0, 0, 0.042), steel2, seg=6, bevel=0.0010)
    for sx in (-1, 1):
        for sy in (-1, 1):
            C(0.0042, 0.005, (sx * 0.046, sy * 0.037, 0.040), steel2, seg=6, bevel=0.0006)

    # ---- lift cage, open toward the player; origin at the centre of its floor
    group('cage')
    gr = mat('green')
    B((0.134, 0.116, 0.004), (0, 0, 0.002), steel2, 0.0006)
    for sx in (-1, 1):
        for sy in (-1, 1):
            B((0.0055, 0.0055, 0.104), (sx * 0.0645, sy * 0.0555, 0.054), gr, 0.0008)
        B((0.0055, 0.116, 0.0055), (sx * 0.0645, 0, 0.1045), gr, 0.0008)
        for i in range(9):
            C(0.0008, 0.100, (sx * 0.0645, -0.046 + i * 0.0115, 0.054), steel, seg=8, bevel=0)
        for i in range(8):
            C(0.0008, 0.110, (sx * 0.0645, 0, 0.014 + i * 0.0115), steel, (90, 0, 0), 8, 0)
    B((0.134, 0.0055, 0.0055), (0, 0.0555, 0.1045), gr, 0.0008)
    B((0.134, 0.0055, 0.0055), (0, -0.0555, 0.1045), gr, 0.0008)
    for i in range(11):
        C(0.0008, 0.100, (-0.0575 + i * 0.0115, 0.0555, 0.054), steel, seg=8, bevel=0)
    for i in range(8):
        C(0.0008, 0.126, (0, 0.0555, 0.014 + i * 0.0115), steel, (0, 90, 0), 8, 0)

    # ---- blowfly, about 8 mm; looks along -y (game +z)
    group('fly')
    blk = mat('fly', (0.055, 0.058, 0.066))
    ab = mat('fly', (0.030, 0.115, 0.125))
    u = 0.001
    ell((1.30 * u, 1.45 * u, 1.18 * u), (0, 0, 2.15 * u), blk)
    ell((1.55 * u, 2.15 * u, 1.25 * u), (0, 2.85 * u, 1.95 * u), ab, (-7, 0, 0), 28, 20, lambda c: 1 + 0.035 * math.sin(c.y * 14))
    ell((1.15 * u, 0.78 * u, 0.98 * u), (0, -1.85 * u, 2.10 * u), blk)
    eye = mat('fly', (0.20, 0.022, 0.014))
    for s in (-1, 1):
        ell((0.62 * u, 0.62 * u, 0.86 * u), (s * 0.68 * u, -1.98 * u, 2.24 * u), eye, (0, s * 14, s * 14), 20, 12)
        T([(s * 0.16 * u, -2.55 * u, 2.15 * u), (s * 0.20 * u, -2.85 * u, 1.95 * u), (s * 0.18 * u, -2.92 * u, 1.65 * u)], 0.085 * u, blk, 6)
        for j, (y0, ang, ln) in enumerate(((-0.75, -48, 1.0), (0.1, 6, 1.12), (0.9, 52, 1.32))):
            a = math.radians(ang)
            d = Vector((s * math.cos(a), math.sin(a), 0))
            p0 = Vector((s * 0.55 * u, y0 * u, 1.35 * u))
            p1 = p0 + d * 1.75 * u * ln + Vector((0, 0, 0.95 * u))
            p2 = p1 + d * 1.35 * u * ln + Vector((0, 0, -2.10 * u))
            p3 = p2 + d * 0.75 * u * ln
            p3.z = 0.08 * u
            T([tuple(p0), tuple(p1)], 0.20 * u, blk, 7, bez=False)
            T([tuple(p1), tuple(p2)], 0.125 * u, blk, 6, bez=False)
            T([tuple(p2), tuple(p3)], 0.075 * u, blk, 5, bez=False)
    T([(0, -2.35 * u, 1.65 * u), (0, -2.55 * u, 1.05 * u), (0, -2.55 * u, 0.55 * u)], 0.17 * u, blk, 7)
    rb = random.Random(8)
    for i in range(70):
        th, ph_ = rb.uniform(0, 2 * math.pi), rb.uniform(0.1, 1.3)
        n = Vector((math.cos(th) * math.sin(ph_), math.sin(th) * math.sin(ph_), math.cos(ph_)))
        if i < 34:
            c, r = Vector((0, 0, 2.15 * u)), Vector((1.28 * u, 1.42 * u, 1.16 * u))
        else:
            c, r = Vector((0, 2.95 * u, 1.95 * u)), Vector((1.5 * u, 2.1 * u, 1.22 * u))
        p = c + Vector((n.x * r.x, n.y * r.y, n.z * r.z))
        T([tuple(p), tuple(p + (n + Vector((0, 0.7, 0))).normalized() * rb.uniform(0.5, 1.0) * u)], 0.030 * u, blk, 3, bez=False)
    group('wing')
    # outline of one wing, hinge at the origin, spreading toward +x and back (+y)

    def wing(a, b):
        ang = (a - 0.5) * 1.0
        ln = 5.6 * u * (1 - 0.16 * abs(a - 0.45) ** 1.4 * 4)
        w = b * ln
        return (w * math.cos(1.02 + ang * 0.62), w * math.sin(1.02 + ang * 0.62), 0.05 * u * math.sin(b * 6) * (a - 0.5))
    grid(10, 16, wing, mat('glow'), (1, 1))

    # ---- things on the desk
    group('bin')
    bn = mat('steel2', (0.75, 0.78, 0.80))
    n = 64

    def bw(r0, r1, z0, z1, flip):
        def f(a, b):
            an = a * 2 * math.pi * (-1 if flip else 1)
            r = r0 + (r1 - r0) * b
            return (r * math.cos(an), r * math.sin(an), z0 + (z1 - z0) * b)
        return f
    grid(n, 10, bw(0.040, 0.050, 0.0, 0.100, False), bn, (0.29, 0.10))
    grid(n, 8, bw(0.0385, 0.0485, 0.003, 0.100, True), mat('dark'), (0.29, 0.10))
    T([(0.0495 * math.cos(a), 0.0495 * math.sin(a), 0.1002) for a in np.linspace(0, 2 * math.pi, 49)[:-1]], 0.0017, bn, 10, True)
    C(0.0390, 0.003, (0, 0, 0.0015), mat('dark'), seg=48, bevel=0)

    group('sheet')          # paper to rub on; u<0.5 clean, u>0.5 covered in pencil

    def sh(a, b):
        x, y = (a - 0.5) * 0.297, (b - 0.5) * 0.210
        c = max(0.0, abs(a - 0.5) * 2 - 0.82) * max(0.0, abs(b - 0.5) * 2 - 0.80)
        return (x, y, 0.0006 + 0.0005 * nz(x * 14, y * 14, 2.0) + 0.16 * c)
    grid(48, 34, sh, mat('sheet'), (1, 1))

    group('heap')           # a mound of crumbs, radius 1, height 0.45: scaled by the amount
    rh = random.Random(21)
    for i in range(260):
        r = math.sqrt(rh.random())
        a = rh.uniform(0, 2 * math.pi)
        z = 0.42 * (1 - r) ** 0.8 * rh.uniform(0.75, 1.0) + 0.02
        l_, w_ = rh.uniform(0.07, 0.17), rh.uniform(0.022, 0.040)
        d = Vector((rh.gauss(0, 1), rh.gauss(0, 1), rh.gauss(0, 0.45))).normalized()
        p = Vector((r * math.cos(a), r * math.sin(a), z))
        q = d.cross(Vector((0, 0, 1))).normalized() * rh.uniform(-0.05, 0.05)
        c = rh.uniform(0.82, 1.0)
        T([tuple(p - d * l_ / 2), tuple(p + q), tuple(p + d * l_ / 2)], w_, mat('crumb', (round(c, 1),) * 3), 6, bez=False)
    ell((0.86, 0.86, 0.33), (0, 0, 0.0), mat('crumb', (0.8, 0.8, 0.8)), (0, 0, 0), 24, 12)

    group('noodle')
    rn = random.Random(5)
    for i in range(7):
        p = [Vector((rn.uniform(-0.010, 0.010), rn.uniform(-0.008, 0.008), rn.uniform(0.0014, 0.0045)))]
        for k in range(6):
            p.append(p[-1] + Vector((rn.uniform(-0.008, 0.008), rn.uniform(-0.008, 0.008), rn.uniform(-0.0014, 0.0014))))
            p[-1].z = max(0.0012, min(0.0065, p[-1].z))
        T([tuple(a) for a in p], 0.0011, mat('noodle'), 8)

    group('feeder')         # crumb dispenser: base and lid; the hopper is glass, drawn separately
    ivory = mat('plastic', (0.72, 0.70, 0.64))
    teal = mat('plastic', (0.05, 0.22, 0.22))
    B((0.050, 0.036, 0.006), (0, 0, 0.003), teal, 0.0018, 3)
    B((0.034, 0.020, 0.012), (0, 0.006, 0.011), ivory, 0.0026, 3)
    for s in (-1, 1):
        B((0.0018, 0.030, 0.0050), (s * 0.0241, -0.001, 0.0075), teal, 0.0006)
    B((0.050, 0.0018, 0.0050), (0, -0.0171, 0.0075), teal, 0.0006)
    C(0.0150, 0.004, (0, 0.006, 0.0190), ivory, seg=40)
    C(0.0162, 0.006, (0, 0.006, 0.0905), teal, seg=40, bevel=0.0016)
    C(0.0050, 0.005, (0, 0.006, 0.0955), ivory, seg=28, bevel=0.0012)
    group('hopper')
    C(0.0152, 0.068, (0, 0.006, 0.0545), mat('glow'), seg=48, bevel=0.0005)

    group('jar')            # tumbler for collected crumbs
    grid(56, 10, bw(0.0225, 0.0265, 0.0, 0.052, False), mat('glow'), (1, 1))
    grid(56, 10, bw(0.0208, 0.0250, 0.004, 0.052, True), mat('glow'), (1, 1))
    C(0.0222, 0.0035, (0, 0, 0.0018), mat('glow'), seg=56, bevel=0.0008)

    # ---- surveillance camera
    group('camera')
    shell = mat('plastic', (0.62, 0.63, 0.62))
    B((0.030, 0.066, 0.026), (0, 0.004, 0), shell, 0.0050, 4)
    B((0.034, 0.076, 0.0018), (0, -0.002, 0.0150), shell, 0.0007, 2)
    C(0.0098, 0.012, (0, -0.032, 0), dark, (90, 0, 0), 40, 0.0014)
    C(0.0068, 0.0126, (0, -0.0325, 0), mat('fly', (0.02, 0.02, 0.05)), (90, 0, 0), 36, 0.0020)
    group('camera_led')
    C(0.0014, 0.0030, (0.0108, -0.0290, 0.0080), mat('glow', (1.0, 0.03, 0.01), 1.0), (90, 0, 0), 16, 0.0005)
    group('camera_arm')
    C(0.0042, 0.034, (0, 0.012, 0.028), dark, seg=24)
    C(0.0085, 0.008, (0, 0.012, 0.0150), shell, seg=32, bevel=0.0015)
    C(0.0170, 0.005, (0, 0.012, 0.0465), shell, seg=40, bevel=0.0012)

    # ---- the glass house: ladder of one storey (origin at its foot against the wall), toys, weapons, clasp, cover
    group('ladder')
    wire = mat('steel2', (0.95, 0.96, 0.98))
    for s in (-1, 1):
        T([(s * 0.0125, -0.0036, 0.0), (s * 0.0125, -0.0036, 0.0878)], 0.00125, wire, 10, bez=False)
        for z in (0.012, 0.074):
            C(0.0009, 0.0034, (s * 0.0125, -0.0018, z), wire, (90, 0, 0), 10, 0)
            C(0.0024, 0.0008, (s * 0.0125, -0.0005, z), wire, (90, 0, 0), 14, 0.0002)
        ell((0.0017, 0.0017, 0.0017), (s * 0.0125, -0.0036, 0.0882), mat('plastic', (0.05, 0.22, 0.22)), u=14, v=8)
    for k in range(1, 8):
        z = 0.0125 * k - 0.0002
        if z < 0.0865:
            C(0.00105, 0.0250, (0, -0.0036, z), wire, (0, 90, 0), 10, 0)
    group('ball')
    ell((0.0085, 0.0085, 0.0085), (0, 0, 0), mat('plastic', (0.78, 0.055, 0.040)), u=36, v=22)
    T([(0.00845 * math.cos(a), 0.00845 * math.sin(a), 0) for a in np.linspace(0, 2 * math.pi, 41)[:-1]], 0.0009, mat('plastic', (0.88, 0.86, 0.80)), 8, True)
    T([(0.00845 * math.cos(a), 0, 0.00845 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 41)[:-1]], 0.0009, mat('plastic', (0.88, 0.86, 0.80)), 8, True)
    group('toyblock')
    B((0.015, 0.015, 0.015), (0, 0, 0), mat('plastic', (0.80, 0.52, 0.06)), 0.0016, 4)
    for ax in range(3):
        for s in (-1, 1):
            q = [0, 0, 0]
            q[ax] = s * 0.0075
            C(0.0036, 0.0008, tuple(q), mat('plastic', (0.05, 0.22, 0.45)), ((0, 90, 0), (90, 0, 0), (0, 0, 0))[ax], 28, 0.0003)
    group('needle')         # the point is up; the eye below
    C(0.00058, 0.0270, (0, 0, -0.0015), steel, seg=12, bevel=0)
    C(0.00058, 0.0055, (0, 0, 0.01475), steel, seg=12, bevel=0, r2=0.00006)
    T([(0.00042 + 0.0, 0, -0.0150), (0.00085, 0, -0.0160), (0.00042, 0, -0.0172), (-0.00042, 0, -0.0172), (-0.00085, 0, -0.0160), (-0.00042, 0, -0.0150)], 0.00034, steel, 8, True)
    group('blade')          # as long as a toothpick, sharp as a razor
    poly([(-0.0021, -0.002), (0.0021, -0.002), (0.0021, 0.0150), (0.0004, 0.0215), (-0.0021, 0.0185)], 0.00055, steel, 0.0002)
    poly([(0.0021, -0.002), (0.0025, -0.001), (0.0025, 0.0148), (0.0004, 0.0215), (0.0021, 0.0150)], 0.00018, steel2, 0)
    poly([(-0.0024, -0.0215), (0.0024, -0.0215), (0.0028, -0.016), (0.0024, -0.0015), (-0.0024, -0.0015), (-0.0028, -0.016)], 0.0026, dark, 0.0007, seg=3)
    for z in (-0.0165, -0.0065):
        C(0.0007, 0.0029, (0, 0, z), steel2, (90, 0, 0), 14, 0.0001)
    group('eyeball')
    ell((0.0036, 0.0036, 0.0036), (0, 0, 0), mat('plastic', (0.72, 0.66, 0.62)), u=28, v=18)
    C(0.0019, 0.0004, (0, -0.00345, 0), mat('plastic', (0.10, 0.055, 0.03)), (90, 0, 0), 24, 0.0001)
    C(0.0009, 0.0003, (0, -0.00362, 0), mat('plastic', (0.004, 0.004, 0.004)), (90, 0, 0), 18, 0)
    T([(0, 0.0032, 0), (0.0004, 0.0052, -0.0005), (-0.0005, 0.0070, -0.0016), (0.0002, 0.0084, -0.0030)], 0.00055, mat('plastic', (0.34, 0.012, 0.012)), 8)
    group('putty')          # kneaded: a soft lump with the marks of fingers
    ell((0.0080, 0.0065, 0.0055), (0, 0, 0), mat('plastic', (0.30, 0.31, 0.34)), u=36, v=24, f=lambda p: 1 + 0.10 * math.sin(p[0] * 5 + 1) * math.cos(p[1] * 4) + 0.07 * math.sin(p[2] * 7 + p[0] * 3))
    group('leadgun')        # splinters of wood, a spring of wire, a barrel of rolled board: the muzzle is up
    C(0.0013, 0.0150, (0, -0.0040, 0.0035), mat('card', (0.62, 0.50, 0.36)), seg=20, bevel=0.0001)
    C(0.0008, 0.0010, (0, -0.0040, 0.0108), mat('plastic', (0.01, 0.01, 0.01)), seg=16, bevel=0)
    B((0.0036, 0.0036, 0.0130), (0, -0.0012, -0.0010), mat('card', (0.50, 0.33, 0.17)), 0.0005, 2)
    B((0.0034, 0.0085, 0.0036), (0, 0.0030, -0.0072), mat('card', (0.44, 0.28, 0.14)), 0.0006, 2, rot=(-14, 0, 0))
    T([(0.0004 + 0.0017 * math.cos(a * 1.0), -0.0040 + 0.0017 * math.sin(a * 1.0), -0.0010 + a * 0.00022) for a in np.linspace(0, 25, 60)], 0.00022, steel, 6, bez=False)
    B((0.0020, 0.0046, 0.0062), (0, 0.0028, 0.0006), dark, 0.0003, 2)
    group('lead')           # 0.3 mm in the shops; here as thick as it has to be to be seen
    C(0.00042, 0.0400, (0, 0, 0), mat('plastic', (0.045, 0.045, 0.052)), seg=10, bevel=0)
    group('bale')           # 300 g of barley straw, tied twice
    import random as _r
    _r.seed(7)
    straw = lambda k: mat('crumb', (0.62 * k, 0.45 * k, 0.17 * k))
    B((0.0300, 0.0195, 0.0180), (0, 0, 0), straw(0.55), 0.0030, 3)
    for i in range(230):
        side, u, w_ = _r.randrange(6), _r.uniform(-1, 1), _r.uniform(-1, 1)
        l, a = _r.uniform(0.006, 0.017), _r.gauss(0, 0.30)
        if side < 2: p = (u * 0.0110, w_ * 0.0095, (0.0095 if side else -0.0095)); d = (math.cos(a), math.sin(a), _r.gauss(0, 0.06))
        elif side < 4: p = (u * 0.0110, (0.0102 if side == 2 else -0.0102), w_ * 0.0085); d = (math.cos(a), _r.gauss(0, 0.06), math.sin(a))
        else: p = ((0.0150 if side == 4 else -0.0150), u * 0.0090, w_ * 0.0085); d = (1, _r.gauss(0, 0.35), _r.gauss(0, 0.35)); l *= 0.45
        q = [p[i_] + d[i_] * l / 2 for i_ in range(3)]
        p = [p[i_] - d[i_] * l / 2 for i_ in range(3)]
        T([tuple(p), tuple(q)], _r.uniform(0.00030, 0.00052), straw(_r.uniform(0.7, 1.25)), 5, bez=False)
    for x in (-0.0075, 0.0075):
        T([(x, -0.0106, -0.0098), (x, 0.0106, -0.0098), (x, 0.0106, 0.0098), (x, -0.0106, 0.0098)], 0.00062, mat('cloth', (0.50, 0.33, 0.16)), 8, True, bez=False)
    group('mikan')          # one segment, veins and all
    ora = mat('plastic', (0.86, 0.27, 0.012))
    ell((0.0078, 0.0040, 0.0042), (0, 0, 0), ora, u=36, v=22, f=lambda p: 1 - 0.28 * max(0, -p[2]) * (1 - abs(p[0])) + 0.012 * math.sin(p[0] * 26))
    for k in (-0.5, 0.0, 0.45):
        T([(-0.0070 + 0.0140 * t, 0.0040 * math.sin(math.pi * t) * (0.55 + 0.4 * abs(k)) * (1 if k >= 0 else -1), 0.0036 * math.sin(math.pi * t) * (1 - abs(k)) - 0.0004) for t in np.linspace(0.03, 0.97, 9)], 0.00022, mat('crumb', (0.95, 0.86, 0.66)), 6)
    T([(-0.0072, 0, -0.0010), (0, 0, -0.0033), (0.0072, 0, -0.0010)], 0.00050, mat('crumb', (0.95, 0.88, 0.72)), 8)
    group('heater')         # an old one with three bars behind a wire guard; it faces the desk's edge
    ena = mat('steel2', (0.88, 0.85, 0.76))
    B((0.070, 0.040, 0.010), (0, 0, 0.0060), ena, 0.0030, 3)
    for x in (-0.028, 0.028):
        for y in (-0.014, 0.014): C(0.0034, 0.0020, (x, y, 0.0010), dark, seg=20, bevel=0.0004)
    B((0.070, 0.0050, 0.092), (0, 0.0140, 0.0560), ena, 0.0020, 3)
    for x in (-0.0330, 0.0330): B((0.0050, 0.0260, 0.092), (x, 0.0030, 0.0560), ena, 0.0020, 3)
    B((0.071, 0.0290, 0.0060), (0, 0.0020, 0.1030), ena, 0.0024, 3)
    grid(12, 10, lambda u, v: (-0.030 + 0.060 * u, 0.0110 - 0.0090 * (2 * v - 1) ** 2, 0.0130 + 0.086 * v), steel)
    for k in range(9): C(0.00055, 0.0620, (0, -0.0080, 0.0180 + 0.0096 * k), wire, (0, 90, 0), 8, 0)
    for x in (-0.018, 0, 0.018): C(0.00055, 0.0860, (x, -0.0086, 0.0560), wire, seg=8, bevel=0)
    C(0.0050, 0.0040, (0.0240, -0.0210, 0.0062), dark, (90, 0, 0), 24, 0.0006)
    T([(-0.030, 0.0170, 0.0060), (-0.045, 0.030, 0.0022), (-0.062, 0.045, 0.0018), (-0.090, 0.050, 0.0018)], 0.0014, dark, 10)
    group('heatbar')
    for k in range(3):
        z = 0.0310 + 0.0250 * k
        C(0.0030, 0.0570, (0, 0.0035, z), mat('glow', (1.0, 0.42, 0.16)), (0, 90, 0), 18, 0.0004)
    group('rope')           # twice round one of them and the guard behind it
    hemp = mat('cloth', (0.62, 0.46, 0.27))
    for dz in (0, 0.0021):
        T([(0.0158, -0.0086, dz), (0.0170, 0, dz + 0.0006), (0.0158, 0.0086, dz + 0.0002), (0.0120, 0.0180, dz), (-0.0120, 0.0180, dz + 0.0004), (-0.0158, 0.0086, dz), (-0.0170, 0, dz - 0.0004), (-0.0158, -0.0086, dz + 0.0004)], 0.00105, hemp, 10, True, bez=False)
    ell((0.0024, 0.0017, 0.0022), (0.0035, -0.0098, 0.0012), hemp, u=16, v=10)
    T([(0.0035, -0.0105, 0.0010), (0.0052, -0.0118, -0.0040), (0.0046, -0.0112, -0.0090)], 0.00080, hemp, 8)
    group('cup')            # a paper cup for somebody of their size
    n = 40
    prof = [(0.0046, 0.0004), (0.0062, 0.0098), (0.0066, 0.0100), (0.0062, 0.0103), (0.0057, 0.0100), (0.0043, 0.0012)]
    grid(n, len(prof) - 1, lambda u, v: (prof[round(v * 5)][0] * math.cos(-u * 2 * math.pi), prof[round(v * 5)][0] * math.sin(-u * 2 * math.pi), prof[round(v * 5)][1]), mat('crumb', (1.05, 1.03, 0.98)))
    C(0.0045, 0.0008, (0, 0, 0.0008), mat('crumb', (1.0, 0.98, 0.93)), seg=n, bevel=0)
    T([(0.00565 * math.cos(a), 0.00565 * math.sin(a), 0.0062) for a in np.linspace(0, 2 * math.pi, 41)[:-1]], 0.00030, mat('crumb', (0.75, 0.10, 0.06)), 6, True, bez=False)
    group('clasp')          # on the edge of the left door; the lever turns about its own pin
    B((0.0100, 0.0022, 0.0150), (-0.0062, -0.0012, 0), steel2, 0.0007, 3)
    C(0.0032, 0.0030, (-0.0062, -0.0032, 0), steel, (90, 0, 0), 28, 0.0005)
    group('catch')          # on the edge of the right door
    B((0.0085, 0.0026, 0.0110), (0.0058, -0.0013, 0), steel2, 0.0007, 3)
    T([(0.0040, -0.0030, 0.0036), (0.0076, -0.0046, 0.0036), (0.0076, -0.0046, -0.0036), (0.0040, -0.0030, -0.0036)], 0.0007, steel, 8, bez=False)
    group('lever')          # from its pin toward +x
    B((0.0170, 0.0020, 0.0052), (0.0070, -0.0050, 0), steel2, 0.0009, 3)
    B((0.0046, 0.0032, 0.0066), (0.0158, -0.0056, 0), mat('plastic', (0.62, 0.045, 0.035)), 0.0012, 3)
    group('knob')           # of the hatch in the roof
    C(0.0045, 0.0040, (0, 0, 0.0020), steel2, seg=30, bevel=0.0006, r2=0.0030)
    ell((0.0062, 0.0062, 0.0045), (0, 0, 0.0070), mat('plastic', (0.05, 0.22, 0.22)), u=30, v=16)
    group('drape')          # a cloth over a box of size 1: stretched to the size of the house
    dc = mat('cloth', (0.34, 0.40, 0.52))

    def fold(a, z):
        """How far the hanging cloth stands off at the perimeter position a, z from the hem up."""
        k = 1 - z
        return 0.016 + k * (0.018 + 0.020 * nz(a * 5.0, 1.0, 2.0) + 0.012 * math.sin(a * 41 + 2.2 * nz(a * 3.0, 4.0, 0.5)) + 0.007 * nz(a * 23, z * 2.0, 7.0))

    def wallc(u, v):
        a = u * 4.0
        s = int(min(a, 3.999))
        t = a - s
        x, y = ((t - 0.5, -0.5), (0.5, t - 0.5), (0.5 - t, 0.5), (-0.5, 0.5 - t))[s]
        z = v
        # rounded corners
        r = 0.045
        cx, cy = max(-0.5 + r, min(0.5 - r, x)), max(-0.5 + r, min(0.5 - r, y))
        dx, dy = x - cx, y - cy
        l = math.hypot(dx, dy)
        if l > 1e-6:
            x, y = cx + dx / l * r, cy + dy / l * r
        nx, ny = (dx / l, dy / l) if l > 1e-6 else ((0, -1), (1, 0), (0, 1), (-1, 0))[s]
        f = fold(u, z) if u < 0.985 else fold(u, z) * (1 - (u - 0.985) / 0.015) + fold(0, z) * (u - 0.985) / 0.015
        top = min(1.0, (1 - z) * 16)
        rr = math.sqrt(max(0.0, 1 - (1 - top) ** 2))
        return (x + nx * f * rr, y + ny * f * rr, 0.004 + z * 1.006 + 0.010 * (1 - z) * nz(u * 11, 3.0, 1.0))
    grid(280, 26, wallc, dc, (1.6, 0.35))

    def topc(u, v):
        x, y = u - 0.5, v - 0.5
        r = 0.045
        cx, cy = max(-0.5 + r, min(0.5 - r, x)), max(-0.5 + r, min(0.5 - r, y))
        dx, dy = x - cx, y - cy
        l = math.hypot(dx, dy)
        if l > r:
            x, y = cx + dx / l * r, cy + dy / l * r
        e = min(1.0, min(0.5 - abs(x), 0.5 - abs(y)) * 14)
        return (x, y, 1.010 + 0.006 * nz(x * 7, y * 7, 3.0) * e - 0.010 * e * (1 - 4 * x * x) * (1 - 4 * y * y))
    grid(44, 30, topc, dc, (0.5, 0.3))
    group('watchcam')       # a household camera on its foot, looking along -y; origin under the foot
    wh = mat('plastic', (0.80, 0.80, 0.78))
    C(0.0190, 0.0050, (0, 0, 0.0025), wh, seg=56, bevel=0.0016)
    C(0.0060, 0.0140, (0, 0, 0.0110), wh, seg=30, bevel=0.0010)
    ell((0.0170, 0.0170, 0.0170), (0, 0, 0.0310), wh, u=48, v=30)
    C(0.0120, 0.0040, (0, -0.0142, 0.0310), dark, (90, 0, 0), 48, 0.0012)
    C(0.0058, 0.0030, (0, -0.0160, 0.0310), mat('fly', (0.02, 0.02, 0.05)), (90, 0, 0), 32, 0.0012)
    group('watchcam_led')
    C(0.0009, 0.0012, (0.0082, -0.0160, 0.0310), mat('glow', (0.1, 1.0, 0.25), 1.0), (90, 0, 0), 12, 0.0002)

    # ---- the durability test: a small gas pistol (origin in the grip, the barrel along +y), its slide, the board they are pinned to
    gun, rough, grey = mat('steel2', (0.115, 0.118, 0.128)), mat('dark', (0.85, 0.85, 0.88)), mat('steel2', (0.42, 0.43, 0.45))
    side = lambda pts, th, m, bev, x=0.0, seg=3: poly(pts, th, m, bev, (x, 0, 0), (0, 0, 90), seg)      # outline in the y-z plane
    group('pistol')
    side([(-0.030, 0.036), (0.022, 0.036), (0.016, 0.012), (0.004, -0.055), (-0.040, -0.052), (-0.033, 0.000), (-0.036, 0.022)], 0.0262, rough, 0.0052, seg=4)
    for s in (-1, 1):
        side([(-0.027, 0.022), (0.012, 0.022), (-0.001, -0.046), (-0.034, -0.044)], 0.0030, mat('dark', (0.55, 0.55, 0.57)), 0.0008, s * 0.0128)
        for i in range(11):
            z = 0.016 - 0.0055 * i
            B((0.0012, 0.030, 0.0016), (s * 0.0146, -0.008 - 0.0018 * i, z), rough, 0.0003, rot=(11, 0, 0))
        C(0.0024, 0.0012, (s * 0.0139, -0.010, 0.0285), grey, (0, 90, 0), 24, 0.0003)
    side([(-0.034, 0.030), (0.100, 0.030), (0.103, 0.034), (0.103, 0.041), (-0.034, 0.041)], 0.0208, rough, 0.0012)
    for i in range(3):
        B((0.0236, 0.0042, 0.0050), (0, 0.066 + 0.0095 * i, 0.0318), rough, 0.0006)
    T([(0, 0.019, 0.030), (0, 0.0205, 0.010), (0, 0.027, 0.0055), (0, 0.044, 0.0060), (0, 0.0515, 0.0140), (0, 0.054, 0.030)], 0.0027, rough, 12)
    T([(0, 0.0285, 0.030), (0, 0.0300, 0.0215), (0, 0.0352, 0.0135)], 0.0021, grey, 10)
    C(0.0046, 0.020, (0, 0.109, 0.0505), gun, (90, 0, 0), 28, 0.0005)
    C(0.0052, 0.0050, (0, 0.1185, 0.0505), mat('plastic', (0.82, 0.24, 0.02)), (90, 0, 0), 28, 0.0008)
    C(0.0013, 0.0060, (0, 0.1235, 0.0505), steel, (90, 0, 0), 16, 0.0002)
    B((0.0255, 0.0420, 0.0060), (0, -0.0195, -0.0572), rough, 0.0020, 3, rot=(4, 0, 0))
    B((0.0060, 0.0100, 0.0075), (0, -0.0385, 0.0470), grey, 0.0016, 3, rot=(-24, 0, 0))
    for s in (-1, 1):
        B((0.0022, 0.0200, 0.0030), (s * 0.0112, 0.0060, 0.0372), grey, 0.0008, 2)
    group('gunslide')
    side([(-0.034, 0.0412), (0.112, 0.0412), (0.112, 0.0560), (0.108, 0.0610), (-0.030, 0.0610), (-0.034, 0.0570)], 0.0232, gun, 0.0022, seg=4)
    for s in (-1, 1):
        for i in range(8):
            B((0.0011, 0.0011, 0.0140), (s * 0.0117, -0.0290 + 0.0030 * i, 0.0505), rough, 0.0002, rot=(-12, 0, 0))
    B((0.0016, 0.0280, 0.0088), (0.0112, 0.0340, 0.0545), mat('dark', (0.18, 0.18, 0.19)), 0.0004)
    B((0.0009, 0.0240, 0.0060), (0.0116, 0.0340, 0.0540), steel2, 0.0003)
    B((0.0030, 0.0056, 0.0044), (0, 0.1045, 0.0628), rough, 0.0006)
    for s in (-1, 1):
        B((0.0052, 0.0072, 0.0050), (s * 0.0052, -0.0265, 0.0630), rough, 0.0006)
        C(0.0009, 0.0004, (s * 0.0050, -0.0302, 0.0636), mat('paper'), (90, 0, 0), 14, 0)
    C(0.0009, 0.0004, (0, 0.1016, 0.0634), mat('paper'), (90, 0, 0), 14, 0)
    group('board')          # origin at the foot of its face; leans back by 6 degrees
    lean = math.radians(6)
    up = lambda h, off=0.0: (off * math.cos(lean) + h * math.sin(lean), 0.0045 + h * math.cos(lean) - off * math.sin(lean))
    B((0.136, 0.092, 0.0045), (0, 0.016, 0.00225), steel2, 0.0010)
    cork, gr = mat('paper', (0.62, 0.40, 0.215)), mat('green', (0.9, 0.95, 0.9))
    y, z = up(0.060, 0.0050)
    B((0.106, 0.010, 0.120), (0, y, z), cork, 0.0005, rot=(-6, 0, 0))
    for s in (-1, 1):
        y, z = up(0.060, 0.0045)
        B((0.0075, 0.0150, 0.1275), (s * 0.0565, y, z), gr, 0.0012, 3, rot=(-6, 0, 0))
        T([(s * 0.050, 0.055, 0.0045), (s * 0.050, up(0.098, 0.012)[0], up(0.098, 0.012)[1])], 0.0030, steel2, 12, bez=False)
        for y in (-0.022, 0.054):
            C(0.0042, 0.0026, (s * 0.060, y, 0.0056), steel, seg=6, bevel=0.0004)
        for h in (0.004, 0.118):
            y, z = up(h, -0.0036)
            C(0.0020, 0.0014, (s * 0.0565, y, z), steel, (84, 0, 0), 18, 0.0003)
    y, z = up(0.1235, 0.0045)
    B((0.1205, 0.0150, 0.0075), (0, y, z), gr, 0.0012, 3, rot=(-6, 0, 0))

    # ---- the pit is cleared by suction: a mouth on a ribbed hose that comes down from above
    def lathe(prof, m, seg=64, uv=(6, 1)):
        ln = [0.0]
        for (r0, z0), (r1, z1) in zip(prof, prof[1:]):
            ln.append(ln[-1] + math.hypot(r1 - r0, z1 - z0))

        def f(u, v):
            t = v * ln[-1]
            i = max(0, min(len(prof) - 2, next((k for k in range(1, len(ln)) if ln[k] >= t - 1e-9), len(ln) - 1) - 1))
            k = (t - ln[i]) / max(ln[i + 1] - ln[i], 1e-9)
            r, z = prof[i][0] + (prof[i + 1][0] - prof[i][0]) * k, prof[i][1] + (prof[i + 1][1] - prof[i][1]) * k
            return (r * math.cos(2 * math.pi * u), r * math.sin(2 * math.pi * u), z)
        return grid(seg, 3 * (len(prof) - 1), f, m, uv)
    rub = mat('dark', (1.25, 1.2, 1.15))
    group('nozzle')         # origin in the middle of its mouth
    lathe([(0.0540, 0.0), (0.0600, 0.0), (0.0590, 0.006), (0.0530, 0.022), (0.0490, 0.034), (0.0490, 0.040)], rub)
    lathe([(0.0440, 0.060), (0.0450, 0.034), (0.0500, 0.018), (0.0540, 0.0)], mat('dark', (0.35, 0.33, 0.32)))
    C(0.0520, 0.0240, (0, 0, 0.0510), steel2, seg=64, bevel=0.0016)
    C(0.0528, 0.0060, (0, 0, 0.0480), mat('plastic', (0.80, 0.48, 0.03)), seg=64, bevel=0.0010)
    for i in range(8):
        a = i / 8 * 2 * math.pi
        C(0.0026, 0.0020, (0.0526 * math.cos(a), 0.0526 * math.sin(a), 0.0580), steel, (0, 90, math.degrees(a)), 6, 0.0003)
    for s in (-1, 1):
        T([(s * 0.050, 0, 0.044), (s * 0.074, 0, 0.046), (s * 0.074, 0, 0.066), (s * 0.050, 0, 0.068)], 0.0034, steel2, 12)
    group('hose')           # 30 mm of it, going up
    lathe([(0.0415 + 0.0042 * (0.5 - 0.5 * math.cos(2 * math.pi * k / 8)), 0.030 * k / 24) for k in range(25)], rub, 48, (6, 1))

    # ---- simple building blocks
    group('rod')            # radius 1, height 1, along z
    C(1.0, 1.0, (0, 0, 0.5), steel2, seg=20, bevel=0)
    group('slab')           # unit cube, sharp: panels
    B((1, 1, 1), (0, 0, 0), mat('glow'), 0)
    group('block')          # unit cube, rounded, cardboard
    B((1, 1, 1), (0, 0, 0), card, 0.02, 3)


def export(path):
    bpy.context.view_layer.update()
    dg = bpy.context.evaluated_depsgraph_get()
    head, VB, IB = [], [], []
    nv = ni = 0
    rng = np.random.default_rng(1)
    rays = rng.normal(size=(56, 3))
    rays /= np.linalg.norm(rays, axis=1, keepdims=True)
    for name, objs in GROUP.items():
        P, N, U, K, C_, I = [], [], [], [], [], []
        base = 0
        for o in objs:
            ev = o.evaluated_get(dg)
            me = ev.to_mesh()
            me.calc_loop_triangles()
            nl = len(me.loops)
            vi = np.empty(nl, np.int32)
            me.loops.foreach_get('vertex_index', vi)
            co = np.empty(len(me.vertices) * 3, np.float32)
            me.vertices.foreach_get('co', co)
            mw = np.array(o.matrix_world)
            co = co.reshape(-1, 3) @ mw[:3, :3].T + mw[:3, 3]
            nr = np.array([tuple(c.vector) for c in me.corner_normals], np.float32) if len(me.corner_normals) else np.zeros((nl, 3), np.float32)
            nr = nr @ np.linalg.inv(mw[:3, :3])
            nr /= np.linalg.norm(nr, axis=1, keepdims=True) + 1e-12
            uv = np.zeros(nl * 2, np.float32)
            if me.uv_layers.active:
                me.uv_layers.active.data.foreach_get('uv', uv)
            uv = uv.reshape(-1, 2)
            tr = np.empty(len(me.loop_triangles) * 3, np.int32)
            me.loop_triangles.foreach_get('loops', tr)
            m = o.data.materials[0]
            rec = np.concatenate([co[vi], np.round(nr, 3), np.round(uv, 6)], 1)
            un, inv = np.unique(np.round(rec, 7), axis=0, return_inverse=True)
            P.append(un[:, :3]), N.append(un[:, 3:6]), U.append(un[:, 6:8])
            K.append(np.full(len(un), m['mat'], np.uint32) | (np.uint32(int(m['glow'] * 255)) << 16))
            C_.append(np.tile(np.array(list(m['tint']), np.float32), (len(un), 1)))
            I.append(inv.reshape(-1)[tr] + base)
            base += len(un)
            ev.to_mesh_clear()
        P, N, U, K, C_, I = (np.concatenate(a) for a in (P, N, U, K, C_, I))
        # occlusion by the prop itself
        ext = float(np.linalg.norm(P.max(0) - P.min(0)))
        ao = np.ones(len(P), np.float32)
        if name not in ('tape', 'slab', 'wing', 'rod', 'block', 'hopper', 'jar', 'sheet', 'camera_led', 'watchcam_led', 'needle', 'lead'):
            tree = BVHTree.FromPolygons([tuple(p) for p in P], [tuple(int(x) for x in t) for t in I.reshape(-1, 3)])
            reach, eps = ext * 0.45, ext * 2e-4
            key = {}
            for i in range(len(P)):
                k = (tuple(np.round(P[i], 6)), tuple(np.round(N[i], 1)))
                if k in key:
                    ao[i] = key[k]
                    continue
                n = N[i]
                s = w = 0.0
                o_ = Vector(P[i] + n * eps)
                for r in rays:
                    c = float(r @ n)
                    if c < 0:
                        r, c = -r, -c
                    if c < 0.05:
                        continue
                    h = tree.ray_cast(o_, Vector(r), reach)
                    w += c
                    s += c * (1.0 if h[3] is None else min(1.0, h[3] / reach) ** 0.7)
                ao[i] = key[k] = s / max(w, 1e-6)
        ao = np.maximum(ao, 0.72 if name == 'cage' else 0.45 if name == 'ram' else 0.12)
        q = np.stack([P[:, 0], P[:, 2], -P[:, 1]], 1).astype('<f4')
        n = np.stack([N[:, 0], N[:, 2], -N[:, 1]], 1)
        a = np.abs(n).sum(1, keepdims=True) + 1e-9
        oct_ = n[:, :2] / a
        neg = n[:, 2:3] < 0
        fold = (1 - np.abs(oct_[:, ::-1])) * np.where(oct_ >= 0, 1, -1)
        oct_ = np.where(neg, fold, oct_)
        on = np.clip(np.round(oct_ * 32767), -32767, 32767).astype(np.int16).view(np.uint16).astype(np.uint32)
        rec = np.zeros(len(q), np.dtype([('p', '<f4', 3), ('n', '<u4'), ('uv', '<f4', 2), ('k', '<u4'), ('c', '<u4')]))
        rec['p'], rec['n'], rec['uv'] = q, on[:, 0] | (on[:, 1] << 16), U
        rec['k'] = K | (np.clip(ao * 255, 0, 255).astype(np.uint32) << 8)
        c = np.clip(C_ * 255 + 0.5, 0, 255).astype(np.uint32)
        rec['c'] = c[:, 0] | (c[:, 1] << 8) | (c[:, 2] << 16) | (255 << 24)
        VB.append(rec.tobytes()), IB.append(I.astype('<u4').tobytes())
        head.append(struct.pack('<24sIIII3f3f', name.encode(), nv, len(q), ni, len(I), *q.min(0), *q.max(0)))
        print(f'{name:12s} {len(q):6d} verts {len(I) // 3:6d} tris  ao {ao.min():.2f}..{ao.mean():.2f}')
        nv += len(q)
        ni += len(I)
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sIII', b'KMSH', len(head), nv, ni) + b''.join(head) + b''.join(VB) + b''.join(IB))
    print(path, nv, 'verts', ni // 3, 'tris', os.path.getsize(path), 'bytes')


def pics(which):
    """Shop pictures: products on nothing, soft studio light."""
    from PIL import Image
    sl = Image.open(os.environ.get('KESHII_SLEEVES', f'{OUT}/../sleeves.png')).convert('RGB')

    def sleeve_mat(n, name):
        w, h = sl.width // 5, sl.height // 4
        x, y = n % 5 * w, n // 5 * h
        q = sl.crop((x, y, x + w, y + h)).resize((1024, 440))
        im = bpy.data.images.new(name, 1024, 440)
        a = np.asarray(q, np.float32)[::-1] / 255
        im.pixels.foreach_set(np.concatenate([a, np.ones((440, 1024, 1), np.float32)], -1).ravel())
        im.pack()
        m = Mat(name)
        t = m.n('ShaderNodeTexImage')
        t.image = im
        b = [k for k in m.m.node_tree.nodes if k.type == 'BSDF_PRINCIPLED']
        b = b[0] if b else m.n('ShaderNodeBsdfPrincipled')
        m.link(t.outputs[0], b.inputs['Base Color'])
        b.inputs['Roughness'].default_value = 0.42
        o = [k for k in m.m.node_tree.nodes if k.type == 'OUTPUT_MATERIAL']
        o = o[0] if o else m.n('ShaderNodeOutputMaterial')
        m.link(b.outputs[0], o.inputs['Surface'])
        return m.m

    def wrapped(n, loc, rot=(0, 0, 0), h=0.041, w=0.0318, d=0.0178, z=0.0205):
        o = box('sleeve%d' % n, (w, d, h), loc, sleeve_mat(n, 'sl%d_%d' % (n, len(bpy.data.objects))), 0.0008, 2, rot)
        me = o.data
        uv = me.uv_layers.active.data
        for p in me.polygons:
            for li in p.loop_indices:
                c = me.vertices[me.loops[li].vertex_index].co
                f = p.normal
                u = (0.5 + c.x / 0.0956) if abs(f.y) > 0.5 else (0.75 + c.y / 0.0956 if f.x > 0 else 0.25 - c.y / 0.0956)
                uv[li].uv = (u % 1.0, c.z / h + 0.5)
        return o

    def studio(scale, loc=(0, 0, 0), yaw=28, pitch=-14, dist=6.0):
        s = bpy.context.scene
        s.render.film_transparent = True
        s.view_settings.view_transform = 'AgX'
        k = scale
        area('kl', k * 1.6, k * 1.6, (loc[0] - k * 1.4, loc[1] - k * 1.8, loc[2] + k * 2.0), loc, k * k * 62, (1.0, 0.97, 0.93), 'key', visible=False)
        area('fl', k * 2.0, k * 2.4, (loc[0] + k * 2.0, loc[1] - k * 1.0, loc[2] + k * 0.8), loc, k * k * 26, (0.86, 0.93, 1.0), 'env', visible=False)
        area('rl', k * 0.6, k * 2.4, (loc[0] + k * 0.6, loc[1] + k * 2.0, loc[2] + k * 1.2), loc, k * k * 40, (1.0, 1.0, 1.0), 'env', visible=False)
        world_color((0.75, 0.78, 0.82), 0.45)
        a, b = math.radians(yaw), math.radians(pitch)
        d = k * dist
        cam = (loc[0] - math.sin(a) * math.cos(b) * d, loc[1] - math.cos(a) * math.cos(b) * d, loc[2] - math.sin(b) * d)
        camera('c', cam, pitch, yaw, math.degrees(2 * math.atan(0.62 / dist)))

    clear = lambda n, c=(0.93, 0.97, 0.97), r=0.03: glass(n, c, r)

    def glass(n, c, r):
        m = Mat(n)
        b = [k for k in m.m.node_tree.nodes if k.type == 'BSDF_PRINCIPLED']
        b = b[0] if b else m.n('ShaderNodeBsdfPrincipled')
        b.inputs['Base Color'].default_value = (*c, 1)
        b.inputs['Roughness'].default_value = r
        b.inputs['Transmission Weight'].default_value = 1.0
        b.inputs['IOR'].default_value = 1.45
        o = [k for k in m.m.node_tree.nodes if k.type == 'OUTPUT_MATERIAL']
        o = o[0] if o else m.n('ShaderNodeOutputMaterial')
        m.link(b.outputs[0], o.inputs['Surface'])
        return m.m

    def thin(n, c):
        """A sheet too thin to bend light: see-through with a reflection on top."""
        m = Mat(n)
        t, g, x, f = m.n('ShaderNodeBsdfTransparent'), m.n('ShaderNodeBsdfGlossy'), m.n('ShaderNodeMixShader'), m.n('ShaderNodeFresnel')
        t.inputs[0].default_value = (*c, 1)
        g.inputs['Roughness'].default_value = 0.04
        f.inputs['IOR'].default_value = 1.5
        m.link(f.outputs[0], x.inputs[0]), m.link(t.outputs[0], x.inputs[1]), m.link(g.outputs[0], x.inputs[2])
        o = [k for k in m.m.node_tree.nodes if k.type == 'OUTPUT_MATERIAL']
        o = o[0] if o else m.n('ShaderNodeOutputMaterial')
        m.link(x.outputs[0], o.inputs['Surface'])
        return m.m

    def acryl(w, d, h):
        g, e = thin('acryl', (0.95, 0.985, 0.98)), plain('acryl_edge', (0.50, 0.74, 0.70), 0.2)
        t = 0.0035
        for x, y, a, b in ((-w / 2, 0, t, d), (w / 2, 0, t, d), (0, -d / 2, w, t), (0, d / 2, w, t)):
            box('p', (a, b, h), (x, y, h / 2), g, 0.0004)
        box('p', (w, d, t), (0, 0, t / 2), g, 0.0004)
        for x in (-w / 2, w / 2):
            box('e', (t * 1.1, d + t, t * 0.6), (x, 0, h), e, 0.0002)
        for y in (-d / 2, d / 2):
            box('e', (w + t, t * 1.1, t * 0.6), (0, y, h), e, 0.0002)

    GROUP.clear()
    CUR[0] = 'pic'
    GROUP['pic'] = []
    white = plain('rubber', (0.86, 0.85, 0.82), 0.55)
    if which == 'noodle':
        paperm = surf('cup', 'Paper001', 'acg', 14.0, (0.80, 0.77, 0.70), 1.0, metal=0.0, nstr=0.3, seed=1)
        cyl('cup', 0.037, 0.100, (0, 0, 0.05), paperm, seg=96, bevel=0.001, r2=0.049)
        rad = lambda z: 0.037 + 0.12 * z + 0.00025
        for z0, z1, c in ((0.022, 0.036, (0.50, 0.035, 0.025)), (0.041, 0.062, (0.80, 0.44, 0.05)), (0.067, 0.081, (0.50, 0.035, 0.025))):
            cyl('band', rad(z0), z1 - z0, (0, 0, (z0 + z1) / 2), plain('band%d' % (c[0] * 100), c, 0.35), seg=96, bevel=0, r2=rad(z1))
        tube('rim', [(0.0495 * math.cos(a), 0.0495 * math.sin(a), 0.1005) for a in np.linspace(0, 2 * math.pi, 65)[:-1]], 0.0016, paperm, 12, True)
        lidm = plain('lid', (0.74, 0.74, 0.72), 0.32, 0.55)
        cyl('lid', 0.0502, 0.0010, (0, 0, 0.1022), lidm, seg=96, bevel=0.0003)
        box('tab', (0.016, 0.014, 0.0006), (0.0, -0.0535, 0.1016), lidm, 0.002, 3, (18, 0, 0))
        studio(0.112, (0, 0, 0.050), 20, -15)
    elif which == 'drink':
        pet, water = clear('pet', (0.96, 0.99, 1.0), 0.02), glass('tea', (0.90, 0.62, 0.22), 0.0)
        prof = [(0.000, 0.026), (0.004, 0.0315), (0.012, 0.0325), (0.10, 0.0325), (0.135, 0.0325), (0.160, 0.0250), (0.178, 0.0135), (0.196, 0.0130)]
        for (z0, r0), (z1, r1) in zip(prof, prof[1:]):
            cyl('b', r0, z1 - z0, (0, 0, (z0 + z1) / 2), water, seg=72, bevel=0, r2=r1)
        cyl('label', 0.0330, 0.062, (0, 0, 0.085), plain('label', (0.05, 0.24, 0.13), 0.35), seg=96, bevel=0)
        cyl('label2', 0.0331, 0.010, (0, 0, 0.070), plain('label2', (0.86, 0.84, 0.74), 0.35), seg=96, bevel=0)
        cyl('label3', 0.0331, 0.004, (0, 0, 0.106), plain('label2', (0.86, 0.84, 0.74), 0.35), seg=96, bevel=0)
        capm = plain('cap', (0.80, 0.80, 0.78), 0.4)
        cyl('cap', 0.0150, 0.016, (0, 0, 0.204), capm, seg=72, bevel=0.0012)
        for i in range(36):
            a = i / 36 * 2 * math.pi
            box('rib', (0.0009, 0.0009, 0.0125), (0.0151 * math.cos(a), 0.0151 * math.sin(a), 0.2035), capm, 0, rot=(0, 0, math.degrees(a)))
        studio(0.185, (0, 0, 0.106), 16, -8)
    elif which == 'eraser':
        box('body', (0.030, 0.016, 0.070), (0, 0, 0.035), white, 0.0016, 4)
        wrapped(0, (0, 0, 0.0205))
        studio(0.066, (0, 0, 0.035), 30, -14)
    elif which == 'sleeve':
        for i, (n, x, y, a) in enumerate(((13, -0.030, 0.012, 14), (7, 0.0, 0.0, -8), (4, 0.031, 0.010, 20))):
            wrapped(n, (x, y, 0.0205), (0, 0, a))
            box('hole', (0.0296, 0.0156, 0.0006), (x, y, 0.0410), plain('hole', (0.05, 0.05, 0.05), 0.8), 0, rot=(0, 0, a))
        studio(0.098, (0, 0, 0.018), 12, -22)
    elif which.startswith('tank'):
        # the plans of native/src/game/tank.h
        n = int(which[4])
        w, d, fl, lad = ((0.30, 0.150, 2, ((-0.105, 0), (0.0, 0), (0.070, 0))),
                         (0.38, 0.150, 2, ((-0.140, 0), (-0.010, 0), (0.105, 0))),
                         (0.48, 0.160, 3, ((-0.190, 0), (-0.070, 0), (0.040, 0), (0.145, 0), (-0.130, 1), (0.0, 1), (0.120, 1))),
                         (0.56, 0.170, 4, ((-0.210, 0), (-0.030, 0), (0.150, 0), (-0.150, 1), (0.030, 1), (0.210, 1), (-0.120, 2), (0.0, 2), (0.120, 2))))[n - 1]
        h = 0.088 * fl
        acryl(w, d, h)
        g, e, wire = bpy.data.materials['acryl'], bpy.data.materials['acryl_edge'], plain('wire', (0.50, 0.51, 0.53), 0.25, 1.0)
        for k in range(1, fl):
            z = 0.088 * k - 0.0015
            box('floor', (w - 0.004, d - 0.030, 0.003), (0, -0.015, z), g, 0.0002)
            box('floor', (w - 0.004, 0.0012, 0.0032), (0, -d / 2 + 0.002, z), e, 0.0001)
            x = -w / 2 + 0.002
            for lx in [q[0] for q in lad if q[1] == k - 1] + [w / 2 + 0.019]:
                if lx - 0.021 - x > 0.002:
                    box('floor', (lx - 0.021 - x, 0.030, 0.003), ((x + lx - 0.021) / 2, d / 2 - 0.015, z), g, 0.0002)
                x = lx + 0.021
        for lx, k in lad:
            for s_ in (-1, 1):
                cyl('rail', 0.0013, 0.088, (lx + s_ * 0.0125, d / 2 - 0.0056, 0.088 * k + 0.044), wire, seg=12, bevel=0)
            for r in range(1, 8):
                cyl('rung', 0.0011, 0.025, (lx, d / 2 - 0.0056, 0.088 * k + 0.0125 * r), wire, (0, 90, 0), 10, 0)
        if n == 4:
            frost = clear('frost', (0.93, 0.96, 0.96), 0.55)
            for s_ in (-1, 1):
                box('wall', (0.0024, d - 0.046, 0.085), (s_ * (w / 2 - 0.100), 0.023, 0.264 + 0.0425), frost, 0.0002)
        rnd = random.Random(n)
        for k in range(fl):
            m = max(1, round(w / 0.17))
            for i in range(m):
                x, y = (i - (m - 1) / 2) * w * 0.82 / m + rnd.uniform(-0.02, 0.02), rnd.uniform(-0.35, -0.05) * d
                box('body', (0.030, 0.016, 0.070), (x, y, 0.088 * k + 0.0365), white, 0.0016, 4, (0, 0, rnd.uniform(-25, 25)))
        studio(0.58, (0, 0, 0.174), 22, -14)
    elif which == 'pellets':
        # a pinch of steel dust in a vial: a thousand of them
        tube_, st, cap = clear('vial', (0.97, 1.0, 1.0), 0.01), plain('st', (0.66, 0.67, 0.69), 0.22, 1.0), plain('cap', (0.80, 0.22, 0.02), 0.4)
        cyl('vial', 0.0070, 0.0300, (0, 0, 0.0155), tube_, seg=72, bevel=0.0010)
        cyl('air', 0.0060, 0.0262, (0, 0, 0.0160), tube_, seg=72, bevel=0.0006)
        cyl('cap', 0.0076, 0.0085, (0, 0, 0.0345), cap, seg=72, bevel=0.0009)
        for i in range(30):
            a = i / 30 * 2 * math.pi
            box('rib', (0.0006, 0.0006, 0.0068), (0.0077 * math.cos(a), 0.0077 * math.sin(a), 0.0342), cap, 0, rot=(0, 0, math.degrees(a)))
        rnd = random.Random(5)
        import bmesh as bm_
        b = bm_.new()
        for i in range(1000):
            if i < 880:
                r, a = 0.0055 * math.sqrt(rnd.random()), rnd.random() * 2 * math.pi
                p = (r * math.cos(a), r * math.sin(a), 0.0036 + rnd.random() * 0.0040 * (1.15 - r / 0.0055))
            else:
                p = (rnd.gauss(0.0085, 0.0062), rnd.gauss(-0.0135, 0.0030), 0.0004)
            bm_.ops.create_icosphere(b, subdivisions=1, radius=0.00042, matrix=Matrix.Translation(p))
        me = bpy.data.meshes.new('beads')
        b.to_mesh(me)
        for q in me.polygons:
            q.use_smooth = True
        me.materials.append(st)
        link(bpy.data.objects.new('beads', me))
        studio(0.0345, (0.002, 0, 0.0185), 18, -20)
    elif which == 'needles':
        st = plain('st', (0.62, 0.63, 0.65), 0.18, 1.0)
        for i in range(10):
            a = -22 + i * 4.9
            x = -0.0145 + i * 0.0032
            cyl('n', 0.00062, 0.033, (x, 0.0004 * (i % 3), 0.0185), st, (0, a * 0.55, 0), 16, 0)
            t = math.radians(a * 0.55)
            cyl('t', 0.00062, 0.0055, (x + math.sin(t) * 0.01925, 0.0004 * (i % 3), 0.0185 + math.cos(t) * 0.01925), st, (0, a * 0.55, 0), 16, 0, 0.00004)
        box('card', (0.044, 0.0008, 0.017), (0, 0.0022, 0.0085), plain('card', (0.05, 0.13, 0.30), 0.5), 0.0010, 3)
        box('band', (0.044, 0.0012, 0.0030), (0, -0.0004, 0.0110), plain('band', (0.80, 0.78, 0.70), 0.5), 0.0004)
        studio(0.032, (0, 0, 0.0200), 14, -10)
    elif which == 'blade':
        st, dk = plain('st', (0.62, 0.63, 0.65), 0.14, 1.0), plain('dk', (0.05, 0.05, 0.055), 0.4)
        CUR[0] = 'pic'
        GROUP['pic'] = []
        for o in (poly([(-0.0021, -0.002), (0.0021, -0.002), (0.0021, 0.0150), (0.0004, 0.0215), (-0.0021, 0.0185)], 0.00055, st, 0.0002),
                  poly([(-0.0024, -0.0215), (0.0024, -0.0215), (0.0028, -0.016), (0.0024, -0.0015), (-0.0024, -0.0015), (-0.0028, -0.016)], 0.0026, dk, 0.0007, seg=3)):
            o.rotation_euler = (0, math.radians(32), 0)
        studio(0.0255, (0, 0, 0), 16, -12)
    elif which == 'cover':
        cl = plain('cl', (0.10, 0.14, 0.24), 0.95)
        for k in range(4):
            def f(u, v, k=k):
                x, y = (u - 0.5) * (0.17 - 0.004 * k), (v - 0.5) * (0.12 - 0.003 * k)
                e = min(1.0, min(u, 1 - u) * 22, min(v, 1 - v) * 16)
                r = math.sqrt(max(0.0, 1 - (1 - e) ** 2))
                return (x + 0.0020 * nz(y * 40, k * 3.1, 1.0), y + 0.0020 * nz(x * 40, k * 2.3, 5.0), k * 0.0085 + 0.0085 * r + 0.0030 * nz(x * 22, y * 22, k * 4.0) * e)
            grid(90, 70, f, cl, (1, 1))

            def f2(u, v, k=k):
                a = u * 4
                t = a - int(min(a, 3.999))
                q = ((t, 0), (1, t), (1 - t, 1), (0, 1 - t))[int(min(a, 3.999))]
                p = f(*q)
                return (p[0], p[1], k * 0.0085 - 0.001 + (p[2] - k * 0.0085 + 0.001) * v)
            grid(240, 1, f2, cl, (1, 1))
        studio(0.135, (0, 0, 0.014), 28, -26)
    elif which == 'watchcam':
        wh, dk = plain('wh', (0.80, 0.80, 0.78), 0.35), plain('dk', (0.02, 0.02, 0.025), 0.2)
        cyl('foot', 0.0190, 0.0050, (0, 0, 0.0025), wh, seg=96, bevel=0.0016)
        cyl('neck', 0.0060, 0.0140, (0, 0, 0.0110), wh, seg=48, bevel=0.0010)
        ell((0.0170, 0.0170, 0.0170), (0, 0, 0.0310), wh, u=96, v=60)
        cyl('eye', 0.0120, 0.0040, (0, -0.0142, 0.0310), dk, (90, 0, 0), 96, 0.0012)
        cyl('lens', 0.0058, 0.0030, (0, -0.0160, 0.0310), plain('ln', (0.02, 0.03, 0.09), 0.05), (90, 0, 0), 64, 0.0012)
        studio(0.047, (0, 0, 0.0240), 24, -10)
    elif which.startswith('good'):
        n = int(which[4:])
        box('body', (0.030, 0.016, 0.070), (0, 0, 0.035), white, 0.0016, 4)
        wrapped(n, (0, 0, 0.0205))
        studio(0.062, (0, 0, 0.035), 26, -12)
        render_png(f'{OUT}/pic_{which}.png', 256, 256, 40)
        return
    elif which == 'feeder':
        ivory, teal = plain('ivory', (0.76, 0.74, 0.67), 0.35), plain('teal', (0.05, 0.26, 0.26), 0.3)
        box('base', (0.050, 0.036, 0.006), (0, 0, 0.003), teal, 0.0018, 4)
        box('neck', (0.034, 0.020, 0.012), (0, 0.006, 0.011), ivory, 0.0026, 4)
        for s_ in (-1, 1):
            box('rim', (0.0018, 0.036, 0.0060), (s_ * 0.0241, 0, 0.0080), teal, 0.0007)
        box('rim', (0.050, 0.0018, 0.0060), (0, -0.0171, 0.0080), teal, 0.0007)
        cyl('hopper', 0.0152, 0.068, (0, 0.006, 0.0525), thin('hop', (0.96, 0.985, 0.98)), seg=72, bevel=0.0005)
        rh = random.Random(2)
        for i in range(420):
            a, r, z = rh.uniform(0, 2 * math.pi), 0.0135 * math.sqrt(rh.random()), rh.uniform(0.020, 0.062)
            box('c', (0.0030, 0.0009, 0.0009), (r * math.cos(a), 0.006 + r * math.sin(a), z), white, 0.0003, 1, tuple(rh.uniform(0, 180) for _ in range(3)))
        for i in range(60):
            box('c', (0.0032, 0.0010, 0.0010), (rh.uniform(-0.021, 0.021), rh.uniform(-0.015, -0.006), 0.0068 + rh.random() * 0.002), white, 0.0003, 1, (0, 0, rh.uniform(0, 180)))
        cyl('lid', 0.0166, 0.007, (0, 0.006, 0.0900), teal, seg=72, bevel=0.0018)
        cyl('knob', 0.0052, 0.006, (0, 0.006, 0.0960), ivory, seg=48, bevel=0.0014)
        studio(0.096, (0, 0, 0.047), 24, -16)
    render_png(f'{OUT}/pic_{which}.png', 512, 512, 48)


PICS = ['noodle', 'drink', 'eraser', 'sleeve', 'tank2', 'tank3', 'tank4', 'feeder', 'needles', 'blade', 'cover', 'watchcam', 'tank1'] + ['good%d' % i for i in range(20)]

if __name__ == '__main__':
    if sys.argv[1] == 'pics':
        for n in sys.argv[2:] or PICS:
            reset()
            common.box_cache = {}
            pics(n)
    if sys.argv[1] == 'mesh':
        bpy.ops.wm.read_factory_settings(use_empty=True)
        build()
        export(f'{OUT}/props.kmsh')
