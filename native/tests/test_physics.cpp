#include <cstdio>

#include "sim/eraser.h"
#include "sim/fluids.h"
#include "sim/physics.h"
using namespace phys;
constexpr float DEG = PI / 180;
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
    // ------------------------------------------------------------------ the laws themselves, by the numbers
    const float dt = 1.f / 240;
    {   // falls as a stone does; in air a little slower, a thing of paper much slower; and steadily in the end
        World w;
        Body b = eraser({0, 10, 0});
        w.add(b);
        b.p = {1, 10, 0}, b.h = {0.017f, 0.021f, 0.010f}, b.mass(0.0008f), w.add(b);
        for (int i = 0; i < 240; i++) w.advance(dt);
        const float fell = 10 - w.bodies[0].p.y, paper = 10 - w.bodies[1].p.y;
        CHECK(std::fabs(fell - 4.905f) < 0.12f && w.bodies[0].v.y > -9.81f, "fell %.3f m in a second", fell);
        for (int i = 0; i < 1200; i++) w.bodies[1].q = {}, w.advance(dt);
        const float vt = std::sqrt(2 * 0.0008f * 9.81f / (AIR * 1.05f * 4 * 0.017f * 0.010f));
        CHECK(paper < fell - 0.05f && std::fabs(-w.bodies[1].v.y - vt) < 0.03f * vt, "paper falls at %.2f, not %.2f m/s", -w.bodies[1].v.y, vt);
        printf("  fall %.3f m (4.905 without air), paper ends at %.2f m/s (%.2f by the formula)\n", fell, -w.bodies[1].v.y, vt);
    }
    {   // the slope at which it begins to slide is the one whose tangent is the friction; once it slides it is held less
        float at = 0;
        for (float deg = 20; deg < 45 && at == 0; deg += 1) {
            World w;
            Static s;
            const quat q = axisAngle({0, 0, 1}, deg * DEG);
            s.c = rotate(q, {0, -0.05f, 0}), s.r = toMat(q), s.h = {2, 0.05f, 1}, s.friction = 0.5f;
            w.statics.push_back(s);
            Body b = eraser(rotate(q, {0, 0.0081f, 0}), q * axisAngle({1, 0, 0}, PI / 2));
            b.friction = 0.5f, w.add(b);
            for (int i = 0; i < 240; i++) w.advance(dt);
            if (length(w.bodies[0].p - b.p) > 0.02f) at = deg;
        }
        CHECK(std::fabs(at - std::atan(0.5f) / DEG) < 1.6f, "slides at %.0f degrees, not %.1f", at, std::atan(0.5f) / DEG);
        World w = floorWorld();
        w.statics[0].friction = 0.5f;
        Body b = eraser({0, 0.0081f, 0}, axisAngle({1, 0, 0}, PI / 2));
        b.friction = 0.5f, b.v = {1, 0, 0}, w.add(b);
        for (int i = 0; i < 24; i++) w.advance(dt);
        const float dec = (1 - w.bodies[0].v.x) / 0.1f;
        for (int i = 0; i < 240; i++) w.advance(dt);
        const float way = w.bodies[0].p.x, must = 1 / (2 * 0.5f * KINETIC * 9.81f);
        CHECK(std::fabs(dec - 0.5f * KINETIC * 9.81f) < 0.3f && std::fabs(way - must) < 0.08f * must, "slows at %.2f, stops after %.3f not %.3f m", dec, way, must);
        printf("  starts to slide at %.0f deg (26.6), slows at %.2f m/s2 (%.2f), stops after %.1f cm (%.1f)\n", at, dec, 0.5f * KINETIC * 9.81f, 100 * way, 100 * must);
    }
    {   // a ball comes back to e^2 of the height, again and again
        World w = floorWorld();
        Body b;
        b.ball = true, b.h = {0.0085f, 0.0085f, 0.0085f}, b.mass(0.006f), b.restitution = 0.72f, b.p = {0, 0.5f, 0};
        w.add(b);
        float top = 0;
        bool down = true;
        for (int i = 0; i < 480 && !(top > 0 && w.bodies[0].v.y < 0); i++) { w.advance(dt); if (down && w.bodies[0].v.y > 0) down = false; if (!down) top = std::max(top, w.bodies[0].p.y - 0.0085f); }
        const float must = 0.72f * 0.72f * 0.4915f;
        CHECK(std::fabs(top - must) < 0.09f * must, "bounces to %.3f, not %.3f", top, must);
        printf("  bounces to %.1f cm (%.1f)\n", 100 * top, 100 * must);
    }
    {   // nothing outside: momentum and turning momentum stay what they were, through every blow; energy only goes down
        World w;
        w.gravity = {};
        Rng r(9);
        for (int i = 0; i < 12; i++) { Body b = eraser({r.range(-0.1f, 0.1f), r.range(-0.1f, 0.1f), r.range(-0.1f, 0.1f)}, normalize(quat{r.normal(), r.normal(), r.normal(), r.normal()})); b.mass(0.03f + 0.03f * r.f()), b.v = b.p * -6.f + r.dir() * 0.2f, b.w = r.dir() * 9.f, b.angDamp = 0; w.add(b); }
        auto sum = [&](vec3& P, vec3& L, float& E) {
            P = L = {}, E = 0;
            for (const Body& b : w.bodies) {
                const float m = 1 / b.invM;
                const vec3 l = rotate(conj(b.q), b.w), Iw{l.x / b.invI.x, l.y / b.invI.y, l.z / b.invI.z};
                P += b.v * m, L += cross(b.p, b.v * m) + rotate(b.q, Iw), E += 0.5f * m * len2(b.v) + 0.5f * dot(l, Iw);
            }
        };
        vec3 P0, L0, P, L;
        float E0, E, high = 0, size = 0, turn = 0;
        w.airless = true, sum(P0, L0, E0);
        for (const Body& b : w.bodies) size += length(b.v) / b.invM, turn += length(cross(b.p, b.v)) / b.invM;
        int blows = 0;
        for (int i = 0; i < 480; i++) w.advance(dt), blows += int(w.hits.size()), sum(P, L, E), high = std::max(high, E);
        CHECK(length(P - P0) < 0.01f * size && length(L - L0) < 0.05f * turn, "momentum off by %.4f of %.4f, turning by %.6f of %.6f", length(P - P0), size, length(L - L0), turn);
        CHECK(high < 1.02f * E0 && E < E0 && blows > 5, "energy %.4f -> %.4f, highest %.4f, %d blows", E0, E, high, blows);
        printf("  %d blows: momentum off by %.2f %%, turning momentum by %.2f %%, energy %.1f -> %.1f mJ\n", blows, 100 * length(P - P0) / size, 100 * length(L - L0) / turn, 1000 * E0, 1000 * E);
    }
    {   // thrown spinning about its middle axis it tumbles over by itself; about the others it does not
        World w;
        w.gravity = {}, w.airless = true;
        Body b = eraser({});
        b.angDamp = 0;
        float least[3];
        for (int k = 0; k < 3; k++) {
            World v = w;
            vec3 ax{};
            ax[k] = 20, b.w = ax + vec3{0.1f, 0.1f, 0.1f}, v.add(b), least[k] = 1;
            for (int i = 0; i < 960; i++) v.advance(dt), least[k] = std::min(least[k], dot(normalize(rotate(conj(v.bodies[0].q), v.bodies[0].w)), normalize(ax)));
        }
        const vec3 I{1 / b.invI.x, 1 / b.invI.y, 1 / b.invI.z};
        const int mid = (I.x > I.y) == (I.x < I.z) ? 0 : (I.y > I.x) == (I.y < I.z) ? 1 : 2;
        CHECK(least[mid] < -0.5f && least[(mid + 1) % 3] > 0.8f && least[(mid + 2) % 3] > 0.8f, "no tumbling: %.2f %.2f %.2f, middle %d", least[0], least[1], least[2], mid);
        printf("  spin about the middle axis turns over (%.2f), about the others it holds (%.2f %.2f)\n", least[mid], least[(mid + 1) % 3], least[(mid + 2) % 3]);
    }
    {   // blood: a bead stays where its weight cannot beat its rim, a heavier one runs, the faster the heavier it is
        auto wall = [](float deg) {
            Patch p;
            const quat q = axisAngle({1, 0, 0}, deg * DEG);
            p.o = {-0.25f, 0.5f, 0}, p.u = {1, 0, 0}, p.v = rotate(q, {0, 0, 1}), p.n = rotate(q, {0, 1, 0}), p.w = 0.5f, p.h = 1.0f;
            return p;
        };
        const std::vector<Target> none;
        auto bead = [](float V) { Fluids::Rill r; r.on = Fluids::Rill::Patch, r.which = 0, r.uv = {0.5f, 0.1f}, r.V = V; return r; };
        float least = 0, speed[3] = {}, reach[3] = {};
        for (float V = 0.5f; V < 40 && least == 0; V *= 1.12f) {
            Fluids f;
            f.patches = {wall(90)};
            Fluids::Rill r = bead(V);
            r.p = f.patches[0].point(r.uv), r.n = f.patches[0].n, f.seep(r);
            for (int i = 0; i < 60; i++) f.advance(1.f / 60, none), f.run(1.f / 60);
            if (!f.rills.empty() ? f.rills[0].way > 1 : f.laid_ > 0 && f.splats.size() > 2) least = V;
        }
        const Wetting plate{1.25f, 0.75f};
        float must = 0.5f;
        while (fluid::density(0) * 9.81f * must * 1e-9f < fluid::grip(must * 1e-9f, plate, 0)) must *= 1.01f;
        CHECK(least > 0 && std::fabs(least - must) < 0.18f * must, "begins to run at %.1f mm3, not %.1f", least, must);
        const float V3[3] = {12, 20, 35};
        for (int k = 0; k < 3; k++) {
            Fluids f;
            f.patches = {wall(90)};
            Fluids::Rill r = bead(V3[k]);
            r.p = f.patches[0].point(r.uv), r.n = f.patches[0].n, f.seep(r);
            float in = V3[k], worst = 0;
            for (int i = 0; i < 1200; i++) {
                f.advance(1.f / 60, none), f.run(1.f / 60);
                if (!f.rills.empty()) speed[k] = std::max(speed[k], f.rills[0].U), reach[k] = std::max(reach[k], f.rills[0].way);
                worst = std::max(worst, std::fabs(f.laid_ + f.moving() - in) / in);
            }
            CHECK(worst < 0.01f, "%.1f %% of the blood has vanished or come from nowhere", 100 * worst);
        }
        CHECK(speed[0] < speed[1] && speed[1] < speed[2] && speed[0] > 0.004f && speed[2] < 0.45f && reach[0] < reach[2], "speeds %.3f %.3f %.3f", speed[0], speed[1], speed[2]);
        printf("  blood on a wall: runs from %.1f mm3 on (%.1f by Furmidge); 12, 20, 35 mm3 run at %.0f, %.0f, %.0f mm/s and come %.0f, %.0f, %.0f mm far\n", least, must, 1000 * speed[0], 1000 * speed[1], 1000 * speed[2], reach[0], reach[1], reach[2]);
        // blood that stands is thick, blood that is driven is thin; and it clots
        CHECK(fluid::viscosity(0, 1, 0) > 2.0f * fluid::viscosity(0, 200, 0) && fluid::viscosity(0, 50, 90) > 4 * fluid::viscosity(0, 50, 0), "no shear thinning, no clotting");
    }
    for (float lean : {40.f, 14.f}) {   // down a slope, over its edge - round the corner, or hanging there and falling - and into a pool below: not a drop is lost
        Fluids f;
        World w = floorWorld();
        Static s;
        const quat q = axisAngle({0, 0, 1}, -lean * DEG);
        s.c = {0, 0.20f, 0}, s.r = toMat(q), s.h = {0.05f, 0.012f, 0.05f}, w.statics.push_back(s);
        Patch p;
        p.o = {-0.4f, 0, -0.4f}, p.u = {1, 0, 0}, p.v = {0, 0, 1}, p.n = {0, 1, 0}, p.w = p.h = 0.8f;
        f.patches = {p}, f.world = &w;
        const std::vector<Target> none;
        float in = 0, worst = 0, floor_ = 0;
        int sides = 0, hangs = 0, fell = 0;
        for (int i = 0; i < 1500; i++) {
            if (i < 300 && i % 6 == 0) { const float r = 0.0014f; f.emit({-0.02f, 0.30f, 0.004f * f.rng.f()}, {0, -0.2f, 0}, r, 0), in += 4.18879f * r * r * r * 1e9f; }
            const size_t before = f.landed.size();
            f.advance(1.f / 60, none), f.run(1.f / 60);
            for (size_t k = before; k < f.landed.size(); k++) if (f.landed[k].patch == 0 && f.landed[k].r > 0.0008f) floor_ += 4.18879f * std::pow(f.landed[k].r, 3.f) * 1e9f;
            for (const auto& r : f.rills) sides |= r.on == Fluids::Rill::Solid ? std::fabs(dot(r.n, s.r.c[1])) > 0.9f ? 1 : 2 : 0, hangs += r.rim;
            fell = std::max(fell, int(f.shed_ > 0));
            worst = std::max(worst, std::fabs(f.laid_ + f.moving() + floor_ - in) / std::max(in, 60.f));
            f.clearFrame();
        }
        CHECK(sides == (lean > 30 ? 1 : 3) && hangs > 0 && fell && floor_ > 0.15f * in, "sides %d, hung %d, fell %d, on the floor %.0f of %.0f mm3", sides, hangs, fell, floor_, in);
        CHECK(worst < 0.03f, "%.1f %% lost on the way", 100 * worst);
        CHECK(!f.streaks.empty(), "it left no trace on the block");
        printf("  over the edge: %.0f mm3 in, %.0f on the floor below, %.0f left on the way (%d streaks), off by at most %.1f %%\n", in, floor_, f.laid_, int(f.streaks.size()), 100 * worst);
        // Tate: what a rim can carry
        const float most = fluid::hang(0.0011f, 0) * 1e9f;
        CHECK(most > 8 && most < 40, "a drop of %.0f mm3", most);
    }
    {   // a pencil lead, thin as a hair: spun, thrown and rolled hard, among blocks; it stays in this world and wins no energy
        for (int k = 0; k < 24; k++) {
            World w;
            w = floorWorld();
            for (int i = 0; i < 3; i++) { Body b; b.h = {0.0074f, 0.0215f, 0.0055f}, b.mass(0.045f), b.p = {0.025f * float(i), 0.022f, 0.012f}; w.add(b); }
            Body l;
            l.h = {0.0007f, 0.0200f, 0.0007f}, l.mass(0.0012f), l.restitution = 0.35f, l.friction = 0.35f, l.angDamp = 2;
            l.p = {0.01f * float(k % 5), 0.03f + 0.001f * float(k), 0}, l.q = axisAngle(normalize(vec3{float(k % 3) - 1, 0.3f, float(k % 4) - 1.5f}), 0.4f * float(k));
            l.v = {0.4f * float(k % 7) - 1.2f, -0.6f, 0.3f * float(k % 5)}, l.w = {40.f * float(k % 6) - 100, 60.f * float(k), 30.f * float(k % 5)};
            const int id = w.add(l);
            const float before = length(l.v);
            bool sane = true;
            float fast = 0;
            for (int i = 0; i < 480; i++) {
                w.advance(1.f / 240);
                const Body& b = w.bodies[size_t(id)];
                sane = sane && std::isfinite(b.p.x + b.p.y + b.p.z + b.v.x + b.w.x + b.w.y + b.w.z + b.q.w);
                if (sane) fast = std::max(fast, length(b.v));
            }
            CHECK(sane, "lead %d is nowhere", k);
            CHECK(fast < before + 2.5f, "lead %d: thrown at %.2f m/s, flew at %.2f", k, before, fast);
        }
    }
    printf(bad ? "physics: %d failures\n" : "physics: ok\n", bad);
    return bad != 0;
}
