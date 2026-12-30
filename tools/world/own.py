"""The owner's own surfaces by name (cut from the picture sheets by own_tex.py): name:width in metres of the piece shown."""
from kit import *

OWN_SRC = SRC + '/own'
_T = dict(
    t1_000='thatch:1.4 rubble:1.8 olddoor:1 track:2 logs:1.6 wicker:.5 sack:.7 terraold:.9 straw:.9',
    t1_001='kerbpic:1.6 roadyellow:2.4 ironplate:.8 concstain:2.4 concspall:1.6 brickdark:1.2 corrh:1.2 tactdots:.6 concledge:1.6',
    t1_002='coal:1.2 ore:1.5 sandst:2 gravdirt:1.2 redrock:2 pebblesand:1 gravcoarse:.9 slatewall:2 lavagrav:.8',
    t1_003='rustflower:.8 ropecoil:.8 plankgrey:1.4 pebbles:.7 chain:.7 patinaplates:1.5 plankblue:1.2 barnacle:1 canvasbtn:.5',
    t1_004='rustblue:1.4 mossconc:2 tilecrack:.9 hatch:.7 louver:.7 rustdiamond:.6 plankmoss:1.2 mossplaster:2 lichenconc:2',
    t1_005='wetplank:1.2 mossblock:1.6 greenrivet:1 mosswall:1.6 rustrivet:.8 mud:1.2 ropespiral:.8 mossgrey:2 darkwood:1',
    t1_006='peelplaster:1.6 brickpeel:1.2 crumble:1.6 peelgreen:1.6 mouldconc:2 concpatch:2 tilecream:.9 dirtleaf:1.2 mossconc2:2',
    t1_007='sleepers:1.4 darkgravel:.9 rustdiamond2:.6 plankdark:1.2 darkasph:1.5 slaterock:1.6 woodgate:1.2 browndirt:1.4 rivetpeel:1',
    t2_000='leaves_br:.8 ivy:.9 needles:.8 litter:.9 fern:.9 clover:.9 dryfern:.9 shrub:.8 leaves_au:.9',
    t2_001='soil:1.2 sandydirt:1.5 humus:1.2 redclay:1.5 sandymud:1.5 loam:1.2 crackmud:1.2 gravsoil:1.2 mosssoil:1.4',
    t2_002='sky0:1 sky1:1 sky2:1 sky3:1 sky4:1 sky5:1 sky6:1 sky7:1 sky8:1',
    t2_003='tilewhite:.8 peelturq:1.2 brickred:1 pebbledash:1.2 peelcream:1.6 checker:.9 asphcrack:1.6 tinceil:1 concpanel:2.4',
    t2_004='plankgrey2:1.2 shingle:1.4 plankred:1.2 bark:.8 charred:1.4 logsbrown:1.4 weave:.5 floorboards:1.4 endgrain:.9',
    t2_005='crackmud2:1.2 forestfloor:1.2 lichen:.8 pebbles2:.7 sandrock:2 mosssoil2:1.2 lava:1 sandripple:1.2 cliff:2',
    t2_006='corrrust:1.4 rivetplate:.8 bluedoor:1.4 expanded:.35 patina:1.4 beams:1.2 hazard:.9 manhole:.75 diamondworn:.6',
    t2_007='cobbles:1.2 herring_brick:.9 stonedark:1.4 stonewhite:1.4 flagstones:1.6 stonegrey:1.6 rooftile_red:1.4 setts:.9 plasterstone:2',
    t3_000='paperpeel:1.6 parquet:1 plasterstain:1.8 checkgreen:.9 rotwood:1.2 lath:1.6 damask:1.2 tinrust:1 brickburnt:1.2',
    t3_001='leather:.7 canvasgreen:.6 denim:.5 woolgrey:.5 quilt:.5 carpet:1.2 clothcream:.7 corduroy:.5 linengrey:.5',
    t3_002='hessian:.3 plastercloth:1 linen:.4 felt:.5 oldpaper:.5 coarseweave:.25 kraft:.8 linencream:.4 cork:.8',
    t3_003='sandplaster:1.5 sand:2 crackdirt:1.6 sandstone2:2 darkearth:1.4 slate2:1.4 palecrack:1.6 concgravel:1.4 concplain:2',
    t3_004='terra:.8 mosaicwhite:.3 brickred2:.9 tileold:.7 cement1:.8 brickmaroon:1.1 terra2:.9 brickpink:1 cement2:.8',
    t3_005='plankgreyv:1.4 plankgreenv:1.4 plankbrown:1.4 laminate:1.4 yakisugi:1.6 plywood:1.2 woodgrey:1 plankdarkv:1.4 chipboard:1',
    t3_006='plasterrough:1.5 beigestone:1.6 slate3:1.6 terrazzogrey:1 stoneslab:2 greysmooth:2 marblecrack:1.4 sandstain:2 limeblock:1.6',
    t4_001='leafwall:1.1',
    t4_002='deck:1.4 boards2:1.4 pine:.9 deckgrey:1.4 charred2:1 rawwood:1 boardold:1.2 clapwhite:1.3 beech:1',
    t4_003='plasterw:2.5 plasterg:2.5 peelmint:1.4 craft:1 plasterw2:2.5 concdirty:2.4 plasterflake:1.8 plasterbeige:2.5 concsmooth:2.5',
    t4_004='ballast:.9 rail:1 sleeper:.9 concyellow:3 oldhatch:1.2 corrrust2:1.4 brickleak:1.4 asphline:3 railpoint:1.2',
    t4_005='paperpeel2:1.6 plankpeel:1.2 tinceil2:.9 beamswhite:1.4 terra3:.8 tinpanel:1 crackplaster:1.8 parquetbroken:1.1 lath2:1.6',
    t4_006='barnacle2:1 shells:.8 honeycomb:1.4 stonerough:1.8 seabed:1.2 rocklichen:1.6 sanddune:1.2 chalk:1.2 shinglebeach:.7',
    t4_007='relief1:2 inscription:2 frieze:2 travertine:1.6 terracrack:.9 basaltwall:1.5 relief2:2 flaglichen:1.6 fresco:2',
    t5_000='burlap:.4 denim2:.6 leather2:.7 canvasseam:.5 wooldark:.4 ropes:.35 hide:.8 clothcream2:.6 feltgrey:1',
    t5_001='corrred:1.2 patina2:1.4 riveted:1 galvanised:1.2 peelyellow:.9 diamond:.5 hammered:.6 bronze:1.2 perforated:.35',
    t5_003='drygrass:1.2 weeddirt:1.5 gravgrey:.8 mossdark:1.4 saltcrack:1.4 drygrass2:1.4 wetsoil:1.2 sandbeach:1.4 redgravel:1.2',
    t5_005='slabweed:2.4 asphyellow:2 slateroof:1.2 rebar:1.6 blockwall:1.2 concblotch:2 aggregate:.8 posters:1.6 drain:.6',
    t5_006='hexterra:.9 mosaicborder:1 wireglass:.8 subwayturq:.6 cement3:.6 terrazzo:.7 greenhouse:1.6 acanthus:1 mosaicslate:.35',
    t5_007='tatami:.9 kawara:1.4 earthwall:1.8 bamboo:1 komai:1.4 barkshingle:1.4 washi:.9 ishigaki:1.8 koshi:1',
    t6_000='wallpaperruin:2.4', t6_001='brickold:2.2', t6_002='plankcream:1.4', t6_003='parquet2:1.3', t6_004='plankgrey3:1.2', t6_005='cobbles2:1.6',
    t6_006='rustred:1.4 patina3:1.4 rustdark:1.4 corrhrust:1.2 rustbrown:1.4 rustturq:1.4 rustred2:1.4 brass:1.2 galvrust:1.4',
    t6_007='brickorange:1.1 rubble2:1.6 plasterpeel:1.8 setts2:1.4 concpock:1.8 flagbeige:1.8 slatetile:1.3 limebrick:1.4 brickorange2:1.1',
    t6_008='plankworn:1.3 charred3:1.2 clapwhite2:1.3 parquetsq:1.3 boards3:1.2 plankcrack:1.2 clapred:1.3 weave2:.6 rotwood2:1.2',
    t6_009='coalrock:1.5 sandlayer:2 granite:1.2 slate4:1.6 scoria:1 rockmoss:1.6 rustrock:1.6 lichen2:1 slate5:1.6')
OWN = {}
for _s, _l in _T.items():
    _l = _l.split()
    for _i, _e in enumerate(_l):
        _n, _w = _e.split(':')
        OWN[_n] = (_s if len(_l) == 1 else f'{_s}_{_i}', float(_w))
METAL = dict(diamond=.8, galvanised=.7, perforated=.6, riveted=.7, hammered=.7, bronze=.8, brass=.8, corrh=.6, corrrust=.3, corrrust2=.3, galvrust=.4)


def own(name, tint=(1, 1, 1), size=None, tag='', res=512, **k):
    """A material made of one of them; size: metres across one repeat."""
    s, w = OWN[name]
    k.setdefault('metal', METAL.get(name, 0.0))
    if 't2_002' in s:
        k.setdefault('nstr', 0.0)
    return mat('ow_' + name + tag, s, 'own', 1.0 / (size or w), tint, res=1024 if '_' not in s[3:] else res, **k)


def fit(name, sx, sz, tag='', **k):
    """uv for a picture that is shown once on a quad of that size (doors, hatches, louvres)."""
    s, w = OWN[name]
    return own(name, tag=tag, **k), (0, 0, w, w)


def samples_picture():
    """All of them side by side: the wall of the shop for building materials."""
    from PIL import Image
    p = OUT + '/samples.png'
    if not os.path.exists(p):
        c, n = 107, 19
        im = Image.new('RGB', (2048, 2048), (196, 190, 180))
        for i, (s, w) in enumerate(OWN.values()):
            im.paste(Image.open(f'{OWN_SRC}/{s}/diff.jpg').resize((c - 7, c - 7), Image.LANCZOS), (8 + (i % n) * c, 8 + (i // n) * c))
        im.save(p)
    return p


def tray_picture(which):
    """Things laid out on a table, as photographed."""
    import glob
    from PIL import Image
    p = f'{OUT}/tray{which}.png'
    if not os.path.exists(p):
        f = glob.glob(f'{SRC}/../drive/' + ('t4/000.*', 't5/002.*')[which])[0]
        Image.open(f).convert('RGB').resize((1024, 1024), Image.LANCZOS).save(p)
    return p


def bits_pictures():
    """The natural finds cut out one by one: colour and shape, four by three in a square."""
    import glob
    from PIL import Image, ImageFilter
    c, a = OUT + '/bits.png', OUT + '/bits_a.png'
    if not os.path.exists(a):
        im = Image.open(glob.glob(f'{SRC}/../drive/t5/002.*')[0]).convert('RGB').resize((1024, 1024), Image.LANCZOS)
        x = np.asarray(im, np.float32) / 255
        out, al = Image.new('RGB', (1024, 1024), (70, 60, 45)), Image.new('L', (1024, 1024), 0)
        for i in range(12):
            u, v = i % 4, i // 3 if False else i // 4
            q = x[v * 341:v * 341 + 341, u * 256:u * 256 + 256]
            edge = np.concatenate([q[:12].reshape(-1, 3), q[-12:].reshape(-1, 3)])
            bg = np.median(edge, 0)
            sat = q.max(-1) - q.min(-1)
            d = np.abs(q - bg).max(-1)
            m = ((sat > .13) | (d > .30)).astype('uint8') * 255
            from scipy import ndimage
            b = ndimage.binary_closing(ndimage.median_filter(m, 5) > 0, iterations=5 if i not in (7,) else 1)
            lb, k = ndimage.label(b)
            b = lb == 1 + np.argmax(ndimage.sum(b, lb, range(1, k + 1)))
            b = ndimage.binary_erosion(ndimage.binary_fill_holes(b) if i not in (4, 7) else b, iterations=1)
            mi = Image.fromarray(b.astype('uint8') * 255).filter(ImageFilter.GaussianBlur(.8))
            out.paste(Image.fromarray((q * 255).astype('uint8')).resize((256, 341)), (u * 256, v * 341))
            al.paste(mi, (u * 256, v * 341))
        out.save(c)
        al.save(a)
    return c, a
