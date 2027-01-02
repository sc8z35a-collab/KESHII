# Packs the shop pictures rendered by tools/blender/props.py pics into assets/shop.ktex (4 x 4 cells), the twenty erasers
# on the shelf into assets/goods.ktex (5 x 4 cells), and the two stills into assets/chair.ktex and assets/road.ktex.
#   pack_shop.py <folder with pic_*.png and still_*.png>
import os, sys
import numpy as np
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, 'lib'))
from texio import write_tex, down

def sheet(names, cols, rows, cell, out):
    a = np.zeros((rows * cell, cols * cell, 4), np.float32)
    for i, n in enumerate(names):
        q = np.asarray(Image.open(f'{sys.argv[1]}/pic_{n}.png').convert('RGBA'), np.float32) / 255
        q[..., :3] *= q[..., 3:]                                 # no dark fringes when scaled
        im = [np.asarray(Image.fromarray(q[..., c]).resize((cell - 8, cell - 8), Image.LANCZOS)) for c in range(4)]
        q = np.clip(np.stack(im, -1), 0, 1)
        q[..., :3] = np.clip(q[..., :3] / np.maximum(q[..., 3:], 1e-3), 0, 1)
        y, x = i // cols * cell + 4, i % cols * cell + 4
        a[y:y + cell - 8, x:x + cell - 8] = q
    write_tex(os.path.join(HERE, '..', 'assets', out), a, 'bc7')
    print(out, a.shape)


sheet(['noodle', 'drink', 'eraser', 'sleeve', 'tank2', 'tank3', 'tank4', 'feeder', 'needles', 'blade', 'cover', 'pellets', 'watchcam', 'tank1'], 4, 4, 384, 'shop.ktex')
sheet(['good%d' % i for i in range(20)], 5, 4, 192, 'goods.ktex')
for n in ('chair', 'road'):
    f = f'{sys.argv[1]}/still_{n}.png'
    if os.path.exists(f):
        q = np.asarray(Image.open(f).convert('RGBA').resize((2048, 1024), Image.LANCZOS), np.float32) / 255
        write_tex(os.path.join(HERE, '..', 'assets', n + '.ktex'), q, 'bc7')
        print(n)
