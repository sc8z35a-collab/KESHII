#include <cstdio>

#include "sim/physics.h"
using namespace phys;
static int bad = 0;
#define CHECK(c, ...) do { if (!(c)) { bad++; printf("FAIL %s:%d %s | ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); printf("\n"); } } while (0)
static Body eraser(vec3 p, quat q = {}) {
    Body b;
    b.p = p, b.q = q, b.mass(0.045f);
    return b;
}
static World floorWorld() {
    World w;
    Static s;
    s.c = {0, -0.05f, 0}, s.h = {1, 0.05f, 1};
    w.statics.push_back(s);
    return w;
}
int main() {
    {   // stands, settles, sleeps
        World w = floorWorld();
        int a = w.add(eraser({0, 0.036f, 0}));
        for (int i = 0; i < 180; i++) w.advance(1.f / 60);
        CHECK(std::fabs(w.bodies[0].p.y - 0.035f) < 0.0005f, "y=%f", w.bodies[0].p.y);
        CHECK(rotate(w.bodies[0].q, {0, 1, 0}).y > 0.999f, "tilted");
        CHECK(w.bodies[size_t(a)].asleep, "still awake");
    }
    {   // a stack of five lying erasers stays put
        World w = floorWorld();
        quat lie = axisAngle({1, 0, 0}, PI / 2);
        for (int i = 0; i < 5; i++) w.add(eraser({0, 0.0085f + 0.0165f * float(i), 0}, lie));
        for (int i = 0; i < 300; i++) w.advance(1.f / 60);
        for (int i = 0; i < 5; i++) CHECK(std::fabs(w.bodies[size_t(i)].p.x) < 0.002f && std::fabs(w.bodies[size_t(i)].p.y - (0.008f + 0.016f * float(i))) < 0.001f, "layer %d at %f %f", i, w.bodies[size_t(i)].p.x, w.bodies[size_t(i)].p.y);
    }
    {   // pushed at the top: topples and cannot get up
        World w = floorWorld();
        w.add(eraser({0, 0.035f, 0}));
        w.bodies[0].impulse({0, 0, -0.02f}, {0, 0.07f, 0});
        for (int i = 0; i < 240; i++) w.advance(1.f / 60);
        CHECK(std::fabs(rotate(w.bodies[0].q, {0, 1, 0}).y) < 0.05f, "up=%f", rotate(w.bodies[0].q, {0, 1, 0}).y);
        CHECK(std::fabs(w.bodies[0].p.y - 0.008f) < 0.0006f, "y=%f", w.bodies[0].p.y);
    }
    {   // thrown at a wall at 6 m/s: no tunnelling, energy does not grow
        World w = floorWorld();
        Static s;
        s.c = {0, 0.5f, -0.55f}, s.h = {1, 0.5f, 0.05f};
        w.statics.push_back(s);
        w.add(eraser({0, 0.25f, 0}));
        w.bodies[0].v = {0, 0.5f, -6}, w.bodies[0].w = {20, 3, 11};
        float worst = 0, hit = 0;
        for (int i = 0; i < 360; i++) {
            w.advance(1.f / 60);
            worst = std::min(worst, w.bodies[0].p.z);
            for (auto& h : w.hits) hit = std::max(hit, h.speed);
            CHECK(length(w.bodies[0].v) < 7.5f, "speed %f", length(w.bodies[0].v));
        }
        CHECK(worst > -0.5f, "z=%f", worst);
        CHECK(hit > 4, "hit speed %f", hit);
        CHECK(w.bodies[0].asleep, "never settled");
    }
    {   // held by the head: follows the fingers, stays roughly upright, comes to rest
        World w = floorWorld();
        w.add(eraser({0, 0.035f, 0}));
        Body& b = w.bodies[0];
        b.held = true, b.grip = {0, 0.02f, 0.008f}, b.target = {0.1f, 0.2f, 0.1f};
        for (int i = 0; i < 120; i++) w.advance(1.f / 60);
        CHECK(length(b.point(b.grip) - b.target) < 0.012f, "off by %f", length(b.point(b.grip) - b.target));
        CHECK(length(b.w) < 0.5f, "spinning %f", length(b.w));
    }
    {   // turntable: rides along, falls off when the centre of mass is past the rim
        World w = floorWorld();
        Static d;
        d.disc = true, d.c = {0, 0.018f, 0}, d.h = {0.071f, 0.018f, 0}, d.spin = 1.5f;
        w.statics.push_back(d);
        w.add(eraser({0.03f, 0.072f, 0}));
        w.add(eraser({-0.077f, 0.072f, 0}));
        for (int i = 0; i < 120; i++) w.advance(1.f / 60);
        CHECK(std::fabs(w.bodies[0].p.y - 0.071f) < 0.001f, "y=%f", w.bodies[0].p.y);
        CHECK(std::fabs(w.bodies[0].w.y - 1.5f) < 0.2f, "spin %f", w.bodies[0].w.y);
        CHECK(w.bodies[1].p.y < 0.045f, "did not fall: %f", w.bodies[1].p.y);
    }
    {   // a heap of thirty thrown together settles without exploding
        World w = floorWorld();
        Rng r(4);
        for (int i = 0; i < 30; i++) w.add(eraser({r.range(-0.1f, 0.1f), 0.1f + 0.03f * float(i), r.range(-0.1f, 0.1f)}, normalize(quat{r.normal(), r.normal(), r.normal(), r.normal()})));
        float top = 0;
        for (int i = 0; i < 600; i++) {
            w.advance(1.f / 60);
            for (auto& b : w.bodies) top = std::max(top, length(b.v));
        }
        int moving = 0, below = 0;
        for (auto& b : w.bodies) moving += length(b.v) > 0.05f, below += b.p.y < 0.004f;
        CHECK(moving <= 1 && below == 0, "moving %d below %d", moving, below);
        CHECK(top < 6.5f, "top speed %f", top);
    }
    printf(bad ? "physics: %d failures\n" : "physics: ok\n", bad);
    return bad != 0;
}
