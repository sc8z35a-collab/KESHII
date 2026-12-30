// Finding a way: what stands, lies and gapes between here and there is laid out on a small map of the floor, and the
// way round it is looked for before the first step is taken.
#include <queue>
#include "game/stage.h"

using namespace mind;
using namespace phys;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

vec3 Stage::steer(Actor& a, vec3 via, int target, float dt, float* far) {
    const vec3 f = foot(a);
    if (!a.e.sees()) return via;                 // it knows nothing of edges and walls until it touches them
    const float L = flat(via - f);
    if (!far) a.wayT -= dt;
    if (L < 0.026f) return via;
    const bool fresh = flat(via - a.wayTo) > 0.025f || std::fabs(via.y - a.wayTo.y) > 0.02f;
    if (!far && !fresh && a.wayT > 0 && flat(a.wayAt - f) > 0.016f) return a.wayAt;
    if (!far) a.wayTo = via, a.wayT = a.e.mind.why.range(0.28f, 0.45f), a.wayAt = via;

    constexpr int N = 72;
    static thread_local std::array<float, N * N> cost, best;
    static thread_local std::array<int, N * N> from;
    const float pad = 0.13f;
    const vec3 lo{std::min(f.x, via.x) - pad, 0, std::min(f.z, via.z) - pad}, hi{std::max(f.x, via.x) + pad, 0, std::max(f.z, via.z) + pad};
    const float cell = std::max(0.009f, std::max(hi.x - lo.x, hi.z - lo.z) / float(N - 1));
    const int w = std::min(N, int((hi.x - lo.x) / cell) + 1), h = std::min(N, int((hi.z - lo.z) / cell) + 1);
    auto cx = [&](float x) { return std::clamp(int((x - lo.x) / cell + 0.5f), 0, w - 1); };
    auto cz = [&](float z) { return std::clamp(int((z - lo.z) / cell + 0.5f), 0, h - 1); };
    auto at = [&](int i) { return vec3{lo.x + float(i % w) * cell, f.y, lo.z + float(i / w) * cell}; };
    constexpr float SHUT = 1e6f;
    std::fill(cost.begin(), cost.begin() + w * h, 0.f);
    auto lay = [&](vec3 c, const mat3& r, vec3 half, float grow, float price, bool round) {
        const float R = round ? half.x + grow : std::sqrt(half.x * half.x + half.y * half.y + half.z * half.z) + grow;
        for (int z = cz(c.z - R); z <= cz(c.z + R); z++)
            for (int x = cx(c.x - R); x <= cx(c.x + R); x++) {
                const vec3 p = at(z * w + x) - vec3{c.x, f.y, c.z};
                if (round) { if (p.x * p.x + p.z * p.z > R * R) continue; }
                else {
                    // its shadow on the floor, grown by half a body
                    bool out = false;
                    for (int k = 0; k < 3 && !out; k++) {
                        const vec3 ax = r.c[k];
                        const float n = std::sqrt(ax.x * ax.x + ax.z * ax.z);
                        if (n < 0.25f) continue;
                        const float e = (std::fabs(dot(ax, r.c[0])) * half.x + std::fabs(dot(ax, r.c[1])) * half.y + std::fabs(dot(ax, r.c[2])) * half.z);
                        out = std::fabs(p.x * ax.x + p.z * ax.z) > e + grow * n;
                    }
                    if (out) continue;
                }
                float& k = cost[size_t(z * w + x)];
                k = std::max(k, price);
            }
    };
    const vec3 mid = (lo + hi) * 0.5f;
    phys.near({mid.x, f.y + 0.03f, mid.z}, 0.5f * length(vec3{hi.x - lo.x, 0.07f, hi.z - lo.z}), [&](int i) {
        const Static& s = phys.statics[size_t(i)];
        if (!s.on) return;
        const float tall = std::fabs(s.r.c[0].y) * s.h.x + std::fabs(s.r.c[1].y) * s.h.y + std::fabs(s.r.c[2].y) * s.h.z;
        if (s.c.y + tall < f.y + 0.007f || s.c.y - tall > f.y + 0.058f) return;
        lay(s.c, s.r, s.h, 0.0145f, SHUT, s.disc);
    });
    // where there is no ground there is no way: the edge of the table, the gap beside a shelf. Looked at only where the map leads
    static thread_local std::array<uint8_t, N * N> firm;                  // 0 not looked yet 1 ground 2 none
    std::fill(firm.begin(), firm.begin() + w * h, uint8_t(0));
    const bool den_ = storeyOf(f) >= 0 && site == HOME;
    auto ground = [&](int i) {
        if (den_) return true;                                            // the glass houses have floors; their holes are pitfalls
        uint8_t& k = firm[size_t(i)];
        if (!k) k = phys.cast(at(i) + vec3{0, 0.012f, 0}, {0, -1, 0}, 0.028f, [](int) { return true; }) >= 0 ? 1 : 2;
        return k == 1;
    };
    for (auto& k : actors) {
        if (k.get() == &a || k->e.id == target || k->held || k->hidden || k->body < 0) continue;
        const Box b = boxOf(*k);
        if (std::fabs(b.c.y - f.y) > 0.075f) continue;
        lay(b.c, b.r, b.h, 0.0150f, k->lying || k->e.dead ? 14.f : 9.f, false);
    }
    for (const Thing& t : things) {
        if (t.body < 0 || t.held || t.holder >= 0 || (a.will.busy && a.will.now.thing == t.id) || t.kind == Thing::Mikan || t.kind == Thing::Lead || t.kind == Thing::Needle) continue;
        const Body& b = phys.bodies[size_t(t.body)];
        if (std::fabs(b.p.y - f.y) < 0.05f) lay(b.p, toMat(b.q), b.h, 0.0140f, 7.f, false);
    }
    Pitfall pit[12];
    for (int i = 0, n = pitfalls(f, pit); i < n; i++) if (flat(pit[i].at - via) > pit[i].r) lay(pit[i].at, mat3{}, {pit[i].r, 0, 0}, 0.012f, SHUT, true);

    const int start = cz(f.z) * w + cx(f.x), goal = cz(via.z) * w + cx(via.x);
    // where it stands and where it wants to be may well touch something
    for (int i = 0; i < w * h; i++) if (cost[size_t(i)] >= SHUT && (flat(at(i) - f) < 0.016f || (flat(at(i) - via) < 0.012f && target >= 0))) cost[size_t(i)] = 5;
    auto clear = [&](vec3 p, vec3 q) {
        const int n = int(flat(q - p) / (cell * 0.6f)) + 1;
        for (int i = 1; i <= n; i++) { const vec3 x = lerp(p, q, float(i) / float(n)); if (const int c = cz(x.z) * w + cx(x.x); flat(x - f) > 0.017f && (cost[size_t(c)] > 0 || (flat(x - via) > 0.012f && !ground(c)))) return false; }
        return true;
    };
    if (clear(f, via)) { if (far) *far = L; return via; }
    std::fill(best.begin(), best.begin() + w * h, 1e9f);
    using Item = std::pair<float, int>;
    static thread_local std::vector<Item> heap;
    heap.clear();
    auto more = [](const Item& x, const Item& y) { return x.first > y.first; };
    auto guess = [&](int i) { return flat(at(i) - at(goal)) / cell; };
    best[size_t(start)] = 0, from[size_t(start)] = -1, heap.push_back({guess(start), start});
    int end = start;
    float close = guess(start);
    while (!heap.empty()) {
        std::pop_heap(heap.begin(), heap.end(), more);
        const auto [k, i] = heap.back();
        heap.pop_back();
        if (k > best[size_t(i)] + guess(i) + 1e-3f) continue;
        if (guess(i) < close) close = guess(i), end = i;
        if (i == goal) break;
        const int x = i % w, z = i / w;
        for (int dz = -1; dz <= 1; dz++)
            for (int dx = -1; dx <= 1; dx++) {
                if ((!dx && !dz) || x + dx < 0 || x + dx >= w || z + dz < 0 || z + dz >= h) continue;
                const int j = (z + dz) * w + x + dx;
                if (cost[size_t(j)] >= SHUT || (dx && dz && (cost[size_t(z * w + x + dx)] >= SHUT || cost[size_t((z + dz) * w + x)] >= SHUT))) continue;
                if (j != goal && !ground(j)) { cost[size_t(j)] = SHUT; continue; }
                const float c = best[size_t(i)] + (dx && dz ? 1.414f : 1.f) + cost[size_t(j)];
                if (c < best[size_t(j)]) best[size_t(j)] = c, from[size_t(j)] = i, heap.push_back({c + guess(j), j}), std::push_heap(heap.begin(), heap.end(), more);
            }
    }
    if (far) { *far = close > 2.5f ? 9.f : best[size_t(end)] * cell; return via; }
    if (end == start) { a.will.stuck += 0.25f; return via; }              // walled in: it will think of something else
    static thread_local std::vector<int> trail;
    trail.clear();
    for (int i = end; i >= 0; i = from[size_t(i)]) trail.push_back(i);
    // as far along it as the eye reaches in a straight line
    int k = int(trail.size()) - 2;
    while (k > 0 && clear(f, at(trail[size_t(k - 1)]))) k--;
    vec3 to = at(trail[size_t(std::max(k, 0))]);
    if (k > 0 && flat(to - f) < 0.022f) to = at(trail[size_t(std::max(k - 2, 0))]);
    to.y = via.y;
    // somebody is in the only way there is: he is asked to make room
    if (a.will.stuck > 0.7f && a.e.mind.why.due(0.35f))
        for (auto& o : actors)
            if (o.get() != &a && o->e.id != target && !o->e.dead && !o->held && !o->lying && !o->pinned && o->talking < 0 && flat(foot(*o) - f) < 0.055f && std::fabs(foot(*o).y - f.y) < 0.03f && dot(foot(*o) - f, to - f) > 0) {
                if (!o->will.busy || o->will.now.deed <= will::D_CHAT || o->will.now.deed == will::D_WATCH) queue(*o, will::D_WANDER, -1, -1, true, spot(*o, 0.04f, 0.10f), 0.015f), o->will.drop(), o->think = 1;
                a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 1;
                if (a.e.hands() && a.order.left <= 0.05f) act(a, a.e.mind.trait[POLITE] > 0.5f ? Act::PalmsOut : Act::ShooAway, restToWorld(*o, {0, 40, 0}), 1, 0.8f);
                break;
            }
    return a.wayAt = to;
}
