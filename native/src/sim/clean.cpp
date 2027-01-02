// Water against blood: what a spray bottle does to it, and how much of it there still is.
#include "sim/eraser.h"
#include "sim/fluids.h"

// The drop strikes, shears what lies there off the ground and carries part of it away. What has dried on gives way more slowly than what is
// wet; that is why one goes over it more than once.
float Fluids::scour(int patch, int solid, vec3 p, vec3 n, float radius) {
    constexpr float WET = 0.34f, DRY = 0.17f, DIRT = 0.13f;
    float off = 0, was = 0;
    auto take = [&](float& v, float f, float k) { const float t = v * f * k; v -= t, off += t; };
    if (patch >= 0) {
        Patch& s = patches[size_t(patch)];
        vec2 uv;
        s.at(p, 1, uv);
        const int cx = std::clamp(int(uv.x * Patch::GX), 0, Patch::GX - 1), cy = std::clamp(int(uv.y * Patch::GY), 0, Patch::GY - 1);
        const float k = std::min(1.f, 3.1416f * radius * radius / (s.w * s.h / (Patch::GX * Patch::GY)));
        was = s.wet[cy][cx] + s.dried[cy][cx];
        take(s.wet[cy][cx], WET, k), take(s.dried[cy][cx], DRY, k);
        float dirt = off;
        take(s.grime[cy][cx], DIRT, k), off = dirt;
        if (s.wet[cy][cx] + s.dried[cy][cx] < 0.012f) s.wet[cy][cx] = s.dried[cy][cx] = 0;
        Lay l;
        vec3 U, V, D;
        Stains::axes(Stains::sideOf(s.n), U, V, D);
        l.p = s.point(uv) + origin - stand[s.anchor], l.n = s.n, l.along = s.u, l.r = radius, l.asp = 1, l.kind = 8, l.amount = {WET, 0.05f, DRY, DIRT}, l.seed = rng.f(), l.anchor = s.anchor;
        l.dom = {1e6f, 1e6f, -1e6f, -1e6f};
        for (int i = 0; i < 4; i++) { const vec3 q = s.point({float(i & 1), float(i >> 1)}) + origin - stand[s.anchor]; l.dom = {std::min(l.dom.x, dot(q, U)), std::min(l.dom.y, dot(q, V)), std::max(l.dom.z, dot(q, U)), std::max(l.dom.w, dot(q, V))}; }
        lays.push_back(l);
    } else if (solid >= 0) {
        paint(solid, p, n, normalize(cross(n, std::fabs(n.y) > 0.9f ? vec3{1, 0, 0} : vec3{0, 1, 0})), radius, 8, {WET, 0.05f, DRY, DIRT});
        const float k = std::min(1.f, 3.1416f * radius * radius / sq(0.03f));
        for (auto i = spots.begin(); i != spots.end();) {
            Spot& q = i->second;
            const vec3 e = q.p - p;
            if (len2(e) > sq(0.026f) || dot(q.n, n) < 0.7f) { ++i; continue; }
            was = std::max(was, q.wet + q.dried);
            take(q.wet, WET, k), take(q.dried, DRY, k);
            q.grime *= 1 - DIRT * k;
            if (q.wet + q.dried + q.grime < 0.02f) i = spots.erase(i); else ++i;
        }
    }
    scoured_ += off;
    return sat(was * 1.4f);
}
float Fluids::rinse(int body, vec3 p, float radius, float how) {
    float off = 0;
    for (Streak& s : streaks) {
        if (s.body != body || !world || body >= int(world->bodies.size())) continue;
        const phys::Body& b = world->bodies[size_t(body)];
        const vec3 m = b.p + rotate(b.q, (s.a + s.b) * 0.5f);
        if (len2(m - p) > sq(radius + 0.5f * length(s.b - s.a))) continue;
        off += s.r * how * (1 - s.water) * 100, s.r *= 1 - how, s.t += 40 * how;
    }
    std::erase_if(streaks, [&](const Streak& s) { return s.body == body && s.r < 0.00012f; });
    for (Rill& q : rills) if (q.on == Rill::Thing && q.which == body && len2(q.p - p) < sq(radius)) off += q.V * how * (1 - q.water) * 0.1f, q.V *= 1 - how, q.water = std::min(1.f, q.water + 0.3f * how);
    std::erase_if(rills, [](const Rill& q) { return q.V <= 0.01f; });
    return off;
}

static float red(float wet, float dried) { return smooth(0.012f, 0.10f, wet + dried); }
float Fluids::bloodArea() const {
    float s = 0;
    for (const Patch& p : patches) {
        const float cell = p.w * p.h * 1e4f / (Patch::GX * Patch::GY);
        for (int y = 0; y < Patch::GY; y++) for (int x = 0; x < Patch::GX; x++) s += cell * red(p.wet[y][x], p.dried[y][x]);
    }
    for (const auto& [_, q] : spots) s += 9 * red(q.wet, q.dried);
    if (world) for (const Streak& q : streaks) if (q.body >= 0 && q.water < 0.6f) s += 2e4f * q.r * length(q.b - q.a);
    return s;
}
void Fluids::bloodSpots(std::vector<std::pair<vec3, float>>& out) const {
    out.clear();
    auto put = [&](vec3 p, float a) {
        if (a < 0.2f) return;
        for (auto& [q, b] : out) if (len2(q - p) < sq(0.09f)) { q = lerp(q, p, a / (a + b)), b += a; return; }
        out.push_back({p, a});
    };
    for (const Patch& p : patches) {
        const float cell = p.w * p.h * 1e4f / (Patch::GX * Patch::GY);
        for (int y = 0; y < Patch::GY; y++) for (int x = 0; x < Patch::GX; x++) if (const float k = red(p.wet[y][x], p.dried[y][x]); k > 0) put(p.point({(float(x) + 0.5f) / Patch::GX, (float(y) + 0.5f) / Patch::GY}), cell * k);
    }
    for (const auto& [_, q] : spots) if (const float k = red(q.wet, q.dried); k > 0) put(q.p, 9 * k);
    std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.second > b.second; });
}
