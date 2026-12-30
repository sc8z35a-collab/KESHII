"""The inspector's flat: 2LDK on the second floor, every room furnished. The table with the glass house stands at the origin."""
from kit import *
from detail import *
from own import *

F, H = -0.845, 2.40            # floor, height of the rooms
T = F + H                      # ceiling
X0, X1, Y0, Y1 = -4.70, 2.70, -2.90, 6.30
DOOR = dict(name='door_home', hinge=(-1.78, 6.39, F - 0.10), size=(0.85, 0.045, 2.08))


def mats():
    M = {}
    M['wall'] = mat('fl_wall', 'Wallpaper001A', scale=0.8, tint=(0.93, 0.915, 0.88), ra=0.1)
    M['wallb'] = mat('fl_wall_b', 'Wallpaper002A', scale=0.8, tint=(0.70, 0.755, 0.76), ra=0.1)
    M['sand'] = mat('fl_sand', 'plastered_wall_04', 'ph', 0.7, (0.98, 0.93, 0.80), 1.15, nstr=0.6)
    M['ceil'] = mat('fl_ceil', 'Wallpaper002A', scale=1.0, tint=(0.95, 0.945, 0.93), ra=0.1)
    M['floor'] = mat('fl_floor', 'WoodFloor051', scale=0.42, tint=(1.0, 0.95, 0.88), rm=0.75, ra=0.0, nstr=0.6)
    M['trim'] = mat('fl_trim', 'Wood066', scale=1.3, tint=(1.0, 0.93, 0.83), rm=0.8, nstr=0.4)
    M['white'] = plain('fl_white', (0.80, 0.79, 0.76), 0.35)
    M['gloss'] = plain('fl_gloss', (0.84, 0.84, 0.82), 0.10)
    M['porc'] = plain('fl_porc', (0.86, 0.86, 0.85), 0.06)
    M['wood'] = mat('fl_wood', 'Wood049', scale=1.6, tint=(1.0, 0.95, 0.9), rm=0.8, nstr=0.5)
    M['walnut'] = mat('fl_walnut', 'Wood026', scale=1.5, rm=0.8, nstr=0.5)
    M['table'] = mat('fl_table', 'wood_table_large', 'ph', 0.9, (1.0, 0.99, 0.96), 1.42, rm=0.85, nstr=0.5, res=2048, sat=0.5)
    M['steel'] = mat('fl_steel', 'Metal009', scale=2.0, tint=(0.86, 0.87, 0.88), metal=1.0, rm=0.8, ra=0.05, nstr=0.3)
    M['chrome'] = plain('fl_chrome', (0.86, 0.86, 0.87), 0.06, 1.0)
    M['alu'] = plain('fl_alu', (0.50, 0.49, 0.47), 0.34, 1.0)
    M['black'] = plain('fl_black', (0.015, 0.015, 0.017), 0.30)
    M['screen'] = plain('fl_screen', (0.006, 0.006, 0.008), 0.07)
    M['dark'] = plain('fl_dark', (0.03, 0.03, 0.032), 0.55)
    M['rubber'] = plain('fl_rubber', (0.05, 0.05, 0.052), 0.8)
    M['cloth'] = mat('fl_cloth', 'poly_wool_herringbone', 'ph', 3.0, (0.60, 0.63, 0.66), 1.1, nstr=0.8)
    M['cush'] = mat('fl_cush', 'hessian_230', 'ph', 3.2, (0.92, 0.62, 0.26), 1.1)
    M['linen'] = mat('fl_linen', 'cotton_jersey', 'ph', 2.4, (0.95, 0.94, 0.90), 1.9, nstr=0.6, two=True, sat=0.05)
    M['duvet'] = mat('fl_duvet', 'rough_linen', 'ph', 1.8, (0.52, 0.62, 0.72), 1.15, nstr=0.8)
    M['drape'] = mat('fl_drape', 'rough_linen', 'ph', 2.0, (0.92, 0.84, 0.70), 1.7, nstr=0.8, two=True, sat=0.05)
    M['drapeb'] = mat('fl_drape_b', 'rough_linen', 'ph', 2.0, (0.42, 0.50, 0.47), 1.1, nstr=0.8, two=True)
    M['towel'] = mat('fl_towel', 'terry_cloth', 'ph', 5.0, (0.90, 0.95, 0.96), 1.1, two=True)
    M['rug'] = mat('fl_rug', 'Carpet013', scale=1.2, tint=(1.25, 1.18, 1.02), nstr=1.2, sat=0.12)
    M['tiles'] = mat('fl_tiles', 'long_white_tiles', 'ph', 0.9, bright=1.1, rm=0.7)
    M['gtile'] = mat('fl_gtile', 'floor_tiles_06', 'ph', 0.7, (0.80, 0.78, 0.74), 0.9, rm=0.8)
    M['btile'] = mat('fl_btile', 'Tiles107', scale=0.62, tint=(0.80, 0.82, 0.82), rm=0.8)
    M['lino'] = mat('fl_lino', 'Terrazzo003', scale=0.9, tint=(0.95, 0.93, 0.90), rm=0.8, nstr=0.5)
    M['tatami'] = mat('fl_tatami', 'Tatami002', scale=1.0, tint=(1.12, 0.92, 0.95), nstr=1.0, sat=0.62)
    M['heri'] = mat('fl_heri', 'hessian_230', 'ph', 8.0, (0.05, 0.09, 0.07))
    M['paper'] = mat('fl_paper', 'Paper001', scale=1.4, tint=(0.95, 0.93, 0.87), ra=0.2)
    M['marble'] = mat('fl_marble', 'Marble012', scale=0.9, tint=(0.92, 0.92, 0.90), rm=0.7)
    M['shoji'] = mat('fl_shoji', 'Paper001', scale=1.4, tint=(0.97, 0.96, 0.92), ra=0.3, two=True)
    M['glass'] = pane('fl_glass')
    M['frost'] = mat('fl_frost', None, tint=(0.75, 0.79, 0.79), ra=0.45)
    M['lampw'] = glow('fl_lamp', (1.0, 0.86, 0.66), 9.0, 'key')
    M['lampc'] = glow('fl_lamp_c', (1.0, 0.93, 0.82), 7.0, 'key')
    M['lampo'] = glow('fl_lamp_o', (1.0, 0.80, 0.56), 6.0, 'prac')
    M['conc'] = mat('fl_conc', 'Concrete034', scale=0.6, tint=(0.80, 0.79, 0.76))
    M['green'] = plain('led_green', (0.01, 0.02, 0.01), 0.3, emit=(0.1, 1.0, 0.3), es=3.0, group='key')
    return M


def shell(M):
    """Walls, floors, ceilings, openings."""
    w, t, s = M['wall'], M['trim'], M['conc']
    ext = [M['wall']]
    # outer walls; the outside faces belong to the town
    wall('south', (X0 - .18, Y0 - .09), (X1 + .09, Y0 - .09), F - .12, T, .18, w, s, [(-1.2 - X0 + .18, 1.5 - X0 + .18, F, F + 2.05), (.5 + .18, 2.2 + .18, F, F + 2.05)])
    wall('east', (X1 + .09, Y0), (X1 + .09, Y1), F - .12, T, .18, w, s)
    wall('north', (X1 + .09, Y1 + .09), (X0 - .18, Y1 + .09), F - .12, T, .18, w, s, [(X1 + .09 + .93, X1 + .09 + 1.78, F - .10, F + 2.0), (X1 + .09 + 2.9, X1 + .09 + 4.2, F + .9, F + 1.9)])
    wall('west', (X0 - .09, Y1), (X0 - .09, Y0), F - .12, T, .18, M['wallb'], s, [(Y1 - 3.7, Y1 - 2.0, F + .85, F + 2.05), (Y1 + .9, Y1 + 1.9, F + .85, F + 2.0)])
    # inner walls: left side first
    wall('w_tatami', (-1.96, Y0), (-1.96, 2.6), F, T, .12, M['sand'], w, [(.5, 2.25, F, F + 2.0)])
    wall('w_hall', (-1.96, 2.6), (-1.96, Y1), F, T, .12, M['wallb'], w, [(.35, 1.13, F, F + 2.0)])
    wall('n_ldk', (-1.9, 2.66), (X1, 2.66), F, T, .12, w, w, [(.10, .88, F, F + 2.0)])
    wall('e_hall', (-.79, 2.72), (-.79, 5.2), F, T, .12, w, w, [(.10, .75, F, F + 2.0), (1.3, 2.0, F, F + 2.0)])
    wall('n_toilet', (-.73, 3.66), (X1, 3.66), F, T, .12, w, w)
    wall('w_bath', (1.01, 3.72), (1.01, 5.5), F, T, .12, w, M['btile'], [(.23, .93, F, F + 2.0)])
    wall('n_bath', (-.73, 5.56), (X1, 5.56), F, T, .12, w, w)
    wall('w_store', (1.01, 2.72), (1.01, 3.6), F, T, .12, w, w)
    wall('recess', (-.36, 5.62), (-.36, Y1), F - .1, T, .12, w, w)
    wall('recess2', (-.85, 5.17), (-.30, 5.17), F, T, .06, w, w)
    wall('s_bed', (X0, .86), (-2.02, .86), F, T, .12, M['wallb'], M['sand'])
    # floors
    fl = lambda n, x0, x1, y0, y1, m, z=F: box(n, (x1 - x0, y1 - y0, .12), ((x0 + x1) / 2, (y0 + y1) / 2, z - .06), m, 0, solid=True, kind='floor', uvoff=(0, 0))
    ROOM[0] = 'ldk'
    fl('f_ldk', -1.96, X1, Y0, 2.66, M['floor'])
    ROOM[0] = 'hall'
    fl('f_hall', -1.96, -.79, 2.66, 5.1, M['floor'])
    ROOM[0] = 'bed'
    fl('f_bed', X0, -1.96, .86, Y1, M['floor'])
    ROOM[0] = 'tatami'
    fl('f_tatami', X0, -1.96, Y0, .86, M['wood'])
    ROOM[0] = 'toilet'
    fl('f_toilet', -.79, 1.01, 2.66, 3.66, M['lino'])
    ROOM[0] = 'wash'
    fl('f_wash', -.79, 1.01, 3.66, 5.56, M['lino'])
    ROOM[0] = 'bath'
    fl('f_bath', 1.01, X1, 3.66, 5.56, M['btile'])
    ROOM[0] = 'hall'
    fl('f_genkan', -1.96, -.36, 5.1, Y1 + .18, M['gtile'], F - .10)
    box('kamachi', (1.06, .09, .11), (-1.375, 5.12, F - .05), M['trim'], .006, 2, solid=False)
    # ceilings
    for n, x0, x1, y0, y1 in (('ldk', -1.96, X1, Y0, 2.66), ('tatami', X0, -1.96, Y0, .86), ('bed', X0, -1.96, .86, Y1), ('hall', -1.96, -.36, 2.66, Y1), ('toilet', -.79, 1.01, 2.66, 3.66), ('wash', -.79, 1.01, 3.66, 5.56), ('bath', 1.01, X1, 3.66, 5.56)):
        ROOM[0] = n
        box('c_' + n, (x1 - x0, y1 - y0, .10), ((x0 + x1) / 2, (y0 + y1) / 2, T + .05), M['wood'] if n == 'tatami' else M['ceil'], 0, solid=True, kind='ceiling')
        # cornice
    ROOM[0] = 'ldk'
    skirting((X1, Y0), (X1, 2.6), F, t)
    skirting((1.5, 2.6), (-1.9, 2.6), F, t, holes=[(2.52, 3.30)])
    skirting((-1.9, 2.6), (-1.9, Y0), F, t, holes=[(3.25, 5.0)])
    skirting((-1.9, Y0), (X1, Y0), F, t, holes=[(.7, 3.4)])
    ROOM[0] = 'hall'
    skirting((-.85, 2.72), (-.85, 5.1), F, t, holes=[(.10, .75), (1.3, 2.0)])
    skirting((-1.9, 5.1), (-1.9, 2.72), F, t, holes=[(1.37, 2.15)])
    ROOM[0] = 'bed'
    skirting((-2.02, 1.5), (-2.02, Y1), F, t, holes=[(1.45, 2.23)])
    skirting((-2.02, Y1), (X0, Y1), F, t)
    skirting((X0, Y1), (X0, 1.5), F, t)
    # casings
    ROOM[0] = 'ldk'
    frame('case', (-1.80, 2.66), (-1.02, 2.66), F, F + 2.0, t, .03, .15)
    frame('case', (-1.96, -2.40), (-1.96, -.65), F, F + 2.0, t, .03, .15)
    ROOM[0] = 'hall'
    frame('case', (-1.96, 2.95), (-1.96, 3.73), F, F + 2.0, t, .03, .15)
    frame('case', (-.79, 2.82), (-.79, 3.47), F, F + 2.0, t, .03, .15)
    frame('case', (-.79, 4.02), (-.79, 4.72), F, F + 2.0, t, .03, .15)
    # windows
    ROOM[0] = 'ldk'
    sash('win', (-1.2, Y0 - .10), (1.5, Y0 - .10), F + .01, F + 2.05, M['alu'], M['glass'], 2, .05, .032)
    frame('wcase', (-1.2, Y0 - .02), (1.5, Y0 - .02), F, F + 2.08, M['trim'], .025, .10)
    ROOM[0] = 'tatami'
    sash('win', (-4.2, Y0 - .10), (-2.5, Y0 - .10), F + .01, F + 2.05, M['alu'], M['glass'], 2, .05, .032)
    frame('wcase', (-4.2, Y0 - .02), (-2.5, Y0 - .02), F, F + 2.08, M['trim'], .025, .10)
    sash('win', (X0 - .10, -.9), (X0 - .10, -1.9), F + .85, F + 2.0, M['alu'], M['glass'], 2)
    frame('wcase', (X0 - .02, -.9), (X0 - .02, -1.9), F + .83, F + 2.02, M['trim'], .025, .10, True)
    ROOM[0] = 'bed'
    sash('win', (X0 - .10, 3.7), (X0 - .10, 2.0), F + .85, F + 2.05, M['alu'], M['glass'], 2)
    frame('wcase', (X0 - .02, 3.7), (X0 - .02, 2.0), F + .83, F + 2.07, M['trim'], .025, .10, True)
    sash('win', (-2.9, Y1 + .10), (-4.2, Y1 + .10), F + .9, F + 1.9, M['alu'], M['frost'], 2)


def leaf(x, y, yaw, m, hand, w=.76, h=1.985, glass=None, flip=1):
    """An inner door standing open. (x, y) is its hinge, yaw the direction of the leaf."""
    a = math.radians(yaw)
    c = (x + math.cos(a) * w / 2, y + math.sin(a) * w / 2)
    box('door', (w, .034, h), (c[0], c[1], F + .008 + h / 2), m, .003, 1, (0, 0, yaw))
    if glass:
        for s in (-1, 1):
            box('door_light', (.12, .002, 1.45), (c[0] - math.sin(a) * .0175 * s + math.cos(a) * .12, c[1] + math.cos(a) * .0175 * s + math.sin(a) * .12, F + 1.12), glass, 0, 1, (0, 0, yaw), solid=False)
    for s in (-1, 1):
        e = (x + math.cos(a) * (w - .06) - math.sin(a) * .017 * s, y + math.sin(a) * (w - .06) + math.cos(a) * .017 * s)
        box('rose', (.036, .006, .15), (e[0] - math.sin(a) * .003 * s, e[1] + math.cos(a) * .003 * s, F + 1.0), hand, .002, 1, (0, 0, yaw), solid=False)
        q = lambda u, v: (e[0] + math.cos(a) * u - math.sin(a) * v * s, e[1] + math.sin(a) * u + math.cos(a) * v * s, F + 1.02)
        tube('lever', [q(0, .004), q(0, .045), q(-.02, .052), q(-.115, .052)], .0075, hand, 8)


def plate(x, y, z, yaw, M, n=1, socket=False):
    """Light switches and sockets."""
    a = math.radians(yaw)
    box('plate', (.070, .006, .118), (x, y, z), M['white'], .002, 1, (0, 0, yaw), solid=False)
    for i in range(n):
        zz = z + (i - (n - 1) / 2) * .034
        nx, ny = -math.sin(a), math.cos(a)
        for s in (-1, 1):
            if socket:
                for k in (-1, 1):
                    box('slot', (.0022, .001, .008), (x + nx * .0033 * s + math.cos(a) * .0062 * k, y + ny * .0033 * s + math.sin(a) * .0062 * k, zz), M['black'], 0, 1, (0, 0, yaw), solid=False)
            else:
                box('key', (.044, .003, .028), (x + nx * .004 * s, y + ny * .004 * s, zz), M['gloss'], .001, 1, (0, 0, yaw), solid=False)


def ldk(M):
    ROOM[0] = 'ldk'
    # the table: nothing on it. Its top is what the glass house and the liquids know.
    box('table_top', (1.50, .93, .030), (0, .005, -.140), M['table'], .004, 3, solid=True, kind='wood', dens=4.0, uvoff=(.3, .1))
    for x in (-.69, .69):
        for y in (-.40, .41):
            box('table_leg', (.06, .06, .69), (x, y, -.50), M['table'], .004, 1, kind='wood')
    for y in (-.40, .41):
        box('apron', (1.32, .022, .07), (0, y, -.19), M['table'], .002, solid=False)
    for x in (-.69, .69):
        box('apron', (.022, .75, .07), (x, .005, -.19), M['table'], .002, solid=False)
    for x, y, r in ((-.36, .86, 0), (.42, .90, 6), (-1.16, -.02, 92)):
        model('dining_chair_02', (x, y, F), (0, 0, r + 180), 1.0, 5000, boxes=[(0, 0, 0, 1, 1, .50), (0, .82, .5, 1, 1, 1)], kind='soft')
    # pendant over the table
    model('modern_ceiling_lamp_01', (0, .02, .80), (0, 0, 0), 1.0, 3500, solid=False)
    lamp('table_lamp', .30, .30, (0, .02, .79), (0, .02, 0), 15.0, (1.0, .84, .62), 'key')
    # kitchen along the north wall
    kx0, kx1, yb = -.30, 2.02, 2.60
    z1 = F + .85
    box('k_base', (kx1 - kx0, .56, .75), ((kx0 + kx1) / 2, yb - .28, F + .475), M['white'], .002, dens=1)
    box('k_kick', (kx1 - kx0, .50, .10), ((kx0 + kx1) / 2, yb - .25, F + .05), M['dark'], 0, solid=False)
    for i, (x0, x1, dr) in enumerate(((-.29, .30, 3), (.31, .90, 1), (.91, 1.46, 2), (1.47, 2.01, 3))):
        zz = F + .115
        hs = {3: (.30, .22, .195), 1: (.725,), 2: (.36, .36)}[dr]
        for h in hs:
            box('k_front', (x1 - x0 - .006, .020, h - .006), ((x0 + x1) / 2, yb - .57, zz + h / 2), M['wood'], .002, 1, solid=False)
            box('k_pull', (x1 - x0 - .10, .014, .010), ((x0 + x1) / 2, yb - .588, zz + h - .030), M['alu'], .002, 1, solid=False)
            zz += h
    # worktop with the sink let into it
    sx0, sx1, sy0, sy1 = .36, .92, yb - .50, yb - .12
    for x0, x1, y0, y1 in ((kx0 - .01, sx0, yb - .61, yb), (sx1, kx1, yb - .61, yb), (sx0, sx1, yb - .61, sy0), (sx0, sx1, sy1, yb)):
        box('k_top', (x1 - x0, y1 - y0, .03), ((x0 + x1) / 2, (y0 + y1) / 2, z1 - .015), M['marble'], 0, kind='floor', uvoff=(0, 0))
    s = M['steel']
    box('sink_b', (sx1 - sx0, sy1 - sy0, .004), ((sx0 + sx1) / 2, (sy0 + sy1) / 2, z1 - .19), s, 0, solid=False)
    for x in (sx0, sx1):
        box('sink_s', (.004, sy1 - sy0, .19), (x, (sy0 + sy1) / 2, z1 - .094), s, 0, solid=False)
    for y in (sy0, sy1):
        box('sink_s', (sx1 - sx0, .004, .19), ((sx0 + sx1) / 2, y, z1 - .094), s, 0, solid=False)
    cyl('sink_d', .04, .006, (.64, yb - .32, z1 - .186), M['chrome'], seg=20)
    tube('tap', [(.64, yb - .075, z1), (.64, yb - .075, z1 + .20), (.64, yb - .11, z1 + .27), (.64, yb - .20, z1 + .27), (.64, yb - .235, z1 + .235)], .011, M['chrome'], 10)
    cyl('tap_f', .023, .03, (.64, yb - .075, z1 + .015), M['chrome'], seg=20)
    tube('tap_l', [(.655, yb - .075, z1 + .05), (.70, yb - .085, z1 + .075)], .006, M['chrome'], 6)
    # hob with three rings, a pot on it
    box('hob', (.58, .48, .012), (1.66, yb - .31, z1 + .006), M['screen'], .003, 1, solid=False)
    for x, y, r in ((1.52, yb - .38, .085), (1.80, yb - .38, .085), (1.66, yb - .17, .06)):
        for k in range(6):
            a = k * math.pi / 3
            box('trivet', (r * .9, .008, .010), (x + math.cos(a) * r * .62, y + math.sin(a) * r * .62, z1 + .028), M['dark'], .001, 1, (0, 0, math.degrees(a)), solid=False)
        cyl('burner', r * .42, .014, (x, y, z1 + .018), M['alu'], seg=20)
    for i in range(3):
        cyl('knob', .018, .022, (1.50 + i * .16, yb - .592, z1 - .045), M['black'], (90, 0, 0), 18, .002)
    model('pot_enamel_01', (1.52, yb - .38, z1 + .034), (0, 0, 30), .8, 3500, res=512)
    model('brass_pan_01', (1.90, yb - .05, z1 + .42), (78, 0, 10), .72, 1500, solid=False)
    # tiles, wall cupboards, hood
    quad('splash', kx1 - kx0 + .02, .62, ((kx0 + kx1) / 2, yb - .004, z1 + .31), M['tiles'], (90, 0, 0))
    for i in range(3):
        x0 = kx0 + i * .565
        box('k_wall', (.563, .33, .62), (x0 + .2825, yb - .165, F + 1.80), M['white'], .002)
        box('k_wfront', (.555, .018, .612), (x0 + .2825, yb - .339, F + 1.80), M['wood'], .002, 1, solid=False)
    box('hood', (.60, .52, .05), (1.70, yb - .26, F + 1.56), M['steel'], .003)
    box('hood_t', (.60, .33, .54), (1.70, yb - .165, F + 1.84), M['steel'], .003)
    box('k_strip', (1.5, .03, .012), (.45, yb - .28, F + 1.482), M['lampc'], 0, solid=False)
    lamp('kitchen', 1.4, .05, (.45, yb - .28, F + 1.47), (.45, yb - .3, F), 9.0, (1.0, .92, .78), 'key')
    model('wooden_cutting_board', (.02, yb - .10, z1 + .16), (82, 0, 0), .8, 800, solid=False)
    model('plastic_thermos', (.20, yb - .14, z1), (0, 0, 50), 1.0, 1500)
    # dish rack with plates
    for i in range(6):
        cyl('dish', .10, .008, (1.02 + i * .022, yb - .20, z1 + .11), M['porc'], (0, 82, 0), 28, .003)
    for y in (yb - .30, yb - .10):
        tube('rack', [(.98, y, z1 + .012), (1.20, y, z1 + .012), (1.20, y, z1 + .07), (.98, y, z1 + .07)], .003, M['chrome'], 6, True, False)
    # rice cooker and kettle
    lathe('cooker', [(0, 0), (.115, .002), (.128, .03), (.130, .13), (.118, .175), (.07, .205), (0, .21)], (-.12, yb - .28, z1), M['gloss'], 32, 50, True)
    box('cooker_p', (.09, .012, .05), (-.12, yb - .405, z1 + .10), M['black'], .004, 1, (12, 0, 0), solid=False)
    # refrigerator
    box('fridge', (.60, .62, 1.72), (2.375, yb - .33, F + .87), M['gloss'], .012, 3)
    for z, h in ((F + .30, .52), (F + .76, .36), (F + 1.34, .74)):
        box('fridge_d', (.592, .035, h), (2.375, yb - .652, z), M['gloss'], .010, 2, solid=False)
        box('fridge_h', (.50, .012, .012), (2.375, yb - .676, z + h / 2 - .02), M['alu'], .003, 1, solid=False)
    # magnets and a note on the refrigerator
    for x, z, c in ((2.26, F + 1.50, (.75, .10, .08)), (2.44, F + 1.45, (.10, .32, .70)), (2.50, F + 1.56, (.85, .62, .08))):
        cyl('magnet', .013, .006, (x, yb - .673, z), plain('mag%d' % int(c[0] * 100), c, .35), (90, 0, 0), 18, .001)
    box('note', (.09, .0006, .12), (2.35, yb - .6705, F + 1.46), M['paper'], 0, 1, (0, 3, 0), solid=False)
    # living corner: sofa, low table on a rug, television
    sofa(M, (-.36, -1.78), 90)
    box('rug', (1.55, 1.75, .010), (.92, -1.75, F + .005), M['rug'], .004, 1, solid=False)
    for x in (.76, 1.24):
        for y in (-2.06, -1.44):
            cyl('low_leg', .018, .32, (x, y, F + .17), M['walnut'], seg=12)
    box('low_top', (.62, .92, .028), (1.0, -1.75, F + .345), M['walnut'], .006, 2, kind='wood')
    model('standing_picture_frame_01', (2.40, -2.20, F + .68), (0, 0, -70), .8, 1000)
    model('gamepad', (1.04, -1.98, F + .359), (0, 0, 70), 1.0, 2500, solid=False)
    model('modern_wooden_cabinet', (2.44, -1.36, F), (0, 0, -90), 1.0, 7000)
    tv(M, (2.50, -1.30, F + .68), -90)
    model('gaming_console', (2.42, -.42, F + .68), (0, 0, -80), 1.0, 3000)
    model('potted_plant_02', (-1.52, -2.52, F), (0, 0, 40), 1.0, 14000, res=1024, boxes=[(.3, .3, 0, .7, .7, .45)])
    # shelf with books against the west wall
    model('wooden_display_shelves_01', (-1.71, 1.18, F), (0, 0, 90), 1.0, 3200, boxes=[(0, 0, 0, 1, 1, 1)])
    books((-1.70, .80, F + 1.09), 90, .30, 3)
    books((-1.70, 1.55, F + .72), 90, .30, 5)
    model('boombox', (-1.68, 1.20, F + 1.455), (0, 0, 82), .85, 3000)
    model('potted_plant_04', (-1.68, .74, F + 1.455), (0, 0, 0), .55, 3000)
    # curtains
    tube('rail', [(-1.45, Y0 + .09, F + 2.16), (1.75, Y0 + .09, F + 2.16)], .012, M['alu'], 8, bez=False)
    cloth('drape', -1.42, -.92, Y0 + .10, F + .02, F + 2.14, M['drape'], 7, .040, seed=1)
    cloth('drape', 1.24, 1.72, Y0 + .10, F + .02, F + 2.14, M['drape'], 7, .040, seed=2)
    # air conditioner, picture, switches, sockets, bin, ceiling light
    aircon(M, (-1.79, 1.10, F + 2.12), 90)
    model('hanging_picture_frame_02', (X1 - .012, .75, F + 1.35), (0, 0, -90), .9, 1500, solid=False)
    plate(-.90, 2.597, F + 1.20, 0, M, 3)
    plate(-1.897, .25, F + .25, 90, M, 1, True)
    plate(X1 - .003, .30, F + .25, 90, M, 1, True)
    box('intercom', (.10, .022, .16), (-.72, 2.589, F + 1.42), M['white'], .004, 2, solid=False)
    box('intercom_s', (.075, .002, .055), (-.72, 2.577, F + 1.455), M['screen'], 0, solid=False)
    lathe('waste', [(0, .004), (.10, .004), (.125, .28), (.130, .285), (.118, .278), (.095, .012), (0, .012)], (2.52, .30, F), M['dark'], 28, 40, True)
    cyl('ceil', .24, .055, (.95, -1.70, T - .0275), M['lampc'], seg=48, bevel=.010)
    cyl('ceil_r', .26, .030, (.95, -1.70, T - .015), M['white'], seg=48, bevel=.004)
    lamp('living', .44, .44, (.95, -1.70, T - .065), (.95, -1.70, F), 17.0, (1.0, .90, .74), 'key')
    bowl((1.0, -1.62, F + .359))
    # inner door to the hall stands open
    leaf(-1.79, 2.60, -86, M['wood'], M['alu'], 1, glass=M['frost'])
    probe('ldk', (.3, -.35, F + 1.25), (-1.9, Y0, F), (X1, 2.6, T))


def bowl(at):
    model('wooden_bowl_01', at, (0, 0, 20), .55, 2500)
    for i, (x, y, z) in enumerate(((.03, .03, .035), (-.05, .02, .035), (.0, -.05, .035))):
        model('food_apple_01', (at[0] + x, at[1] + y, at[2] + z), (20 * i, 15, 70 * i), .8, 900, solid=False)


def books(at, yaw, length, seed):
    """A row of books, spine outward."""
    rnd = random.Random(seed)
    pal = [(.55, .10, .08), (.10, .22, .42), (.78, .74, .62), (.12, .30, .20), (.80, .55, .10), (.25, .25, .27), (.70, .70, .72), (.40, .12, .32), (.05, .35, .45), (.90, .86, .78)]
    a = math.radians(yaw)
    x = -length / 2
    while x < length / 2 - .01:
        w, h, d = rnd.uniform(.010, .032), rnd.uniform(.17, .25), rnd.uniform(.12, .17)
        c = rnd.choice(pal)
        i = pal.index(c)
        m = mat('book%d' % i, 'Paper006', scale=3.0, tint=c, ra=0.05, res=512)
        u = (at[0] + math.cos(a) * (x + w / 2), at[1] + math.sin(a) * (x + w / 2), at[2] + h / 2)
        lean = rnd.choice((0, 0, 0, 0, 5))
        box('book', (w, d, h), u, m, .0015, 1, (0, lean, yaw), solid=False)
        x += w + (.012 if lean else .0008)


def sofa(M, at, yaw):
    c = M['cloth']
    a = math.radians(yaw)
    P = lambda u, v, z: (at[0] + math.cos(a) * u - math.sin(a) * v, at[1] + math.sin(a) * u + math.cos(a) * v, F + z)
    soft('sofa_base', (1.70, .80, .20), P(0, 0, .20), c, .03, rot=(0, 0, yaw))
    for s in (-1, 1):
        soft('sofa_arm', (.18, .82, .34), P(s * .82, 0, .42), c, .06, .01, (0, 0, yaw))
        soft('sofa_seat', (.70, .62, .17), P(s * .36, -.07, .385), c, .05, .02, (0, 0, yaw), 3, True, 'soft', .003, 3 + s)
        soft('sofa_back', (.70, .20, .46), P(s * .36, .27, .62), c, .07, .02, (-10, 0, yaw), 3, True, 'soft', .003, 5 + s)
        for v in (-.32, .32):
            cyl('sofa_leg', .02, .10, P(s * .74, v, .05), M['walnut'], seg=10)
    soft('cushion', (.42, .13, .40), P(-.52, .10, .66), M['cush'], .05, .045, (-24, 0, yaw + 6), 3, False, 'soft', .004, 9)
    soft('cushion', (.42, .13, .40), P(.55, .10, .66), M['duvet'], .05, .045, (-26, 0, yaw - 8), 3, False, 'soft', .004, 8)


def tv(M, at, yaw):
    a = math.radians(yaw)
    P = lambda u, v, z: (at[0] + math.cos(a) * u - math.sin(a) * v, at[1] + math.sin(a) * u + math.cos(a) * v, at[2] + z)
    box('tv', (1.12, .035, .65), P(0, 0, .40), M['black'], .004, 2, (0, 0, yaw))
    box('tv_s', (1.10, .002, .625), P(0, -.0185, .402), M['screen'], 0, 1, (0, 0, yaw), solid=False)
    box('tv_neck', (.10, .03, .09), P(0, .01, .045), M['black'], .002, 1, (0, 0, yaw), solid=False)
    box('tv_foot', (.46, .22, .012), P(0, 0, .006), M['black'], .004, 1, (0, 0, yaw), solid=False)
    cyl('tv_led', .003, .002, P(.50, -.0190, .079), glow('led_red', (1.0, .05, .03), 2.5), (90, 0, yaw), 10, 0)


def aircon(M, at, yaw):
    a = math.radians(yaw)
    P = lambda u, v, z: (at[0] + math.cos(a) * u - math.sin(a) * v, at[1] + math.sin(a) * u + math.cos(a) * v, at[2] + z)
    box('ac', (.80, .23, .29), P(0, 0, 0), M['white'], .030, 4, (0, 0, yaw))
    box('ac_slot', (.70, .10, .035), P(0, -.075, -.128), M['dark'], .004, 1, (0, 0, yaw), solid=False)
    box('ac_flap', (.70, .085, .006), P(0, -.105, -.140), M['white'], .002, 1, (28, 0, yaw), solid=False)
    cyl('ac_led', .003, .002, P(.33, -.116, -.055), M['green'], (90, 0, yaw), 10, 0)


def tatami(M):
    ROOM[0] = 'tatami'
    # five mats, each with its woven border
    y1 = 0.0
    for x, y, w, d, r in ((-4.255, -2.0, .89, 1.79, 0), (-3.36, -2.0, .89, 1.79, 0), (-2.465, -2.0, .89, 1.79, 0), (-3.81, -.55, 1.78, 1.09, 1), (-2.465, -.55, .89, 1.09, 0)):
        m = box('mat', (w, d, .022), (x, y, F + .011), M['tatami'], .002, 1, solid=True, kind='floor')
        if r:
            for q in (-1, 1):
                box('heri', (w, .028, .0012), (x, y + q * (d / 2 - .014), F + .0225), M['heri'], 0, solid=False)
        else:
            for q in (-1, 1):
                box('heri', (.028, d, .0012), (x + q * (w / 2 - .014), y, F + .0225), M['heri'], 0, solid=False)
    z = F + .022
    # sliding doors: closet, and the opening to the living room
    pat = mat('fl_fusuma', 'Paper006', scale=.9, tint=(.93, .90, .82), ra=.2)
    wall('closet_top', (X0, .03), (-2.02, .03), F + 2.0, T, .06, M['sand'], M['sand'])
    for i, x in enumerate((-4.02, -2.70)):
        box('fusuma', (1.36, .022, 1.975), (x, .0 + .026 * i, z + .99), pat, .001, 1)
        for s in (-1, 1):
            box('fus_edge', (.018, .026, 1.975), (x + s * .672, .026 * i, z + .99), M['dark'], .001, 1, solid=False)
        for q in (0.01, 1.965):
            box('fus_edge', (1.36, .026, .018), (x, .026 * i, z + q), M['dark'], .001, 1, solid=False)
        cyl('hikite', .026, .003, (x + (.58 if i == 0 else -.58), -.012 + .026 * i, z + .92), M['walnut'], (90, 0, 0), 24, .001)
    box('fusuma', (.022, .90, 1.975), (-1.94, -1.10, z + .97), pat, .001, 1)
    for s in (-1, 1):
        box('fus_edge', (.026, .018, 1.975), (-1.94, -1.10 + s * .441, z + .97), M['dark'], .001, 1, solid=False)
    # paper screens before the window
    for i, x in enumerate((-3.92, -2.92)):
        shoji(M, x, Y0 + .055 + .030 * i, .88, z + .02, 1.96)
    # low table with a quilt, cushions, chest, lamp, ukulele
    kx, ky = -3.30, -1.45
    q = mat('fl_quilt', 'rough_linen', 'ph', 1.6, (.62, .20, .16), 1.1, nstr=.8)
    skirt(q, kx, ky, .75, z, .36)
    box('kotatsu', (.78, .78, .032), (kx, ky, z + .386), M['walnut'], .008, 2, kind='wood')
    for x, y, r in ((kx - .72, ky, 0), (kx + .70, ky - .1, 8), (kx + .05, ky + .72, 3)):
        soft('zabuton', (.52, .54, .07), (x, y, z + .037), M['duvet'], .03, .012, (0, 0, r), 3, True, 'soft', .003, int(x * 10))
    model('tea_set_01', (kx, ky, z + .402), (0, 0, 20), .55, 5000, solid=False)
    model('vintage_wooden_drawer_01', (-4.40, -.36, z), (0, 0, 0), .62, 2500)
    model('Ukulele_01', (-4.46, -2.55, z + .03), (-14, 0, 40), 1.0, 2200)
    lathe('andon', [(.10, 0), (.12, .01), (.12, .02), (.105, .025), (.105, .36), (.115, .365), (.115, .38), (.02, .385)], (-2.28, -.28, z), M['shoji'], 6, 10, True)
    bulb('andon', (-2.28, -.28, z + .20), 3.0, (1.0, .78, .48), 'prac', .05, False)
    # pendant with a paper shade
    lathe('shade', [(.03, .22), (.22, .10), (.25, .0), (.245, .0), (.21, .095), (.03, .21)], (-3.30, -1.45, T - .62), M['shoji'], 32, 50)
    cyl('cord', .004, .42, (-3.30, -1.45, T - .21), M['dark'], seg=8, bevel=0)
    cyl('ring', .13, .025, (-3.30, -1.45, T - .56), M['lampo'], seg=32, bevel=.008)
    lamp('tatami', .30, .30, (-3.30, -1.45, T - .60), (-3.30, -1.45, F), 11.0, (1.0, .84, .60), 'prac')
    probe('tatami', (-3.3, -1.3, F + 1.2), (X0, Y0, F), (-2.02, 0.0, T))


def shoji(M, x, y, w, z, h):
    box('shoji', (w - .04, .003, h - .05), (x, y, z + h / 2), M['shoji'], 0, solid=False)
    for s in (-1, 1):
        box('sh_f', (.028, .022, h), (x + s * (w / 2 - .014), y, z + h / 2), M['wood'], .001, 1, solid=False)
    for q in (.014, h - .014):
        box('sh_f', (w - .05, .022, .028), (x, y, z + q), M['wood'], .001, 1, solid=False)
    for i in range(1, 4):
        box('sh_b', (.007, .012, h - .05), (x - w / 2 + w * i / 4, y + .004, z + h / 2), M['wood'], 0, solid=False)
    for i in range(1, 7):
        box('sh_b', (w - .05, .012, .007), (x, y + .004, z + h * i / 7), M['wood'], 0, solid=False)
    block((x, y, z + h / 2), (w, .03, h), 'wall', 0, 'shoji')


def skirt(m, x, y, s, z, h):
    """A quilt hanging from the edges of a square top and spreading on the floor."""
    n = 40
    V, Fa, U = [], [], []
    rings = ((.98, h, 0), (1.03, h - .02, .1), (1.18, h * .55, .5), (1.42, .05, 1), (1.72, .018, 1), (1.76, .004, 1))
    for k, (r, zz, w) in enumerate(rings):
        for i in range(n):
            a = 2 * math.pi * i / n
            c, d = math.cos(a), math.sin(a)
            q = (abs(c) ** 5 + abs(d) ** 5) ** (-1 / 5)
            e = r * (1 + .035 * w * math.sin(a * 9 + k) + .02 * w * math.sin(a * 17))
            V.append((x + c * q * s / 2 * e, y + d * q * s / 2 * e, z + zz + .012 * w * math.sin(a * 13 + 1) * (k < 4)))
    for k in range(len(rings) - 1):
        for i in range(n):
            j = (i + 1) % n
            Fa.append((k * n + j, k * n + i, (k + 1) * n + i, (k + 1) * n + j))
            U += [(j / n * 4 if j else 4, k * .2), (i / n * 4, k * .2), (i / n * 4, k * .2 + .2), (j / n * 4 if j else 4, k * .2 + .2)]
    o = mesh('quilt', V, Fa, m, U, 80)
    block((x, y, z + h / 2), (s * 1.1, s * 1.1, h), 'soft', 0, 'quilt')
    block((x, y, z + .01), (s * 1.7, s * 1.7, .02), 'soft', 0, 'quilt')


def bedroom(M):
    ROOM[0] = 'bed'
    # built-in closet along the south side
    y = 1.50
    for i, x in enumerate((-4.03, -2.69)):
        box('closet', (1.34, .028, 2.36), (x, y - .03 * i, F + 1.19), M['white'], .002, 1)
        box('closet_p', (.018, .012, .5), (x + (.60 if i == 0 else -.60), y + .02 - .03 * i, F + 1.05), M['alu'], .003, 1, solid=False)
    # bed under the west window
    bx, by = -3.68, 4.10
    box('bed_frame', (2.02, 1.02, .20), (bx, by, F + .20), M['walnut'], .008, 2, kind='wood')
    for x in (bx - .92, bx + .92):
        for yy in (by - .42, by + .42):
            box('bed_leg', (.06, .06, .10), (x, yy, F + .05), M['walnut'], .003, 1, solid=False)
    box('bed_head', (.045, 1.04, .75), (bx - 1.0, by, F + .50), M['walnut'], .010, 2)
    soft('mattress', (1.94, .97, .20), (bx, by, F + .385), M['linen'], .05, .008)
    soft('duvet', (1.42, 1.10, .11), (bx + .24, by, F + .515), M['duvet'], .05, .030, (0, 1, 0), 3, True, 'soft', .012, 21)
    soft('duvet_fold', (.26, 1.09, .07), (bx - .44, by, F + .565), M['linen'], .03, .010, (0, -4, 0), 3, False, 'soft', .008, 22)
    soft('pillow', (.40, .62, .13), (bx - .74, by, F + .545), M['linen'], .055, .040, (0, 8, 0), 3, True, 'soft', .008, 23)
    # bedside table with the only alarm clock there is, and a lamp
    model('side_table_01', (-4.42, 5.02, F), (0, 0, 0), .72, 2000)
    zt = F + bpy_top('side_table_01', .72)
    model('alarm_clock_01', (-4.36, 4.94, zt), (0, 0, 38), 1.0, 4000)
    lathe('blamp', [(0, 0), (.06, .002), (.062, .014), (.015, .022), (.010, .03), (.010, .20), (.016, .205), (0, .206)], (-4.50, 5.12, zt), M['walnut'], 24, 40)
    lathe('blamp_s', [(.095, .17), (.070, .31), (.068, .31), (.092, .17)], (-4.50, 5.12, zt), M['shoji'], 28, 60)
    bulb('bedside', (-4.50, 5.12, zt + .235), 5.0, (1.0, .78, .50), 'prac', .04)
    # desk in the corner by the north window
    box('desk', (1.10, .55, .028), (-2.62, 5.98, F + .72), M['wood'], .004, 2, kind='wood')
    for x in (-3.13, -2.11):
        box('desk_leg', (.03, .50, .70), (x, 5.98, F + .355), M['wood'], .003, 1)
    model('classic_laptop', (-2.66, 5.95, F + .734), (0, 0, 180), 1.0, 4500)
    model('desk_lamp_arm_01', (-3.02, 6.12, F + .734), (0, 0, 200), .8, 4000, solid=False)
    books((-2.28, 6.18, F + .734), 0, .26, 11)
    model('mid_century_lounge_chair', (-2.66, 5.30, F), (0, 0, 10), .82, 3500, boxes=[(0, 0, 0, 1, 1, .45), (0, .7, .45, 1, 1, 1)], kind='soft')
    model('drawer_cabinet', (-2.28, 4.35, F), (0, 0, -90), .82, 6000)
    model('football', (-2.35, 1.85, F), (0, 0, 0), 1.0, 1400, pick=1)
    model('baseball_bat', (-2.10, 1.68, F), (-7, 5, 0), 1.0, 700, solid=False)
    box('rug_b', (1.1, 1.7, .012), (-3.05, 2.75, F + .006), M['rug'], .004, 1, solid=False)
    quad('poster', .50, .70, (-2.024, 2.05, F + 1.45), poster(), (90, 0, -90), uv=(0, 0, 1, 1))
    tube('rail', [(X0 + .07, 1.85, F + 2.16), (X0 + .07, 3.88, F + 2.16)], .012, M['alu'], 8, bez=False)
    cloth('drape', 1.88, 2.22, X0 + .08, F + .55, F + 2.14, M['drapeb'], 5, .036, 'y', seed=4)
    cloth('drape', 3.50, 3.85, X0 + .08, F + .55, F + 2.14, M['drapeb'], 5, .036, 'y', seed=5)
    leaf(-2.055, 2.96, -91, M['wood'], M['alu'], 1)
    plate(-2.023, 3.88, F + 1.20, 90, M, 2)
    plate(X0 + .003, 5.5, F + .25, 90, M, 1, True)
    cyl('ceil', .22, .05, (-3.30, 3.70, T - .025), M['lampo'], seg=44, bevel=.010)
    lamp('bedroom', .40, .40, (-3.30, 3.70, T - .06), (-3.30, 3.70, F), 14.0, (1.0, .86, .66), 'prac')
    probe('bed', (-3.2, 3.4, F + 1.25), (X0, 1.5, F), (-2.02, Y1, T))


def bpy_top(name, scale):
    j = json.load(open(f'{SRC}/mdl/{name}/{name}.gltf'))
    lo, hi = 1e9, -1e9
    for m in j['meshes']:
        for p in m['primitives']:
            a = j['accessors'][p['attributes']['POSITION']]
            lo, hi = min(lo, a['min'][1]), max(hi, a['max'][1])
    return (hi - lo) * scale


def poster():
    def f(d, im):
        w, h = im.size
        d.rectangle((0, 0, w, h), (236, 230, 214))
        d.rectangle((40, 40, w - 40, h - 40), (28, 74, 122))
        d.ellipse((w * .22, h * .16, w * .78, h * .16 + w * .56), (232, 196, 66))
        for i in range(7):
            y = h * (.55 + .06 * i)
            d.polygon([(40, y + 60), (w * .3, y - 10 * (i % 3)), (w * .6, y + 34), (w - 40, y - 24 + 8 * i), (w - 40, h - 40), (40, h - 40)], (24 + 14 * i, 60 + 18 * i, 84 + 12 * i))
    return mat('fl_poster', img=picture(OUT + '/poster.png', 512, 720, f), ra=.55, res=512)


def hall(M):
    ROOM[0] = 'hall'
    # shoe cupboard in the recess, shoes, umbrellas, mat
    box('shoes', (.36, 1.02, .92), (-.605, 5.72, F + .40), M['white'], .003, 1)
    for i in range(2):
        box('shoes_d', (.018, .50, .90), (-.794, 5.465 + i * .51, F + .40), M['wood'], .002, 1, solid=False)
    box('shoes_t', (.385, 1.04, .025), (-.610, 5.72, F + .872), M['walnut'], .003, 1, kind='wood')
    model('potted_plant_01', (-.60, 5.98, F + .885), (0, 0, 0), .42, 9000, solid=False)
    lathe('keys', [(0, .004), (.05, .004), (.07, .03), (.075, .032), (.055, .0), (0, 0)], (-.62, 5.50, F + .886), M['porc'], 28, 40)
    model('rubber_boots', (-1.70, 6.05, F - .10), (0, 0, 80), 1.0, 5000, pick=0, solid=True)
    for x, y, r in ((-1.45, 5.45, 4), (-1.33, 5.46, -6)):
        shoe((x, y, F - .10), r)
    lathe('stand', [(0, 0), (.09, 0), (.095, .01), (.085, .45), (.080, .45), (.088, .02), (0, .02)], (-1.02, 6.12, F - .10), M['dark'], 24, 40, True)
    for i, c in enumerate(((.06, .10, .22), (.35, .05, .05))):
        m = plain('umb%d' % i, c, .55)
        lathe('umbrella', [(.002, 0), (.012, .10), (.030, .55), (.012, .62), (.007, .63), (.007, .78)], (-1.03 + .03 * i, 6.10 + .02 * i, F - .08), m, 14, 60, rot=(4 - 9 * i, 5 * i, 0))
    box('mat_g', (.72, .42, .012), (-1.36, 4.86, F + .006), M['rug'], .004, 1, solid=False)
    leafs = M['wood']
    leaf(-.73, 2.775, 1.5, leafs, M['alu'], 1, .62)
    leaf(-.875, 4.735, 90, leafs, M['alu'], 1, .66)
    plate(-1.897, 4.60, F + 1.20, 90, M, 2)
    plate(-1.897, 4.10, F + .25, 90, M, 1, True)
    model('hanging_picture_frame_01', (-1.888, 4.38, F + 1.45), (0, 0, 90), .8, 900, solid=False)
    for y in (3.55, 5.35):
        cyl('spot', .050, .012, (-1.375, y, T - .006), M['lampo'], seg=28, bevel=.002)
        cyl('spot_r', .062, .008, (-1.375, y, T - .004), M['white'], seg=28, bevel=.002)
    lamp('hall', .10, .10, (-1.375, 3.55, T - .02), (-1.375, 3.55, F), 6.0, (1.0, .84, .60), 'prac', False)
    lamp('genkan', .10, .10, (-1.375, 5.35, T - .02), (-1.375, 5.35, F), 7.0, (1.0, .84, .60), 'prac')
    # breaker box over the entrance
    box('breaker', (.36, .09, .22), (-1.375, Y1 - .05, F + 2.20), M['white'], .005, 1, solid=False)
    probe('hall', (-1.375, 4.3, F + 1.3), (-1.9, 2.72, F), (-.85, Y1, T))


def shoe(at, yaw):
    m, s = plain('shoe', (.62, .62, .60), .7), plain('sole', (.80, .80, .77), .6)
    n, k = 14, 9
    V, Fa = [], []
    for i in range(n + 1):
        t = i / n
        w = .042 * (.80 + .35 * math.sin(min(1, t * 1.15) * math.pi) ** .7) * (1 if t < .92 else .86)
        h = .075 - .035 * max(0, t - .35) / .65 if t > .35 else .075
        for j in range(k):
            a = math.pi * j / (k - 1)
            V.append((math.cos(a) * w, -.13 + .26 * t, .018 + math.sin(a) ** .6 * h))
    for i in range(n):
        for j in range(k - 1):
            Fa.append((i * k + j, (i + 1) * k + j, (i + 1) * k + j + 1, i * k + j + 1))
    o = mesh('shoe', V, Fa, m, None, 70)
    o.location, o.rotation_euler = at, (0, 0, math.radians(yaw))
    a = math.radians(yaw)
    soft('sole', (.098, .27, .024), (at[0], at[1], at[2] + .012), s, .011, 0, (0, 0, yaw), 2, True, 'soft')


def toilet(M):
    ROOM[0] = 'toilet'
    p = M['porc']
    x, y = .62, 3.16
    # bowl, seat, lid up, tank
    V = [(.20, 0, 0)]
    prof = [(.11, .0), (.115, .10), (.13, .22), (.175, .36), (.185, .385)]
    n, vs, fs = 32, [], []
    for r, z in prof + [(.150, .388), (.130, .34), (.05, .20), (0, .19)]:
        for i in range(n):
            a = 2 * math.pi * i / n
            e = 1.32 if math.cos(a) < 0 else 1.0
            vs.append((x + r * math.cos(a) * e - .02, y + r * math.sin(a), F + z))
    for k in range(8):
        for i in range(n):
            j = (i + 1) % n
            fs.append((k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i))
    mesh('bowl', vs, fs, p, None, 60)
    block((x - .05, y, F + .19), (.46, .36, .38), 'wall', 0, 'bowl')
    box('wc_foot', (.30, .22, .36), (x + .14, y, F + .18), p, .02, 3, solid=False)
    ring = [(x - .02 + (.168 * math.cos(a) * (1.32 if math.cos(a) < 0 else 1)), y + .168 * math.sin(a), F + .402) for a in np.linspace(0, 2 * math.pi, 29)[:-1]]
    tube('seat', ring, .020, M['white'], 8, True)
    box('wc_unit', (.17, .37, .09), (x + .20, y, F + .43), M['white'], .02, 3, solid=False)
    soft('wc_lid', (.03, .36, .42), (x + .135, y, F + .66), M['white'], .012, 0, (0, 9, 0), 2, False)
    box('tank', (.17, .38, .34), (x + .245, y, F + .66), p, .02, 3)
    box('tank_t', (.18, .39, .03), (x + .245, y, F + .845), p, .010, 2, solid=False)
    tube('tank_tap', [(x + .27, y, F + .86), (x + .27, y, F + .93), (x + .22, y, F + .94), (x + .21, y, F + .92)], .006, M['chrome'], 8)
    # paper, shelf, mat, towel
    cyl('roll', .055, .105, (.05, 3.565, F + .70), M['paper'], (90, 0, 90), 28, .003)
    box('roll_c', (.125, .07, .010), (.05, 3.56, F + .765), M['chrome'], .003, 1, solid=False)
    box('wc_shelf', (.55, .14, .018), (.62, 3.53, F + 1.60), M['wood'], .002, 1)
    for i in range(4):
        cyl('rolls', .053, .105, (.44 + i * .112, 3.53, F + 1.662), M['paper'], (0, 0, 0), 24, .003)
        cyl('rolls_c', .019, .106, (.44 + i * .112, 3.53, F + 1.662), M['trim'], (0, 0, 0), 14, 0)
    model('bleach_bottle', (.72, 2.80, F), (0, 0, 30), 1.0, 900)
    model('plunger', (.84, 2.84, F), (0, 0, 0), .8, 700, solid=False)
    box('wc_mat', (.42, .55, .012), (.16, 3.16, F + .006), M['towel'], .004, 1, solid=False)
    cyl('spot', .050, .012, (.15, 3.16, T - .006), M['lampo'], seg=28, bevel=.002)
    lamp('toilet', .10, .10, (.15, 3.16, T - .02), (.15, 3.16, F), 6.0, (1.0, .88, .70), 'prac', False)
    probe('toilet', (.1, 3.16, F + 1.2), (-.73, 2.72, F), (.95, 3.6, T))


def washroom(M):
    ROOM[0] = 'wash'
    # vanity against the north wall
    vx, vy = -.18, 5.50
    box('van', (.75, .48, .74), (vx, vy - .24, F + .37), M['white'], .003, 1)
    for i in range(2):
        box('van_d', (.365, .016, .62), (vx - .186 + .372 * i, vy - .489, F + .40), M['wood'], .002, 1, solid=False)
        box('van_h', (.012, .012, .14), (vx - .03 + .06 * i, vy - .503, F + .55), M['alu'], .002, 1, solid=False)
    lathe('basin', [(.30, .0), (.33, .10), (.335, .13), (.29, .125), (.22, .035), (.03, .015), (0, .015)], (vx, vy - .26, F + .70), M['porc'], 40, 60)
    for x0, x1, y0, y1 in ((-.38, -.28, -.50, 0), (.28, .38, -.50, 0), (-.28, .28, -.50, -.46), (-.28, .28, -.06, 0)):
        box('van_t', (x1 - x0, y1 - y0, .035), (vx + (x0 + x1) / 2, vy + (y0 + y1) / 2, F + .815), M['porc'], .004, 1, solid=False)
    tube('van_tap', [(vx, vy - .05, F + .83), (vx, vy - .05, F + .95), (vx, vy - .10, F + .99), (vx, vy - .16, F + .97)], .011, M['chrome'], 10)
    box('mirror_b', (.74, .10, .86), (vx, vy - .05, F + 1.40), M['white'], .004, 1)
    box('mirror', (.70, .003, .72), (vx, vy - .102, F + 1.42), plain('fl_mirror', (.92, .93, .93), .02, 1.0), 0, solid=False)
    box('mirror_l', (.60, .05, .03), (vx, vy - .10, F + 1.86), M['lampc'], .008, 1, solid=False)
    lamp('wash', .6, .05, (vx, vy - .14, F + 1.84), (vx, vy - .6, F + 1.0), 7.0, (1.0, .94, .84), 'prac', False)
    lathe('cup', [(0, 0), (.032, 0), (.036, .09), (.034, .09), (.030, .004), (0, .004)], (vx - .31, vy - .13, F + .833), M['duvet'], 20, 50)
    for i, c in enumerate(((.80, .15, .12), (.12, .35, .70))):
        tube('brush', [(vx - .31 + .008 * i, vy - .13, F + .84), (vx - .325 + .03 * i, vy - .12, F + 1.0)], .0045, plain('br%d' % i, c, .3), 6)
    # washing machine
    wx, wy = .60, 5.16
    box('wm', (.60, .60, .92), (wx, wy, F + .52), M['gloss'], .018, 3)
    box('wm_pan', (.66, .66, .06), (wx, wy, F + .03), M['white'], .006, 1, solid=False)
    cyl('wm_ring', .205, .030, (wx, wy - .305, F + .52), M['alu'], (90, 0, 0), 40, .006)
    cyl('wm_glass', .165, .034, (wx, wy - .308, F + .52), M['screen'], (90, 0, 0), 40, .010)
    box('wm_panel', (.56, .006, .10), (wx, wy - .303, F + .90), M['black'], .002, 1, solid=False)
    cyl('wm_knob', .024, .020, (wx + .20, wy - .314, F + .90), M['chrome'], (90, 0, 0), 24, .002)
    box('wm_shelf', (.62, .26, .018), (wx, 5.36, F + 1.42), M['wood'], .002, 1)
    model('all_purpose_cleaner', (wx - .20, 5.36, F + 1.43), (0, 0, 200), 1.0, 1200, solid=False)
    model('multi_cleaner_5_litre', (wx + .10, 5.36, F + 1.43), (0, 0, 170), .7, 1200, solid=False, pick=0)
    model('wicker_basket_02', (.70, 3.98, F), (0, 0, 0), .8, 4500, boxes=[(0, .1, 0, .55, .9, 1)])
    # towel on a rail, bath mat
    tube('trail', [(-.72, 4.95, F + 1.25), (-.66, 4.95, F + 1.25), (-.66, 5.0, F + 1.25), (-.66, 5.36, F + 1.25), (-.66, 5.42, F + 1.25), (-.72, 5.42, F + 1.25)], .007, M['chrome'], 8, bez=False)
    cloth('towel', 5.02, 5.36, -.655, F + .72, F + 1.255, M['towel'], 1, .006, 'y', 4, 9)
    box('bmat', (.42, .60, .014), (.72, 4.32, F + .007), M['towel'], .005, 1, solid=False)
    cyl('spot', .050, .012, (.1, 4.4, T - .006), M['lampo'], seg=28, bevel=.002)
    lamp('wash2', .10, .10, (.1, 4.4, T - .02), (.1, 4.4, F), 6.0, (1.0, .88, .70), 'prac', False)
    probe('wash', (.1, 4.5, F + 1.3), (-.73, 3.72, F), (.95, 5.5, T))


def bath(M):
    ROOM[0] = 'bath'
    x0, x1, y0, y1 = 1.07, 2.70, 3.72, 5.50
    t = M['btile']
    for a, b in (((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y0), (x1, y0))):
        d = Vector((b[0] - a[0], b[1] - a[1]))
        n = Vector((-d.y, d.x)).normalized() * .004
        quad('b_wall', d.length, H, ((a[0] + b[0]) / 2 + n.x, (a[1] + b[1]) / 2 + n.y, F + H / 2), t, (90, 0, math.degrees(math.atan2(-d.y, -d.x))))
    # tub along the east wall
    p, tx0, tx1 = M['porc'], 1.93, 2.69
    ztop = F + .56
    for a, b, c, d in ((tx0, tx1, y0 + .01, y0 + .10), (tx0, tx1, y1 - .10, y1 - .01), (tx0, tx0 + .07, y0 + .10, y1 - .10), (tx1 - .07, tx1, y0 + .10, y1 - .10)):
        box('tub', (b - a, d - c, .56), ((a + b) / 2, (c + d) / 2, F + .28), p, .006, 2)
    box('tub_b', (tx1 - tx0 - .1, y1 - y0 - .16, .06), ((tx0 + tx1) / 2, (y0 + y1) / 2, F + .07), p, 0, kind='floor')
    water = mat('fl_water', None, glass=(.72, .90, .92), tint=(.72, .90, .92), ra=.03)
    quad('water', tx1 - tx0 - .14, y1 - y0 - .20, ((tx0 + tx1) / 2, (y0 + y1) / 2, F + .43), water)
    model('rubber_duck_toy', (2.32, 4.35, F + .415), (0, 0, 40), .55, 1500, solid=False)
    # shower, tap, mirror, shelf, stool, tub
    sx = 1.52
    box('b_counter', (.80, .12, .05), (sx, y1 - .07, F + .62), M['white'], .006, 2)
    box('b_mirror', (.34, .006, .60), (sx, y1 - .012, F + 1.05), bpy.data.materials['fl_mirror'], .001, 1, solid=False)
    cyl('b_mix', .022, .26, (sx, y1 - .09, F + .72), M['chrome'], (0, 90, 0), 20, .003)
    tube('b_spout', [(sx, y1 - .09, F + .71), (sx, y1 - .18, F + .70), (sx, y1 - .21, F + .67)], .010, M['chrome'], 8)
    tube('b_bar', [(sx + .28, y1 - .03, F + .85), (sx + .28, y1 - .03, F + 1.75)], .009, M['chrome'], 8, bez=False)
    tube('b_hose', [(sx + .10, y1 - .09, F + .70), (sx + .16, y1 - .16, F + .50), (sx + .30, y1 - .14, F + .62), (sx + .30, y1 - .10, F + 1.3), (sx + .28, y1 - .08, F + 1.52)], .007, M['alu'], 7, res=6)
    lathe('b_head', [(0, .0), (.010, .01), (.012, .10), (.040, .125), (.042, .14), (0, .142)], (sx + .28, y1 - .08, F + 1.50), M['gloss'], 22, 50, rot=(70, 0, 0))
    for i, c in enumerate(((.10, .35, .32), (.85, .80, .70), (.70, .28, .35))):
        lathe('b_bottle', [(0, 0), (.032, 0), (.034, .01), (.034, .15), (.012, .17), (.012, .19), (.020, .195), (.020, .205), (0, .206)], (sx - .30 + i * .085, y1 - .07, F + .645), plain('bot%d' % i, c, .25), 20, 45)
    lathe('b_stool', [(0, .28), (.13, .28), (.145, .27), (.15, .0), (.14, .0), (.135, .255), (0, .262)], (1.40, 4.72, F), M['duvet'], 28, 50, True)
    lathe('b_bowl', [(0, .0), (.09, 0), (.12, .09), (.125, .095), (.112, .09), (.085, .008), (0, .008)], (1.62, 5.02, F), plain('bowl_y', (.82, .66, .12), .35), 32, 50, True)
    tube('b_pole', [(x0 + .02, 4.05, F + 1.95), (x1 - .02, 4.05, F + 1.95)], .012, M['alu'], 8, bez=False)
    # folding door, half open
    for i, (x, y, r) in enumerate(((1.12, 4.02, 60), (1.12, 4.13, 118))):
        a = math.radians(r)
        box('b_door', (.32, .022, 1.95), (x + math.cos(a) * .0 + .06, y, F + .98), M['frost'], .003, 1, (0, 0, r), solid=False)
    cyl('b_lamp', .075, .05, (1.7, 4.6, T - .025), M['lampo'], seg=28, bevel=.010)
    lamp('bath', .13, .13, (1.7, 4.6, T - .055), (1.7, 4.6, F), 8.0, (1.0, .88, .70), 'prac', False)
    probe('bath', (1.6, 4.6, F + 1.2), (x0, y0, F), (x1, y1, T))


def balcony(M):
    """Outside the windows; belongs to the flat because everybody goes there."""
    ROOM[0] = 'balcony'
    zf = F - .10
    box('bal_f', (7.67, 1.30, .16), ((X0 + X1) / 2 - .045, -3.73, zf - .08), M['conc'], 0, kind='floor', solid=True)
    m = M['alu']
    y = -4.33
    box('bal_curb', (7.67, .10, .16), ((X0 + X1) / 2 - .045, y, zf + .06), M['conc'], .003, 1)
    for z in (zf + .22, zf + 1.13):
        box('bal_rail', (7.67, .045, .04), ((X0 + X1) / 2 - .045, y, z), m, .004, 1, solid=False)
    n = 68
    for i in range(n):
        box('bal_bar', (.014, .014, .90), (X0 - .10 + (X1 - X0 + .14) * i / (n - 1), y, zf + .67), m, 0, solid=False)
    block(((X0 + X1) / 2, y, zf + .55), (7.67, .06, 1.2), 'rail', 0, 'balcony')
    for x in (X0 - .13, X1 + .05):
        box('bal_part', (.05, 1.20, 2.2), (x, -3.72, zf + 1.1), M['white'], .003, 1)
    model('exterior_aircon_unit', (1.98, -3.42, zf), (0, 0, 180), 1.0, 3500, pick=0)
    tube('ac_pipe', [(1.6, -3.30, zf + .3), (1.58, -3.12, zf + .32), (1.58, -3.10, zf + 1.9), (1.58, -3.02, zf + 2.0)], .025, M['white'], 8)
    # washing on the pole
    for x in (-1.8, 1.55):
        tube('hook', [(x, -4.0, F + 2.3), (x, -4.0, F + 1.72), (x, -3.95, F + 1.70)], .012, m, 6)
    tube('pole', [(-2.3, -3.98, F + 1.74), (1.75, -3.98, F + 1.74)], .015, M['chrome'], 8, bez=False)
    shirt(M['linen'], -1.35, F + 1.70)
    shirt(mat('fl_shirt', 'denim_fabric', 'ph', 2.5, (.7, .8, 1.0), two=True), -.75, F + 1.70)
    cloth('towel_o', .0, .55, -3.98, F + .85, F + 1.75, M['towel'], 1, .012, 'x', 5, 3)
    for x, s in ((-4.1, .62), (-3.6, .5)):
        model('potted_plant_02', (x, -4.02, zf), (0, 0, x * 99), s, 7000, res=1024, boxes=[(.3, .3, 0, .7, .7, .45)])
    model('planter_box_02', (-2.95, -4.08, zf), (0, 0, 0), .55, 1800)
    model('watering_can_metal_01', (-2.45, -4.0, zf), (0, 0, 200), .8, 1800)
    probe('balcony', (-.5, -3.75, F + 1.3), (X0, -4.4, F), (X1, -3.1, T))


def shirt(m, x, z):
    V = [(-.10, 0, 0), (.10, 0, 0), (.24, 0, -.06), (.40, 0, -.24), (.32, 0, -.32), (.22, 0, -.20), (.23, 0, -.68), (-.23, 0, -.68), (-.22, 0, -.20), (-.32, 0, -.32), (-.40, 0, -.24), (-.24, 0, -.06)]
    n = 10
    vs, fs = [], []
    for k in range(n + 1):
        t = k / n
        zz = -.68 * t
        w = .10 + .14 * min(1, t / .09) if t < .09 else .235
        for i in range(9):
            u = i / 8 * 2 - 1
            vs.append((x + u * w, -3.98 + .022 * math.sin(u * 7 + t * 4) * t, z + zz))
    for k in range(n):
        for i in range(8):
            fs.append((k * 9 + i, k * 9 + i + 1, k * 9 + i + 10, k * 9 + i + 9))
    for s in (-1, 1):
        b = len(vs)
        vs += [(x + s * .20, -3.98, z - .05), (x + s * .40, -3.97, z - .24), (x + s * .31, -3.985, z - .33), (x + s * .215, -3.98, z - .21)]
        fs.append((b, b + 1, b + 2, b + 3) if s > 0 else (b + 3, b + 2, b + 1, b))
    mesh('shirt', vs, fs, m, None, 80)


def entrance_door(M):
    """The leaf of the front door, modelled at its hinge; it moves."""
    ROOM[0] = 'hall'
    w, t, h = DOOR['size']
    m = mat('fl_front', 'Metal038', scale=1.2, tint=(.22, .27, .28), metal=0.3, ra=.1)
    o = [box('door_home', (w, t, h), (w / 2, 0, h / 2), m, .004, 1, solid=False)]
    for z in (.45, .8, 1.15, 1.5):
        o.append(box('door_home', (w - .12, t + .008, .006), (w / 2, 0, z), M['dark'], 0, solid=False))
    for s in (-1, 1):
        o.append(box('door_home', (.045, .012, .30), (w - .075, s * (t / 2 + .005), 1.0), M['alu'], .003, 1, solid=False))
        o.append(tube('door_home', [(w - .075, s * (t / 2 + .01), 1.08), (w - .075, s * (t / 2 + .055), 1.08), (w - .075, s * (t / 2 + .055), .90), (w - .075, s * (t / 2 + .01), .90)], .010, M['alu'], 8, bez=False))
        o.append(cyl('door_home', .014, .010, (w - .075, s * (t / 2 + .012), 1.22), M['chrome'], (90, 0, 0), 16, .001))
    o.append(cyl('door_home', .008, t + .012, (w / 2, 0, 1.45), M['chrome'], (90, 0, 0), 12, .001))
    for q in o:
        q['part'] = 'door_home'
        q.location = Vector(q.location) + Vector(DOOR['hinge'])
    frame('fcase', (-1.80, Y1 + .09), (-.91, Y1 + .09), F - .10, F + 2.02, m, .035, .20)


def light(M):
    """Daylight through the windows (in the bake: panels in the openings, white)."""
    for n, x0, x1, y, z0, z1 in (('ldk', -1.2, 1.5, Y0 - .16, F, F + 2.05), ('tatami', -4.2, -2.5, Y0 - .16, F, F + 2.05)):
        LIGHTS.append(dict(kind='window', name='win_' + n, c=((x0 + x1) / 2, y + .16, (z0 + z1) / 2), ux=((x1 - x0) / 2, 0, 0), uz=(0, 0, (z1 - z0) / 2), n=(0, 1, 0), group='env', sector='flat', probe=n))
    for y0, y1, z0, z1, n in ((2.0, 3.7, F + .85, F + 2.05, 'bed'), (-1.9, -.9, F + .85, F + 2.0, 'tatami')):
        LIGHTS.append(dict(kind='window', name='win_w_' + n, c=(X0, (y0 + y1) / 2, (z0 + z1) / 2), ux=(0, (y1 - y0) / 2, 0), uz=(0, 0, (z1 - z0) / 2), n=(1, 0, 0), group='env', sector='flat', probe=n))


def calendar_picture():
    """A month: a photograph above, numbers below."""
    def f(d, im):
        from PIL import Image, ImageFont
        d.rectangle((0, 0, 512, 720), (242, 240, 234))
        im.paste(Image.open(f'{OWN_SRC}/t2_000_8/diff.jpg').resize((472, 300)), (20, 20))
        ft = ImageFont.load_default(34)
        for i in range(31):
            c, r = (i + 2) % 7, (i + 2) // 7
            col = (186, 40, 34) if c == 0 else (40, 78, 160) if c == 6 else (48, 48, 50)
            d.text((44 + c * 66, 352 + r * 70), str(i + 1), col, font=ft, anchor='mt')
            if i < 17:
                d.line((26 + c * 66, 350 + r * 70, 62 + c * 66, 384 + r * 70), (120, 60, 60), 3)
        d.line((20, 338, 492, 338), (150, 150, 146), 2)
    return picture(OUT + '/calendar.png', 512, 720, f)


def folded(at, m, n=4, size=(.30, .24), yaw=0.0, h=.028, seed=1):
    """A pile of folded clothes; m: list of materials."""
    r = random.Random(seed)
    z = at[2]
    for i in range(n):
        k = h * r.uniform(.8, 1.25)
        box('fold', (size[0] * r.uniform(.92, 1.03), size[1] * r.uniform(.92, 1.03), k), (at[0] + r.uniform(-.008, .008), at[1] + r.uniform(-.008, .008), z + k / 2), m[i % len(m)], min(.012, k * .45), 2, (0, 0, yaw + r.uniform(-4, 4)), solid=False)
        z += k * .96
    return z


def heaped(at, r_, m, seed=1, h=.12):
    """Clothes thrown into a basket or on a chair."""
    r = random.Random(seed)
    for i in range(6):
        a = r.uniform(0, 6.283)
        soft('heap', (r_ * r.uniform(.8, 1.3), r_ * r.uniform(.6, 1.0), .06), (at[0] + math.cos(a) * r_ * .35, at[1] + math.sin(a) * r_ * .35, at[2] + h * i / 6), m[i % len(m)], .025, .030, (r.uniform(-25, 25), r.uniform(-25, 25), r.uniform(0, 180)), 3, False, 'soft', .012, seed * 10 + i)


def carton_(at, s, yaw=0.0, seed=1, solid=True):
    """A cardboard box with tape."""
    box('ctn', s, (at[0], at[1], at[2] + s[2] / 2), own('kraft', tag='_x', size=.5, tint=(.92, .86, .80)), .003, 1, (0, 0, yaw), solid=solid, kind='wood')
    box('ctn_t', (s[0] + .001, .048, .001), (at[0], at[1], at[2] + s[2] + .0008), plain('fl_tape', (.50, .36, .18), .22), 0, 1, (0, 0, yaw), solid=False)


def life(M):
    """What people leave lying about, wear on walls and floors; the surfaces come from the owner's pictures."""
    r = random.Random(9)
    cl = [own('denim', tag='_c', size=.35), own('linencream', tag='_c'), own('woolgrey', tag='_c'), own('canvasgreen', tag='_c', size=.5), own('corduroy', tag='_c', size=.3), own('linengrey', tag='_c')]
    white = M['white']
    ROOM[0] = 'ldk'
    z1, zl = F + .85, F + .359
    # kitchen: sponge, soap, oil, spices, paper roll, towel, ladles, fruit net
    box('sponge', (.09, .06, .028), (.30, 2.44, z1 + .014), plain('spg', (.80, .70, .10), .9), .005, 1, (0, 0, 8), solid=False)
    lathe('soap', [(0, 0), (.028, 0), (.031, .01), (.031, .13), (.012, .15), (.012, .175), (0, .176)], (.32, 2.53, z1), plain('soapg', (.12, .50, .22), .15), 18, 50)
    for i, (h, c) in enumerate(((.24, (.52, .38, .05)), (.20, (.08, .03, .015)), (.17, (.62, .10, .04)), (.09, (.80, .80, .78)), (.09, (.10, .08, .07)))):
        lathe('oil', [(0, 0), (.026, 0), (.028, .008), (.028, h * .62), (.010, h * .82), (.010, h * .95), (.014, h * .96), (.014, h), (0, h)], (1.245 + (i % 3) * .062, 2.545 - (i // 3) * .07, z1), plain('oil%d' % i, c, .12), 16, 50)
    cyl('kroll', .055, .22, (.10, 2.44, F + 1.44), M['paper'], (0, 90, 0), 24, .003)
    cloth('ktowel', .48, .78, 1.985, F + .36, F + .80, own('checkgreen', tag='_k', size=.12, two=True), 2, .006, 'x', 3, 31)
    for i in range(3):
        tube('ladle', [(1.30 + i * .075, 2.585, z1 + .56), (1.30 + i * .075, 2.578, z1 + .34)], .004, M['steel'], 6)
        lathe('ladle_b', [(.0, .0), (.024, .012), (.032, .03), (.030, .03), (.022, .014), (0, .004)], (1.30 + i * .075, 2.57, z1 + .31), M['steel'], 16, 60)
    tube('ladle_r', [(1.24, 2.585, z1 + .565), (1.52, 2.585, z1 + .565)], .004, M['chrome'], 6, bez=False)
    box('micro', (.46, .34, .27), (2.375, 2.30, F + 1.87), M['black'], .008, 2)
    box('micro_d', (.33, .004, .21), (2.32, 2.128, F + 1.87), M['screen'], .004, 1, solid=False)
    box('kmat', (1.15, .42, .010), (.66, 1.74, F + .005), own('weave2', tag='_m', size=.45), .004, 1, solid=False)
    # walls: calendar, clock, cork board, dents and hand marks
    cal = mat('fl_cal', img=calendar_picture(), ra=.6, res=512)
    quad('cal', .26, .3656, (X1 - .004, 1.62, F + 1.42), cal, (90, 0, -90), uv=(0, 0, 1, 1))
    model('wall_clock', (1.35, -2.875, F + 2.12), (0, 0, 180), .8, 1800, solid=False) if False else None
    box('cork', (.012, .62, .44), (X1 - .008, 2.02 - 1.62, F + 1.45 - 0), own('cork', tag='_b'), .002, 1, solid=False) if False else None
    for i, (x, y, yaw) in enumerate(((-.90, 2.5965, 0), (-1.8965, .30, 90))):
        mark(SMUDGE, .34, .42, (x, y - .001 if yaw == 0 else y, F + 1.14), (90, 0, yaw))
    for x, y, s, c in ((-1.5, 2.1, .9, SCUFF), (-.95, 1.55, .8, SCUFF), (.6, 1.45, 1.1, SCUFF), (1.9, -.9, .9, SCUFF), (-1.2, -1.0, .8, SPOTS), (.25, 1.95, .5, SPOTS)):
        mark(c, s, s, (x, y, F + .0025), (0, 0, r.uniform(0, 360)))
    # low table and sofa: remote, cup, papers, a blanket, a basket with wool
    box('remote', (.045, .16, .016), (.86, -1.52, zl + .008), M['black'], .005, 2, (0, 0, 24), solid=False)
    lathe('mug', [(0, .004), (.034, 0), (.038, .004), (.040, .085), (.037, .085), (.034, .008), (0, .008)], (1.16, -1.42, zl), own('brass', tag='_m') if False else plain('mugc', (.16, .30, .34), .25), 24, 40)
    tube('mug_h', [(1.198, -1.42, zl + .07), (1.225, -1.42, zl + .065), (1.225, -1.42, zl + .03), (1.197, -1.42, zl + .02)], .005, plain('mugc', (.16, .30, .34), .25), 8)
    for i in range(3):
        box('mag', (.21, .28, .004), (.86 + .004 * i, -2.03, zl + .002 + .0042 * i), (own('oldpaper', tag='_g'), M['paper'], own('leaves_au', tag='_g', size=.4))[i], .0005, 1, (0, 0, 12 - 7 * i), solid=False)
    soft('plaid', (.62, .52, .035), (-.44, -2.30, F + .47), own('quilt', tag='_p', size=.35, tint=(3.2, 2.9, 2.4)), .015, .016, (0, 0, 6), 3, False, 'soft', .008, 41)
    lathe('wool_b', [(0, .0), (.13, 0), (.16, .20), (.165, .21), (.15, .20), (.12, .012), (0, .012)], (1.78, -2.55, F), own('wicker', tag='_b', size=.3), 28, 60, True)
    for i, c in enumerate(((.60, .14, .10), (.72, .60, .32), (.15, .28, .42))):
        lathe('wool', [(0, -.05), (.030, -.040), (.050, 0), (.030, .040), (0, .05)], (1.74 + .065 * i, -2.55 + .05 * (i % 2), F + .10 + .05 * (i % 2)), own('ropes', tag='_w%d' % i, size=.05, tint=tuple(k * 1.9 for k in c)), 16, 80)
    box('strip', (.28, .045, .03), (2.52, -2.72, F + .015), white, .004, 1, (0, 0, 80), solid=False)
    tube('cable', [(2.55, -2.60, F + .03), (2.50, -2.35, F + .008), (2.62, -2.10, F + .008), (2.62, -1.80, F + .30)], .0035, M['black'], 6)
    for i, (y, s) in enumerate(((-.05, .30), (.02, .24))):
        carton_((2.42, .84 + .42 * i, F), (.36, .30, .26 - .05 * i), 4 - 9 * i, i) if i == 0 else None
    # tatami room
    ROOM[0] = 'tatami'
    zt = F + .022
    folded((-4.42, -1.55, zt), [own('quilt', tag='_f', size=.4, tint=(3.4, 3.2, 3.0)), M['duvet'], own('clothcream2', tag='_f')], 5, (.42, .92), 0, .085, 3)
    for i in range(7):
        box('news', (.27, .20, .007), (-2.20, -2.62, zt + .004 + .0072 * i), own('oldpaper', tag='_n', tint=(.95, .95, .98), sat=.35), .001, 1, (0, 0, r.uniform(-5, 5)), solid=False)
    lathe('tissue', [(0, 0)] and [(.0, .0), (.075, .0), (.075, .07), (0, .07)], (-2.72, -.42, zt), own('damask', tag='_t', size=.3), 4, 20, rot=(0, 0, 45))
    quad('uchiwa', .24, .24, (-2.95, -.62, zt + .004), own('washi', tag='_u', size=.24), (0, 0, 30))
    lathe('wbask', [(0, 0), (.15, 0), (.17, .16), (.175, .165), (.16, .16), (.14, .012), (0, .012)], (-2.32, -2.12, zt), own('weave', tag='_b', size=.35), 26, 60, True)
    leak(.10, .5, (-4.697, -.55, F + 1.6), 90, False, 1)
    mark(BLOTCH, .7, .7, (-4.10, -.8, zt + .0005), (0, 0, 40))
    # bedroom
    ROOM[0] = 'bed'
    lathe('lbask', [(0, 0), (.19, 0), (.21, .42), (.216, .43), (.20, .42), (.18, .012), (0, .012)], (-2.34, 3.42, F), own('wicker', tag='_l', size=.4), 28, 60, True, solid=True) if False else None
    folded((-2.28, 4.35, F + bpy_top('drawer_cabinet', .82)), cl, 5, (.28, .26), 90, .030, 5)
    folded((-2.72, 5.28, F + .40), [cl[0], cl[4]], 2, (.30, .26), 20, .035, 6)
    carton_((-4.36, 1.78, F), (.44, .32, .30), 2, 1)
    carton_((-4.34, 1.79, F + .30), (.36, .28, .22), -6, 2)
    carton_((-3.86, 1.80, F), (.40, .34, .34), 5, 3)
    for i in range(5):
        k = r.uniform(.022, .04)
        box('bk', (.15, .21, k), (-3.98 + .01 * i, 4.98, F + .03 + .036 * i), (own('leather2', tag='_k'), own('hessian', tag='_k'), own('canvasgreen', tag='_k'), own('oldpaper', tag='_k'), own('damask', tag='_k', size=.4))[i], .002, 1, (0, 0, r.uniform(-14, 14)), solid=False)
    for i, dx in enumerate((-.06, .06)):
        soft('slip', (.095, .255, .045), (-2.95 + dx, 3.42 - .02 * i, F + .024), own('felt', tag='_s'), .02, .004, (0, 0, 8 - 14 * i), 3, False, 'soft', .003, 50 + i)
    quad('cal', .20, .281, (-2.024, 5.55, F + 1.40), cal, (90, 0, -90), uv=(0, 0, 1, 1))
    for i in range(3):
        box('note', (.085, .085, .0006), (-2.95 + i * .11, 6.05 - .03 * i, F + .7348), plain('note%d' % i, ((.85, .78, .25), (.80, .45, .50), (.45, .72, .55))[i], .8), 0, 1, (0, 0, 10 * i - 8), solid=False)
    lathe('pens', [(0, 0), (.036, 0), (.036, .10), (.033, .10), (.033, .006), (0, .006)], (-2.36, 5.82, F + .734), own('expanded', tag='_p', size=.12), 18, 50)
    for i in range(5):
        a = i * 1.256
        tube('pen', [(-2.36 + .012 * math.cos(a), 5.82 + .012 * math.sin(a), F + .74), (-2.36 + .032 * math.cos(a), 5.82 + .032 * math.sin(a), F + .885)], .0036, plain('pen%d' % i, ((.75, .55, .08), (.05, .10, .35), (.6, .06, .05), (.03, .03, .03), (.1, .35, .2))[i], .35), 6, bez=False)
    for x, y, s, c in ((-2.5, 2.5, .8, SCUFF), (-3.4, 5.3, .9, SCUFF), (-2.7, 3.7, .7, SCUFF)):
        mark(c, s, s, (x, y, F + .0025), (0, 0, r.uniform(0, 360)))
    mark(SMUDGE, .30, .40, (-2.0245, 3.86, F + 1.15), (90, 0, -90))
    # corridor and entrance
    ROOM[0] = 'hall'
    box('rack', (.02, .62, .07), (-1.888, 5.62, F + 1.62), M['walnut'], .003, 1, solid=False)
    for i in range(4):
        tube('hookh', [(-1.878, 5.38 + i * .16, F + 1.62), (-1.835, 5.38 + i * .16, F + 1.605), (-1.830, 5.38 + i * .16, F + 1.64)], .005, M['alu'], 6)
    soft('coat', (.13, .44, .86), (-1.80, 5.50, F + 1.19), own('canvasgreen', tag='_h', size=.7), .05, .022, (0, 3, 0), 4, False, 'soft', .014, 61)
    soft('coat_s', (.09, .13, .62), (-1.80, 5.245, F + 1.27), own('canvasgreen', tag='_h', size=.7), .04, .016, (5, 3, 0), 3, False, 'soft', .010, 62)
    soft('bag', (.11, .32, .34), (-1.80, 5.86, F + 1.12), own('leather', tag='_b'), .03, .010, (0, 0, 0), 3, False, 'soft', .008, 63)
    tube('bag_s', [(-1.82, 5.74, F + 1.28), (-1.835, 5.86, F + 1.61), (-1.82, 5.98, F + 1.28)], .007, own('leather', tag='_b'), 6)
    carton_((-1.02, 5.02, F - .10), (.24, .34, .22), 3, 4) if False else None
    folded((-.62, 5.72, F + .886), [own('oldpaper', tag='_l', sat=.4), M['paper'], own('kraft', tag='_l')], 4, (.21, .11), 80, .004, 7)
    quad('meterb', .30, .40, (-.853, 4.62, F + 1.52), own('hatch', tag='_h', size=.4, sat=0, tint=(1.6, 1.6, 1.55)), (90, 0, -90), uv=(0, 0, .3, .4)) if False else None
    for y, z, c in ((3.3, 1.0, SMUDGE), (4.62, 1.15, SMUDGE), (5.2, .35, SCUFF)):
        mark(c, .42, .42, (-1.8955, y, F + z), (90, 0, 90))
    for x, y, s in ((-1.35, 3.6, .8), (-1.35, 5.05, .7)):
        mark(SCUFF, s, s, (x, y, F + .0025), (0, 0, r.uniform(0, 360)))
    for x, y in ((-1.5, 5.75), (-1.2, 5.95)):
        mark(SPOTS, .5, .5, (x, y, F - .0985), (0, 0, r.uniform(0, 360)))
    # washroom: folded towels, a basket of washing, hair dryer, hanger
    ROOM[0] = 'wash'
    folded((.60, 5.14, F + .98), [own('clothcream2', tag='_t', size=.3), M['towel'], own('linengrey', tag='_t', size=.3)], 5, (.34, .26), 0, .032, 8)
    heaped((.70, 3.98, F + .30), .16, [cl[0], cl[1], M['towel'], cl[2]], 9, .10)
    box('hdry', (.05, .15, .05), (-.36, 5.10, F + .86), M['duvet'], .015, 2, (0, 0, 30), solid=False)
    lathe('wsoap', [(0, 0), (.030, 0), (.032, .10), (.010, .12), (.010, .15), (0, .152)], (.05, 5.43, F + .833), own('terrazzo', tag='_s', size=.2), 18, 50)
    leak(.16, .35, (.10, 5.4965, F + .80), 0, False, 2)
    # toilet
    ROOM[0] = 'toilet'
    quad('cal', .15, .211, (-.45, 3.594, F + 1.40), cal, (90, 0, 0), uv=(0, 0, 1, 1))
    lathe('fresh', [(0, 0), (.036, 0), (.030, .05), (.036, .09), (0, .095)], (.92, 3.53, F + 1.609) if False else (.30, 3.53, F + 1.609), plain('freshc', (.35, .62, .50), .2), 20, 40)
    # balcony
    ROOM[0] = 'balcony'
    zf = F - .10
    for i, dx in enumerate((-.055, .055)):
        soft('sandal', (.09, .25, .028), (-.35 + dx, -3.22, zf + .014), own('cork', tag='_s', size=.3), .01, .002, (0, 0, 175 + 8 * i), 2, False, 'soft', .002, 70 + i)
        tube('sandal_t', [(-.35 + dx - .042, -3.26, zf + .03), (-.35 + dx, -3.27, zf + .065), (-.35 + dx + .042, -3.26, zf + .03)], .010, own('leather', tag='_s'), 6)
    lathe('peg_b', [(0, 0), (.11, 0), (.13, .12), (.134, .125), (.12, .12), (.10, .008), (0, .008)], (.62, -4.12, zf), own('weave', tag='_p', size=.25), 22, 60)
    soft('soil', (.42, .28, .12), (-4.25, -3.40, zf + .06), own('sack', tag='_s'), .05, .012, (0, 0, 8), 3, True, 'soft', .010, 71)
    for i in range(9):
        leak(r.uniform(.08, .3), r.uniform(.25, .9), (r.uniform(X0, X1), -3.0785, F + r.uniform(1.9, 2.3)), 0, False, i) if False else None
    for x, s, c in ((-3.0, 1.2, SPOTS), (-1.0, 1.4, BLOTCH), (.9, 1.1, SPOTS), (2.1, .9, BLOTCH), (-4.0, .9, MOSS)):
        mark(c, s, min(s, 1.1), (x, -3.72, zf + .0025), (0, 0, r.uniform(0, 360) if s < 1.0 else 0))
    fallen((X0 + .2, X1 - .2, -4.25, -3.15), 26, zf + .004, 11)
    foot((X1, -4.279), (X0, -4.279), .14, zf + .0, True, .002, 6) if False else None


def build():
    SECTOR[0] = 'flat'
    M = mats()
    shell(M)
    ldk(M)
    tatami(M)
    bedroom(M)
    hall(M)
    toilet(M)
    washroom(M)
    bath(M)
    balcony(M)
    entrance_door(M)
    life(M)
    light(M)
    return M


if __name__ == '__main__':
    from kit import *
    C.reset(int(sys.argv[2]) if len(sys.argv) > 2 else 24, 960, 540)
    build()
    C.world_color((.75, .85, 1.0), 1.2)
    views = {'ldk': ((-.6, -1.55, .55), -20, 14), 'living': ((-1.5, .6, .60), -14, 150), 'tatami': ((-2.2, -.4, .45), -20, 235), 'bed': ((-2.2, 1.8, .5), -16, -28), 'hall': ((-1.4, 2.9, .45), -12, 3), 'wash': ((-.55, 3.85, .55), -14, 38),
             'bath': ((1.15, 3.85, .6), -18, 48), 'toilet': ((-.6, 2.85, .5), -18, 72), 'kitchen': ((.3, .75, .5), -12, 8), 'balcony': ((-1.6, -3.3, .6), -15, 200)}
    for v in (sys.argv[1].split(',') if len(sys.argv) > 1 else views):
        p, pitch, yaw = views[v]
        C.camera('cam', p, pitch, yaw, 84)
        C.render_png(f'{OUT}/prev_{v}.png', 800, 450, exposure=0.3)
