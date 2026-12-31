#include "sim/physics.h"

#include "sim/nature.h"

namespace phys {
void Body::mass(float m) {
    invM = m > 0 ? 1 / m : 0;
    if (m <= 0) {
        invI = {};
        return;
    }
    if (ball) { invI = vec3{1, 1, 1} * (2.5f * invM / (h.x * h.x)); return; }        // 2/5 m r^2
    vec3 s{h.x * h.x, h.y * h.y, h.z * h.z};
    // A needle or a pencil lead turns about its long axis with next to no inertia, and no solver of contacts copes with that: it is
    // given a thirtieth of what it has about the others. Nobody can see how fast a hair spins.
    const float least = std::max({s.y + s.z, s.x + s.z, s.x + s.y}) / 30;
    invI = {3 * invM / std::max(s.y + s.z, least), 3 * invM / std::max(s.x + s.z, least), 3 * invM / std::max(s.x + s.y, least)};
}
int World::add(const Body& b) {
    size_t i = 0;
    while (i < bodies.size() && bodies[i].on) i++;
    if (i == bodies.size()) bodies.push_back(b);
    else bodies[i] = b;
    bodies[i].on = true;
    return int(i);
}
void World::remove(int i) {
    if (i < 0 || i >= int(bodies.size())) return;
    bodies[size_t(i)].on = false;
    auto gone = [&](const Manifold& m) { return m.a == i || m.b == i; };
    man_.erase(std::remove_if(man_.begin(), man_.end(), gone), man_.end());
    for (auto& t : touches)
        if (t.a == i || t.b == i) {
            int o = t.a == i ? t.b : t.a;
            if (o >= 0 && o < int(bodies.size())) bodies[size_t(o)].wake();
        }
}
void World::clear() {
    bodies.clear(), man_.clear(), old_.clear(), touches.clear(), hits.clear(), support_.clear(), in_.clear();
}

namespace {
struct Poly {
    vec3 v[16];
    int n = 0;
};
// Keeps the part of the polygon with dot(nrm, p) <= d.
void clip(Poly& p, vec3 nrm, float d) {
    Poly o;
    for (int i = 0; i < p.n && o.n < 15; i++) {
        vec3 a = p.v[i], b = p.v[(i + 1) % p.n];
        float da = dot(nrm, a) - d, db = dot(nrm, b) - d;
        if (da <= 0) o.v[o.n++] = a;
        if ((da < 0) != (db < 0) && da != db && o.n < 16) o.v[o.n++] = a + (b - a) * (da / (da - db));
    }
    p = o;
}
Poly face(const Box& b, vec3 toward) {  // the face whose normal points most along `toward`
    int k = 0;
    float best = -1;
    for (int i = 0; i < 3; i++) {
        float d = std::fabs(dot(b.r.c[i], toward));
        if (d > best) best = d, k = i;
    }
    float s = sgn(dot(b.r.c[k], toward));
    int i1 = (k + 1) % 3, i2 = (k + 2) % 3;
    vec3 c = b.c + b.r.c[k] * (s * b.h[k]), u = b.r.c[i1] * b.h[i1], v = b.r.c[i2] * b.h[i2];
    Poly p;
    p.n = 4;
    p.v[0] = c - u - v, p.v[1] = c + u - v, p.v[2] = c + u + v, p.v[3] = c - u + v;
    return p;
}
int reduce(vec3* pts, float* depth, int n, vec3 nrm) {
    // merge near-duplicates left by clipping almost parallel edges
    int k = 0;
    for (int i = 0; i < n; i++) {
        int j = 0;
        while (j < k && len2(pts[j] - pts[i]) > 2.5e-6f) j++;
        if (j == k) pts[k] = pts[i], depth[k++] = depth[i];
        else depth[j] = std::max(depth[j], depth[i]);
    }
    n = k;
    if (n <= 4) return n;
    // deepest, farthest from it, then the two extremes across that line
    int a = 0, b = 0, c = 0, d = 0;
    for (int i = 1; i < n; i++)
        if (depth[i] > depth[a]) a = i;
    float best = -1;
    for (int i = 0; i < n; i++)
        if (float l = len2(pts[i] - pts[a]); l > best) best = l, b = i;
    vec3 e = cross(nrm, pts[b] - pts[a]);
    float hi = 0, lo = 0;
    c = a, d = b;
    for (int i = 0; i < n; i++) {
        float s = dot(e, pts[i] - pts[a]);
        if (s > hi) hi = s, c = i;
        if (s < lo) lo = s, d = i;
    }
    int id[4] = {a, b, c, d}, m = 0;
    vec3 q[4];
    float z[4];
    for (int i = 0; i < 4; i++) {
        bool dup = false;
        for (int j = 0; j < i; j++) dup |= id[j] == id[i];
        if (!dup) q[m] = pts[id[i]], z[m++] = depth[id[i]];
    }
    for (int i = 0; i < m; i++) pts[i] = q[i], depth[i] = z[i];
    return m;
}
}  // namespace

int boxBox(const Box& a, const Box& b, float margin, vec3& n, vec3* pts, float* depth) {
    vec3 t = a.c - b.c;
    float R[3][3], Q[3][3];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) R[i][j] = dot(a.r.c[i], b.r.c[j]), Q[i][j] = std::fabs(R[i][j]) + 1e-6f;
    float best = -1e9f;
    int kind = -1;
    vec3 axis;
    for (int i = 0; i < 3; i++) {
        float p = dot(t, a.r.c[i]), s = std::fabs(p) - (a.h[i] + b.h.x * Q[i][0] + b.h.y * Q[i][1] + b.h.z * Q[i][2]);
        if (s > margin) return 0;
        if (s > best) best = s, kind = 0, axis = a.r.c[i] * sgn(p);
    }
    for (int j = 0; j < 3; j++) {
        float p = dot(t, b.r.c[j]), s = std::fabs(p) - (b.h[j] + a.h.x * Q[0][j] + a.h.y * Q[1][j] + a.h.z * Q[2][j]);
        if (s > margin) return 0;
        if (s > best + 1e-5f) best = s, kind = 1, axis = b.r.c[j] * sgn(p);
    }
    int ei = 0, ej = 0;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) {
            vec3 l = cross(a.r.c[i], b.r.c[j]);
            float m = length(l);
            if (m < 1e-3f) continue;
            l = l * (1 / m);
            float p = dot(t, l), ra = 0, rb = 0;
            for (int k = 0; k < 3; k++) ra += a.h[k] * std::fabs(dot(a.r.c[k], l)), rb += b.h[k] * std::fabs(dot(b.r.c[k], l));
            float s = std::fabs(p) - ra - rb;
            if (s > margin) return 0;
            if (s * 0.95f > best + 4e-4f) best = s, kind = 2, axis = l * sgn(p), ei = i, ej = j;
        }
    n = axis;
    if (kind == 2) {
        vec3 pa = a.c, pb = b.c;
        for (int k = 0; k < 3; k++) {
            if (k != ei) pa -= a.r.c[k] * (a.h[k] * sgn(dot(a.r.c[k], n)));
            if (k != ej) pb += b.r.c[k] * (b.h[k] * sgn(dot(b.r.c[k], n)));
        }
        vec3 ua = a.r.c[ei], ub = b.r.c[ej], d = pb - pa;
        float ab = dot(ua, ub), da = dot(ua, d), db = dot(ub, d), den = 1 - ab * ab;
        float s = den > 1e-6f ? (da - ab * db) / den : 0, u = den > 1e-6f ? (ab * da - db) / den : 0;
        s = clampf(s, -a.h[ei], a.h[ei]), u = clampf(u, -b.h[ej], b.h[ej]);
        pts[0] = (pa + ua * s + pb + ub * u) * 0.5f;
        depth[0] = -best;
        return 1;
    }
    const Box &ref = kind == 0 ? a : b, &inc = kind == 0 ? b : a;
    vec3 rn = kind == 0 ? -n : n;  // outward normal of the reference face, toward the other box
    Poly p = face(inc, -rn);
    int rk = 0;
    float bd = -1;
    for (int i = 0; i < 3; i++)
        if (float d = std::fabs(dot(ref.r.c[i], rn)); d > bd) bd = d, rk = i;
    for (int i = 0; i < 3; i++) {
        if (i == rk) continue;
        clip(p, ref.r.c[i], dot(ref.r.c[i], ref.c) + ref.h[i]);
        clip(p, -ref.r.c[i], -dot(ref.r.c[i], ref.c) + ref.h[i]);
    }
    float top = dot(rn, ref.c) + ref.h[rk];
    int c = 0;
    for (int i = 0; i < p.n && c < 8; i++) {
        float d = top - dot(rn, p.v[i]);
        if (d < -margin) continue;
        pts[c] = p.v[i] + rn * (d * 0.5f);
        depth[c++] = d;
    }
    return reduce(pts, depth, c, n);
}

static int boxDisc(const Box& a, const Static& s, float margin, vec3& n, vec3* pts, float* depth) {
    float top = s.c.y + s.h.y, r = s.h.x;
    vec3 d = a.c - s.c;
    float reach = length(a.h);
    if (d.x * d.x + d.z * d.z > (r + reach) * (r + reach) || a.c.y - reach > top + margin || a.c.y + reach < s.c.y - s.h.y) return 0;
    Poly p = face(a, {0, -1, 0});
    float lowest = 1e9f;
    for (int i = 0; i < 8; i++)
        lowest = std::min(lowest, a.c.y + (i & 1 ? 1 : -1) * a.r.c[0].y * a.h.x + (i & 2 ? 1 : -1) * a.r.c[1].y * a.h.y + (i & 4 ? 1 : -1) * a.r.c[2].y * a.h.z);
    if (lowest > top + margin) return 0;
    for (int i = 0; i < 12 && p.n; i++) {
        float an = float(i) * PI / 6;
        vec3 m{std::cos(an), 0, std::sin(an)};
        clip(p, m, dot(m, s.c) + r * 0.985f);
    }
    int c = 0;
    n = {0, 1, 0};
    for (int i = 0; i < p.n && c < 8; i++) {
        float z = top - p.v[i].y;
        if (z < -margin || z > 0.014f) continue;
        pts[c] = p.v[i], pts[c].y += z * 0.5f;
        depth[c++] = z;
    }
    if (c) return reduce(pts, depth, c, n);
    Box q{s.c, s.r, {r * 0.86f, s.h.y, r * 0.86f}};
    return boxBox(a, q, margin, n, pts, depth);
}

// Sphere against box; n points from the box to the sphere.
static int ballBox(vec3 c, float r, const Box& b, float margin, vec3& n, vec3* pts, float* depth) {
    vec3 d = c - b.c, l{dot(b.r.c[0], d), dot(b.r.c[1], d), dot(b.r.c[2], d)};
    vec3 q{clampf(l.x, -b.h.x, b.h.x), clampf(l.y, -b.h.y, b.h.y), clampf(l.z, -b.h.z, b.h.z)}, e = l - q;
    float m = length(e);
    if (m > r + margin) return 0;
    if (m > 1e-5f) {
        e = e * (1 / m);
        n = b.r.c[0] * e.x + b.r.c[1] * e.y + b.r.c[2] * e.z;
        depth[0] = r - m;
    } else {                                    // its centre is inside: out through the nearest side
        int k = 0;
        float best = 1e9f;
        for (int i = 0; i < 3; i++)
            if (float s = b.h[i] - std::fabs(l[i]); s < best) best = s, k = i;
        n = b.r.c[k] * sgn(l[k]), depth[0] = r + best;
    }
    pts[0] = c - n * (r - depth[0] * 0.5f);
    return 1;
}
static int touch(const Body& a, const Box& ba, const Body& b, const Box& bb, float margin, vec3& n, vec3* pts, float* depth) {
    if (!a.ball && !b.ball) return boxBox(ba, bb, margin, n, pts, depth);
    if (a.ball && b.ball) {
        vec3 d = a.p - b.p;
        float l = length(d), r = a.h.x + b.h.x;
        if (l > r + margin) return 0;
        n = l > 1e-6f ? d * (1 / l) : vec3{0, 1, 0}, depth[0] = r - l, pts[0] = b.p + n * (b.h.x - depth[0] * 0.5f);
        return 1;
    }
    if (a.ball) return ballBox(a.p, a.h.x, bb, margin, n, pts, depth);
    int c = ballBox(b.p, b.h.x, ba, margin, n, pts, depth);
    n = -n;
    return c;
}

float rayBox(vec3 o, vec3 d, const Box& b, vec3* n) {
    vec3 t = o - b.c;
    float t0 = -1e9f, t1 = 1e9f;
    int ax = 0;
    float sg = 1;
    for (int i = 0; i < 3; i++) {
        float e = dot(b.r.c[i], t), f = dot(b.r.c[i], d);
        if (std::fabs(f) < 1e-9f) {
            if (std::fabs(e) > b.h[i]) return -1;
            continue;
        }
        float a = (-b.h[i] - e) / f, c = (b.h[i] - e) / f, s = -1;
        if (a > c) std::swap(a, c), s = 1;
        if (a > t0) t0 = a, ax = i, sg = s;
        t1 = std::min(t1, c);
        if (t0 > t1) return -1;
    }
    if (t1 < 0) return -1;
    if (n) *n = b.r.c[ax] * sg;
    return std::max(t0, 0.f);
}

double World::sum() const {
    double s = 0, k = 1;
    for (const Static& b : statics) if (b.rides >= 0) s += k * (77.7 + b.rides), k = k > 1000 ? 1 : k + 0.37; else s += k * double(b.c.x + 1.7f * b.c.y + 2.3f * b.c.z + 5.1f * b.h.x + 7.3f * b.h.y + 11.9f * b.h.z), k = k > 1000 ? 1 : k + 0.37;
    return s;
}
void World::index() const {
    ix_.box.clear(), ix_.big.clear(), ix_.rides.clear(), ix_.cell.clear(), ix_.seen.assign(statics.size(), 0), ix_.stamp = 0, ix_.sum = sum();
    for (size_t i = 0; i < statics.size(); i++) {
        const Static& s = statics[i];
        vec3 e;
        if (s.disc) e = {s.h.x, s.h.y, s.h.x};
        else e = vabs(s.r.c[0]) * s.h.x + vabs(s.r.c[1]) * s.h.y + vabs(s.r.c[2]) * s.h.z;
        ix_.box.push_back({s.c - e, s.c + e});
        if (s.rides >= 0) { ix_.rides.push_back(int(i)); continue; }
        const int x0 = int(std::floor((s.c.x - e.x) / CELL)), x1 = int(std::floor((s.c.x + e.x) / CELL)), z0 = int(std::floor((s.c.z - e.z) / CELL)), z1 = int(std::floor((s.c.z + e.z) / CELL));
        if (long(x1 - x0 + 1) * (z1 - z0 + 1) > 260) { ix_.big.push_back(int(i)); continue; }
        for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) ix_.cell[at(x, z)].push_back(int(i));
    }
}

void shell(std::vector<Static>& to, int body, vec3 h, float t) {
    const auto wall = [&](vec3 c, vec3 half, vec3 out) {
        Static s;
        s.c0 = s.c1 = c, s.h = half, s.out = out, s.rides = body, s.mat = M_PLASTIC, s.friction = 0.55f, s.restitution = 0.30f;
        to.push_back(s);
    };
    wall({0, -h.y, 0}, {h.x, t, h.z}, {0, -1, 0});
    wall({-h.x, 0, 0}, {t, h.y, h.z}, {-1, 0, 0}), wall({h.x, 0, 0}, {t, h.y, h.z}, {1, 0, 0}), wall({0, 0, -h.z}, {h.x, h.y, t}, {0, 0, -1});
    wall({0, h.y, 0}, {h.x, t, h.z}, {}), swing(to.back(), W_LID, h, t, 0);
    wall({0, 0, h.z}, {h.x, h.y, t}, {}), swing(to.back(), W_DOOR, h, t, 0);
}
void swing(Static& s, Wall which, vec3 h, float t, float angle) {
    const bool shut = angle < 0.004f;
    if (which == W_LID) s.r0 = toMat(axisAngle({1, 0, 0}, -angle)), s.c0 = vec3{0, h.y, -h.z} + s.r0 * vec3{0, 0, h.z}, s.out = shut ? vec3{0, 1, 0} : vec3{};
    else s.r0 = toMat(axisAngle({0, 1, 0}, -angle)), s.c0 = vec3{-h.x, 0, h.z} + s.r0 * vec3{h.x, 0, 0}, s.out = shut ? vec3{0, 0, 1} : vec3{};
    s.jut = !shut, (void)t;
}
void World::carry() {
    if (ix_.box.size() != statics.size()) index();
    for (int i : ix_.rides) {
        Static& s = statics[size_t(i)];
        if (s.rides >= int(bodies.size()) || !bodies[size_t(s.rides)].on) continue;
        const Body& b = bodies[size_t(s.rides)];
        const mat3 r = toMat(b.q);
        s.c = b.p + r * s.c0, s.r = r * s.r0;
    }
}

// The last word on walls: whoever was in a vessel one step ago has not gone through a shut side of it, however hard it was thrown.
void World::keep() {
    if (ix_.rides.empty()) { in_.clear(); return; }
    in_.resize(bodies.size(), -1);
    for (size_t i = 0; i < bodies.size(); i++) {
        Body& a = bodies[i];
        if (!a.on || a.hollow || (a.held && (a.through || a.lifted))) { in_[i] = -1; continue; }
        if (const int j = in_[i]; j >= 0 && j < int(bodies.size()) && bodies[size_t(j)].on && !a.asleep) {
            const Body& v = bodies[size_t(j)];
            const float least = std::min({a.h.x, a.h.y, a.h.z});
            for (int k : ix_.rides) {
                const Static& s = statics[size_t(k)];
                if (s.rides != j || !s.on || len2(s.out) == 0) continue;
                const vec3 n = rotate(v.q, s.out);
                const float past = dot(a.p - s.c, n) + least;
                if (past <= 0) continue;
                const vec3 l = s.r.tmul(a.p - s.c);
                bool beside = false;                       // beyond the end of that wall, not beyond the wall
                for (int e = 0; e < 3; e++) if (std::fabs(dot(s.r.c[e], n)) < 0.5f) beside |= std::fabs(l[e]) > s.h[e] + 0.02f;
                if (beside) continue;
                a.p -= n * past;
                if (const float out = dot(a.v - v.velAt(a.p), n); out > 0) a.v -= n * out;
            }
        }
        in_[i] = -1;
        for (int k : ix_.rides) {
            const int j = statics[size_t(k)].rides;
            if (in_[i] == j || !statics[size_t(k)].on || j >= int(bodies.size()) || !bodies[size_t(j)].on) continue;
            const Body& v = bodies[size_t(j)];
            const vec3 l = v.local(a.p);
            if (std::fabs(l.x) < v.h.x && std::fabs(l.y) < v.h.y && std::fabs(l.z) < v.h.z) in_[i] = j;
        }
    }
}
// What two materials do to each other; f, r: how much more or less than usual for that one.
template <class M>
static void meet(M& m, Material a, float fa, float ra, Material b, float fb, float rb) { m.of[0] = a, m.of[1] = b, m.fric = nature::friction(a, b) * fa * fb, m.rest = std::max(ra, rb); }
void World::collide() {
    std::swap(old_, man_);
    man_.clear();
    const float margin = 0.0012f;
    size_t n = bodies.size();
    support_.assign(n, 0);
    std::vector<Box> box(n);
    std::vector<float> rad(n);
    for (size_t i = 0; i < n; i++)
        if (bodies[i].on) box[i] = {bodies[i].p, toMat(bodies[i].q), bodies[i].h}, rad[i] = length(bodies[i].h);
    auto finish = [&](Manifold& m, const vec3* p, const float* d) {
        m.t1 = normalize(std::fabs(m.n.x) < 0.7f ? cross(m.n, vec3{1, 0, 0}) : cross(m.n, vec3{0, 0, 1}));
        m.t2 = cross(m.n, m.t1);
        const Manifold* o = nullptr;
        for (const auto& q : old_)
            if (q.a == m.a && q.b == m.b && q.part == m.part) {
                o = &q;
                break;
            }
        unsigned used = 0;  // an old impulse is handed on once
        for (int i = 0; i < m.count; i++) {
            Contact& c = m.c[i];
            c.p = p[i], c.depth = d[i];
            if (!o || dot(o->n, m.n) < 0.95f) continue;
            int best = -1;
            float bd = 1.4e-4f;
            for (int k = 0; k < o->count; k++)
                if (float l = len2(o->c[k].p - c.p); !(used >> k & 1) && l < bd) bd = l, best = k;
            if (best < 0) continue;
            used |= 1u << best;
            const Contact& q = o->c[best];
            c.pn = q.pn;
            vec3 t = o->t1 * q.pt1 + o->t2 * q.pt2;
            c.pt1 = dot(t, m.t1), c.pt2 = dot(t, m.t2);
        }
        man_.push_back(m);
    };
    vec3 pts[8];
    float dep[8];
    for (size_t i = 0; i < n; i++) {
        const Body& a = bodies[i];
        if (!a.on || a.rail) continue;
        // what moves fast is looked out for from farther away: a vessel in a hand must not get through the top of a table
        const float ahead = a.hollow ? margin + std::min((length(a.v) + length(a.w) * rad[i]) / 240, 0.040f) : margin;
        if (!a.asleep) near(a.p, rad[i] + ahead, [&](int k) {
            const Static& s = statics[size_t(k)];
            if (s.rides >= 0 || !s.on || (s.open && a.held && a.through) || (a.held && a.lifted && !s.ground)) return;
            Manifold m;
            if (a.ball) m.count = ballBox(a.p, a.h.x, s.disc ? Box{s.c, s.r, {s.h.x * 0.86f, s.h.y, s.h.x * 0.86f}} : Box{s.c, s.r, s.h}, ahead, m.n, pts, dep);
            else m.count = s.disc ? boxDisc(box[i], s, ahead, m.n, pts, dep) : boxBox(box[i], {s.c, s.r, s.h}, ahead, m.n, pts, dep);
            if (!m.count) return;
            m.a = int(i), m.b = ~k;
            meet(m, a.mat, a.friction / 0.75f * a.slick, a.restitution / 0.28f, s.mat, s.friction / 0.7f, s.restitution / 0.25f);
            m.surf = s.surfaceVel;
            if (m.n.y > 0.5f) support_[i] = 1, bodies[i].ground = s.mat;
            finish(m, pts, dep);
        });
        // ---- the walls of vessels
        for (int k : ix_.rides) {
            const Static& s = statics[size_t(k)];
            if (!s.on || s.rides >= int(bodies.size())) continue;
            const Body& v = bodies[size_t(s.rides)];
            if (!v.on) continue;
            if (s.rides == int(i)) {                       // its own: an open door knocks against things as well
                if (!s.jut || a.asleep) continue;
                near(s.c, length(s.h) + ahead, [&](int g) {
                    const Static& w = statics[size_t(g)];
                    if (w.rides >= 0 || !w.on || w.disc) return;
                    Manifold m;
                    m.count = boxBox({s.c, s.r, s.h}, {w.c, w.r, w.h}, ahead, m.n, pts, dep);
                    if (!m.count) return;
                    m.a = int(i), m.b = ~g, m.part = k, meet(m, s.mat, s.friction / 0.7f, s.restitution / 0.25f, w.mat, w.friction / 0.7f, w.restitution / 0.25f), m.surf = {};
                    finish(m, pts, dep);
                });
                continue;
            }
            if ((a.asleep && v.asleep) || (s.open && a.held && a.through) || (a.held && a.lifted)) continue;
            const float fast = margin + std::min((length(a.v - v.velAt(a.p)) + length(a.w - v.w) * rad[i]) / 240, 0.040f), reach = rad[i] + length(s.h) + fast + (len2(s.out) > 0 ? 0.030f : 0.f);
            if (len2(a.p - s.c) > reach * reach) continue;
            Box w{s.c, s.r, s.h};
            if (len2(s.out) > 0) {                         // thicker on the far side of whoever is there
                const vec3 out = toMat(v.q) * s.out;
                const float side = dot(a.p - s.c, out) < 0 ? 0.030f : -0.012f;
                int ax = 0;
                for (int e = 1; e < 3; e++) if (std::fabs(dot(w.r.c[e], out)) > std::fabs(dot(w.r.c[ax], out))) ax = e;
                w.c += out * (side * 0.5f), w.h[ax] += std::fabs(side) * 0.5f;
            }
            Manifold m;
            m.count = a.ball ? ballBox(a.p, a.h.x, w, fast, m.n, pts, dep) : boxBox(box[i], w, fast, m.n, pts, dep);
            if (!m.count) continue;
            m.a = int(i), m.b = s.rides, m.part = k;
            meet(m, a.mat, a.friction / 0.75f * a.slick, a.restitution / 0.28f, s.mat, s.friction / 0.7f, s.restitution / 0.25f), m.surf = {};
            if (m.n.y > 0.5f) support_[i] = 1;
            finish(m, pts, dep);
        }
        for (size_t j = i + 1; j < n; j++) {
            const Body& b = bodies[j];
            if (!b.on || a.hollow || b.hollow || (a.asleep && b.asleep) || !(a.mask & b.layer) || !(b.mask & a.layer)) continue;
            float r = rad[i] + rad[j] + margin;
            if (len2(a.p - b.p) > r * r) continue;
            Manifold m;
            m.count = touch(a, box[i], b, box[j], margin, m.n, pts, dep);
            if (!m.count) continue;
            m.a = int(i), m.b = int(j);
            meet(m, a.mat, a.friction / 0.75f, a.restitution / 0.28f, b.mat, b.friction / 0.75f, b.restitution / 0.28f);
            if (m.n.y > 0.5f) support_[i] = 1, bodies[i].ground = b.mat;
            if (m.n.y < -0.5f) support_[j] = 1, bodies[j].ground = a.mat;
            finish(m, pts, dep);
        }
    }
}

void World::prepare(Manifold& m, float h) {
    Body& a = bodies[size_t(m.a)];
    Body* b = m.b >= 0 ? &bodies[size_t(m.b)] : nullptr;
    const Static* s = m.b < 0 ? &statics[size_t(~m.b)] : nullptr;
    auto k = [&](const Contact& c, vec3 d) {
        float r = a.invM + dot(d, cross(a.angular(cross(c.ra, d)), c.ra));
        if (b) r += b->invM + dot(d, cross(b->angular(cross(c.rb, d)), c.rb));
        return r > 0 ? 1 / r : 0;
    };
    float slip = 0;
    for (int i = 0; i < m.count; i++) {
        Contact& c = m.c[i];
        c.ra = c.p - a.p;
        c.rb = b ? c.p - b->p : vec3{};
        c.mn = k(c, m.n), c.mt1 = k(c, m.t1), c.mt2 = k(c, m.t2);
        vec3 rv = a.v + cross(a.w, c.ra) - (b ? b->v + cross(b->w, c.rb) : s && s->spin != 0 ? cross(vec3{0, s->spin, 0}, c.p - s->c) : vec3{});
        c.vn0 = dot(rv, m.n);
        slip += length(rv - m.n * c.vn0 - m.surf) / float(m.count);
        // Penetration is pushed out at a limited rate (removed again by the relaxation pass);
        // a gap only limits the approach speed.
        c.bias = c.depth <= 0 ? c.depth / h : std::min(0.18f / h * std::max(c.depth - 0.0001f, 0.f), 0.6f);
    }
    m.fric *= lerp(1.f, KINETIC, sat((slip - 0.010f) / 0.030f));         // what slides already is held less than what stands
}

void World::warmStart(Manifold& m) {
    Body& a = bodies[size_t(m.a)];
    Body* b = m.b >= 0 ? &bodies[size_t(m.b)] : nullptr;
    for (int i = 0; i < m.count; i++) {
        const Contact& c = m.c[i];
        vec3 j = m.n * c.pn + m.t1 * c.pt1 + m.t2 * c.pt2;
        a.v += j * a.invM, a.w += a.angular(cross(c.ra, j));
        if (b) b->v -= j * b->invM, b->w -= b->angular(cross(c.rb, j));
    }
}

void World::solve(Manifold& m, bool relax) {
    Body& a = bodies[size_t(m.a)];
    Body* b = m.b >= 0 ? &bodies[size_t(m.b)] : nullptr;
    const Static* s = m.b < 0 ? &statics[size_t(~m.b)] : nullptr;
    auto push = [&](const Contact& c, vec3 j) {
        a.v += j * a.invM, a.w += a.angular(cross(c.ra, j));
        if (b) b->v -= j * b->invM, b->w -= b->angular(cross(c.rb, j));
    };
    for (int i = 0; i < m.count; i++) {
        Contact& c = m.c[i];
        auto rel = [&] {
            vec3 r = a.v + cross(a.w, c.ra);
            if (b) r -= b->v + cross(b->w, c.rb);
            else if (s->spin != 0) r -= cross(vec3{0, s->spin, 0}, c.p - s->c);
            return r - m.surf;
        };
        float vn = dot(rel(), m.n), bias = relax && c.depth > 0 ? 0 : c.bias;
        float pn = std::max(c.pn + (bias - vn) * c.mn, 0.f);
        push(c, m.n * (pn - c.pn));
        c.pn = pn, c.top = std::max(c.top, pn);
        vec3 rv = rel();
        float mx = m.fric * c.pn, p1 = c.pt1 - dot(rv, m.t1) * c.mt1, p2 = c.pt2 - dot(rv, m.t2) * c.mt2, l = std::sqrt(p1 * p1 + p2 * p2);
        if (l > mx) p1 *= mx / l, p2 *= mx / l;
        push(c, m.t1 * (p1 - c.pt1) + m.t2 * (p2 - c.pt2));
        c.pt1 = p1, c.pt2 = p2;
    }
}

void World::step(float h) {
    size_t i = 0;
    for (auto at = bodies.begin(); at != bodies.end(); ++at, i++) {
        Body& b = *at;
        if (!b.on || b.asleep) continue;
        if (b.rail) {                                      // a stiff spring, damped, with only so much force behind it
            b.p0 = b.p, b.q0 = b.q;
            vec3 f = (b.target - b.p) * b.railK - b.v * b.railC;
            if (const float l = length(f); l > b.railMax) f = f * (b.railMax / l);
            b.v += f * h, b.w = {};
            if (len2(b.target - b.p) < 4e-10f && len2(b.v) < 4e-8f) b.v = {}, b.p = b.target;
            continue;
        }
        if (b.invM == 0) continue;
        b.p0 = b.p, b.q0 = b.q;
        b.v += gravity * (b.gravity * h);
        b.v *= 1 / (1 + b.linDamp * h);
        // Air: 1/2 rho Cd A v^2, against the face it turns to the wind. An eraser hardly notices, a paper sleeve does.
        const vec3 air = wind ? wind(windy, b.p) : vec3{}, rel = b.v - air;
        if (const float sp = length(rel); sp > 0.05f && !airless) {
            const vec3 l = vabs(rotate(conj(b.q), rel)) * (1 / sp);
            const float area = b.ball ? 3.14159f * b.h.x * b.h.x : 4 * (l.x * b.h.y * b.h.z + l.y * b.h.x * b.h.z + l.z * b.h.x * b.h.y), cd = b.ball ? 0.47f : 1.05f;
            b.v = air + rel * (1 / (1 + 0.5f * AIR * cd * area * sp * b.invM * h));
        }
        // What rolls gives way a little under itself all the time, and that brakes it: more on soft ground
        if (b.ball && i < support_.size() && support_[i] && len2(b.w) > 1e-6f) {
            const float soft = b.ground == M_MAT || b.ground == M_FLESH ? 0.09f : b.ground == M_CARD || b.ground == M_RUBBER ? 0.035f : 0.018f, w = length(b.w), less = soft * 9.81f * h / b.h.x * 0.71f;
            b.w *= std::max(0.f, w - less) / w;
        }
        // A free body keeps its angular momentum, not its rate of turning: w follows from L as the axes come round (one Newton
        // step of the implicit equation, so that it neither gains nor loses energy to speak of).
        if (!b.ball && !b.held && len2(b.w) > 0.25f) {
            const vec3 I{1 / std::max(b.invI.x, 1e-6f), 1 / std::max(b.invI.y, 1e-6f), 1 / std::max(b.invI.z, 1e-6f)}, w0 = rotate(conj(b.q), b.w);
            auto T = [&](vec3 w) { return vec3{I.x * (w.x - w0.x), I.y * (w.y - w0.y), I.z * (w.z - w0.z)} + cross(w, vec3{I.x * w.x, I.y * w.y, I.z * w.z}) * h; };
            vec3 w = w0;
            const auto Iw = [&](vec3 u) { return vec3{I.x * u.x, I.y * u.y, I.z * u.z}; };
            if (len2(w0) * h * h > 0.04f) {
                // a pencil lead rolls about its long axis at thousands of turns: only the implicit step with all its cross terms holds there
                const vec3 L = Iw(w0), f = cross(w0, L) * h;
                const auto col = [&](vec3 e) { return Iw(e) + (cross(w0, Iw(e)) + cross(e, L)) * h; };
                const vec3 A = col({1, 0, 0}), B = col({0, 1, 0}), C = col({0, 0, 1}), bc = cross(B, C);
                const float det = dot(A, bc);
                if (std::fabs(det) > 1e-12f * I.x * I.y * I.z) w -= vec3{dot(f, bc), dot(f, cross(C, A)), dot(f, cross(A, B))} * (1 / det);
                const float was = dot(w0, L), now = dot(w, Iw(w));                       // nothing is won out of nowhere
                b.w = rotate(b.q, now > was ? w * std::sqrt(was / now) : w);
            } else {
            for (int k = 0; k < 3; k++) {                  // the off-diagonal part is small at this step: fixed-point iteration
                const vec3 r = T((w + w0) * 0.5f + (w - w0) * 0.5f);
                w -= vec3{r.x / I.x, r.y / I.y, r.z / I.z};
            }
            // midpoint: energy kept to second order
            const vec3 m = (w + w0) * 0.5f, t = cross(m, vec3{I.x * m.x, I.y * m.y, I.z * m.z}) * h;
            b.w = rotate(b.q, w0 - vec3{t.x / I.x, t.y / I.y, t.z / I.z});
            }
        }
        b.w *= 1 / (1 + b.angDamp * h);
        if (b.held) {
            // fingers: pull the grip point toward the target with limited force, turn the body with limited torque
            vec3 r = rotate(b.q, b.grip), pt = b.p + r;
            vec3 want = (b.target - pt) * b.holdRate, dv = want - b.velAt(pt);
            vec3 K = cross(r, vec3{1, 0, 0});
            float ang = std::max({dot(K, b.angular(K)), dot(cross(r, vec3{0, 1, 0}), b.angular(cross(r, vec3{0, 1, 0}))), dot(cross(r, vec3{0, 0, 1}), b.angular(cross(r, vec3{0, 0, 1})))});
            vec3 j = dv * (1 / (b.invM + ang));
            float mx = b.holdForce * h, l = length(j);
            if (l > mx) j = j * (mx / l);
            b.v += j * b.invM, b.w += b.angular(cross(r, j));
            vec3 wq = toRotVec(b.targetQ * conj(b.q)) * b.holdRateQ - b.w;
            vec3 loc = rotate(conj(b.q), wq);
            vec3 t{loc.x / std::max(b.invI.x, 1e-3f), loc.y / std::max(b.invI.y, 1e-3f), loc.z / std::max(b.invI.z, 1e-3f)};
            float tl = length(t), tm = b.holdTorque * h;
            if (tl > tm) t = t * (tm / tl);
            b.w += rotate(b.q, vec3{t.x * b.invI.x, t.y * b.invI.y, t.z * b.invI.z});
        }
    }
    // what there is to share out in a collision: nobody leaves it with more than all of them brought along
    const auto energy = [](const Body& b) {
        if (b.invM == 0) return 0.f;
        const vec3 l = rotate(conj(b.q), b.w);
        return 0.5f * (len2(b.v) / b.invM + l.x * l.x / std::max(b.invI.x, 1e-6f) + l.y * l.y / std::max(b.invI.y, 1e-6f) + l.z * l.z / std::max(b.invI.z, 1e-6f));
    };
    had_.assign(bodies.size(), 0);
    for (size_t i = 0; i < bodies.size(); i++) if (bodies[i].on && !bodies[i].asleep) had_[i] = energy(bodies[i]);      // (what sleeps has none)
    collide();
    may_ = had_;
    for (const Manifold& m : man_) if (m.part >= 0 && m.b >= 0) {       // whoever is in a vessel is thrown about by the hand that holds it
        const Body &a = bodies[size_t(m.a)], &v = bodies[size_t(m.b)];
        const float s = std::sqrt(2 * had_[size_t(m.a)] * a.invM) + 2 * length(v.velAt(m.c[0].p));
        may_[size_t(m.a)] = std::max(may_[size_t(m.a)], 0.5f * s * s / std::max(a.invM, 1e-6f));
        if (v.invM > 0) may_[size_t(m.b)] += had_[size_t(m.a)];
    } else if (m.b >= 0) may_[size_t(m.a)] += had_[size_t(m.b)], may_[size_t(m.b)] += had_[size_t(m.a)];
    for (Manifold& m : man_) prepare(m, h);     // closing speeds are measured before any impulse
    for (Manifold& m : man_) warmStart(m);
    for (int it = 0; it < 8; it++)
        for (Manifold& m : man_) solve(m, false);
    for (Body& b : bodies) {
        if (!b.on || b.asleep || (b.invM == 0 && !b.rail)) continue;
        float sp = length(b.v);
        if (sp > 14) b.v = b.v * (14 / sp);
        if (const float turn = length(b.w) * h; turn > 1.2f) b.w = b.w * (1.2f / turn);      // no more than a fifth of a turn between two looks
        b.p += b.v * h;
        b.q = normalize(fromRotVec(b.w * h) * b.q);
    }
    carry();
    keep();
    for (int it = 0; it < 4; it++)
        for (Manifold& m : man_) solve(m, true);
    for (Manifold& m : man_) {
        float j = 0, sp = 0;
        vec3 at;
        for (int i = 0; i < m.count; i++) j += m.c[i].top, sp = std::max(sp, -m.c[i].vn0), at += m.c[i].p * m.c[i].top;
        if (sp < 0.18f || j <= 0) continue;
        hits.push_back({m.a, m.b, m.part, at * (1 / j), m.n, sp, j});
        // bounce
        Body& a = bodies[size_t(m.a)];
        Body* b = m.b >= 0 ? &bodies[size_t(m.b)] : nullptr;
        for (int i = 0; i < m.count; i++) {
            Contact& c = m.c[i];
            if (c.vn0 > -0.25f || c.top <= 0) continue;
            float vn = dot(a.v + cross(a.w, c.ra) - (b ? b->v + cross(b->w, c.rb) : vec3{}), m.n);
            const float back = std::min(m.rest * nature::rebound(m.of[0], m.of[1], -c.vn0), 0.90f);      // the harder, the less of it
            float pn = std::max(c.pn - (vn + back * c.vn0) * c.mn, 0.f);
            vec3 k = m.n * (pn - c.pn);
            c.pn = pn;
            a.v += k * a.invM, a.w += a.angular(cross(c.ra, k));
            if (b) b->v -= k * b->invM, b->w -= b->angular(cross(c.rb, k));
        }
    }
    for (const Manifold& m : man_)
        for (int i : {m.a, m.b}) if (i >= 0) if (Body& b = bodies[size_t(i)]; b.on && b.invM > 0 && !b.held) {
            // being pushed out of something, or carried by a belt, may add as much as a walking pace
            const float is = energy(b), may = may_[size_t(i)] + 0.5f * 0.36f / b.invM;
            if (is > may) b.v *= std::sqrt(may / is), b.w *= std::sqrt(may / is);
        }
}

// What the eye sees lies between the last two steps: the clock of the pictures and that of the bodies do not beat together.
Body World::seen(const Body& b) const {
    Body k = b;
    if (b.asleep || (b.invM == 0 && !b.rail) || len2(b.p - b.p0) > 0.012f * 0.012f) return k;
    const float u = acc_ * 240;
    k.p = lerp(b.p0, b.p, u);
    k.q = slerp(b.q0, b.q, u);
    return k;
}
void World::advance(float dt) {
    const float h = 1.f / 240;
    hits.clear();
    if (ix_.box.size() == statics.size() && ix_.sum != sum()) index();
    carry();
    acc_ = std::min(acc_ + dt, 0.05f);
    int n = 0;
    while (acc_ >= h) step(h), acc_ -= h, n++;
    if (!n) return;
    touches.clear();
    for (const auto& m : man_)
        if (m.b >= 0) touches.push_back({m.a, m.b, m.n});
    // sleeping: a body rests only when everything it touches is calm too
    for (Body& b : bodies) {
        if (!b.on || b.asleep) continue;
        bool calm = !b.held && !(b.rail && len2(b.target - b.p) > 1e-10f) && len2(b.v) < 0.00035f && len2(b.w) < 0.06f;
        b.idle = calm ? b.idle + float(n) * h : 0;
    }
    for (const auto& t : touches) {
        Body &a = bodies[size_t(t.a)], &b = bodies[size_t(t.b)];
        if (a.asleep != b.asleep) {
            Body& up = a.asleep ? b : a;
            if (up.idle < 0.05f && (len2(up.v) > 0.0025f || up.held)) a.wake(), b.wake();
        }
        if (!a.asleep && !b.asleep) a.idle = b.idle = std::min(a.idle, b.idle);
    }
    for (Body& b : bodies)
        if (b.on && !b.asleep && b.idle > 0.6f) b.asleep = true, b.v = b.w = {};
}
}  // namespace phys
