"""Unwraps a share of the meshes in a process of its own: xatlas now and then hangs while it takes its threads down, and then
the parent ends this process and starts it again behind the last mesh it has finished. usage: unwrap_part.py in out first step"""
import pickle, sys
import numpy as np
import xatlas

src, dst, first, step = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4])
jobs = pickle.load(open(src, 'rb'))
with open(dst, 'ab') as out:
    for j in range(first, len(jobs), step):
        V, I = jobs[j]
        at = xatlas.Atlas()
        at.add_mesh(V, I)
        c = xatlas.ChartOptions()
        c.max_iterations = 1
        c.normal_seam_weight = 4.0
        po = xatlas.PackOptions()
        po.padding = 1
        po.texels_per_unit = 1.0
        po.bilinear = True
        po.create_image = False
        po.rotate_charts = True
        at.generate(c, po, False)
        vm, idx, uv = at[0]
        w, h = max(at.width, 1), max(at.height, 1)
        pickle.dump((j, uv[idx.ravel()] * np.array([w, h]), w, h), out)
        out.flush()
        del vm, idx, uv, at
print('done')
