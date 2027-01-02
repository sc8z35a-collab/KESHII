// What the air, the water, the cold and their own weight do to them (game/laws.cpp), held against the laws of sim/nature.h.
#include <cstdio>
#include <memory>
#define private public
#include "audio/mixer.h"
#include "game/stage.h"
#undef private
#include "sim/nature.h"
#include "voices.h"
using namespace mind;
static int bad = 0;
#define CHECK(c, ...) do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)
int main() {
    openAssets();
    TilePool pool;
    int next = 1;
    Stage s;
    s.tiles = &pool, s.nextId = &next, s.rng = Rng(5), s.eye = {0, 0.15f, 0.5f}, s.buildHome(2, false);
    for (int i = 0; i < 3; i++) {
        auto a = std::make_unique<Actor>();
        a->e.birth(next++, 900 + uint64_t(i), i, 0.6f), a->place = AT_HOME;
        s.spawn(std::move(a), {-0.12f + 0.12f * float(i), s.plan().level(0), 0.02f}, 0);
    }
    Actor& a = *s.actors[0];
    phys::Body& b = s.phys.bodies[size_t(a.body)];
    Hand h;
    Fx fx;
    auto run = [&](float sec) { for (int n = 0; n < int(sec * 60); n++) fx.sounds.clear(), s.fluids.clearFrame(), s.tick(1.f / 60, h, fx, nullptr); };
    // ---- a wet coat
    run(0.5f);
    const float dry = 1 / b.invM;
    a.e.sleeve.wet = 1, run(0.2f);
    const float wet = 1 / b.invM;
    CHECK(wet > dry + 0.0009f && wet < dry + 0.0013f, "a soaked coat weighs %.4f more", double(wet - dry));
    run(30);
    const float left = a.e.sleeve.wet;
    CHECK(left < 0.99f && left > 0.3f, "after half a minute it is still %.2f wet", double(left));
    // ---- head down
    CHECK(a.a.flush < 0.05f, "red while upright: %.2f", double(a.a.flush));
    a.held = b.held = true;
    float top = 0;
    for (int n = 0; n < 60 * 20; n++) {
        b.q = axisAngle({0, 0, 1}, PI), b.p.y = 0.3f, b.v = b.w = {};
        fx.sounds.clear(), s.fluids.clearFrame(), s.tick(1.f / 60, h, fx, nullptr), top = std::max(top, a.a.flush);
    }
    CHECK(top > 0.7f, "hanging head down its face stays pale: %.2f", double(top));
    a.held = b.held = false;
    // ---- a door
    const vec3 before{0, 0.05f, s.plan().d / 2 + 0.05f};
    float still = 0, gust = 0;
    for (int n = 0; n < 60; n++) run(1 / 60.f), still = std::max(still, length(s.airAt(before)));
    s.openDoor(true, fx, 0);
    for (int n = 0; n < 90; n++) run(1 / 60.f), gust = std::max(gust, length(s.airAt(before)));
    CHECK(gust > 3 * still + 0.05f, "the door makes no draught: %.3f, before %.3f", double(gust), double(still));
    run(4);
    CHECK(s.gusts_.empty(), "and it never ends");
    CHECK(length(s.airAt(s.stoveP + vec3{0, 0.05f, 0})) < 0.2f || s.stove > 0, "wind over a cold heater");
    // ---- warm and cold: what each of them comes to when it is left alone with it (an hour of theirs)
    auto comes = [&](Actor& k, bool bare, float soaked, float stove, float blood, float nearBy) {
        const vec3 was = s.stoveP;
        const float st = s.stove;
        const auto pat = k.e.sleeve.pattern;
        float& w = k.e.mind.phys[WARMTH];
        if (bare) k.e.sleeve.pattern = -1;
        k.e.sleeve.wet = bare ? 0 : soaked, k.e.blood = blood, s.stove = stove, w = 0.5f;
        if (stove > 0) s.stoveP = s.foot(k) + s.stoveN * -nearBy;
        for (int n = 0; n < 60 * 240; n++) s.warmth(k, 1.f / 60), k.e.sleeve.wet = bare ? 0 : soaked;
        s.stoveP = was, s.stove = st, k.e.sleeve.pattern = pat, k.e.sleeve.wet = 0, k.e.blood = 1;
        return 10 + 45 * w;
    };
    Actor& k = *s.actors[1];
    s.actors[2]->e.dead = true;
    const float snug = comes(k, false, 0, 0, 1, 0), bare = comes(k, true, 0, 0, 1, 0), soaked = comes(k, false, 1, 0, 1, 0), fire = comes(k, false, 0, 1, 1, 0.09f), pale = comes(k, false, 0, 0, 0.4f, 0);
    printf("degrees: dressed %.1f, naked %.1f, soaked %.1f, before the heater %.1f, with little blood %.1f\n", double(snug), double(bare), double(soaked), double(fire), double(pale));
    CHECK(snug > 29 && snug < 37 && bare < snug - 1.5f && soaked < bare && fire > snug + 7 && fire < 60 && pale < snug - 3, "warm and cold are out of order");
    // ---- it is heard as much later as it is far
    printf("coat +%.2f g, %.2f left; flush %.2f; door %.2f m/s against %.3f\n", double(wet - dry) * 1000, double(left), double(top), double(gust), double(still));
    printf(bad ? "%d FAILED\n" : "ok\n", bad);
    return bad != 0;
}
