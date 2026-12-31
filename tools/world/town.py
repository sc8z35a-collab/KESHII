"""The town between the flat and the factory: apartment house, streets, houses, shop, park, factory yard, skyline."""
from kit import *
from detail import *
from own import *

G = -3.845                         # street level
F = -0.845                         # floor of the flat
B0, B1, S0, S1 = -4.88, 18.40, -3.08, 6.48     # the apartment house
HALL = dict(x0=-104.0, x1=-76.0, y0=31.0, y1=51.0, z=G + 0.15, h=5.6, gate=(-92.2, -88.2, 3.2), door=(-86.7, -85.75, 2.1), dock=(38.0, 42.0, 0.95, 3.6))
rnd = random.Random(20)
_kbox = box


def box(n, size, loc, m, bevel=0, rot=(0, 0, 0), **k):
    return _kbox(n, size, loc, m, bevel, 1, rot, **k)


class At:
    """A local frame: u to the right, v away, w up."""
    def __init__(s, x, y, z=G, yaw=0.0):
        s.o, s.yaw = Vector((x, y, z)), yaw
        a = math.radians(yaw)
        s.c, s.s = math.cos(a), math.sin(a)

    def p(s, u, v, w=0.0):
        return (s.o.x + u * s.c - v * s.s, s.o.y + u * s.s + v * s.c, s.o.z + w)

    def box(s, n, size, at, m, bevel=0.0, rot=(0, 0, 0), **k):
        return _kbox(n, size, s.p(*at), m, bevel, 1, (rot[0], rot[1], rot[2] + s.yaw), **k)

    def quad(s, n, sx, sy, at, m, rot=(90, 0, 0), **k):
        return quad(n, sx, sy, s.p(*at), m, (rot[0], rot[1], rot[2] + s.yaw), **k)

    def cyl(s, n, r, h, at, m, rot=(0, 0, 0), seg=14, **k):
        return cyl(n, r, h, s.p(*at), m, (rot[0], rot[1], rot[2] + s.yaw), seg, k.pop('bevel', 0), **k)

    def tube(s, n, pts, r, m, seg=6, **k):
        return tube(n, [s.p(*q) for q in pts], r, m, seg, **k)

    def mesh(s, n, V, F_, m, U=None, smooth=None, **k):
        return mesh(n, [s.p(*v) for v in V], F_, m, U, smooth, **k)

    def block(s, at, size, kind='wall', name='block'):
        block(s.p(*at), size, kind, s.yaw, name)


# ------------------------------------------------------------------------------------------------ pictures
def _noise(w, h, cell, seed):
    r = np.random.default_rng(seed)
    a = r.random((h // cell + 2, w // cell + 2))
    from PIL import Image
    return np.asarray(Image.fromarray((a * 255).astype('uint8')).resize((w, h), 3)) / 255.0


def windows_picture():
    """Sixteen real windows (windows.py), by day and lit."""
    c, e = OUT + '/windows.png', OUT + '/windows_e.png'
    if not os.path.exists(c):
        raise SystemExit('run windows.py first')
    return c, e


HOMES, FROSTED, OFFICES = (0, 1, 1, 2, 3, 4, 5, 6, 6, 7, 12, 13, 14, 1), (10, 11), (3, 8, 9, 15, 8, 9)


def sign_pictures():
    """One sheet with pictograms: crossing, stop, no parking, car park, speed 30, eraser, children, arrow."""
    def f(d, im):
        def cell(i):
            return (i % 4) * 256, (i // 4) * 256
        blue, red, white = (20, 72, 160), (196, 24, 28), (244, 244, 240)
        x, y = cell(0)
        d.polygon([(x + 128, y + 8), (x + 248, y + 108), (x + 214, y + 248), (x + 42, y + 248), (x + 8, y + 108)], blue)
        d.polygon([(x + 128, y + 44), (x + 212, y + 196), (x + 44, y + 196)], white)
        d.ellipse((x + 118, y + 74, x + 140, y + 96), (20, 20, 24))
        d.line((x + 128, y + 96, x + 124, y + 140, x + 100, y + 184), (20, 20, 24), 12)
        d.line((x + 124, y + 140, x + 152, y + 182), (20, 20, 24), 12)
        d.line((x + 100, y + 122, x + 128, y + 106, x + 156, y + 124), (20, 20, 24), 9)
        for k in range(4):
            d.rectangle((x + 62 + k * 36, y + 200, x + 82 + k * 36, y + 214), white)
        x, y = cell(1)
        d.polygon([(x + 8, y + 24), (x + 248, y + 24), (x + 128, y + 236)], white)
        d.polygon([(x + 24, y + 33), (x + 232, y + 33), (x + 128, y + 218)], red)
        d.rectangle((x + 66, y + 74, x + 190, y + 94), white)
        x, y = cell(2)
        d.ellipse((x + 8, y + 8, x + 248, y + 248), red)
        d.ellipse((x + 34, y + 34, x + 222, y + 222), blue)
        d.line((x + 58, y + 58, x + 198, y + 198), red, 26)
        x, y = cell(3)
        d.rounded_rectangle((x + 8, y + 8, x + 248, y + 248), 22, blue)
        d.rounded_rectangle((x + 44, y + 112, x + 212, y + 172), 16, white)
        d.polygon([(x + 74, y + 112), (x + 96, y + 70), (x + 162, y + 70), (x + 186, y + 112)], white)
        for q in (84, 172):
            d.ellipse((x + q - 22, y + 150, x + q + 22, y + 194), white)
            d.ellipse((x + q - 11, y + 161, x + q + 11, y + 183), blue)
        x, y = cell(4)
        d.ellipse((x + 8, y + 8, x + 248, y + 248), red)
        d.ellipse((x + 38, y + 38, x + 218, y + 218), white)
        d.line([(x + 78, y + 84), (x + 118, y + 84), (x + 98, y + 120), (x + 118, y + 146), (x + 98, y + 174), (x + 76, y + 170)], blue, 15, 'curve')
        d.ellipse((x + 132, y + 80, x + 184, y + 176), outline=blue, width=15)
        x, y = cell(5)      # the sign of the works: an eraser in its sleeve
        d.rounded_rectangle((x + 4, y + 4, x + 252, y + 252), 18, (232, 236, 236))
        d.rounded_rectangle((x + 26, y + 90, x + 230, y + 172), 20, (250, 250, 248))
        d.rectangle((x + 86, y + 88, x + 214, y + 174), (28, 88, 168))
        d.rectangle((x + 86, y + 112, x + 214, y + 124), white)
        d.rectangle((x + 86, y + 138, x + 214, y + 150), (30, 34, 40))
        d.line((x + 26, y + 198, x + 150, y + 198), (120, 120, 124), 8)
        x, y = cell(6)
        d.polygon([(x + 128, y + 6), (x + 250, y + 128), (x + 128, y + 250), (x + 6, y + 128)], (240, 190, 20))
        for q, s in ((92, 1.0), (158, .82)):
            d.ellipse((x + q - 14, y + 66, x + q + 14, y + 94), (20, 20, 24))
            d.line((x + q, y + 94, x + q, y + 142), (20, 20, 24), 16)
            d.line((x + q, y + 142, x + q - 20, y + 184), (20, 20, 24), 12)
            d.line((x + q, y + 142, x + q + 22, y + 182), (20, 20, 24), 12)
            d.line((x + q - 26, y + 122, x + q, y + 104, x + q + 26, y + 118), (20, 20, 24), 10)
        x, y = cell(7)
        for k in range(8):
            d.polygon([(x + k * 64 - 64, y + 256), (x + k * 64, y), (x + k * 64 + 32, y), (x + k * 64 - 32, y + 256)], (240, 190, 20) if k % 2 else (24, 24, 26))
    return picture(OUT + '/signs.png', 1024, 512, f)


def foliage_pictures():
    """Twigs with leaves and tufts of grass, cut out."""
    c, a = OUT + '/twigs.png', OUT + '/twigs_a.png'
    if not os.path.exists(c):
        from PIL import Image, ImageEnhance, ImageDraw
        L = Image.open(acg('Leaf001', 'Color')).convert('RGB')
        O = Image.open(acg('Leaf001', 'Opacity')).convert('L')
        w, h = L.size
        one = [L.crop((0, 0, w // 2, h)), L.crop((w // 2, 0, w, h))]
        al = [O.crop((0, 0, w // 2, h)), O.crop((w // 2, 0, w, h))]
        r = random.Random(3)
        C_, A_ = Image.new('RGB', (1024, 1024), (58, 84, 30)), Image.new('L', (1024, 1024), 0)
        for t in range(4):
            tc, ta = Image.new('RGB', (512, 512), (58, 84, 30)), Image.new('L', (512, 512), 0)
            d, da = ImageDraw.Draw(tc), ImageDraw.Draw(ta)
            stems = [((256, 508), (250 + r.randint(-60, 60), 60))] + [((254, 380 - 70 * k), (256 + (-1) ** k * r.randint(130, 200), 250 - 60 * k)) for k in range(4)]
            for p, q in stems:
                d.line((p, q), (70, 54, 36), 7)
                da.line((p, q), 255, 7)
                for k in range(9):
                    f = 0.18 + 0.82 * k / 8
                    x, y = p[0] + (q[0] - p[0]) * f, p[1] + (q[1] - p[1]) * f
                    i = r.randint(0, 1)
                    s = r.uniform(0.62, 1.05) * 84
                    g = r.uniform(0.62, 1.12)
                    im = ImageEnhance.Brightness(one[i].resize((int(s), int(s * 1.9)))).enhance(g)
                    m = al[i].resize((int(s), int(s * 1.9)))
                    an = r.uniform(-75, 75) + (0 if k == 8 else (-1) ** k * 38) - math.degrees(math.atan2(q[0] - p[0], p[1] - q[1]))
                    im, m = im.rotate(an, expand=True, fillcolor=(58, 84, 30)), m.rotate(an, expand=True)
                    tc.paste(im, (int(x - im.width / 2), int(y - im.height / 2)), m)
                    ta.paste(255, (int(x - im.width / 2), int(y - im.height / 2)), m)
            C_.paste(tc, ((t % 2) * 512, (t // 2) * 512))
            A_.paste(ta, ((t % 2) * 512, (t // 2) * 512))
        C_.save(c)
        A_.save(a)
        G_, H_ = Image.new('RGB', (512, 256), (70, 92, 36)), Image.new('L', (512, 256), 0)
        d, da = ImageDraw.Draw(G_), ImageDraw.Draw(H_)
        for i in range(210):
            x = r.uniform(0, 512)
            h_ = r.uniform(70, 245)
            b = r.uniform(-60, 60)
            col = (int(r.uniform(58, 120)), int(r.uniform(92, 140)), int(r.uniform(28, 54)))
            pts = [(x + b * t * t, 256 - h_ * t) for t in np.linspace(0, 1, 9)]
            for k in range(8):
                wd = max(1, int(6 * (1 - k / 8)))
                d.line((pts[k], pts[k + 1]), col, wd)
                da.line((pts[k], pts[k + 1]), 255, wd)
        G_.save(OUT + '/blades.png')
        H_.save(OUT + '/blades_a.png')
    return c, a


def card_mat(name, col, alpha, tint=(1, 1, 1)):
    m = mat(name, img=col, tint=tint, ra=0.55, cut=True, two=True, lit=False, res=1024)
    if REG[name]['opa'] is None:
        REG[name]['opa'] = alpha
        nt = m.node_tree
        im = nt.nodes.new('ShaderNodeTexImage')
        im.image = bpy.data.images.load(alpha, check_existing=True)
        im.image.colorspace_settings.name = 'Non-Color'
        uv = nt.nodes.new('ShaderNodeUVMap')
        nt.links.new(uv.outputs[0], im.inputs[0])
        for n in nt.nodes:
            if n.type == 'BSDF_PRINCIPLED':
                nt.links.new(im.outputs[0], n.inputs['Alpha'])
    return m


def mats():
    M = {}
    M['asph'] = mat('tn_asphalt', 'Road012A', scale=.22, tint=(1.35, 1.35, 1.38), nstr=1.0)
    M['asph2'] = mat('tn_asphalt2', 'Road013B', scale=.14, tint=(1.5, 1.5, 1.52), nstr=1.0)
    M['walk'] = mat('tn_walk', 'square_concrete_pavers', 'ph', .55, (.92, .95, 1.0), 1.25, sat=.35)
    M['paint'] = mat('tn_paint', 'Concrete034', scale=.8, tint=(1.9, 1.9, 1.86), ra=.05, nstr=.6)
    M['paint_y'] = mat('tn_paint_y', 'Concrete034', scale=.8, tint=(2.0, 1.25, .18), ra=.05, nstr=.6)
    M['tact'] = mat('tn_tactile', 'TactilePaving003', scale=.62, tint=(.95, .85, .6))
    M['conc'] = mat('tn_conc', 'concrete_wall_008', 'ph', .4, (.95, .96, 1.0), 1.0, sat=.5)
    M['conc2'] = mat('tn_conc2', 'Concrete034', scale=.45, tint=(.88, .87, .84))
    M['block'] = mat('tn_block', 'concrete_tile_facade', 'ph', .55, (2.4, 2.3, 2.15), 1.4, sat=.4, nstr=1.0)
    M['gravel'] = mat('tn_gravel', 'gravel_floor_02', 'ph', .5)
    M['dirt'] = mat('tn_dirt', 'park_dirt', 'ph', .35, (1.0, .98, .95), 1.1, sat=.8)
    M['lawn'] = mat('tn_lawn', 'Grass001', scale=.45, tint=(1.15, 1.10, .95))
    M['far'] = own('leafwall', tag='_far', size=14, tint=(.6, .62, .5), res=512)
    M['clad'] = mat('tn_clad', 'exterior_wall_cladding_03', 'ph', .45, (1.0, .99, .97), 1.05)
    M['cladw'] = mat('tn_cladw', 'PaintedPlaster017', scale=.4, tint=(1.05, 1.03, .98))
    M['tile'] = mat('tn_tile', 'rectangular_facade_tiles_02', 'ph', .7, (1.0, 1.0, 1.0), 1.0)
    M['tileg'] = mat('tn_tileg', 'rectangular_facade_tiles', 'ph', .8, (1.0, .98, .95), 1.1)
    M['cream'] = mat('tn_cream', 'PaintedPlaster017', scale=.4, tint=(1.05, .92, .70))
    M['sage'] = mat('tn_sage', 'PaintedPlaster017', scale=.4, tint=(.62, .72, .66))
    M['grey'] = mat('tn_grey', 'exterior_wall_cladding_03', 'ph', .45, (.42, .45, .50), 1.0)
    M['brick'] = mat('tn_brick', 'red_brick_03', 'ph', .6, (.9, .82, .78), 1.0)
    M['roofd'] = mat('tn_roof_d', 'grey_roof_tiles_02', 'ph', .55, (.42, .44, .50), 1.0)
    M['roofb'] = mat('tn_roof_b', 'roof_slates_02', 'ph', .5, (.62, .50, .42), .9)
    M['roofr'] = mat('tn_roof_r', 'clay_roof_tiles_02', 'ph', .55, (.80, .62, .55), .9, sat=.7)
    M['flat'] = mat('tn_flat', 'bitumen', 'ph', .3)
    M['alu'] = plain('tn_alu', (.42, .41, .39), .38, .9)
    M['galv'] = mat('tn_galv', 'Metal032', scale=1.2, tint=(.72, .74, .76), metal=.9, ra=.12, nstr=.4)
    M['white'] = plain('tn_white', (.78, .78, .76), .35)
    M['dark'] = plain('tn_dark', (.035, .035, .038), .5)
    M['black'] = plain('tn_black', (.012, .012, .013), .35)
    M['tyre'] = mat('tn_tyre', 'Rubber004', scale=3, tint=(.6, .6, .6), metal=0.0)
    M['wood'] = mat('tn_wood', 'Wood026', scale=.8)
    M['plank'] = mat('tn_plank', 'Planks021', scale=.7, tint=(1.0, .95, .88))
    M['bark'] = mat('tn_bark', 'WoodChips001', scale=1.2, tint=(.55, .48, .42), nstr=1.5)
    M['corr'] = mat('tn_corr', 'corrugated_iron_03', 'ph', .4, (1.0, 1.05, 1.08), 1.15)
    M['corrg'] = mat('tn_corrg', 'factory_wall', 'ph', .38, (.72, .86, .80), .95, sat=.75)
    M['corrr'] = mat('tn_corrr', 'worn_corrugated_iron', 'ph', .4, (.95, .92, .90))
    M['boxp'] = mat('tn_boxp', 'box_profile_metal_sheet', 'ph', .35, (.30, .46, .62), 1.3, sat=.25)
    M['glassd'] = plain('tn_glassd', (.018, .022, .026), .05)
    M['glass'] = pane('tn_glass', (.90, .95, .94))
    c, e = windows_picture()
    M['win'] = mat('tn_win', img=c, ra=.07, res=1024, es=1.6, group='key')
    REG['tn_win']['emap'] = e
    REG['tn_win']['emit'] = [1, 1, 1]
    M['signs'] = mat('tn_signs', img=sign_pictures(), ra=.35, res=1024)
    c, a = foliage_pictures()
    M['leaf'] = card_mat('tn_leaf', c, a, (1.0, 1.0, .9))
    M['leafy'] = card_mat('tn_leafy', c, a, (1.75, 1.25, .45))
    M['leafd'] = card_mat('tn_leafd', c, a, (.62, .78, .62))
    M['grass'] = card_mat('tn_grass', OUT + '/blades.png', OUT + '/blades_a.png')
    M['mesh'] = mat('tn_mesh', 'Fence007A', scale=1.6, tint=(.8, .82, .84), cut=True, two=True, lit=False, metal=.8)
    M['led'] = glow('tn_led', (.92, .96, 1.0), 14.0, 'key')
    M['warm'] = glow('tn_warm', (1.0, .72, .40), 6.0, 'key')
    M['shopl'] = glow('tn_shopl', (1.0, .98, .94), 6.0, 'key')
    for i, c in enumerate(((.05, 1.0, .55), (1.0, .55, .05), (1.0, .06, .04))):
        M['sig%d' % i] = glow('tn_sig%d' % i, c, 7.0, 'prac')
        M['sgx%d' % i] = glow('tn_sgx%d' % i, c, 7.0, 'prac')
    # the traffic light: 50 s round; the crossing street has the other half (native/src/game/road.h: the cars and people go by the same numbers)
    for i, (s, l) in enumerate(((0, 22), (22, 3), (25, 25))):
        REG['tn_sig%d' % i]['blink'] = [50, (50 - s) % 50, l]             # round, how long before the round begins it lights up, for how long
        REG['tn_sgx%d' % i]['blink'] = [50, (75 - s) % 50, l]
    M['beacon'] = glow('tn_beacon', (1.0, .45, .05), 8.0, 'prac')
    REG['tn_beacon']['blink'] = [1.2, 0, .55]
    return M


# ------------------------------------------------------------------------------------------------ parts
def win(A, M, u, v, w, sx, sz, rot=0, cell=None, frame_=True, shutter=False, kind='home', dirt=True):
    """A window on a wall, looking to -v (turned by rot). (u, v, w) is its middle."""
    a = math.radians(rot)
    P = lambda x, y, z: (u + x * math.cos(a) - y * math.sin(a), v + x * math.sin(a) + y * math.cos(a), w + z)
    c = rnd.choice(FROSTED if sz < .7 and kind == 'home' else HOMES if kind == 'home' else OFFICES) if cell is None else cell
    A.quad('pane', sx, sz, P(0, -.012, 0), M['win'], (90, 0, rot), uv=cell_uv(c))
    if not frame_:
        return
    t, R = .035, (0, 0, rot)
    B = lambda s, l, m=M['alu']: A.box('wf', s, P(*l), m, rot=R, solid=False)
    for q in (-1, 1):
        B((t, .09, sz + .04), (q * sx / 2, -.03, 0))
        B((sx + .06, .09, t), (0, -.03, q * sz / 2))
    if sx > .7:                                  # two sashes, one behind the other
        for q, y in ((-1, -.022), (1, -.042)):
            B((.030, .018, sz), (q * .012, y, 0))
            B((.026, .018, sz), (q * (sx / 2 - .030), y, 0))
            for h in (-1, 1):
                B((sx / 2, .018, .028), (q * sx / 4, y, h * (sz / 2 - .030)))
        B((.022, .012, .05), (.0, -.056, 0), M['galv'])
        if kind == 'home' and rnd.random() < .55:
            q = rnd.choice((-1, 1))
            A.quad('screen', sx / 2, sz, P(q * sx / 4, -.066, 0), mat('wd_screen', None, tint=(.56, .57, .58), mul=True, lit=False), (90, 0, rot))
    B((sx + .12, .14, .03), (0, -.06, -sz / 2 - .035), M['white'])
    if dirt:
        for q in (-1, 1):
            if rnd.random() < .75:
                leak(rnd.uniform(.10, .24), rnd.uniform(.5, 1.3), A.p(*P(q * sx * rnd.uniform(.38, .5), -.002, -sz / 2 - .05)), A.yaw + rot, False, rnd.randrange(8))
    if shutter:
        A.box('shutter', (sx + .14, .20, .22), P(0, -.09, sz / 2 + .12), M['white'], rot=R, solid=False)


def gable(A, name, w, d, z, rise, over, m, wallm, axis='u', th=.12):
    """Gable roof over a w x d body; ridge along u or v."""
    if axis == 'v':
        w, d = d, w
    W, D = w / 2 + over * .6, d / 2 + over
    k = rise / (d / 2)
    e = z - over * k
    r = z + rise
    q = (lambda a, b, c: (a, b, c)) if axis == 'u' else (lambda a, b, c: (-b, a, c))
    s = math.hypot(D, r - e)
    V, Fa, U = [], [], []

    def f(p, uv):
        i = len(V)
        V.extend(q(*x) for x in p)
        Fa.append(tuple(range(i, i + len(p))))
        U.extend(uv)
    for g in (-1, 1):
        a = [(-W * g * -1, g * D, e), (W * g * -1, g * D, e), (W * g * -1, 0, r), (-W * g * -1, 0, r)]
        f([(x, y, zz + th) for x, y, zz in a], [(0, 0), (2 * W, 0), (2 * W, s), (0, s)])
        f([(x, y, zz) for x, y, zz in reversed(a)], [(0, s), (2 * W, s), (2 * W, 0), (0, 0)])
        f([(-W * g * -1, g * D, e), (W * g * -1, g * D, e)][::-1] and [(W * g * -1, g * D, e), (-W * g * -1, g * D, e), (-W * g * -1, g * D, e + th), (W * g * -1, g * D, e + th)][::-1], [(0, 0), (2 * W, 0), (2 * W, th), (0, th)])
        for h in (-1, 1):
            p = [(h * W, g * D, e), (h * W, 0, r), (h * W, 0, r + th), (h * W, g * D, e + th)]
            f(p if h * g < 0 else p[::-1], [(0, 0), (s, 0), (s, th), (0, th)])
    A.mesh(name, V, Fa, m, U)
    V, Fa, U = [], [], []
    for h in (-1, 1):
        p = [(h * w / 2, -d / 2, z), (h * w / 2, d / 2, z), (h * w / 2, 0, r)]
        i = len(V)
        p = p if h > 0 else [p[1], p[0], p[2]]
        V += [q(*x) for x in p]
        Fa.append((i, i + 1, i + 2))
        U += [(0, z), (d, z), (d / 2, r)]
    A.mesh(name + '_g', V, Fa, wallm, U)
    A.box('ridge', (2 * W, .22, .12) if axis == 'u' else (.22, 2 * W, .12), (0, 0, r + th), m, solid=False)
    for g in (-1, 1):
        A.box('gutter', (2 * W, .10, .09) if axis == 'u' else (.10, 2 * W, .09), q(0, g * (D + .05), e + .02), M_['white'], solid=False)


M_ = {}
SKY = []                           # where blocks of flats stand


def aircon_out(A, M, u, v, w=0.08, rot=0):
    a = math.radians(rot)
    P = lambda x, y, z: (u + x * math.cos(a) - y * math.sin(a), v + x * math.sin(a) + y * math.cos(a), w + z)
    A.box('ac_o', (.80, .30, .62), P(0, 0, .33), M['white'], .01, rot=(0, 0, rot))
    A.cyl('ac_g', .23, .01, P(-.12, -.155, .33), M['dark'], (90, 0, rot), 20)
    for i in range(5):
        A.box('ac_s', (.46, .012, .010), P(-.12, -.163, .15 + .09 * i), M['white'], rot=(0, 0, rot), solid=False)
    for q in (-.3, .3):
        A.box('ac_ft', (.08, .34, .05), P(q, 0, -.005), M['dark'], rot=(0, 0, rot), solid=False)


FENCES = ('blockwall', 'mossblock', 'blockwall', 'bamboo', 'ishigaki', 'brickpink', 'blockwall', 'concpanel', 'stonegrey', 'mossplaster', 'koshi', 'limebrick', 'blockwall', 'brickmaroon', 'stonewhite', 'yakisugi')
LOTS = ('gravgrey', 'weeddirt', 'gravsoil', 'gravcoarse', 'clover', 'darkgravel', 'pebblesand', 'drygrass', 'mosssoil2', 'gravdirt')
PATHS = ('flagstones', 'cobbles2', 'setts', 'herring_brick', 'flagbeige', 'terra2', 'stoneslab', 'hexterra', 'slate4', 'setts2')


def fence_mat(seed):
    n = FENCES[seed % len(FENCES)]
    return own(n, tag='_f', tint=(1.12, 1.12, 1.12) if n == 'blockwall' else (1, 1, 1))


def boiler(A, M, u, v, rot):
    """The gas water heater on an outer wall with its pipes."""
    a = math.radians(rot)
    P = lambda x, y, z: (u + x * math.cos(a) - y * math.sin(a), v + x * math.sin(a) + y * math.cos(a), z)
    A.box('bo', (.47, .24, .60), P(0, -.13, 1.25), plain('tn_boiler', (.62, .61, .57), .4), .012, rot=(0, 0, rot), solid=False)
    A.box('bo_v', (.20, .02, .09), P(0, -.255, 1.42), M['dark'], .004, rot=(0, 0, rot), solid=False)
    for i, (x, m) in enumerate(((-.15, M['white']), (-.05, M['galv']), (.07, M['white']), (.16, M_['pipey']))):
        A.tube('bo_p', [P(x, -.13, .95), P(x, -.13, .55 - .05 * i), P(x, -.03, .40 - .05 * i), P(x, -.03, .02)], .013 + .004 * (i % 2), m, 5, bez=False)


def house_life(A, M, w, d, h, f, du, s, ww, seed, lot):
    """Everything that gathers on a house in twenty years."""
    r = random.Random(seed * 3 + 1)
    for q in (-1, 1):
        S = At(*A.p(q * w / 2, 0, 0), A.yaw + q * 90)
        grimy(S, -d / 2 + .15, d / 2 - .15, -.004, h - .32, .28, seed * 4 + q, n=6)
        for i in range(2):                       # vents and hoods
            v = r.uniform(-d * .4, d * .4)
            z = r.choice((2.35, 4.95, 5.0))
            S.cyl('vt', .085, .05, (v, -.03, z), M['white'], (90, 0, 0), 14, bevel=.012)
            leak(.13, r.uniform(.5, 1.2), S.p(v, -.004, z - .06), S.yaw, False, i)
    grimy(A, -w / 2 + .1, w / 2 - .1, f - (.354 if ww else .004) if not ww else f - .004, h - .32, .28, seed * 4 + 7, n=5)
    grimy(At(*A.p(0, d / 2, 0), A.yaw + 180), -w / 2 + .1, w / 2 - .1, -.004, h - .32, .28, seed * 4 + 9, n=5)
    boiler(A, M, s * w / 2, d * .02, 90 if s > 0 else -90)
    A.cyl('lpg', .18, 1.05, (s * (w / 2 + .28), d * .32 + .42, .55), M['galv'], bevel=.04)
    A.tube('lpg_t', [(s * (w / 2 + .28), d * .32, 1.10), (s * (w / 2 + .12), d * .32 + .2, 1.35), (s * (w / 2 + .28), d * .32 + .42, 1.10)], .008, M['black'], 4)
    A.box('gm', (.20, .16, .26), (-s * (w / 2 + .10), f + 1.4, .55), plain('tn_gasm', (.55, .56, .50), .45), .012, solid=False)
    A.tube('gm_p', [(-s * (w / 2 + .10), f + 1.34, .68), (-s * (w / 2 + .10), f + 1.34, 1.0), (-s * (w / 2 + .03), f + 1.34, 1.05)], .012, M['cream'], 5, bez=False)
    A.box('dmat', (.72, .46, .016), (du, f - .42, .188), mat('tn_mat%d' % (seed % 2), 'terry_cloth', 'ph', 3, ((.12, .13, .15), (.32, .20, .10))[seed % 2]), .004, solid=False)
    A.box('hd_p', (.09, .014, .17), (du - .70, f - .012, 1.42), M['white'], .003, solid=False)       # bell
    for i in range(r.randrange(2, 6)):           # pots by the door
        q = A.p(du + s * (.95 + i * .30), f - (.42 if not ww else .52) - .10 * (i % 2), -.02)
        k = r.uniform(.45, .8)
        A.cyl('pot', .13 * k + .02, .22 * k + .04, (du + s * (.95 + i * .30), f - (.42 if not ww else .52) - .10 * (i % 2), .08), (own('terra2', tag='_p'), M['white'], M['dark'])[i % 3], seg=14, r2=.17 * k + .02)
        bush((q[0], q[1], q[2] + .22), .34 * k + .12, (M['leaf'], M['leafy'], M['leafd'])[(i + seed) % 3], seed * 50 + i, 26)
    if seed % 3 == 1:
        bike(At(*A.p(du + s * 1.5, f - 1.35, -.10), A.yaw + 12), M, ((.05, .10, .30), (.45, .04, .04), (.55, .55, .56))[seed % 3 - 1])
    if seed % 4 == 1:
        model('garden_hose_wall_mounted_01', A.p(-s * w * .36, f - .02, .55), (0, 0, A.yaw + 180), 1.0, 1500, solid=False)
    if seed % 5 == 2:                            # solar water heater, else an aerial
        for i in (-1, 1):
            A.box('sol', (.95, 1.9, .07), (i * .5, f * .42, h + 1.02), M['glassd'], .01, (math.degrees(math.atan2(1.35, d / 2)), 0, 0), solid=False)
    elif seed % 5 != 4:
        A.tube('ant', [(w * .2, 0, h + 1.1), (w * .2, 0, h + 3.0)], .016, M['galv'], 5, bez=False)
        A.tube('ant', [(w * .2 - .55, 0, h + 2.85), (w * .2 + .45, 0, h + 2.85)], .008, M['galv'], 4, bez=False)
        place(pile('ant_e', [((.012, .46 - .04 * i, .008), (w * .2 - .5 + i * .13, 0, h + 2.86)) for i in range(8)], M['galv']), A)
    if seed % 2:                                 # a storage locker, a pail, a broom
        A.box('lock', (1.2, .55, 1.55), (-s * w * .12, d / 2 + .42, .70), M['cream'], .01)
        A.box('lock_d', (.57, .02, 1.40), (-s * w * .12 - .29, d / 2 + .705, .70), M['white'], .006, solid=False)
    leak(1.2, 1.0, A.p(du, f - .008, 2.55), A.yaw, False, seed)


def house(M, x, y, yaw, w, d, wallm, wall2, roof, seed, axis='u', lot=(1.2, 3.4, 1.4, 1.4), car=None, front=None):
    """A two-storey house on its lot; the street is on its -v side. lot: margins left, front, right, back."""
    global rnd
    keep, rnd = rnd, random.Random(seed)
    A = At(x, y, G + .12, yaw)
    h = 5.55
    A.box('plinth', (w + .04, d + .04, .45), (0, 0, .10), M['conc2'], solid=False)
    A.box('body', (w, d, h - .3), (0, 0, .3 + (h - .3) / 2), wallm)
    f = -d / 2
    if wall2:
        ww = w * .38
        s = -1 if seed % 2 else 1
        A.box('bay', (ww, .35, h - .3), (s * (w - ww) / 2, f - .17, .3 + (h - .3) / 2), wall2)
    else:
        ww, s = 0, 1
    gable(A, 'roof', w, d, h, 1.35 if axis == 'u' else 1.55, .45, roof, wallm, axis)
    # porch and door
    du = -s * (w * .22)
    A.box('step', (1.5, 1.0, .18), (du, f - .5, .09), M['conc2'], kind='floor', solid=True)
    A.box('hdoor', (.92, .07, 2.15), (du, f - .02, .18 + 1.08), M['wood'] if seed % 3 else M['dark'], solid=False)
    for q in (-.52, .52):
        A.box('hd_f', (.06, .10, 2.25), (du + q, f - .03, .18 + 1.12), M['alu'], solid=False)
    A.box('hd_h', (.03, .05, .45), (du + .34, f - .08, 1.22), M['galv'], solid=False)
    A.box('canopy', (1.7, 1.05, .10), (du, f - .50, 2.62), M['white'], solid=False)
    A.box('hlamp', (.10, .10, .20), (du + .72, f - .06, 1.95), M['warm'], solid=False)
    # windows
    win(A, M, s * (w - ww) / 2 if ww else w * .25, f - (.35 if ww else 0), 1.45, 1.7, 1.75 if not ww else 1.1, shutter=True)
    win(A, M, s * (w - ww) / 2 if ww else w * .25, f - (.35 if ww else 0), 4.2, 1.6, 1.15)
    if ww:
        win(A, M, du, f, 4.2, 1.5, 1.15)
    for q, r in ((1, 90), (-1, -90)):
        for v in (-d * .22, d * .20):
            win(A, M, q * w / 2, v, 1.55 if v < 0 else 1.75, 1.2, 1.0 if v < 0 else .55, r)
            if rnd.random() < .8:
                win(A, M, q * w / 2, v, 4.25, 1.1, 1.0, r)
    # balcony on the free part of the front
    if ww and seed % 3 != 1:
        bu = -s * ww / 2
        bw = w - ww - .1
        A.box('balc', (bw, .95, .14), (bu, f - .48, 2.86), wallm, solid=False)
        A.box('balc_w', (bw, .08, 1.0), (bu, f - .93, 3.40), wall2 or wallm, solid=False)
        for q in (-1, 1):
            A.box('balc_w', (.08, .9, 1.0), (bu + q * bw / 2, f - .48, 3.40), wall2 or wallm, solid=False)
        A.box('balc_r', (bw + .1, .10, .05), (bu, f - .93, 3.92), M['alu'], solid=False)
        if seed % 2:
            for i in range(3):
                c = rnd.choice((M['white'], M_['cloth1'], M_['cloth2']))
                A.quad('wash', .55, .75, (bu - bw * .3 + i * .65, f - .70, 4.05), c, (90, 0, 0))
    for q in (-1, 1):
        A.tube('down', [(q * (w / 2 + .05), f - .06, h - .3), (q * (w / 2 + .05), f - .06, .1)], .035, M['white'], 6, bez=False)
    aircon_out(A, M, s * (w / 2 - .7) if not ww else -s * (w / 2 - .5), d / 2 + .25, .05, 180)
    A.box('meter', (.22, .12, .34), (-s * (w / 2 + .07), f + .8, 1.5), M['white'], solid=False)
    A.cyl('lpg', .18, 1.05, (s * (w / 2 + .28), d * .32, .55), M['galv'], bevel=.04)
    # lot: block wall, gate, garden
    l, fr, r, b = lot
    x0, x1, y0, y1 = -w / 2 - l, w / 2 + r, f - fr, d / 2 + b
    z = -.12
    A.box('lot', (x1 - x0, y1 - y0, .10), ((x0 + x1) / 2, (y0 + y1) / 2, z + .02), own(LOTS[seed % len(LOTS)]), solid=True, kind='floor')
    hh = (1.25, 1.45, 1.1)[seed % 3]
    fm = fence_mat(seed)
    A.box('fence', (.12, y1 - y0, hh), (x0, (y0 + y1) / 2, z + hh / 2), fm)
    A.box('fence', (x1 - x0, .12, hh), ((x0 + x1) / 2, y1, z + hh / 2), fm)
    g0, g1 = du - .75, du + .75
    cu = None
    if car:
        cu = s * (w / 2 - 1.25) if ww else w * .28
        c0, c1 = cu - 1.35, cu + 1.35
        gaps = sorted(((g0, g1), (c0, c1)))
        A.box('drive', (2.7, fr - .05, .03), (cu, f - fr / 2, z + .075), M['conc2'], solid=False)
        if car == 'cover':
            model('covered_car', A.p(cu, f - fr / 2 + .15 - (.35 if ww else 0), z + .09), (0, 0, yaw + 180), 1.0 if fr > 4.4 else .84, 2600, res=512)
        else:
            van(At(*A.p(cu, f - fr / 2 - .1, z + .09), yaw + 90), M, car)
    else:
        gaps = [(g0, g1)]
    u = x0
    for a, c in gaps + [(x1, x1)]:
        if a - u > .1:
            A.box('fence', (a - u, .12, hh), ((u + a) / 2, y0, z + hh / 2), fm)
            A.box('fcap', (a - u, .16, .05), ((u + a) / 2, y0, z + hh + .02), M['conc2'], solid=False)
        u = c
    A.box('path', (1.0, fr - .9, .05), (du, y0 + (fr - .9) / 2, z + .085), own(PATHS[seed % len(PATHS)]), solid=False)
    A.box('post', (.27, .15, .32), (g1 + .30, y0 - .10, z + hh - .20), (M['galv'], M['dark'], M['white'], own('brass'))[seed % 4], .015, solid=False)
    A.box('post_s', (.21, .012, .022), (g1 + .30, y0 - .178, z + hh - .13), M['black'], solid=False)
    A.box('plate', (.24, .02, .10), (g1 + .30, y0 - .07, z + hh - .46), own('granite'), .003, solid=False)
    for a_, c_ in gaps[:0] + [(x0, g0), (g1, x1)]:
        if c_ - a_ > .6:
            foot(A.p(a_, y0 - .062)[:2], A.p(c_, y0 - .062)[:2], .45, G + .13, seed % 3 == 0, .003, seed)
            for i in range(int((c_ - a_) * 1.2)):
                leak(rnd.uniform(.08, .35), rnd.uniform(.25, .8), A.p(rnd.uniform(a_ + .1, c_ - .1), y0 - .0635, z + hh - .01), A.yaw, False, i)
    if seed % 3 == 0:                            # a tiled cap on the wall
        A.box('fcap2', (x1 - g1, .26, .07), ((x1 + g1) / 2, y0, z + hh + .06), own('kawara', tag='_c', size=.8), .02, solid=False)
    # planting
    for i in range(3 + seed % 3):
        px = rnd.uniform(x0 + .5, x1 - .5)
        if abs(px - du) < 1.1 or (cu is not None and abs(px - cu) < 1.8):
            continue
        bush(A.p(px, y0 + rnd.uniform(.45, .8), z + .06), rnd.uniform(.5, .95), M['leaf'] if i % 2 else M['leafd'], seed * 10 + i)
    if seed % 3 != 2:
        tree(A.p(x0 + .9 if s > 0 else x1 - .9, y0 + 1.1, z), 3.2 + (seed % 4) * .5, M, seed, M['leafd'] if seed % 2 else M['leaf'], .8)
    house_life(A, M, w, d, h, f, du, s, ww, seed, lot)
    rnd = keep


def limb(V, Fa, U, p, q, r0, r1, seg=6):
    a, b = Vector(p), Vector(q)
    d = (b - a)
    L = d.length
    d.normalize()
    s = d.cross(Vector((0, 0, 1)) if abs(d.z) < .9 else Vector((1, 0, 0))).normalized()
    t = d.cross(s)
    i0 = len(V)
    for c, r in ((a, r0), (b, r1)):
        for k in range(seg):
            g = 2 * math.pi * k / seg
            V.append(c + s * (math.cos(g) * r) + t * (math.sin(g) * r))
    for k in range(seg):
        j = (k + 1) % seg
        Fa.append((i0 + k, i0 + k + seg, i0 + j + seg, i0 + j))
        u0, u1 = k / seg * 6.28 * r0, (k + 1) / seg * 6.28 * r0
        U += [(u0, 0), (u0, L), (u1, L), (u1, 0)]


def leaves(V, Fa, U, at, size, r, up=.5):
    """One twig card, its foot at `at`."""
    d = Vector((r.gauss(0, 1), r.gauss(0, 1), r.gauss(up, .6))).normalized()
    s = d.cross(Vector((r.gauss(0, 1), r.gauss(0, 1), r.gauss(0, 1)))).normalized()
    a = Vector(at)
    i = len(V)
    h = size * .5
    V += [a - s * h, a + s * h, a + s * h + d * size, a - s * h + d * size]
    Fa.append((i, i + 1, i + 2, i + 3))
    c = r.randrange(4)
    x, y = (c % 2) * .5, (c // 2) * .5
    U += [(x + .01, y + .01), (x + .49, y + .01), (x + .49, y + .49), (x + .01, y + .49)]


def tree(at, h, M, seed, leaf=None, spread=1.0, n=1.0, solid=True):
    r = random.Random(seed * 7 + 1)
    V, Fa, U, V2, F2, U2 = [], [], [], [], [], []
    at = Vector(at)
    r0 = .035 + h * .018
    top = at + Vector((r.uniform(-.2, .2), r.uniform(-.2, .2), h * .40))
    mid = at.lerp(top, .5) + Vector((r.uniform(-.06, .06), r.uniform(-.06, .06), 0))
    for g in range(5):                           # the roots spread
        q = g * 1.256 + r.random()
        limb(V, Fa, U, at + Vector((0, 0, .12)), at + Vector((math.cos(q) * r0 * 2.6, math.sin(q) * r0 * 2.6, -.05)), r0 * .62, r0 * .2, 5)
    limb(V, Fa, U, at - Vector((0, 0, .1)), mid, r0 * 1.12, r0 * .92, 9)
    limb(V, Fa, U, mid, top, r0 * .92, r0 * .74, 9)
    tips = []
    for i in range(6):
        g = i * 2.4 + r.uniform(-.4, .4)
        e = top + Vector((math.cos(g) * h * .19 * spread, math.sin(g) * h * .19 * spread, h * r.uniform(.12, .32)))
        k = top.lerp(e, .5) + Vector((r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(0, 1))) * h * .025
        limb(V, Fa, U, top - Vector((0, 0, h * .05 * r.random())), k, r0 * .55, r0 * .42, 6)
        limb(V, Fa, U, k, e, r0 * .42, r0 * .26, 6)
        for _ in range(4):
            q = g + r.uniform(-1.2, 1.2)
            z = e + Vector((math.cos(q) * h * .17 * spread * r.uniform(.5, 1), math.sin(q) * h * .17 * spread * r.uniform(.5, 1), h * r.uniform(.02, .24)))
            limb(V, Fa, U, e.lerp(k, r.random() * .5), z, r0 * .24, r0 * .07, 4)
            tips.append((e, z))
    for e, z in tips:
        for _ in range(int(40 * n)):
            t = r.uniform(.2, 1.15)
            p = e.lerp(z, t) + Vector((r.gauss(0, 1), r.gauss(0, 1), r.gauss(0, .8))) * h * .046
            leaves(V2, F2, U2, p, h * r.uniform(.048, .080), r)
    mesh('trunk', V, Fa, M['bark'], U, 60, dens=.5)
    mesh('leaves', V2, F2, leaf or M['leaf'], U2, nolm=True)
    if solid:
        block((at.x, at.y, at.z + h * .21), (r0 * 2, r0 * 2, h * .42), 'wood', 0, 'tree')


def bush(at, s, m, seed, n=150):
    r = random.Random(seed)
    V, Fa, U = [], [], []
    for _ in range(n):
        g, q = r.uniform(0, 6.28), r.uniform(0, 1) ** .5
        p = (at[0] + math.cos(g) * q * s * .44, at[1] + math.sin(g) * q * s * .44, at[2] + r.uniform(0, .78) * s * (1 - .5 * q * q))
        leaves(V, Fa, U, p, s * r.uniform(.17, .28), r, 1.0)
    mesh('bush', V, Fa, m, U, nolm=True)


def hedge(p, q, h, t, m, seed):
    r = random.Random(seed)
    V, Fa, U = [], [], []
    a, b = Vector((*p, 0)), Vector((*q, 0))
    L = (b - a).length
    n = Vector((-(b - a).y, (b - a).x, 0)).normalized()
    for _ in range(int(L * 150)):
        c = a.lerp(b, r.random()) + n * (r.uniform(-1, 1) * t * .42)
        leaves(V, Fa, U, (c.x, c.y, G + r.uniform(.02, .9) * h), .17, r, .8)
    mesh('hedge', V, Fa, m, U, nolm=True)
    c = (a + b) / 2
    block((c.x, c.y, G + h / 2), (L, t * .7, h), 'soft', math.degrees(math.atan2((b - a).y, (b - a).x)), 'hedge')


def grass(area, n, m, seed, z=G):
    r = random.Random(seed)
    V, Fa, U = [], [], []
    x0, x1, y0, y1 = area
    for _ in range(n):
        x, y, g, s = r.uniform(x0, x1), r.uniform(y0, y1), r.uniform(0, 3.14), r.uniform(.12, .26)
        for k in range(2):
            c, d = math.cos(g + k * 1.57) * s, math.sin(g + k * 1.57) * s
            i = len(V)
            V += [(x - c, y - d, z - .01), (x + c, y + d, z - .01), (x + c, y + d, z + s * .8), (x - c, y - d, z + s * .8)]
            Fa.append((i, i + 1, i + 2, i + 3))
            u = r.choice((0, .5))
            U += [(u, 0), (u + .5, 0), (u + .5, 1), (u, 1)]
    mesh('tufts', V, Fa, m, U, nolm=True)


def van(A, M, col):
    """Parked cars: a small van or a hatchback, by colour."""
    k = int(sum(col) * 1000) + int(abs(A.o.x) * 7)
    car(A, M, col, 'van' if k % 2 else 'hatch', k)


def truck(A, M):
    w = M['white']
    A.box('tr_cab', (1.65, 1.95, 1.75), (-2.35, 0, 1.42), plain('tr_blue', (.06, .16, .34), .25), .08)
    A.box('tr_ws', (.05, 1.75, .72), (-3.18, 0, 1.78), M['glassd'], .01, (0, 7, 0), solid=False)
    for s in (-1, 1):
        A.box('tr_w', (.85, .02, .62), (-2.35, s * .985, 1.80), M['glassd'], .01, solid=False)
        for u in (-2.35, 1.35):
            A.cyl('tyre', .40, .24, (u, s * .82, .40), M['tyre'], (90, 0, 0), 22, bevel=.03)
            A.cyl('hub', .24, .25, (u, s * .825, .40), M['galv'], (90, 0, 0), 14, bevel=.01)
        A.box('tr_l', (.04, .34, .18), (-3.19, s * .72, .85), w, .01, solid=False)
        A.box('tr_f', (4.3, .04, .10), (.62, s * .92, .82), M['dark'], 0, solid=False)
    A.box('tr_ch', (5.6, .85, .20), (-.1, 0, .72), M['dark'], 0, solid=False)
    # open cargo box: floor, roof, sides; the rear faces the dock
    A.box('tr_fl', (4.3, 2.05, .12), (.62, 0, .92), M['plank'], 0, kind='floor')
    A.box('tr_rf', (4.3, 2.05, .06), (.62, 0, 3.05), w, .01)
    A.box('tr_fr', (.06, 2.05, 2.15), (-1.5, 0, 2.0), w, .01)
    for s in (-1, 1):
        A.box('tr_sd', (4.3, .05, 2.15), (.62, s * 1.0, 2.0), w, .01)
        A.box('tr_dr', (.05, 1.0, 2.05), (2.80, s * 1.50, 2.0), w, .01)


def bike(A, M, col):
    b = plain('bike_%02d%02d%02d' % tuple(int(c * 99) for c in col), col, .3)
    for u in (-.52, .52):
        ring = [(u + .32 * math.cos(t), 0, .33 + .32 * math.sin(t)) for t in np.linspace(0, 6.283, 19)[:-1]]
        A.tube('b_tyre', ring, .017, M['tyre'], 6, cyclic=True, bez=False)
        ring = [(u + .295 * math.cos(t), 0, .33 + .295 * math.sin(t)) for t in np.linspace(0, 6.283, 19)[:-1]]
        A.tube('b_rim', ring, .008, M['galv'], 4, cyclic=True, bez=False)
        for t in range(6):
            g = t * math.pi / 6
            A.tube('spoke', [(u + .29 * math.cos(g), 0, .33 + .29 * math.sin(g)), (u - .29 * math.cos(g), 0, .33 - .29 * math.sin(g))], .0022, M['galv'], 4, bez=False)
    for p in ([(-.52, 0, .33), (-.40, 0, .80)], [(-.41, 0, .72), (-.02, 0, .30)], [(-.42, 0, .62), (.14, 0, .62)], [(-.02, 0, .30), (.18, 0, .84)], [(-.02, 0, .30), (.52, 0, .33)], [(.15, 0, .66), (.52, 0, .33)]):
        A.tube('b_fr', p, .015, b, 6, bez=False)
    A.tube('b_bar', [(-.22, -.27, .98), (-.36, -.22, 1.02), (-.40, 0, .98), (-.36, .22, 1.02), (-.22, .27, .98)], .011, M['galv'], 6)
    A.tube('b_st', [(-.40, 0, .80), (-.40, 0, .98)], .013, M['galv'], 6, bez=False)
    A.box('b_sad', (.25, .15, .06), (.20, 0, .87), M['black'], .02, solid=False)
    for w in (.72, .80, .88):
        A.tube('b_bk', [(-.50, -.16, w), (-.78, -.16, w), (-.78, .16, w), (-.50, .16, w)], .004, M['galv'], 4, cyclic=True, bez=False)
    for i in range(7):
        for s in (-1, 1):
            A.tube('b_bk', [(-.50 - i * .046, s * .16, .72), (-.50 - i * .046, s * .16, .90)], .003, M['galv'], 4, bez=False)
    A.quad('b_bf', .28, .32, (-.64, 0, .72), M['galv'], (0, 0, 0))
    A.cyl('b_ped', .045, .03, (-.02, .03, .30), M['black'], (90, 0, 0), 12)
    A.box('b_std', (.02, .28, .02), (.52, 0, .02), M['galv'], 0, solid=False)
    A.block((0, 0, .5), (1.7, .3, 1.0), 'metal', 'bike')


def vending(A, M, col):
    """A drinks machine: three lit shelves of real bottles behind the pane."""
    c = plain('vend_%02d%02d%02d' % tuple(int(k * 99) for k in col), col, .22)
    d = .74
    A.box('vend', (1.04, d - .17, 1.83), (0, .085, .965), c, .012, solid=False)
    for u in (-.485, .485):
        A.box('vend_s', (.07, .17, 1.83), (u, -.285, .965), c, .012, solid=False)
    A.box('vend_s', (.90, .17, .80), (0, -.285, .45), c, .006, solid=False)
    A.box('vend_s', (.90, .17, .10), (0, -.285, 1.83), c, .006, solid=False)
    A.box('vend_i', (.90, .01, .93), (0, -.206, 1.315), glow('vend_l', (.93, .97, 1.0), 1.5), solid=False)
    A.box('vend_t', (.88, .03, .02), (0, -.35, 1.765), M['led'], solid=False)
    a = math.radians(A.yaw)
    for k in range(3):
        z = .90 + k * .305
        A.box('vend_r', (.90, .15, .02), (0, -.28, z - .012), M['white'], solid=False)
        A.quad('vend_tg', .90, .05, (0, -.3565, z - .03), mat('wd_tags', img=tag_picture(), ra=.4, res=512), uv=(0, 0, 1.4, 1))
        for i in range(10):
            A.box('vend_b', (.045, .012, .018), (-.405 + i * .09, -.362, z - .065), glow('vend_bt%d' % (k == 2), (.95, .25, .12) if k == 2 else (.2, .55, 1.0), 1.4), .004, solid=False)
        o = bottle_row(-.43, .43, 0, 0, int(abs(A.o.x) * 10) + k, .215 if k else .20, .031, .088)
        o.location, o.rotation_euler = A.p(0, -.27, z), (0, 0, a)
    A.box('vend_g', (.90, .012, .94), (0, -.366, 1.315), M['glass'], solid=False)
    A.box('vend_o', (.66, .05, .22), (-.06, -.352, .27), M['black'], .01, solid=False)
    A.box('vend_o', (.62, .012, .17), (-.06, -.380, .27), M['glassd'], .004, (-10, 0, 0), solid=False)
    A.box('vend_c', (.17, .02, .34), (.37, -.376, .64), M['galv'], .006, solid=False)
    A.box('vend_c', (.06, .012, .008), (.37, -.390, .76), M['black'], solid=False)
    A.cyl('vend_c', .018, .02, (.37, -.392, .70), M['alu'], (90, 0, 0), 12)
    A.box('vend_c', (.07, .03, .06), (.37, -.388, .55), M['black'], .008, solid=False)
    A.box('vend_f', (.98, .60, .05), (0, .02, .025), M['dark'], solid=False)
    A.block((0, 0, .95), (1.04, d, 1.86), 'metal', 'vending')
    B = At(*A.p(.86, .05, 0), A.yaw)                # the bin beside it
    B.box('vbin', (.42, .42, .84), (0, 0, .44), plain('vbin', (.12, .25, .45), .5), .02)
    for q in (-.09, .09):
        B.cyl('vbin_h', .055, .02, (q, -.212, .68), M['black'], (90, 0, 0), 16)


def sign(A, M, cells, h=2.3, size=.60, post=True):
    """Road signs on a post, looking to -v."""
    if post:
        A.cyl('sign_p', .030, h + .5, (0, .045, (h + .5) / 2), M['galv'], solid=True)
        A.cyl('sign_t', .032, .03, (0, .045, h + .5), M['dark'])
    for i, c in enumerate(cells):
        w = h - i * (size + .05) + .1
        plate(A, M, c, size, 0, 0, w)
        for q in (-.16, .16):
            A.box('sign_c', (.10, .05, .025), (0, .028, w + q * size), M['galv'], 0, solid=False)


def pole(x, y, M, yaw=0, lamp_=True, trafo=False, stay=False):
    A = At(x, y, G, yaw)
    r = random.Random(int(x * 3 + y))
    A.cyl('pole', .17, 10.2, (0, 0, 5.1), M['conc2'], seg=16, r2=.11, solid=True)
    pile('steps', [((.24, .018, .018), A.p(.20 if i % 2 else -.20, 0, 2.2 + i * .45)) for i in range(15)], M['galv']) if abs(yaw) < 1 else [A.box('stepb', (.24, .018, .018), (.20 if i % 2 else -.20, 0, 2.2 + i * .45), M['galv'], 0, solid=False) for i in range(9)]
    for w, L in ((9.6, 1.8), (9.0, 1.5)):
        A.box('arm', (.08, L, .08), (.14, 0, w), M['galv'], 0, solid=False)
        A.tube('arm_s', [(.13, L * .32, w), (.12, 0, w - .55)], .016, M['galv'], 5, bez=False)
        for v in (-.45, 0, .45):
            lathe('insu', [(0, 0), (.03, 0), (.03, .03), (.055, .04), (.035, .07), (.055, .08), (.035, .11), (.045, .12), (.02, .16), (0, .16)], A.p(.14, v * L, w + .04), M['white'], 10, 50)
    A.cyl('band', .176, .75, (0, 0, 1.15), M['signs_h2'], seg=16)
    A.box('p_no', (.09, .012, .26), (0, -.170, 1.85), M['white'], 0, solid=False)
    A.box('p_ad', (.30, .012, .85), (0, -.176, 2.75), plain('p_ad%d' % r.randrange(3), ((.62, .60, .50), (.10, .25, .42), (.55, .10, .08))[r.randrange(3)], .5), 0, solid=False) if r.random() < .6 else None
    A.cyl('p_cv', .022, 3.4, (.12, .12, 1.8), M['galv'], seg=8)
    for i in range(2 + r.randrange(2)):            # boxes and coils of the telephone people
        A.box('p_bx', (.16, .34, .42), (.24, 0, 6.0 - i * .8), M['black'] if i else M['galv'], .02, solid=False)
    if trafo:
        for v in (-.42, .42):
            A.cyl('trafo', .24, .72, (-.38, v, 7.9), M['galv'], seg=20, bevel=.02)
            for k in range(8):
                A.box('trafo_r', (.03, .012, .5), (-.38 + .255 * math.cos(k * .785), v + .255 * math.sin(k * .785), 7.88), M['galv'], 0, (0, 0, k * 45), solid=False)
            A.cyl('trafo_c', .05, .16, (-.38, v, 8.35), M['white'], seg=8)
            A.tube('trafo_w', [(-.38, v, 8.42), (-.2, v * .7, 8.8), (.14, v * .4, 9.05)], .008, M['black'], 4)
        A.box('trafo_b', (.5, 1.3, .07), (-.25, 0, 7.5), M['galv'], 0, solid=False)
    if lamp_:
        A.tube('l_arm', [(0, 0, 5.2), (0, -.5, 5.45), (0, -1.15, 5.50)], .025, M['galv'], 6)
        A.box('l_head', (.20, .55, .10), (0, -1.38, 5.48), M['galv'], .02, solid=False)
        A.quad('l_led', .13, .42, (0, -1.38, 5.427), M['led'], (180, 0, 0))
        lamp('street%d_%d' % (x, y), .13, .42, A.p(0, -1.38, 5.41), A.p(0, -1.38, 0), 38.0, (.86, .93, 1.0), 'key')
    if stay:
        A.tube('stay', [(0, 0, 7.0), (2.4, 0, 0)], .010, M['galv'], 4, bez=False)
        A.cyl('stay_c', .035, 1.6, (2.05, 0, .95), M['paint_y'], (0, 19, 0), 8)
    for i in range(6):                             # weeds at the foot
        g = r.uniform(0, 6.28)
        grass((x + .2 * math.cos(g) - .04, x + .2 * math.cos(g) + .04, y + .2 * math.sin(g) - .04, y + .2 * math.sin(g) + .04), 1, M['grass'], int(x * 13 + y * 7) + i, G + .11)


def wires(ps, M):
    """Cables from pole to pole."""
    for a, b in zip(ps, ps[1:]):
        for dx, dv, w, r, sag in ((.14, -.78, 9.78, .010, .45), (.14, 0, 9.78, .010, .45), (.14, .78, 9.78, .010, .45), (.14, -.6, 9.15, .010, .5), (.14, .6, 9.15, .010, .5), (.1, .12, 6.7, .020, .55), (.1, -.10, 6.3, .014, .6)):
            pts = []
            for i in range(9):
                t = i / 8
                p = At(a[0], a[1], G, a[2]).p(dx, dv, w)
                q = At(b[0], b[1], G, b[2]).p(dx, dv, w)
                pts.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, p[2] + (q[2] - p[2]) * t - sag * 4 * t * (1 - t)))
            o = tube('wire', pts, r, M['black'], 4, bez=False, res=1)
            o['nolm'] = 1


def signal(x, y, yaw, M, cross=False):
    """Traffic light on an arm over the road, with the light for people."""
    A = At(x, y, G, yaw)
    A.cyl('sg_p', .085, 6.2, (0, 0, 3.1), M['galv'], seg=12, solid=True)
    A.tube('sg_a', [(0, 0, 5.75), (1.2, 0, 5.95), (2.9, 0, 5.95)], .04, M['galv'], 8)
    A.box('sg_h', (1.12, .10, .40), (2.75, -.05, 5.62), M['dark'], .03, solid=False)
    k = 'sgx' if cross else 'sig'
    for i in range(3):
        u = 2.75 + (i - 1) * .34
        A.cyl('sg_l', .135, .02, (u, -.105, 5.62), M[k + str(i)], (90, 0, 0), 20)
        A.cyl('sg_o', .137, .012, (u, -.100, 5.62), M['glassd'], (90, 0, 0), 20)
        A.mesh('sg_v', [(u - .15, -.10, 5.62), (u + .15, -.10, 5.62), (u - .13, -.10, 5.76), (u + .13, -.10, 5.76), (u - .15, -.30, 5.66), (u + .15, -.30, 5.66), (u - .13, -.30, 5.76), (u + .13, -.30, 5.76)], [(2, 6, 4, 0), (3, 1, 5, 7), (2, 3, 7, 6)], M['dark2'])
    A.box('pd_h', (.30, .16, .62), (0, -.16, 2.9), M['dark'], .02, solid=False)
    A.quad('pd_r', .22, .22, (0, -.245, 3.04), M[('sig' if cross else 'sgx') + '2'], (90, 0, 0))
    A.quad('pd_g', .22, .22, (0, -.245, 2.78), M[('sig' if cross else 'sgx') + '0'], (90, 0, 0))


def mirror(x, y, yaw, M):
    A = At(x, y, G, yaw)
    A.cyl('mr_p', .04, 3.0, (0, .05, 1.5), M_['orange'], solid=True)
    o = lathe('mr_g', [(0, .07), (.15, .06), (.30, .02), (.31, 0)], A.p(0, -.02, 2.8), plain('mr_glass', (.9, .92, .92), .02, 1.0), 28, 80, rot=(90, 0, yaw))
    A.tube('mr_r', [(.32 * math.cos(t), -.03, 2.8 + .32 * math.sin(t)) for t in np.linspace(0, 6.283, 25)[:-1]], .025, M_['orange'], 6, cyclic=True, bez=False)


def rail(x0, x1, y, M):
    """White pipe fence between road and pavement."""
    n = max(1, round(abs(x1 - x0) / 2))
    for i in range(n + 1):
        cyl('gr_p', .035, .85, (x0 + (x1 - x0) * i / n, y, G + .55), M['white'], seg=10, bevel=0)
    for w in (.45, .92):
        cyl('gr_r', .025, abs(x1 - x0), ((x0 + x1) / 2, y, G + w + .05), M['white'], (0, 90, 0), 8, 0)
    block(((x0 + x1) / 2, y, G + .5), (abs(x1 - x0), .07, 1.0), 'rail', 0, 'guard')


# ------------------------------------------------------------------------------------------------ the ground
def ground(M):
    fl = lambda n, x0, x1, y0, y1, m, z=G, t=.10, d=None: box(n, (x1 - x0, y1 - y0, t), ((x0 + x1) / 2, (y0 + y1) / 2, z - t / 2), m, 0, solid=True, kind='floor', dens=d, uvoff=(0, 0))
    W, S = -112.0, -48.0
    # street A, crossing street C, back street B
    fl('road', -62, 46, 11, 17, M['asph'], d=1.2)
    fl('road', W, -62, 11, 17, M['asph'])
    fl('road', -62, -54, -48, 11, M['asph2'])
    fl('road', -62, -54, 17, 62, M['asph2'])
    fl('road', -54, 42, -12, -8, M['asph2'])
    walk = lambda x0, x1, y0, y1, d=None: fl('walk', x0, x1, y0, y1, M['walk'], G + .12, .22, d)
    walk(-52, 46, 9.4, 11, 1.3)
    walk(W, -64, 9.4, 11)
    walk(-52, 46, 17, 18.6)
    walk(-75, -64, 17, 18.6)
    walk(W, -85, 17, 18.6)
    walk(-54, -52.4, -48, 9.4)
    walk(-63.6, -62, -48, 9.4)
    walk(-54, -52.4, 18.6, 62)
    walk(-63.6, -62, 18.6, 62)
    for x0, x1, y0, y1 in ((-54, -52, 9.4, 11), (-64, -62, 9.4, 11), (-54, -52, 17, 18.6), (-64, -62, 17, 18.6)):
        fl('walk_c', x0, x1, y0, y1, M['walk'], G + .03, .13)
    for y in (11.0, 17.0):
        for a, b in ((-52, 46), (W, -64)) if y < 12 else ((-52, 46), (-75, -64), (W, -85)):
            box('kerb', (b - a, .16, .20), ((a + b) / 2, y + (-.02 if y < 12 else .02), G + .035), M['conc2'], 0, solid=False)
            box('gutter_l', (b - a, .42, .02), ((a + b) / 2, y + (.24 if y < 12 else -.24), G + .004), M['conc2'], 0, solid=False)
    # lines, crossings, stop lines
    q = lambda n, x0, x1, y0, y1, m=M['paint']: quad(n, abs(x1 - x0), abs(y1 - y0), ((x0 + x1) / 2, (y0 + y1) / 2, G + .006), m)
    for y in (11.75, 16.25):
        for a, b in ((-51, 46), (W, -65)):
            q('line', a, b, y - .06, y + .06)
    x = -48.0
    while x < 46:
        q('dash', x, x + 3, 13.94, 14.06)
        x += 6
    x = -110.0
    while x < -68:
        q('dash', x, x + 3, 13.94, 14.06)
        x += 6
    for y0, n in ((11.35, 6), (-9.6, 0)):
        for i in range(n):
            q('zebra', -53.6, -50.8, y0 + i * .95, y0 + i * .95 + .47)
            q('zebra', -65.2, -62.4, y0 + i * .95, y0 + i * .95 + .47)
    for i in range(7):
        q('zebra', -61.4 + i * 1.02, -60.9 + i * 1.02, 8.0, 10.6)
        q('zebra', -61.4 + i * 1.02, -60.9 + i * 1.02, 17.4, 20.0)
    q('stop', -49.9, -49.5, 11.8, 13.9)
    q('stop', -66.5, -66.1, 14.1, 16.2)
    for i in range(6):         # crossing by the park and the house
        q('zebra', -7.8, -5.0, 11.35 + i * .95, 11.82 + i * .95)
    for x0, x1, y0, y1 in ((-53.9, -52.1, 10.2, 10.8), (-53.9, -52.1, 17.2, 17.8), (-63.9, -62.1, 10.2, 10.8), (-63.9, -62.1, 17.2, 17.8)):
        quad('tactile', x1 - x0, y1 - y0, ((x0 + x1) / 2, (y0 + y1) / 2, G + .036), M['tact'])
    for y in (10.45, 17.75):
        quad('tactile', 2.8, .6, (-6.4, y, G + .126), M['tact'])
    for x0, x1 in ((-46, -8.5), (-4.5, 40)):
        quad('tactile', x1 - x0, .3, ((x0 + x1) / 2, 10.0, G + .126), M['tact'])
    for x, y in ((-3.0, 13.0), (-22.0, 15.2), (-40.0, 12.8), (-58.0, 14.0), (-79.0, 13.2), (-97.0, 15.0), (-58.4, 2.0), (12.0, 15.0), (-20, -10)):
        model('water_manhole_cover', (x, y, G - .055), (0, 0, x * 7), 1.0, 1400, solid=False)
    for i in range(18):       # street drains
        x = -108 + i * 9.0
        if -66 < x < -50:
            continue
        for y in (11.24, 16.76):
            box('drain', (.50, .34, .012), (x, y, G + .010), M['galv'], 0, solid=False)
            for k in range(6):
                box('drain_s', (.44, .022, .004), (x, y - .13 + k * .052, G + .017), M['black'], 0, solid=False)
    # everything round the blocks
    base = lambda x0, x1, y0, y1, m, z=G + .02: fl('lot_g', x0, x1, y0, y1, m, z, .12)
    base(-52.4, 46, -8, 9.4, M['conc2'], G + .06)
    base(-52.4, 46, 18.6, 62, M['dirt'], G + .04)
    base(W, -63.6, 18.6, 62, M['asph2'], G + .06)
    base(W, -63.6, -48, 9.4, M['conc2'], G + .06)
    base(-52.4, 46, -48, -12, M['dirt'], G + .04)
    box('far_g', (1500, 1500, .2), (-30, 0, G - .30), M['far'], 0, solid=False, dens=.02)
    for x, y, w, d in ((60, 14, 28, 14), (-58, 78, 14, 32), (-58, -64, 14, 32), (-126, 14, 28, 14), (56, -10, 28, 12)):
        quad('road_far', w, d, (x, y, G - .02), M['asph2'], dens=.3)


# ------------------------------------------------------------------------------------------------ the apartment house
def apartment(M):
    U, Hs = (B1 - B0) / 3, 2.75
    zs = [F - Hs, F, F + Hs]
    A0 = At(0, 0, 0)
    top = F + 2 * Hs + 2.75
    # skins with openings; our own flat brings its windows itself
    south, north, west = [], [], []
    for u in range(3):
        o = B0 + u * U
        for s, z in enumerate(zs):
            south += [(o - B0 + 3.68, o - B0 + 6.38, z, z + 2.05), (o - B0 + .68, o - B0 + 2.38, z, z + 2.05)]
            north += [(o - B0 + 3.10, o - B0 + 3.95, z - .10, z + 2.0), (o - B0 + .68, o - B0 + 1.98, z + .9, z + 1.9)]
            if u == 0:
                west += [(S1 - 3.7, S1 - 2.0, z + .85, z + 2.05), (S1 + .9, S1 + 1.9, z + .85, z + 2.0)]
    wall('ap_s', (B0 - .03, S0 - .03), (B1, S0 - .03), G, top, .06, M['cladw'], M['clad'], south, dens=1.2)
    wall('ap_n', (B1, S1 + .03), (B0 - .03, S1 + .03), G, top, .06, M['cladw'], M['clad'], [(B1 - B0 - b, B1 - B0 - a, c, d) for a, b, c, d in north], dens=1.2)
    wall('ap_w', (B0 - .03, S1 + .03), (B0 - .03, S0 - .03), G, top, .06, M['cladw'], M['tileg'], west, dens=1.2)
    wall('ap_e', (B1 + .03, S0 - .03), (B1 + .03, S1 + .03), G, top, .06, M['cladw'], M['tileg'])
    for u in range(3):
        o = B0 + u * U
        for s, z in enumerate(zs):
            if u == 0 and s == 1:
                continue
            A = At(o, S0, z)
            win(A, M, 5.03, .06, 1.02, 2.70, 2.05)
            win(A, M, 1.53, .06, 1.02, 1.70, 2.05)
            N = At(o, S1, z, 180)
            win(N, M, -1.33, .06, 1.4, 1.30, 1.0)
            N.box('ap_door', (.85, .05, 2.08), (-3.525, .05, .94), M['adoor'], solid=False)
            N.box('ap_dh', (.045, .05, .30), (-3.83, -.01, .90), M['galv'], solid=False)
            N.box('ap_mail', (.26, .012, .05), (-3.40, .018, .80), M['galv'], solid=False)
            if u == 0:
                for v0, v1, z0, z1 in ((2.0, 3.7, .85, 2.05), (-1.9, -.9, .85, 2.0)):
                    win(At(B0, 0, z, -90), M, -(v0 + v1) / 2, .04, (z0 + z1) / 2, v1 - v0, z1 - z0)
    # floors of the balconies and corridors, railings, partitions, door lamps, meters
    for s, z in enumerate(zs):
        for u in range(3):
            o = B0 + u * U
            if not (u == 0 and s == 1):
                zf = z - .10
                box('ap_bf', (U, 1.32, .16), (o + U / 2, S0 - .66, zf - .08), M['conc'], 0, kind='floor', solid=True)
                box('ap_br', (U, .05, .05), (o + U / 2, S0 - 1.25, zf + 1.12), M['alu'], 0, solid=False)
                box('ap_bp', (U, .03, .95), (o + U / 2, S0 - 1.25, zf + .58), M['frost'], 0)
                box('ap_bs', (.05, 1.25, 2.2), (o + U - .02, S0 - .63, zf + 1.1), M['white'], 0, solid=False)
                aircon_out(At(o + 6.6, S0 - .35, zf), M, 0, 0, 0)
                if rnd.random() < .6:
                    for i in range(3):
                        c = rnd.choice((M['white'], M_['cloth1'], M_['cloth2'], M_['cloth3']))
                        quad('wash', rnd.uniform(.4, .8), .8, (o + 1.2 + i * .9, S0 - .95, z + 1.35), c, (90, 0, 0))
                    tube('wpole', [(o + .6, S0 - .95, z + 1.76), (o + 4.2, S0 - .95, z + 1.76)], .014, M['galv'], 6, bez=False)
            if s > 0:
                box('ap_cf', (U, 1.10, .15), (o + U / 2, S1 + .61, z - .175), M['conc'], 0, kind='floor', solid=True, dens=1.5)
                box('ap_cp', (U, .10, 1.12), (o + U / 2, S1 + 1.11, z + .36), M['clad'], 0, dens=1.2)
                box('ap_cc', (U, .14, .05), (o + U / 2, S1 + 1.11, z + .94), M['alu'], 0, solid=False)
            box('ap_col', (.28, .28, 2.75), (o + .02 if u else o + .14, S1 + .97, z + 1.27), M['cladw'], 0)
            N = At(o, S1, z, 180)
            N.box('ap_lamp', (.16, .10, .26), (-2.80, -.05, 1.62), M['warm'], .02, solid=False)
            bulb('door%d%d' % (u, s), N.p(-2.80, -.35, 1.62), 5.0, (1.0, .74, .44), 'key', .08, u == 0 and s == 1)
            N.box('ap_num', (.14, .012, .10), (-2.80, -.004, 1.30), M['galv'], solid=False)
            N.box('ap_mbox', (.55, .16, 1.60), (-4.45, -.08, .72), M['cladw'], solid=False)
            N.box('ap_mdoor', (.50, .012, 1.50), (-4.45, -.166, .72), M['white'], solid=False)
            N.cyl('ap_meter', .075, .08, (-4.45, -.19, 1.05), M['glass'], (90, 0, 0), 18)
            N.box('ap_bars', (1.3, .02, .02), (-1.33, -.10, 1.0), M['alu'], solid=False)
            for i in range(9):
                N.box('ap_bars', (.014, .014, 1.02), (-1.9 + i * .1425, -.10, 1.4), M['alu'], solid=False)
    box('ap_cf', (B1 - B0, 1.25, .12), ((B0 + B1) / 2, S1 + .66, F - Hs - .16), M['conc'], 0, kind='floor', solid=True)
    # roof
    box('ap_roof', (B1 - B0 + .5, S1 - S0 + 3.2, .22), ((B0 + B1) / 2, (S0 + S1) / 2 + .02, top + .11), M['conc'], 0, kind='floor', solid=True)
    box('ap_roof2', (B1 - B0 + .1, S1 - S0 + 2.8, .03), ((B0 + B1) / 2, (S0 + S1) / 2 + .02, top + .235), M['flat'], 0, solid=False)
    for x0, x1, y in ((B0 - .25, B1 + .25, S0 - 1.55), (B0 - .25, B1 + .25, S1 + 1.60)):
        box('ap_par', (x1 - x0, .12, .60), ((x0 + x1) / 2, y, top + .45), M['cladw'], 0)
    for x in (B0 - .2, B1 + .2):
        box('ap_par', (.12, S1 - S0 + 3.1, .60), (x, (S0 + S1) / 2, top + .45), M['cladw'], 0)
    cyl('ap_tank', .75, 1.5, (12.5, 2.4, top + 1.35), M['cream'], seg=24, bevel=.05, solid=True)
    for i in range(4):
        box('ap_tl', (.08, .08, .6), (12.5 + (i % 2 - .5) * 1.0, 2.4 + (i // 2 - .5) * 1.0, top + .5), M['galv'], 0, solid=False)
    tube('ap_ant', [(3.0, 3.0, top + .2), (3.0, 3.0, top + 2.4)], .02, M['galv'], 6, bez=False)
    for i in range(7):
        box('ap_ae', (.02, .5 - .04 * i, .012), (2.6 + i * .13, 3.0, top + 2.3), M['galv'], 0, solid=False)
    # stairs at the west end
    for k, z in enumerate((F - .10, F + Hs - .10)):
        rise = 2.90 if k == 0 else 2.75
        stairs(M, z, rise)
    # letter boxes, bicycles, planting, name plate
    A = At(B0 - .06, 6.05, G + .1, -90)
    A.box('lb', (1.30, .24, .95), (0, -.13, 1.15), M['galv'], .01)
    for i in range(9):
        A.box('lb_d', (.40, .01, .29), (-.43 + (i % 3) * .43, -.256, .84 + (i // 3) * .31), M['white'], .004, solid=False)
        A.box('lb_s', (.26, .012, .02), (-.43 + (i % 3) * .43, -.262, .93 + (i // 3) * .31), M['black'], 0, solid=False)
    bx = 6.0
    for i, c in enumerate(((.05, .10, .30), (.55, .55, .56), (.45, .04, .04), (.03, .03, .04), (.10, .35, .20))):
        bike(At(bx + i * .62, 8.35, G + .06, 90 + (i % 3 - 1) * 3), M, c)
    box('br_roof', (4.4, 1.9, .05), (bx + 1.25, 8.35, G + 2.25), M['corr'], 0)
    for x in (bx - .85, bx + 3.35):
        box('br_post', (.06, .06, 2.2), (x, 9.15, G + 1.12), M['galv'], 0)
    for x0, x1 in ((-3.6, 4.4), (11.0, 18.0)):
        box('bed', (x1 - x0, .70, .34), ((x0 + x1) / 2, 8.95, G + .20), M['brick'], 0)
        for i in range(int((x1 - x0) / .62)):
            bush((x0 + .4 + i * .62, 8.95, G + .34), .62, (M['leaf'], M['leafd'], M['leafy'])[(i * 7) % 3], 300 + i + int(x0))
    hedge((-4.6, -6.6), (18.2, -6.6), 1.1, .6, M['leafd'], 41)
    box('gd_wall', (24.4, .14, 1.5), (6.8, -7.4, G + .75), M['block'], 0)
    grass((-4.6, 18.2, -6.2, -4.7), 260, M['grass'], 43, G + .06)
    tree((-3.4, -5.6, G), 4.6, M, 51, M['leaf'])
    tree((10.5, -5.7, G), 5.2, M, 52, M['leafy'])
    probe('stairs', (-6.6, 6.4, F + 1.2), (-8.9, 5.2, G), (-4.9, 7.5, F + 2.5))
    probe('corridor', (2.0, 7.0, F + 1.2), (B0, S1, F - .1), (B1, S1 + 1.1, F + 2.6))


def stairs(M, z, rise):
    """Two flights with a landing, from the corridor at z down by `rise`."""
    x0, y0, y1 = B0 - .06, 5.22, 7.62
    st = M['conc']
    box('st_l', (1.10, y1 - y0, .15), (x0 - .55, (y0 + y1) / 2, z - .075), st, 0, kind='floor', solid=True, dens=1.5)
    n = 8 if rise > 2.8 else 7.5
    h = rise / 2 / 8
    for i in range(8):
        for f, (yy, s) in enumerate((((y0 + y1) / 2 + .62, -1), ((y0 + y1) / 2 - .62, 1))):
            zz = z - h * (i + 1) - (rise / 2 if f else 0)
            if i == 7:
                continue
            xx = x0 - 1.10 - .125 - .25 * i if f == 0 else x0 - 1.10 - 1.75 + .125 + .25 * i
            box('st_t', (.27, 1.12, .05), (xx, yy, zz - .025), st, 0, kind='floor', solid=True)
            box('st_r', (.02, 1.12, h), (xx + (.125 if f == 0 else -.125), yy, zz + h / 2 - .02), M['galv'], 0, solid=False)
            box('st_n', (.04, 1.10, .006), (xx + (-.11 if f == 0 else .11), yy, zz + .003), M['paint_y'], 0, solid=False)
    zl = z - rise / 2
    box('st_l', (1.20, y1 - y0, .15), (x0 - 2.85 - .60, (y0 + y1) / 2, zl - .075), st, 0, kind='floor', solid=True, dens=1.5)
    a = math.degrees(math.atan2(rise / 2, 2.0))
    for f, yy in enumerate(((y0 + y1) / 2 + .62, (y0 + y1) / 2 - .62)):
        zz = z - rise / 4 - (rise / 2 if f else 0)
        for s in (-1, 1):
            box('st_s', (2.45, .05, .26), (x0 - 1.10 - .95, yy + s * .575, zz - .10), M['galv'], 0, (0, -a if f == 0 else a, 0), solid=False)
        o = yy + (.575 if f == 0 else -.575)
        pts = [(x0 - 1.10, o, z + .95 - (rise / 2 + rise / 2 if f else 0)), (x0 - 2.95, o, zl + .95)]
        tube('st_h', pts, .022, M['galv'], 6, bez=False)
        for i in range(8):
            t = (i + .5) / 8
            p = Vector(pts[0]).lerp(Vector(pts[1]), t)
            tube('st_b', [p, (p.x, p.y, p.z - .98)], .010, M['galv'], 5, bez=False)
        block((x0 - 2.02, o, zz + .5), (1.95, .05, 1.9), 'rail', 0, 'stair_rail')
    for yy, xx, L, r in ((y0, x0 - 3.45, 1.2, 0), (y1, x0 - 3.45, 1.2, 0), ((y0 + y1) / 2, x0 - 4.05, y1 - y0, 90)):
        box('st_w', (L, .06, 1.1), (xx, yy, zl + .55), M['clad'], 0, (0, 0, r))
    for yy in (y0, y1):
        box('st_w', (1.1, .06, 1.1), (x0 - .55, yy, z + .55), M['clad'], 0)
    for x, y in ((x0 - 1.1, y0), (x0 - 1.1, y1), (x0 - 4.05, y0), (x0 - 4.05, y1)):
        box('st_p', (.12, .12, 3.1 if rise > 2.8 else 2.75), (x, y, z - rise + (3.1 if rise > 2.8 else 2.75) / 2), M['galv'], 0)


# ------------------------------------------------------------------------------------------------ shop, park, street things
def store(M):
    """The shop that never closes: one can walk in."""
    x0, x1, y0, y1, z, h = -50.0, -36.0, -4.6, 6.2, G + .10, 3.1
    w = M['cladw']
    wall('sh_n', (x1, y1), (x0, y1), z, z + h, .16, w, M['white'], [(1.2, 9.6, z, z + 2.6), (9.6, 11.4, z, z + 2.35), (11.4, 13.2, z, z + 2.6)])
    wall('sh_s', (x0, y0), (x1, y0), z, z + h, .16, w, M['clad'])
    wall('sh_w', (x0, y1), (x0, y0), z, z + h, .16, w, M['clad'])
    wall('sh_e', (x1, y0), (x1, y1), z, z + h, .16, w, M['clad'])
    box('sh_f', (x1 - x0, y1 - y0, .10), ((x0 + x1) / 2, (y0 + y1) / 2, z - .04), M['shopf'], 0, kind='floor', solid=True, dens=.8)
    zc = z + h - .30
    box('sh_c', (x1 - x0, y1 - y0, .10), ((x0 + x1) / 2, (y0 + y1) / 2, zc + .05), mat('tn_ceil', 'OfficeCeiling001', scale=.55, tint=(1.0, 1.0, .98)), 0, kind='ceiling', solid=True)
    box('sh_r', (x1 - x0 + .3, y1 - y0 + .3, .14), ((x0 + x1) / 2, (y0 + y1) / 2, z + h + .07), M['flat'], 0, solid=False)
    S = At((x0 + x1) / 2, y1 + .12, z, 180)
    S.box('sh_sign', (14.3, .45, .95), (0, -.10, h + .02), M['white'], .02, solid=False)
    for i, (c, hh) in enumerate((((.02, .42, .20), .16), ((.90, .36, .03), .10), ((.02, .20, .55), .10))):
        S.box('sh_band', (14.32, .02, hh), (0, -.335, h - .22 + i * .17), glow('sh_band%d' % i, c, 1.6, 'key'), 0, solid=False)
    plate(S, M, 5, .62, 4.6, -.34, h + .12)
    for i in range(12):                      # rain on the fascia
        leak(rnd.uniform(.05, .2), rnd.uniform(.3, .85), S.p(-7 + i * 1.25 + rnd.random(), -.336, h + .49), 180, False, i)
    # glass front; the door stands open
    for a, b in ((-37.2, -40.4), (-40.4, -43.6), (-43.6, -45.6), (-47.4, -49.2)):
        sash('sh_g', (a, y1), (b, y1), z + .02, z + 2.6, M['alu'], M['glass'], 1, .05, .05)
    for a in (-45.3, -47.7):
        box('sh_dr', (.90, .035, 2.25), (a, y1 - .12, z + 1.14), M['glass'], 0, solid=False)
        for q in (-.45, .45):
            box('sh_drf', (.035, .045, 2.25), (a + q, y1 - .12, z + 1.14), M['alu'], 0, solid=False)
    for x in (-45.62, -47.38):
        box('sh_jamb', (.07, .20, 2.6), (x, y1, z + 1.3), M['alu'], 0, solid=False)
    box('sh_mat', (1.7, 1.1, .012), (-46.5, y1 - .9, z + .017), mat('tn_mat', 'terry_cloth', 'ph', 3, (.12, .13, .15)), 0, solid=False)
    # light
    for i in range(4):
        for j in range(4):
            box('sh_l', (2.2, .16, .02), (-48.0 + i * 3.4, -3.3 + j * 2.6, zc - .012), M['shopl'], 0, solid=False)
            box('sh_lf', (2.26, .22, .012), (-48.0 + i * 3.4, -3.3 + j * 2.6, zc - .006), M['white'], 0, solid=False)
    lamp('shop_a', 11, 7.5, (-43, .8, zc - .03), (-43, .8, z), 260.0, (1.0, .98, .93), 'key')
    for x, y in ((-45.0, -.8), (-40.6, 3.0)):   # air conditioning, a dome camera, sprinklers
        box('sh_ac', (.95, .95, .03), (x, y, zc - .015), M['white'], .01, solid=False)
        for q in range(4):
            box('sh_acs', (.62, .05, .012), (x + (.38 if q == 1 else -.38 if q == 3 else 0), y + (.38 if q == 0 else -.38 if q == 2 else 0), zc - .034), M['dark'], 0, (0, 0, 90 * (q % 2)), solid=False)
        box('sh_acg', (.5, .5, .012), (x, y, zc - .034), M['vent'], .004, solid=False)
        lathe('sh_cam', [(0, -.07), (.045, -.05), (.06, 0)], (x + 1.4, y + .6, zc), M['glassd'], 14, 80)
    A = At(0, 0, z)
    # three aisles, each with an end facing the door
    for i, y in enumerate((-2.25, -.35, 1.55)):
        gondola(A, -47.4, -40.6, y, 3 + i)
        for s, x in ((-1, -47.42), (1, -40.58)):
            E = At(x, y, z, -90 if s < 0 else 90)
            gondola(E, -.42, .42, 0, 30 + i * 2 + s, (-1,), (.12, .5, .88), 1.30, .30)
    W_ = At(x0 + .09, 0, z, 90)              # along the west wall: rice balls, bread, lunch in open coolers
    gondola(W_, -4.0, 4.4, 0, 60, (-1,), (.20, .55, .90, 1.25, 1.60), 2.05, .55)
    W_.box('sh_wl', (8.4, .10, .06), (.2, -.52, 2.02), M['shopl'], solid=False)
    W_.box('sh_wh', (8.5, .56, .22), (.2, -.28, 2.17), M['white'], .02, solid=False)
    for i in range(6):                       # pictures of food above the shelves
        k = (i * 5 + 3) % 32
        W_.quad('sh_ps', .95, .36, (-3.4 + i * 1.45, -.02, 2.52), mat('wd_packs', img=packs_picture(), ra=.32, res=2048), uv=((k % 16) / 16 + .004, .5 - .5 * (k // 16) + .10, (k % 16 + 1) / 16 - .004, .5 - .5 * (k // 16) + .23))
    B_ = At(0, y0 + .08, z, 180)             # the wall of cold drinks; u runs to -x
    B_.box('sh_cool', (11.0, .72, .10), (44.2, -.36, .05), M['dark'], solid=False)
    B_.box('sh_cool', (11.0, .72, .30), (44.2, -.36, 2.15), M['white'], .01, solid=False)
    B_.box('sh_cool', (11.0, .03, 2.0), (44.2, -.02, 1.05), M['white'], solid=False)
    B_.box('sh_cool2', (11.0, .014, .16), (44.2, -.726, 2.15), glow('sh_coolb', (.10, .45, .85), 1.4), solid=False)
    for j, w_ in enumerate((.14, .54, .92, 1.28, 1.64)):
        B_.box('sh_cs', (10.9, .50, .02), (44.2, -.40, w_ - .012), M['alu'], solid=False)
        place(bottle_row(38.75, 49.65, 0, 0, 200 + j, .30 if j == 0 else .225, .040 if j == 0 else .033, .094 if j == 0 else .078, -1, None, 3), B_, 0, -.60, w_)
        place(bottle_row(38.75, 49.65, 0, 0, 200 + j, .30 if j == 0 else .225, .040 if j == 0 else .033, .094 if j == 0 else .078, -1, None, 3), B_, 0, -.50, w_)
    for i in range(12):
        u = 38.72 + i * .9964
        B_.box('sh_cf', (.05, .05, 1.92), (u, -.70, 1.06), M['alu'], solid=False)
        B_.box('sh_cl', (.02, .02, 1.8), (u + .04, -.64, 1.06), M['shopl'], solid=False) if i < 11 else None
        if i < 11:
            B_.box('sh_ch', (.022, .035, .62), (u + .86, -.742, 1.10), M['galv'], .006, solid=False)
    B_.box('sh_cg', (10.95, .012, 1.9), (44.2, -.715, 1.06), M['glass'], solid=False)
    B_.block((44.2, -.36, 1.15), (11.0, .74, 2.3), 'glass', 'cooler')
    # counter: tills, hot food, coffee, tobacco behind
    E_ = At(x1 - .09, 0, z, -90)             # u runs to -y; the wall behind the counter
    gondola(E_, -3.6, -.6, 0, 80, (-1,), (1.0, 1.24, 1.48, 1.72), 2.1, .26)
    E_.box('sh_b1', (4.4, .55, .92), (-2.0, -.30, .46), M['white'], .008)
    C_ = At(-37.75, 1.6, z, -90)
    C_.box('sh_ct', (4.6, .62, .90), (0, 0, .45), mat('tn_ctr', 'Wood026', scale=.6, tint=(.8, .7, .6)), .01, kind='wood')
    C_.box('sh_ct2', (4.7, .76, .04), (0, 0, .92), M['white'], .006, solid=False)
    for u in (-1.0, .9):
        C_.box('sh_reg', (.38, .42, .10), (u, .08, .99), M['dark'], .012, solid=False)
        C_.box('sh_scr', (.36, .03, .27), (u, .12, 1.22), M['black'], .01, (-14, 0, 0), solid=False)
        C_.box('sh_scr2', (.32, .012, .22), (u, .10, 1.222), glow('sh_screen', (.35, .55, .8), .8), 0, (-14, 0, 0), solid=False)
        C_.box('sh_scr3', (.16, .02, .11), (u + .30, -.18, 1.12), M['black'], .006, (-20, 0, 180), solid=False)
        C_.box('sh_tray', (.24, .17, .015), (u - .02, -.22, .95), plain('tn_tray', (.05, .12, .30), .4), .006, solid=False)
        C_.box('sh_card', (.09, .15, .05), (u + .27, -.20, .97), M['black'], .01, solid=False)
    C_.box('sh_hot', (.75, .44, .50), (1.85, 0, 1.19), M['glass'], .004, solid=False)
    for w_ in (1.00, 1.22):
        C_.box('sh_hots', (.72, .40, .012), (1.85, 0, w_), M['galv'], solid=False)
        heap(C_, 1.85, 0, w_, .66, .36, .042, (.42, .20, .06), int(w_ * 100), name='fried')
    C_.box('sh_hotl', (.70, .05, .02), (1.85, 0, 1.425), M['warm'], solid=False)
    C_.box('sh_hotf', (.78, .47, .05), (1.85, 0, 1.46), M['dark'], .006, solid=False)
    for i in range(3):                       # sweets at the till
        place(pack_row(-.35, .35, 0, 0, 300 + i, .10, -1, .08), C_, -.05 - .02 * i, -.26 + i * .10, .94 + i * .05)
    F_ = At(-37.9, y1 - .5, z, 0)            # coffee machines by the window
    F_.box('cf_t', (1.6, .60, .85), (0, 0, .42), M['white'], .01)
    for u in (-.35, .35):
        F_.box('cf_m', (.36, .42, .62), (u, .04, 1.16), M['black'], .02, solid=False)
        F_.box('cf_s', (.20, .012, .14), (u, -.176, 1.32), glow('cf_scr', (.8, .55, .3), .9), solid=False)
        F_.box('cf_h', (.18, .05, .22), (u, -.16, 1.02), M['galv'], .006, solid=False)
    # magazines at the window, a copier, a cash machine, baskets, umbrellas
    R_ = At(-41.9, y1 - .30, z, 0)
    R_.box('mg_b', (5.4, .36, .42), (0, 0, .21), M['white'], .008, solid=False)
    for k in range(3):
        R_.box('mg_s', (5.4, .12, .02), (0, -.16 + k * .13, .42 + k * .24), M['white'], solid=False)
        place(pack_row(-2.68, 2.68, 0, 0, 400 + k, .32, -1, .012), R_, 0, -.17 + k * .13, .43 + k * .24)
    R_.block((0, 0, .5), (5.4, .42, 1.0), 'metal', 'magazines')
    K_ = At(-48.8, y1 - .55, z, 0)
    K_.box('cp', (.95, .66, .92), (0, 0, .46), M['white'], .03)
    K_.box('cp_t', (.90, .60, .09), (0, .02, .97), M['dark'], .02, solid=False)
    K_.box('cp_s', (.30, .20, .02), (.18, -.26, 1.02), glow('cf_scr2', (.3, .55, .75), .8), .004, (24, 0, 0), solid=False)
    for i in range(5):
        box('bsk', (.42, .30, .05), (-45.0, y1 - .75, z + .10 + i * .055), plain('tn_bsk', (.55, .10, .08), .5), .02, solid=False)
    U_ = At(-48.6, y1 + .42, z, 180)
    U_.box('um_s', (.55, .28, .50), (0, 0, .27), M['galv'], .01, solid=False)
    for i in range(6):
        U_.cyl('um', .018, .62, (-.2 + i * .08, 0, .58), plain('um%d' % (i % 3), ((.75, .78, .80), (.05, .06, .10), (.10, .20, .42))[i % 3], .3), (0, rnd.uniform(-7, 7), 0), 8, r2=.008)
        U_.tube('um_h', [(-.2 + i * .08, 0, .88), (-.2 + i * .08, 0, .96), (-.2 + i * .08, -.03, .985), (-.2 + i * .08, -.06, .95)], .008, M['white'], 5)
    # outside: bins, stops, car park, flags, a smoking stand
    for i, c in enumerate(((.10, .32, .60), (.55, .12, .08), (.35, .36, .38))):
        B = At(-36.72 - i * .62, 6.62, z, 180)
        B.box('bin', (.56, .46, 1.02), (0, 0, .51), M['galv'], .02)
        B.box('bin_f', (.46, .012, .70), (0, -.232, .42), plain('bin%d' % i, c, .4), .01, solid=False)
        B.box('bin_o', (.34, .02, .14), (0, -.232, .88), M['black'], .02, solid=False)
    for i in range(4):
        x = -48.6 + i * 2.7
        quad('park_l', .10, 2.9, (x, 7.95, G + .072), M['paint'])
        for s in (-.45, .45):
            if i < 3:
                box('stopper', (.60, .14, .11), (x + 1.35 + s * 1.2, 6.95, G + .11), M['conc2'], .01)
                mark(OIL, .9, .9, (x + 1.35, 8.6, G + .074), (0, 0, i * 77))
    van(At(-44.6, 8.0, G + .06, -90), M, (.72, .73, .74))
    van(At(-47.2, 8.1, G + .06, 90), M, (.05, .07, .10))
    sign(At(-50.8, 8.9, G + .1, 200), M, (3,), 2.9, .8)
    for i in range(4):
        P = At(-40.0 + i * 1.0, 7.0, G + .06, 180)
        P.cyl('fl_b', .16, .10, (0, 0, .05), M['white'], seg=16)
        P.tube('fl_p', [(0, 0, 0), (0, 0, 2.35), (.46, 0, 2.35)], .010, M['white'], 5, bez=False)
        c = ((.70, .08, .05), (.75, .45, .04), (.04, .30, .14), (.70, .08, .05))[i]
        V = [(.02 + .44 * a, .05 * math.sin(b * 5 + a * 2 + i), .65 + 1.68 * b) for b in np.linspace(0, 1, 7) for a in (0, .5, 1)]
        P.mesh('flag', V, [(j * 3 + k, j * 3 + k + 1, j * 3 + k + 4, j * 3 + k + 3) for j in range(6) for k in range(2)], plain('flag%d' % (i % 3), c, .85, two=True), None, 60)
    W2 = At(x0 - .16, 0, z, -90)             # the bare sides: units, pipes, meters, streaks
    for u in (-3.0, -1.6, 1.0, 2.4):
        aircon_out(W2, M, u, -.32, .04)
        W2.tube('acp', [(u + .3, -.1, .3), (u + .55, -.03, .5), (u + .55, -.03, 2.6)], .035, M['white'], 6)
    for q, (a, b, yaw, off, ln) in enumerate((((x0 - .162), 0, -90, 0, (-6.1, 4.5)), ((x1 + .162), 0, 90, 0, (-4.5, 6.1)), (0, y0 - .162, 0, 0, (-49.8, -36.2)))):
        grimy(At(a, b, z, yaw), ln[0], ln[1], -.003, h - .02, 0, 700 + q)
    for x in (-49.6, -36.4):
        tube('sh_dp', [(x, y0 - .22, z + h), (x, y0 - .22, z + .1)], .045, M['white'], 8, bez=False)
    Q = At(0, y0 - .18, z)                   # the back: crates, trolleys, boxes
    Q.box('bk_d', (.9, .06, 2.05), (-38.4, .01, 1.03), M['galv'], .01, solid=False)
    Q.box('bk_p', (.34, .22, .62), (-39.6, -.08, 1.35), M['galv'], .01, solid=False)
    for i in range(7):
        model(('plastic_crate_01', 'plastic_crate_02')[i % 2], Q.p(-47.6 + (i // 3) * .72, -.45, .0 + (i % 3) * .30), (0, 0, 3 * i), 1.0, 900, solid=i % 3 == 0)
    for i in range(5):
        model('cardboard_box_01', Q.p(-42.8 + i * .55, -.5 - .1 * (i % 2), 0), (0, 0, 13 * i), 1.0, 800, res=512)
    model('metal_trash_can', Q.p(-44.0, -.5, 0), (0, 0, 0), 1.0, 1200, res=512)
    probe('shop', (-43.5, .8, z + 1.6), (x0, y0, z), (x1, y1, zc))


def park(M):
    """Swings, slide, sand, benches under the trees."""
    x0, x1, y0, y1 = -29.0, -8.0, 19.2, 38.0
    z = G + .05
    box('pk_f', (x1 - x0, y1 - y0, .06), ((x0 + x1) / 2, (y0 + y1) / 2, z - .03), M['dirt'], 0, solid=True, kind='floor', dens=.8)
    box('pk_lawn', (8.0, y1 - y0 - 1, .04), (x0 + 4.4, (y0 + y1) / 2, z + .02), M['lawn'], 0, solid=False)
    grass((x0 + .6, x0 + 8.2, y0 + .6, y1 - .6), 620, M['grass'], 61, z + .03)
    for a, b in (((x0, y0), (-20.0, y0)), ((-17.0, y0), (x1, y0)), ((x0, y0), (x0, y1)), ((x1, y0), (x1, y1)), ((x0, y1), (x1, y1))):
        L = math.hypot(b[0] - a[0], b[1] - a[1])
        r = 0 if a[1] == b[1] else 90
        c = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
        box('pk_k', (L, .16, .28), (*c, z + .10), M['conc2'], 0, (0, 0, r))
        for i in range(int(L / .14)):
            t = (i + .5) / int(L / .14)
            box('pk_b', (.018, .018, .85), (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, z + .66), M['fgreen'], 0, solid=False)
        for w in (.32, 1.08):
            box('pk_r', (L, .035, .035), (*c, z + w), M['fgreen'], 0, (0, 0, r), solid=False)
        block((*c, z + .6), (L, .06, 1.1), 'rail', r, 'park')
    for i in range(3):
        box('pk_post', (.16, .16, .85), (-19.4 + i * .95, y0, z + .42), M['conc2'], .02)
    # swings
    S = At(-12.5, 33.0, z, 0)
    for u in (-1.8, 1.8):
        for s in (-1, 1):
            S.tube('sw_f', [(u, 0, 2.25), (u + (.0), s * .85, 0)], .035, M['paint_y2'], 8, bez=False)
    S.tube('sw_t', [(-1.9, 0, 2.25), (1.9, 0, 2.25)], .04, M['paint_y2'], 8, bez=False)
    for u, sw in ((-.8, .10), (.8, -.14)):
        for q in (-.21, .21):
            S.tube('sw_c', [(u + q, 0, 2.23), (u + q, sw, .50)], .008, M['galv'], 5, bez=False)
        S.box('sw_s', (.46, .17, .035), (u, sw, .48), M['plank'], .005)
    S.block((0, 0, 1.2), (.1, .1, .1), 'metal', 'swing')
    # slide
    D = At(-12.0, 25.0, z, 0)
    D.box('sl_p', (.62, .80, .06), (1.6, 0, 1.75), M['galv'], 0)
    V, Fa, U = [], [], []
    prof = [(1.3, 1.78), (.9, 1.60), (.2, 1.05), (-.5, .55), (-.95, .33), (-1.4, .27), (-1.7, .26)]
    for u, w in prof:
        for v, dz in ((-.27, .16), (-.25, 0), (.25, 0), (.27, .16)):
            V.append((u, v, w + dz))
    for i in range(len(prof) - 1):
        for k in range(3):
            a = i * 4 + k
            Fa.append((a, a + 4, a + 5, a + 1))
    D.mesh('sl_s', V, Fa, M['galv2'], None, 50)
    for (a, wa), (b, wb) in zip(prof, prof[1:]):
        c = D.p((a + b) / 2, 0, (wa + wb) / 2 - .02)
        SOLID.append(dict(c=c, ax=[tuple(Vector((a - b, 0, wa - wb)).normalized()), (0, 1, 0), tuple(Vector((wb - wa, 0, a - b)).normalized())], h=[math.hypot(a - b, wa - wb) / 2, .27, .02], kind='metal', sector='town', name='slide'))
    for q in (-.30, .30):
        D.tube('sl_l', [(2.4, q, 0), (1.92, q, 1.75), (1.92, q, 2.45), (1.3, q, 2.40), (1.3, q, 1.8)], .022, M_['red'], 6, bez=False)
        D.tube('sl_g', [(1.3, q, 0), (1.3, q, 1.75)], .03, M_['red'], 6, bez=False)
    for i in range(6):
        D.box('sl_t', (.10, .60, .03), (2.36 - i * .082, 0, .16 + i * .29), M['galv'], 0, solid=True)
    # sand pit, benches, water, lamp, notice board
    box('sand_f', (3.2, 3.2, .04), (-14.4, 29.0, z + .02), M['gravel_s'], 0, solid=False)
    for a, b, r in ((-14.4, 27.4, 0), (-14.4, 30.6, 0), (-16.0, 29.0, 90), (-12.8, 29.0, 90)):
        box('sand_k', (3.4, .20, .24), (a, b, z + .10), M['conc2'], .02, (0, 0, r))
    for x, y, r in ((-20.8, 22.5, 90), (-20.8, 26.5, 90), (-9.0, 21.5, -90)):
        P = At(x, y, z, r)
        for i in range(4):
            P.box('bn_s', (1.5, .09, .035), (0, -.18 + i * .105, .42), M['plank'], .005, solid=False)
        for i in range(3):
            P.box('bn_b', (1.5, .025, .09), (0, .20 + i * .012, .52 + i * .13), M['plank'], .005, (-8, 0, 0), solid=False)
        for u in (-.6, .6):
            P.box('bn_l', (.06, .42, .40), (u, 0, .20), M['dark'], .01, solid=False)
            P.box('bn_l', (.06, .05, .50), (u, .24, .60), M['dark'], .01, (-8, 0, 0), solid=False)
        P.block((0, 0, .22), (1.5, .45, .44), 'wood', 'bench')
        P.block((0, .22, .6), (1.5, .08, .5), 'wood', 'bench')
    W = At(-17.8, 23.6, z, 0)
    W.box('wt', (.42, .42, .85), (0, 0, .42), M['conc2'], .02)
    W.tube('wt_t', [(0, 0, .85), (0, 0, .95), (0, -.06, .98)], .012, M['galv'], 6)
    W.box('wt_b', (.75, .75, .10), (0, -.35, .05), M['conc2'], .01, solid=False)
    model('street_lamp_01', (-18.6, 30.5, z), (0, 0, 90), 1.0, 3500, solid=False)
    block((-18.6, 30.5, z + 1.5), (.12, .12, 3.0), 'metal', 0, 'lamp')
    bulb('park', (-18.6, 30.5, z + 3.35), 90.0, (1.0, .80, .52), 'key', .15)
    for i, (x, y, h) in enumerate(((-27.0, 21.6, 6.5), (-23.4, 25.6, 5.6), (-27.2, 30.0, 7.2), (-23.0, 35.0, 6.4), (-10.2, 36.0, 5.6), (-9.6, 28.6, 5.0), (-17.0, 36.0, 6.0))):
        tree((x, y, z), h, M, 70 + i, (M['leaf'], M['leafy'], M['leafd'])[i % 3], 1.1, 1.3)
    model('football', (-15.6, 24.2, z), (0, 0, 0), 1.0, 1400, pick=1)
    probe('park', (-16, 27, z + 1.6), (x0, y0, z), (x1, y1, z + 8))


def street(M):
    ps = [(x, 18.25, 0) for x in (40, 12, -16, -44)]
    qs = [(x, 18.25, 0) for x in (-67.5, -96.0, -111)]
    for i, p in enumerate(ps + qs):
        pole(*p[:2], M, 0, True, i in (1, 4), i in (0, 6))
    wires(ps + qs, M)
    for i, p in enumerate(((-52.9, -20, 90), (-52.9, 2, 90), (-52.9, 28, 90), (-52.9, 52, 90))):
        pole(p[0], p[1], M, 90, True, i == 2)
    wires([(-52.9, -20, 90), (-52.9, 2, 90), (-52.9, 28, 90), (-52.9, 52, 90)], M)
    bs = [(x, -7.75, 0) for x in (30, 4, -24, -48)]
    for i, p in enumerate(bs):
        pole(p[0], p[1], M, 0, i % 2 == 1, i == 1)
    wires(bs, M)
    signal(-49.2, 10.6, 90, M)
    signal(-66.6, 17.4, -90, M)
    signal(-62.6, 7.4, 0, M, True)
    signal(-53.4, 20.6, 180, M, True)
    sign(At(-8.4, 10.7, G + .12, 90), M, (0,))
    sign(At(-4.4, 17.3, G + .12, -90), M, (0,))
    sign(At(24.0, 10.7, G + .12, 90), M, (4, 2), 2.7)
    sign(At(-30.0, 17.3, G + .12, -90), M, (4,))
    sign(At(-70.4, 10.7, G + .12, 90), M, (2,))
    sign(At(-30.6, 19.0, G + .12, 0), M, (6,))
    sign(At(-51.6, -7.2, G, 0), M, (1,), 2.4, .7)
    mirror(-51.4, -7.6, 45, M)
    mirror(-9.0, 18.4, 200, M)
    rail(-34, -10, 10.86, M)
    rail(-46, -31, 17.16, M)
    rail(20, 38, 10.86, M)
    rail(-74, -66, 10.86, M)
    for x, y, r, c in ((-32.6, 8.7, 0, (.62, .05, .05)), (-31.5, 8.7, 0, (.80, .81, .82)), (-9.4, 8.6, 0, (.06, .16, .42)), (-69.0, 8.5, 0, (.62, .05, .05)), (-67.9, 8.5, 0, (.06, .16, .42))):
        vending(At(x, y, G + .06, 180), M, c)
    for x, y in ((-32.05, 9.0), (-9.4, 9.0), (-68.45, 8.9)):
        lamp('vend%d' % x, 1.6, .8, (x, y + .25, G + 1.35), (x, y + 1.5, G + 1.1), 9.0, (.92, .97, 1.0), 'key')
    model('korean_public_payphone_01', (-30.2, 8.75, G + .95), (0, 0, 180), 1.0, 3500, solid=False)
    At(-30.2, 8.95, G + .06, 180).box('ph_p', (.12, .12, .95), (0, -.05, .47), M['galv'], .01)
    # refuse corner by the car park
    A = At(-12.4, 8.7, G + .06, 180)
    A.box('rf_b', (2.2, .08, 1.0), (0, .55, .5), M['block'])
    for u in (-1.1, 1.1):
        A.box('rf_b', (.08, 1.1, 1.0), (u, 0, .5), M['block'])
    for i, (u, v) in enumerate(((-.65, .15), (-.1, .22), (.48, .10), (.15, -.18))):
        model('trashbag', A.p(u, v, .0), (0, 0, 70 * i), .85, 900)
    model('cardboard_box_01', A.p(.75, -.15, 0), (0, 0, 20), .9, 900, res=512)
    # car park between the house and the shop
    box('cp_f', (19.0, 14.8, .02), (-20.4, 1.2, G + .07), M['asph2'], 0, solid=False)
    cars = [(-26.2, 1.0, 'cover'), (-23.4, 1.0, (.10, .14, .20)), (-20.6, 1.0, None), (-17.8, 1.0, (.70, .70, .69)), (-15.0, 1.0, 'cover'), (-26.2, -4.6, (.42, .05, .05)), (-20.6, -4.6, 'cover'), (-17.8, -4.6, (.80, .80, .78))]
    for i in range(7):
        x = -27.6 + i * 2.8
        for y in (1.0, -4.6):
            quad('cp_l', .10, 4.4, (x, y, G + .083), M['paint'])
    for x, y, c in cars:
        for s in (-.62, .62):
            box('stopper', (.55, .13, .11), (x + s, y - 1.95, G + .14), M['conc2'], 0)
        if c == 'cover':
            model('covered_car', (x, y, G + .08), (0, 0, 0 if y > 0 else 180), 1.0, 3000)
        elif c:
            van(At(x, y, G + .08, 90 if y > 0 else -90), M, c)
    box('cp_w', (19.2, .14, 1.0), (-20.4, -7.3, G + .55), M['block'], 0)
    sign(At(-11.6, 8.95, G + .1, 180), M, (3,), 2.2)
    for x, y in ((-30.0, -2.0), (-30.6, 4.0)):
        tree((x, y, G), 5.4, M, int(-x), M['leafy'], 1.0)
    hedge((-30.6, -6.6), (-30.6, 7.4), 1.0, .6, M['leaf'], 45)
    # wild plants along kerbs and walls
    r = random.Random(8)
    for i in range(46):
        x = r.uniform(-110, 40)
        y = r.choice((9.5, 18.5, 10.92, 17.08))
        if -66 < x < -51:
            continue
        grass((x, x + r.uniform(.1, .6), y - .05, y + .05), r.randint(1, 3), M['grass'], 900 + i, G + .10)
    for i in range(9):
        model('weed_plant_02', (r.uniform(-108, 40), 18.52, G + .12), (0, 0, r.uniform(0, 360)), 1.4, 900, pick=i % 5, solid=False)
    for x, y, r_ in ((2.0, 18.9, 0), (24.0, 18.9, 0), (-37.0, 18.9, 0)):
        for i in range(3):
            model('planter_pot_clay', (x + i * .42, y - .05, G + .10), (0, 0, i * 50), 1.0 - .12 * i, 500)
            bush((x + i * .42, y - .05, G + .36), .42, (M['leaf'], M['leafy'], M['leafd'])[i], 500 + i + int(x), 26)


def works(M):
    """Where the streets end, the road is being dug up."""
    for x, y, r, w in ((45.0, 14, 90, 9.0), (-111.0, 14, 90, 9.0), (-58, 61, 0, 9.4), (-58, -47, 0, 9.4), (41.0, -10, 90, 4.4)):
        A = At(x, y, G, r)
        n = int(w / 1.6)
        for i in range(n):
            u = -w / 2 + (i + .5) * w / n
            A.box('wk_b', (1.45, .05, .30), (u, 0, .85), M['signs_h2'], 0, solid=False)
            A.box('wk_b', (1.45, .05, .16), (u, 0, .45), M['signs_h2'], 0, solid=False)
            for s in (-.6, .6):
                A.tube('wk_l', [(u + s, -.28, 0), (u + s, 0, 1.05), (u + s, .28, 0)], .018, M['paint_y2'], 6, bez=False)
            A.box('wk_c', (.10, .10, .16), (u, 0, 1.14), M['beacon'], .02, solid=False)
        A.block((0, 0, 1.0), (w + 2.0, .3, 2.4), 'rail', 'works')
        for i in range(4):
            u = -w / 2 + 1 + i * (w - 2) / 3
            lathe('cone', [(.0, .70), (.035, .70), (.15, .05), (.0, .05)], A.p(u, -.9 if r in (0,) else .9 * (1 if x > 0 else -1) * -1, 0), M_['orange'], 14, 60)
        model('concrete_road_barrier', A.p(0, .9, 0), (0, 0, r), 1.0, 1200)


def skyline(M):
    """Everything beyond the blocks one can walk in."""
    r = random.Random(77)
    # the ground of the far blocks: lanes, yards, car parks, vegetable plots
    gm = [own('asphcrack', tag='_far', size=3), own('gravgrey', tag='_far', size=2), own('weeddirt', tag='_far', size=3), own('drygrass', tag='_far', size=3), M['conc2'], own('clover', tag='_far', size=3), own('gravsoil', tag='_far', size=3)]
    for i in range(-9, 9):
        for j in range(-8, 9):
            x, y = -30 + i * 24, 8 + j * 20
            if -124 < x - 12 and x + 12 < 58 and -58 < y - 10 and y + 10 < 72:
                continue
            quad('lot_f', 21.5, 17.0, (x, y, G - .17), gm[r.randrange(7)], (0, 0, 0), dens=.08)
    quad('lanes', 470, 380, (-30, 8, G - .19), M['asph2'], dens=.03)
    spots = []
    walls = [M['clad'], M['cladw'], M['cream'], M['sage'], M['grey'], M['tileg']] + [own(n, tag='_far') for n in ('plasterbeige', 'yakisugi', 'plasterw2', 'plankbrown', 'plasterg', 'brickorange', 'clapwhite2', 'earthwall', 'concsmooth')]
    roofs = [M['roofd'], own('kawara'), M['roofr'], M['roofb'], own('kawara'), own('slateroof', tag='_far')]
    k = 0
    for i in range(-9, 9):
        for j in range(-8, 9):
            for sx, sy in ((-5.2, -4.0), (5.4, 4.2)):
                x, y = -30 + i * 24 + sx + r.uniform(-1, 1), 8 + j * 20 + sy + r.uniform(-1, 1)
                if (-120 < x < 53 and -53 < y < 68) or (abs(y - 14) < 9 and (x > 40 or x < -110)) or (abs(x + 58) < 9) or (abs(y + 10) < 7 and x > 40) or r.random() < .16:
                    continue
                far = max(abs(x + 30) - 90, abs(y - 8) - 62) > 45
                A = At(x, y, G - .1, r.choice((0, 90, 180, 270)))
                w, d, h = r.uniform(7.5, 10.5), r.uniform(6, 8.5), r.choice((5.4, 5.7, 5.5, 3.4))
                A.box('fh', (w, d, h), (0, 0, h / 2), walls[k * 7 % 15], solid=False, dens=.2)
                gable(A, 'fh_r', w, d, h, 1.4, .4, roofs[(k * 5) % 6], walls[k * 7 % 15], 'u' if k % 3 else 'v')
                V, Fa, U = [], [], []
                for s in (-1, 1):
                    for q in (-.25, .25):
                        for lv in ((1.5, 4.2) if h > 4 else (1.5,)):
                            a, b, c, e = q * w - .8 * -s * -1, q * w + .8 * -s * -1, s * (d / 2 + .02), len(V)
                            a, b = (q * w - .8, q * w + .8) if s < 0 else (q * w + .8, q * w - .8)
                            V += [(a, c, lv - .6), (b, c, lv - .6), (b, c, lv + .6), (a, c, lv + .6)]
                            Fa.append((e, e + 1, e + 2, e + 3))
                            g = cell_uv(r.choice(HOMES))
                            U += [(g[0], g[1]), (g[2], g[1]), (g[2], g[3]), (g[0], g[3])]
                A.mesh('fh_w', V, Fa, M['win'], U)
                if not far:
                    for q in range(3):
                        spots.append((x + r.uniform(-9, 9), y + r.uniform(-7, 7)))
                k += 1
    V2, F2, U2 = [], [], []
    for x, y in spots:                        # garden trees as few, larger twigs
        s = r.uniform(1.0, 2.6)
        for _ in range(26):
            leaves(V2, F2, U2, (x + r.gauss(0, .35) * s, y + r.gauss(0, .35) * s, G + s * r.uniform(.3, 1.2)), .55 * s ** .5, r, .7)
    mesh('far_tree', V2, F2, M['leafd'], U2, nolm=True)
    # blocks of flats: some near, the rest on the horizon
    n = 0
    for i in range(400):
        a, d = r.uniform(0, 6.283), 105 + 300 * r.random()
        x, y = -30 + math.cos(a) * d * 1.2, 8 + math.sin(a) * d
        if (-128 < x < 66 and -66 < y < 80) or abs(x + 58) < 18 or abs(y - 14) < 16 or any(math.hypot(x - p, y - q) < 34 for p, q in SKY):
            continue
        SKY.append((x, y))
        mansion(M, x, y, r.choice((0, 0, 90, -90, 180, 12, -15)), r.choice((5, 7, 8, 10, 12, 14)), r.choice((5, 6, 8, 9)), 900 + i, False)
        n += 1
        if n >= 34:
            break
    # hills on the horizon
    n = 72
    V, Fa = [], []
    hill = plain('tn_hill', (.16, .22, .20), .95)
    for i in range(n):
        a = i / n * 6.283
        R = 900
        h = 40 + 34 * math.sin(a * 3 + 1) + 22 * math.sin(a * 7 + 2) + 12 * math.sin(a * 15)
        V += [(-30 + math.cos(a) * R, math.sin(a) * R, G - 2), (-30 + math.cos(a) * (R + 90), math.sin(a) * (R + 90), G + max(6, h))]
    for i in range(n):
        j = (i + 1) % n
        Fa.append((j * 2, i * 2, i * 2 + 1, j * 2 + 1))
    mesh('hills', V, Fa, hill, None, None, dens=.02)
    mast(M, 85, 120)


def mast(M, x, y):
    """A radio mast, red and white, seen from everywhere."""
    for i in range(12):
        a, b = 3.2 * (1 - i / 13), 3.2 * (1 - (i + 1) / 13)
        m = M_['red'] if i % 2 else M['white']
        for s in range(4):
            g = s * math.pi / 2 + .785
            tube('mast', [(x + math.cos(g) * a, y + math.sin(g) * a, G + i * 4), (x + math.cos(g) * b, y + math.sin(g) * b, G + i * 4 + 4)], .10, m, 4, bez=False)
            g2 = g + math.pi / 2
            tube('mast', [(x + math.cos(g) * a, y + math.sin(g) * a, G + i * 4), (x + math.cos(g2) * b, y + math.sin(g2) * b, G + i * 4 + 4)], .05, m, 4, bez=False)
    cyl('mast_l', .3, .5, (x, y, G + 48.4), M['beacon'], seg=10)


def shutters(M):
    """The old shopping street west of the crossing: closed shutters, awnings, three shops still open."""
    x = -65.0
    z = G + .06
    cols = ['plasterbeige', 'plankdarkv', 'mosaicslate', 'plasterflake', 'brickleak', 'peelcream']
    shut = ['corrh', 'galvanised', 'corrhrust']
    for i in range(6):
        w = (5.6, 6.4, 5.2, 7.0, 6.0, 6.4)[i]
        A = At(x - w / 2, 8.35, z, 180)
        h = (6.2, 6.8, 5.8, 9.0, 6.4, 6.0)[i]
        wm = own(cols[i])
        if i == 3:
            openfront(A, M, w, h, wm, own('plasterstain'), own('concyellow'), 1)
            greengrocer(A, M, w)
        elif i == 4:
            openfront(A, M, w, h, wm, own('plasterw'), own('floorboards'), 2)
            buildershop(A, M, w, 3.4)
        elif i == 1:
            openfront(A, M, w, h, wm, own('damask'), own('parquetbroken'), 3, 2.2)
            curioshop(A, M, w)
        else:
            A.box('ss', (w - .06, 9.0, h), (0, 4.5, h / 2), wm)
            for k in range(2):
                u = (k - .5) * (w / 2)
                shutter(A, u, w / 2 - .26, 2.5, own(shut[(i + k) % 3], tag='_sh', size=1.0, tint=((.95, 1.0, 1.02), (1.05, 1.0, .9))[k]), M)
                leak(w / 2 - .5, 1.6, A.p(u, -.04, 2.45), A.yaw, True, i + k)
                foot(A.p(u - w / 4 + .15, -.042)[:2], A.p(u + w / 4 - .15, -.042)[:2], .6, G + .07, False, .003, i)
        A.box('ss_p', (w, .16, .5), (0, -.05, h - .1), M['conc2'], solid=False)
        c = ((.45, .06, .05), (.05, .25, .20), (.70, .52, .10), (.05, .18, .40), (.42, .20, .08), (.12, .36, .18))[i]
        aw = plain('awn%d' % i, c, .8, two=True)
        n = 12                                   # striped canvas hanging in small bays
        V, Fa = [], []
        for k in range(n + 1):
            u = -w / 2 + .1 + k * (w - .2) / n
            V += [(u, 0, 3.15), (u, -1.05, 2.72 - .02 * (k % 2)), (u, -1.06, 2.52)]
        Fa = [q for k in range(n) for q in ((k * 3, k * 3 + 1, k * 3 + 4, k * 3 + 3), (k * 3 + 1, k * 3 + 2, k * 3 + 5, k * 3 + 4))]
        wh = plain('awn_w', (.72, .69, .62), .8, two=True)
        ob = A.mesh('ss_aw', V, [f for j, f in enumerate(Fa) if (j // 2) % 2], aw, None, 60)
        A.mesh('ss_aw', V, [f for j, f in enumerate(Fa) if not (j // 2) % 2], wh, None, 60)
        A.box('ss_sg', (w - .5, .12, .62), (0, -.06, 3.62), M['white'] if i % 2 else own('boardold', tag='_g'), solid=False)
        plate(A, M, (0, 1, 2, 3, 5, 7)[i], .52, 0, -.125, 3.62)
        for k in (-1, 1):
            win(A, M, k * w * .25, 0, 4.95, 1.5, 1.15)
            if h > 8:
                win(A, M, k * w * .25, 0, 7.5, 1.5, 1.15)
        aircon_out(A, M, w * .02, -.22, 4.0)
        A.tube('ss_dp', [(w / 2 - .08, -.10, h), (w / 2 - .08, -.10, .1)], .045, own('galvrust', tag='_p'), 7, bez=False)
        grimy(A, -w / 2 + .2, w / 2 - .2, -.004, h - .4, 3.9, 500 + i, n=9, moss=False)
        for k in range(3):                       # the street's paper lamps
            u = -w / 2 + (k + .5) * w / 3
            lathe('lan', [(.05, .30), (.12, .26), (.15, .15), (.12, .04), (.05, 0)], A.p(u, -1.25, 2.95), glow('tn_lantern', (1.0, .50, .22), 1.6, 'key'), 14, 70)
        x -= w + .05
    A = At(-64.98, 4.0, z, 90)                   # the bare flank by the crossing: layers of posters
    for i, u in enumerate((-2.2, -.3, 1.6)):
        A.quad('post_w', 1.7, 1.7, (u, -.02, 1.35 + .1 * (i % 2)), own('posters'), (90, 0, 0), uv=(0, 0, 1.6, 1.6))


def shutter(A, u, w, h, m, M, v=0.0):
    A.box('shut', (w, .04, h), (u, v - .015, h / 2), m, solid=False)
    for s in (-1, 1):
        A.box('shut_r', (.07, .09, h), (u + s * w / 2, v - .03, h / 2), M['galv'], solid=False)
    A.box('shut_b', (w + .1, .30, .30), (u, v - .10, h + .15), M['galv'], solid=False)


# ------------------------------------------------------------------------------------------------ the works
def yard(M):
    """The eraser works from outside: hall with saw-tooth roof, office, chimney, tanks, dock, gate."""
    H_ = HALL
    x0, x1, y0, y1, z, h = H_['x0'], H_['x1'], H_['y0'], H_['y1'], H_['z'], H_['h']
    t = z + h
    g, d, dk = H_['gate'], H_['door'], H_['dock']
    box('hall_f', (x1 - x0 + .5, y1 - y0 + .5, .30), ((x0 + x1) / 2, (y0 + y1) / 2, z - .16), M['conc2'], 0, solid=False)
    hs = [(g[0] - x0, g[1] - x0, z, z + g[2]), (d[0] - x0, d[1] - x0, z, z + d[2])] + [(a, a + 2.4, z + 2.4, z + 4.2) for a in (1.4, 4.6, 7.8, 20.0, 23.2)]
    wall('hall_s', (x0, y0 - .06), (x1, y0 - .06), z - .15, t, .12, M['corrg'], M['corrg'], hs, dens=.7)
    es = [(dk[0] - y0, dk[1] - y0, z + dk[2] - .95, z + dk[3] - .4)] + [(a, a + 2.4, z + 2.6, z + 4.2) for a in (1.6, 13.0, 16.4)]
    wall('hall_e', (x1 + .06, y0), (x1 + .06, y1), z - .15, t, .12, M['corrg'], M['corrg'], es)
    wall('hall_n', (x1, y1 + .06), (x0, y1 + .06), z - .15, t, .12, M['corrg'], M['corrr'])
    wall('hall_w', (x0 - .06, y1), (x0 - .06, y0), z - .15, t, .12, M['corrg'], M['corrr'], [(a, a + 2.4, z + 2.6, z + 4.2) for a in (2.0, 8.0, 14.0)])
    A = At(x0, y0 - .12, z)
    for a in (1.4, 4.6, 7.8, 20.0, 23.2):
        steelwin(A, M, a + 1.2, 0, 3.3, 2.4, 1.8)
    E = At(x1 + .12, y0, z, 90)
    for a in (1.6, 13.0, 16.4):
        steelwin(E, M, a + 1.2, 0, 3.4, 2.4, 1.6)
    Wt = At(x0 - .12, y1, z, -90)
    for a in (2.0, 8.0, 14.0):
        steelwin(Wt, M, a + 1.2, 0, 3.4, 2.4, 1.6)
    # saw-tooth roof: four teeth, glass to the north
    n, w = 4, (y1 - y0 + .24) / 4
    for i in range(n):
        a, b = y0 - .12 + i * w, y0 - .12 + (i + 1) * w
        r = 2.0
        X0, X1 = x0 - .25, x1 + .25
        sl = math.hypot(w, r)
        mesh('saw', [(X0, a, t), (X1, a, t), (X1, b, t + r), (X0, b, t + r)], [(0, 1, 2, 3)], M['corr'], [(0, 0), (X1 - X0, 0), (X1 - X0, sl), (0, sl)])
        for s, x in ((-1, X0 + .13), (1, X1 - .13)):
            p = [(x, a, t), (x, b, t), (x, b, t + r)]
            mesh('saw_e', p if s > 0 else [p[1], p[0], p[2]], [(0, 1, 2)], M['corrg'], [(0, 0), (w, 0), (w, r)] if s > 0 else [(w, 0), (0, 0), (w, r)])
        for k in range(14):
            u = x0 + (k + .5) * (x1 - x0) / 14
            quad('saw_g', (x1 - x0) / 14 - .08, r - .25, (u, b + .012, t + r / 2 - .02), M['roofglass'], (90, 0, 180))
            box('saw_m', (.08, .06, r), (x0 + k * (x1 - x0) / 14, b + .01, t + r / 2), M['galv'], 0, solid=False)
        box('saw_c', (X1 - X0, .20, .10), ((X0 + X1) / 2, b, t + r + .03), M['galv'], 0, solid=False)
        box('saw_v', (X1 - X0, .22, .12), ((X0 + X1) / 2, a + .02, t + .03), M['galv'], 0, solid=False)
        block(((x0 + x1) / 2, (a + b) / 2, t + r / 2), (x1 - x0, w, r), 'metal', 0, 'saw')
    for x in (-101, -96, -80.5):
        A.cyl('vent', .32, .9, (x - x0, 2.5, h + 1.3), M['galv'], seg=16, bevel=.03)
        A.cyl('vent_t', .46, .30, (x - x0, 2.5, h + 1.9), M['galv'], seg=16, bevel=.05)
    # sign with an eraser, lamps, canopy over the gate, gutters
    S = At((g[0] + g[1]) / 2, y0 - .14, z)
    S.box('big', (5.4, .12, 2.0), (6.6 - 6.6, -.05, 4.35), M['white'], .01, solid=False)
    S.quad('big_p', 5.2, 1.85, (0, -.115, 4.35), M['signs_c'], uv=(.262, .14, .488, .40))
    for u in (-2.0, 0, 2.0):
        S.tube('big_l', [(u, 0, 5.45), (u, -.7, 5.55), (u, -.8, 5.40)], .02, M['galv'], 6)
        S.box('big_h', (.24, .14, .08), (u, -.80, 5.36), M['led'], .01, solid=False)
    lamp('works_sign', 4.5, .1, S.p(0, -.80, 5.30), S.p(0, 0, 4.2), 60, (.95, .97, 1.0), 'key', False)
    S.box('can', (5.2, 1.5, .10), (0, -.75, 3.32), M['corr'], 0, solid=False)
    lamp('works_gate', 2.4, .2, S.p(0, -.7, 3.2), S.p(0, -.9, 0), 40, (.95, .97, 1.0), 'key')
    S.box('can_l', (2.4, .2, .05), (0, -.7, 3.24), M['led'], 0, solid=False)
    for s in (g[0], g[1]):
        box('gate_p', (.14, .22, g[2]), (s + (-.07 if s == g[0] else .07), y0 - .10, z + g[2] / 2), M['galv'], 0)
        for k in range(5):
            box('gate_h', (.145, .225, .16), (s + (-.07 if s == g[0] else .07), y0 - .10, z + .12 + k * .32), M['paint_y2'] if k % 2 else M['black'], 0, solid=False)
    # office
    ox, oy = -69.0, 37.5
    O = At(ox, oy, G + .10)
    O.box('of', (9.0, 11.0, 6.4), (0, 0, 3.2), M['cladw'])
    O.box('of_t', (9.3, 11.3, .4), (0, 0, 6.55), M['conc2'], solid=False)
    O.box('of_b', (9.04, 11.04, .8), (0, 0, .45), M['tile'], solid=False)
    for lv in (1.6, 4.8):
        for u in (-3.0, 0, 3.0):
            if not (lv < 2 and u == 0):
                win(O, M, u, -5.5, lv, 2.2, 1.2)
        for v in (-3.4, 0, 3.4):
            win(O, M, 4.5, v, lv, 2.2, 1.2, 90)
            win(O, M, -4.5, v, lv, 2.2, 1.2, -90)
    O.box('of_d', (1.8, .06, 2.2), (0, -5.52, 1.1), M['glassd'], solid=False)
    O.box('of_c', (3.0, 1.4, .14), (0, -6.2, 2.7), M['conc2'], solid=False)
    # chimney and tanks
    cyl('chim', .95, 22, (-100.5, 55.6, G + 11), M['conc2'], seg=24, r2=.62, solid=True, bevel=0)
    for i in range(3):
        cyl('chim_r', .80 - .06 * i, .7, (-100.5, 55.6, G + 15.5 + i * 2.6), M_['red'], seg=24, bevel=0)
    for i, (x, r, h_) in enumerate(((-82.0, 1.5, 6.2), (-86.2, 1.5, 6.2), (-91.0, 1.9, 4.4))):
        cyl('tank', r, h_, (x, 55.4, G + .5 + h_ / 2), M['galv'], seg=28, bevel=.10, solid=True)
        cyl('tank_c', r * .6, .5, (x, 55.4, G + .6 + h_), M['galv'], seg=24, bevel=.1)
        for k in range(3):
            tube('tank_h', [(x + (r + .02) * math.cos(a), 55.4 + (r + .02) * math.sin(a), G + 1.2 + k * 1.6) for a in np.linspace(0, 6.283, 21)[:-1]], .03, M['galv'], 5, cyclic=True, bez=False)
        tube('tank_p', [(x, 55.4 - r - .2, G + .8), (x, 55.4 - r - .2, G + h_ - .2), (x, 52.0, G + h_ - .2), (x, 51.2, G + h_ - .2)], .09, M_['pipey'] if i else M['galv'], 8, bez=False)
    # dock with the lorry
    dy = (dk[0] + dk[1]) / 2
    box('dock', (3.2, 5.0, dk[2]), (x1 + 1.72, dy, z - .15 + dk[2] / 2 + .05), M['conc2'], .02, kind='floor')
    for k in range(6):
        box('dock_h', (.06, .42, .20), (x1 + 3.33, dy - 2.1 + k * .84, z + dk[2] - .18), M['paint_y2'] if k % 2 else M['black'], 0, solid=False)
    for i in range(4):
        box('dock_s', (1.0, .28, .24 * (4 - i)), (x1 + 1.0, dk[0] - .64 - .28 * i, z - .15 + .12 * (4 - i)), M['conc2'], 0, kind='floor')
    box('dock_r', (4.6, 5.6, .10), (x1 + 2.3, dy, z + dk[3] + .4), M['corr'], 0)
    truck(At(x1 + 6.6, dy, G + .06, 180), M)
    for i in range(3):
        model('cardboard_box_01', (x1 + .7 + .5 * i, dk[1] + .1 - .3 * i, z + dk[2] - .08), (0, 0, 20 * i), 1.0, 800)
    model('hand_truck', (x1 + 2.7, dk[1] - .5, z + dk[2] - .10), (0, 0, 60), 1.0, 1800)
    # yard: gate, booth, fence, bicycle roof, drums, pallets, lines
    fence(M, (-111.8, 18.7), (-85.4, 18.7))
    fence(M, (-74.6, 18.7), (-63.8, 18.7))
    fence(M, (-63.8, 18.7), (-63.8, 61.5))
    fence(M, (-111.8, 18.7), (-111.8, 61.5))
    fence(M, (-111.8, 61.5), (-63.8, 61.5))
    for x in (-85.2, -74.8):
        box('gp', (.55, .55, 2.1), (x, 18.75, G + 1.05), M['tile'], .02)
        box('gp_c', (.65, .65, .10), (x, 18.75, G + 2.14), M['conc2'], .01, solid=False)
    quad('gp_s', .42, .42, (-85.2, 18.47, G + 1.45), M['signs_c'], (90, 0, 0), uv=(.25, 0, .5, .5))
    for x0_, x1_ in ((-95.4, -85.6),):         # the sliding gate, pushed aside
        for i in range(34):
            box('sg_b', (.025, .025, 1.4), (x0_ + .1 + i * .29, 19.05, G + .85), M['galv'], 0, solid=False)
        for w_ in (.18, .9, 1.55):
            box('sg_r', (x1_ - x0_, .05, .06), ((x0_ + x1_) / 2, 19.05, G + w_), M['galv'], 0, solid=False)
        block(((x0_ + x1_) / 2, 19.05, G + .8), (x1_ - x0_, .08, 1.6), 'metal', 0, 'gate')
    box('sg_tr', (21.0, .10, .02), (-85.0, 19.05, G + .07), M['galv'], 0, solid=False)
    B = At(-72.6, 21.0, G + .08)
    B.box('gb', (2.2, 1.9, .95), (0, 0, .48), M['clad'])
    B.box('gb_r', (2.7, 2.4, .16), (0, 0, 2.55), M['galv'], solid=False)
    for u in (-1.05, 1.05):
        for v in (-.9, .9):
            B.box('gb_p', (.08, .08, 2.5), (u, v, 1.25), M['alu'], solid=False)
    for a, b_, r in (((-1.05, -.93), (1.05, -.93), 0), ((-1.05, .93), (1.05, .93), 0)):
        B.box('gb_g', (2.0, .02, 1.45), (0, a[1], 1.72), M['glass'], solid=False)
    for u in (-1.08, 1.08):
        B.box('gb_g', (.02, 1.7, 1.45), (u, 0, 1.72), M['glass'], solid=False)
    B.block((0, 0, 1.6), (2.2, 1.9, 2.0), 'glass', 'booth')
    B.box('gb_l', (1.2, .12, .04), (0, 0, 2.44), M['shopl'], solid=False)
    bulb('booth', B.p(0, 0, 2.3), 12, (1, .95, .85), 'key', .1, False)
    for i in range(5):
        quad('yd_l', .10, 4.6, (-83.0 + i * 2.6, 27.6, G + .068), M['paint'])
    van(At(-81.7, 27.6, G + .06, 90), M, (.80, .80, .78))
    model('covered_car', (-76.5, 27.6, G + .06), (0, 0, 0), 1.0, 3000)
    for i, (x, y) in enumerate(((-106.0, 34.0), (-106.6, 34.8), (-106.1, 35.6), (-107.0, 36.3), (-106.2, 36.9))):
        model(('Barrel_01', 'barrel_03', 'Barrel_02')[i % 3], (x, y, G + .06), (0, 0, 47 * i), 1.0, 900)
    for i in range(5):
        pallet(At(-107.0, 41.0 + (i // 4) * 1.5, G + .06 + (i % 4) * .15, 4 * i), M)
    model('wooden_crate_01', (-107.0, 43.6, G + .06), (0, 0, 20), 1.3, 900, pick=0)
    model('portable_generator', (-105.6, 46.8, G + .06), (0, 0, -90), 1.0, 2500)
    model('old_tyre', (-108.6, 48.5, G + .06), (0, 0, 0), 1.0, 700)
    model('utility_box_02', (-75.0, 32.4, G + .06), (0, 0, 90), 1.2, 1200)
    for x in (-104.2, -98.0, -84.0):
        model('security_light', (x if x > -104 else -103.0, y0 - .3, z + 4.7), (0, 0, 180), .8, 900, solid=False)
    lamp('yard1', .4, .4, (-97.0, y0 - .6, z + 4.6), (-96.0, 24.0, G), 90, (.95, .97, 1.0), 'key')
    lamp('yard2', .4, .4, (-81.0, y0 - .6, z + 4.6), (-80.0, 24.0, G), 90, (.95, .97, 1.0), 'key')
    for i in range(4):
        tree((-110.2, 23.0 + i * 8.4, G), 5.8 + i % 2, M, 120 + i, M['leafd'], .9)
    hedge((-84.6, 20.0), (-76.2, 20.0), .8, .5, M['leaf'], 46) if False else None
    tube('yp', [(x1 + .4, 44, z + 4.8), (x1 + .4, 50, z + 4.8), (-74.4, 50, z + 4.8), (-74.4, 43, z + 4.8)], .11, M_['pipey'], 8, bez=False)
    tube('yp', [(x1 + .4, 44, z + 5.15), (x1 + .4, 50.4, z + 5.15), (-74.0, 50.4, z + 5.15), (-74.0, 43, z + 5.15)], .08, M['galv'], 8, bez=False)
    probe('yard', (-85, 25, G + 1.8), (-111, 18.7, G), (-64, 31, G + 9))


def steelwin(A, M, u, v, w, sx, sz):
    """Factory window: small panes in steel bars, open to the inside, a sill with rust below it."""
    for i in range(7):
        A.box('sw', (.024 if i % 3 else .045, .05, sz), (u - sx / 2 + i * sx / 6, v + .02, w), M['fgreen'], solid=False)
    for i in range(5):
        A.box('sw', (sx, .045, .022 if i % 4 else .045), (u, v + .02, w - sz / 2 + i * sz / 4), M['fgreen'], solid=False)
    A.box('sw_g', (sx, .008, sz), (u, v + .03, w), M['glasso'], solid=False)
    A.box('sw_s', (sx + .16, .16, .035), (u, v - .03, w - sz / 2 - .03), M['galv'], solid=False)
    A.block((u, v + .06, w), (sx, .08, sz), 'glass', 'steelwin')
    r = random.Random(int(u * 31 + A.yaw))
    for i in range(4):
        leak(r.uniform(.12, .4), r.uniform(.6, 1.9), A.p(u + r.uniform(-.5, .5) * sx, v - .002, w - sz / 2 - .05), A.yaw, r.random() < .6, i)


def pallet(A, M):
    for v in (-.5, 0, .5):
        A.box('pal', (1.1, .10, .09), (0, v, .065), M['plank'], solid=False)
    for i in range(7):
        A.box('pal', (.11, 1.1, .02), (-.5 + i * .1667, 0, .12), M['plank'], solid=False)
        if i % 3 == 0:
            A.box('pal', (.11, 1.1, .02), (-.5 + i * .1667, 0, .01), M['plank'], solid=False)
    A.block((0, 0, .07), (1.1, 1.1, .14), 'wood', 'pallet')


def fence(M, a, b, h=2.0):
    L = math.hypot(b[0] - a[0], b[1] - a[1])
    yaw = math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))
    A = At(a[0], a[1], G, yaw)
    A.box('fn_k', (L, .16, .30), (L / 2, 0, .12), M['conc2'], solid=False)
    n = max(1, round(L / 2.4))
    for i in range(n + 1):
        A.cyl('fn_p', .03, h, (L * i / n, 0, .15 + h / 2), M['galv'], seg=8)
    for w in (.35, h + .1):
        A.box('fn_r', (L, .03, .03), (L / 2, 0, w), M['galv'], solid=False)
    A.quad('fn_m', L, h - .28, (L / 2, 0, .30 + h / 2 - .05), M['mesh'])
    A.block((L / 2, 0, h / 2), (L, .06, h + .4), 'metal', 'fence')


def houses(M):
    rn = [('clad', 'tile', 'kawara'), ('plasterbeige', 'yakisugi', 'kawara'), ('sage', 'cladw', 'roofd'), ('plasterw2', 'slatetile', 'roofd'), ('grey', 'plasterw', 'roofb'), ('tileg', None, 'roofr'), ('clad', 'brickorange', 'roofb'), ('earthwall', 'plankdarkv', 'kawara'),
          ('plasterrough', None, 'rooftile_red'), ('sage', 'tile', 'roofb'), ('yakisugi', 'plasterw2', 'kawara'), ('cladw', 'granite', 'roofd'), ('clapwhite2', 'brickmaroon', 'roofd'), ('plankbrown', 'plasterw', 'kawara'), ('plasterg', 'mosaicslate', 'roofd'), ('cream', 'limebrick', 'roofr'),
          ('concsmooth', 'deck', 'roofd'), ('pebbledash', 'plankgreyv', 'roofb'), ('plasterflake', 'boardold', 'kawara')]
    P = []
    # north of street A: x of the middle, width, car
    for i, (x, w, c) in enumerate(((-47.0, 7.6, 'cover'), (-36.2, 8.0, None), (-1.2, 7.8, (.10, .20, .16)), (9.8, 8.2, 'cover'), (20.6, 7.6, None), (31.6, 8.4, (.78, .78, .76)), (41.4, 7.4, None))):
        P.append((x, 26.6, 0, w, 7.0, c, i, (1.25, 4.1, 1.35, 1.6)))
    # a second row behind them
    for i, (x, w) in enumerate(((-46.0, 8.0), (-35.0, 7.6), (-2.0, 8.0), (10.0, 7.6), (22.0, 8.2), (34.0, 7.8))):
        P.append((x, 44.0, 180 if i % 2 else 0, w, 7.2, None, 20 + i, (1.4, 2.6, 1.4, 1.8)))
    # south of the back street, seen from the balcony
    for i, (x, w, c) in enumerate(((-46.6, 7.8, None), (-35.6, 7.6, (.55, .07, .06)), (-24.8, 8.2, None), (-14.0, 7.6, 'cover'), (-3.2, 8.0, None), (7.6, 7.6, (.12, .18, .30)), (18.6, 8.4, None), (29.8, 7.6, 'cover'))):
        P.append((x, -19.8, 180, w, 7.0, c, 40 + i, (1.3, 4.1, 1.4, 1.5)))
    for x, y, yaw, w, d, c, s, lot in P:
        a, b, r = rn[(s * 7) % len(rn)]
        house(M, x, y, yaw, w, d, pick_(M, a), pick_(M, b), pick_(M, r), s, 'u' if s % 3 else 'v', lot, c)


def cell_uv(c, e=.002):
    return ((c % 4) / 4 + e, 1 - (c // 4 + 1) / 4 + e, (c % 4 + 1) / 4 - e, 1 - (c // 4) / 4 - e)


def grimy(A, u0, u1, v, top, z, seed, rot=0, n=None, moss=True, h=.7):
    """Rain and splash on a wall from u0 to u1 that looks to -v (turned by rot about the frame's origin)."""
    r = random.Random(seed)
    a = math.radians(rot)
    P = lambda x, y, q: A.p(x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a), q)
    for i in range(n if n is not None else int(abs(u1 - u0) * .8)):
        w = r.uniform(.2, .9)
        leak(w, min(top - z - .1, r.uniform(.8, 2.6)), P(r.uniform(u0 + w / 2, u1 - w / 2), v, top), A.yaw + rot, r.random() < .12, r.randrange(8))
    p, q = P(u0, v, 0), P(u1, v, 0)
    foot(p[:2], q[:2], h, z, moss, .004, seed)


def pile(name, bs, m, solid=False, **k):
    """Many boxes in one mesh: [(size, centre), ...]."""
    V, Fa = [], []
    for (a, b, c), (x, y, z) in bs:
        i = len(V)
        V += [(x + sx * a / 2, y + sy * b / 2, z + sz * c / 2) for sz in (-1, 1) for sy in (-1, 1) for sx in (-1, 1)]
        Fa += [(i, i + 2, i + 3, i + 1), (i + 4, i + 5, i + 7, i + 6), (i, i + 1, i + 5, i + 4), (i + 2, i + 6, i + 7, i + 3), (i, i + 4, i + 6, i + 2), (i + 1, i + 3, i + 7, i + 5)]
    return mesh(name, V, Fa, m, None, None, solid, **k)


SHAPE = {0: [(.5, .97), (.97, .58), (.84, .03), (.16, .03), (.03, .58)], 1: [(.03, .91), (.97, .91), (.5, .08)], 6: [(.5, .98), (.98, .5), (.5, .02), (.02, .5)]}


def plate(A, M, c, size, u, v, w):
    """One traffic sign with its real outline, a rim and a grey back."""
    p = SHAPE.get(c) or ([(.5 + .47 * math.cos(t), .5 + .47 * math.sin(t)) for t in np.linspace(0, 6.283, 29)[:-1]] if c in (2, 4) else [(.03, .10), (.10, .03), (.90, .03), (.97, .10), (.97, .90), (.90, .97), (.10, .97), (.03, .90)])
    ar = sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(p, p[1:] + p[:1]))
    p = p if ar > 0 else p[::-1]
    n, t = len(p), .012
    q = [(u + (a - .5) * size, w + (b - .5) * size) for a, b in p]
    u0, v0 = (c % 4) / 4, .5 - (c // 4) / 2
    A.mesh('sign_f', [(x, v - t, z) for x, z in q], [tuple(range(n))], M['signs_c'], [(u0 + a / 4, v0 + b / 2) for a, b in p])
    A.mesh('sign_b', [(x, v - t, z) for x, z in q] + [(x, v, z) for x, z in q], [tuple(range(2 * n - 1, n - 1, -1))] + [(i, i + n, (i + 1) % n + n, (i + 1) % n) for i in range(n)], M['galv'])


def mansion(M, x, y, yaw, floors, bays, seed, near=True, wallm=None):
    """A block of flats: balconies in front, corridors behind."""
    r = random.Random(seed)
    A = At(x, y, G, yaw)
    bw, fh, d = 3.3, 2.85, 9.5
    w, h = bays * bw, floors * fh + .6
    m = wallm or (M['tile'], M['cladw'], M['tileg'], M['cream'], M['clad'])[r.randrange(5)]
    A.box('mn', (w, d, h), (0, 0, h / 2), m, solid=near, dens=.5 if near else .12)
    A.box('mn_t', (w + .3, d + 2.6, .35), (0, -.3, h + .17), M['conc2'], solid=False, dens=.3)
    A.box('mn_e', (3.4, 3.6, 3.0), (r.uniform(-.3, .3) * w, 1.5, h + 1.6), m, solid=False, dens=.3)
    A.cyl('mn_w', 1.0, 1.7, (r.uniform(-.3, .3) * w, -2, h + 1.3), M['cream'], seg=16)
    V, Fa, U = [], [], []

    def q(p, uv):
        i = len(V)
        V.extend(p)
        Fa.append((i, i + 1, i + 2, i + 3))
        U.extend(((uv[0], uv[1]), (uv[2], uv[1]), (uv[2], uv[3]), (uv[0], uv[3])))
    B, R, P, D = [], [], [], []
    for f in range(floors):
        z = .5 + f * fh
        B.append(((w, 1.35, .16), (0, -d / 2 - .67, z - .08)))
        R.append(((w, .05, 1.02), (0, -d / 2 - 1.32, z + .52)))
        for b in range(bays):
            u = -w / 2 + (b + .5) * bw
            q([(u - 1.25, -d / 2 - .012, z + .05), (u + 1.05, -d / 2 - .012, z + .05), (u + 1.05, -d / 2 - .012, z + 2.05), (u - 1.25, -d / 2 - .012, z + 2.05)], cell_uv(r.choice(HOMES)))
            q([(u + 1.1, d / 2 + .012, z + .9), (u + .1, d / 2 + .012, z + .9), (u + .1, d / 2 + .012, z + 1.8), (u + 1.1, d / 2 + .012, z + 1.8)], cell_uv(r.choice(FROSTED)))
            D.append(((.85, .05, 2.0), (u - .75, d / 2 + .02, z + 1.0)))
            P.append(((.05, 1.3, 2.3), (u + bw / 2 - .025, -d / 2 - .65, z + 1.2)))
            if near and r.random() < .7:
                P.append(((.8, .3, .6), (u + .9, -d / 2 - .35, z + .33)))
    A.mesh('mn_wi', V, Fa, M['win'], U)
    for n, bs, mm in (('mn_b', B, M['conc']), ('mn_r', R, M['frost'] if seed % 3 == 0 else m), ('mn_p', P, M['white']), ('mn_d', D, M['adoor'])):
        place(pile(n, bs, mm, dens=.5 if near else .12), A)
    place(pile('mn_c', [((w, 1.2, .15), (0, d / 2 + .6, .5 + f * fh - .08)) for f in range(1, floors)] + [((w, .10, 1.1), (0, d / 2 + 1.15, .5 + f * fh + .5)) for f in range(1, floors)], M['clad'], dens=.5 if near else .12), A)
    if near:
        for i in range(bays * 2):
            leak(r.uniform(.3, .9), r.uniform(1.5, 5.0), A.p(r.uniform(-w / 2, w / 2), -d / 2 - 1.352, .5 + fh * (floors - 1) + 1.0), yaw, False, i)
        for s in (-1, 1):
            grimy(At(*A.p(s * w / 2, 0, 0), yaw + s * 90), -d / 2 + .2, d / 2 - .2, -.004, h, .1, seed + s, n=6)


def ribbon(name, pts, w, z, m, closed=False):
    """A painted stroke on the ground."""
    p = [Vector((a, b, 0)) for a, b in pts]
    n = len(p)
    V, Fa = [], []
    for i in range(n):
        d = (p[(i + 1) % n] - p[i - 1]) if closed or 0 < i < n - 1 else (p[1] - p[0] if i == 0 else p[-1] - p[-2])
        s = Vector((-d.y, d.x, 0)).normalized() * w / 2
        V += [(p[i].x - s.x, p[i].y - s.y, z), (p[i].x + s.x, p[i].y + s.y, z)]
    for i in range(n if closed else n - 1):
        j = (i + 1) % n
        Fa.append((i * 2, j * 2, j * 2 + 1, i * 2 + 1))
    return mesh(name, V, Fa, m)


def thirty(M, x, y, yaw):
    """The speed painted on the road, stretched for the driver."""
    A = At(x, y, G + .007, yaw)
    m = M['paint_y']
    arc = lambda cu, cv, ru, rv, a, b, n: [(cu + ru * math.cos(t), cv + rv * math.sin(t)) for t in np.linspace(math.radians(a), math.radians(b), n)]
    for nme, pts, cl in (('n3', arc(-.62, 1.15, .42, 1.05, 160, -80, 12) + arc(-.62, -1.05, .48, 1.15, 80, -165, 13), False), ('n0', arc(.62, 0, .42, 2.05, 0, 350, 26), True)):
        q = [A.p(u, v)[:2] for u, v in pts]
        ribbon(nme, q, .20, G + .007, m, cl)


def marks(M):
    """What years of traffic, rain and people left on the ground."""
    r = random.Random(31)
    z = G + .0045
    for i in range(46):                          # carriageways
        x = r.uniform(-108, 44)
        c = r.choice((CRACK, CRACK, WEB, OIL, SPOTS, PATCH, BLOTCH, TYRE))
        s = {CRACK: 2.6, WEB: 1.8, OIL: 1.0, SPOTS: 1.6, PATCH: 1.7, BLOTCH: 2.6, TYRE: 3.4}[c] * r.uniform(.7, 1.3)
        mark(c, s, s * (r.uniform(.5, 1.0) if c == PATCH else 1.0), (x, r.uniform(11.9, 16.1), z + i * 1e-5), (0, 0, 90 if c == TYRE else 0 if c == PATCH else r.uniform(0, 360)))
    for i in range(30):
        x, y = (r.uniform(-61.3, -54.7), r.uniform(-46, 60)) if i % 2 else (r.uniform(-52, 40), r.uniform(-11.5, -8.5))
        c = r.choice((CRACK, WEB, OIL, SPOTS, PATCH, BLOTCH))
        s = {CRACK: 2.4, WEB: 1.7, OIL: .9, SPOTS: 1.4, PATCH: 1.5, BLOTCH: 2.2}[c] * r.uniform(.7, 1.2)
        mark(c, s, s, (x, y, z + i * 1e-5), (0, 0, 0 if c == PATCH else r.uniform(0, 360)))
    for i in range(70):                          # pavements
        x, y = r.uniform(-110, 44), r.choice((r.uniform(9.6, 10.8), r.uniform(17.2, 18.4)))
        if -65 < x < -52 or (y > 17 and -85 < x < -75):
            continue
        c = r.choice((SPOTS, SPOTS, BLOTCH, CRACK, SMUDGE))
        s = r.uniform(.5, 1.2)
        mark(c, s, s, (x, y, G + .1235 + i * 1e-5), (0, 0, r.uniform(0, 360)))
    for x, y in ((-22.5, 1.2), (-19.4, 1.4), (-25.3, -4.4), (-20.2, -4.2), (-16.6, 1.0), (-23.2, -1.4)):
        mark(r.choice((OIL, SPOTS)), 1.3, 1.3, (x, y, G + .0825), (0, 0, r.uniform(0, 360)))
    for a, b, yaw, u0, u1, h, s in (((-12, 11.0), 0, 0, 0, 0, 0, 0),):
        pass
    thirty(M, 14.0, 12.8, 90)
    thirty(M, -30.0, 15.4, -90)
    thirty(M, -88.0, 12.8, 90)
    # leaves and rubbish gather where the wind drops them
    for a, n in (((-46, 44, 10.72, 10.94), 260), ((-46, 44, 17.06, 17.3), 260), ((-108, -66, 10.72, 10.94), 120), ((-28.8, -8.2, 19.4, 22.0), 200), ((-28.6, -21.0, 22, 37.6), 420), ((-30.9, -30.2, -6.4, 7.2), 120), ((-4.6, 18, 9.0, 9.38), 90), ((-52.2, 40, -8.2, -7.95), 200), ((-111, -86, 19.0, 20.4), 160)):
        fallen(a, n, G + (.123 if a[2] > 9 and a[3] < 19.5 and a[0] > -109 and a[3] < 18.7 else .072), 60 + int(a[0]))
    rubbish([(r.uniform(-46, 40), r.choice((10.85, 17.2))) for _ in range(14)] + [(r.uniform(-104, -68), 10.85) for _ in range(6)], 9, G + .122)
    rubbish([(r.uniform(-30, -12), -7.0) for _ in range(5)], 19, G + .07)


def postbox(M, x, y, yaw):
    A = At(x, y, G + .12, yaw)
    A.box('pb', (.46, .50, .78), (0, 0, 1.02), M_['red'], .035)
    A.box('pb_t', (.50, .56, .05), (0, 0, 1.43), M_['red'], .02, solid=False)
    A.cyl('pb_p', .07, .65, (0, 0, .32), M['galv'], solid=True)
    for u in (-.10, .10):
        A.box('pb_s', (.15, .02, .035), (u, -.252, 1.24), M['black'], .004, solid=False)
        A.box('pb_v', (.17, .03, .008), (u, -.262, 1.265), M_['red'], .002, (30, 0, 0), solid=False)
    A.box('pb_c', (.20, .012, .20), (0, -.254, .96), M['white'], .004, solid=False)
    leak(.2, .5, A.p(.12, -.252, 1.38), yaw, False, 1)


def busstop(M, x, y, yaw):
    A = At(x, y, G + .12, yaw)
    A.cyl('bs_b', .22, .10, (0, 0, .05), M['conc2'], seg=20)
    A.cyl('bs_p', .028, 2.4, (0, 0, 1.2), M['galv'], solid=True)
    A.cyl('bs_d', .25, .03, (0, 0, 2.42), M_['orange'], (90, 0, 0), 28)
    A.cyl('bs_d2', .16, .036, (0, 0, 2.42), M['white'], (90, 0, 0), 24)
    A.box('bs_t', (.42, .03, .55), (0, 0, 1.55), M['white'], .01, solid=False)
    B = At(*A.p(1.7, .15, 0), yaw)
    for i in range(3):
        B.box('bn_s', (1.5, .10, .035), (0, -.12 + i * .12, .42), M['plank'], .005, solid=False)
    for u in (-.6, .6):
        B.box('bn_l', (.05, .36, .40), (u, 0, .20), M['dark'], .01, solid=False)
    B.block((0, 0, .22), (1.5, .40, .44), 'wood', 'bench')


def vegetables(M, x0, x1, y0, y1, seed):
    """A small kitchen garden."""
    r = random.Random(seed)
    box('vg_f', (x1 - x0, y1 - y0, .10), ((x0 + x1) / 2, (y0 + y1) / 2, G + .04), M['dirt'], 0, solid=True, kind='floor', dens=.8)
    n = int((y1 - y0) / .8)
    for i in range(n):
        y = y0 + .45 + i * .8
        V, Fa = [], []
        m = int((x1 - x0 - .6) / .35)
        for k in range(m + 1):
            x = x0 + .3 + k * .35
            V += [(x, y - .28, G + .085), (x, y - .10 + r.uniform(-.02, .02), G + .20), (x, y + .10 + r.uniform(-.02, .02), G + .20), (x, y + .28, G + .085)]
        for k in range(m):
            for q in range(3):
                Fa.append((k * 4 + q, k * 4 + 4 + q, k * 4 + 5 + q, k * 4 + 1 + q))
        mesh('vg_r', V, Fa, M['dirt'], None, 80)
        kind = r.randrange(3)
        for k in range(int((x1 - x0 - .8) / (.42 if kind else .30))):
            x = x0 + .5 + k * (.42 if kind else .30)
            bush((x, y, G + .19), (.36, .42, .30)[kind], (M['leafd'], M['leaf'], M['leafy'])[kind], seed * 100 + i * 40 + k, 16)
        if kind == 1:
            for k in range(int((x1 - x0) / .9)):
                x = x0 + .4 + k * .9
                tube('vg_p', [(x, y - .2, G + .1), (x + .02, y, G + 1.6)], .008, plain('tn_pole_g', (.10, .28, .12), .5), 5, bez=False)


def clinic(M, x, y, yaw):
    """A small practice with a flat roof and a tiled front."""
    A = At(x, y, G + .10, yaw)
    A.box('cl', (9.4, 8.0, 6.3), (0, 0, 3.15), M['tile'])
    A.box('cl_t', (9.7, 8.3, .30), (0, 0, 6.40), M['conc2'], solid=False)
    A.box('cl_c', (4.2, 1.5, .16), (1.2, -4.7, 2.75), M['white'], .01, solid=False)
    A.box('cl_d', (1.8, .05, 2.2), (1.2, -4.02, 1.15), M['glassd'], solid=False)
    for u in (.30, 1.2, 2.1):
        A.box('cl_f', (.05, .08, 2.25), (u, -4.03, 1.15), M['alu'], solid=False)
    A.box('cl_s', (2.4, 1.1, .12), (1.2, -4.5, .06), M['tileg'], kind='floor', solid=True)
    for u, w, sx, sz in ((-2.6, 1.6, 2.6, 1.4), (-2.8, 4.6, 1.8, 1.2), (.2, 4.6, 1.8, 1.2), (3.0, 4.6, 1.8, 1.2)):
        win(A, M, u, -4.0, w, sx, sz, kind='office')
    for s, r in ((1, 90), (-1, -90)):
        for v in (-2.2, .8):
            for w in (1.6, 4.6):
                win(A, M, s * 4.7, v, w, 1.4, 1.0, r, kind='office')
        grimy(At(*A.p(s * 4.7, 0, 0), yaw + s * 90), -3.8, 3.8, -.004, 6.2, 0, 80 + s)
    grimy(A, -4.6, 4.6, -4.004, 6.2, 0, 83)
    A.box('cl_g', (.95, .10, .95), (-3.4, -4.08, 3.2), M['white'], .02, solid=False)     # a green cross
    for a, b in ((.70, .24), (.24, .70)):
        A.box('cl_x', (a, .03, b), (-3.4, -4.135, 3.2), glow('tn_cross', (.03, .62, .22), 1.8), .004, solid=False)
    for i in range(4):
        bush(A.p(-4.2 + i * .75, -4.55, .05), .7, M['leaf'] if i % 2 else M['leafd'], 850 + i)
    A.box('cl_p', (3.4, .5, .30), (-3.0, -4.55, .12), M['brick'], solid=False)
    for v in (2.0, 3.0):
        aircon_out(A, M, 4.95, v, .02, 90)


def blocks(M):
    """The lots the first plan had left empty."""
    # east of the apartment house
    house(M, 25.0, 1.8, 180, 8.0, 7.0, M['cladw'], M['grey'], M['roofd'], 61, 'u', (1.35, 4.1, 1.35, 1.6), (.62, .63, .62))
    clinic(M, 36.6, 2.4, 180)
    quad('cl_pk', 10.4, 3.0, (36.6, 7.8, G + .072), M['asph2'])
    for i in range(5):
        quad('cl_l', .10, 2.8, (33.0 + i * 2.5, 7.8, G + .076), M['paint'])
    van(At(39.4, 7.6, G + .075, 90), M, (.74, .74, .72))
    van(At(34.2, 7.7, G + .075, -90), M, (.16, .03, .04))
    box('gp', (4.2, 16.6, .03), (44.0, .6, G + .075), M['gravel'], 0, solid=False)
    for i, y in enumerate((5.6, 2.2, -4.6)):
        van(At(43.9, y, G + .09, 0 if i % 2 else 180), M, ((.05, .10, .22), (.70, .69, .66), (.38, .36, .32))[i])
        mark(OIL, 1.2, 1.2, (44.2, y - 1.6, G + .0915), (0, 0, i * 70))
    grass((42.0, 45.8, -7.6, 8.4), 90, M['grass'], 77, G + .08)
    box('gp_w', (.14, 16.8, 1.1), (41.7, .6, G + .6), M['block'], 0)
    vegetables(M, 19.6, 30.0, -7.6, -3.7, 5)
    box('bk_w', (22.4, .14, .9), (30.6, -7.75, G + .5), M['block'], 0)
    A = At(35.0, -5.6, G + .08)                 # a shed, washing, a bicycle
    A.box('shd', (2.2, 1.5, 2.0), (0, 0, 1.0), M['corr'])
    A.box('shd_r', (2.4, 1.8, .06), (0, 0, 2.05), M['galv'], 0, (4, 0, 0), solid=False)
    A.box('shd_d', (.9, .04, 1.8), (.3, -.77, .92), M['galv'], .01, solid=False)
    bike(At(37.2, -5.9, G + .08, 80), M, (.12, .14, .15))
    # west side of the crossing street: a row of houses looking at it
    for i, (y, w, a, b, r_, c) in enumerate(((-7.2, 7.8, 'cream', None, 'roofb', 'cover'), (-18.2, 8.0, 'clad', 'brick', 'roofd', None), (-29.4, 7.6, 'cladw', 'sage', 'roofd', (.10, .16, .30)), (-40.4, 8.0, 'grey', 'cladw', 'roofb', None))):
        house(M, -71.3, y, 90, w, 7.0, M[a], M[b] if b else None, M[r_], 70 + i, 'u' if i % 2 else 'v', (1.35, 4.1, 1.35, 1.6), c)
    for i, (y, w, a, b, r_) in enumerate(((-33.4, 7.6, 'tileg', None, 'roofr'), (-43.6, 7.4, 'clad', 'grey', 'roofd'))):
        house(M, -44.7, y, -90, w, 7.0, M[a], M[b] if b else None, M[r_], 80 + i, 'u', (1.3, 4.1, 1.3, 1.6), None)
    # behind the shopping street: a warehouse, gravel, flats
    mansion(M, -92.0, -16.0, 90, 5, 6, 501)
    box('gv', (20.0, 40.0, .03), (-96.0, -22.0, G + .075), M['gravel'], 0, solid=False)
    for i in range(5):
        van(At(-100.5, -8.0 - i * 5.0, G + .09, 0), M, ((.7, .7, .7), (.05, .06, .07), (.40, .06, .05), (.12, .2, .32), (.55, .52, .45))[i])
    # flats behind the park, their garden and bicycle shed
    mansion(M, -18.4, 51.0, 0, 6, 6, 502, True, M['tileg'])
    box('mg', (22.0, 6.0, .04), (-18.4, 41.6, G + .075), M['lawn'], 0, solid=False)
    hedge((-28.6, 38.6), (-8.4, 38.6), 1.0, .6, M['leafd'], 91)
    for i in range(4):
        tree((-26.4 + i * 5.3, 41.8, G), 4.6 + i % 2, M, 210 + i, (M['leaf'], M['leafd'])[i % 2], .9)
    # back rows: simple houses with their gardens
    k = 0
    for x, y in [(-46, 57), (-35, 57.5), (-1, 57), (10, 57), (22, 57.5), (34, 57)] + [(x, -35.0) for x in (-33, -22, -11, 0, 11, 22, 33)] + [(x, -45.5) for x in (-32, -20, -9, 3, 14, 26, 37)]:
        a = [M['clad'], M['cladw'], M['cream'], M['sage'], M['grey'], M['tileg']][k % 6]
        A = At(x, y, G + .05, (0, 180, 90)[k % 3])
        w, d = 8.2, 7.0
        A.box('fh', (w, d, 5.6), (0, 0, 2.8), a, dens=.4)
        gable(A, 'fh_r', w, d, 5.6, 1.4, .45, [M['roofd'], M['roofb'], M['roofr']][k % 3], a, 'u' if k % 2 else 'v')
        for s, r_ in ((1, 0), (-1, 180)):
            for u in (-2.2, 1.6):
                for lv in (1.5, 4.2):
                    B = At(*A.p(0, -s * 3.5, 0), A.yaw + r_)
                    win(B, M, u, 0, lv, 1.6, 1.15)
        for i in range(4):
            bush((x + (i - 1.5) * 2.2, y + (-4.6 if k % 2 else 4.6), G + .05), .9, (M['leaf'], M['leafd'])[i % 2], 1200 + k * 5 + i, 70)
        k += 1


def corridor_life(M):
    """Things people keep outside their doors, pipes and dirt on the apartment house."""
    U, Hs = (B1 - B0) / 3, 2.75
    r = random.Random(12)
    for s, z in enumerate((F - Hs, F, F + Hs)):
        for u in range(3):
            N = At(B0 + u * U, S1, z, 180)
            N.box('dm', (.72, .44, .018), (-3.52, -.36, -.085), mat('tn_mat%d' % (u % 2), 'terry_cloth', 'ph', 3, ((.12, .13, .15), (.32, .20, .10))[u % 2]), .004, solid=False)
            if (u + s) % 2:
                N.cyl('us', .11, .46, (-2.62, -.22, .13), M['white'], seg=16)
                for i in range(3):
                    N.cyl('um', .018, .60, (-2.62 + .04 * (i - 1), -.22, .42), plain('um%d' % i, ((.75, .78, .80), (.05, .06, .10), (.10, .20, .42))[i], .3), (0, 7 * (i - 1), 0), 8, r2=.008)
            for i in range((u * 2 + s) % 4):
                q = N.p(-1.9 + i * .34, -.24, -.10)
                model('planter_pot_clay', q, (0, 0, i * 50), .62, 500, solid=False)
                bush((q[0], q[1], q[2] + .15), .30, (M['leaf'], M['leafy'], M['leafd'])[i % 3], 640 + u * 9 + s * 3 + i, 36)
            if u == 2 and s == 2:
                model('cardboard_box_01', N.p(-5.2, -.32, -.10), (0, 0, 10), .8, 800, res=512)
            N.tube('gas', [(-4.45, -.06, -.1), (-4.45, -.06, 2.5)], .018, M['cream'], 6, bez=False)
            N.tube('cond', [(-.1, -.05, 2.42), (-U + .1, -.05, 2.42)], .014, M['white'], 5, bez=False)
            N.box('cond_b', (.09, .06, .09), (-3.0, -.05, 2.42), M['white'], .006, solid=False)
            N.cyl('vt', .085, .05, (-.62, -.03, 2.12), M['white'], (90, 0, 0), 18, bevel=.012)
            leak(.14, .7, N.p(-.62, -.034, 2.05), 180, False, u + s)
    model('korean_fire_extinguisher_01', (B0 + .55, S1 + .18, F - .10), (0, 0, 180), 1.0, 1800, solid=False)
    top = F + 2 * Hs + 2.75
    grimy(At(B0 - .06, 0, 0, -90), -S1, -S0, -.004, top, G + .05, 5, n=9)
    grimy(At(B1 + .06, 0, 0, 90), S0, S1, -.004, top, G + .05, 6, n=9)
    for s in (1, 2):                              # the parapets of the corridors and the balcony edges
        for i in range(16):
            leak(r.uniform(.08, .4), r.uniform(.4, 1.0), (r.uniform(B0 + .3, B1 - .3), S1 + 1.163, F + (s - 1) * Hs + .90), 180, False, i)
        for i in range(10):
            leak(r.uniform(.1, .5), r.uniform(.12, .16), (r.uniform(B0 + .3, B1 - .3), S0 - 1.322, F + (s - 1) * Hs - .10), 0, False, i)
    for x in (B0 + .1, B0 + U, B0 + 2 * U, B1 - .1):
        tube('ap_dp', [(x, S1 + 1.20, top), (x, S1 + 1.20, G + .15)], .038, M['white'], 8, bez=False)
        tube('ap_dp', [(x, S0 - 1.36, top), (x, S0 - 1.36, G + .15)], .038, M['white'], 8, bez=False)
        for z in np.arange(G + 1, top, 1.4):
            box('ap_dc', (.10, .03, .03), (x, S1 + 1.18, z), M['galv'], 0, solid=False)
    foot((B0, S1 + .06), (B1, S1 + .06), .5, G + .06, True, .004, 3)
    foot((B0, S0 - .06), (B1, S0 - .06), .5, G + .06, True, .004, 4)
    foot((-5.4, -7.33), (19.0, -7.33), .7, G + .05, True, .004, 7) if False else None


def yard_life(M):
    """The works after forty years: rust, pipes, drums, weeds, stains."""
    H_ = HALL
    x0, x1, y0, y1, z, h = H_['x0'], H_['x1'], H_['y0'], H_['y1'], H_['z'], H_['h']
    r = random.Random(21)
    for A, a, b, sd in ((At(0, y0 - .12, z, 0), x0, x1, 1), (At(x1 + .12, 0, z, 90), y0, y1, 2), (At(0, y1 + .12, z, 180), -x1, -x0, 3), (At(x0 - .12, 0, z, -90), -y1, -y0, 4)):
        for i in range(int((b - a) * 1.1)):
            u = r.uniform(a + .3, b - .3)
            g = H_['gate']
            if sd == 1 and g[0] - .3 < u < g[1] + .3:
                continue
            leak(r.uniform(.2, 1.0), r.uniform(.8, 3.4), A.p(u, -.004, h - r.choice((0, 0, .02))), A.yaw, r.random() < .45, i)
        p, q = A.p(a, 0), A.p(b, 0)
        foot(p[:2], q[:2], .8, z - .14, True, .005, sd)
    # pipes along the wall, a ladder to the roof, a cable tray, wall lamps
    for w, rr, m in ((4.95, .07, M_['pipey']), (5.15, .045, M['galv']), (5.28, .03, M_['red'])):
        tube('wp', [(x0 - .3, y0 - .32, z + w), (-93.2, y0 - .32, z + w)], rr, m, 8, bez=False)
        for x in np.arange(x0 + .5, -93.2, 1.8):
            box('wp_c', (.05, .22, .03), (x, y0 - .24, z + w - rr - .01), M['galv'], 0, solid=False)
    L_ = At(x1 + .30, 36.6, z, 90)
    for s in (-.23, .23):
        L_.box('ld', (.05, .06, h + 1.4), (s, -.10, (h + 1.4) / 2 + .1), M['galv'], solid=False)
    place(pile('ld_r', [((.44, .03, .03), (0, -.10, .4 + i * .32)) for i in range(20)], M['galv']), L_)
    for i in range(7):
        L_.tube('ld_c', [(-.23, -.1, 2.4 + i * .6), (-.36, -.5, 2.4 + i * .6), (0, -.80, 2.4 + i * .6), (.36, -.5, 2.4 + i * .6), (.23, -.1, 2.4 + i * .6)], .012, M['galv'], 5)
    for i in range(5):
        L_.tube('ld_v', [(-.36 + i * .18, -.5 - .3 * math.sin((i + .5) / 5 * 3.14), 2.3), (-.36 + i * .18, -.5 - .3 * math.sin((i + .5) / 5 * 3.14), 6.4)], .008, M['galv'], 4, bez=False)
    # stores in the yard
    for i in range(3):                            # shrink-wrapped pallets of cartons
        A = At(-79.6 + i * 1.5, 23.4, G + .06, r.uniform(-4, 4))
        pallet(A, M)
        for k in range(3 if i < 2 else 1):
            for a in (-.27, .27):
                for b in (-.27, .27):
                    A.box('ct', (.52, .52, .38), (a, b, .33 + k * .385), plain('tn_carton', (.46, .32, .19), .8), .006, solid=False)
                    A.box('ct_t', (.06, .525, .004), (a, b, .522 + k * .385), plain('tn_tape', (.55, .43, .25), .3), solid=False)
        A.block((0, 0, .6), (1.1, 1.1, 1.2), 'wood', 'cartons')
    D = At(-108.4, 28.2, G + .06, 90)             # a skip full of offcuts
    P = [(-1.9, -.85, .25), (1.9, -.85, .25), (2.3, -.95, 1.35), (-2.3, -.95, 1.35), (-1.9, .85, .25), (1.9, .85, .25), (2.3, .95, 1.35), (-2.3, .95, 1.35)]
    D.mesh('skip', P, [(0, 1, 2, 3), (5, 4, 7, 6), (1, 5, 6, 2), (4, 0, 3, 7), (0, 4, 5, 1), (3, 2, 1, 0), (6, 7, 4, 5), (2, 6, 5, 1), (7, 3, 0, 4)], mat('tn_skip', 'rusty_metal_04', 'ph', .5, (.55, .75, .95), 1.2, sat=.8, two=True))
    for w in (.55, 1.32):
        for s in (-1, 1):
            D.box('skip_r', (4.4, .06, .08), (0, s * (.89 + (w - .55) * .09), w), M['corrr'], solid=False)
    D.block((0, 0, .7), (4.4, 1.9, 1.4), 'metal', 'skip')
    for i in range(22):
        D.box('off', (r.uniform(.2, .6), r.uniform(.1, .3), r.uniform(.05, .12)), (r.uniform(-1.8, 1.8), r.uniform(-.7, .7), 1.12 + r.uniform(0, .25)), (M['white'], M['boxp'], own('plywood', tag='_o'))[i % 3], .01, (r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(0, 360)), solid=False)
    for i in range(3):                            # cable drums
        A = At(-104.6 + i * 1.5, 24.2 + .3 * i, G + .06, 20 * i)
        for s in (-.32, .32):
            A.cyl('dr', .62, .05, (0, s, .62), M['plank'], (90, 0, 0), 24)
        A.cyl('dr_c', .34, .60, (0, 0, .62), M['black'], (90, 0, 0), 20)
        A.block((0, 0, .6), (1.2, .7, 1.2), 'wood', 'drum')
    for x, y, s, c in ((-90.2, 28.6, 3.6, TYRE), (-88.9, 24.0, 3.8, TYRE), (-73.4, 40.0, 3.2, TYRE), (-81.7, 27.0, 1.4, OIL), (-105.8, 35.2, 2.0, OIL), (-104.8, 46.2, 1.6, OIL), (-96.0, 25.5, 3.0, CRACK), (-84.0, 23.0, 2.6, WEB), (-100.0, 28.0, 3.0, BLOTCH), (-78.0, 22.0, 2.4, CRACK), (-92.0, 21.5, 2.8, BLOTCH), (-72.0, 45.0, 1.4, SPOTS), (-98.0, 21.8, 2.0, PATCH), (-106.0, 41.0, 2.2, SPOTS)):
        mark(c, s, s, (x, y, G + .0645), (0, 0, 0 if c in (TYRE, PATCH) else r.uniform(0, 360)))
    for a in ((-111.6, -110.9, 19, 61), (-111, -86, 18.85, 19.0), (-64.6, -63.9, 19, 61), (-103.6, -76.4, 51.3, 51.7), (-104.7, -104.2, 31, 51)):
        n = int((a[1] - a[0] + a[3] - a[2]) * 3)
        grass(a, n, M['grass'], int(a[0] * 7 + a[2]), G + .06)
    fallen((-111.4, -109.2, 20, 50), 260, G + .063, 5)
    # chimney and tank streaks are vertical strips
    for i in range(14):
        a = r.uniform(3.6, 5.8)
        leak(.3, r.uniform(2, 7), (-100.5 + .96 * math.cos(a), 55.6 + .96 * math.sin(a), G + r.uniform(6, 9)), math.degrees(a) + 90, i % 2 == 0, i)


def pick_(M, n):
    """A surface by name: the town's own list first, then the owner's pictures."""
    if n is None:
        return None
    return M[n] if n in M else own(n)


def openfront(A, M, w, h, wallm, inner, floor, seed, depth=3.4):
    """A shop one can look (and walk) into: a room behind an open front."""
    A.box('ss', (w - .06, 9.0 - depth, h), (0, depth + (9.0 - depth) / 2, h / 2), wallm)
    A.box('ss', (w - .06, depth, h - 2.95), (0, depth / 2, 2.95 + (h - 2.95) / 2), wallm)
    for s in (-1, 1):
        A.box('ss', (.18, depth, 2.95), (s * (w / 2 - .12), depth / 2, 1.475), wallm)
        A.quad('ss_in', depth, 2.95, (s * (w / 2 - .215), depth / 2, 1.475), inner, (90, 0, -s * 90))
    A.quad('ss_in', w - .4, 2.95, (0, depth - .012, 1.475), inner, (90, 0, 0))
    A.quad('ss_ce', w - .4, depth, (0, depth / 2, 2.945), M['white'], (180, 0, 0))
    A.box('ss_fl', (w - .3, depth, .10), (0, depth / 2, .02), floor, kind='floor', solid=True)
    for i in range(2):
        u = (i - .5) * w * .45
        A.box('ss_li', (.10, 1.3, .05), (u, depth * .45, 2.90), M['shopl'], solid=False)
        A.box('ss_lf', (.20, 1.36, .03), (u, depth * .45, 2.93), M['white'], solid=False)
    lamp('shopo%d' % seed, w * .7, depth * .7, A.p(0, depth * .45, 2.86), A.p(0, depth * .4, 0), 60.0, (1.0, .95, .86), 'key')


def greengrocer(A, M, w):
    """Fruit and vegetables on stands, half of them out on the pavement."""
    r = random.Random(4)
    F_ = [('orange', .038, (.86, .36, .03)), ('apple', .042, (.52, .05, .04)), ('lemon', .034, (.85, .66, .06)), ('tomato', .036, (.66, .07, .03)), ('onion', .040, (.52, .27, .10)), ('potato', .036, (.44, .32, .18)), ('greenapple', .040, (.42, .55, .10)),
          ('eggplant', .032, (.07, .02, .09)), ('cabbage', .085, (.42, .58, .26)), ('mikan', .030, (.90, .42, .05)), ('daikon', .036, (.82, .82, .76)), ('pepper', .036, (.10, .34, .06))]
    wood = own('plankworn', tag='_s')
    k = 0
    for row, (v, z) in enumerate(((-.75, .42), (-.25, .60), (.28, .78))):
        n = int((w - 1.7) / .56)
        for i in range(n):
            u = -w / 2 + .55 + i * .56
            if abs(u - (w / 2 - .9)) < .3:
                continue
            c = F_[(k * 5 + row) % 12]
            k += 1
            A.box('cr_b', (.52, .44, .02), (u, v, z), wood, solid=False)
            for s in (-1, 1):
                A.box('cr_s', (.52, .016, .11), (u, v + s * .22, z + .055), wood, solid=False)
                A.box('cr_s', (.016, .44, .11), (u + s * .26, v, z + .055), wood, solid=False)
            heap(A, u, v, z + .012, .50, .42, c[1], c[2], k, name=c[0])
            A.box('cr_p', (.13, .004, .09), (u + .12, v - .232, z + .11), M['white'], solid=False)
        A.box('cr_t', (n * .56, .06, z), (-w / 2 + .27 + n * .28, v + .1, z / 2), wood, solid=False)
    A.block((-.4, -.2, .45), (w - 1.4, 1.6, .9), 'wood', 'stand')
    for i in range(6):
        model('cardboard_box_01', A.p(-w / 2 + .6 + i * .55, 2.6 + .1 * (i % 2), .07 + .0), (0, 0, 7 * i), 1.0, 800, res=512)
    for i in range(3):                           # bulbs under tin shades
        u = -w * .28 + i * w * .28
        A.tube('gl_w', [(u, -.2, 2.95), (u, -.2, 2.42)], .004, M['black'], 4, bez=False)
        lathe('gl_s', [(.02, .10), (.05, .09), (.17, .0)], A.p(u, -.2, 2.32), M['dark'], 18, 60)
        lathe('gl_b', [(0, -.05), (.03, -.03), (.032, 0), (.015, .05)], A.p(u, -.2, 2.34), M['warm'], 12, 80)
    A.box('gg_reg', (.38, .40, .25), (w / 2 - .7, 1.2, .98), M['cream'], .02, solid=False)
    A.box('gg_tb', (.9, .55, .82), (w / 2 - .75, 1.2, .46), wood, .01)
    for i in range(2):
        A.box('gg_sc', (.30, .26, .10), (w / 2 - 1.0, 1.15, .92), M['galv'], .01, solid=False)


def buildershop(A, M, w, depth):
    """Tiles, papers, boards, stone: every surface the owner collected hangs here."""
    m = mat('tn_samples', img=samples_picture(), ra=.45, res=2048)
    A.box('sm_b', (3.5, .04, 2.62), (0, depth - .05, 1.52), own('plywood'), solid=False)
    A.quad('sm', 3.4, 2.52, (0, depth - .078, 1.52), m, (90, 0, 0), uv=(0, .0, 1, 1))
    names = list(OWN)
    r = random.Random(3)
    for s in (-1, 1):                            # racks with big boards, one behind the other
        for i in range(9):
            n = names[(i * 37 + (s > 0) * 11) % len(names)]
            A.box('sm_p', (.014, .80, 1.15), (s * (w / 2 - .34 - i * .062), 1.65, .78 + .01 * i), own(n, tag='_b', size=1.0), rot=(0, s * -5, 0), solid=False)
        A.box('sm_r', (.70, .90, .16), (s * (w / 2 - .58), 1.65, .14), M['dark'], .01)
    for i in range(12):                          # rolls of paper and flooring in a bin
        n = ('damask', 'paperpeel', 'cement1', 'washi', 'laminate', 'checkgreen', 'parquetsq', 'cement2', 'linencream', 'tinceil', 'cement3', 'carpet')[i]
        A.cyl('sm_o', .055, 1.1, (-w * .20 + (i % 6) * .125, 2.35 + (i // 6) * .13, .68), own(n, tag='_b', size=1.0), (4, 0, 0), 14)
    A.box('sm_t', (1.7, .8, .76), (.2, 1.05, .45), own('floorboards', tag='_t'), .012, kind='wood')
    for i in range(14):                          # loose samples on the table
        n = names[(i * 53 + 7) % len(names)]
        A.box('sm_s', (.15, .15, .012), (-.50 + (i % 7) * .22, .85 + (i // 7) * .24, .842 + .001 * i), own(n, tag='_b', size=1.0), .001, (0, 0, r.uniform(-14, 14)), solid=False)
    A.block((0, depth - .06, 1.5), (3.5, .08, 2.6), 'wood', 'samples')


def curioshop(A, M, w):
    """A dusty window with things from other lives."""
    A.box('cu_w', (w - .5, .05, .45), (0, -.03, .26), own('plankdarkv'), solid=False)
    A.box('cu_g', (w - .5, .015, 2.0), (0, -.03, 1.52), M['glass'], solid=False)
    for i in range(4):
        A.box('cu_f', (.06, .08, 2.1), (-w / 2 + .28 + i * (w - .56) / 3, -.03, 1.5), own('darkwood'), solid=False)
    for i in range(2):
        A.box('cu_b', (1.12, .03, 1.12), ((i - .5) * 1.7, .55, 1.05), own('darkwood', tag='_f'), .006, (-38, 0, 0), solid=False)
        A.quad('cu_t', 1.02, 1.02, ((i - .5) * 1.7, .535, 1.075), mat('tn_tray%d' % i, img=tray_picture(i), ra=.6, res=1024), (52, 0, 0), uv=(0, 0, 1, 1))
    A.box('cu_s', (w - .5, .95, .05), (0, .55, .60), own('boards2'), solid=False)
    for i, n in enumerate(('carpet', 'damask', 'quilt', 'leather')):
        A.quad('cu_h', .9, 1.5, (-1.95 + i * 1.3, 1.6, 1.9), own(n, tag='_h', two=True), (90, 0, 0))
    model('old_tyre', A.p(w / 2 - .7, -.5, 0), (0, 0, 30), .8, 700)
    A.box('cu_c', (.8, .5, .7), (-w / 2 + .7, -.45, .36), own('boardold'), .01)
    for i in range(3):
        lathe('cu_v', [(.0, .0), (.07, .0), (.11, .12), (.05, .26), (.06, .30)], A.p(-w / 2 + .45 + i * .24, -.45, .71), (own('patina', tag='_v'), own('bronze', tag='_v'), M['white'])[i], 18, 60)


def finds(area, n, seed, z, kinds=(0, 1, 3, 4, 5, 7, 9, 11)):
    """Cones, leaves, twigs, acorns lying about: the photographed ones."""
    c, a = bits_pictures()
    m = card_mat('tn_bits', c, a, (1, 1, 1))
    r = random.Random(seed)
    V, Fa, U = [], [], []
    size = {0: .11, 1: .12, 3: .16, 4: .10, 5: .05, 7: .16, 9: .10, 11: .12}
    for i in range(n):
        k = r.choice(kinds)
        s = size[k] * r.uniform(.8, 1.4)
        x, y, t = r.uniform(area[0], area[1]), r.uniform(area[2], area[3]), r.uniform(0, 6.283)
        b, q = len(V), 1.33
        for u, v in ((-.5, -.5), (.5, -.5), (.5, .5), (-.5, .5)):
            X, Y = u * s, v * s * q
            V.append((x + X * math.cos(t) - Y * math.sin(t), y + X * math.sin(t) + Y * math.cos(t), z + .004 + r.uniform(0, .02 if k in (1, 7, 11) else .004)))
        Fa.append((b, b + 1, b + 2, b + 3))
        u0, v1 = (k % 4) / 4, 1 - (k // 4) * 341 / 1024
        U += [(u0, v1 - .333), (u0 + .25, v1 - .333), (u0 + .25, v1), (u0, v1)]
    return mesh('finds', V, Fa, m, U, None, nolm=True)


def surfaces(M):
    """Ground that is not one and the same everywhere: repairs, bare earth, moss, gravel, old paving."""
    z = G + .0035
    r = random.Random(17)
    P = lambda n, x0, x1, y0, y1, h=0.0, rot=0, **k: quad('gs', x1 - x0, y1 - y0, ((x0 + x1) / 2, (y0 + y1) / 2, z + h), own(n, **k), (0, 0, rot))
    P('asphcrack', -46.5, -42.0, 11.7, 13.7)            # repairs in the carriageways
    P('darkasph', -26.0, -23.2, 14.2, 16.4)
    P('asphcrack', 4.0, 9.5, 14.1, 16.3)
    P('aggregate', 27.0, 29.0, 11.8, 13.8)
    P('darkasph', -82.0, -77.5, 11.8, 13.8)
    P('asphcrack', -104.0, -98.0, 14.2, 16.6)
    P('asphcrack', -61.6, -58.4, -22, -16)
    P('darkasph', -57.6, -54.6, 32, 38)
    P('aggregate', -33, -29, -11.8, -9.8)
    P('asphcrack', 8, 15, -11.6, -8.4)
    P('darkasph', -12, -8, -11.8, -10.0)
    # bare lots in the blocks north and south of the streets
    for x0, x1, y0, y1, n in ((-52.4, -51.4, 18.6, 62, 'weeddirt'), (-41.8, -41.0, 18.6, 62, 'gravsoil'), (-30.4, -29.2, 18.6, 62, 'drygrass'), (-7.9, -6.6, 18.6, 62, 'weeddirt'), (3.9, 4.4, 18.6, 40, 'mosssoil'), (15.2, 15.7, 18.6, 40, 'gravdirt'),
                              (-52.4, 46, 32.4, 38.4, 'drygrass2'), (-52.4, -29.2, 49.9, 53.4, 'weeddirt'), (-7.5, 46, 49.9, 53.4, 'gravsoil'), (-52.4, 46, 60.6, 62, 'mossdark'), (-52.4, 46, -30.2, -25.6, 'drygrass'), (-52.4, 46, -41.0, -38.9, 'weeddirt'), (-52.4, 46, -48, -49.5 + 3, 'mosssoil2')):
        if y1 > y0:
            P(n, x0, x1, y0, y1, .042)
    P('slabweed', -111.8, -63.8, 18.7, 61.5, .0585)       # the yard of the works: old concrete slabs, weeds in the joints
    P('concyellow', -93.6, -86.8, 19.4, 30.8, .0592)
    P('gravcoarse', -111.6, -104.6, 31, 61, .0595)
    P('mossdark', -104.6, -76, 57.5, 61.3, .0594)
    P('ballast', -99.2, -78.0, 53.0, 57.4, .0596)
    P('concconc' if False else 'concgravel', -30.9, -10.9, 8.9, 9.38, .0575)
    P('flagstones', -4.4, -1.0, 7.75, 9.38, .0580)
    P('terra2', -7.2, -4.95, 5.3, 7.7, .0582)              # tiles before the stairs
    P('gravgrey', -4.6, 18.2, -7.3, -6.0, .0580)
    P('mosssoil', -4.6, 18.2, -6.0, -5.2, .0578)
    P('clover', -4.6, 3.0, -5.25, -4.6, .0579)
    P('weeddirt', 18.5, 21.0, -7.8, 9.3, .0580)
    # iron covers and grates in the pavements
    for x, y, n, s, y0 in ((-38.0, 10.2, 'ironplate', .6, .1235), (16.0, 10.4, 'ironplate', .6, .1235), (-2.6, 17.9, 'manhole', .62, .1235), (30.0, 17.8, 'ironplate', .6, .1235), (-90.0, 10.3, 'manhole', .62, .1235), (-70.0, 17.9, 'ironplate', .6, .1235),
                           (-88.4, 21.2, 'drain', .6, .0605), (-90.2, 21.2, 'drain', .6, .0605), (-92.0, 21.2, 'drain', .6, .0605), (-75.0, 41.5, 'drain', .6, .0605), (-53.2, -14.0, 'ironplate', .5, .1235), (-53.2, 40.0, 'manhole', .6, .1235)):
        m, uv = fit(n, s, s, '_c')
        quad('cov', s, s, (x, y, G + y0), m, uv=uv)
    for x in (-34, 18):                                     # sewer covers in the back street
        m, uv = fit('manhole', .7, .7, '_c')
        quad('cov', .7, .7, (x, -10.4, G + .006), m, uv=uv)


def parklife(M):
    """What lies under the trees; paving; a flower bed; the edge along the fence."""
    z = G + .052
    P = lambda n, x0, x1, y0, y1, h, rot=0: quad('gs', x1 - x0, y1 - y0, ((x0 + x1) / 2, (y0 + y1) / 2, z + h), own(n), (0, 0, rot))
    P('flagstones', -20.2, -16.8, 19.2, 22.4, .0040)
    P('flagstones', -19.3, -17.7, 22.4, 29.6, .0040)
    P('leaves_au', -28.8, -25.0, 19.8, 23.6, .0235)
    P('litter', -28.8, -26.0, 28.0, 32.6, .0236)
    P('leaves_br', -28.8, -24.6, 33.0, 37.8, .0237)
    P('clover', -24.0, -21.0, 28.0, 32.0, .0238)
    P('dirtleaf', -21.0, -8.2, 34.6, 37.8, .0042)
    P('pebblesand', -14.4, -10.6, 31.4, 34.6, .0041)
    P('sandydirt', -13.8, -9.4, 23.6, 26.4, .0041)
    P('weeddirt', -11.0, -8.2, 19.4, 23.0, .0043)
    finds((-28.7, -20.8, 19.6, 37.6), 240, 3, z + .024)
    finds((-20.4, -8.4, 31.0, 37.6), 120, 4, z + .004)
    fallen((-20.6, -8.4, 19.6, 37.6), 260, z + .004, 8)
    r = random.Random(6)
    for i in range(16):                          # stones and flowers along the bed
        x = -20.6 + i * .62
        lathe('stone', [(.0, .0), (.11, .01), (.13, .06), (.09, .12), (.0, .14)], (x, 36.9 + r.uniform(-.05, .05), z), own('granite' if i % 3 else 'rockmoss', tag='_s', size=.5), 8, 70)
    for i in range(20):
        bush((-20.4 + i * .5, 37.35, z + .02), r.uniform(.3, .55), (M['leaf'], M['leafy'], M['leafd'])[i % 3], 1400 + i, 34)
    B = At(-9.2, 19.75, z, 0)                      # notice board with old papers
    for u in (-.7, .7):
        B.box('nb', (.08, .08, 1.9), (u, 0, .95), own('darkwood'), .005)
    B.box('nb_b', (1.5, .05, .95), (0, 0, 1.45), own('cork'), .004)
    B.box('nb_r', (1.7, .30, .05), (0, 0, 1.97), own('barkshingle'), .004, solid=False)
    for i in range(6):
        B.box('nb_p', (.21, .004, .29), (-.55 + (i % 4) * .36, -.030, 1.62 - (i // 4) * .36), (M['white'], own('oldpaper'), plain('tn_paper_y', (.75, .66, .32), .8))[i % 3], solid=False)


def street_more(M):
    """Post box, bus stop, posters, notice plates, hydrant boxes, wall gardens."""
    postbox(M, -34.4, 9.25, 180)
    busstop(M, 5.4, 17.75, 0)
    busstop(M, -74.0, 9.95, 180)
    for x, y, yaw in ((26.8, 9.18, 180), (-104.0, 9.1, 180)):
        A = At(x, y, G + .07, yaw)
        A.box('hy', (.62, .24, 1.05), (0, 0, .62), M_['red'], .02)
        A.box('hy_d', (.52, .012, .60), (0, -.126, .55), plain('tn_red2', (.42, .03, .025), .4), .01, solid=False)
        A.cyl('hy_l', .05, .04, (0, -.13, 1.0), glow('tn_hyl', (1, .05, .03), 2.0, 'prac'), (90, 0, 0), 14)
    model('utility_box_01', (-41.0, 18.95, G + .12), (0, 0, 180), 1.0, 1200)
    model('power_box_01', (17.6, 9.05, G + .10), (0, 0, 0), 1.0, 1200)
    for x, y, yaw, k in ((-31.6, 18.05, 180, .5), (12.0, 18.05, 180, .45), (-16.0, 18.05, 180, .5)):      # small posters round the poles
        quad('pp', .34, .48, (x if x == -31.6 else x, 18.105, G + 1.55), own('posters', tag='_p', size=.9), (90, 0, 0)) if x != -31.6 else None
    # ivy and moss on a few garden walls
    for x0, x1, y, h, n in ((-29.0, -24.6, 38.07, 1.3, 'ivy'), (14.2, 17.2, -7.32, 1.45, 'ivy'), (-52.0, -50.6, 9.0, .6, 'mosswall')):
        r = random.Random(int(x0))
        V, Fa, U = [], [], []
        for _ in range(int((x1 - x0) * 150)):
            u = r.uniform(x0, x1)
            leaves(V, Fa, U, (u, y + r.uniform(.0, .06), G + .08 + (h * (.6 + .4 * math.sin(u * 2.1))) * r.random() ** .7), .14, r, .1)
        mesh('ivy', V, Fa, M['leafd'], U, nolm=True)


def build(part=None):
    SECTOR[0] = 'town'
    ROOM[0] = 'open'
    M = mats()
    car_mats(M)
    M['frost'] = mat('tn_frost', None, tint=(.62, .68, .68), ra=.35)
    M['dark2'] = plain('tn_dark2', (.03, .03, .033), .55, two=True)
    M['adoor'] = mat('tn_adoor', 'Metal038', scale=1.2, tint=(.22, .27, .28), metal=.3, ra=.1)
    M['shopf'] = mat('tn_shopf', 'Tiles036', scale=.4, tint=(1.05, 1.05, 1.03), rm=.6)
    M['fgreen'] = plain('tn_fgreen', (.05, .16, .11), .45)
    M['paint_y2'] = plain('tn_yellow', (.72, .46, .03), .45)
    M['galv2'] = plain('tn_slide', (.70, .71, .72), .18, 1.0, two=True)
    M['gravel_s'] = own('sandbeach')
    M['signs_c'] = mat('tn_signs_c', img=sign_pictures(), ra=.35, res=1024)
    M['signs_h'] = plain('tn_band', (.70, .50, .05), .5)
    M['signs_h2'] = mat('tn_hazard', img=hazard_picture(), scale=1.6, ra=.45, res=256)
    M['roofglass'] = mat('tn_roofglass', None, tint=(.30, .36, .36), ra=.12, emit=(1.0, .95, .82), es=.35, group='key')
    M['glasso'] = pane('tn_glasso', (.70, .78, .76))
    for i, c in enumerate(((.46, .50, .52), (.62, .60, .55), (.26, .38, .44))):
        M['shut%d' % i] = mat('tn_shut%d' % i, 'corrugated_iron_02', 'ph', .9, tuple(k * 2.3 for k in c), rot=90)
    M_.update(white=M['white'], red=plain('tn_red', (.55, .035, .03), .35), orange=plain('tn_orange', (.80, .22, .02), .45), pipey=plain('tn_pipey', (.62, .44, .06), .45),
              cloth1=plain('tn_cl1', (.22, .32, .55), .9, two=True), cloth2=plain('tn_cl2', (.62, .22, .24), .9, two=True), cloth3=plain('tn_cl3', (.75, .68, .45), .9, two=True))
    M['white2'] = M['white']
    M['vent'] = own('perforated', tag='_v', tint=(1.7, 1.75, 1.8), sat=.1, size=.16)
    parts = dict(ground=ground, surfaces=surfaces, marks=marks, apartment=apartment, corridor=corridor_life, store=store, park=park, parklife=parklife, street=street, streetmore=street_more, houses=houses, blocks=blocks, shutters=shutters, yard=yard, yardlife=yard_life, works=works, skyline=skyline)
    for n, f in parts.items():
        if part is None or n in part:
            f(M)
    for n, at in (('street_e', (6, 14, G + 1.7)), ('street_m', (-30, 14, G + 1.7)), ('crossing', (-58, 14, G + 1.8)), ('street_w', (-88, 14, G + 1.8)), ('back', (-6, -10, G + 1.7)), ('back_w', (-40, -10, G + 1.7)), ('side_n', (-58, 40, G + 1.7)), ('side_s', (-58, -28, G + 1.7)), ('carpark', (-20, 1, G + 1.8)), ('works_w', (-107, 40, G + 1.8)), ('works_n', (-88, 53, G + 1.8))):
        probe(n, at, (at[0] - 14, at[1] - 10, G), (at[0] + 14, at[1] + 10, G + 12))
    return M


def hazard_picture():
    def f(d, im):
        d.rectangle((0, 0, 256, 256), (226, 160, 16))
        for k in range(-1, 5):
            d.polygon([(k * 128, 256), (k * 128 + 64, 256), (k * 128 + 192, 0), (k * 128 + 128, 0)], (22, 22, 24))
    return picture(OUT + '/hazard.png', 256, 256, f)


if __name__ == '__main__':
    C.reset(int(sys.argv[2]) if len(sys.argv) > 2 else 12, 960, 540)
    views = dict(home=((2.0, 15.5, G + 1.7), 2, 200), corridor=((-4.0, 7.1, F + 1.3), -8, 60), street=((20, 13.2, G + 1.7), 1, 90), shop=((-34, 13.5, G + 1.7), 0, 125), inshop=((-46.4, 5.0, G + 1.75), -8, 215), cross=((-46, 13, G + 1.8), 1, 88),
                 gate=((-80, 14.5, G + 1.7), 3, 12), hall=((-90, 23, G + 1.8), 6, 0), dock=((-68, 28, G + 1.7), 3, 38), park=((-18.5, 18.0, G + 1.7), -3, 0), back=((-20, -10, G + 1.6), 0, -92), balcony=((0, -4.0, F + 1.4), -8, 180), old=((-70, 13.5, G + 1.7), 1, 115),
                 side=((-58, 30, G + 1.7), 0, 180), stairs=((-12, 10, G + 1.6), 14, -115), above=((-20, -45, 34), -28, 0), above2=((-60, -5, 26), -26, 40))
    build(set(sys.argv[3].split(',')) if len(sys.argv) > 3 else None)
    n = sum(len(o.data.polygons) for o in bpy.data.objects if o.type == 'MESH')
    print('POLYS', n, 'OBJECTS', len(bpy.data.objects), 'MATS', len(REG), 'SOLID', len(SOLID), 'LIGHTS', len(LIGHTS))
    C.world_hdri(f'{SRC}/hdri/kloofendal_43d_clear_puresky_2k.hdr', 1.0, 60)
    for v in sys.argv[1].split(','):
        p, pitch, yaw = views[v]
        C.camera('cam', p, pitch, -yaw if False else yaw, 78)
        C.render_png(f'{OUT}/prev_t_{v}.png', 800, 450, exposure=-0.6)
