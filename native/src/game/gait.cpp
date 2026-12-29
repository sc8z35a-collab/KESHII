// How they get about. There are no legs, but either lower corner holds a strong muscle: on these two they walk, one corner
// carrying while the other swings past it, and with the whole body behind it they leap. Nor is a fall the end: on the
// arms, on the corners alone or with both together they work themselves up again.
#include "game/rules.h"
#include "game/stage.h"

using namespace mind;
using namespace will;
using phys::Body;

namespace {
float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
float heading(const quat& q) { const vec3 z = rotate(q, {0, 0, 1}); return std::atan2(z.x, z.z); }
float wrap(float a) { return std::remainder(a, 2 * PI); }
// Muscles drive the body so that `pivot` (local) stays at `at` while it turns to q; with limited strength.
void servo(Body& b, vec3 at, vec3 pivot, quat q, float force, float torque, float rate, float rateQ) {
    b.held = true, b.through = false, b.grip = {}, b.targetQ = q, b.target = at - rotate(q, pivot);
    b.holdForce = force, b.holdTorque = torque, b.holdRate = rate, b.holdRateQ = rateQ, b.wake();
}
// Keeps its feet: a limited moment toward upright.
void upright(Body& b, vec3 up, float limit, float dt) {
    vec3 t = cross(up, vec3{0, 1, 0}) * 0.060f - vec3{b.w.x, 0, b.w.z} * 0.0011f;
    const float l = length(t);
    if (l > limit) t = t * (limit / l);
    b.w += b.angular(t * dt);
}
}  // namespace

bool Stage::corner(const Actor& a, int side) const { return a.e.lo.y < 1.5f && a.e.holds({float(side) * 13.2f, 1.6f, 0}); }
int Stage::corners(const Actor& a) const { return int(corner(a, 1)) + int(corner(a, -1)); }
float Stage::vim(const Actor& a) const {
    const Eraser& e = a.e;
    const Mind& m = e.mind;
    return (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood) * (1 - 0.35f * m.phys[FATIGUE]) * (0.7f + 0.5f * m.trait[VIGOUR]) * smooth(0.15f, 0.55f, m.phys[AWAKE]) * (1 + 0.25f * m.phys[ADRENALINE] + 0.25f * m.high);
}
bool Stage::able(const Actor& a) const {
    const Mind& m = a.e.mind;
    return !a.e.dead && !a.pinned && corners(a) > 0 && a.e.blood > 0.35f && m.phys[AWAKE] > 0.35f && !m.out() && !m.ordeal.rules();
}
void Stage::stopGait(Actor& a) {
    Gait& g = a.gait;
    if (g.kind != Gait::None && g.kind != Gait::Air && a.body >= 0 && !a.held && a.guide.kind == Guide::None) {
        Body& b = phys.bodies[size_t(a.body)];
        b.held = false, b.through = true;
    }
    g.kind = Gait::None, g.moved = false, g.swing = 0, g.press = 0;
}
void Stage::knock(Actor& a, vec3 j, vec3 at, float daze) {
    if (a.body < 0) return;
    stopGait(a);
    a.gait.daze = std::max(a.gait.daze, daze);
    phys.bodies[size_t(a.body)].impulse(j, at);
}
// What it stands on may be moving.
vec3 Stage::carried(const Actor& a) const {
    if (site != FACTORY || belt < 0) return {};
    const phys::Static& s = phys.statics[size_t(belt)];
    const vec3 d = foot(a) - s.c;
    if (std::fabs(dot(d, s.r.c[0])) > s.h.x + 0.01f || std::fabs(dot(d, s.r.c[2])) > s.h.z + 0.01f || std::fabs(dot(d, s.r.c[1]) - s.h.y) > 0.012f) return {};
    return s.surfaceVel;
}
float Stage::headroom(const Actor& a) const {
    if (site == HOME)
        if (int k = storeyOf(foot(a)); k >= 0 && !(k == planAt(foot(a)).floors - 1 && cageAt(foot(a)).window)) return planAt(foot(a)).level(k) + TankPlan::PITCH - TankPlan::SLAB - foot(a).y - a.e.hi.y * 0.001f;
    return 0.3f;
}
// Nothing tall in the way, that far ahead.
bool Stage::open(const Actor& a, vec3 dir, float dist) const {
    const vec3 o = boxOf(a).c;
    for (auto& k : actors)
        if (k.get() != &a && !k->held && !k->hidden && k->body >= 0) {
            phys::Box b = boxOf(*k);
            b.h += vec3{0.010f, 0, 0.010f};
            if (float t = phys::rayBox(o, dir, b); t >= 0 && t < dist + 0.012f) return false;
        }
    for (const phys::Static& s : phys.statics)
        if (s.on && !s.disc)
            if (float t = phys::rayBox(o, dir, {s.c, s.r, s.h + vec3{0.006f, 0, 0.006f}}); t >= 0 && t < dist + 0.012f) return false;
    return true;
}
// Past whoever stands in the way, and past the places where one falls: they know what a chute, a press and a hole are.
vec3 Stage::around(const Actor& a, vec3 via, int target) const {
    const vec3 f = foot(a);
    vec3 d = via - f;
    d.y = 0;
    const float L = length(d);
    if (L < 0.02f) return via;
    d = d * (1 / L);
    const vec3 n = cross(vec3{0, 1, 0}, d);
    vec3 best = via;
    float near = 1e9f;
    auto avoid = [&](vec3 c, float r) {
        vec3 q = c - f;
        q.y = 0;
        const float along = dot(q, d), off = dot(q, n);
        if (along < 0.004f || along > std::min(L + r * 0.5f, 0.17f + r) || std::fabs(off) > r || along >= near || flat(via - c) < r * 0.8f) return;
        near = along, best = c - n * ((off >= 0 ? 1.f : -1.f) * (r + 0.012f)), best.y = via.y;
    };
    for (auto& k : actors)
        if (k.get() != &a && k->e.id != target && !k->held && !k->hidden && k->body >= 0 && std::fabs(foot(*k).y - f.y) < 0.04f) avoid(boxOf(*k).c, k->lying ? 0.032f : 0.026f);
    if (site == FACTORY) avoid({-0.232f, 0, -0.004f}, 0.064f), avoid({-0.135f, 0, -0.345f}, 0.062f);
    else if (site == PIT) avoid({-0.455f, 0, -0.235f}, 0.080f), avoid({0.470f, 0, -0.300f}, 0.055f);
    else if (const int k = storeyOf(f); k > 0)
        for (const struct Ladder& l : planAt(f).ladders)
            if (l.from == k - 1) avoid({l.x, f.y, -planAt(f).d / 2 + TankPlan::HOLE_D * 0.5f}, 0.030f);
    return best;
}

// One corner carries, the body leans over it, the other corner swings past.
void Stage::stride(Actor& a, vec3 goal, float dt, float haste, Fx& fx, bool still) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Gait& g = a.gait;
    Body& b = phys.bodies[size_t(a.body)];
    const float v = clampf(vim(a), 0.25f, 1.35f);
    auto plant = [&] {
        const vec3 c = e.centre() * 0.001f;
        g.pivot = vec3{float(g.side) * 0.015f, e.lo.y * 0.001f, 0} - c;
        g.at = b.p + rotate(b.q, g.pivot);
        float low = 1e9f;
        for (int i = 0; i < 4; i++) low = std::min(low, (b.p + rotate(b.q, vec3{i & 1 ? 0.015f : -0.015f, e.lo.y * 0.001f, i & 2 ? 0.008f : -0.008f} - c)).y);
        g.at.y = low - 0.0003f;
    };
    if (g.kind != Gait::Walk) {
        if (g.kind != Gait::None || (!phys.supported(a.body) && !b.asleep)) return;
        g.kind = Gait::Walk, g.yaw = heading(b.q), g.amp = 0, g.phase = 0, g.side = rng.chance(0.5f) ? 1 : -1, g.off = 0;
        plant();
    }
    g.moved = true, g.at += carried(a) * dt;
    vec3 d = goal - foot(a);
    d.y = 0;
    const float far = length(d), diff = far > 0.002f ? wrap(std::atan2(d.x, d.z) - g.yaw) : 0, rate = (2.2f + 3.2f * haste) * v * dt;
    g.yaw = wrap(g.yaw + clampf(diff, -rate, rate));
    g.amp = approach(g.amp, still ? 0.f : (0.34f + 0.12f * haste) * sat(1.25f * std::cos(clampf(diff, -1.57f, 1.57f)) - 0.25f) * sat(far / 0.015f), 9, dt);
    g.phase += dt * (3.2f + 3.6f * haste) * v;
    if (g.phase >= 1) {
        g.phase = std::fmod(g.phase, 1.f), g.side = -g.side;
        plant();
        m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.0006f * (1 + haste) * (1.3f - m.trait[VIGOUR]));
        fx.play(Snd::Tap, foot(a), 0.03f + 0.04f * haste, rng.range(1.5f, 1.9f));
        // blood under its feet is carried along
        vec2 uv;
        if (a.sole > 0.02f)
            for (size_t k = 0; k < fluids.patches.size(); k++)
                if (fluids.patches[k].n.y > 0.7f && fluids.patches[k].at(g.at, 0.012f, uv)) fluids.stain(int(k), uv, 0.0046f, 1, {0.05f * a.sole, 0, 0.02f * a.sole, 0}, 1.57f - g.yaw, 0.34f), a.sole *= 0.86f;
    }
    const float u = g.phase, lift = (0.12f + 0.05f * haste) * std::sin(PI * u), psi = -float(g.side) * g.amp * std::cos(PI * u);
    const quat q = axisAngle({0, 1, 0}, g.yaw + psi) * axisAngle({0, 0, 1}, -float(g.side) * lift);
    servo(b, g.at, g.pivot, q, 1.1f, 0.024f, 30, 26);
    g.swing = clampf(psi / 0.36f, -1, 1);
    g.off = phys.supported(a.body) ? 0 : g.off + dt;
    // run into something, pushed, or the ground is gone
    if (length(b.target - b.p) > 0.011f || dot(a.upAxis, rotate(q, {0, 1, 0})) < 0.86f || g.off > 0.09f) {
        stopGait(a);
        g.daze = std::max(g.daze, 0.15f), a.will.stuck += 0.45f;
        return;
    }
    act(a, Act::SwingArms, goal, 0.62f, 0.15f);
}

// Draws itself together and lets go.
void Stage::leap(Actor& a, vec3 goal, float haste, float strong) {
    stopGait(a);
    Gait& g = a.gait;
    Eraser& e = a.e;
    Body& b = phys.bodies[size_t(a.body)];
    vec3 d = goal - foot(a);
    d.y = 0;
    const float far = length(d), v = clampf(vim(a), 0.25f, 1.4f);
    if (far < 1e-4f) return;
    g.kind = Gait::Crouch, g.t = 0, g.dir = d * (1 / far), g.haste = haste;
    g.high = std::min(std::sqrt(2 * 9.81f * std::max(headroom(a) - 0.004f, 0.0015f)), lerp(0.55f, 0.95f, haste) * std::sqrt(v) * strong);
    g.fast = std::min(lerp(0.32f, 0.88f, haste) * v * strong, 1.05f * far * 9.81f / (2 * g.high));
    g.span = lerp(0.17f, 0.085f, haste) / clampf(v, 0.6f, 1.2f);
    g.yaw = heading(b.q);
    g.pivot = vec3{0, e.lo.y * 0.001f, 0} - e.centre() * 0.001f, g.at = b.p + rotate(b.q, g.pivot);
}

// Turns about the edge of its base that is still on the ground.
void Stage::rise(Actor& a, Fx& fx) {
    stopGait(a);
    Gait& g = a.gait;
    Eraser& e = a.e;
    Body& b = phys.bodies[size_t(a.body)];
    if (a.upAxis.y < -0.55f) {                                    // on its head: first it has to fall over
        const vec3 d = rng.dir();
        b.wake(), b.w += vec3{d.x, 0, d.z} * 7.f, g.rest = 0.6f;
        return;
    }
    const vec3 c = e.centre() * 0.001f;
    const float x0 = e.holds({-13, e.lo.y + 1.5f, 0}) ? -0.015f : e.lo.x * 0.001f, x1 = e.holds({13, e.lo.y + 1.5f, 0}) ? 0.015f : e.hi.x * 0.001f;
    vec3 k[4], w[4];
    float low = 1e9f;
    for (int i = 0; i < 4; i++) k[i] = vec3{i & 1 ? x1 : x0, e.lo.y * 0.001f, i & 2 ? 0.008f : -0.008f} - c, w[i] = b.p + rotate(b.q, k[i]), low = std::min(low, w[i].y);
    vec3 p, at;
    float n = 0;
    for (int i = 0; i < 4; i++) if (w[i].y < low + 0.0018f) p += k[i], at += w[i], n++;
    g.kind = Gait::Rise, g.t = 0, g.from = b.q, g.to = fromTo(a.upAxis, {0, 1, 0}) * b.q, g.pivot = p * (1 / n), g.at = at * (1 / n), g.at.y = low - 0.0002f;
    g.way = e.hands() == 2 ? 0 : e.hands() == 1 ? 1 : 2, g.off = 0;
    g.span = (g.way == 0 ? 0.80f : g.way == 1 ? 1.25f : 1.95f) / clampf(vim(a), 0.35f, 1.25f) * (1 - 0.35f * e.mind.arousal());
    if (rng.chance(0.22f)) cry(a, Voice::Effort, 0.25f, fx);
}
// Lies down of its own accord.
void Stage::lower(Actor& a) {
    stopGait(a);
    Gait& g = a.gait;
    Eraser& e = a.e;
    Body& b = phys.bodies[size_t(a.body)];
    const vec3 c = e.centre() * 0.001f;
    g.kind = Gait::Lower, g.t = 0, g.span = 1.1f, g.from = b.q, g.to = b.q * axisAngle({1, 0, 0}, -PI / 2);
    g.pivot = vec3{0, e.lo.y * 0.001f, -0.008f} - c, g.at = b.p + rotate(b.q, g.pivot);
}

// Toward `via`, one way or the other. haste 0..1. target: whom it is after and need not walk around.
void Stage::roam(Actor& a, vec3 via, float haste, float dt, Fx& fx, int target) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Gait& g = a.gait;
    Body& b = phys.bodies[size_t(a.body)];
    const vec3 f = foot(a);
    if (a.air || (g.kind != Gait::None && g.kind != Gait::Walk)) return;
    if (a.upAxis.y < 0.80f) {
        if (g.kind == Gait::Walk) stopGait(a);
        // down: up again, or on the arms where that fails
        if (able(a) && g.rest <= 0) { if (g.daze <= 0) rise(a, fx); }
        else if (e.hands()) act(a, Act::Crawl, via, 1.15f, 0.25f), crawl(a, via, dt, haste, fx);
        return;
    }
    if (g.daze > 0 && g.kind != Gait::Walk) return;
    if (!able(a)) {                                               // no corner left to stand on: down it goes, and on the arms
        if (b.asleep || phys.supported(a.body)) { vec3 d = via - f; d.y = 0; if (len2(d) > 1e-6f) b.wake(), b.w += cross(vec3{0, 1, 0}, normalize(d)) * 11.f; g.daze = 0.5f; }
        return;
    }
    const bool two = corners(a) == 2;
    via = around(a, via, target);
    vec3 d = via - f;
    d.y = 0;
    const float far = length(d);
    if (far < 1e-4f) return;
    d = d * (1 / far);
    const float diff = std::fabs(wrap(std::atan2(d.x, d.z) - heading(b.q)));
    float lust = 0.95f * haste + 0.35f * (m.trait[VIGOUR] - 0.5f) + (far > 0.15f ? 0.24f : 0.f) + 0.30f * m.high + 0.25f * m.emo[PANIC] + 0.25f * a.will.stuck - 0.7f * m.phys[FATIGUE] - 0.6f * m.stiff() - 0.25f * m.painTotal() - 0.25f * m.emo[DESPAIR];
    if (!two) lust += 1;                                          // on one corner there is nothing but hopping
    const bool free = g.kind != Gait::Walk || g.phase < 0.10f;
    if (free && diff < (two ? 1.1f : 4.f) && (far > 0.035f || !two) && lust > 0.52f + 0.22f * noise1(time * 0.6f, uint32_t(e.id)) && open(a, d, std::min(far, 0.09f))) leap(a, via, haste, 1);
    else if (two) stride(a, via, dt, haste, fx, false);
    // no headway
    if (length(f - a.will.was) > 0.006f) a.will.was = f, a.will.stuck = std::max(0.f, a.will.stuck - 0.5f);
    else a.will.stuck += dt;
}
// Turns toward somebody or something before dealing with it. True: it faces it, or cannot turn.
bool Stage::faces(Actor& a, vec3 p, float dt, Fx& fx) {
    if (a.lying || a.air || a.gait.daze > 0 || corners(a) < 2 || !able(a) || a.guide.kind != Guide::None) return true;
    if (a.gait.kind != Gait::None && a.gait.kind != Gait::Walk) return false;
    const vec3 f = foot(a), d = p - f;
    if (flat(d) < 0.006f || std::fabs(wrap(std::atan2(d.x, d.z) - heading(phys.bodies[size_t(a.body)].q))) < 0.45f || a.gait.turned > 1.8f) { a.gait.turned = std::max(0.f, a.gait.turned - 0.5f * dt); return true; }
    a.gait.turned += dt;
    stride(a, p, dt, 0.55f, fx, true);
    return false;
}

// Pain beyond bearing takes the body over: it is flung up, doubles over, goes down, arches, rolls from side to side and kicks.
// Everybody has a way of their own: tumbling about blindly, rolling on the floor, or going rigid and shaking.
void Stage::throes(Actor& a, float dt, Fx& fx) {
    Mind& m = a.e.mind;
    Gait& g = a.gait;
    Body& b = phys.bodies[size_t(a.body)];
    const Ordeal& o = m.ordeal;
    g.down = 0;
    const int way = m.nerve() == Mind::Nerve::Run || m.nerve() == Mind::Nerve::Stand ? 0 : m.nerve() == Mind::Nerve::Freeze ? 2 : int(a.e.seed % 3);
    const float k = (0.55f + 0.45f * o.force) * (0.50f + 0.50f * o.left()) * (0.60f + 0.40f * clampf(vim(a), 0, 1.2f)) * (o.kind == Ache::Stab ? 0.75f : 1.f);
    const bool ground = phys.supported(a.body);
    const float side = o.part == P_ARM_R || o.part == P_RIGHT ? -1.f : o.part == P_ARM_L || o.part == P_LEFT ? 1.f : rng.chance(0.5f) ? 1.f : -1.f;
    if (o.t < 0.10f && g.sink >= 0) {                              // it jolts as if it had touched fire
        g.sink = -1, g.fit = 0.22f, g.press = -0.14f;
        b.wake(), b.v += vec3{-side * 0.10f, 0.42f, 0.05f} * k, b.w += rotate(b.q, vec3{rng.range(-2.5f, 2.5f), rng.range(-6, 6), side * 2.0f} * k);
        return;
    }
    if (o.t >= 0.10f) g.sink = 0;
    // between the fits every muscle shakes
    b.wake(), b.w += rotate(b.q, vec3{rng.normal(), 0.6f * rng.normal(), rng.normal()}) * (26 * k * std::sqrt(dt) * (way == 2 ? 0.5f : 0.3f));
    g.press = 0.07f * std::sin(o.t * (way == 2 ? 41 : 23)) * k;
    if ((g.fit -= dt) > 0) return;
    if (!ground) { g.fit = 0.03f; return; }
    auto turn = [&](vec3 w) { b.w += rotate(b.q, w); };
    if (a.upAxis.y > 0.62f) {
        if (way == 0 && rng.chance(0.62f)) {                       // leaps about without knowing where
            const float w = rng.range(0, 6.28f);
            b.v += vec3{std::sin(w) * 0.26f, rng.range(0.38f, 0.60f), std::cos(w) * 0.26f} * k;
            turn({rng.range(-4, 4), rng.range(-9, 9), rng.range(-3, 3)});
            g.press = -0.12f, g.fit = rng.range(0.24f, 0.36f);
        } else {                                                   // doubles over the wound and goes down
            const float ahead = way == 2 && rng.chance(0.6f) ? -1.f : 1.f;
            b.v += vec3{0, 0.10f, 0};
            turn({ahead * rng.range(7.5f, 11), rng.range(-2, 2), -side * rng.range(0, 3)});
            g.press = 0.15f, g.fit = rng.range(0.45f, 0.8f);
        }
        fx.play(Snd::Swish, foot(a), 0.08f, rng.range(1.5f, 1.9f));
        return;
    }
    const float pick = rng.f();
    if (way == 2 ? pick < 0.25f : pick < 0.55f) {                  // rolls over its long edge, and back
        if (rng.chance(0.75f)) g.roll = -g.roll;
        b.v += vec3{0, 0.16f, 0} * k, turn({rng.range(-2, 2), float(g.roll) * rng.range(12, 27) * k, 0});
        g.fit = rng.range(0.20f, 0.42f);
    } else if (pick < 0.85f) {                                     // arches: both ends whip, the middle leaves the floor
        b.v += vec3{0, rng.range(0.16f, 0.34f), 0} * k, turn({(rng.chance(0.5f) ? 1.f : -1.f) * rng.range(5, 12) * k, rng.range(-3, 3), rng.range(-6, 6) * k});
        g.press = -0.13f * k, g.fit = rng.range(0.16f, 0.34f);
    } else g.press = 0.16f * k, g.fit = rng.range(0.25f, 0.55f);   // curls up around it
    if (rng.chance(0.35f)) fx.play(Snd::Slap, foot(a), 0.10f + 0.10f * k, rng.range(0.9f, 1.3f));
}

// Every tick, for everybody.
void Stage::gait(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Gait& g = a.gait;
    if (a.body < 0) return;
    Body& b = phys.bodies[size_t(a.body)];
    g.daze = std::max(0.f, g.daze - dt), g.rest = std::max(0.f, g.rest - dt);
    // the body gives and springs back
    spring(g.spring, g.springV, -g.press, 2000, 52, dt);
    if (g.spring < -0.24f || g.spring > 0.16f) g.spring = clampf(g.spring, -0.24f, 0.16f), g.springV = 0;
    a.sole = std::max(0.f, a.sole - 0.02f * dt);
    if (a.held) { const float s = g.spring, v = g.springV; g = Gait{}, g.spring = s, g.springV = v; return; }
    const bool gone = e.dead || m.out() || (m.phys[AWAKE] < 0.2f && a.will.nap <= 0);
    if (gone && !g.limp) {                                        // everything goes slack at once
        g.limp = true;
        stopGait(a);
        g.sink = 0, g.roll = rng.chance(0.6f) ? 1 : -1;
    } else if (!gone && g.limp) g.limp = false, g.daze = 1.2f;
    if (gone && a.upAxis.y > 0.70f && a.guide.kind == Guide::None && a.place != AT_BOX && a.place != AT_PRESS && !a.pinned && !a.hidden) {
        // nothing holds it up any more: it sags, leans, and falls the way it leans
        g.press = 0.13f * smooth(0, 0.5f, g.sink += dt), b.wake();
        if (g.sink > 0.25f && phys.supported(a.body)) b.w += rotate(b.q, vec3{float(g.roll), 0, 0.22f * noise1(g.sink, a.e.id)}) * ((210 + 170 * std::min(g.sink, 2.f)) * dt);          // the floor takes three quarters of it
    }
    else if (gone) g.press = 0.03f;
    if (gone || a.guide.kind != Guide::None || a.squash > 0 || a.pinned || a.hidden || a.place == AT_BOX || a.place == AT_PRESS || a.place == AT_GATE) { if (g.kind != Gait::None) stopGait(a); return; }
    const vec3 Y{0, 1, 0};
    const float v = clampf(vim(a), 0.2f, 1.4f);
    if (g.kind != Gait::None && g.kind != Gait::Walk && (m.ordeal.rules() || g.daze > 0) && g.kind != Gait::Air) stopGait(a);
    switch (g.kind) {
        case Gait::Walk:
            if (!g.moved) { stopGait(a); b.v *= 0.35f, b.w *= 0.3f; }
            break;
        case Gait::Crouch: {
            g.t += dt, g.at += carried(a) * dt;
            const float want = std::atan2(g.dir.x, g.dir.z), k = sat(g.t / g.span);
            g.yaw += clampf(wrap(want - g.yaw), -10 * dt, 10 * dt);
            servo(b, g.at, g.pivot, axisAngle(Y, g.yaw) * axisAngle({1, 0, 0}, 0.13f * k), 1.4f, 0.032f, 26, 22);
            g.press = 0.17f * smooth(0, 0.8f, k), g.swing = -1;
            act(a, Act::LeapArms, a.order.target, 0.95f, 0.25f);
            if (g.t < g.span) break;
            const vec3 base = carried(a);
            b.held = false, b.through = true;
            b.v = base + g.dir * g.fast + Y * g.high;
            b.w = vec3{0, wrap(want - g.yaw) / std::max(2 * g.high / 9.81f, 0.08f), 0};
            g.kind = Gait::Air, g.t = 0, g.press = -0.11f;
            m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.0022f * (0.6f + g.haste) * (1.3f - m.trait[VIGOUR]));
            fx.play(Snd::Swish, foot(a), 0.05f + 0.05f * g.haste, rng.range(1.6f, 2.0f));
            if (a.sole > 0.05f) {                                 // off a bloody floor
                vec2 uv;
                for (size_t k2 = 0; k2 < fluids.patches.size(); k2++) if (fluids.patches[k2].n.y > 0.7f && fluids.patches[k2].at(foot(a), 0.012f, uv)) fluids.stain(int(k2), uv, 0.013f, 2, {0.06f * a.sole, 0, 0, 0}, std::atan2(-g.dir.z, -g.dir.x));
                a.sole *= 0.7f;
            }
            break;
        }
        case Gait::Air: {
            g.t += dt;
            g.swing = std::min(1.f, g.swing + 14 * dt), g.press = b.v.y > 0 ? -0.09f : 0.f;
            act(a, Act::LeapArms, a.order.target, 0.95f, 0.15f);
            upright(b, a.upAxis, 0.004f * v, dt);
            if (g.t > 0.75f) { g.kind = Gait::None; break; }
            if (g.t < 0.045f || !phys.supported(a.body)) break;
            const float slip = 0.025f + 0.22f * m.stiff() + 0.18f * sq(m.phys[FATIGUE]) + 0.30f * sat(a.a.dizzy) + 0.12f * (1 - e.blood) + 0.05f * g.haste + 0.06f * m.emo[PANIC] + (a.upAxis.y < 0.92f ? 0.45f : 0.f) + (corners(a) < 2 ? 0.10f : 0.f);
            if (a.upAxis.y < 0.72f || rng.f() < slip) {           // comes down badly
                g.kind = Gait::None, g.press = 0.08f, g.daze = rng.range(0.35f, 0.8f), b.w += cross(Y, g.dir) * rng.range(5, 9);
                break;
            }
            const vec3 c = e.centre() * 0.001f;
            g.kind = Gait::Land, g.t = 0, g.span = 0.070f, g.yaw = heading(b.q), g.pivot = vec3{0, e.lo.y * 0.001f, 0} - c;
            g.at = b.p + rotate(b.q, g.pivot) + g.dir * (0.016f * g.fast), g.at.y -= 0.0004f, g.press = 0.14f;
            fx.play(Snd::Thud, foot(a), 0.05f + 0.06f * g.haste, rng.range(1.5f, 1.8f));
            break;
        }
        case Gait::Land:
            g.t += dt, g.at += carried(a) * dt;
            servo(b, g.at, g.pivot, axisAngle(Y, g.yaw), 2.6f, 0.06f, 34, 30);
            g.press = 0.14f * (1 - sat(g.t / g.span)), g.swing = 1 - 2 * sat(g.t / g.span);
            if (g.t > g.span) stopGait(a), b.v = carried(a), b.w = {};
            break;
        case Gait::Rise: {
            g.t += dt, g.at += carried(a) * dt;
            const float u = sat(g.t / g.span);
            // how far up it has come: arms push in one go, one arm slips once, the corners alone need to rock
            static const float K[3][8] = {{0, 0.28f, 0.34f, 0.62f, 0.86f, 0.97f, 1, 1}, {0, 0.34f, 0.44f, 0.22f, 0.50f, 0.84f, 1, 1}, {0, 0.16f, 0.02f, 0.32f, 0.05f, 0.46f, 0.90f, 1}};
            const float x = u * 7, i0 = std::min(std::floor(x), 6.f), s = lerp(K[g.way][int(i0)], K[g.way][int(i0) + 1], smooth(0, 1, x - i0));
            const quat q = slerp(g.from, g.to, s);
            servo(b, g.at, g.pivot, q, 1.7f, 0.05f, 26, 18);
            if (e.hands() && s < 0.8f) {
                Order o{Act::Prop, foot(a), 1.3f, 0.12f, {}, false};
                const float y = b.p.y - 0.012f;
                o.target = body::toWorld(a.g, {15, 30, 0}), o.target.y = y - 0.012f, a.order = o;
            } else if (e.hands()) act(a, Act::SwingArms, foot(a), 0.7f, 0.12f);
            g.press = 0.05f * std::sin(PI * u);
            // held down, or no room
            g.off = dot(a.upAxis, rotate(q, Y)) < 0.84f || length(b.target - b.p) > 0.014f ? g.off + dt : std::max(0.f, g.off - dt);
            if (g.off > 0.28f) { stopGait(a), g.rest = rng.range(0.5f, 1.4f) * (1 + 0.6f * float(std::min(g.tries, 4))), g.tries++, a.will.stuck += 0.4f; break; }
            if (u >= 1 && a.upAxis.y > 0.985f) stopGait(a), b.v = carried(a), b.w = {}, g.down = 0, g.tries = 0;
            else if (g.t > g.span + 0.8f) stopGait(a), g.rest = 0.6f;
            break;
        }
        case Gait::Lower: {
            g.t += dt;
            const float u = sat(g.t / g.span);
            servo(b, g.at, g.pivot, slerp(g.from, g.to, smooth(0, 1, u)), 1.4f, 0.04f, 20, 14);
            if (e.hands() && u > 0.3f) act(a, Act::Prop, foot(a) + vec3{0, -0.01f, 0}, 1.0f, 0.12f);
            if (u >= 1) stopGait(a), b.v = b.w = {};
            break;
        }
        default: break;
    }
    g.moved = false;
    if (m.ordeal.rules() && g.kind == Gait::None) { throes(a, dt, fx); return; }
    if (g.kind != Gait::None) { g.turned = g.kind == Gait::Walk ? g.turned : 0; return; }
    if (a.air) { g.down = 0; return; }
    if (a.lying) {
        g.down += dt;
        const Deed deed = a.will.busy ? a.will.now.deed : D_REST;
        const bool nap = a.will.nap > 0 || deed == D_SLEEP;
        const bool given = m.emo[DESPAIR] > 0.80f || m.traffic.flow() == Flow::Dissociated || (m.nerve() == Mind::Nerve::GiveUp && m.emo[FEAR] + m.emo[DESPAIR] > 0.6f);
        const bool urgent = a.foe >= 0 || m.emo[FEAR] > 0.5f || m.emo[RAGE] > 0.5f || deed == D_FLEE || deed == D_FIGHT || deed == D_BOLT || deed == D_BULLY || deed == D_ESCAPE || deed == D_RETREAT || deed == D_ATTEND || deed == D_WARN || deed == D_MEDIATE || deed == D_FREE || deed == D_CHECK || deed == D_COMMAND;
        const float wait = urgent ? 0.25f : 0.8f + 3 * m.trait[LAZY] * (1 - m.arousal()) + 3 * m.phys[FATIGUE] + 2 * m.painTotal() + 5 * sq(m.emo[DESPAIR]) + 2 * m.stiff();
        if (!nap && !given && g.daze <= 0 && g.rest <= 0 && g.down > wait && able(a)) rise(a, fx);
        return;
    }
    g.down = 0;
    if (a.upAxis.y > 0.70f && (a.upAxis.y < 0.9994f || len2(b.w) > 0.02f) && !b.asleep) upright(b, a.upAxis, 0.0021f * (0.45f + m.trait[VIGOUR]) * v * (g.daze > 0 ? 0.12f : 1.f) * (1 - 0.7f * sat(a.a.dizzy)) * (corners(a) == 2 ? 1.f : 0.55f), dt);
}
