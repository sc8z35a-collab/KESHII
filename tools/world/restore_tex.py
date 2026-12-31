"""Makes the pictures of the surfaces again that were never in the repository, without the folder they were made in.

  restore_tex.py living        t692 to t745: skins, clothes, hair and the parts of cars, for assets/living.kwld as it is (needs KESHII_MH, KESHII_SRC, KESHII_WORLD)
  restore_tex.py finer         finds out which of the committed pictures shows which photographed surface (it is compared, not guessed), fetches that
                               surface at 4K and writes the same picture four or eight times as finely
What was done is written to restored.txt, one line a picture; what could not be is in fail/surfaces.txt.
"""
import io, json, os, re, struct, sys, time, urllib.request, zipfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [HERE, HERE + '/../lib', HERE + '/../living']
import pack_world as PW
A = os.path.join(HERE, '..', '..', 'assets'); OUT = A + '/world'
done, bad = [], []

def end():
    open('restored.txt', 'a').write(''.join(l + '\n' for l in done))
    if bad: os.makedirs('fail', exist_ok=True); open('fail/surfaces.txt', 'a').write(''.join(l + '\n' for l in bad))
    print(len(done), 'made,', len(bad), 'not')

def write(i, t, r):
    """as pack_world does it"""
    PW.A = A; s = f'{PW.W}/t{i}.sig'
    if os.path.exists(s): os.remove(s)
    if os.path.exists(f'{OUT}/t{i}.ktex'): os.remove(f'{OUT}/t{i}.ktex')
    PW.one_tex((i, t, r))

def fetch(u, n=5):
    for k in range(n):
        try: return urllib.request.urlopen(urllib.request.Request(u, headers={'User-Agent': 'texture-fetch/1.0'}), timeout=180).read()
        except Exception as e:
            if getattr(e, 'code', 0) == 404 or k == n - 1: raise
            time.sleep(4 * (k + 1))

def living():
    import pack as P
    P.folk(); P.drive()
    d = open(A + '/living.kwld', 'rb').read(); _, _, nv, ni, nc, nm, nb, _ = struct.unpack_from('<4s7I', d, 0); at = 32 + nv * 32 + ni * 4 + nc * 16
    if nm != len(P.MATS): bad.append(f'living: {len(P.MATS)} materials here, {nm} in the file')
    todo = {}
    for i, k in enumerate(P.MATS[:nm]):
        q = at + i * 128; have = struct.unpack_from('<3f', d, q); want = k['glass'] or k['tint']; ix = struct.unpack_from('<3i', d, q + 80)
        if max(abs(a - b) for a, b in zip(have, want)) > 1e-3: bad.append(f"living: material {i} {k['name']} is another one in the file: {have} {want}")
        for j, t in zip(ix, PW.tex_keys(k)):
            if (j < 0) != (t is None): bad.append(f"living: material {i} {k['name']}: picture {j}, here {t}")
            elif j >= 692: todo[j] = (t, k['name'])
    for j, (t, n) in sorted(todo.items()):
        most = max(Image.open(f).size[0] for f in t[1:] if isinstance(f, str)); write(j, t, min(2048, max(most, 512))); done.append(f't{j}\t{min(2048, max(most, 512))}\t{n}')

NEAR = 'Rubber004 green_metal_rust Metal032 Metal012 Cardboard004 cracked_concrete_wall dirty_concrete worn_concrete_floor concrete_wall_008 Rubber002 WoodFloor051 Wood026 Wood049 Tatami002 wood_table_large'.split()

def small(f):
    """the 64 x 64 step of a committed picture, 0..1, and its size"""
    d = open(f, 'rb').read(); _, _, fmt, w, h, n, _, _ = struct.unpack_from('<4s7I', d, 0); at = 32 + 8 * n
    for k in range(n):
        o, l = struct.unpack_from('<II', d, 32 + 8 * k)
        if w >> k == 64 and h >> k == 64:
            return np.asarray(Image.frombytes('RGBA', (64, 64), d[at + o:at + o + l], 'bcn', (7, 'BC7')), np.float32) / 255, w, fmt
    return None, w, fmt

def set_of(name, kind, folder):
    """the pictures of a photographed surface at 4K: part -> file"""
    d = f'{folder}/{name}'; os.makedirs(d, exist_ok=True); got = {}
    if kind == 'acg':
        z = zipfile.ZipFile(io.BytesIO(fetch(f'https://ambientcg.com/get?file={name}_4K-JPG.zip')))
        for i in z.namelist():
            for q, p in (('Color', 'alb'), ('NormalGL', 'nor'), ('Roughness', 'rgh'), ('Metalness', 'met'), ('Opacity', 'opa')):
                if i.endswith(f'_{q}.jpg'): got[p] = f'{d}/{p}.jpg'; open(got[p], 'wb').write(z.read(i))
    else:
        for q, p in (('diff', 'alb'), ('nor_gl', 'nor'), ('rough', 'rgh')):
            try: b = fetch(f'https://dl.polyhaven.org/file/ph-assets/Textures/jpg/4k/{name}/{name}_{q}_4k.jpg')
            except Exception: continue
            got[p] = f'{d}/{p}.jpg'; open(got[p], 'wb').write(b)
    return got

def like(p):
    """what the 64 x 64 step of it would look like"""
    im = Image.open(p); m = 'L' if im.mode == 'L' else 'RGB'
    return np.asarray(im.convert(m).resize((512, 512), Image.LANCZOS), np.float32) / 255
def step(a):
    return a.reshape(64, 8, 64, 8, -1).mean((1, 3))

def finer():
    words = ' '.join(open(f'{HERE}/{f}').read() for f in sorted(os.listdir(HERE)) if f.endswith('.py'))
    acg = sorted(set(re.findall(r"'([A-Z][A-Za-z]+\d{3}[A-Z]?)'", words))); known = set(json.loads(fetch('https://api.polyhaven.com/assets?t=textures')))
    ph = sorted(set(re.findall(r"'([a-z]+(?:_[a-z0-9]+)+)'", words)) & known); print(len(acg), len(ph), flush=True)
    A_, B_ = {}, {}
    for i in range(692):
        s, w, fmt = small(f'{OUT}/t{i}.ktex')
        if s is not None: (A_ if fmt == 4 else B_)[i] = (s, w)
    folder = os.environ.get('RUNNER_TEMP', '/tmp') + '/hi'; used = set()
    def one(q):
        name, kind = q
        try: return name, set_of(name, kind, folder)
        except Exception as e: return name, repr(e)[:80]
    jobs = [(n, 'acg') for n in acg] + [(n, 'ph') for n in ph]
    from multiprocessing import Pool
    work = []
    with ThreadPoolExecutor(4) as pool:
        for name, got in pool.map(one, jobs):
            if isinstance(got, str): bad.append(f'{name}: {got}'); continue
            if not got: bad.append(f'{name}: nothing there at 4K'); continue
            size = 4096 if name in NEAR else 2048; hit = []
            if 'alb' in got:
                lin = step(PW.srgb2lin(like(got['alb']))); c = PW.lin2srgb(lin if lin.shape[2] == 3 else np.repeat(lin, 3, 2))
                for i, (s, w) in A_.items():
                    e = np.sqrt(((s[..., :3] - c) ** 2).mean()); cut = s[..., 3].min() < .98
                    if e < .035 and i not in used: hit.append((i, e, ('A', got['alb'], got.get('opa') if cut else None, 0), w))
            if 'nor' in got:
                n = step(like(got['nor']) * 2 - 1); n = n / np.linalg.norm(n, axis=2, keepdims=True); r = step(like(got['rgh']).reshape(512, 512, -1)[..., :1])[..., 0] if 'rgh' in got else None
                m = step(like(got['met']).reshape(512, 512, -1)[..., :1])[..., 0] if 'met' in got else None
                for i, (s, w) in B_.items():
                    if i in used or np.sqrt(((s[..., :2] * 2 - 1 - n[..., :2]) ** 2).mean()) > .06: continue
                    rough = r is not None and np.sqrt(((s[..., 2] - r) ** 2).mean()) < .12; smooth = s[..., 2].mean() > .985
                    metal = m is not None and np.sqrt(((s[..., 3] - m) ** 2).mean()) < .05 and s[..., 3].mean() < .995
                    if not rough and not smooth or not metal and s[..., 3].mean() < .995: continue
                    hit.append((i, 0, ('B', got['nor'], None if smooth and not rough else got['rgh'], got['met'] if metal else 0, None), w))
            for i, e, t, w in hit:
                used.add(i)
                if size > w: work.append((i, t, size, name))
            print(name, [h[0] for h in hit], flush=True)
    with Pool(3) as pool: pool.starmap(write, [w[:3] for w in work], chunksize=1)
    done.extend(f't{i}\t{r}\t{n}' for i, t, r, n in sorted(work))
    print('not recognised:', len(A_) + len(B_) - len(used))

if __name__ == '__main__':
    os.makedirs(PW.W, exist_ok=True)
    {'living': living, 'finer': finer}[sys.argv[1]](); end()
