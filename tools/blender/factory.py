"""Inspection line and packing station, seen from one nodal point.

usage: python3 factory.py preview|final [age 0|1] [view 1|2]   or   wide [age 0|1] [width] [spp]
"""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from common import *

EYE = (0.0, -0.47, 0.20)
PITCH = -12.0
HFOV = 70.0
YAW = {1: 0.0, 2: 52.0}


def hazard(name, age, sc=28.0, ang=45):
    m = Mat(name)
    v = m.uv(1.0, ang)
    s = m.n('ShaderNodeSeparateXYZ')
    m.link(v, s.inputs[0])
    st = m.math('FRACT', m.math('MULTIPLY', s.outputs[0], sc))
    k = m.ramp(st, 0.49, 0.51)
    nz = m.noise(scale=60, detail=8, rough=0.7)
    wear = m.ramp(nz, 0.58, 0.66)
    col = m.mix(k, (0.72, 0.42, 0.02), (0.018, 0.018, 0.018))
    col = m.mix(wear, col, (0.30, 0.29, 0.27))
    r = m.mixf(wear, 0.42, 0.5)
    mt = m.mixf(wear, 0.0, 0.8)
    col, r, mt = aged(m, col, r, mt, age, rust=0.8, grime=0.9, dust=0.6, mold=0.2, seed=3)
    m.bsdf(col, r, mt)
    return m.m


def target_wall(age):
    """Concrete throw wall with a faded painted target and years of impact marks."""
    m = Mat('throw_wall')
    v = m.uv(1.7)
    col = m.tex(ph('concrete_wall_007', 'diff'), v, True)
    col = m.mix(1.0, col, (0.95, 0.95, 0.93), 'MULTIPLY')
    r = m.gray(m.tex(ph('concrete_wall_007', 'rough'), v))
    n = m.normal_map(m.tex(ph('concrete_wall_007', 'nor'), v), 1.2)
    x, y, z = m.pos()
    dx = m.math('SUBTRACT', x, 0.05)
    dz = m.math('SUBTRACT', z, 0.115)
    d = m.math('SQRT', m.math('ADD', m.math('MULTIPLY', dx, dx), m.math('MULTIPLY', dz, dz)))
    ring = None
    for a, b in ((0.0, 0.012), (0.030, 0.042), (0.062, 0.074)):
        k = m.math('MULTIPLY', m.ramp(d, a - 0.0006, a + 0.0006) if a > 0 else 1.0, m.ramp(d, b + 0.0006, b - 0.0006))
        ring = k if ring is None else m.math('MAXIMUM', ring, k)
    nz = m.noise(scale=48, detail=9, rough=0.68)
    chip = m.ramp(nz, 0.40, 0.52)
    col = m.mix(m.math('MULTIPLY', m.math('MULTIPLY', ring, chip), 0.9), col, (0.42, 0.035, 0.025))
    # scuffs radiating from the middle of the target
    sc = m.gray(m.tex(acg('Smear005', 'Color'), m.uv(2.4, 77)))
    near = m.ramp(d, 0.16, 0.01)
    col = m.mix(m.math('MULTIPLY', m.math('MULTIPLY', sc, near), 0.55), col, (0.10, 0.095, 0.09))
    mt = 0.0
    col, r, mt = aged(m, col, r, mt, age, mold=0.9, stain=1.0, grime=0.7, dust=0.2, seed=1, stain_center=(0.05, 0.52, 0.09),
                      stain_radius=0.24)
    m.bsdf(col, r, mt, n)
    return m.m


def build(age=0.0):
    A = float(age)
    steel = surf('bench_steel', 'Metal009', 'acg', 1.6, (0.80, 0.82, 0.84), 0.95, rough_mul=0.8, rough_add=0.12, metal=1.0, nstr=0.5,
                 scratches=0.8, prints=0.9, age=A, rust=0.55, grime=0.9, stain=0.7, dust=0.9, mold=0.35, seed=0,
                 stain_center=(0.03, 0.10, 0.0), stain_radius=0.5)
    steel2 = surf('steel_plain', 'Metal032', 'acg', 3.0, (0.78, 0.80, 0.82), 0.9, rough_add=0.06, metal=1.0, nstr=0.6, scratches=0.5,
                  prints=0.6, age=A, rust=0.8, grime=0.9, dust=0.7, mold=0.2, seed=2)
    green = surf('green_paint', 'green_metal_rust', 'ph', 2.2, (0.62, 0.80, 0.68), 1.25, age=A, rust=0.95, grime=0.9, dust=0.8, mold=0.3,
                 seed=5, sat=0.75, scratches=0.4)
    blue = surf('blue_paint', 'blue_metal_plate', 'ph', 1.6, (0.55, 0.62, 0.68), 0.9, age=A, rust=0.85, grime=0.9, dust=0.8, seed=6,
                sat=0.6)
    plate = surf('diamond', 'metal_plate', 'ph', 3.4, (1.0, 1.0, 1.0), 1.9, rough_mul=0.8, metal=0.75, nstr=1.3, sat=0.35, age=A,
                 rust=0.8, grime=1.0, stain=1.0, dust=0.6, mold=0.4, seed=4, stain_center=(0.05, 0.40, 0.0), stain_radius=0.36)
    rubber = surf('belt_rubber', 'Rubber004', 'acg', 5.0, (0.55, 0.56, 0.58), 0.9, rough_add=0.05, metal=0.0, nstr=0.8, age=A,
                  grime=0.7, dust=0.9, stain=0.35, mold=0.25, seed=7)
    dark = plain('dark_plastic', (0.018, 0.018, 0.02), 0.42)
    black = plain('void', (0.004, 0.004, 0.004), 0.9)
    red = surf('red_paint', 'PaintedMetal002', 'acg', 3.0, (0.75, 0.05, 0.04), 1.1, metal=0.0, age=A, rust=0.9, grime=0.8, dust=0.5, seed=8)
    enamel = surf('tray_enamel', 'Plastic013A', 'acg', 4.0, (0.90, 0.91, 0.90), 1.0, rough_mul=0.55, metal=0.0, coat=0.4, age=A,
                  grime=0.7, rust=0.35, dust=0.5, stain=0.35, seed=9, stain_center=(0.21, 0.08, 0.0), stain_radius=0.2)
    conc = surf('floor', 'concrete_floor_worn_001', 'ph', 0.6, (0.85, 0.85, 0.83), 0.9, age=A, grime=0.9, stain=0.3, dust=0.5, mold=0.3,
                seed=11)
    card = surf('cardboard', 'Cardboard004', 'acg', 3.0, (0.92, 0.90, 0.92), 0.82, metal=0.0, sat=0.62, age=A, grime=0.35, dust=0.6, mold=0.3, seed=12)
    haz = hazard('hazard', A)

    # bench ---------------------------------------------------------------
    bench = box('bench', (2.4, 1.05, 0.03), (0.30, 0.13, -0.015), steel, 0.004)
    cut_box(bench, (0.118, 0.112, 0.2), (-0.232, 0.004, 0))
    # etched scale in front of the turntable
    ink = plain('ink', (0.02, 0.02, 0.022), 0.5)
    for i in range(-10, 11):
        ln = 0.010 if i % 5 == 0 else 0.0055
        box('tick', (0.0005 if i % 5 else 0.0009, ln, 0.0002), (i * 0.005, -0.108 - ln / 2, 0.0001), ink, 0)
    box('tick_base', (0.1009, 0.0006, 0.0002), (0, -0.108, 0.0001), ink, 0)
    box('bench_lip', (2.4, 0.012, 0.05), (0.30, -0.40, -0.02), steel, 0.004)
    for x in (-0.8, 0.0, 0.7, 1.4):
        box('bench_leg', (0.05, 0.05, 0.82), (x, 0.55, -0.45), green, 0.004)
    # throw zone: diamond plate floor with drain
    box('test_floor', (0.60, 0.34, 0.006), (0.05, 0.345, 0.003), plate, 0.002)
    for s in (-1, 1):
        box('test_edge', (0.018, 0.34, 0.009), (0.05 + s * 0.309, 0.345, 0.0045), haz, 0.0015)
    box('test_edge_f', (0.636, 0.018, 0.009), (0.05, 0.166, 0.0045), haz, 0.0015)
    cyl('drain_ring', 0.030, 0.004, (0.05, 0.40, 0.007), steel2, seg=64, bevel=0.001)
    cyl('drain_dark', 0.0265, 0.004, (0.05, 0.40, 0.0074), black, seg=64, bevel=0)
    for i in range(-3, 4):
        w = 2 * math.sqrt(max(0.0, 0.0265 ** 2 - (i * 0.0072) ** 2))
        box('drain_bar', (0.0026, w, 0.003), (0.05 + i * 0.0072, 0.40, 0.0088), steel2, 0.0008)

    # throw wall ------------------------------------------------------------
    box('throw_wall', (0.66, 0.06, 0.46), (0.05, 0.55, 0.23), target_wall(A), 0.004, 3)
    for s in (-1, 1):
        box('wall_post', (0.030, 0.075, 0.50), (0.05 + s * 0.345, 0.55, 0.25), green, 0.003)
        for z in (0.05, 0.19, 0.33):
            cyl('bolt', 0.0065, 0.006, (0.05 + s * 0.345, 0.510, z), steel2, (90, 0, 0), 6, 0.0008)
    box('wall_cap', (0.73, 0.080, 0.022), (0.05, 0.55, 0.475), green, 0.003)
    box('wall_foot', (0.66, 0.012, 0.022), (0.05, 0.516, 0.011), steel2, 0.002)

    # turntable ----------------------------------------------------------------
    cyl('table_base', 0.052, 0.022, (0, 0, 0.011), green, seg=72, bevel=0.002)
    cyl('table_neck', 0.030, 0.010, (0, 0, 0.026), steel2, seg=64, bevel=0.001)
    cyl('table_disc', 0.078, 0.007, (0, 0, 0.0315), steel2, seg=128, bevel=0.0012)
    mat_rub = surf('disc_mat', 'Rubber004', 'acg', 7.0, (0.34, 0.36, 0.37), 0.9, rough_add=0.05, metal=0.0, age=A, grime=0.7, stain=1.0,
                   dust=0.6, seed=13, stain_center=(0, 0, 0.035), stain_radius=0.12)
    cyl('disc_mat', 0.071, 0.0016, (0, 0, 0.0351), mat_rub, seg=128, bevel=0.0005)

    # conveyor -------------------------------------------------------------------
    d = Vector((0.80, -0.60, 0)).normalized()
    nrm = Vector((-d.y, d.x, 0))
    ang = math.degrees(math.atan2(d.y, d.x))
    end = Vector((-0.098, 0.074, 0))
    L = 0.95
    mid = end - d * (L * 0.5)
    top = 0.040
    box('belt_top', (L, 0.054, 0.003), (mid.x, mid.y, top - 0.0015), rubber, 0.0008, rot=(0, 0, ang))
    box('belt_low', (L, 0.054, 0.003), (mid.x, mid.y, top - 0.0215), rubber, 0.0008, rot=(0, 0, ang))
    for k in (0.0, 1.0):
        p = end - d * (L * k)
        cyl('belt_end', 0.0115, 0.054, (p.x, p.y, top - 0.0115), rubber, (90, 0, ang), 48, 0.0006)
        cyl('belt_axle', 0.004, 0.082, (p.x, p.y, top - 0.0115), steel2, (90, 0, ang), 24, 0.0006)
    for s in (-1, 1):
        q = mid + nrm * (s * 0.0335)
        box('rail', (L + 0.02, 0.007, 0.030), (q.x, q.y, top - 0.012), green, 0.0015, rot=(0, 0, ang))
        for i in range(8):
            b = end - d * (0.05 + i * 0.12) + nrm * (s * 0.0375)
            cyl('rail_bolt', 0.0032, 0.003, (b.x, b.y, top - 0.012), steel2, (90, 0, ang), 6, 0.0005)
    for i in range(4):
        q = end - d * (0.10 + i * 0.26)
        box('belt_leg', (0.012, 0.075, 0.018), (q.x, q.y, 0.009), green, 0.0015, rot=(0, 0, ang))
    q = end - d * 0.16 - nrm * 0.062
    q = end - d * 0.20 + nrm * 0.070
    cyl('motor', 0.019, 0.060, (q.x, q.y, 0.0215), blue, (90, 0, ang), 40, 0.002)
    for i in range(7):
        w_ = q + nrm * (-0.018 + i * 0.006)
        cyl('motor_fin', 0.0208, 0.0016, (w_.x, w_.y, 0.0215), blue, (90, 0, ang), 40, 0.0003)
    tube('motor_cable', [q + nrm * 0.03, q + nrm * 0.06 + d * 0.01, q + nrm * 0.10 - d * 0.02, q + nrm * 0.16 - d * 0.10], 0.0035, dark)

    # moulding press the line comes out of ------------------------------------------
    p = end - d * (L + 0.02)
    mc = p - d * 0.17 + Vector((0, 0, 0.21))
    box('press_body', (0.36, 0.46, 0.42), mc, green, 0.012, 4, (0, 0, ang))
    fr = p - d * 0.001
    box('press_mouth', (0.02, 0.085, 0.105), (fr.x, fr.y, 0.095), steel2, 0.003, rot=(0, 0, ang))
    box('press_dark', (0.022, 0.070, 0.090), (fr.x, fr.y, 0.090), black, 0.002, rot=(0, 0, ang))
    for i in range(6):
        c = fr + d * 0.013 + nrm * (-0.0285 + i * 0.0114)
        box('curtain', (0.0012, 0.0108, 0.052), (c.x, c.y, 0.109), dark, 0.0003, rot=(0, 0, ang + (i - 2.5) * 2))
    for i in range(3):
        c = fr + d * 0.002 + nrm * (0.105 + 0.045 * i)
        cyl('gauge', 0.019, 0.010, (c.x, c.y, 0.215), steel2, (0, 90, ang), 48, 0.0015)
        cyl('gauge_face', 0.0158, 0.011, (c.x + d.x * 0.0006, c.y + d.y * 0.0006, 0.215), plain('gauge%d' % i, (0.82, 0.80, 0.72), 0.25), (0, 90, ang), 48, 0)
    c = fr + d * 0.004 + nrm * 0.120
    cyl('estop', 0.013, 0.018, (c.x, c.y, 0.130), red, (0, 90, ang), 40, 0.003)
    for i in range(4):
        c = fr - nrm * 0.12 + d * 0.012 + Vector((0, 0, 0.09 + i * 0.05))
        tube('press_pipe%d' % i, [c, c + d * 0.02 - nrm * 0.03, c + Vector((0, 0, 0.10)) - nrm * 0.05, c + Vector((0, 0, 0.35)) - nrm * 0.06], 0.007, steel2)
    c = fr - d * 0.08 + Vector((0, 0, 0.35))
    cyl('beacon_base', 0.020, 0.012, (c.x, c.y, 0.426), dark, seg=40)
    cyl('beacon', 0.015, 0.034, (c.x, c.y, 0.447), emissive('beacon', (1.0, 0.07, 0.02), 5.0), seg=40, bevel=0.005).lightgroup = 'prac'

    # disposal chute ---------------------------------------------------------------------
    cx, cy, w, dp = -0.232, 0.004, 0.118, 0.112
    hz = 0.016
    for (sx, sy, lx, ly) in ((w + 0.034, 0.017, 0, dp / 2 + 0.0085), (w + 0.034, 0.017, 0, -dp / 2 - 0.0085)):
        box('chute_rim', (sx, sy, hz), (cx + lx, cy + ly, hz / 2), haz, 0.002)
    for s in (-1, 1):
        box('chute_rim', (0.017, dp, hz), (cx + s * (w / 2 + 0.0085), cy, hz / 2), haz, 0.002)
    inner = surf('chute_inner', 'rusty_metal_04', 'ph', 2.5, (0.5, 0.42, 0.38), 0.8, age=max(A, 0.35), stain=1.0, grime=1.0, seed=15,
                 stain_center=(cx, cy, 0), stain_radius=0.2)
    for (sx, sy, lx, ly) in ((w, 0.002, 0, dp / 2 - 0.0005), (w, 0.002, 0, -dp / 2 + 0.0005)):
        box('chute_in', (sx, sy, 0.40), (cx + lx, cy + ly, -0.19), inner, 0)
    for s in (-1, 1):
        box('chute_in', (0.002, dp, 0.40), (cx + s * (w / 2 - 0.0005), cy, -0.19), inner, 0)
    box('chute_bottom', (w, dp, 0.002), (cx, cy, -0.39), black, 0)
    point('chute_glow', (cx, cy, -0.30), 0.035, (1.0, 0.05, 0.02), 'prac', 0.02)

    # scrap bin ------------------------------------------------------------------------------
    bx, by = -0.135, 0.345
    cyl('bin', 0.043, 0.085, (bx, by, 0.0425), steel2, seg=72, bevel=0.0015, r2=0.050)
    cyl('bin_in', 0.0465, 0.004, (bx, by, 0.0838), black, seg=72, bevel=0)
    tube('bin_rim', [(bx + 0.050 * math.cos(a), by + 0.050 * math.sin(a), 0.0855) for a in np.linspace(0, 2 * math.pi, 33)[:-1]], 0.0022, steel2,
         cyclic=True)

    # pass tray (5 x 3) --------------------------------------------------------------------------
    tx, ty = 0.222, 0.082
    tw, td = 0.196, 0.140
    box('tray_floor', (tw, td, 0.003), (tx, ty, 0.0055), enamel, 0.0008)
    for s in (-1, 1):
        box('tray_side', (0.004, td, 0.015), (tx + s * tw / 2, ty, 0.0105), enamel, 0.0012)
        box('tray_fb', (tw + 0.004, 0.004, 0.015), (tx, ty + s * td / 2, 0.0105), enamel, 0.0012)

    # tilted packing stand, roller way and the bright exit -----------------------------------------------
    sx_, sy_ = 0.485, -0.005
    yaw = -46.0
    c, s_ = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
    R = lambda u, v, z: (sx_ + u * c - v * s_, sy_ + u * s_ + v * c, z)
    box('stand_base', (0.26, 0.20, 0.010), R(0, 0, 0.005), green, 0.002, rot=(0, 0, yaw))
    box('stand_plate', (0.245, 0.150, 0.006), R(0, 0.010, 0.055), steel2, 0.0015, rot=(36, 0, yaw))
    box('stand_lip', (0.245, 0.006, 0.020), R(0, -0.0555, 0.018), steel2, 0.0015, rot=(36, 0, yaw))
    for u in (-0.105, 0.105):
        box('stand_leg', (0.012, 0.012, 0.085), R(u, 0.064, 0.045), green, 0.0015, rot=(0, 0, yaw))
    tx0, ty0 = 0.78, 0.10
    dr = Vector((0.83, 0.56, 0)).normalized()
    ra = math.degrees(math.atan2(dr.y, dr.x))
    rn = Vector((-dr.y, dr.x, 0))
    for s in (-1, 1):
        q = Vector((tx0, ty0, 0.030)) + dr * 0.45 + rn * (s * 0.125)
        box('way_rail', (1.0, 0.008, 0.034), q, green, 0.0015, rot=(0, 0, ra))
    for i in range(24):
        q = Vector((tx0, ty0, 0.040)) + dr * (-0.03 + i * 0.041)
        cyl('roller', 0.0085, 0.240, q, steel2, (90, 0, ra), 32, 0.0008)
    ex = Vector((tx0, ty0, 0)) + dr * 1.02
    box('exit_frame', (0.05, 0.44, 0.46), (ex.x, ex.y, 0.20), blue, 0.006, rot=(0, 0, ra))
    e = emissive('exit_light', (1.0, 0.76, 0.46), 2.6)
    strip = Mat('strip')
    strip.bsdf((0.93, 0.86, 0.72), 0.32, 0.0, None, trans=0.55, ior=1.35)
    for i in range(8):
        u = -0.131 + i * 0.0374
        q = ex - dr * (0.034 + 0.003 * (i % 2)) + rn * u
        box('strip%d' % i, (0.0022, 0.042, 0.236), (q.x, q.y, 0.171), strip.m, 0.0006, rot=(0, random.uniform(-2, 2), ra + random.uniform(-7, 7)))
    o = box('exit_glow', (0.052, 0.30, 0.24), (ex.x - dr.x * 0.002, ex.y - dr.y * 0.002, 0.165), e, 0, rot=(0, 0, ra))
    o.lightgroup = 'prac'
    area('exit_spill', 0.28, 0.22, (ex.x - dr.x * 0.05, ex.y - dr.y * 0.05, 0.17), (tx0, ty0, 0.03), 1.6, (1.0, 0.80, 0.55), 'prac')

    # finished goods -----------------------------------------------------------------------------------------
    for i, (x, y, z, r_) in enumerate(((0.62, 0.40, 0.045, 6), (0.83, 0.43, 0.045, -9), (0.72, 0.42, 0.132, 14), (0.60, 0.55, 0.045, 0))):
        box('carton%d' % i, (0.19, 0.090, 0.085), (x, y, z), card, 0.0015, rot=(0, 0, r_ - 14))
        tape = plain('tape%d' % i, (0.46, 0.33, 0.17), 0.22, coat=0.6)
        t = box('tape_%d' % i, (0.191, 0.028, 0.0006), (x, y, z + 0.0429), tape, 0.0001, rot=(0, 0, r_ - 14))

    # near middle ground: pipes, conduit and a cable loom over the wall, partition posts --------------------------
    for i, (z, r_) in enumerate(((0.255, 0.012), (0.292, 0.008), (0.318, 0.008))):
        tube('run%d' % i, [(-0.62, 0.62, z), (-0.35, 0.625, z), (0.45, 0.625, z), (0.62, 0.70, z), (0.70, 1.0, z), (0.72, 1.7, z)], r_, steel2 if i else blue)
        for x in (-0.33, 0.43):
            box('clamp', (0.012, 0.020, r_ * 2 + 0.010), (x, 0.612, z), steel2, 0.0015)
    for k in range(3):
        off = 0.012 * k
        tube('loom%d' % k, [(-0.30, 0.505 - off * 0.3, 0.52), (-0.302 - off, 0.497, 0.33), (-0.318 - off * 1.5, 0.480, 0.12 + off), (-0.36 - off, 0.50, 0.03), (-0.46, 0.56, 0.012 + off * 0.3)],
             0.0038 - 0.0006 * k, dark if k != 1 else red)
    box('junction', (0.060, 0.030, 0.080), (0.395, 0.497, 0.115), blue, 0.004)
    for sx in (-1, 1):
        for sz in (-1, 1):
            cyl('jbolt', 0.0026, 0.003, (0.395 + sx * 0.023, 0.4815, 0.115 + sz * 0.032), steel2, (90, 0, 0), 6, 0.0004)
    cyl('jlamp', 0.0055, 0.006, (0.395, 0.4805, 0.128), emissive('jlamp', (0.05, 1.0, 0.16), 2.2), (90, 0, 0), 24, 0.001).lightgroup = 'prac'
    tube('jcable', [(0.395, 0.505, 0.078), (0.396, 0.500, 0.040), (0.42, 0.51, 0.012), (0.50, 0.58, 0.010)], 0.0036, dark)
    # packing bench dressing: flat cartons, tape rolls, label printer, felt pen ---------------------------------
    for i in range(9):
        random.seed(100 + i)
        box('flat%d' % i, (0.30, 0.200, 0.0034), (0.86 + random.uniform(-.006, .006), -0.10 + random.uniform(-.006, .006), 0.0022 + i * 0.0037), card, 0.0004,
            rot=(0, 0, 21 + random.uniform(-3, 3)))
    tape_m = plain('tape_roll', (0.42, 0.29, 0.14), 0.18, coat=0.7)
    core = surf('tape_core', 'Cardboard002', 'acg', 6.0, (0.8, 0.72, 0.6), 0.9, metal=0.0, sat=0.6)
    for i, (x, y, z) in enumerate(((0.655, -0.150, 0.0), (0.660, -0.146, 0.048))):
        ring = [(x + 0.040 * math.cos(t), y + 0.040 * math.sin(t), z + 0.024) for t in np.linspace(0, 2 * math.pi, 49)[:-1]]
        cyl('roll%d' % i, 0.052, 0.047, (x, y, z + 0.0237), tape_m, seg=96, bevel=0.0008)
        cyl('roll_core%d' % i, 0.0385, 0.0476, (x, y, z + 0.0237), core, seg=72, bevel=0.0003)
        cyl('roll_hole%d' % i, 0.0355, 0.0480, (x, y, z + 0.0238), black, seg=72, bevel=0)
    box('printer', (0.115, 0.135, 0.090), (1.27, 0.00, 0.045), surf('printer_case', 'Plastic013A', 'acg', 5.0, (0.62, 0.62, 0.58), 1.0, metal=0.0, age=A, grime=0.7, dust=0.6, seed=31), 0.010, 4, (0, 0, 40))
    box('printer_lip', (0.010, 0.075, 0.006), (1.216, -0.045, 0.034), dark, 0.001, rot=(0, 0, 40))
    cyl('printer_led', 0.0032, 0.003, (1.216, -0.045, 0.068), emissive('pled', (1.0, 0.45, 0.05), 2.0), (0, 90, 40), 24, 0.0006).lightgroup = 'prac'

    # lights --------------------------------------------------------------------------------------------------------
    area('key', 0.62, 0.16, (0.06, 0.02, 0.66), (0.06, 0.06, 0.0), 7.5, (1.0, 0.965, 0.90), 'key')
    area('key_pack', 0.40, 0.14, (0.60, 0.02, 0.66), (0.56, 0.05, 0.0), 6.0, (1.0, 0.95, 0.87), 'key')
    area('rim', 0.5, 0.10, (-0.65, 0.95, 0.62), (0.0, 0.1, 0.03), 2.0, (0.62, 0.85, 1.0), 'prac')
    world_hdri(f'{SRC}/hdri/machine_shop_03_8k.hdr', 0.16, 45, tint=(0.80, 0.93, 1.0), cam=0.62 if A < 0.5 else 0.34, cam_tint=(0.86, 0.95, 0.92))


if __name__ == '__main__':
    mode = sys.argv[1]
    common_mod = sys.modules['common']
    if mode == 'proxy':
        common_mod.PROXY = True
    age = float(sys.argv[2]) if len(sys.argv) > 2 else 0.0
    view = int(sys.argv[3]) if len(sys.argv) > 3 and mode != 'wide' else 1
    reset()
    build(age)
    cam = camera('cam', EYE, PITCH, YAW[view], HFOV, dof=0.56, fstop=9.0)
    if mode == 'preview':
        w = int(sys.argv[4]) if len(sys.argv) > 4 else 1100
        spp = int(sys.argv[5]) if len(sys.argv) > 5 else 40
        render_png(f'{OUT}/prev_factory_a{int(age)}_v{view}.png', w, int(w * 0.4229), spp, exposure=0.0)
    elif mode == 'final':
        name = f'factory_a{int(age)}_v{view}'
        bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = 3456, 1460
        export_meta(f'{OUT}/{name}.json', cam)
        render_exr(f'{OUT}/{name}.exr', 3456, 1460, int(sys.argv[4]) if len(sys.argv) > 4 else 56)
    elif mode == 'wide':
        wide_exr(f'{OUT}/factory_a{int(age)}_wide.exr', EYE, int(sys.argv[3]) if len(sys.argv) > 3 else 4096, int(sys.argv[4]) if len(sys.argv) > 4 else 20)
    elif mode == 'proxy':
        bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = 3456, 1460
        for v in (1, 2):
            export_meta(f'{OUT}/factory_v{v}.json', camera('c%d' % v, EYE, PITCH, YAW[v], HFOV))
        export_proxy(f'{OUT}/factory.kprx', EYE, skip=('tick', 'tick_base', 'rail_bolt', 'jbolt', 'hall_floor', 'hall_back'))
    elif mode == 'probe':
        for nm, loc in (('table', (0, 0, 0.11)), ('wall', (0.05, 0.40, 0.10)), ('tray', (0.22, 0.08, 0.09)), ('pack', (0.485, 0.0, 0.12))):
            pano_exr(f'{OUT}/probe_factory_{nm}.exr', loc, 256, 128, 96)
