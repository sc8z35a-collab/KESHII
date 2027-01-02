// What the air, the water and the cold do to everybody and everything in the room, moment for moment (docs/PHYSICS.md).
#include "game/stage.h"
#include "sim/nature.h"

using namespace mind;
using namespace phys;
namespace N = nature;

constexpr float COAT_AREA = 0.0042f, COAT_DRINKS = 0.0011f;        // m^2 of cardboard round one of them, and kg of water it can hold

// How the air moves at that place: the breath of the room, what a door pushes before it, what a hand drags along, what rises over the heater.
vec3 Stage::airAt(vec3 p) const {
    const float t = float(time);
    const int in = site == HOME ? houseOf(p) : -1;
    const float base = site == PIT ? 0.16f : site == FACTORY ? 0.05f : in >= 0 ? 0.012f * draught(p) : 0.03f;
    vec3 u = vec3{0.8f + 0.5f * noise1(t * 0.23f, 501), 0.12f * noise1(t * 0.4f, 502), 0.7f * noise1(t * 0.19f, 503)} * base;
    for (const Gust& g : gusts_) {                                  // it rolls on as a jet does, and turns into the room
        const vec3 d = p - g.p;
        const float way = std::max(dot(d, g.n), 0.f), side = length(d - g.n * dot(d, g.n)), w = g.r + 0.11f * way;
        if (dot(d, g.n) > -g.r) u += g.n * (N::jet(g.v, 2 * g.r, way) * std::exp(-sq(side / w)));
    }
    if (hand_.there) if (const float s = length(hand_.v); s > 0.05f) {       // a hand is a wall to them, and drags as much air along as it is wide
        const float d = length(p - hand_.p);
        if (d < 0.14f) u += hand_.v * (0.55f * std::exp(-sq(d / 0.055f)));
    }
    if (stove > 0.02f && site == HOME) {
        const vec3 d = p - stoveP;
        const float z = d.y + 0.02f, w = 0.018f + 0.12f * z, r = len2(vec3{d.x, 0, d.z});
        if (z > 0) u.y += N::plume(9 * stove, z) * std::exp(-r / (w * w));
    }
    return u;
}
void Stage::weather(float dt, Fx& fx) {
    // ---- doors: what they sweep over has to go somewhere, and comes out where they stand open
    for (size_t i = 0; i < gusts_.size();) if ((gusts_[i].v *= std::exp(-dt / 0.45f)) < 0.01f) gusts_[i] = gusts_.back(), gusts_.pop_back(); else i++;
    if (site == HOME) for (int h = 0; h < 2; h++) {
        const float a = cages[h].doorA, was = swung_[h];
        swung_[h] = a;
        if (was < 0 || doorStatic_[h] < 0 || dt <= 0) continue;
        const phys::Static& d = phys.statics[size_t(doorStatic_[h])];
        const float turn = (a - was) / dt * (165 * PI / 180), rim = turn * 2 * d.h.x;                       // rad/s, and how fast its edge goes
        if (std::fabs(rim) < 0.05f) continue;
        // half a cylinder of air in the time it takes: Q = omega * w^2 / 2 * h, through w * h
        const float v = 0.5f * std::fabs(rim);
        Gust* g = nullptr;
        for (Gust& k : gusts_) if (k.of == h) g = &k;
        if (!g) gusts_.push_back({}), g = &gusts_.back();
        g->of = h, g->p = d.c, g->n = vec3{0, 0, turn > 0 ? 1.f : -1.f}, g->r = d.h.y, g->v = std::max(g->v, v);
    }
    // ---- what is light goes along once the wind is stronger than what holds it: an empty sleeve, a flake, a chip
    auto blown = [&](int body, float area) {
        if (body < 0) return;
        Body& b = phys.bodies[size_t(body)];
        if (b.invM <= 0 || b.held) return;
        const vec3 rel = airAt(b.p) - b.v;
        const float s = length(rel), f = N::windForce(s, area), m = 1 / b.invM;
        if (s < 0.05f) return;
        const float still = len2(b.v) < 1e-5f ? N::friction(b.mat, M_WOOD) * m * N::G : 0.f;
        if (f > still) b.wake();                                   // what the air does to it from then on is the business of the solver
    };
    for (Loose& l : loose) if (!l.held && l.keeper < 0) blown(l.body, 0.0013f);
    for (Thing& t : things) if (t.kind == Thing::Chip && t.holder < 0) blown(t.body, 0.00003f);
    (void)fx;
}
// Its coat and its blood.
void Stage::laws(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    if (a.body < 0) return;
    Body& b = phys.bodies[size_t(a.body)];
    Sleeve& s = e.sleeve;
    // ---- cardboard drinks: it gets heavy with it, and the wind and the warmth carry it off again
    const float wind = length(airAt(b.p) - b.v), wet = std::max(s.wet, 0.f), c = 10 + 45 * e.mind.phys[WARMTH] + 14 * glow(foot(a));
    if (!e.naked() && wet > 0) s.wet = std::max(0.f, wet - SWIFT * N::dries(clampf(c, 5, 45), site == PIT ? 0.85f : 0.5f, wind) * COAT_AREA / COAT_DRINKS * dt);
    const float m = std::max(0.045f * e.volume, 0.006f) + (e.naked() ? 0.f : COAT_DRINKS * wet);
    if (b.invM > 0 && std::fabs(1 / b.invM - m) > 0.0001f) b.mass(m);
    // ---- soaked, it tears by itself wherever something pulls on it
    if (!e.naked() && wet > 0.3f) {
        const float pull = 0.7f * a.tug + 0.10f * sat(length(b.v) / 0.3f) * (a.lying ? 1.f : 0.3f), hold = N::paper(wet) / N::paper(0);
        if (pull * 0.16f > hold && a.e.mind.why.builds(dt * 1.4f)) {
            s.torn = sat(s.torn + 0.05f), s.loose = std::min(1.f, s.loose + 0.02f);
            if (a.tug > 0.3f) s.lost = std::min(s.lost + 0.8f, 16.f), fx.play(Snd::Rip, shoulder(a), 0.16f, 0.75f);
        }
    }
    // ---- the blood goes where it is pulled: with the head below the heart it gathers there, and it takes a while to get back
    const float up = body::dirWorld(a.g, {0, 1, 0}).y, load = N::column(N::of(N::BLOOD), 0.024f * -up) / 250;       // 24 mm from the heart to the brow
    a.a.flush = approach(a.a.flush, e.dead ? 0.6f * sat(load) : sat(1.15f * load) * e.blood, load > a.a.flush ? 0.22f : 0.45f, dt);
    if (e.dead) return;
    if (a.a.flush > 0.75f && up < -0.5f) a.a.dizzy = std::max(a.a.dizzy, 0.42f * smooth(0.75f, 1, a.a.flush)), e.mind.phys[NAUSEA] = sat(e.mind.phys[NAUSEA] + 0.012f * dt);
    if (a.a.flush > 0.45f && up > 0.7f) a.a.dizzy = std::max(a.a.dizzy, 0.55f * a.a.flush);                          // set upright all at once: it falls out of the head again
    // ---- a scab shrinks as it dries, until it lets go of what has grown beneath it
    if (wind > 0.02f || len2(b.w) > 0.5f) for (int i = 0; i < 4; i++) {
        Wound& w = e.wound[size_t(i)];
        if (!w.on() || w.bleed > 0.02f || w.healed < 0.30f || w.healed > 0.85f || !e.mind.why.builds(dt * 0.004f * (0.3f + N::dries(clampf(c, 5, 45), 0.5f, wind) / 3e-5f))) continue;
        const vec3 at = e.centre() + w.n * (w.d - dot(w.n, e.centre()));
        for (int k = 0; k < 3; k++) fluids.emit(restToWorld(a, at + e.mind.why.dir() * 3.f), b.v + body::dirWorld(a.g, w.n) * 0.05f, e.mind.why.range(0.0003f, 0.0006f), 3, e.id);
        w.fresh = std::min(0.6f, w.fresh + 0.10f), scabs_++;
    }
}
