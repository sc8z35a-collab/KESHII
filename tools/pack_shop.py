# Packs the shop pictures rendered by tools/blender/props.py pics into assets/shop.ktex (4 x 4 cells).
#   pack_shop.py <folder with pic_*.png>
import os, sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
from texio import write_tex, down

CELL = 384
NAMES = ['noodle', 'drink', 'eraser', 'sleeve', 'tank2', 'tank3', 'tank4', 'feeder', 'needles', 'blade', 'cover', 'pellets', 'watchcam', 'tank1']
a = np.zeros((4 * CELL, 4 * CELL, 4), np.float32)
for i, n in enumerate(NAMES):
    im = Image.open(f'{sys.argv[1]}/pic_{n}.png').convert('RGBA')
    q = np.asarray(im, np.float32) / 255
    q[..., :3] *= q[..., 3:]                                     # no dark fringes when scaled
    im = [np.asarray(Image.fromarray(q[..., c]).resize((CELL - 8, CELL - 8), Image.LANCZOS)) for c in range(4)]
    q = np.clip(np.stack(im, -1), 0, 1)
    q[..., :3] = np.clip(q[..., :3] / np.maximum(q[..., 3:], 1e-3), 0, 1)
    y, x = i // 4 * CELL + 4, i % 4 * CELL + 4
    a[y:y + CELL - 8, x:x + CELL - 8] = q
write_tex(os.path.join(HERE, '..', 'assets', 'shop.ktex'), a, 'bc7')
print(a.shape)
