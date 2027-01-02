"""Two pictures that are looked at once: the chair that is taken, and the road out.

usage: python3 stills.py chair|road [samples]      writes $KESHII_OUT/still_<name>.png (2:1)
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

OUT = os.environ.get('KESHII_OUT', '.')
HDRI = os.environ.get('KESHII_SRC', '.') + '/hdri'


def chair():
    rnd = random.Random(5)
    carpet = surf('carpet', 'terry_cloth', 'ph', 2.6, (0.16, 0.18, 0.20), 0.9, nstr=0.5, seed=1, sat=0.3)
    panel = surf('panel', 'wood_table_large', 'ph', 0.9, (0.42, 0.30, 0.22), 0.9, rough_mul=0.7, coat=0.25, seed=2, sat=0.7)
    wall = surf('wall', 'white_plaster_02', 'ph', 0.6, (0.62, 0.60, 0.55), 0.8, nstr=0.3, seed=3)
    leather = plain('leather', (0.020, 0.014, 0.012), 0.34, coat=0.25)
    leather2 = plain('leather_seam', (0.012, 0.009, 0.008), 0.5)
    steel = plain('steel', (0.45, 0.45, 0.46), 0.22, 1.0)
    dark = plain('dark', (0.015, 0.015, 0.017), 0.4)
    suit = surf('suit', 'terry_cloth', 'ph', 14.0, (0.050, 0.055, 0.075), 0.9, nstr=0.35, seed=4, sat=0.4)
    skin = plain('skin', (0.52, 0.30, 0.21), 0.45)
    hair = plain('hair', (0.045, 0.040, 0.038), 0.42)
    slat = plain('slat', (0.62, 0.60, 0.55), 0.45)
    paper = plain('paper', (0.80, 0.78, 0.72), 0.6)
    box('floor', (7, 8, 0.05), (0, 0, -0.025), carpet, 0)
    box('ceiling', (7, 8, 0.05), (0, 0, 2.62), wall, 0)
    for sx in (-1, 1):
        box('side', (0.1, 8, 2.6), (sx * 2.55, 0, 1.3), panel, 0)
        for k in range(9):
            box('batten', (0.02, 0.035, 2.6), (sx * 2.495, -3.4 + k * 0.62, 1.3), panel, 0.004)
    # the window wall, blinds half open; the light comes from behind whoever sits there
    y = 2.6
    box('sill', (5.0, 0.12, 0.78), (0, y, 0.39), panel, 0.004)
    box('head', (5.0, 0.12, 0.30), (0, y, 2.45), wall, 0)
    for x in (-2.0, -0.98, 0.0, 0.98, 2.0):
        box('post', (0.055, 0.09, 1.55), (x, y, 1.55), dark, 0.003)
    for i in range(38):
        box('slat', (4.7, 0.030, 0.0012), (0, y - 0.09, 0.82 + i * 0.040), slat, 0, rot=(38, 0, 0))
    for x in (-1.9, -0.6, 0.6, 1.9):
        cyl('cord', 0.0012, 1.55, (x, y - 0.09, 1.56), slat, seg=8, bevel=0)
    # his desk, seen from the visitor's side
    box('desk_top', (1.95, 0.92, 0.045), (0, 0.75, 0.735), panel, 0.006, 3)
    box('desk_front', (1.80, 0.03, 0.62), (0, 0.36, 0.38), panel, 0.004)
    for sx in (-1, 1):
        box('desk_side', (0.05, 0.84, 0.70), (sx * 0.90, 0.75, 0.355), panel, 0.004)
    box('blotter', (0.62, 0.42, 0.006), (0.0, 0.70, 0.761), leather2, 0.002)
    box('sheet', (0.21, 0.297, 0.0012), (0.05, 0.70, 0.7648), paper, 0, rot=(0, 0, 8))
    box('plate', (0.24, 0.045, 0.055), (0.42, 0.42, 0.786), steel, 0.004, rot=(18, 0, 0))
    r, ms = 0, 0
    # a phone, a cup, a stamp
    box('phone', (0.17, 0.20, 0.045), (-0.62, 0.66, 0.780), dark, 0.008, 3)
    tube('handset', [(-0.69, 0.60, 0.815), (-0.69, 0.66, 0.828), (-0.69, 0.72, 0.815)], 0.017, dark)
    cyl('cup', 0.036, 0.08, (0.66, 0.80, 0.798), paper, seg=48, bevel=0.003)
    cyl('stamp', 0.011, 0.075, (-0.30, 0.58, 0.796), panel, seg=32, bevel=0.003)
    # the chair, turned to the window: only its back is seen, the crown of a head above it, an elbow beside it
    cx, cy = 0.0, 1.62
    def pad(name, size, loc, mat, bev, rot=(0, 0, 0)):
        o = box(name, size, loc, mat, bev, 8, rot)
        smooth(o)
        return o
    pad('back', (0.66, 0.15, 0.90), (cx, cy, 1.02), leather, 0.070, (5, 0, 0))
    pad('back_rim', (0.70, 0.075, 0.94), (cx, cy + 0.045, 1.02), leather, 0.036, (5, 0, 0))
    for k in range(4):
        pad('seam', (0.55, 0.012, 0.010), (cx, cy - 0.077 + 0.0, 0.74 + k * 0.18), leather2, 0.004, (5, 0, 0))
    for i in range(3):
        for k in range(4):
            pad('button', (0.022, 0.010, 0.022), (cx - 0.17 + i * 0.17, cy - 0.080, 0.74 + k * 0.18), leather2, 0.004, (5, 0, 0))
    pad('head_rest', (0.46, 0.15, 0.20), (cx, cy + 0.035, 1.47), leather, 0.07, (5, 0, 0))
    pad('seat', (0.62, 0.60, 0.14), (cx, cy + 0.30, 0.50), leather, 0.06)
    for sx in (-1, 1):
        pad('arm', (0.085, 0.44, 0.060), (cx + sx * 0.385, cy + 0.27, 0.735), leather, 0.026)
        tube('arm_stay', [(cx + sx * 0.385, cy + 0.10, 0.70), (cx + sx * 0.385, cy + 0.10, 0.52), (cx + sx * 0.28, cy + 0.20, 0.46)], 0.015, steel)
    cyl('column', 0.030, 0.36, (cx, cy + 0.28, 0.26), steel, seg=32)
    for k in range(5):
        a = k * 2 * math.pi / 5 + 0.3
        tube('foot', [(cx, cy + 0.28, 0.11), (cx + 0.32 * math.cos(a), cy + 0.28 + 0.32 * math.sin(a), 0.065)], 0.020, steel, bez=False)
        cyl('wheel', 0.028, 0.030, (cx + 0.32 * math.cos(a), cy + 0.28 + 0.32 * math.sin(a), 0.030), dark, (90, 0, math.degrees(a)), 32)
    # somebody
    bpy.ops.mesh.primitive_uv_sphere_add(segments=64, ring_count=32, radius=1, location=(cx + 0.012, cy + 0.150, 1.585))
    o = bpy.context.object
    o.scale = (0.082, 0.102, 0.118)
    o.data.materials.append(hair)
    bpy.ops.object.shade_smooth()
    for sx in (-1, 1):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=32, ring_count=16, radius=1, location=(cx + 0.012 + sx * 0.083, cy + 0.165, 1.555))
        o = bpy.context.object
        o.scale = (0.012, 0.022, 0.034)
        o.data.materials.append(skin)
        bpy.ops.object.shade_smooth()
    tube('sleeve', [(cx + 0.30, cy + 0.20, 1.12), (cx + 0.43, cy + 0.12, 0.86), (cx + 0.40, cy + 0.42, 0.80)], 0.052, suit)
    tube('hand', [(cx + 0.40, cy + 0.41, 0.80), (cx + 0.395, cy + 0.50, 0.79)], 0.030, skin)
    world_hdri(f'{HDRI}/kloofendal_misty_morning_puresky_2k.hdr', 3.4, 200, 'env')
    area('fill', 2.4, 1.2, (0, -2.6, 2.4), (0, 1, 0.9), 16, (1.0, 0.90, 0.78), 'prac')
    s = bpy.context.scene
    camera('cam', (-0.16, -2.55, 1.46), -3.4, 0, 47, dof=4.15, fstop=2.2)
    s.view_settings.look = 'None'
    return -0.35


def road():
    rnd = random.Random(11)
    asphalt = surf('asphalt', 'worn_concrete_floor', 'ph', 0.35, (0.20, 0.20, 0.215), 0.9, rough_mul=0.9, nstr=1.0, seed=1, sat=0.2)
    earth = surf('earth', 'concrete_layers_02', 'ph', 0.12, (0.15, 0.13, 0.07), 0.8, nstr=1.0, seed=2, sat=0.6)
    paint = surf('paint', 'white_plaster_02', 'ph', 1.5, (0.66, 0.66, 0.62), 0.9, nstr=0.5, seed=3)
    rail = surf('rail', 'rusty_metal_04', 'ph', 1.0, (0.62, 0.62, 0.60), 0.9, metal=0.6, seed=4, sat=0.5)
    pole = surf('pole', 'concrete_wall_006', 'ph', 0.8, (0.36, 0.35, 0.33), 0.8, seed=5, sat=0.3)
    wire = plain('wire', (0.01, 0.01, 0.01), 0.6)
    blade = plain('grass', (0.105, 0.115, 0.030), 0.55)
    blade2 = plain('grass_dry', (0.230, 0.180, 0.080), 0.6)
    leaf = plain('leaf', (0.018, 0.026, 0.012), 0.8)
    def bend(y):      # the road swings to the right and over a rise
        return 0.00011 * max(y - 18, 0) ** 2 * 1.4
    def lift(y):
        return -0.0042 * max(y - 30, 0) + 0.000010 * max(y - 30, 0) ** 2
    def strip(name, x0, x1, dz, mat, y0=-6, y1=260, n=150, dash=None):
        bm = bmesh.new()
        rows = []
        for i in range(n + 1):
            y = y0 + (y1 - y0) * (i / n) ** 1.7
            rows.append((y, bm.verts.new((x0 + bend(y), y, lift(y) + dz)), bm.verts.new((x1 + bend(y), y, lift(y) + dz))))
        for a, b in zip(rows, rows[1:]):
            if dash and (a[0] % dash) > dash * 0.55:
                continue
            bm.faces.new((a[1], a[2], b[2], b[1]))
        me = bpy.data.meshes.new(name)
        bm.to_mesh(me)
        bm.free()
        o = link(bpy.data.objects.new(name, me))
        me.materials.append(mat)
        box_uv(o)
        return o
    strip('road', -2.9, 2.9, 0.0, asphalt)
    strip('line_l', -2.62, -2.50, 0.004, paint), strip('line_r', 2.50, 2.62, 0.004, paint)
    strip('line_c', -0.06, 0.06, 0.004, paint, n=420, dash=9.0)
    strip('verge_l', -60, -2.9, -0.03, earth), strip('verge_r', 2.9, 70, -0.03, earth)
    # grass: a few tufts, many times
    tufts = []
    for k in range(7):
        bm = bmesh.new()
        r = random.Random(k)
        for i in range(46):
            a, d, h, w = r.uniform(0, 2 * math.pi), abs(r.gauss(0, 0.085)), r.uniform(0.10, 0.42) * (1.35 if k > 4 else 1), r.uniform(0.0022, 0.0050)
            bx, by, la, ln = d * math.cos(a), d * math.sin(a), r.uniform(0, 2 * math.pi), r.uniform(0.05, 0.35)
            prev = None
            for j in range(5):
                t = j / 4
                cx, cy, cz = bx + ln * h * t * t * math.cos(la), by + ln * h * t * t * math.sin(la), h * t * (1 - 0.22 * t * ln)
                ww = w * (1 - t) + 0.0003
                p = (bm.verts.new((cx - ww * math.sin(la), cy + ww * math.cos(la), cz)), bm.verts.new((cx + ww * math.sin(la), cy - ww * math.cos(la), cz)))
                if prev:
                    bm.faces.new((prev[0], prev[1], p[1], p[0]))
                prev = p
        me = bpy.data.meshes.new('tuft%d' % k)
        bm.to_mesh(me)
        bm.free()
        me.materials.append(blade2 if k in (2, 5) else blade)
        tufts.append(me)
    for i in range(16000):
        y = -2 + 110 * rnd.random() ** 2.3
        side = rnd.choice((-1, 1))
        x = side * (3.02 + abs(rnd.gauss(0, 1.0)) * (1.4 + y * 0.10))
        o = link(bpy.data.objects.new('t', rnd.choice(tufts)))
        o.location = (x + bend(y), y, lift(y) - 0.04)
        k = rnd.uniform(0.7, 1.7)
        o.rotation_euler, o.scale = (0, 0, rnd.uniform(0, 6.28)), (k, k, k * rnd.uniform(0.7, 1.2))
    # a rail on the outside of the bend, poles with their wires
    for i in range(46):
        y = 6 + i * 4.0
        cyl('post', 0.055, 0.72, (-3.35 + bend(y), y, lift(y) + 0.33), rail, seg=16)
    strip('rail1', -3.30, -3.28, 0.62, rail, 6, 186, 90)
    pts = [(-3.29, 0)]
    bm = bmesh.new()
    prev = None
    for i in range(120):
        y = 6 + 180 * i / 119
        r = [bm.verts.new((-3.29 + bend(y) + dx, y, lift(y) + z)) for dx, z in ((0, 0.44), (0.045, 0.50), (0.0, 0.56), (0.045, 0.62), (0, 0.70))]
        if prev:
            for a in range(4):
                bm.faces.new((prev[a], prev[a + 1], r[a + 1], r[a]))
        prev = r
    me = bpy.data.meshes.new('beam')
    bm.to_mesh(me)
    bm.free()
    me.materials.append(rail)
    o = link(bpy.data.objects.new('beam', me))
    box_uv(o)
    tops = []
    for i in range(9):
        y = 9 + i * 27
        x = 4.4 + bend(y)
        cyl('pole', 0.13, 8.6, (x, y, lift(y) + 4.25), pole, seg=24, r2=0.09)
        box('arm', (1.5, 0.08, 0.09), (x, y, lift(y) + 7.9), pole, 0.004), box('arm', (1.1, 0.08, 0.09), (x, y, lift(y) + 7.3), pole, 0.004)
        tops.append((x, y, lift(y)))
    for a, b in zip(tops, tops[1:]):
        for dx, h in ((-0.7, 7.98), (0.0, 7.98), (0.7, 7.98), (-0.5, 7.38), (0.5, 7.38)):
            tube('wire', [(a[0] + dx, a[1], a[2] + h), ((a[0] + b[0]) / 2 + dx, (a[1] + b[1]) / 2, (a[2] + b[2]) / 2 + h - 0.55), (b[0] + dx, b[1], b[2] + h)], 0.012, wire, 6)
    # woods along the fields
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=3, radius=1)
    r = random.Random(3)
    for q in bm.verts:
        q.co *= 1 + 0.22 * r.uniform(-1, 1)
    crown = bpy.data.meshes.new('crown')
    bm.to_mesh(crown)
    bm.free()
    crown.materials.append(leaf)
    for i in range(420):
        y = rnd.uniform(70, 250)
        side = rnd.choice((-1, 1, 1))
        x = side * rnd.uniform(16 + y * 0.10, 34 + y * 0.35) + bend(y)
        o = link(bpy.data.objects.new('tree', crown))
        h = rnd.uniform(2.2, 5.2)
        o.location, o.scale, o.rotation_euler = (x, y, lift(y) + h * 0.7), (h * rnd.uniform(0.5, 0.8), h * rnd.uniform(0.5, 0.8), h), (0, 0, rnd.uniform(0, 6))
    world_hdri(f'{HDRI}/qwantani_dawn_4k.hdr', 1.25, float(os.environ.get('ROT', '40')), 'env')
    # the morning mist lies in the hollows
    m = bpy.data.materials.new('mist')
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out, vs = nt.nodes.new('ShaderNodeOutputMaterial'), nt.nodes.new('ShaderNodeVolumePrincipled')
    vs.inputs['Density'].default_value, vs.inputs['Anisotropy'].default_value = 0.0075, 0.62
    vs.inputs['Color'].default_value = (0.95, 0.90, 0.86, 1)
    nt.links.new(vs.outputs[0], out.inputs['Volume'])
    o = box('mist', (900, 1200, 9), (0, 560, 1.2), m, 0)
    box('far', (4000, 4000, 1), (0, 1900, -8.5), earth, 0)
    camera('cam', (0.35, -3.2, 1.52), -1.2, float(os.environ.get('YAW', '2')), 58).data.clip_end = 4000
    return 0.15


if __name__ == '__main__':
    which = sys.argv[1]
    reset(int(sys.argv[2]) if len(sys.argv) > 2 else 96)
    ev = {'chair': chair, 'road': road}[which]()
    w = int(os.environ.get('W', '2048'))
    render_png(f'{OUT}/still_{which}.png', w, w // 2, None, ev)
