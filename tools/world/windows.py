"""Photographs of sixteen windows as seen from the street: what hangs in them and the room behind, by day and with the lamp on.

The day picture is lit by an even white sky, so a pixel is the share of light that comes back: the engine multiplies it with the light
of the place. The second picture is the same room with only its own lamp.
"""
from kit import *

W, H, N = 1.6, 1.2, 512


def lace(m):
    k = Mat('lace')
    n = k.m.node_tree.nodes
    d, t, tl, mx, a = n.new('ShaderNodeBsdfDiffuse'), n.new('ShaderNodeBsdfTransparent'), n.new('ShaderNodeBsdfTranslucent'), n.new('ShaderNodeMixShader'), n.new('ShaderNodeAddShader')
    d.inputs[0].default_value = tl.inputs[0].default_value = (.55, .54, .52, 1)
    mx.inputs[0].default_value = .62
    k.link(d.outputs[0], a.inputs[0])
    k.link(tl.outputs[0], a.inputs[1])
    k.link(t.outputs[0], mx.inputs[1])
    k.link(a.outputs[0], mx.inputs[2])
    k.link(mx.outputs[0], k.out.inputs['Surface'])
    return k.m


def drape(name, tex, tint):
    """Curtain cloth: seen from outside at night the lamp shines through it."""
    k = Mat(name)
    c = k.mix(1.0, k.tex(ph(tex, 'diff'), k.uv(2.0), True), tint, 'MULTIPLY') if tex else tint
    n = k.m.node_tree.nodes
    d, t, mx = n.new('ShaderNodeBsdfDiffuse'), n.new('ShaderNodeBsdfTranslucent'), n.new('ShaderNodeMixShader')
    for q in (d, t):
        if tex:
            k.link(c, q.inputs[0])
        else:
            q.inputs[0].default_value = (*c, 1)
    mx.inputs[0].default_value = .30
    k.link(d.outputs[0], mx.inputs[1])
    k.link(t.outputs[0], mx.inputs[2])
    k.link(mx.outputs[0], k.out.inputs['Surface'])
    return k.m


def frost():
    k = Mat('frostg')
    k.bsdf((.86, .92, .90), .42, 0.0, None, trans=1.0, ior=1.12)
    return k.m


def room(c):
    r = random.Random(c * 7 + 3)
    x, z = W / 2, H / 2
    wall_ = plain('w%d' % c, [(.72, .70, .65), (.60, .55, .46), (.70, .72, .70), (.55, .58, .60)][c % 4], .8)
    floor = plain('f%d' % c, [(.32, .20, .11), (.45, .42, .30), (.22, .20, .19)][c % 3], .5)
    for s, l, m in (((3.4, .04, 2.5), (0, 2.7, .05), wall_), ((.04, 2.7, 2.5), (-1.7, 1.35, .05), wall_), ((.04, 2.7, 2.5), (1.7, 1.35, .05), wall_), ((3.4, 2.7, .04), (0, 1.35, 1.30), plain('ce', (.8, .8, .78), .8)), ((3.4, 2.7, .04), (0, 1.35, -1.20), floor)):
        box('rm', s, l, m, 0, solid=False)
    for s, l in (((1.0, .02, 2.5), (-1.3, -.005, 0)), ((1.0, .02, 2.5), (1.3, -.005, 0)), ((1.6, .02, .8), (0, -.005, 1.0)), ((1.6, .02, .8), (0, -.005, -1.0))):
        box('rw', s, l, wall_, 0, solid=False)
    fab = [('poly_wool_herringbone', (1.5, 1.25, .95)), ('rough_linen', (1.35, 1.25, 1.05)), ('waffle_pique_cotton', (.75, .85, 1.0)), ('rough_linen', (.55, .70, .62)), ('rough_linen', (1.1, .62, .45))]
    f = lambda i: drape('cu%d_%d' % (c, i), *fab[i])
    if c not in (3, 8, 9, 10, 11, 15):         # a home: shelf, frame, sofa back, lamp shade
        box('sh', (.9, .32, 1.5), (r.choice((-1, 1)) * 1.0, 2.45, -.45), mat('wd', 'Wood026', scale=.8), .004)
        for i in range(34):
            box('bk', (.035, .2, r.uniform(.18, .28)), ((-1.35 if r.random() < .5 else .65) + r.uniform(0, .7), 2.3, r.choice((-.35, .05, .42))), plain('bk%d' % r.randrange(9), (r.random() * .6, r.random() * .5, r.random() * .5), .6), 0, solid=False)
        box('fr', (.6, .03, .45), (r.uniform(-.4, .4), 2.66, .55), plain('frm', (.12, .10, .08), .4), .003, solid=False)
        box('fp', (.5, .034, .35), (0, 2.655, .55), plain('frp', (.4, .5, .55), .4), 0, solid=False)
        lathe('ls', [(.05, .16), (.22, 0)], (0, 1.4, .85), plain('shade', (.85, .80, .70), .8, two=True), 24, 60)
    if c in (0, 12):
        cloth('c', -x - .05, x + .05, .05, -z - .05, z + .05, f(0 if c == 0 else 2), 13, .030, seed=c)
    elif c in (1, 6):
        cloth('l', -x - .05, x + .05, .05, -z - .05, z + .05, lace(c), 15, .018, seed=c)
        if c == 6:
            cloth('c', -x - .05, -x + .30, .10, -z - .05, z + .05, f(3), 6, .035, seed=1)
            cloth('c', x - .30, x + .05, .10, -z - .05, z + .05, f(3), 6, .035, seed=2)
    elif c == 2:
        cloth('c', -x - .05, x * .15, .06, -z - .05, z + .05, f(1), 9, .035, seed=c)
        box('it', (.22, .10, .16), (.42, .10, -z + .10), plain('it', (.62, .28, .12), .5), .01)
        lathe('jar', [(0, 0), (.05, .0), (.06, .06), (.03, .13), (.035, .15), (0, .15)], (.62, .10, -z + .02), plain('jr', (.12, .25, .35), .15))
    elif c in (3, 8):
        n = 40
        sl = plain('slat%d' % c, (.74, .74, .71) if c == 3 else (.60, .63, .65), .4)
        for i in range(n if c == 3 else 24):
            box('sl', (W + .02, .026, .0012), (0, .05, z - i * H / n), sl, 0, (38 if c == 3 else 12, 0, 0), solid=False)
        for u in (-.5, .5):
            box('sc', (.004, .004, H), (u, .034, 0), sl, 0, solid=False)
    elif c == 4:
        box('sj', (W, .004, H), (0, .07, 0), drape('sj', None, (.80, .77, .68)), 0, solid=False)
        wd = mat('wd', 'Wood026', scale=.8)
        for i in range(9):
            box('sg', (.014, .02, H), (-x + i * W / 8, .055, 0), wd, 0, solid=False)
        for i in range(6):
            box('sg', (W, .018, .014), (0, .055, -z + i * H / 5), wd, 0, solid=False)
        for u in (-x + .02, 0, x - .02):
            box('sg', (.045, .03, H), (u, .05, 0), wd, 0, solid=False)
    elif c == 5:
        cloth('c', -x - .05, -x + .34, .07, -z - .05, z + .05, f(4), 7, .035, seed=1)
        cloth('c', x - .30, x + .05, .07, -z - .05, z + .05, f(4), 6, .035, seed=2)
        model('potted_plant_04', (.12, .16, -z + .02), (0, 0, 40), 1.0, 4000, solid=False)
    elif c == 7:
        for u, w_, q in ((-.45, .5, .38), (.12, .42, .30), (-.38, .40, .74), (.52, .3, .24)):
            box('cb', (w_, .3, .34 if q < .5 else .28), (u, .28, -z + q - .17), plain('cbx', (.42, .28, .16), .8), .004, solid=False)
        cloth('c', x - .26, x + .05, .10, -z - .05, z + .05, f(1), 5, .03, seed=2)
    elif c == 9:
        for i in range(3):
            box('of', (.42, .3, 1.3), (-1.2 + i * .5, 2.4, -.5), plain('ofc', (.48, .50, .50), .4), .004)
        box('od', (1.5, .7, .03), (.6, 1.2, -.45), plain('odk', (.62, .60, .55), .4), 0)
        box('om', (.52, .03, .32), (.6, 1.1, -.22), plain('omn', (.03, .03, .03), .3), .005)
        box('oc', (.44, .06, .5), (.45, .7, -.45), plain('och', (.06, .08, .14), .8), .04)
    elif c in (10, 11):
        for i in range(6):
            cyl('bt', r.uniform(.03, .05), r.uniform(.16, .30), (-x + .2 + i * .24, .10, -z + .14), plain('bt%d' % i, (r.random() * .7, r.random() * .6, r.random() * .6), .4))
        box('fg', (W, .006, H), (0, .012, 0), frost(), 0, solid=False)
    elif c == 13:
        box('rb', (W, .003, H * .58), (0, .05, z - H * .29), drape('rb', None, (.70, .64, .52)), 0, solid=False)
        box('rbb', (W, .02, .025), (0, .05, z - H * .58), plain('rbb', (.6, .6, .58), .5), .004, solid=False)
        model('potted_plant_02', (.45, .20, -z + .02), (0, 0, 40), .8, 4000, solid=False)
    elif c == 14:
        box('tv', (.02, .9, .55), (-1.62, 1.2, -.35), plain('tv', (.02, .02, .02), .2), 0)
    elif c == 15:
        box('rb', (W, .003, H), (0, .05, 0), drape('rbw', None, (.76, .76, .73)), 0, solid=False)


def shot(path, day):
    sc = bpy.context.scene
    w = bpy.data.worlds.new('w')
    w.use_nodes = True
    w.node_tree.nodes['Background'].inputs[0].default_value = (1, 1, 1, 1)
    w.node_tree.nodes['Background'].inputs[1].default_value = 1.0 if day else 0.0
    sc.world = w
    for o in bpy.data.objects:
        if o.type == 'LIGHT':
            o.hide_render = day
    sc.view_settings.view_transform = 'Standard'
    sc.view_settings.look = 'None'
    sc.view_settings.exposure = 0.0
    sc.render.resolution_x = sc.render.resolution_y = N
    sc.render.pixel_aspect_x, sc.render.pixel_aspect_y = W / H, 1.0
    sc.render.filepath = path
    sc.render.image_settings.file_format = 'PNG'
    bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    from PIL import Image
    os.makedirs(OUT + '/win', exist_ok=True)
    for c in ([int(a) for a in sys.argv[1].split(',')] if len(sys.argv) > 1 else range(16)):
        C.reset(24, N, N)
        REG.clear()
        for m in list(bpy.data.materials):
            bpy.data.materials.remove(m)
        room(c)
        l = bpy.data.lights.new('l', 'POINT')
        l.energy, l.color, l.shadow_soft_size = (42.0 if c not in (8, 9) else 60), ((1.0, .80, .56) if c not in (8, 9, 15) else (.95, .98, 1.0)), .12
        lo = link(bpy.data.objects.new('l', l))
        lo.location = (0, 1.4, .82)
        cam = bpy.data.cameras.new('c')
        cam.type, cam.ortho_scale = 'ORTHO', W
        cam.sensor_fit = 'HORIZONTAL'
        co = link(bpy.data.objects.new('c', cam))
        co.location, co.rotation_euler = (0, -2, 0), (math.radians(90), 0, 0)
        bpy.context.scene.camera = co
        shot(f'{OUT}/win/d{c}.png', True)
        shot(f'{OUT}/win/n{c}.png', False)
    if all(os.path.exists(f'{OUT}/win/{k}{c}.png') for k in 'dn' for c in range(16)):
        for k, n in (('d', 'windows'), ('n', 'windows_e')):
            S = Image.new('RGB', (4 * N, 4 * N))
            for c in range(16):
                S.paste(Image.open(f'{OUT}/win/{k}{c}.png').convert('RGB').resize((N, N)), ((c % 4) * N, (c // 4) * N))
            S.save(f'{OUT}/{n}.png')
        print('SHEETS')
