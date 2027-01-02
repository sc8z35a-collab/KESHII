"""The cars' skin (A-74: "the quality of the cars"): paint with flakes of metal under a clear coat, windows one hardly sees through, polished trims.
Writes the records of assets/living.kwld as they shall be; may be run again."""
import os, struct
F = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'assets', 'living.kwld'); d = bytearray(open(F, 'rb').read()); nV, nI, nC, nM = struct.unpack_from('<4I', d, 8); o = 32 + nV * 32 + nI * 4 + nC * 16
NEW = {39: dict(t=(.98, .98, .98), ra=.34, metal=.42, coat=1.0), 40: dict(t=(.085, .10, .098)), 48: dict(ra=.42, coat=.35), 52: dict(ra=.18, coat=1.0), 55: dict(t=(.62, .63, .65), ra=.20, metal=1.0, coat=.8), 49: dict(ra=.62, coat=.10), 56: dict(t=(.42, .41, .40), ra=.30)}
for i, q in NEW.items():
    if 't' in q: struct.pack_into('<3f', d, o + 128 * i, *q['t'])
    for k, at in (('ra', 16), ('metal', 17), ('coat', 29)):
        if k in q: struct.pack_into('<f', d, o + 128 * i + 4 * at, q[k])
open(F, 'wb').write(d)
