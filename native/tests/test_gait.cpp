// Do they stand, walk on their corners, leap, fall and get up again? Prints distances and times; fails when they do not.
#include "assets.h"
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <vector>
#define private public
#include "game/stage.h"
#undef private

using namespace mind;
static int bad = 0;
static void check(bool ok, const char* what) { if (!ok) bad++, std::printf("  FAIL %s\n", what); }

struct World1 {
    Stage s;
    TilePool pool;
    int ids = 100;
    Fx fx;
    World1(int site, int level = 0) {
        s.tiles = &pool, s.nextId = &ids;
        if (site == HOME) s.buildHome(level); else s.build(site);
        s.eye = {0, 0.3f, 0.5f};
    }
    Actor& add(uint64_t seed, vec3 at, float yaw = 0) {
        auto a = std::make_unique<Actor>();
        a->e.birth(ids++, seed, 0, 0.8f);
        a->place = s.site == PIT ? AT_PIT : s.site == HOME ? AT_HOME : AT_LOOSE;
        a->e.mind.trait[VIGOUR] = 0.6f;
        return s.spawn(std::move(a), at, yaw);
    }
    // one frame with the will switched off: `drive` decides
    void step(const std::function<void(float)>& drive) {
        const float dt = 1 / 120.f;
        for (auto& a : s.actors) a->think = 1e9f, a->will.busy = false;
        drive(dt);                                                 // it wants to; then the world moves on, as in the game
        s.tick(dt, Hand{}, fx, nullptr);
        for (auto& a : s.actors) a->e.mind.phys[FATIGUE] = 0;
        fx = {};
    }
};

int main() {
    openAssets();
    // ---- walking and leaping across the pit
    for (float haste : {0.2f, 0.6f, 1.0f}) {
        World1 w(PIT);
        Actor& a = w.add(11, {-0.25f, 0.001f, -0.05f}, 1.2f);
        const vec3 goal{0.22f, 0, 0.02f};
        float t = 0, there = -1, high = 0, lay = 0;
        int leaps = 0, falls = 0;
        Gait::Kind was = Gait::None;
        bool wasLying = false;
        for (; t < 25 && there < 0; t += 1 / 120.f)
            w.step([&](float dt) {
                a.will.busy = false;
                if (t > 0.5f && w.s.travel(a, goal, 0.02f, dt, w.fx, haste)) there = t;
                leaps += a.gait.kind == Gait::Air && was != Gait::Air, was = a.gait.kind;
                falls += a.lying && !wasLying, wasLying = a.lying, lay += a.lying * dt;
                high = std::max(high, w.s.foot(a).y);
            });
        std::printf("haste %.1f: 0.47 m in %5.2f s (%.0f mm/s), %d leaps up to %.0f mm, %d falls, %.1f s down\n", haste, there, there > 0 ? 470 / (there - 0.5f) : 0, leaps, high * 1000, falls, lay);
        check(there > 0, "arrives");
    }
    // ---- up again: both arms, one arm, corners alone; from the back, the face, the side
    for (int arms = 2; arms >= 0; arms--)
        for (int pose = 0; pose < 3; pose++) {
            World1 w(PIT);
            Actor& a = w.add(21 + uint64_t(pose), {0, 0.02f, -0.1f});
            if (arms < 2) a.e.arm[0].cut = 0.1f;
            if (arms < 1) a.e.arm[1].cut = 0.1f;
            phys::Body& b = w.s.phys.bodies[size_t(a.body)];
            b.q = pose == 0 ? axisAngle({1, 0, 0}, -1.5f) : pose == 1 ? axisAngle({1, 0, 0}, 1.5f) : axisAngle({0, 0, 1}, 1.5f);
            float up = -1;
            for (float t = 0; t < 12 && up < 0; t += 1 / 120.f) w.step([&](float) { if (t > 0.6f && a.upAxis.y > 0.98f && a.gait.kind == Gait::None) up = t; });
            std::printf("arms %d pose %d: stands after %.2f s\n", arms, pose, up);
            check(up > 0, "gets up");
        }
    // ---- keeps its feet when nudged, goes down when hit hard
    for (float j : {0.002f, 0.005f, 0.008f, 0.012f, 0.016f}) {
        int down = 0;
        for (int k = 0; k < 12; k++) {
            World1 w(PIT);
            Actor& a = w.add(31 + uint64_t(k), {0, 0.001f, -0.1f});
            for (float t = 0; t < 0.4f; t += 1 / 120.f) w.step([](float) {});
            const float an = float(k) * 0.55f;
            w.s.knock(a, vec3{std::cos(an), 0, std::sin(an)} * j, w.s.foot(a) + vec3{0, 0.05f, 0}, 0.3f);
            bool lay = false;
            for (float t = 0; t < 1.0f; t += 1 / 120.f) w.step([&](float) { lay |= a.lying; });
            down += lay;
        }
        std::printf("blow %.3f N s: %d of 12 go down\n", j, down);
        if (j < 0.0025f) check(down <= 1, "a nudge does not fell it");
        if (j > 0.0155f) check(down >= 9, "a hard blow does");
    }
    // ---- up a ladder and down again, and across the tank
    {
        World1 w(HOME, 1);
        Actor& a = w.add(41, {0.12f, 0.001f, 0.03f});
        const TankPlan& tp = w.s.plan();
        float t = 0;
        int leg = 0;
        const vec3 legs[4] = {{-0.10f, tp.level(1), 0.02f}, {0.12f, tp.level(1), 0.03f}, {-0.05f, 0, 0.03f}, {0.12f, 0, 0.0f}};
        float mark[4] = {};
        for (; t < 90 && leg < 4; t += 1 / 120.f) w.step([&](float dt) { if (w.s.travel(a, legs[leg], 0.03f, dt, w.fx, 0.5f)) mark[leg++] = t; });
        std::printf("tank: legs done %d at %.1f %.1f %.1f %.1f s\n", leg, mark[0], mark[1], mark[2], mark[3]);
        check(leg == 4, "ladder tour");
    }
    // ---- pushed down the shaft, onto the press, through the hole in the floor
    for (int place = 0; place < 3; place++) {
        int fell = 0, tries = 24;
        float secs = 0;
        for (int k = 0; k < tries; k++) {
            World1 w(place == 0 ? FACTORY : place == 1 ? PIT : HOME, 1);
            const TankPlan& tp = w.s.plan();
            Stage::Pitfall pit[12];
            const float an = float(k) * 0.9f, gap = place == 2 ? 0.045f : 0.085f + 0.02f * float(k % 3);
            const vec3 from = place == 2 ? vec3{0, tp.level(1), 0} : vec3{};
            const int n = w.s.pitfalls(from, pit), which = place == 2 ? k % n : 0;
            vec3 dir = place == 0 ? vec3{std::cos(an * 0.5f + 0.3f), 0, std::fabs(std::sin(an * 0.5f + 0.3f)) * 0.7f} : place == 1 ? vec3{1, 0, 0.8f * std::sin(an)} : vec3{0.6f * std::sin(an), 0, 1};
            dir = normalize(dir);
            vec3 v = pit[which].at + dir * gap;
            v.y = from.y + 0.001f;
            Actor& o = w.add(300 + uint64_t(k), v, an);
            Actor& a = w.add(400 + uint64_t(k), {v.x + 0.05f * std::cos(an + 1), v.y, v.z + 0.045f * std::fabs(std::sin(an + 1)) + 0.012f}, 0);
            const int id = o.e.id;
            o.e.mind.trait[VIGOUR] = 0.2f, a.e.mind.trait[VIGOUR] = 0.9f;
            will::Offer q;
            q.deed = will::D_TRAP, q.who = id, q.thing = 200 + which, q.odds = 1, q.at = v, q.reach = 0.044f;
            a.will.begin(q);
            bool in = false;
            float t = 0;
            for (; t < 9 && !in; t += 1 / 120.f) {
                Actor* x = w.s.find(id);
                const float dt = 1 / 120.f;
                for (auto& c : w.s.actors) c->think = 1e9f;
                w.s.tick(dt, Hand{}, w.fx, nullptr), w.fx = {};
                x = w.s.find(id);
                const vec3 f = w.s.foot(*x);
                in = place == 0 ? f.y < -0.05f : place == 1 ? f.y > 0.035f && t > 1.0f && !x->air && std::fabs(f.x + 0.455f) < 0.075f : w.s.storeyOf(w.s.boxOf(*x).c - vec3{0, 0.03f, 0}) == 0;
                if (!a.will.busy) { if (!in && t > 1.5f) { a.will.begin(q); } }
            }
            fell += in, secs += in ? t : 0;
        }
        std::printf("%s: %d of %d went in, after %.1f s\n", place == 0 ? "shaft" : place == 1 ? "press" : "hole", fell, tries, fell ? secs / float(fell) : 0.f);
        check(fell >= tries / 3, "traps work");
    }
    std::puts(bad ? "gait: FAILED" : "gait: ok");
    return bad;
}
