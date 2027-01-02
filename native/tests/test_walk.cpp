// Everywhere the inspector has to be able to go on his own two feet, and that he can leap, climb and never falls out of the world.
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "assets.h"
#include "game/place.h"

// The way from one place to another on his own feet, with the body and the steps of the inspector: metres walked, or less than nothing.
static float way(const Earth& e, const char* name, vec3 from, vec3 to) {
    constexpr float G = 0.25f;
    using Key = std::array<int, 3>;                        // floors lie over each other: the height counts
    std::map<Key, std::pair<float, float>> seen;           // metres walked, height
    std::set<std::pair<float, Key>> open;
    auto key = [&](int x, int z, float y) { return Key{x, z, int(std::floor((y + 10) / 1.2f))}; };
    auto left = [&](Key c, float y) { return std::hypot(float(c[0]) * G - to.x, float(c[1]) * G - to.z) + 0.6f * std::fabs(y - to.y); };
    const int tx = int(std::lround(to.x / G)), tz = int(std::lround(to.z / G));
    const float y0 = e.floor(from, 0.35f, 4);
    const Key s = key(int(std::lround(from.x / G)), int(std::lround(from.z / G)), y0);
    seen[s] = {0, y0}, open.insert({left(s, y0), s});
    float near = 1e9f;
    vec3 best;
    int looked = 0;
    while (!open.empty() && looked++ < 120000) {
        const Key c = open.begin()->second;
        open.erase(open.begin());
        const auto a = seen[c];
        if (left(c, a.second) < near) near = left(c, a.second), best = {float(c[0]) * G, a.second, float(c[1]) * G};
        if (std::abs(c[0] - tx) < 2 && std::abs(c[1] - tz) < 2 && std::fabs(a.second - to.y) < 0.6f) { printf("  %s: %.0f m on foot\n", name, a.first); return a.first; }
        for (int k = 0; k < 8; k++) {
            const int dx = (k < 3) - (k > 4), dz = (k == 0 || k == 3 || k == 5) - (k == 2 || k == 4 || k == 7);
            if (!dx && !dz) continue;
            // exactly as the inspector walks: the same body, the same steps
            Earth::Stand man{{float(c[0]) * G, a.second, float(c[1]) * G}};
            const vec3 goal{float(c[0] + dx) * G, a.second, float(c[1] + dz) * G};
            for (int i = 0; i < 8; i++) { const vec3 d{goal.x - man.foot.x, 0, goal.z - man.foot.z}; if (len2(d) < 1e-4f) break; e.go(man, normalize(d) * std::min(2.3f, length(d) * 30), 1.f / 30); }
            if (man.air || std::hypot(man.foot.x - goal.x, man.foot.z - goal.z) > 0.06f) continue;
            const Key n = key(c[0] + dx, c[1] + dz, man.foot.y);
            const float g = a.first + G * std::hypot(float(dx), float(dz));
            if (auto it = seen.find(n); it != seen.end() && it->second.first <= g + 0.001f) continue;
            seen[n] = {g, man.foot.y}, open.insert({g + 1.3f * left(n, man.foot.y), n});
        }
    }
    printf("  %s: stuck %.1f m before it, at %.2f %.2f %.2f\n", name, near, best.x, best.y, best.z);
    return -1;
}

int main() {
    openAssets();
    Earth e;
    e.build();
    if (!e.there()) { printf("no world\n"); return 1; }
    e.door(0, false), e.door(1, false);
    int bad = 0;
    const vec3 BENCH{-90, HALL_Y, -40.4f}, HOME_{0.6f, -0.845f, 2.0f};
    const struct { const char* name; vec3 from, to; } WAYS[] = {
        {"from the bench home", BENCH, HOME_}, {"from home to the bench", HOME_, BENCH}, {"from the bench down to the pit", BENCH, {-90.2f, CELLAR_Y, -39.6f}}, {"up from the pit to the bench", {-90.2f, CELLAR_Y, -39.6f}, BENCH},
        {"from the street into the shop", {-44, -3.9f, -12}, {-43.5f, -3.75f, -0.6f}},
    };
    if (!std::getenv("TRACE")) for (auto& w : WAYS) bad += way(e, w.name, w.from, w.to) < 0;
    // a leap: half a metre up, and down again where he was
    Earth::Stand m{BENCH + vec3{0, 0, 1.5f}};
    e.go(m, {}, 0.01f);
    const float y0 = m.foot.y;
    m.air = true, m.vy = man::LEAP;
    float top = 0, t = 0;
    while (m.air && t < 3) e.go(m, {}, 1.f / 60), top = std::max(top, m.foot.y - y0), t += 1.f / 60;
    printf("  leap %.2f m high, %.2f s long, %.3f m off\n", top, t, std::fabs(m.foot.y - y0)), bad += top < 0.40f || top > 0.55f || std::fabs(m.foot.y - y0) > 0.01f;
    // against everything, wherever he is: never inside anything, never out of the world
    int in = 0, steps = 0;
    unsigned seed = 7;
    for (const vec3 s : {BENCH, HOME_, vec3{-44, -3.9f, -12}, vec3{-90.2f, CELLAR_Y, -39.6f}}) {
        Earth::Stand q{s};
        vec3 v;
        for (int i = 0; i < 60 * 240; i++) {
            auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
            if (i % 50 == 0) { const float a = rnd() * 2 * PI; v = vec3{std::cos(a), 0, std::sin(a)} * (1 + 3.6f * rnd()); if (rnd() < 0.25f && !q.air) q.air = true, q.vy = man::LEAP; }
            e.go(q, v, 1.f / 60), steps++;
            if (std::getenv("TRACE") && q.foot.y < -4.6f && (q.foot.z > -35.3f || q.foot.x < -94.7f || q.foot.x > -86.3f || q.foot.z < -43.5f)) { printf("  out at %.3f %.3f %.3f v %.2f %.2f air %d step %d\n", q.foot.x, q.foot.y, q.foot.z, v.x, v.z, q.air, i); static int n = 0; if (++n > 12) return 1; }
            if (q.foot.y < CELLAR_Y - 1) { printf("  fell out of the world at %.2f %.2f\n", q.foot.x, q.foot.z), bad++; break; }
            if (len2(e.aside(q.foot, man::STEP) - q.foot) > 0.0009f && in++ % 40 == 0) printf("  in something at %.2f %.2f %.2f air %d\n", q.foot.x, q.foot.y, q.foot.z, q.air);
        }
        printf("  four minutes of bumping about, ends at %.1f %.2f %.1f\n", q.foot.x, q.foot.y, q.foot.z);
    }
    printf("  inside something in %d of %d steps\n", in, steps), bad += in > steps / 500;
    printf(bad ? "FAILED %d\n" : "ok\n", bad);
    return bad != 0;
}
