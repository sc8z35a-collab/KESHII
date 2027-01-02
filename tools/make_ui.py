"""Digits and icons as one distance-field atlas, plus the C++ table that finds them.

usage: python3 make_ui.py <font.ttf> <japanese font.ttf>
The second font is only needed for the one label there is, on the screen of the phone (sheet A-8, no. 7).
"""
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
try: from scipy.ndimage import distance_transform_edt
except ImportError:
    def distance_transform_edt(a):
        n = a.shape[0]; i = np.arange(n, dtype=np.float32); q = (i[:, None] - i) ** 2; g = np.stack([(q + np.where(r, 1e9, 0).astype(np.float32)).min(1) for r in a]); return np.sqrt(np.stack([(q + c).min(1) for c in g.T], 1))

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
from texio import write_tex

A = os.environ.get('KESHII_ASSETS', os.path.join(HERE, '..', 'assets'))
S = 640              # drawing size of one cell
CELL, COLS = 128, 12
MARGIN = 14          # cell units (of 100) left for the soft edge
SPREAD = 11          # distance, in cell units, that maps to 0.5


class Pen:
    """100 x 100 units inside the margin; w: stroke width."""
    def __init__(self):
        self.im = Image.new('L', (S, S), 0)
        self.d = ImageDraw.Draw(self.im)
        self.k = S * (100 - 2 * MARGIN) / 100 / 100
        self.o = S * MARGIN / 100

    def p(self, x, y): return (self.o + x * self.k, self.o + y * self.k)

    def line(self, pts, w=8, c=255, closed=False):
        q = [self.p(*a) for a in pts]
        if closed: q.append(q[0])
        self.d.line(q, fill=c, width=int(w * self.k), joint='curve')
        r = w * self.k / 2
        for x, y in q: self.d.ellipse([x - r, y - r, x + r, y + r], fill=c)

    def poly(self, pts, c=255, r=0):
        self.d.polygon([self.p(*a) for a in pts], fill=c)
        if r: self.line(pts, r, c, True)

    def disc(self, x, y, r, c=255, ry=None):
        a, b = self.p(x - r, y - (ry or r)), self.p(x + r, y + (ry or r))
        self.d.ellipse([a[0], a[1], b[0], b[1]], fill=c)

    def ring(self, x, y, r, w=8, ry=None):
        self.disc(x, y, r + w / 2, 255, ry and ry + w / 2)
        self.disc(x, y, r - w / 2, 0, ry and ry - w / 2)

    def arc(self, x, y, r, a0, a1, w=8, c=255):
        n = max(8, int(abs(a1 - a0) / 5))
        self.line([(x + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), y + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)], w, c)

    def box(self, x0, y0, x1, y1, r=6, c=255):
        a, b = self.p(x0, y0), self.p(x1, y1)
        self.d.rounded_rectangle([a[0], a[1], b[0], b[1]], r * self.k, fill=c)

    def frame(self, x0, y0, x1, y1, r=8, w=8):
        self.box(x0, y0, x1, y1, r)
        self.box(x0 + w, y0 + w, x1 - w, y1 - w, max(r - w, 1), 0)


def arrow(p, x, y, dx, dy, h=16, w=8, back=None):
    l = math.hypot(dx, dy)
    ux, uy = dx / l, dy / l
    if back: p.line([(x - ux * back, y - uy * back), (x, y)], w)
    p.line([(x - ux * h - uy * h, y - uy * h + ux * h), (x, y), (x - ux * h + uy * h, y - uy * h - ux * h)], w)


I = {}


def icon(f):
    I[f.__name__] = f
    return f


@icon
def Lens(p): p.ring(42, 42, 30, 10); p.line([(66, 66), (92, 92)], 13)
@icon
def Carton(p):
    p.poly([(50, 4), (94, 24), (94, 72), (50, 96), (6, 72), (6, 24)], 255, 6)
    p.line([(8, 27), (50, 47), (92, 27)], 6, 0); p.line([(50, 47), (50, 96)], 6, 0); p.line([(29, 15), (72, 36), (72, 50)], 5, 0)
@icon
def Pit(p):
    p.box(6, 58, 94, 94, 8); p.box(22, 58, 78, 82, 4, 0)
    p.line([(50, 6), (50, 60)], 11); arrow(p, 50, 66, 0, 1, 19, 11)
@icon
def Scissors(p):
    p.ring(24, 78, 14, 9); p.ring(76, 78, 14, 9)
    p.line([(33, 67), (70, 6)], 10); p.line([(67, 67), (30, 6)], 10); p.disc(50, 39, 3.6, 0)
@icon
def Cloth(p):
    p.poly([(8, 34), (62, 12), (94, 48), (84, 84), (34, 92), (14, 70)], 255, 8)
    p.line([(24, 40), (60, 26)], 5, 0); p.line([(28, 58), (78, 42)], 5, 0); p.line([(38, 76), (80, 62)], 5, 0)
@icon
def Knife(p):
    p.poly([(2, 98), (10, 74), (36, 48), (50, 62), (22, 90)], 255, 2); p.line([(20, 66), (32, 78)], 4, 0); p.line([(30, 56), (42, 68)], 4, 0)
    p.poly([(40, 40), (60, 60), (97, 23), (77, 3)], 255, 8); p.line([(60, 40), (80, 20)], 7, 0)
@icon
def Pause(p): p.box(20, 10, 41, 90, 6); p.box(59, 10, 80, 90, 6)
@icon
def Play(p): p.poly([(24, 10), (90, 50), (24, 90)], 255, 10)
@icon
def Sound(p):
    p.poly([(6, 36), (24, 36), (48, 14), (48, 86), (24, 64), (6, 64)], 255, 5); p.arc(50, 50, 22, -45, 45, 8); p.arc(50, 50, 40, -45, 45, 8)
@icon
def Mute(p):
    p.poly([(6, 36), (24, 36), (48, 14), (48, 86), (24, 64), (6, 64)], 255, 5); p.line([(64, 36), (92, 64)], 9); p.line([(92, 36), (64, 64)], 9)
@icon
def Shake(p):
    p.frame(32, 8, 68, 92, 8, 8); p.line([(16, 26), (8, 38), (16, 50), (8, 62), (16, 74)], 7); p.line([(84, 26), (92, 38), (84, 50), (92, 62), (84, 74)], 7)
@icon
def Exit(p):
    p.line([(56, 8), (12, 8), (12, 92), (56, 92)], 11); p.line([(38, 50), (88, 50)], 11); arrow(p, 92, 50, 1, 0, 20, 11)
@icon
def Food(p):
    p.poly([(14, 30), (86, 30), (74, 94), (26, 94)], 255, 5); p.line([(10, 28), (90, 28)], 9); p.line([(24, 52), (77, 52)], 5, 0); p.line([(27, 70), (74, 70)], 5, 0)
    p.line([(34, 14), (40, 4)], 6); p.line([(50, 14), (56, 4)], 6); p.line([(66, 14), (72, 4)], 6)
@icon
def Drink(p):
    p.box(40, 2, 60, 16, 3); p.poly([(42, 18), (58, 18), (72, 36), (72, 90), (28, 90), (28, 36)], 255, 8); p.box(28, 48, 72, 70, 1, 0); p.box(24, 53, 76, 65, 1)
@icon
def Rubber(p):
    p.box(26, 4, 74, 96, 7); p.box(18, 40, 82, 98, 5); p.line([(26, 40), (74, 40)], 5, 0)
    p.disc(40, 20, 4, 0); p.disc(60, 20, 4, 0); p.line([(43, 31), (57, 31)], 4, 0)
@icon
def Coat(p):
    p.box(18, 14, 82, 94, 6); p.poly([(34, 50), (50, 34), (66, 50), (66, 60), (50, 44), (34, 60)], 0); p.poly([(34, 74), (50, 58), (66, 74), (66, 84), (50, 68), (34, 84)], 0)
    p.box(28, 4, 72, 12, 3)
@icon
def Tank(p):
    p.poly([(8, 34), (26, 12), (94, 12), (76, 34)], 255, 3); p.poly([(15, 32), (28, 17), (85, 17), (73, 32)], 0); p.frame(6, 32, 76, 92, 4, 7); p.poly([(76, 34), (94, 12), (94, 70), (76, 92)], 255, 3); p.poly([(80, 37), (90, 25), (90, 68), (80, 80)], 0)
@icon
def Feeder(p):
    p.box(28, 2, 72, 14, 5); p.frame(28, 14, 72, 62, 3, 7); p.box(35, 34, 65, 56, 1); p.poly([(28, 64), (72, 64), (92, 84), (92, 96), (8, 96), (8, 84)], 255, 3); p.line([(22, 84), (78, 84)], 5, 0)
@icon
def Moon(p): p.disc(48, 50, 44); p.disc(68, 36, 36, 0)
@icon
def Phone(p): p.box(26, 2, 74, 98, 9); p.box(32, 14, 68, 82, 2, 0); p.disc(50, 90, 3.6, 0)
@icon
def Coin(p):
    p.disc(50, 50, 46); p.line([(34, 24), (50, 50), (66, 24)], 8, 0); p.line([(50, 50), (50, 78)], 8, 0); p.line([(36, 54), (64, 54)], 6, 0); p.line([(36, 66), (64, 66)], 6, 0)
@icon
def Pocket(p):
    p.poly([(10, 12), (90, 12), (90, 62), (50, 94), (10, 62)], 255, 7); p.line([(12, 28), (88, 28)], 5, 0); p.line([(22, 28), (22, 58), (50, 80), (78, 58), (78, 28)], 4, 0)
@icon
def Shape(p):
    p.box(30, 20, 70, 80, 4)
    for a, b in ((0, 0), (1, 0), (0, 1), (1, 1)):
        x, y, sx, sy = 6 + 88 * a, 6 + 88 * b, 1 - 2 * a, 1 - 2 * b
        p.line([(x, y + 20 * sy), (x, y), (x + 20 * sx, y)], 8)
@icon
def Tough(p):
    q = []
    for i in range(16):
        a, r = i * math.pi / 8 - math.pi / 2, 47 if i % 2 == 0 else 27
        q.append((50 + r * math.cos(a), 50 + r * math.sin(a)))
    p.poly(q, 255, 4); p.disc(50, 50, 11, 0)
@icon
def Pull(p): p.line([(22, 50), (78, 50)], 11); arrow(p, 96, 50, 1, 0, 20, 11); arrow(p, 4, 50, -1, 0, 20, 11); p.box(44, 26, 56, 74, 3)
@icon
def Loss(p): p.poly([(24, 6), (76, 6), (76, 52), (64, 44), (52, 58), (38, 46), (24, 56)], 255, 4); p.poly([(24, 70), (38, 60), (52, 72), (64, 58), (76, 66), (76, 96), (24, 96)], 255, 4)
@icon
def Check(p): p.line([(8, 54), (38, 84), (92, 18)], 15)
@icon
def Cross(p): p.line([(14, 14), (86, 86)], 15); p.line([(86, 14), (14, 86)], 15)
@icon
def Lock(p): p.ring(50, 34, 21, 10); p.box(16, 42, 84, 96, 8); p.disc(50, 64, 7, 0); p.line([(50, 66), (50, 80)], 6, 0)
@icon
def Camera(p):
    p.poly([(6, 22), (70, 10), (78, 46), (14, 58)], 255, 6); p.poly([(80, 18), (94, 14), (99, 38), (85, 42)], 255, 3); p.line([(40, 56), (40, 86), (14, 86)], 9); p.box(4, 72, 14, 98, 3); p.disc(24, 40, 5, 0)
@icon
def Eye(p):
    p.poly([(50 + 48 * math.cos(a) * (1 if abs(math.cos(a)) < 0.96 else 1), 50 + 30 * math.sin(a) * abs(math.sin(a)) ** 0.25) for a in np.linspace(0, 2 * math.pi, 60)], 255, 2)
    p.disc(50, 50, 20, 0); p.disc(50, 50, 11)
@icon
def Tape(p): p.ring(42, 44, 27, 24); p.line([(42, 86), (92, 86)], 11); p.line([(92, 80), (92, 94)], 5)
@icon
def Stamp(p): p.disc(50, 18, 15); p.poly([(43, 28), (57, 28), (62, 56), (38, 56)], 255, 3); p.box(14, 56, 86, 76, 5); p.box(10, 84, 90, 94, 2)
@icon
def Bin(p):
    p.poly([(18, 28), (82, 28), (74, 96), (26, 96)], 255, 4); p.line([(10, 20), (90, 20)], 9); p.line([(38, 9), (62, 9)], 8)
    for x, y in ((37, 39), (50, 50), (63, 61)): p.line([(x, 42), (x if x == 50 else (39 if x < 50 else 61), 84)], 5, 0)
@icon
def House(p): p.poly([(50, 6), (96, 50), (82, 50), (82, 94), (18, 94), (18, 50), (4, 50)], 255, 4); p.box(40, 58, 60, 96, 2, 0)
@icon
def Medic(p): p.box(8, 8, 92, 92, 12); p.box(41, 22, 59, 78, 2, 0); p.box(22, 41, 78, 59, 2, 0)
@icon
def Left(p): p.line([(66, 10), (26, 50), (66, 90)], 14)
@icon
def Right(p): p.line([(34, 10), (74, 50), (34, 90)], 14)
@icon
def Plus(p): p.line([(50, 12), (50, 88)], 14); p.line([(12, 50), (88, 50)], 14)
@icon
def Minus(p): p.line([(12, 50), (88, 50)], 14)
@icon
def Cart(p):
    p.line([(4, 12), (20, 12), (34, 66), (82, 66)], 9); p.poly([(24, 24), (94, 24), (84, 54), (32, 54)], 255, 4); p.disc(40, 85, 9); p.disc(76, 85, 9)
@icon
def Jar(p):
    p.box(22, 2, 78, 16, 4); p.frame(16, 20, 84, 96, 12, 8)
    for x, y in ((34, 80), (48, 84), (62, 80), (40, 68), (56, 70), (66, 66), (34, 58), (50, 57)): p.disc(x, y, 6.4)
@icon
def Finger(p):
    p.line([(40, 12), (40, 56)], 17); p.line([(56, 44), (56, 60)], 15); p.line([(71, 48), (71, 62)], 14); p.line([(84, 54), (84, 66)], 13)
    p.poly([(31, 50), (90, 56), (90, 74), (78, 97), (44, 97), (12, 66), (20, 58), (32, 68)], 255, 7)
    p.line([(48.5, 48), (48.5, 62)], 3.4, 0); p.line([(63.5, 50), (63.5, 64)], 3.4, 0); p.line([(77.5, 54), (77.5, 66)], 3.4, 0)
@icon
def Boot(p): p.poly([(30, 4), (62, 4), (62, 48), (94, 62), (96, 82), (30, 82)], 255, 5); p.box(26, 88, 98, 98, 2)
@icon
def Drop(p):
    p.disc(50, 62, 32); p.poly([(50, 2), (76, 44), (24, 44)], 255, 5)
@icon
def Clock(p): p.ring(50, 50, 42, 9); p.line([(50, 24), (50, 50), (68, 62)], 9)
@icon
def Sun(p):
    p.disc(50, 50, 22)
    for i in range(8):
        a = i * math.pi / 4
        p.line([(50 + 34 * math.cos(a), 50 + 34 * math.sin(a)), (50 + 45 * math.cos(a), 50 + 45 * math.sin(a))], 9)
@icon
def Skull(p):
    p.disc(50, 42, 40); p.box(28, 62, 72, 94, 6); p.disc(34, 46, 10, 0); p.disc(66, 46, 10, 0); p.poly([(50, 58), (56, 70), (44, 70)], 0)
    for x in (41, 50, 59): p.line([(x, 80), (x, 95)], 4, 0)
@icon
def Up(p): p.line([(50, 92), (50, 16)], 12); arrow(p, 50, 8, 0, -1, 24, 12)
@icon
def Turn(p): p.arc(50, 50, 38, -60, 210, 10); arrow(p, 71, 17, -0.9, -0.55, 17, 10)

@icon
def Door(p):            # two leaves standing open
    p.frame(28, 10, 72, 92, 3, 6); p.poly([(28, 10), (4, 22), (4, 100), (28, 92)], 255, 3); p.poly([(72, 10), (96, 22), (96, 100), (72, 92)], 255, 3)
    p.line([(20, 46), (20, 62)], 5, 0); p.line([(80, 46), (80, 62)], 5, 0)
@icon
def Hatch(p):           # the lid of the glass house, raised
    p.poly([(8, 46), (90, 8), (95, 18), (13, 56)], 255, 3); p.frame(8, 54, 92, 96, 4, 7); p.line([(50, 96), (50, 62)], 7); arrow(p, 50, 58, 0, -1, 15, 8)
@icon
def Drape(p):
    p.poly([(14, 10), (86, 10), (98, 92), (84, 84), (70, 94), (57, 84), (43, 94), (30, 84), (16, 94), (2, 88)], 255, 5)
    p.line([(33, 26), (27, 72)], 4.5, 0); p.line([(50, 26), (50, 74)], 4.5, 0); p.line([(67, 26), (73, 72)], 4.5, 0)
@icon
def Needle(p):
    p.line([(10, 90), (70, 30)], 7); p.poly([(66, 26), (74, 34), (98, 2)], 255, 1); p.disc(15, 85, 10); p.line([(12, 88), (18, 82)], 4, 0)
@icon
def Dagger(p):
    p.poly([(42, 58), (58, 58), (58, 22), (50, 2), (42, 18)], 255, 2); p.box(26, 58, 74, 67, 3); p.box(41, 66, 59, 97, 4); p.line([(44, 78), (56, 78)], 4, 0); p.line([(44, 87), (56, 87)], 4, 0)
@icon
def Watch(p):           # the household camera
    p.disc(50, 38, 34); p.disc(50, 38, 20, 0); p.disc(50, 38, 11); p.poly([(42, 70), (58, 70), (62, 86), (38, 86)], 255, 2); p.box(20, 84, 80, 97, 5)
@icon
def Glove(p):
    p.line([(33, 24), (33, 56)], 14); p.line([(49, 12), (49, 56)], 14); p.line([(65, 18), (65, 56)], 14); p.line([(80, 32), (80, 60)], 13); p.line([(14, 52), (30, 70)], 14)
    p.poly([(26, 50), (86, 50), (84, 74), (76, 82), (34, 82), (24, 70)], 255, 4); p.box(30, 86, 82, 98, 3)
@icon
def Wash(p):            # a tap
    p.box(6, 22, 60, 40, 4); p.line([(60, 31), (76, 34), (80, 50)], 14); p.line([(32, 22), (32, 8)], 9); p.line([(16, 6), (48, 6)], 9)
    p.disc(80, 78, 10); p.poly([(80, 58), (88, 74), (72, 74)], 255, 2); p.disc(54, 86, 6)
@icon
def Rank(p):            # chevrons
    for i in range(3): p.line([(16, 40 + i * 25), (50, 14 + i * 25), (84, 40 + i * 25)], 13)
@icon
def Rent(p):
    p.poly([(38, 4), (76, 40), (64, 40), (64, 78), (12, 78), (12, 40), (0, 40)], 255, 3); p.disc(72, 70, 30, 0); p.disc(72, 70, 25)
    p.line([(63, 56), (72, 70), (81, 56)], 5, 0); p.line([(72, 70), (72, 86)], 5, 0); p.line([(64, 74), (80, 74)], 4.5, 0)
@icon
def Rest(p):            # a day off: the cup stands on the table
    p.poly([(12, 38), (72, 38), (66, 80), (18, 80)], 255, 6); p.ring(74, 54, 12, 7); p.box(4, 88, 84, 97, 3); p.line([(30, 26), (36, 16), (30, 6)], 6); p.line([(52, 26), (58, 16), (52, 6)], 6)
@icon
def Trend(p): p.line([(4, 82), (32, 52), (52, 66), (88, 24)], 11); arrow(p, 94, 16, 0.7, -0.75, 22, 11)
@icon
def Slump(p): p.line([(4, 18), (32, 46), (52, 34), (88, 76)], 11); arrow(p, 94, 84, 0.7, 0.75, 22, 11)
@icon
def Hole(p):            # broken wall, darkness behind
    p.box(4, 4, 96, 96, 4); p.poly([(30, 96), (24, 70), (36, 52), (32, 40), (50, 30), (68, 42), (66, 56), (78, 72), (72, 96)], 0)
    p.line([(4, 28), (30, 28)], 4, 0); p.line([(70, 28), (96, 28)], 4, 0); p.line([(50, 6), (50, 26)], 4, 0); p.line([(4, 60), (22, 60)], 4, 0); p.line([(82, 60), (96, 60)], 4, 0)
@icon
def Patch(p):           # a trowel to close it
    p.poly([(4, 60), (54, 22), (62, 58), (40, 80)], 255, 4); p.line([(58, 40), (72, 38), (80, 26)], 7); p.poly([(76, 28), (86, 34), (100, 10), (88, 2)], 255, 4); p.box(4, 88, 96, 97, 2)
@icon
def Audit(p):           # the visitor from the head office
    p.disc(50, 20, 17); p.poly([(18, 96), (22, 52), (40, 42), (60, 42), (78, 52), (82, 96)], 255, 4); p.poly([(42, 42), (58, 42), (50, 74)], 0); p.poly([(47, 46), (53, 46), (55, 66), (50, 73), (45, 66)], 255, 1)
@icon
def Mould(p):
    for x, y, r in ((34, 36, 20), (62, 28, 13), (70, 56, 18), (40, 70, 15), (17, 60, 8), (56, 88, 8), (88, 32, 7), (18, 14, 6)): p.disc(x, y, r)
    for x, y, r in ((30, 32, 6), (42, 42, 4), (70, 56, 6), (40, 70, 4)): p.disc(x, y, r, 0)
@icon
def Boost(p):           # both prices and orders are up: a heart over the counter
    p.disc(30, 34, 24); p.disc(70, 34, 24); p.poly([(8, 44), (92, 44), (50, 92)], 255, 4); p.box(46, 24, 54, 58, 1, 0); p.box(33, 37, 67, 45, 1, 0)
@icon
def Swap(p): p.line([(8, 32), (80, 32)], 10); arrow(p, 92, 32, 1, 0, 20, 10); p.line([(92, 68), (20, 68)], 10); arrow(p, 8, 68, -1, 0, 20, 10)
@icon
def Record(p): p.ring(50, 50, 40, 8); p.disc(50, 50, 24)
@icon
def Chair(p):           # the manager's chair
    p.box(24, 2, 76, 52, 10); p.box(14, 50, 86, 66, 6); p.line([(8, 34), (8, 56)], 9); p.line([(92, 34), (92, 56)], 9); p.line([(50, 66), (50, 84)], 9); p.line([(20, 94), (50, 82), (80, 94)], 8)
@icon
def Leave(p):           # everybody through the gate into the morning
    p.disc(74, 26, 17); p.line([(2, 94), (98, 94)], 8); p.box(8, 52, 22, 88, 3); p.box(30, 60, 42, 88, 3); p.box(50, 66, 60, 88, 3)


@icon
def Gun(p):
    p.poly([(4, 18), (88, 18), (96, 24), (96, 42), (4, 42)], 255, 4); p.poly([(10, 40), (44, 40), (40, 58), (30, 96), (4, 96), (14, 58)], 255, 4)
    p.arc(52, 48, 13, -20, 180, 6); p.line([(48, 42), (52, 54)], 5); p.line([(12, 26), (12, 34)], 4, 0); p.line([(20, 26), (20, 34)], 4, 0); p.line([(28, 26), (28, 34)], 4, 0)
@icon
def Broom(p):           # the pit is cleared
    p.line([(92, 6), (54, 46)], 9); p.poly([(40, 40), (62, 62), (50, 72), (30, 52)], 255, 3); p.poly([(28, 54), (48, 74), (26, 98), (2, 98), (4, 78)], 255, 3)
    p.line([(12, 88), (26, 74)], 3.5, 0); p.line([(20, 94), (36, 78)], 3.5, 0); p.line([(8, 78), (18, 68)], 3.5, 0); p.disc(66, 90, 6); p.disc(84, 84, 5); p.disc(80, 97, 4)
@icon
def Board(p):           # pinned for the durability test
    p.frame(8, 4, 92, 84, 4, 7); p.box(36, 22, 64, 74, 3); p.disc(43, 34, 3.4, 0); p.disc(57, 34, 3.4, 0); p.line([(20, 30), (40, 28)], 5); p.line([(80, 30), (60, 28)], 5); p.line([(20, 62), (40, 60)], 5); p.line([(80, 62), (60, 60)], 5)
    p.disc(18, 30, 6); p.disc(82, 30, 6); p.disc(18, 62, 6); p.disc(82, 62, 6); p.line([(30, 88), (22, 98)], 8); p.line([(70, 88), (78, 98)], 8)


@icon
def Lead(p): p.line([(14, 90), (80, 22)], 9); p.poly([(76, 14), (90, 28), (97, 5)], 255, 1); p.line([(40, 96), (58, 78)], 5); p.line([(4, 62), (22, 44)], 5)


@icon
def Putty(p): p.poly([(10, 66), (16, 40), (36, 26), (54, 30), (72, 22), (90, 40), (94, 66), (78, 86), (50, 82), (26, 88)], 255, 9); p.line([(34, 48), (48, 56), (44, 68)], 6, 0); p.line([(64, 40), (74, 52)], 6, 0)



@icon
def Bale(p):
    p.poly([(8, 30), (92, 30), (92, 78), (8, 78)], 255, 6)
    for x in (30, 70): p.line([(x, 26), (x, 82)], 6, 0)
    for a, b in (((12, 42), (26, 40)), ((36, 40), (64, 44)), ((74, 48), (90, 46)), ((12, 60), (26, 64)), ((38, 58), (62, 62)), ((74, 64), (88, 62))): p.line([a, b], 4, 0)
    p.line([(8, 34), (1, 24)], 4); p.line([(92, 40), (99, 32)], 4); p.line([(92, 70), (99, 78)], 4); p.line([(8, 66), (1, 74)], 4)


@icon
def Mikan(p):
    p.disc(50, 56, 38); p.poly([(50, 18), (62, 4), (78, 8), (66, 20)], 255, 2)
    for a in range(0, 360, 45): p.line([(50, 56), (50 + 31 * math.cos(math.radians(a)), 56 + 31 * math.sin(math.radians(a)))], 4, 0)


@icon
def Pod(p):
    p.frame(8, 22, 92, 90, 4, 7); p.line([(8, 22), (92, 22)], 11); p.disc(35, 58, 0.1); p.box(24, 48, 40, 82, 3); p.box(58, 48, 74, 82, 3); p.line([(42, 12), (58, 12)], 8)


@icon
def Heater(p):
    p.frame(10, 8, 90, 82, 6, 8); p.line([(24, 28), (76, 28)], 8); p.line([(24, 45), (76, 45)], 8); p.line([(24, 62), (76, 62)], 8); p.line([(22, 84), (22, 97)], 9); p.line([(78, 84), (78, 97)], 9)


@icon
def Kin(p):
    p.poly([(50, 94), (8, 50), (8, 28), (24, 14), (40, 18), (50, 30), (60, 18), (76, 14), (92, 28), (92, 50)], 255, 4); p.box(28, 38, 42, 66, 3, 0) if False else p.line([(35, 42), (35, 60)], 11, 0); p.line([(65, 42), (65, 60)], 11, 0)


@icon
def Ghost(p):           # only looking on
    p.poly([(2, 50), (24, 28), (50, 20), (76, 28), (98, 50), (76, 72), (50, 80), (24, 72)], 255, 4); p.disc(50, 50, 21, 0); p.disc(50, 50, 12); p.line([(14, 92), (86, 8)], 7) if False else None


@icon
def Lantern(p):         # its life passes before its eyes
    p.line([(50, 4), (50, 16)], 6); p.poly([(30, 16), (70, 16), (78, 28), (22, 28)]); p.poly([(24, 34), (76, 34), (76, 78), (24, 78)], 255, 6)
    p.disc(50, 53, 9); p.poly([(36, 74), (40, 62), (60, 62), (64, 74)]); p.poly([(22, 84), (78, 84), (70, 95), (30, 95)])


@icon
def Soap(p):            # a bottle with a trigger to spray from
    p.poly([(26, 44), (66, 44), (74, 60), (74, 97), (18, 97), (18, 60)], 255, 5); p.box(36, 30, 56, 46, 1); p.poly([(18, 8), (64, 8), (72, 16), (72, 30), (28, 30), (28, 20), (18, 20)], 255, 2)
    p.line([(26, 30), (20, 42)], 5); p.disc(46, 74, 10, 0); p.disc(6, 6, 3.4); p.disc(5, 17, 3.4); p.disc(9, 28, 3.4)


@icon
def Plug(p):            # the plug of a cord
    p.box(28, 4, 40, 34, 2); p.box(60, 4, 72, 34, 2); p.poly([(16, 32), (84, 32), (84, 52), (68, 70), (32, 70), (16, 52)], 255, 5); p.line([(50, 68), (50, 82), (40, 90), (24, 92), (4, 92)], 8)


@icon
def Socket(p):
    p.frame(8, 8, 92, 92, 10, 7); p.box(30, 30, 41, 62, 1); p.box(59, 30, 70, 62, 1)
@icon
def Gps(p):             # a pin, and waves from it
    p.disc(50, 34, 24); p.poly([(30, 46), (70, 46), (50, 82)], 255, 3); p.disc(50, 34, 10, 0)
    p.arc(50, 74, 34, 25, 155, 8)
@icon
def Filth(p):           # something on the floor, and what rises from it
    p.poly([(6, 90), (18, 70), (36, 74), (50, 60), (68, 72), (84, 68), (94, 90)], 255, 5)
    for x in (28, 50, 72): p.line([(x, 52), (x + 7, 41), (x - 5, 29), (x + 4, 16)], 8)
@icon
def Stress(p):          # a head with a storm in it
    p.disc(50, 44, 38); p.box(38, 72, 62, 96, 4); p.line([(60, 16), (40, 42), (60, 46), (42, 72)], 9, 0)
@icon
def Hunger(p):          # an empty bowl
    p.poly([(6, 48), (94, 48), (84, 74), (66, 88), (34, 88), (16, 74)], 255, 5); p.poly([(20, 55), (80, 55), (72, 70), (60, 79), (40, 79), (28, 70)], 0, 3); p.box(34, 88, 66, 97, 2); p.line([(36, 34), (46, 8)], 7); p.line([(54, 36), (72, 10)], 7)


def Leap(p):            # somebody over a step
    p.disc(56, 12, 11); p.line([(50, 28), (44, 54)], 14); p.line([(48, 32), (70, 40), (86, 28)], 8); p.line([(48, 32), (28, 38), (16, 54)], 8); p.line([(44, 54), (66, 60), (62, 78)], 10); p.line([(44, 54), (28, 66), (12, 62)], 10); p.box(36, 86, 100, 98, 2)
LATER = {'Leap': Leap}   # behind the three signs: the cells before them stay where they are


def sdf(im):
    a = np.asarray(im, np.float32) / 255 > 0.5
    d = distance_transform_edt(a) - distance_transform_edt(~a)
    v = np.clip(0.5 + d / (S * SPREAD / 100) * 0.5, 0, 1)
    return np.asarray(Image.fromarray((v * 255).astype(np.uint8)).resize((CELL, CELL), Image.LANCZOS))


def main(font, kana):
    cells, adv = [], []
    f = ImageFont.truetype(font, int(S * 0.94))
    asc = f.getbbox('0')
    for ch in '0123456789¥,.+−×%/':
        im = Image.new('L', (S, S), 0)
        w = f.getlength(ch)
        ImageDraw.Draw(im).text(((S - w) / 2, (S - (asc[3] - asc[1])) / 2 - asc[1]), ch, font=f, fill=255)
        cells.append(sdf(im))
        adv.append(w / S)
    capH = (asc[3] - asc[1]) / S
    for n, fn in I.items():
        p = Pen()
        fn(p)
        cells.append(sdf(p.im))
    g = ImageFont.truetype(kana, int(S * 0.70))
    for n, ch in (('Ji', '自'), ('Bun', '分'), ('No', 'の')):
        im = Image.new('L', (S, S), 0)
        ImageDraw.Draw(im).text((S / 2, S / 2), ch, font=g, fill=255, anchor='mm', stroke_width=int(S * 0.012), stroke_fill=255)
        cells.append(sdf(im))
        I[n] = None
    for n, fn in LATER.items():
        p = Pen(); fn(p); cells.append(sdf(p.im)); I[n] = None
    rows = (len(cells) + COLS - 1) // COLS
    H = (rows * CELL + 3) // 4 * 4
    at = np.zeros((H, COLS * CELL), np.uint8)
    for i, c in enumerate(cells): at[i // COLS * CELL:(i // COLS + 1) * CELL, i % COLS * CELL:(i % COLS + 1) * CELL] = c
    Image.fromarray(at).save(os.path.join(os.environ.get('KESHII_TMP', '/tmp'), 'ui.png'))
    write_tex(f'{A}/ui.ktex', at.astype(np.float32)[..., None] / 255, 'bc4')
    with open(os.path.join(HERE, '..', 'native', 'src', 'game', 'icons.h'), 'w') as o:
        o.write('// Generated by tools/make_ui.py. Cells of assets/ui.ktex.\n#pragma once\n\nenum class Icon : int {\n    Digits = 0, Yen = 10, Comma, Dot, Add, Sub, Times, Percent, Slash,\n    ')
        o.write(', '.join(n + (f' = {len(adv)}' if i == 0 else '') for i, n in enumerate(I)))
        o.write(f', Count\n}};\nconstexpr int ICON_COLS = {COLS}, ICON_ROWS = {rows}, GLYPHS = {len(adv)};\n')
        o.write(f'constexpr float ICON_MARGIN = {MARGIN / 100:.3f}f;      // share of a cell around the drawing\nconstexpr float GLYPH_CAP = {capH:.4f}f;        // digit height as a share of a cell\n')
        o.write('constexpr float GLYPH_ADV[GLYPHS] = {' + ', '.join(f'{x:.4f}f' for x in adv) + '};\n')
    print(len(cells), 'cells', at.shape, 'cap', capH)


def patch():
    """only the cells of LATER, into the sheet as it is"""
    d = open(f'{A}/ui.ktex', 'rb').read(); w, h, mips = np.frombuffer(d, '<u4', 3, 12); at = 32 + 8 * int(mips); b = np.frombuffer(d, np.uint8, int(w * h // 2), at).reshape(-1, 8); r = b[:, :2].astype(np.float32); g = r[:, 0] > r[:, 1]
    bits = sum(b[:, 2 + k].astype(np.uint64) << np.uint64(8 * k) for k in range(6)); pal = np.zeros((len(b), 8), np.float32); pal[:, :2] = r; pal[:, 7] = np.where(g, 0, 255)
    for i in range(1, 7): pal[:, i + 1] = np.where(g, ((7 - i) * r[:, 0] + i * r[:, 1]) / 7, ((5 - i) * r[:, 0] + i * r[:, 1]) / 5 if i < 5 else (0 if i == 5 else 255))
    o = np.stack([pal[np.arange(len(b)), ((bits >> np.uint64(3 * i)) & np.uint64(7)).astype(int)] for i in range(16)], 1); im = o.reshape(h // 4, w // 4, 4, 4).transpose(0, 2, 1, 3).reshape(h, w)
    import re; e = open(os.path.join(HERE, '..', 'native', 'src', 'game', 'icons.h')).read(); first = 18 + [x.split('=')[0].strip() for x in e[e.index('Lens'):e.index('}')].split(',')].index('No') + 1
    for k, fn in enumerate(LATER.values()): p = Pen(); fn(p); i = first + k; im[i // COLS * CELL:(i // COLS + 1) * CELL, i % COLS * CELL:(i % COLS + 1) * CELL] = sdf(p.im)
    Image.fromarray(im.astype(np.uint8)).save('/tmp/ui.png'); write_tex(f'{A}/ui.ktex', im.astype(np.float32)[..., None] / 255, 'bc4'); print('cells from', first)


if __name__ == '__main__':
    if sys.argv[1] == 'patch': patch(); sys.exit()
    main(sys.argv[1], sys.argv[2])
