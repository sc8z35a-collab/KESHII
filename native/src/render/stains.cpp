#include "render/stains.h"

#include <algorithm>

static const int MOST[3] = {192, 96, 128};
static constexpr double DRY = 420;                       // after so many seconds nothing on a page moves or changes any more

int Stains::sideOf(vec3 n) {
    const vec3 a = vabs(n);
    if (a.y >= std::max(a.x, a.z) * 0.98f) return n.y > 0 ? 2 : 3;
    if (a.x > a.z) return n.x > 0 ? 0 : 1;
    return n.z > 0 ? 4 : 5;
}
void Stains::axes(int side, vec3& U, vec3& V, vec3& D) {
    if (side / 2 == 1) U = {1, 0, 0}, V = {0, 0, 1}, D = {0, 1, 0};
    else if (side / 2 == 0) U = {0, 0, 1}, V = {0, 1, 0}, D = {1, 0, 0};
    else U = {1, 0, 0}, V = {0, 1, 0}, D = {0, 0, 1};
}
int Stains::zoneOf(vec3 w) {
    if (w.x < -104.5f || w.x > -75.5f || w.z < -51.5f || w.z > -30.5f) return 0;
    return w.y < -3.9f ? 2 : 1;
}
int Stains::count(int zone) const {
    int n = 0;
    for (const Page& p : page) n += p.on && (zone < 0 || p.zone == zone);
    return n;
}
void Stains::drop(int i) {
    Page& p = page[i];
    if (!p.on) return;
    p.on = false, at_.erase(key(p.cx, p.cy, p.cz, p.side, p.anchor));
    for (int k = 0; k < 4; k++) if (p.nb[k] >= 0) page[p.nb[k]].nb[k ^ 1] = -1, p.nb[k] = -1;
    auto on = [&](const SplatGpu& g) { return int(std::lround(g.rect.x * NX)) + int(std::lround(g.rect.y * NY)) * NX == i; };
    std::erase_if(add, on), std::erase_if(wipe, on);
}
void Stains::clear(int zone) {
    for (int i = 0; i < N; i++) if (page[i].on && page[i].zone == zone) drop(i);
}
void Stains::link(int i) {
    Page& p = page[i];
    vec3 U, V, D;
    axes(p.side, U, V, D);
    // where the same plane goes on in the page next to it
    const float nd = dot(p.n, D), su = std::fabs(nd) > 0.2f ? -dot(p.n, U) / nd : 0, sv = std::fabs(nd) > 0.2f ? -dot(p.n, V) / nd : 0;
    for (int k = 0; k < 4; k++) {
        const int dx = k == 0 ? -1 : k == 1 ? 1 : 0, dy = k == 2 ? -1 : k == 3 ? 1 : 0;
        const float d = p.depth + (float(dx) * su + float(dy) * sv) * SIDE;
        const int c = int(std::floor(d / DEEP));
        p.nb[k] = -1;
        for (int z : {c, c - 1, c + 1}) {
            const int j = find(key(p.cx + dx, p.cy + dy, z, p.side, p.anchor));
            if (j < 0 || std::fabs(page[j].depth - d) > 0.007f) continue;
            p.nb[k] = j, page[j].nb[k ^ 1] = i;
            break;
        }
    }
}
int Stains::make(int cx, int cy, int cz, int side, int anchor, vec3 n, float depth, vec4 dom, vec3 w) {
    const int zone = zoneOf(w);
    int i = -1;
    if (count(zone) >= MOST[zone]) {                     // the oldest mark of this place goes
        for (int k = 0; k < N; k++) if (page[k].on && page[k].zone == zone && (i < 0 || page[k].laid < page[i].laid)) i = k;
        if (page[i].laid >= now_ - 0.5) return -1;
        drop(i);
    } else
        for (int k = 0; k < N && i < 0; k++) if (!page[k].on) i = k;
    if (i < 0) return -1;
    Page& p = page[i];
    p = Page{};
    p.on = p.born = true, p.cx = cx, p.cy = cy, p.cz = cz, p.side = side, p.anchor = anchor, p.zone = zone, p.n = n, p.depth = depth, p.dom = dom, p.laid = now_;
    at_[key(cx, cy, cz, side, anchor)] = i;
    link(i);
    return i;
}
int Stains::restore(const Kept& k) {
    vec3 U, V, D;
    if (k.side < 0 || k.side > 5 || find(key(k.cx, k.cy, k.cz, k.side, k.anchor)) >= 0) return -1;
    axes(k.side, U, V, D);
    const int i = make(k.cx, k.cy, k.cz, k.side, k.anchor, k.n, k.depth, k.dom, U * ((float(k.cx) + 0.5f) * SIDE) + V * ((float(k.cy) + 0.5f) * SIDE) + D * k.depth);
    if (i >= 0) page[i].born = false, page[i].laid = now_ - DRY;
    return i;
}

void Stains::lay(const Lay& l) {
    const int side = sideOf(l.n);
    vec3 U, V, D;
    axes(side, U, V, D);
    const vec2 q{dot(l.p, U), dot(l.p, V)};
    const float d = dot(l.p, D), nd = dot(l.n, D), su = -dot(l.n, U) / nd, sv = -dot(l.n, V) / nd;
    vec3 a = l.along - l.n * dot(l.along, l.n);
    a = len2(a) > 1e-8f ? normalize(a) : normalize(cross(l.n, std::fabs(l.n.y) < 0.9f ? vec3{0, 1, 0} : vec3{1, 0, 0}));
    const vec3 b = cross(l.n, a);
    const vec2 A{dot(a, U) * l.r, dot(a, V) * l.r}, B{dot(b, U) * l.r * l.asp, dot(b, V) * l.r * l.asp};
    const float ex = std::fabs(A.x) + std::fabs(B.x), ey = std::fabs(A.y) + std::fabs(B.y);
    const bool rub = l.kind == 8;
    // liquid will creep a little further than where it landed
    const float creep = rub ? 0 : std::min(0.012f, 0.012f * (l.amount.x + l.amount.y));
    const float gx = 1.12f * ex + creep, gy = 1.12f * ey + creep;
    const int x0 = int(std::floor((q.x - 1.6f * ex - creep) / SIDE)), x1 = int(std::floor((q.x + 1.6f * ex + creep) / SIDE));
    const int y0 = int(std::floor((q.y - 1.6f * ey - creep) / SIDE)), y1 = int(std::floor((q.y + 1.6f * ey + creep) / SIDE));
    if (x1 - x0 > 24 || y1 - y0 > 24) return;
    for (int cy = y0; cy <= y1; cy++)
        for (int cx = x0; cx <= x1; cx++) {
            const float lx = std::max(float(cx) * SIDE, q.x - gx), hx = std::min(float(cx + 1) * SIDE, q.x + gx), ly = std::max(float(cy) * SIDE, q.y - gy), hy = std::min(float(cy + 1) * SIDE, q.y + gy);
            const bool enough = !rub && lx < hx && ly < hy && hx > l.dom.x && lx < l.dom.z && hy > l.dom.y && ly < l.dom.w;
            // over what range of depths the surface passes through this square
            const float mx = std::fabs(su), my = std::fabs(sv), cu = clampf(q.x, float(cx) * SIDE, float(cx + 1) * SIDE), cv = clampf(q.y, float(cy) * SIDE, float(cy + 1) * SIDE);
            const float mid = d + (cu - q.x) * su + (cv - q.y) * sv, span = std::min(0.08f, mx * std::max(hx - lx, 0.f) * 0.5f + my * std::max(hy - ly, 0.f) * 0.5f);
            for (int cz = int(std::floor((mid - span) / DEEP)), ce = int(std::floor((mid + span) / DEEP)); cz <= ce; cz++) {
                int i = find(key(cx, cy, cz, side, l.anchor));
                // the same surface may already have its page one layer up or down
                for (int o : {-1, 1})
                    if (i < 0 && span < 0.004f) if (const int j = find(key(cx, cy, cz + o, side, l.anchor)); j >= 0 && std::fabs(page[j].depth - mid) < 0.006f) i = j;
                if (i < 0) {
                    if (!enough) continue;
                    i = make(cx, cy, cz, side, l.anchor, l.n, span < 0.004f ? mid : (float(cz) + 0.5f) * DEEP, l.dom, l.p);
                    if (i < 0) continue;
                }
                Page& p = page[i];
                if (!rub) {
                    p.dom = {std::min(p.dom.x, l.dom.x), std::min(p.dom.y, l.dom.y), std::max(p.dom.z, l.dom.z), std::max(p.dom.w, l.dom.w)};
                    if (l.amount.x + l.amount.y > 0.0005f) p.laid = now_;
                }
                SplatGpu g;
                g.rect = {float(i % NX) / NX, float(i / NX) / NY, 1.f / NX, 1.f / NY};
                const float k = float(IN) / float(TX) / SIDE;
                g.ax = {A.x * k, A.y * k, B.x * k, B.y * k};
                g.at = {(1 + (q.x / SIDE - float(cx)) * IN) / TX, (1 + (q.y / SIDE - float(cy)) * IN) / TX};
                g.amt = l.amount, g.kind = l.kind, g.seed = l.seed;
                (rub ? wipe : add).push_back(g);
            }
        }
}

std::vector<std::pair<int, float>> Stains::flowing(float dt) {
    // pages that touch each other move together, or something would be lost between them
    float calm[N];
    for (int i = 0; i < N; i++) calm[i] = page[i].on ? float(now_ - page[i].laid) : 1e9f;
    for (bool more = true; more;) {
        more = false;
        for (int i = 0; i < N; i++)
            if (page[i].on) for (int j : page[i].nb) if (j >= 0 && calm[j] < calm[i]) calm[i] = calm[j], more = true;
    }
    std::vector<std::pair<int, float>> o;
    for (int i = 0; i < N; i++) {
        if (!page[i].on || calm[i] > DRY) continue;
        page[i].owed += dt;
        const float every = calm[i] < 6 ? 0.f : calm[i] < 30 ? 0.05f : 0.25f;
        if (page[i].owed < every) continue;
        o.push_back({i, std::min(page[i].owed, 0.5f)}), page[i].owed = 0;
    }
    return o;
}

uint32_t Stains::table(vec4* t) const {
    if (!any()) return 0;
    std::fill(t, t + ROWS, vec4{0, 0, 0, -1});
    // whole numbers as floats, and nothing but adding: that is all a graphics chip needs for it (pageAt in common.glsl, the same numbers)
    auto put = [&](int cx, int cy, int cz, int side, int anchor, int i) {
        const int z = cz * 64 + side + anchor * 8, h = (cx & 2047) * 421 + (cy & 2047) * 1033 + (z & 2047) * 1597;
        const vec4 k{float(cx), float(cy), float(z), float(i)};
        for (int q = 0; q < 12; q++) {
            vec4& e = t[(h + q) & int(ROWS - 1)];
            if (e.w < 0) { e = k; return; }
            if (e.x == k.x && e.y == k.y && e.z == k.z) return;
        }
    };
    for (int pass = 0; pass < 2; pass++)
        for (int i = 0; i < N; i++) {
            const Page& p = page[i];
            if (!p.on) continue;
            if (!pass) { put(p.cx, p.cy, p.cz, p.side, p.anchor, i); continue; }
            const float in = p.depth / DEEP - std::floor(p.depth / DEEP);         // close to the next layer: found there as well
            if (std::fabs(dot(p.n, p.side / 2 == 1 ? vec3{0, 1, 0} : p.side / 2 == 0 ? vec3{1, 0, 0} : vec3{0, 0, 1})) < 0.985f) continue;
            const int base = int(std::floor(p.depth / DEEP));
            if (in < 0.30f) put(p.cx, p.cy, base - 1, p.side, p.anchor, i);
            if (in > 0.70f) put(p.cx, p.cy, base + 1, p.side, p.anchor, i);
        }
    return ROWS;
}
