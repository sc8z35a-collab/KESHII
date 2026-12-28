"""Disposal pit: a stained concrete basin in a basement, press on the left, lift on the right.

usage: python3 pit.py preview|final|wide|probe [age 0|1] [width] [spp]
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

EYE = (0.0, -0.46, 0.34)
PITCH = -23.0
HFOV = 78.0


def build(age=1.0):
    A = float(age)
    B = 0.25 + 0.75 * A            # the pit is never pristine
    conc = surf('pit_floor', 'dirty_concrete', 'ph', 1.5, (0.80, 0.80, 0.78), 0.95, age=B, grime=0.9, stain=1.0, dust=0.55, mold=0.35, rust=0.0,
                seed=40, stain_center=(0.05, 0.22, 0), stain_radius=0.55, nstr=1.2, post=puddle(0.10, 0.17, 0.105))
    wall = surf('pit_wall', 'cracked_concrete_wall', 'ph', 1.3, (0.78, 0.79, 0.76), 0.85, age=B, grime=0.8, stain=0.9, mold=1.0, dust=0.3,
                seed=41, stain_center=(-0.05, 0.62, 0.05), stain_radius=0.50, nstr=1.3)
    conc2 = surf('pit_rim', 'concrete_wall_006', 'ph', 1.8, (0.70, 0.70, 0.68), 0.8, age=B, grime=0.8, stain=0.5, dust=0.8, mold=0.4, seed=42)
    iron = surf('iron', 'rusty_metal_02', 'ph', 2.0, (0.75, 0.70, 0.68), 0.75, age=B, rust=0.9, grime=0.8, dust=0.4, seed=43, metal=0.5)
    steel = surf('press_steel', 'Metal032', 'acg', 3.0, (0.62, 0.63, 0.65), 0.85, rough_add=0.10, metal=1.0, scratches=0.8, age=B, rust=0.75, grime=0.9,
                 stain=1.0, seed=44, stain_center=(-0.40, 0.22, 0.1), stain_radius=0.35)
    red = surf('press_red', 'PaintedMetal002', 'acg', 2.4, (0.60, 0.045, 0.035), 1.0, metal=0.0, age=B, rust=0.9, grime=0.9, dust=0.5, seed=45)
    green = surf('lift_green', 'green_metal_rust', 'ph', 2.2, (0.55, 0.80, 0.62), 1.2, age=B, rust=0.8, grime=0.8, dust=0.6, seed=46, sat=0.8)
    dark = plain('dark', (0.015, 0.015, 0.016), 0.5)
    black = plain('void', (0.003, 0.003, 0.003), 0.95)
    chain = surf('chain', 'Metal012', 'acg', 6.0, (0.5, 0.5, 0.52), 0.8, metal=1.0, age=B, rust=1.0, grime=0.8, seed=47)

    # basin ------------------------------------------------------------------
    fl = plane('floor', 1.30, 0.86, (0, 0.22, 0), conc, sub=5)
    # shallow dishing toward the drain so liquid visibly runs there
    for v in fl.data.vertices:
        d = math.hypot(v.co.x - 0.02, v.co.y - 0.02)
        v.co.z = -0.010 * max(0.0, 1 - d / 0.42)
    box('back', (1.40, 0.08, 0.42), (0, 0.665, 0.19), wall, 0.006, 3)
    box('left', (0.08, 0.95, 0.42), (-0.675, 0.20, 0.19), wall, 0.006, 3)
    box('right', (0.08, 0.95, 0.42), (0.675, 0.20, 0.19), wall, 0.006, 3)
    box('front', (1.40, 0.07, 0.10), (0, -0.215, 0.02), conc2, 0.008, 3)
    box('rim_back', (1.44, 0.11, 0.022), (0, 0.668, 0.408), iron, 0.003)
    for i in range(9):
        cyl('rim_bolt', 0.007, 0.006, (-0.60 + i * 0.15, 0.640, 0.421), iron, seg=6, bevel=0.0008)
    # form-tie holes in the concrete
    for x in (-0.42, -0.14, 0.14, 0.42):
        for z in (0.09, 0.30):
            cyl('tie', 0.0085, 0.004, (x, 0.6245, z), black, (90, 0, 0), 32, 0)
    # drain
    cyl('drain_ring', 0.034, 0.006, (0.02, 0.24, -0.0085), iron, seg=64, bevel=0.0012)
    cyl('drain_dark', 0.0295, 0.005, (0.02, 0.24, -0.0068), black, seg=64, bevel=0)
    for i in range(-3, 4):
        w = 2 * math.sqrt(max(0.0, 0.0295 ** 2 - (i * 0.008) ** 2))
        box('drain_bar', (0.003, w, 0.004), (0.02 + i * 0.008, 0.24, -0.0052), iron, 0.0008)

    # chute mouth in the back wall --------------------------------------------------
    mx, mz = 0.0, 0.265
    box('mouth_dark', (0.150, 0.010, 0.120), (mx, 0.623, mz), black, 0)
    inner = surf('chute_inner', 'rusty_metal_04', 'ph', 2.5, (0.55, 0.45, 0.40), 0.8, age=B, stain=1.0, grime=1.0, seed=48, stain_center=(0, 0.6, 0.24), stain_radius=0.25)
    for sx, sz, lx, lz in ((0.178, 0.014, 0, 0.066), (0.178, 0.014, 0, -0.066)):
        box('mouth_rim', (sx, 0.040, sz), (mx + lx, 0.612, mz + lz), iron, 0.002)
    for s in (-1, 1):
        box('mouth_rim', (0.014, 0.040, 0.130), (mx + s * 0.082, 0.612, mz), iron, 0.002)
    box('lipplate', (0.150, 0.080, 0.004), (mx, 0.580, mz - 0.076), inner, 0.001, rot=(24, 0, 0))
    point('mouth_glow', (mx, 0.60, mz + 0.03), 0.05, (1.0, 0.82, 0.55), 'env', 0.03)

    # recycling press (left). The ram is drawn in real time. ---------------------------
    px, py = -0.455, 0.235
    box('press_bed', (0.190, 0.170, 0.036), (px, py, 0.018), red, 0.004)
    box('press_anvil', (0.150, 0.130, 0.010), (px, py, 0.041), steel, 0.0015)
    for s in (-1, 1):
        cyl('press_col', 0.0115, 0.34, (px + s * 0.083, py + 0.070, 0.205), steel, seg=48, bevel=0.001)
        cyl('press_nut', 0.018, 0.014, (px + s * 0.083, py + 0.070, 0.043), iron, seg=6, bevel=0.0015)
    box('press_head', (0.215, 0.125, 0.070), (px, py + 0.030, 0.372), red, 0.006, 3)
    cyl('press_cyl', 0.030, 0.090, (px, py, 0.345), steel, seg=64, bevel=0.0015)
    gut = [(px + 0.062, py - 0.080, 0.030), (px + 0.075, py - 0.110, 0.022), (px + 0.090, py - 0.135, 0.012)]
    box('press_gutter', (0.040, 0.090, 0.004), (px + 0.082, py - 0.110, 0.022), steel, 0.001, rot=(14, 0, 38))
    for i in range(3):
        tube('press_hose%d' % i, [(px - 0.05 + i * 0.03, py + 0.09, 0.40), (px - 0.10 + i * 0.03, py + 0.20, 0.33), (px - 0.12 + i * 0.04, py + 0.33, 0.22), (px - 0.13 + i * 0.04, py + 0.385, 0.02)], 0.0065, dark)
    cyl('press_lamp_base', 0.014, 0.010, (px, py - 0.036, 0.411), dark, seg=40)
    cyl('press_lamp', 0.011, 0.022, (px, py - 0.036, 0.424), emissive('plamp', (1.0, 0.05, 0.015), 9.0), seg=40, bevel=0.004).lightgroup = 'prac'
    point('press_red', (px + 0.05, py - 0.10, 0.36), 0.95, (1.0, 0.06, 0.02), 'prac', 0.02)

    # lift back to the line (right). The cage is drawn in real time. ------------------------
    lx, ly = 0.470, 0.300
    for sx in (-1, 1):
        for sy in (-1, 1):
            box('lift_rail', (0.010, 0.010, 0.44), (lx + sx * 0.072, ly + sy * 0.062, 0.215), green, 0.001)
    box('lift_top', (0.175, 0.150, 0.026), (lx, ly, 0.420), green, 0.003)
    box('lift_pad', (0.160, 0.140, 0.008), (lx, ly, 0.004), iron, 0.0015)
    box('lift_light', (0.120, 0.100, 0.006), (lx, ly, 0.4045), emissive('llight', (1.0, 0.86, 0.62), 5.5), 0.001).lightgroup = 'env'
    area('lift_spill', 0.12, 0.10, (lx, ly, 0.398), (lx, ly, 0), 0.55, (1.0, 0.86, 0.62), 'env')
    cyl('lift_go', 0.0065, 0.006, (lx - 0.092, ly - 0.066, 0.20), emissive('lgo', (0.05, 1.0, 0.18), 2.5), (90, 0, 0), 24, 0.001).lightgroup = 'prac'
    box('lift_ctl', (0.026, 0.018, 0.060), (lx - 0.092, ly - 0.056, 0.19), dark, 0.002)
    for sx in (-1, 1):
        for k in range(26):
            t = k * 0.0165
            z = 0.404 - t
            if z < 0.10:
                break
            cyl('link', 0.0032, 0.0016, (lx + sx * 0.050, ly + 0.055, z), chain, (90, 0, 90 if k % 2 else 0), 16, 0.0004)

    # debris nobody cleaned up ---------------------------------------------------------------
    rnd = random.Random(7)
    crumbs = surf('crumbs', 'Rubber004', 'acg', 9.0, (1.9, 1.8, 1.6), 1.6, metal=0.0, age=B, grime=0.8, dust=0.3, seed=52, sat=0.4)
    n = 150 if A > 0.5 else 46
    for i in range(n):
        e = rnd.random() < 0.7
        x = rnd.uniform(-0.62, 0.62)
        y = rnd.uniform(0.50, 0.615) if e else rnd.uniform(-0.10, 0.60)
        r = rnd.uniform(0.0012, 0.0036)
        o = box('bit', (r * rnd.uniform(1, 3.2), r * rnd.uniform(1, 2), r), (x, y, r * 0.5), crumbs, r * 0.3, 1, (rnd.uniform(-20, 20), rnd.uniform(-20, 20), rnd.uniform(0, 180)))
    if A > 0.5:
        old = surf('old_sleeve', 'Paper006', 'acg', 7.0, (0.50, 0.56, 0.60), 0.75, metal=0.0, age=1.0, grime=0.9, stain=0.8, dust=0.6, seed=53)
        for (x, y, r_) in ((-0.24, 0.545, 24), (0.27, 0.565, -48), (0.32, 0.03, 80)):
            box('old_sleeve', (0.036, 0.020, 0.0016), (x, y, 0.0012), old, 0.0003, rot=(0, 0, r_))
            box('old_sleeve', (0.036, 0.020, 0.0008), (x + 0.001, y, 0.0040), old, 0.0003, rot=(4, 6, r_ + 3))
    # room beyond the rim ---------------------------------------------------------------------------
    back = surf('room_wall', 'concrete_layers_02', 'ph', 0.55, (0.6, 0.62, 0.6), 0.55, age=1.0, grime=0.9, mold=0.7, stain=0.0, seed=54)
    plane('room_back', 7, 4, (0, 2.6, 1.0), back, (90, 0, 0))
    plane('room_floor', 7, 4, (0, 1.6, -0.5), back)
    for i, (z, r_) in enumerate(((0.62, 0.045), (0.80, 0.028), (0.92, 0.020))):
        tube('room_pipe%d' % i, [(-3, 2.42, z), (-0.6, 2.42, z), (0.9, 2.42, z), (3, 2.42, z)], r_, iron)
    try:
        model('Barrel_01', (-1.05, 1.9, -0.5), (0, 0, 40))
        model('barrel_03', (1.25, 2.0, -0.5), (0, 0, 10))
        model('trashbag', (0.55, 1.9, -0.5), (0, 0, 70), 1.0)
    except Exception as ex_:
        print('model import', ex_)

    # light: one bare bulb, a red lamp, a grate of cold light -----------------------------------------------
    area('key', 0.09, 0.09, (0.08, 0.10, 0.66), (0.03, 0.22, 0.0), 3.2, (1.0, 0.84, 0.62), 'key')
    area('grate', 0.60, 0.16, (-0.10, 1.15, 0.95), (0.0, 0.30, 0.0), 2.4, (0.55, 0.78, 1.0), 'env')
    world_hdri(f'{SRC}/hdri/debris_basement_corridor_2k.hdr', 0.030, 45, tint=(0.65, 0.85, 1.0))


if __name__ == '__main__':
    mode = sys.argv[1]
    if mode == 'proxy':
        sys.modules['common'].PROXY = True
    age = float(sys.argv[2]) if len(sys.argv) > 2 else 1.0
    reset()
    build(age)
    cam = camera('cam', EYE, PITCH, 0.0, HFOV, dof=0.78, fstop=9.0)
    if mode == 'preview':
        w = int(sys.argv[3]) if len(sys.argv) > 3 else 900
        spp = int(sys.argv[4]) if len(sys.argv) > 4 else 20
        render_png(f'{OUT}/prev_pit_a{int(age)}.png', w, int(w * 0.4229), spp)
    elif mode == 'final':
        name = f'pit_a{int(age)}'
        bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = 3456, 1460
        export_meta(f'{OUT}/{name}.json', cam)
        render_exr(f'{OUT}/{name}.exr', 3456, 1460, int(sys.argv[3]) if len(sys.argv) > 3 else 56)
    elif mode == 'wide':
        wide_exr(f'{OUT}/pit_a{int(age)}_wide.exr', EYE, int(sys.argv[3]) if len(sys.argv) > 3 else 4096, int(sys.argv[4]) if len(sys.argv) > 4 else 20)
    elif mode == 'proxy':
        bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = 3456, 1460
        export_meta(f'{OUT}/pit_v1.json', cam)
        export_proxy(f'{OUT}/pit.kprx', EYE, near=1.6, skip=('bit', 'old_sleeve', 'link', 'room_wall', 'room_floor', 'room_back'))
    elif mode == 'probe':
        for nm, loc in (('mid', (0.0, 0.25, 0.07)), ('press', (-0.455, 0.235, 0.09)), ('lift', (0.47, 0.30, 0.10))):
            pano_exr(f'{OUT}/probe_pit_{nm}.exr', loc, 256, 128, 96)
