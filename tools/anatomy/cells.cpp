// What the tissues look like under the microscope, and one cell cut open, for the chart.
//   cells <name|cell> <out.rgba> <pixels>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include "core/math.h"

constexpr float TAU = 2 * PI;
static uint32_t mixi(uint32_t n) { n = (n ^ (n >> 15)) * 2246822519u; n = (n ^ (n >> 13)) * 3266489917u; return n ^ (n >> 16); }
static float h2(int x, int y, int k = 0) { return float(mixi(uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u ^ uint32_t(k) * 83492791u) & 0xffffff) / 16777216.f; }
static float n2(vec2 p, int k = 0) {
    const float fx = std::floor(p.x), fy = std::floor(p.y);
    float u = p.x - fx, v = p.y - fy;
    const int x = int(fx), y = int(fy);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    return lerp(lerp(h2(x, y, k), h2(x + 1, y, k), u), lerp(h2(x, y + 1, k), h2(x + 1, y + 1, k), u), v);
}
static float fb(vec2 p, int k = 0) { return 0.52f * n2(p, k) + 0.26f * n2(p * 2.07f, k + 1) + 0.14f * n2(p * 4.2f, k + 2) + 0.08f * n2(p * 8.6f, k + 3); }
static vec3 mixv(vec3 a, vec3 b, float t) { return a + (b - a) * clampf(t, 0, 1); }
static vec3 mul(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
struct Cell { float f1 = 9, f2 = 9; vec2 c; float id = 0; };       // nearest seed, second nearest, where it lies
static Cell vor(vec2 p, float jitter = 0.85f, int k = 0) {
    Cell o;
    const int x = int(std::floor(p.x)), y = int(std::floor(p.y));
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        const vec2 s{float(x + i) + 0.5f + jitter * (h2(x + i, y + j, k) - 0.5f), float(y + j) + 0.5f + jitter * (h2(x + i, y + j, k + 7) - 0.5f)};
        const float d = length(p - s);
        if (d < o.f1) o.f2 = o.f1, o.f1 = d, o.c = s, o.id = h2(x + i, y + j, k + 13); else if (d < o.f2) o.f2 = d;
    }
    return o;
}
static vec2 warp(vec2 p, float a, float s, int k = 40) { return p + vec2{fb(p * s, k) - 0.5f, fb(p * s, k + 9) - 0.5f} * a; }
static vec2 rot(vec2 p, float a) { return {std::cos(a) * p.x - std::sin(a) * p.y, std::sin(a) * p.x + std::cos(a) * p.y}; }
// a nucleus: dark rim, clumps inside
static vec3 nucleus(vec3 base, vec2 d, float r, vec2 q, vec3 dark = {0.27f, 0.13f, 0.42f}) {
    const float l = length(d) / r;
    if (l > 1.15f) return base;
    const vec3 in = mixv(dark * 1.55f, dark, 0.75f * smooth(0.42f, 0.62f, n2(q * 34, 5)) + 0.55f * smooth(0.72f, 0.95f, l));
    return mixv(base, in, smooth(1.08f, 0.94f, l));
}
static vec3 stain(vec3 c, vec2 p) { return c * (0.94f + 0.10f * fb(p * 3, 77)); }

// every one of them: p in 0..10 over the picture
static vec3 skin(vec2 p) {
    const float top = 1.5f + 0.25f * fb({p.x * 0.6f, 0}, 1), low = 4.6f + 1.1f * std::sin(p.x * 1.9f + 1.2f * fb({p.x, 2}, 3));
    if (p.y < top) { const float s = fb({p.x * 0.8f, p.y * 9}, 2); return mixv({0.93f, 0.86f, 0.80f}, {0.99f, 0.96f, 0.93f}, s); }                  // the rubber
    if (p.y < low) {
        const float t = (p.y - top) / (low - top);
        const vec2 q{p.x * lerp(1.5f, 2.6f, t), (p.y - top) * lerp(4.2f, 1.7f, t)};
        const Cell c = vor(q);
        vec3 k = mixv({0.90f, 0.62f, 0.70f}, {0.74f, 0.44f, 0.62f}, t);
        k = mixv(k * 1.12f, k, smooth(0.02f, 0.12f, c.f2 - c.f1));
        return nucleus(k, vec2{(q.x - c.c.x) * 1.0f, (q.y - c.c.y) * 1.0f}, lerp(0.16f, 0.27f, t), p);
    }
    const vec2 q = warp(p, 1.2f, 0.7f);
    float f = 0;
    for (int i = 0; i < 3; i++) { const vec2 r = rot(q, 0.4f + 1.0f * float(i)); f = std::max(f, smooth(0.55f, 0.7f, n2({r.x * 0.9f, r.y * 5.5f}, 20 + i))); }
    vec3 k = mixv({0.99f, 0.92f, 0.94f}, {0.92f, 0.66f, 0.74f}, f);
    const Cell v = vor(warp(p, 0.5f, 0.6f) * 0.42f + vec2{0.3f, 0.1f}, 0.9f, 60);
    if (v.id > 0.45f) { const float r = v.f1 / 0.42f; k = mixv(k, {0.75f, 0.35f, 0.48f}, smooth(0.62f, 0.54f, r)), k = mixv(k, {0.96f, 0.80f, 0.80f}, smooth(0.46f, 0.42f, r)); if (r < 0.42f) { const Cell b = vor(p * 3.4f, 0.6f, 61); k = mixv(k, {0.84f, 0.18f, 0.16f}, smooth(0.40f, 0.34f, b.f1)); } }
    const Cell n = vor(p * 1.3f, 0.95f, 70);
    if (n.id > 0.5f) k = nucleus(k, rot((p * 1.3f - n.c), n.id * 9) * vec2{0.6f, 2.0f}.x, 0.12f, p);
    return k;
}
static vec3 muscle(vec2 p) {
    const vec2 q = warp(rot(p, 0.10f), 0.35f, 0.35f);
    const float y = q.y * 0.62f, row = std::floor(y), v = y - row;
    vec3 k = mixv({0.90f, 0.44f, 0.52f}, {0.80f, 0.30f, 0.42f}, h2(int(row), 3));
    const float band = 0.5f + 0.5f * std::sin(q.x * 17 + 3 * h2(int(row), 4)), thin = 0.5f + 0.5f * std::sin(q.x * 34 + 6 * h2(int(row), 4));
    k = mixv(k, k * 0.70f, smooth(0.35f, 0.75f, band)), k = mixv(k, k * 1.12f, 0.4f * thin);
    k = k * (0.93f + 0.12f * n2({q.x * 0.6f, q.y * 13}, 8));                                                          // threads inside the fibre
    const float e = std::min(v, 1 - v);
    k = mixv({0.99f, 0.90f, 0.92f}, k, smooth(0.03f, 0.08f, e));
    for (int s = -1; s <= 0; s++) for (int i = -1; i <= 1; i++) {
        const int c = int(std::floor(q.x / 2.3f)) + i, r = int(row) + s + 1;
        const vec2 at{(float(c) + 0.2f + 0.6f * h2(c, r, 9)) * 2.3f, (float(r) + (h2(c, r, 10) > 0.5f ? 0.09f : -0.09f)) / 0.62f};
        k = nucleus(k, vec2{(q.x - at.x) * 0.36f, q.y - at.y}, 0.13f, p);
    }
    return k;
}
static vec3 heart(vec2 p) {
    const vec2 q = warp(rot(p, -0.5f), 0.9f, 0.5f);
    const Cell c = vor({q.x * 0.42f, q.y * 1.25f}, 0.9f);
    vec3 k = mixv({0.88f, 0.42f, 0.46f}, {0.74f, 0.28f, 0.36f}, c.id);
    k = mixv(k, k * 0.80f, smooth(0.4f, 0.8f, 0.5f + 0.5f * std::sin(q.x * 21)));
    k = k * (0.93f + 0.13f * n2({q.x * 0.7f, q.y * 12}, 8));
    const float gap = smooth(0.42f, 0.62f, n2({q.x * 0.9f, q.y * 3.2f}, 12));
    k = mixv(k, {0.99f, 0.91f, 0.92f}, smooth(0.74f, 0.86f, n2({q.x * 0.75f, q.y * 2.6f}, 13)) * gap);
    const float disc = std::fabs((c.f2 - c.f1)), side = std::fabs(q.y * 1.25f - c.c.y);
    k = mixv(k, {0.45f, 0.10f, 0.25f}, 0.85f * smooth(0.055f, 0.02f, disc) * smooth(0.42f, 0.30f, side));                  // where one cell takes over from the next
    return nucleus(k, vec2{(q.x - c.c.x / 0.42f) * 0.5f, q.y - c.c.y / 1.25f}, 0.15f, p);
}
static float seg(vec2 p, vec2 a, vec2 b) { const vec2 d = b - a, q = p - a; const float t = clampf((q.x * d.x + q.y * d.y) / std::max(d.x * d.x + d.y * d.y, 1e-6f), 0, 1); return length(q - d * t); }
struct Limb2 { vec2 a, b; float r0, r1; };
static std::vector<Limb2> grow(uint64_t seed, std::vector<vec3>& somas) {
    std::vector<Limb2> out;
    Rng r(seed);
    std::function<void(vec2, float, float, int)> go = [&](vec2 at, float dir, float w, int left) {
        for (int i = 0; i < 5 && w > 0.012f; i++) {
            const vec2 to = at + vec2{std::cos(dir), std::sin(dir)} * r.range(0.25f, 0.45f);
            out.push_back({at, to, w, w * 0.85f}), at = to, w *= 0.85f, dir += r.range(-0.4f, 0.4f);
        }
        if (left > 0) go(at, dir + r.range(0.3f, 0.7f), w, left - 1), go(at, dir - r.range(0.3f, 0.7f), w, left - 1);
    };
    for (vec3 s : {vec3{2.8f, 3.2f, 0.62f}, vec3{7.2f, 5.0f, 0.70f}, vec3{3.6f, 8.0f, 0.55f}}) {
        somas.push_back(s);
        for (int i = 0; i < 6; i++) { const float a = float(i) * TAU / 6 + r.range(-0.3f, 0.3f); go(vec2{s.x, s.y} + vec2{std::cos(a), std::sin(a)} * s.z * 0.8f, a, i == 0 ? 0.17f : 0.13f, 2); }
    }
    return out;
}
static vec3 nerve(vec2 p) {
    static std::vector<vec3> somas;
    static const std::vector<Limb2> L = grow(77, somas);
    vec3 k = mixv({0.96f, 0.88f, 0.93f}, {0.90f, 0.76f, 0.88f}, fb(p * 2.6f, 3));
    k = mixv(k, {0.82f, 0.62f, 0.80f}, 0.5f * smooth(0.60f, 0.72f, n2(warp(p, 1, 0.8f) * 6, 9)));
    float d = 9;
    for (const Limb2& l : L) d = std::min(d, seg(p, l.a, l.b) - l.r0);
    for (vec3 s : somas) { const vec2 q = p - vec2{s.x, s.y}; d = std::min(d, length(q) * (1 + 0.10f * std::sin(std::atan2(q.y, q.x) * 6)) - s.z); }
    const vec3 body = mixv({0.44f, 0.24f, 0.62f}, {0.60f, 0.38f, 0.74f}, n2(p * 11, 4));
    k = mixv(k, body, smooth(0.035f, -0.02f, d));
    for (vec3 s : somas) { const vec2 q = p - vec2{s.x, s.y}; if (length(q) < 0.33f) k = mixv(k, mixv({0.84f, 0.74f, 0.90f}, {0.72f, 0.60f, 0.82f}, n2(p * 20, 6)), smooth(0.30f, 0.27f, length(q))), k = mixv(k, {0.22f, 0.08f, 0.36f}, smooth(0.10f, 0.08f, length(q - vec2{0.04f, 0.03f}))); }
    const Cell g = vor(p * 0.95f, 0.95f, 30);                                                                            // the small ones that look after them
    if (g.id > 0.35f && d > 0.1f) k = nucleus(k, p * 0.95f - g.c, 0.11f, p, {0.26f, 0.16f, 0.46f});
    // a cable in its sheath
    const vec2 q = warp(p, 0.5f, 0.3f, 50);
    const float a = std::fabs(q.y - 6.35f - 0.30f * q.x + 1.6f);
    if (false && a < 0.2f) k = {1, 1, 1};
    return k;
}
static vec3 sheath(vec2 p) {                                         // a nerve cut across: axons, each in its sheath
    const Cell c = vor(warp(p, 0.25f, 1) * 1.05f, 0.62f, 3);
    const float r = c.f1 / (0.26f + 0.17f * c.id);
    vec3 k = mixv({0.97f, 0.86f, 0.90f}, {0.90f, 0.68f, 0.78f}, fb(p * 4, 3));
    const float ring = 0.5f + 0.5f * std::sin(r * 46);
    k = mixv(k, mixv({0.30f, 0.16f, 0.34f}, {0.62f, 0.44f, 0.60f}, ring), smooth(1.08f, 1.02f, r));
    k = mixv(k, {0.95f, 0.84f, 0.62f}, smooth(0.62f, 0.56f, r)), k = mixv(k, mixv({0.93f, 0.80f, 0.55f}, {0.80f, 0.60f, 0.36f}, smooth(0.55f, 0.7f, n2(p * 22, 8))), smooth(0.58f, 0.5f, r));
    const Cell n = vor(p * 1.05f + vec2{0.5f, 0.5f}, 0.5f, 90);
    if (r > 1.1f && n.id > 0.55f) k = nucleus(k, p * 1.05f + vec2{0.5f, 0.5f} - n.c, 0.12f, p);
    return k;
}
static vec3 blood(vec2 p) {
    vec3 k = mixv({0.99f, 0.95f, 0.88f}, {0.98f, 0.91f, 0.84f}, fb(p, 2));
    for (int layer = 0; layer < 2; layer++) {
        const Cell c = vor(p * 0.92f + vec2{0.37f, 0.61f} * float(layer * 3), 0.75f, 10 + layer * 20);
        const float r = c.f1 / 0.43f, tilt = c.id;
        if (c.id < 0.86f) {
            const float dent = std::exp(-sq(r / 0.42f)), rim = smooth(1, 0.86f, r);
            vec3 q = mixv({0.80f, 0.14f, 0.12f}, {0.99f, 0.66f, 0.58f}, dent * (0.55f + 0.45f * tilt));
            q = q * (0.86f + 0.26f * smooth(1, 0.65f, r));
            k = mixv(k, q, rim);
        }
    }
    const vec2 w = p - vec2{6.4f, 4.0f};                              // one white one among them
    if (const float r = length(w) * (1 + 0.04f * std::sin(5 * std::atan2(w.y, w.x))) / 1.35f; r < 1.05f) {
        vec3 q = mixv({0.93f, 0.84f, 0.90f}, {0.80f, 0.62f, 0.80f}, smooth(0.55f, 0.75f, n2(p * 13, 6)));
        float d = 9;
        for (vec2 l : {vec2{-0.45f, -0.35f}, vec2{0.35f, -0.45f}, vec2{0.42f, 0.35f}, vec2{-0.30f, 0.48f}}) d = std::min(d, length(w - l) - 0.36f);
        q = mixv(q, mixv({0.32f, 0.12f, 0.50f}, {0.48f, 0.24f, 0.64f}, n2(p * 9, 8)), smooth(0.05f, -0.03f, std::min(d, seg(w, {-0.45f, -0.35f}, {0.35f, -0.45f}) - 0.12f)));
        k = mixv(k, q, smooth(1.02f, 0.97f, r));
    }
    const Cell t = vor(p * 1.1f + vec2{4, 7}, 0.95f, 55);
    if (t.id > 0.72f) k = mixv(k, {0.58f, 0.36f, 0.66f}, smooth(0.14f, 0.10f, t.f1 * (1 + 0.3f * n2(p * 9, 3))));              // the ones that close a wound
    return k;
}
static vec3 bone(vec2 p) {
    const Cell c = vor(warp(p, 0.3f, 0.6f) * 0.30f + vec2{0.2f, 0.3f}, 0.6f, 5);
    const vec2 d = (warp(p, 0.3f, 0.6f) * 0.30f + vec2{0.2f, 0.3f} - c.c);
    const float r = length(d) / 0.30f, a = std::atan2(d.y, d.x), edge = c.f2 - c.f1;
    vec3 k = mixv({0.90f, 0.80f, 0.62f}, {0.80f, 0.66f, 0.45f}, 0.5f + 0.5f * std::sin(r * 24));
    if (r < 1.5f) { const float ring = r * 24 / TAU, w = std::floor(ring), u = a * (2 + w * 1.6f), v = std::floor(u); const float gap = std::hypot((u - v - 0.5f) * 0.9f, (ring - w - 0.5f) * 1.6f);
        k = mixv(k, {0.24f, 0.14f, 0.08f}, smooth(0.30f, 0.18f, gap) * float(r > 0.32f)), k = mixv(k, {0.45f, 0.32f, 0.20f}, 0.6f * smooth(0.60f, 0.72f, n2({a * 22, r * 2}, 6)) * float(r > 0.3f)); }
    k = mixv(k, {0.50f, 0.36f, 0.20f}, smooth(0.035f, 0.0f, edge));
    k = mixv(k, {0.40f, 0.20f, 0.14f}, smooth(0.30f, 0.27f, r)), k = mixv(k, {0.82f, 0.20f, 0.18f}, smooth(0.22f, 0.17f, r) * (0.7f + 0.3f * n2(p * 9, 3)));
    return k;
}
static vec3 lung(vec2 p) {
    const vec2 q = warp(p, 0.9f, 0.6f);
    const Cell c = vor(q * 0.62f, 0.95f, 8);
    const float e = c.f2 - c.f1, w = 0.075f + 0.05f * n2(p * 1.5f, 4);
    vec3 k = {0.995f, 0.975f, 0.97f};
    if (e < w) {
        k = mixv({0.93f, 0.58f, 0.66f}, {0.82f, 0.40f, 0.54f}, n2(p * 8, 3));
        const Cell b = vor(p * 3.3f, 0.7f, 21);
        k = mixv(k, {0.85f, 0.16f, 0.15f}, smooth(0.34f, 0.27f, b.f1) * smooth(w, w * 0.6f, e));
        const Cell n = vor(p * 2.1f, 0.9f, 23);
        if (n.id > 0.45f) k = nucleus(k, p * 2.1f - n.c, 0.18f, p);
    }
    return mixv(k, k * 0.86f, smooth(w, w - 0.02f, e) * smooth(w - 0.04f, w - 0.02f, e));
}
static vec3 liver(vec2 p) {
    const vec2 q = p - vec2{4.8f, 5.0f};
    const float r = length(q), a = std::atan2(q.y, q.x);
    const float hex = 4.7f / std::cos(std::fmod(a + TAU + PI / 6, PI / 3) - PI / 6) * 0.92f;
    const float cords = a * 9.5f + 0.9f * std::sin(r * 1.7f + a * 3), u = cords - std::floor(cords);
    const Cell c = vor({(r + 0.4f * std::floor(cords)) * 1.55f, a * r * 1.25f}, 0.6f, 3);
    vec3 k = mixv({0.86f, 0.52f, 0.48f}, {0.74f, 0.38f, 0.40f}, 0.6f * c.id + 0.4f * n2(p * 14, 2));
    k = mixv({0.95f, 0.70f, 0.66f}, k, smooth(0.02f, 0.09f, c.f2 - c.f1));
    k = nucleus(k, vec2{(r + 0.4f * std::floor(cords)) * 1.55f - c.c.x, a * r * 1.25f - c.c.y}, 0.25f, p);
    k = mixv(k, mixv({0.99f, 0.93f, 0.92f}, {0.86f, 0.24f, 0.20f}, smooth(0.5f, 0.62f, n2(p * 4.4f, 9))), smooth(0.13f, 0.06f, std::min(u, 1 - u)) * smooth(0.8f, 1.1f, r));
    k = mixv(k, {0.80f, 0.46f, 0.50f}, smooth(0.86f, 0.80f, r)), k = mixv(k, {0.98f, 0.91f, 0.90f}, smooth(0.72f, 0.66f, r));
    if (r < 0.66f) { const Cell b = vor(p * 3.6f, 0.6f, 4); if (b.id > 0.4f) k = mixv(k, {0.85f, 0.18f, 0.16f}, smooth(0.38f, 0.32f, b.f1)); }
    if (r > hex) {
        k = mixv({0.96f, 0.80f, 0.86f}, {0.90f, 0.62f, 0.74f}, fb(p * 5, 6));
        const Cell n = vor(p * 1.9f, 0.9f, 7);
        k = nucleus(k, p * 1.9f - n.c, 0.17f, p);
        const Cell v = vor(p * 0.55f, 0.8f, 9);
        const float t = v.f1 / 0.34f;
        k = mixv(k, v.id > 0.5f ? vec3{0.72f, 0.30f, 0.46f} : vec3{0.55f, 0.34f, 0.62f}, smooth(1.0f, 0.92f, t)), k = mixv(k, v.id > 0.5f ? vec3{0.88f, 0.22f, 0.20f} : vec3{0.93f, 0.92f, 0.72f}, smooth(0.66f, 0.6f, t));
    }
    return k;
}
static vec3 kidney(vec2 p) {
    const vec2 q = p - vec2{4.2f, 4.6f};
    const float r = length(q) * (1 + 0.05f * std::sin(3 * std::atan2(q.y, q.x)));
    if (r < 2.7f) {
        if (r > 2.52f) return nucleus({0.86f, 0.52f, 0.64f}, vec2{std::fmod(std::atan2(q.y, q.x) * 5 + 50, 1.6f) - 0.8f, (r - 2.6f) * 3}, 0.2f, p);
        if (r > 2.12f + 0.12f * n2(p * 2, 4)) return {0.995f, 0.965f, 0.965f};
        const Cell c = vor(warp(p, 0.9f, 1.0f) * 1.75f, 0.9f, 5);                       // the ball of fine vessels
        vec3 k = mixv({0.93f, 0.60f, 0.68f}, {0.84f, 0.46f, 0.60f}, n2(p * 8, 3));
        k = mixv(k, {0.88f, 0.22f, 0.20f}, smooth(0.27f, 0.20f, c.f1) * float(c.id > 0.3f)), k = mixv(k, {0.99f, 0.93f, 0.94f}, smooth(0.05f, 0.02f, c.f2 - c.f1));
        const Cell n = vor(p * 2.4f, 0.9f, 6);
        return n.id > 0.35f ? nucleus(k, p * 2.4f - n.c, 0.21f, p) : k;
    }
    const vec2 u = warp(p, 0.5f, 0.7f) * 0.62f + vec2{0.25f, 0.4f};
    const Cell c = vor(u, 0.62f, 15);                                                      // tubes cut across
    const float t = c.f1 / 0.40f, a = std::atan2(u.y - c.c.y, u.x - c.c.x);
    vec3 k = mixv({0.96f, 0.82f, 0.86f}, {0.90f, 0.68f, 0.76f}, fb(p * 6, 3));
    const bool pink = c.id > 0.4f;
    if (t < 1.05f) {
        const vec3 wall = pink ? mixv({0.86f, 0.46f, 0.52f}, {0.92f, 0.60f, 0.62f}, n2(p * 12, 5)) : mixv({0.88f, 0.66f, 0.76f}, {0.94f, 0.78f, 0.84f}, n2(p * 9, 5));
        const float n = pink ? 7 : 10, s = a / TAU * n, seat = (s - std::floor(s) - 0.5f) / n * TAU * t;
        k = mixv(k, wall, smooth(1.04f, 0.98f, t));
        k = nucleus(k, vec2{seat, t - 0.72f}, 0.15f, p);
        k = mixv(k, {0.995f, 0.965f, 0.965f}, smooth(pink ? 0.36f : 0.52f, pink ? 0.30f : 0.47f, t + 0.10f * n2(p * 9, 8)));
    }
    return k;
}
static vec3 bowel(vec2 p) {
    const float base = 7.0f;
    if (p.y > base + 1.2f) { const vec2 q = warp(p, 0.3f, 0.6f); vec3 k = mixv({0.90f, 0.50f, 0.60f}, {0.80f, 0.36f, 0.50f}, n2({q.x * 0.9f, q.y * 9}, 3)); const Cell n = vor({q.x * 0.8f, q.y * 2.2f}, 0.8f, 5); return nucleus(k, vec2{(q.x * 0.8f - n.c.x) * 0.8f, q.y * 2.2f - n.c.y}, 0.15f, p); }
    float best = 9;
    for (int i = -1; i < 7; i++) {
        const float x0 = 0.9f + 1.62f * float(i), tip = 0.9f + 1.0f * h2(i, 3), bend = 0.35f * std::sin(p.y * 0.8f + float(i));
        const float x = p.x - x0 - bend, half = 0.52f + 0.06f * std::sin(p.y * 2.2f + float(i) * 2);
        const float d = p.y < tip + half ? std::hypot(x, p.y - tip - half) - half : std::fabs(x) - half;
        best = std::min(best, d);
    }
    if (p.y > base - 0.5f) best = std::min(best, std::max(-(p.y - base), -1.f));
    if (best > 0.02f) return {0.995f, 0.975f, 0.97f};
    const float in = -best;
    if (in < 0.30f) {                                                 // one layer of tall cells that take the food in
        const float s = (p.y * 1.0f + p.x * 0.35f) * 6.2f, u = s - std::floor(s);
        vec3 k = mixv({0.92f, 0.62f, 0.72f}, {0.84f, 0.50f, 0.64f}, in / 0.30f);
        if (h2(int(std::floor(s)), 5) > 0.80f) k = mixv(k, {0.90f, 0.92f, 0.97f}, smooth(0.5f, 0.3f, std::fabs(u - 0.5f)) * smooth(0.22f, 0.10f, in));
        k = mixv(k, k * 0.82f, smooth(0.10f, 0.02f, std::min(u, 1 - u))), k = mixv(k, {0.70f, 0.30f, 0.50f}, smooth(0.035f, 0.02f, in));
        return nucleus(k, vec2{(u - 0.5f) / 6.2f * 1.4f, (in - 0.205f) * 0.8f}, 0.055f, p);
    }
    vec3 k = mixv({0.98f, 0.88f, 0.91f}, {0.92f, 0.72f, 0.80f}, fb(p * 4, 3));
    const Cell b = vor(p * 1.4f, 0.8f, 40);
    if (b.id > 0.6f) k = mixv(k, {0.88f, 0.26f, 0.24f}, smooth(0.26f, 0.20f, b.f1));
    const Cell n = vor(p * 2.4f, 0.9f, 41);
    return n.id > 0.3f ? nucleus(k, p * 2.4f - n.c, 0.17f, p) : k;
}
static vec3 vessel(vec2 p) {
    const vec2 q = p - vec2{5, 5};
    const float a = std::atan2(q.y, q.x), r = length(q) * (1 + 0.03f * std::sin(2 * a + 1)) + 0.09f * std::sin(a * 19) * smooth(3.0f, 2.3f, length(q));
    if (r < 2.25f) { const Cell c = vor(p * 1.45f, 0.7f, 4); vec3 k = mixv({0.98f, 0.90f, 0.86f}, {0.95f, 0.82f, 0.78f}, fb(p * 2, 1)); return c.id < 0.8f ? mixv(k, mixv({0.80f, 0.13f, 0.12f}, {0.95f, 0.46f, 0.40f}, std::exp(-sq(c.f1 / 0.17f))), smooth(0.42f, 0.36f, c.f1)) : k; }
    if (r < 2.42f) return nucleus({0.93f, 0.70f, 0.78f}, vec2{(std::fmod(a * 6 + 60, 1.1f) - 0.55f) * 0.38f, (r - 2.33f) * 1.4f}, 0.12f, p);
    if (r < 2.62f) return mixv({0.42f, 0.14f, 0.34f}, {0.93f, 0.66f, 0.76f}, smooth(0.35f, 0.65f, std::fabs(r - 2.52f) / 0.10f));
    if (r < 3.95f) { vec3 k = mixv({0.88f, 0.46f, 0.56f}, {0.78f, 0.34f, 0.48f}, n2({a * 5, r * 9}, 3)); k = mixv(k, {0.50f, 0.18f, 0.38f}, 0.6f * smooth(0.62f, 0.72f, n2({a * 4 + 9, r * 7}, 6))); const Cell n = vor({a * 5.5f, r * 2.5f}, 0.8f, 5); return nucleus(k, vec2{(a * 5.5f - n.c.x) * 0.55f, r * 2.5f - n.c.y}, 0.15f, p); }
    vec3 k = mixv({0.98f, 0.90f, 0.93f}, {0.92f, 0.70f, 0.78f}, smooth(0.45f, 0.65f, n2({a * 3 + 0.6f * r, r * 6}, 8)));
    const Cell n = vor(p * 1.7f, 0.9f, 9);
    return n.id > 0.5f ? nucleus(k, p * 1.7f - n.c, 0.14f, p) : k;
}
static vec3 cartilage(vec2 p) {
    if (p.y < 1.9f) {                                                // cells with little hairs that sweep the air clean
        const float s = p.x * 3.1f, u = s - std::floor(s);
        if (p.y < 0.75f) return mixv({0.995f, 0.975f, 0.97f}, {0.84f, 0.56f, 0.66f}, smooth(0.30f, 0.42f, p.y) * smooth(0.55f, 0.7f, n2({p.x * 16 + 0.8f * p.y, 3}, 2)));
        vec3 k = mixv({0.90f, 0.62f, 0.72f}, {0.82f, 0.48f, 0.64f}, (p.y - 0.75f) / 1.1f);
        k = mixv(k, k * 0.84f, smooth(0.12f, 0.03f, std::min(u, 1 - u)));
        return nucleus(k, vec2{(u - 0.5f) / 3.1f * 1.6f, p.y - 1.30f - 0.3f * h2(int(std::floor(s)), 2)}, 0.16f, p);
    }
    if (p.y < 3.0f) { vec3 k = mixv({0.98f, 0.90f, 0.92f}, {0.92f, 0.70f, 0.78f}, smooth(0.5f, 0.65f, n2({p.x * 1.2f, p.y * 8}, 3))); const Cell n = vor(p * 1.8f, 0.9f, 4); return n.id > 0.5f ? nucleus(k, vec2{(p.x * 1.8f - n.c.x) * 0.5f, p.y * 1.8f - n.c.y}, 0.12f, p) : k; }
    vec3 k = mixv({0.70f, 0.70f, 0.88f}, {0.80f, 0.80f, 0.94f}, fb(p * 1.1f, 5));
    const float t = smooth(3.0f, 5.0f, p.y);
    const Cell c = vor({p.x * lerp(1.9f, 1.15f, t), p.y * lerp(2.6f, 1.15f, t)}, 0.8f, 6);
    const float r = c.f1 / 0.34f;
    k = mixv(k, {0.52f, 0.46f, 0.76f}, 0.75f * smooth(1.35f, 1.0f, r)), k = mixv(k, {0.95f, 0.92f, 0.97f}, smooth(0.92f, 0.86f, r));
    return nucleus(k, vec2{p.x * lerp(1.9f, 1.15f, t), p.y * lerp(2.6f, 1.15f, t)} - c.c, 0.15f, p);
}
static vec3 retina(vec2 p) {
    const float y = p.y + 0.12f * std::sin(p.x * 1.3f);
    auto dots = [&](float s, float rr, vec3 bg, int k) { const Cell c = vor(p * s, 0.7f, k); return nucleus(bg, p * s - c.c, rr, p, {0.30f, 0.14f, 0.46f}); };
    if (y < 0.7f) return mixv({0.96f, 0.84f, 0.88f}, {0.90f, 0.70f, 0.78f}, n2({p.x * 1.2f, p.y * 12}, 3));
    if (y < 1.7f) return dots(1.25f, 0.33f, mixv({0.96f, 0.85f, 0.90f}, {0.92f, 0.76f, 0.84f}, fb(p * 5, 1)), 5);
    if (y < 2.9f) return mixv({0.93f, 0.76f, 0.84f}, {0.88f, 0.66f, 0.77f}, n2(p * 10, 3));
    if (y < 4.4f) return dots(2.1f, 0.36f, {0.88f, 0.70f, 0.82f}, 6);
    if (y < 4.9f) return mixv({0.93f, 0.76f, 0.84f}, {0.88f, 0.66f, 0.77f}, n2(p * 10, 4));
    if (y < 6.7f) return dots(2.7f, 0.38f, {0.82f, 0.62f, 0.78f}, 7);
    if (y < 8.7f) { const float u = p.x * 4.2f - std::floor(p.x * 4.2f), c = float(h2(int(std::floor(p.x * 4.2f)), 3) > 0.7f), w = c > 0 ? lerp(0.40f, 0.16f, smooth(6.9f, 8.0f, y)) : 0.24f; return mixv({0.98f, 0.92f, 0.94f}, c > 0 ? vec3{0.84f, 0.42f, 0.56f} : vec3{0.88f, 0.56f, 0.68f}, smooth(w, w - 0.08f, std::fabs(u - 0.5f))); }
    if (y < 9.3f) { const Cell c = vor({p.x * 1.6f, 0.5f}, 0.3f, 9); return mixv({0.24f, 0.13f, 0.09f}, {0.42f, 0.25f, 0.16f}, n2(p * 14, 5) + 0.2f * c.id); }
    return mixv({0.88f, 0.40f, 0.38f}, {0.78f, 0.24f, 0.24f}, n2(p * 4, 4));
}

// ---- one cell, cut open: marched through like the organs
static float n3(vec3 p) {
    const float z = std::floor(p.z);
    float w = p.z - z;
    w = w * w * (3 - 2 * w);
    return lerp(n2({p.x + 17.3f * z, p.y - 9.1f * z}, int(z) & 1023), n2({p.x + 17.3f * (z + 1), p.y - 9.1f * (z + 1)}, (int(z) + 1) & 1023), w);
}
struct Bit3 { float d; int kind; };
struct Mito { vec3 a, b; };
static float caps(vec3 p, vec3 a, vec3 b, float r) { const vec3 d = b - a; return length(p - a - d * sat(dot(p - a, d) / len2(d))) - r; }
static const vec3 NUC{-0.55f, 0.35f, -0.25f};
static const std::vector<Mito>& mitos() {
    static const std::vector<Mito> M = [] {
        std::vector<Mito> m;
        for (vec3 c : {vec3{2.05f, 1.35f, 0.05f}, vec3{2.35f, -0.55f, 0.1f}, vec3{-2.55f, 1.55f, 0.0f}, vec3{-2.15f, -1.75f, 0.1f}, vec3{0.4f, -2.65f, 0.05f}, vec3{0.75f, 2.65f, 0.0f}, vec3{1.5f, -1.9f, -0.7f}, vec3{-3.0f, -0.1f, -0.5f}}) {
            const float a = c.x * 2.1f + c.y;
            m.push_back({c - vec3{std::cos(a), std::sin(a), 0} * 0.36f, c + vec3{std::cos(a), std::sin(a), 0} * 0.36f});
        }
        return m;
    }();
    return M;
}
static Bit3 inCell(vec3 p) {
    Bit3 o{9, 0};
    auto put = [&](float d, int k) { if (d < o.d) o = {d, k}; };
    const float cut = p.z - 0.15f, ball = length(p * vec3{1, 1.08f, 1}.x) - 3.75f - 0.05f * n3(p * 2.2f);
    const float shell = std::max(std::fabs(ball + 0.07f) - 0.07f, cut);                                     // the skin of it
    put(shell, 1);
    const float jelly = std::max(ball + 0.14f, p.z + 0.62f + 0.05f * n3(p * 1.7f));
    put(jelly, 2);
    const float nuc = length(p - NUC) - 1.32f, cut2 = p.z - 0.32f;
    put(std::max(std::fabs(nuc + 0.05f) - 0.05f, cut2), 3);
    put(std::max(nuc + 0.10f, p.z - 0.02f - 0.10f * n3(p * 5)), 4);
    put(length(p - NUC - vec3{0.25f, 0.1f, 0.15f}) - 0.40f - 0.04f * n3(p * 9), 5);
    // folds that lie round the nucleus, set with the makers of protein
    const float rr = length(p - NUC), an = std::atan2(p.y - NUC.y, p.x - NUC.x);
    if (rr > 1.35f && rr < 2.35f && an > -2.7f && an < 0.45f) { const float s = (rr - 1.45f + 0.05f * std::sin(an * 9)) / 0.20f, u = std::fabs(s - std::floor(s) - 0.5f) * 0.20f; put(std::max({0.055f - (0.10f - u), p.z - 0.05f - 0.05f * std::sin(an * 6 + rr * 8), -p.z - 0.9f, 1.40f - rr, rr - 2.20f, an - 0.40f, -2.65f - an}), 6); }
    // the stack that packs and sends
    for (int i = 0; i < 5; i++) { const vec3 c{1.75f + 0.13f * float(i), 0.35f + 0.10f * float(i), 0}; const vec3 q = p - c; const float bow = q.x * 0.6f + q.y * 0.8f - 0.25f * sq(-q.x * 0.8f + q.y * 0.6f), along = std::fabs(-q.x * 0.8f + q.y * 0.6f); put(std::max({std::fabs(bow - 0.0f) - 0.045f, along - 0.62f + 0.06f * float(i), std::fabs(p.z) - 0.35f}) - 0.02f, 7); }
    for (vec3 v : {vec3{2.75f, 1.05f, 0.05f}, vec3{2.95f, 0.45f, 0}, vec3{2.55f, 1.85f, -0.1f}, vec3{1.35f, 1.55f, 0.1f}}) put(length(p - v) - 0.11f, 7);
    for (const Mito& m : mitos()) {
        const float d = caps(p, m.a, m.b, 0.27f);
        if (d > o.d + 0.1f) continue;
        put(std::max(std::fabs(d + 0.025f) - 0.025f, p.z - m.a.z - 0.10f), 8);
        const vec3 ax = normalize(m.b - m.a);
        const float s = dot(p - m.a, ax) * 9, fold = std::fabs(s - std::floor(s) - 0.5f) / 9;
        put(std::max({d + 0.04f, p.z - m.a.z - 0.02f, fold - 0.030f}), 9), put(std::max(d + 0.04f, p.z - m.a.z + 0.10f), 10);
    }
    for (vec3 v : {vec3{-1.35f, 2.45f, 0}, vec3{1.25f, -2.75f, -0.1f}, vec3{-3.0f, 0.75f, 0}, vec3{2.9f, -1.45f, -0.1f}}) put(length(p - v) - 0.20f, 11);
    for (int i = 0; i < 2; i++) { const vec3 a = i ? vec3{-1.2f, -2.65f, 0} : vec3{-1.65f, -2.35f, 0}, b = i ? vec3{-0.85f, -2.35f, 0.25f} : vec3{-1.35f, -2.75f, 0.1f}; put(caps(p, a, b, 0.09f) + 0.015f * std::sin(std::atan2(p.y - a.y, p.x - a.x) * 9), 12); }
    return o;
}
static vec3 oneCell(vec2 u, float& cover) {
    const vec2 s = (u - vec2{5, 5}) * 0.80f;
    vec3 p{s.x, -s.y, 5};
    Bit3 h{9, 0};
    for (int i = 0; i < 200 && p.z > -4; i++) { h = inCell(p); if (h.d < 0.004f) break; p.z -= std::max(h.d * 0.55f, 0.004f); }
    if (h.d >= 0.004f) { cover = 0; return {}; }
    const float e = 0.012f;
    const vec3 n = normalize(vec3{inCell(p + vec3{e, 0, 0}).d - inCell(p - vec3{e, 0, 0}).d, inCell(p + vec3{0, e, 0}).d - inCell(p - vec3{0, e, 0}).d, inCell(p + vec3{0, 0, e}).d - inCell(p - vec3{0, 0, e}).d} + vec3{0, 0, 1e-6f});
    const vec3 L = normalize(vec3{-0.45f, 0.6f, 0.75f});
    float sh = 1, ao = 0;
    for (float t = 0.05f; t < 3 && sh > 0.05f;) { const float d = inCell(p + n * 0.02f + L * t).d; sh = std::min(sh, sat(0.5f + 6 * d / t)), t += clampf(d, 0.04f, 0.4f); }
    for (int i = 1; i <= 4; i++) { const float r = 0.08f * float(i); ao += (r - std::min(inCell(p + n * r).d, r)) / r / float(i + 1); }
    ao = sat(1 - 0.6f * ao);
    vec3 c;
    switch (h.kind) {
        case 1: c = mixv({0.93f, 0.62f, 0.44f}, {0.98f, 0.78f, 0.60f}, n3(p * 5)); break;
        case 2: c = mixv({0.97f, 0.86f, 0.74f}, {0.93f, 0.76f, 0.66f}, n3(p * 2.4f)); if (n3(p * 17) > 0.80f) c = {0.60f, 0.36f, 0.42f}; break;
        case 3: c = mixv({0.50f, 0.36f, 0.70f}, {0.64f, 0.50f, 0.82f}, n3(p * 6)); break;
        case 4: c = mixv({0.70f, 0.56f, 0.86f}, {0.38f, 0.22f, 0.60f}, smooth(0.45f, 0.62f, n3(p * 4.6f))); break;
        case 5: c = mixv({0.32f, 0.12f, 0.46f}, {0.45f, 0.20f, 0.58f}, n3(p * 12)); break;
        case 6: c = n3(p * 19) > 0.68f ? vec3{0.42f, 0.16f, 0.30f} : vec3{0.52f, 0.66f, 0.86f}; break;
        case 7: c = {0.94f, 0.72f, 0.24f}; break;
        case 8: c = {0.82f, 0.30f, 0.20f}; break;
        case 9: c = {0.97f, 0.62f, 0.38f}; break;
        case 10: c = {0.62f, 0.18f, 0.14f}; break;
        case 11: c = mixv({0.36f, 0.62f, 0.38f}, {0.52f, 0.76f, 0.46f}, n3(p * 9)); break;
        default: c = {0.40f, 0.62f, 0.66f};
    }
    const float nl = dot(n, L), sp = std::pow(std::max(dot(n, normalize(L + vec3{0, 0, 1})), 0.f), 50.f);
    cover = 1;
    return c * (0.95f * sat((nl + 0.25f) / 1.25f) * lerp(1, sh, 0.8f) + 0.42f * ao) + vec3{1, 1, 1} * (0.22f * sp * sh);
}

int main(int argc, char** argv) {
    if (argc < 4) return 1;
    const std::map<std::string, std::function<vec3(vec2)>> ALL{{"skin", skin}, {"muscle", muscle}, {"heart", heart}, {"nerve", nerve}, {"sheath", sheath}, {"blood", blood}, {"bone", bone}, {"lung", lung}, {"liver", liver}, {"kidney", kidney}, {"bowel", bowel}, {"vessel", vessel}, {"cartilage", cartilage}, {"retina", retina}};
    const bool one = !strcmp(argv[1], "cell");
    if (!one && !ALL.count(argv[1])) return 2;
    const std::function<vec3(vec2)> f = one ? std::function<vec3(vec2)>{} : ALL.at(argv[1]);
    if (!one) f({1, 1});
    mitos();
    const int W = atoi(argv[3]), AA = 3;
    std::vector<uint8_t> out(size_t(W * W * 4));
    std::atomic<int> next{0};
    auto work = [&] {
        for (int y; (y = next++) < W;) for (int x = 0; x < W; x++) {
            vec3 sum;
            float cover = 0;
            for (int s = 0; s < AA * AA; s++) {
                const vec2 p{(float(x) + (float(s % AA) + 0.5f) / AA) * 10 / float(W), (float(y) + (float(s / AA) + 0.5f) / AA) * 10 / float(W)};
                float k = 1;
                sum += one ? oneCell(p, k) : stain(f(p), p), cover += k;
            }
            if (cover <= 0) continue;
            sum = sum * (1 / cover);
            uint8_t* o = &out[size_t((y * W + x) * 4)];
            for (int i = 0; i < 3; i++) o[i] = uint8_t(clampf(i == 0 ? sum.x : i == 1 ? sum.y : sum.z, 0, 1) * 255 + 0.5f);
            o[3] = uint8_t(cover / float(AA * AA) * 255);
        }
    };
    std::vector<std::thread> th;
    for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); i++) th.emplace_back(work);
    for (auto& t : th) t.join();
    FILE* o = fopen(argv[2], "wb");
    fprintf(o, "%d %d\n", W, W), fwrite(out.data(), 1, out.size(), o), fclose(o);
}
