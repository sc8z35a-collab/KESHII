"""Does anything hang in the air? afloat.pieces(P, body, first): the new pieces (triangles from `first` on) that touch nothing that leads to the ground."""
import numpy as np
def pieces(P, body, first, step=.016):
    n = body.max() + 1; out = []; key = []; who = []; P = P.copy(); base = P.reshape(-1, 3).min(0) - 1; near = np.ones(len(P), bool)
    lo, hi = P[first:].reshape(-1, 3).min(0) - .1, P[first:].reshape(-1, 3).max(0) + .1; near[:first] = ((P[:first].max(1) > lo) & (P[:first].min(1) < hi)).all(1); idx = np.where(near)[0]; r = np.random.RandomState(1)
    a = np.linalg.norm(np.cross(P[idx, 1] - P[idx, 0], P[idx, 2] - P[idx, 0]), axis=1) / 2; k = np.minimum(np.ceil(a / step ** 2 * 2.2).astype(int) + 3, 60000)
    for part in np.array_split(np.arange(len(idx)), max(1, int(k.sum() // 8000000) + 1)):
        t = np.repeat(idx[part], k[part]); u = r.rand(len(t), 2); f = u.sum(1) > 1; u[f] = 1 - u[f]; q = P[t, 0] + u[:, :1] * (P[t, 1] - P[t, 0]) + u[:, 1:] * (P[t, 2] - P[t, 0]); c = np.concatenate([P[idx[part]].reshape(-1, 3), q]); b = np.concatenate([np.repeat(body[idx[part]], 3), body[t]]); v = np.floor((c - base) / step).astype(np.int64); h = v[:, 0] * 4000003 + v[:, 1] * 40009 + v[:, 2]; e = np.unique(np.stack([h, b], 1), axis=0); key.append(e[:, 0]); who.append(e[:, 1])
    e = np.unique(np.stack([np.concatenate(key), np.concatenate(who)], 1), axis=0); h, b = e.T; up = np.arange(n); pairs = []
    D = [(0, 0, 0), (1, 0, 0), (0, 1, 0), (0, 0, 1), (1, 1, 0), (1, 0, 1), (0, 1, 1), (1, -1, 0), (1, 0, -1), (0, 1, -1)]; uh, s = np.unique(h, return_index=True); rep = b[s]
    w = np.searchsorted(uh, h); pairs.append(np.stack([b, rep[w]], 1))
    for d in D[1:]:
        t = uh + d[0] * 4000003 + d[1] * 40009 + d[2]; j = np.searchsorted(uh, t); j = np.minimum(j, len(uh) - 1); ok = uh[j] == t; pairs.append(np.stack([rep[ok], rep[j[ok]]], 1))
    E = np.unique(np.concatenate(pairs), axis=0)
    while True:
        m = np.minimum(up[E[:, 0]], up[E[:, 1]]); new = up.copy(); np.minimum.at(new, E[:, 0], m); np.minimum.at(new, E[:, 1], m); new = new[new]
        if (new == up).all(): break
        up = new
    ground = up[body[:first]]; g = np.bincount(ground, minlength=n).argmax(); return [i for i in np.unique(body[first:]) if up[i] != g], up
if __name__ == '__main__':
    import sys, again
    w, first, body = again.make(sys.argv[1]); old = w.bodies(among=np.arange(len(w.P)) < first)[:first]; b = np.concatenate([old, body + old.max() + 1]); bad, up = pieces(w.P, b, first); print(len(bad), 'of', len(np.unique(body)), 'pieces hang in the air')
    seen = {}
    for i in bad: p = w.P[b == i].reshape(-1, 3); seen.setdefault(up[i], []).append((i, p.min(0).round(2), p.max(0).round(2), int(w.M[b == i][0])))
    for k, v in list(seen.items())[:60]: lo = np.min([q[1] for q in v], 0); hi = np.max([q[2] for q in v], 0); print(len(v), 'material', v[0][3], 'from', lo.round(2).tolist(), 'to', hi.round(2).tolist())
