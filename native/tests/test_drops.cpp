// Erasers thrown down anywhere, any way round, at any speed: on the floor, the furniture, the machines, the street. None of them may end up in
// something or under it (REQUIREMENTS 640, 654).
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "assets.h"
#define private public
#include "game/place.h"
#include "game/poi.h"
#include "game/stage.h"
#undef private

int main(int argc, char** argv) {
    openAssets();
    const int only = argc > 1 ? atoi(argv[1]) : -1;
    int bad = 0;
    struct Ground { const char* name; int site; vec3 lo, hi; };        // where they come down from, in the measure of that place
    const Ground all[] = {{"room", HOME, {-1.5f, 0.1f, -1.5f}, {2.0f, 1.0f, 2.6f}}, {"kitchen", HOME, {-3.2f, 0.1f, -5.5f}, {1.5f, 1.0f, -1.5f}}, {"works", FACTORY, {-2.5f, 0.1f, -2.5f}, {2.5f, 1.2f, 2.5f}}, {"pit", PIT, {-0.9f, 0.1f, -0.7f}, {0.9f, 0.6f, 0.7f}},
                          {"street", HOME, {-22, -2.6f, -18}, {-8, -1.6f, -9}}};
    for (int g = 0; g < 5; g++) {
        if (only >= 0 && only != g) continue;
        const Ground& w = all[g];
        Stage s;
        s.build(w.site);
        phys::World& q = s.phys;
        q.bodies.clear();
        Rng r(77 + uint64_t(g));
        int inside = 0, gone = 0, awake = 0, total = 0;
        float worst = 0;
        for (int round = 0; round < 3; round++) {
            std::vector<int> mine;
            std::vector<vec3> from;
            for (int i = 0; i < 40; i++) {
                phys::Body b;
                b.h = {0.015f, 0.035f, 0.008f}, b.mat = phys::M_RUBBER, b.friction = 0.7f, b.restitution = 0.25f;
                b.mass(0.045f);
                for (int k = 0; k < 60; k++) {              // not where something stands already
                    b.p = {r.range(w.lo.x, w.hi.x), r.range(w.lo.y, w.hi.y), r.range(w.lo.z, w.hi.z)};
                    bool free = true;
                    q.near(b.p, 0.06f, [&](int) { free = false; });
                    if (free && q.cast(b.p, {0, -1, 0}, 4, [](int) { return true; }) > 0) break;
                }
                b.q = normalize(quat{r.normal(), r.normal(), r.normal(), r.normal()});
                b.v = r.dir() * r.range(0, 5), b.w = r.dir() * r.range(0, 25);
                from.push_back(b.p), mine.push_back(q.add(b));
            }
            for (int t = 0; t < 8 * 120; t++) q.advance(1.f / 120);
            for (size_t m_ = 0; m_ < mine.size(); m_++) {
                const int i = mine[m_];
                const phys::Body& b = q.bodies[size_t(i)];
                total++, awake += !b.asleep && length(b.v) > 0.05f;
                float deep = 0;
                int in = -1;
                q.near(b.p, 0.045f, [&](int k) {
                    const phys::Static& f = q.statics[size_t(k)];
                    if (!f.on || f.disc || f.open) return;
                    vec3 n, at[8];
                    float d[8];
                    const int m = phys::boxBox({b.p, toMat(b.q), b.h}, {f.c, f.r, f.h}, 0, n, at, d);
                    for (int j = 0; j < m; j++) if (d[j] > deep) deep = d[j], in = k;
                });
                const float under = q.cast(b.p, {0, -1, 0}, 8, [](int) { return true; });
                worst = std::max(worst, deep);
                if (deep > 0.0015f) { inside++; if (inside < 6) { const phys::Static& f = q.statics[size_t(in)]; printf("  %.1f mm in %d (%.3f %.3f %.3f, half %.3f %.3f %.3f) at %.3f %.3f %.3f\n", deep * 1000, in, f.c.x, f.c.y, f.c.z, f.h.x, f.h.y, f.h.z, b.p.x, b.p.y, b.p.z); } }
                if (under < 0 && gone++ < 6) { const vec3 o = from[m_]; float at = 0; int on = -1; at = q.cast(o, {0, -1, 0}, 8, [&](int) { return true; }); q.near(o - vec3{0, at, 0}, 0.004f, [&](int k) { on = k; }); printf("  from %.2f %.2f %.2f, ground %.2f below (%d), now %.2f %.2f %.2f\n", o.x, o.y, o.z, at, on, b.p.x, b.p.y, b.p.z); }
            }
            for (int i : mine) q.bodies[size_t(i)].p.y -= 1e4f, q.bodies[size_t(i)].v = {}; 
        }
        printf("%s: %d of %d in something, deepest %.2f mm; %d fell out of the world; %d not at rest\n", w.name, inside, total, worst * 1000, gone, awake);
        bad += inside > 0 || gone > 0;
    }
    if (only < 0 || only == 4) {                           // the ways through the town stay free of whatever is hard there
        Earth e;
        e.build();
        int shut = 0, n = 0;
        if (e.there()) for (const vec3& p : poi::NODE) {
            const vec3 a = p + vec3{0, 0.17f, 0};              // above every kerb and floor that is only stepped on
            n++;
            bool in = false;
            for (const world::Sector k : {world::FLAT, world::TOWN, world::PLANT}) for (const world::Solid& q : world::place(k).solids) {
                const vec3 d = a - q.c;
                in |= std::fabs(dot(d, q.r.c[0])) < q.h.x && std::fabs(dot(d, q.r.c[1])) < q.h.y && std::fabs(dot(d, q.r.c[2])) < q.h.z;
            }
            if (in && shut++ < 5) printf("  crossing %d at %.2f %.2f %.2f is in something\n", int(&p - &poi::NODE[0]), p.x, p.y, p.z);
        }
        printf("ways: %d of %d crossings blocked\n", shut, n), bad += shut > n / 25;
    }
    printf("drops: %s\n", bad ? "FAILED" : "ok");
    return bad != 0;
}
