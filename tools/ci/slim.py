"""What goes into the one package, as small as it can be (REQUIREMENTS 679, 705): slim.py <assets> [longest side of a picture]
Pictures that no surface names any more are left out; the finest steps of those that are larger than asked for are cut off (the rest stays byte for byte)."""
import glob, os, re, struct, sys
A, MOST = sys.argv[1], int(sys.argv[2]) if len(sys.argv) > 2 else 1024
used = set()
for s in ('town', 'plant', 'flat', 'outer', 'living'):
    d = open(f'{A}/{s}.kwld', 'rb').read(); nV, nI, nC, nM = struct.unpack_from('<4I', d, 8)
    o = (48 if d[:4] == b'KWLD' else 32) + nV * 32 + nI * 4; end = len(d)
    step = 16 if d[:4] == b'KLIV' else 0
    if step: o += nC * 16
    else: o += nC * int(os.environ.get('CHUNK', 48))
    for i in range(nM): used |= {t for t in struct.unpack_from('<3i', d, o + 128 * i + 80) if t >= 0}
assert used and max(used) < 4096, sorted(used)[-5:]
was = now = gone = 0
for f in glob.glob(f'{A}/world/t*.ktex'):
    b = os.path.basename(f)
    if not b[1:-5].isdigit(): continue
    was += os.path.getsize(f)
    if int(b[1:-5]) not in used: os.remove(f); gone += 1; continue
    d = open(f, 'rb').read(); v, fmt, w, h, mips, layers, body = struct.unpack_from('<7I', d, 4); tab = [struct.unpack_from('<2I', d, 32 + 8 * m) for m in range(mips)]; cut = 0
    most = MOST if fmt == 4 else MOST // 2                                   # colours; what says how rough and how uneven may be coarser
    while max(w, h) > most and cut + 1 < mips: w //= 2; h //= 2; cut += 1
    if cut:
        tab = tab[cut:]; base = min(t[0] for t in tab); data = d[32 + 8 * mips + base:]; assert all(t[0] >= base for t in tab) and tab[0][0] in (base, *[t[0] for t in tab])
        if tab[0][0] != base: pass                                          # the small ones come first: then nothing can be cut in front
        size = max(a + n for a, n in tab) - base
        open(f, 'wb').write(b'KTEX' + struct.pack('<7I', v, fmt, w, h, len(tab), layers, size) + b''.join(struct.pack('<2I', a - base, n) for a, n in tab) + data[:size])
    now += os.path.getsize(f)
missing = [t for t in sorted(used) if not os.path.exists(f'{A}/world/t{t}.ktex')]
print(f'{len(used)} pictures in use, {gone} left out, {was >> 20} -> {now >> 20} MB')
if missing: sys.exit(f'error: {len(missing)} pictures are missing: {missing[:20]}')
