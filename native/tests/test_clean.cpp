// Blood in the works, in the pit and at home, dried over night, and whether it really comes off again: with a damp cloth, with water, with the mop.
#include "assets.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <map>
#include <functional>
#include <vector>
#include <string>
#include <algorithm>
#include <array>
#include <optional>
#include <unordered_map>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#define private public
#include "game/game.h"
#undef private
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
struct Mark { vec3 p, n; };
int main(int argc, char** argv) {
    openAssets();
    const int only = argc > 1 ? atoi(argv[1]) : -1;
    g_dataDir = getenv("KESHII_DATA") ? getenv("KESHII_DATA") : ".";
    const char* PLACE[] = {"works", "pit", "home"};
    for (int site = 0; site < 3; site++) for (int how = 0; how < 3; how++) {          // cloth, water, both
        if (only >= 0 && only != site) continue;
        auto g = std::make_unique<Game>();
        g->init(nullptr, 5), g->resize(2400, 1080), g->site_ = site;
        g->house = 2, g->rebuildTank();
        g->cam.tanX = 0.9f;
        Stage& s = g->stage();
        s.fluids.world = &s.phys;
        // ---- everywhere where a drop can get to, from any side
        std::vector<Mark> marks;
        auto spill = [&](vec3 p, vec3 n) {
            const float t = s.phys.cast(p + n * 0.30f, -n, 0.32f, [](int) { return true; });
            if (std::fabs(t - 0.30f) > 0.004f) return;
            if (!s.fluids.soil(p, n, 0.012f, 0.020f, 0, {0.12f, 0, 0.9f, 0})) return;
            marks.push_back({p, n});
        };
        int statics = 0;
        std::map<int, int> kinds;
        for (const phys::Static& w : s.phys.statics) {
            if (!w.on || w.anchor || length(w.c) > 7 || w.c.y < -9) continue;
            const size_t was = marks.size();
            for (int k = 0; k < 6; k++) {
                const vec3 n = w.r.c[k / 2] * (k & 1 ? -1.f : 1.f), u = w.r.c[(k / 2 + 1) % 3], v = w.r.c[(k / 2 + 2) % 3];
                const float hu = w.h[(k / 2 + 1) % 3], hv = w.h[(k / 2 + 2) % 3];
                if (hu < 0.012f || hv < 0.012f || n.y < -0.5f) continue;
                spill(w.c + n * w.h[k / 2] + u * (0.4f * std::min(hu, 0.5f)) - v * (0.3f * std::min(hv, 0.5f)), n);
            }
            if (marks.size() > was) statics++, kinds[w.id]++;
        }
        for (const Patch& p : s.fluids.patches) if (p.o.y > -9) for (int k = 0; k < 6; k++) spill(p.point({0.15f + 0.14f * float(k), k & 1 ? 0.3f : 0.7f}), p.n);
        // and on something that lies about
        s.fluids.night(0);
        const float before = s.fluids.bloodArea();
        CHECK(marks.size() > 30, "%s: only %zu places", PLACE[site], marks.size());
        Fx fx;
        auto look = [&](const Mark& m) {
            const vec3 side = normalize(cross(m.n, std::fabs(m.n.y) > 0.9f ? vec3{0, 0, 1} : vec3{0, 1, 0})), from = m.p + m.n * 0.28f + side * 0.02f;
            g->cam.pos = from, g->cam.fwd = normalize(m.p - from), g->cam.right = normalize(cross(g->cam.fwd, std::fabs(g->cam.fwd.y) > 0.9f ? vec3{0, 0, -1} : vec3{0, 1, 0})), g->cam.up = cross(g->cam.right, g->cam.fwd);
        };
        auto at = [&](float x, float y) { const float tanY = g->cam.tanX / g->aspect(); return vec2{g->aspect() / 2 + x / 0.28f / (2 * tanY), 0.5f + y / 0.28f / (2 * tanY)}; };
        std::vector<std::pair<vec3, float>> left;
        float seconds = 0;
        auto flow = [&](float t) { for (int i = 0; i < int(t * 60); i++) { static const std::vector<Target> none; s.fluids.clearFrame(), s.fluids.advance(1.f / 60, none), s.fluids.run(1.f / 60); } };
        for (int round = 0; round < 2; round++)
            for (const Mark& m : marks) {
                if (s.fluids.soiledAt(m.p, m.n) < 0.02f) continue;
                look(m);
                if (how != 0) {                                            // two seconds of water, moved about a little
                    g->tool = T_SPRAY, g->toolOn_ = true, g->sprayShow_ = 1, g->sprayZ_ = 0.17f;
                    for (int i = 0; i < 60; i++) {
                        const float a = float(i) * 0.4f;
                        g->aim_ = at(0.018f * std::cos(a), 0.018f * std::sin(a)), g->sprays(1.f / 60, fx), s.fluids.clearFrame();
                        static const std::vector<Target> none;
                        s.fluids.advance(1.f / 60, none), s.fluids.run(1.f / 60);
                    }
                    g->toolOn_ = false, seconds += 1, flow(0.3f);
                }
                if (how != 1) {                                            // to and fro with the cloth
                    g->tool = T_CLOTH;
                    Touch t;
                    t.p = at(-0.04f, -0.02f), g->wipePatch_ = -1, g->useTool(t, 0, fx);
                    for (int i = 0; i < 72; i++) {
                        const float a = float(i) / 18, x = 0.045f * (std::fabs(std::fmod(a, 2.f) - 1) * 2 - 1);
                        const vec2 q = at(x, -0.026f + 0.013f * a);
                        t.v = (q - t.p) * 60.f, t.p = q, s.fluids.clearFrame(), g->useTool(t, 1.f / 60, fx);
                    }
                    seconds += 1.2f;
                }
            }
        flow(2), s.fluids.rills.clear();
        const float after = s.fluids.bloodArea();
        s.fluids.bloodSpots(left);
        printf("%s, %s: %zu places on %d parts, %.0f cm2 -> %.1f cm2 in %.0f s\n", PLACE[site], how == 0 ? "cloth" : how == 1 ? "water" : "water and cloth", marks.size(), statics, double(before), double(after), double(seconds));
        for (size_t i = 0; i < std::min<size_t>(left.size(), 4) && after > 0.03f * before; i++) printf("   %.1f cm2 at %.2f %.2f %.2f\n", double(left[i].second), double(left[i].first.x), double(left[i].first.y), double(left[i].first.z));
        CHECK(after < (how == 1 ? 0.15f : site == HOME ? 0.05f : 0.03f) * before, "%s: %.0f %% stays", PLACE[site], double(100 * after / before));
        // the gauge says the same
        g->tool = T_CLOTH, g->phase = Phase::Work, g->bloodT_ = 0, g->stainsLeft(0.1f, fx);
        CHECK(std::fabs(g->bloodCm_ - after) < 0.6f, "the number is wrong: %.1f, %.1f", double(g->bloodCm_), double(after));
    }
    if (only < 0 || only == 3) for (int i = 0; i < 2; i++) {      // the taps: one touch, water; into the sink and down the drain, not over the worktop; one more, none
        auto g = std::make_unique<Game>();
        g->init(nullptr, 5), g->resize(2400, 1080), g->site_ = HOME, g->rebuildTank();
        Stage& s = g->home;
        s.fluids.world = &s.phys;
        Fx fx;
        const vec3 spout = i ? vec3{1.52f, -0.178f, -5.29f} : vec3{0.64f, 0.236f, -2.365f}, eye = spout + (i ? vec3{0, 0.55f, 0.9f} : vec3{0, 0.45f, 0.9f});
        int which = -1;
        const int spot = g->partAt(eye, normalize(spout + vec3{0, 0.03f, -0.05f} - eye), 1e9f, which);
        CHECK(spot == P_TAP && which == i, "it cannot be reached: %d %d", spot, which);
        Touch t;
        t.part = P_TAP, t.target = i, t.t = 0, g->partMove(t, {}, 1.f / 60, fx);
        size_t most = 0, count = 0, low2 = 0;
        float low = 9, far = 0, fast = 0;
        for (int k = 0; k < 60 * 20; k++) {
            if (k == 600) g->partMove(t, {}, 1.f / 60, fx);
            static const std::vector<Target> none;
            s.fluids.clearFrame(), g->taps(1.f / 60, fx), s.fluids.advance(1.f / 60, none), s.fluids.run(1.f / 60);
            for (const auto& l : s.fluids.landed) low2 += l.p.y < (i ? -0.86f : -0.20f), (getenv("LOOK") && l.p.y < (i ? -0.86f : -0.20f) && low2 < 6 ? printf("  %.3f %.3f %.3f r %.4f patch %d\n", double(l.p.x), double(l.p.y), double(l.p.z), double(l.r), l.patch) : 0), count++, low = std::min(low, l.p.y), far = std::max(far, std::hypot(l.p.x - spout.x, l.p.z - spout.z));
            for (const Drop& d : s.fluids.drops) if (d.stream >= 990001) fast = std::max(fast, length(d.v));
            most = std::max(most, s.fluids.drops.size());
        }
        printf("tap %d: %zu drops came down, %zu too far, lowest at %.3f, up to %.3f m from under the spout, %.1f m/s, %zu in the air at most, %zu left, %zu still running\n", i, count, low2, double(low), double(far), double(fast), most, s.fluids.drops.size(), s.fluids.rills.size());
        CHECK(count > 300 && low < (i ? -0.80f : -0.17f) && far < 0.6f, "it does not go down the drain");
        CHECK(s.fluids.drops.size() < 5, "it goes on running");
    }
    printf("clean: %s\n", fails ? "FAILED" : "ok");
    return fails ? 1 : 0;
}
