"""The inspector's room at night: a desk under one lamp, the tank stands in the middle of it (drawn in real time).

The tank floor is the origin; the desk top lies 125 mm below. The surroundings are rendered once, all around, from the tank
centre (`pano`), and the desk top once more from straight above (`desk`) because the player gets close to it.

usage: python3 home.py preview|pano|desk|probe|proxy
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

CENTRE = (0.0, 0.0, 0.06)
DESK = -0.125
DW, DD = 1.50, 0.94
FLOOR, CEIL = -0.85, 1.55


def city(path, w=1600, h=900):
    """Night view out of focus: dark blue, a few hundred soft discs of light in rows."""
    rnd = np.random.default_rng(12)
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    sky = np.stack([0.010 + 0.012 * (y / h), 0.016 + 0.018 * (y / h), 0.036 + 0.026 * (y / h)], -1)
    img = sky.copy()
    pal = np.array([[1.0, 0.62, 0.26], [1.0, 0.80, 0.52], [0.75, 0.88, 1.0], [1.0, 0.25, 0.12], [0.35, 1.0, 0.6]])
    for _ in range(330):
        cx, cy = rnd.uniform(0, w), h * (0.50 + 0.45 * rnd.beta(1.3, 1.6))
        r = rnd.uniform(5, 19)
        c = pal[rnd.choice(5, p=[0.42, 0.30, 0.16, 0.08, 0.04])] * rnd.uniform(0.12, 1.0) ** 2 * 1.6
        x0, x1, y0, y1 = int(max(cx - r - 2, 0)), int(min(cx + r + 3, w)), int(max(cy - r - 2, 0)), int(min(cy + r + 3, h))
        d = np.hypot(x[y0:y1, x0:x1] - cx, y[y0:y1, x0:x1] - cy)
        a = np.clip(r - d + 0.5, 0, 1) * (0.75 + 0.25 * (d / r) ** 4)
        img[y0:y1, x0:x1] += a[..., None] * c
    im = bpy.data.images.new('city', w, h, float_buffer=True)
    im.colorspace_settings.name = 'Non-Color'
    im.pixels.foreach_set(np.concatenate([img[::-1], np.ones((h, w, 1), np.float32)], -1).astype(np.float32).ravel())
    im.pack()
    return im


def curtain(name, x0, x1, y, z0, z1, mat, folds=9, depth=0.045):
    n = folds * 10
    bm = bmesh.new()
    rows = []
    for k in range(9):
        z = z0 + (z1 - z0) * k / 8
        r = []
        for i in range(n + 1):
            t = i / n
            a = math.sin(t * folds * 2 * math.pi + 0.5 * math.sin(k * 0.6 + t * 5)) * depth * (1.0 - 0.35 * k / 8)
            r.append(bm.verts.new((x0 + (x1 - x0) * t + 0.01 * math.sin(k * 1.1 + i), y + a, z)))
        rows.append(r)
    for a, b in zip(rows, rows[1:]):
        for i in range(n):
            bm.faces.new((a[i], a[i + 1], b[i + 1], b[i]))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = link(bpy.data.objects.new(name, me))
    me.materials.append(mat)
    box_uv(o)
    return o


TALL = []


def tall(*objs):
    for o in objs:
        TALL.extend(o if isinstance(o, (list, tuple)) else [o])


def build():
    wood = surf('desk_wood', 'wood_table_large', 'ph', 0.95, (0.80, 0.80, 0.78), 1.75, rough_mul=0.85, rough_add=0.02, nstr=0.8, scratches=0.5, prints=0.6, coat=0.06, seed=70, sat=0.55)
    wood2 = surf('shelf_wood', 'wood_table_large', 'ph', 0.8, (0.72, 0.64, 0.56), 1.3, seed=71, sat=0.6)
    floor_m = surf('floor_wood', 'wood_table_large', 'ph', 0.55, (0.80, 0.70, 0.58), 1.5, rough_mul=0.8, seed=72, sat=0.6)
    wall = surf('wallpaper', 'white_plaster_02', 'ph', 0.7, (0.80, 0.77, 0.70), 0.80, nstr=0.35, age=0.35, grime=0.35, stain=0.0, dust=0.2, seed=73)
    ceil = surf('ceiling', 'white_plaster_02', 'ph', 0.5, (0.86, 0.84, 0.80), 0.85, nstr=0.2, seed=74)
    fabric = surf('curtain', 'terry_cloth', 'ph', 5.0, (0.20, 0.26, 0.32), 0.9, nstr=0.6, seed=75, sat=0.4)
    sheet = surf('bedding', 'terry_cloth', 'ph', 3.0, (0.62, 0.64, 0.68), 0.95, nstr=0.4, seed=76, sat=0.2)
    dark = plain('dark_plastic', (0.02, 0.02, 0.022), 0.4)
    alu = surf('alu', 'Metal032', 'acg', 3.0, (0.50, 0.50, 0.50), 0.8, metal=1.0, seed=77)
    enamel = plain('lamp_paint', (0.035, 0.075, 0.065), 0.28, coat=0.5)
    inside = plain('lamp_inside', (0.86, 0.85, 0.82), 0.35)
    white = plain('white_paint', (0.72, 0.71, 0.68), 0.45)
    card = surf('cardboard', 'Cardboard004', 'acg', 3.0, (0.92, 0.90, 0.92), 0.7, metal=0.0, sat=0.62, seed=78)

    # desk -------------------------------------------------------------------------------
    box('desk', (DW, DD, 0.034), (0, 0, DESK - 0.017), wood, 0.004, 3)
    for sx in (-1, 1):
        for sy in (-1, 1):
            box('desk_leg', (0.045, 0.045, 0.70), (sx * (DW / 2 - 0.05), sy * (DD / 2 - 0.05), DESK - 0.034 - 0.35), wood2, 0.004)
    # the lamp reaches over from the back left
    lx, ly = -0.56, 0.33
    head = Vector((-0.15, 0.04, 0.50))
    aim = (Vector((0.0, -0.05, 0.0)) - head).normalized()
    tall(cyl('lamp_base', 0.075, 0.020, (lx, ly, DESK + 0.010), enamel, seg=64, bevel=0.004))
    knee = Vector((lx - 0.02, ly + 0.05, 0.34))
    back = head - aim * 0.085
    tall(tube('lamp_arm1', [(lx, ly, DESK + 0.02), (lx, ly, DESK + 0.05), tuple(knee)], 0.006, alu, bez=False))
    tall(tube('lamp_arm2', [tuple(knee), tuple(back)], 0.006, alu, bez=False))
    tall(cyl('lamp_knee', 0.013, 0.030, tuple(knee), dark, (90, 0, 40), 32, 0.002))
    q = aim.to_track_quat('Z', 'Y').to_euler()
    rot = tuple(math.degrees(a) for a in q)
    tall(cyl('lamp_shade', 0.034, 0.090, tuple(head - aim * 0.045), enamel, rot, 64, 0.001, r2=0.070))
    tall(cyl('lamp_in', 0.0675, 0.002, tuple(head - aim * 0.004), inside, rot, 64, 0))
    tall(cyl('lamp_bulb', 0.030, 0.006, tuple(head + aim * 0.000), emissive('bulb', (1.0, 0.74, 0.44), 38.0), rot, 48, 0.002))
    TALL[-1].lightgroup = 'key'

    # far corners of the desk
    try:
        r, ms = model('alarm_clock_01', (0.47, 0.34, DESK + 0.066), (0, 0, -118), 1.0)
        tall(ms)
        r, ms = model('stationery_supplies', (-0.33, 0.385, DESK + 0.037), (0, 0, 24), 1.0, only='Cylinder.100')
        tall(ms)
    except Exception as ex_:
        print('model import', ex_)
    books = ((0.62, 0.34, 0.020, (0.30, 0.055, 0.045)), (0.622, 0.338, 0.026, (0.05, 0.10, 0.16)), (0.618, 0.342, 0.016, (0.46, 0.38, 0.22)), (0.625, 0.335, 0.030, (0.10, 0.15, 0.09)))
    z = DESK
    for i, (x, y, h, c) in enumerate(books):
        m = surf('book%d' % i, 'Paper006', 'acg', 7.0, c, 1.3, metal=0.0, seed=80 + i, sat=0.3)
        pg = surf('pages', 'Paper001', 'acg', 9.0, (0.80, 0.74, 0.62), 0.9, metal=0.0, seed=90)
        a = (-14, 6, 21, 2)[i]
        tall(box('book', (0.150, 0.212, h), (x, y, z + h / 2), m, 0.0012, rot=(0, 0, a)))
        tall(box('book_pages', (0.146, 0.206, h - 0.005), (x + 0.004, y - 0.004, z + h / 2), pg, 0.0008, rot=(0, 0, a)))
        z += h
    mug = plain('mug', (0.55, 0.57, 0.55), 0.18, coat=0.6)
    tall(cyl('mug', 0.039, 0.088, (0.64, 0.06, DESK + 0.044), mug, seg=72, bevel=0.003))
    tall(cyl('mug_in', 0.0355, 0.003, (0.64, 0.06, DESK + 0.0865), plain('coffee', (0.02, 0.010, 0.006), 0.1), seg=72, bevel=0))
    tall(tube('mug_ear', [(0.676, 0.06, DESK + 0.070), (0.706, 0.06, DESK + 0.066), (0.706, 0.06, DESK + 0.030), (0.676, 0.06, DESK + 0.022)], 0.0055, mug))

    # room ---------------------------------------------------------------------------------
    box('floor', (4.2, 5.0, 0.05), (0, -0.9, FLOOR - 0.025), floor_m, 0)
    box('ceiling', (4.2, 5.0, 0.05), (0, -0.9, CEIL + 0.025), ceil, 0)
    wx0, wx1, wz0, wz1 = -1.05, 0.75, 0.06, 1.20
    yb = 1.05
    box('wall_b0', (2.1 + wx0, 0.08, 2.5), ((-2.1 + wx0) / 2, yb + 0.04, 0.35), wall, 0)
    box('wall_b1', (2.1 - wx1, 0.08, 2.5), ((2.1 + wx1) / 2, yb + 0.04, 0.35), wall, 0)
    box('wall_b2', (wx1 - wx0, 0.08, CEIL - wz1), ((wx0 + wx1) / 2, yb + 0.04, (CEIL + wz1) / 2), wall, 0)
    box('wall_b3', (wx1 - wx0, 0.08, wz0 - FLOOR), ((wx0 + wx1) / 2, yb + 0.04, (wz0 + FLOOR) / 2), wall, 0)
    box('wall_l', (0.08, 5.0, 2.5), (-1.84, -0.9, 0.35), wall, 0)
    box('wall_r', (0.08, 5.0, 2.5), (1.84, -0.9, 0.35), wall, 0)
    box('wall_f', (4.2, 0.08, 2.5), (0, -3.0, 0.35), wall, 0)
    for z in (wz0, wz1):
        box('sash', (wx1 - wx0 + 0.04, 0.05, 0.035), ((wx0 + wx1) / 2, yb + 0.03, z), alu, 0.003)
    for x in (wx0, (wx0 + wx1) / 2, wx1):
        box('sash', (0.035, 0.05, wz1 - wz0), (x, yb + 0.03, (wz0 + wz1) / 2), alu, 0.003)
    box('sill', (wx1 - wx0 + 0.10, 0.14, 0.02), ((wx0 + wx1) / 2, yb - 0.02, wz0 - 0.02), wood2, 0.003)
    night = Mat('night')
    t = night.n('ShaderNodeTexImage')
    t.image = city('')
    e = night.n('ShaderNodeEmission')
    e.inputs['Strength'].default_value = 1.3
    night.link(t.outputs[0], e.inputs['Color'])
    out = [n for n in night.m.node_tree.nodes if n.type == 'OUTPUT_MATERIAL']
    out = out[0] if out else night.n('ShaderNodeOutputMaterial')
    night.link(e.outputs[0], out.inputs['Surface'])
    pl = plane('night', 3.4, 1.9, ((wx0 + wx1) / 2, yb + 0.42, (wz0 + wz1) / 2 - 0.05), night.m, (90, 0, 0))
    for l in pl.data.uv_layers.active.data:
        l.uv = (l.uv[0], l.uv[1])
    me = pl.data
    for p in me.polygons:
        for li in p.loop_indices:
            c = me.vertices[me.loops[li].vertex_index].co
            me.uv_layers.active.data[li].uv = (c.x / 3.4 + 0.5, c.y / 1.9 + 0.5)
    pl.lightgroup = 'prac'
    curtain('curtain_l', wx0 - 0.22, wx0 + 0.26, yb - 0.09, FLOOR + 0.25, wz1 + 0.12, fabric, 7)
    curtain('curtain_r', wx1 - 0.20, wx1 + 0.24, yb - 0.09, FLOOR + 0.25, wz1 + 0.12, fabric, 6)
    tube('rod', [(wx0 - 0.32, yb - 0.09, wz1 + 0.14), (wx1 + 0.32, yb - 0.09, wz1 + 0.14)], 0.010, alu, bez=False)
    # ceiling lamp, turned low
    cyl('ceil_lamp', 0.24, 0.07, (0.25, -0.70, CEIL - 0.035), emissive('ceil', (1.0, 0.82, 0.60), 3.2), seg=72, bevel=0.02).lightgroup = 'env'
    # left: shelf with cartons and books
    for z in (-0.40, 0.02, 0.44, 0.86):
        box('shelf', (0.30, 1.10, 0.022), (-1.63, 0.20, z), wood2, 0.002)
    for y in (-0.35, 0.75):
        box('shelf_side', (0.30, 0.022, 1.95), (-1.63, y, 0.02), wood2, 0.002)
    rnd = random.Random(4)
    for z in (-0.39, 0.03, 0.45):
        y = -0.28
        while y < 0.62:
            w = rnd.uniform(0.018, 0.045) if rnd.random() < 0.8 else 0.20
            h = rnd.uniform(0.17, 0.27) if w < 0.1 else rnd.uniform(0.12, 0.22)
            c = rnd.choice(((0.30, 0.06, 0.05), (0.06, 0.09, 0.16), (0.42, 0.36, 0.24), (0.09, 0.13, 0.08), (0.45, 0.45, 0.43), (0.20, 0.13, 0.08)))
            box('sb', (0.17, w, h), (-1.60, y + w / 2, z + 0.001 + h / 2), card if w > 0.1 else plain('sb%d' % int(sum(c) * 100), c, 0.55), 0.002, rot=(rnd.uniform(-2, 2), 0, 0))
            y += w + (0.002 if rnd.random() < 0.85 else 0.05)
    # right: low cabinet with an old television
    box('cabinet', (0.42, 1.0, 0.42), (1.58, 0.25, FLOOR + 0.21), wood2, 0.004)
    try:
        model('television_02', (1.58, 0.25, FLOOR + 0.42), (0, 0, -90), 1.0)
    except Exception as ex_:
        print('model import', ex_)
    # behind the player: chair, bed, door
    seat = surf('seat', 'terry_cloth', 'ph', 6.0, (0.07, 0.075, 0.08), 0.8, nstr=0.8, seed=79, sat=0.1)
    box('seat', (0.46, 0.44, 0.06), (0.05, -0.92, -0.42), seat, 0.02, 4)
    box('seat_back', (0.44, 0.05, 0.46), (0.05, -1.15, -0.08), seat, 0.02, 4, (-8, 0, 0))
    cyl('seat_post', 0.025, 0.36, (0.05, -0.92, -0.62), alu, seg=32)
    cyl('seat_foot', 0.26, 0.03, (0.05, -0.92, FLOOR + 0.02), dark, seg=5, bevel=0.01)
    box('bed', (1.05, 1.95, 0.24), (1.15, -1.95, FLOOR + 0.12), wood2, 0.01)
    box('mattress', (1.00, 1.90, 0.16), (1.15, -1.95, FLOOR + 0.32), sheet, 0.05, 5)
    o = box('quilt', (1.06, 1.30, 0.09), (1.15, -2.15, FLOOR + 0.43), surf('quilt', 'terry_cloth', 'ph', 2.0, (0.18, 0.24, 0.30), 0.9, nstr=0.5, seed=81, sat=0.3), 0.04, 5)
    box('pillow', (0.50, 0.32, 0.11), (1.15, -1.18, FLOOR + 0.45), sheet, 0.05, 5, (0, 0, 7))
    box('door', (0.80, 0.03, 1.98), (-0.95, -2.95, FLOOR + 0.99), surf('door', 'wood_table_large', 'ph', 0.7, (0.42, 0.34, 0.27), 0.7, seed=82), 0.004)
    cyl('knob', 0.026, 0.05, (-0.64, -2.91, FLOOR + 0.98), alu, (90, 0, 0), 32, 0.006)

    # light -------------------------------------------------------------------------------
    a = area('key', 0.055, 0.055, tuple(head + aim * 0.006), (0.0, -0.05, 0.0), 4.6, (1.0, 0.78, 0.52), 'key')
    area('ceiling', 0.42, 0.42, (0.25, -0.70, CEIL - 0.09), (0.25, -0.70, FLOOR), 26.0, (1.0, 0.84, 0.64), 'env')
    area('window', 1.5, 1.0, ((wx0 + wx1) / 2, yb - 0.02, (wz0 + wz1) / 2), (0, -0.4, -0.3), 13.0, (0.42, 0.62, 1.0), 'prac')
    world_color((0.02, 0.025, 0.035), 0.02)


if __name__ == '__main__':
    mode = sys.argv[1]
    if mode == 'proxy':
        sys.modules['common'].PROXY = True
    reset()
    build()
    s = bpy.context.scene
    if mode == 'preview':
        w, spp = 800, 10
        for i, (loc, yaw, pitch) in enumerate((((0, -0.50, 0.24), 0, -20), ((0.05, 0.42, 0.18), 180, -10), ((0.36, -0.20, 0.10), -60, -2))):
            camera('cam%d' % i, loc, pitch, yaw, 62)
            render_png(f'{OUT}/prev_home_{i}.png', w, int(w * 0.46), spp)
    elif mode == 'pano':
        n = int(sys.argv[2]) if len(sys.argv) > 2 else 6144
        pano_exr(f'{OUT}/home_pano.exr', CENTRE, n, n // 2, int(sys.argv[3]) if len(sys.argv) > 3 else 40)
    elif mode == 'desk':
        for o in TALL:
            o.visible_camera = False
        cd = bpy.data.cameras.new('ortho')
        cd.type, cd.ortho_scale = 'ORTHO', DW
        o = link(bpy.data.objects.new('ortho', cd))
        o.location = (0, 0, DESK + 0.40)
        s.camera = o
        w = int(sys.argv[2]) if len(sys.argv) > 2 else 3584
        render_exr(f'{OUT}/home_desk.exr', w, int(round(w * DD / DW / 4)) * 4, int(sys.argv[3]) if len(sys.argv) > 3 else 40)
    elif mode == 'probe':
        pano_exr(f'{OUT}/probe_home_mid.exr', (0.0, 0.0, 0.05), 256, 128, 96)
        pano_exr(f'{OUT}/probe_home_desk.exr', (0.0, -0.27, DESK + 0.06), 256, 128, 96)
    elif mode == 'proxy':
        cam = camera('cam', (0, -0.5, 0.24), -20, 0, 54)
        s.render.resolution_x, s.render.resolution_y = 3456, 1460
        export_meta(f'{OUT}/home_v1.json', cam)
        export_proxy(f'{OUT}/home.kprx', CENTRE, near=9.0, min_size=0.02, skip=('pages',))
