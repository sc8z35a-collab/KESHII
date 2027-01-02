// How they get about. There are no legs, but either lower corner holds a strong muscle: on these two they walk, one corner
// carrying while the other swings past it, and with the whole body behind it they leap. Nor is a fall the end: on the
// arms, on the corners alone or with both together they work themselves up again.
#include "sim/nature.h"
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

// Whether that corner is there, and whether what it is told still gets down to it.
bool Stage::corner(const Actor& a, int side) const { return a.e.lo.y < 1.5f && a.e.holds({float(side) * 13.2f, 1.6f, 0}) && a.e.organs.leg(side > 0 ? 0 : 1) > 0.3f; }
int Stage::corners(const Actor& a) const { return int(corner(a, 1)) + int(corner(a, -1)); }
// What its muscles can do just now.
nature::Strength Stage::muscles(const Actor& a) const {
    nature::Strength s;
    if (a.body >= 0) s.mass = 1 / std::max(phys.bodies[size_t(a.body)].invM, 1e-3f);
    s.power = clampf(vim(a), 0.05f, 1.7f), s.arms = a.e.hands();
    return s;
}
// How well its feet hold on what it stands on: with what is spilt there and under its soles.
float Stage::footing(const Actor& a) const {
    const phys::Body& b = phys.bodies[size_t(a.body)];
    return nature::friction(b.mat, b.ground) * b.slick;
}
void Stage::underfoot() {
    for (auto& a : actors) {
        if (a->body < 0 || a->hidden) continue;
        phys::Body& b = phys.bodies[size_t(a->body)];
        // what its chest feels of all this: along its own length, against its weight
        a->jolt = approach(a->jolt, clampf(dot(b.v - a->was_, body::dirWorld(a->g, {0, 1, 0})) * 60 / 9.81f, -8, 12), 22, 1 / 60.f), a->was_ = b.v;
        // with its mouth down in a puddle
        const vec3 lips = restToWorld(*a, {0, 50, 9});
        float in = 0;
        if (a->lying && lips.y < boxOf(*a).c.y - 0.004f) { const nature::Wet q = fluids.film(lips); in = sat(1.6f * std::max(q.water, q.blood) - 0.5f); }
        a->under = approach(a->under, in, 6, 1 / 60.f);
        if (b.asleep || b.held || !phys.supported(a->body)) continue;
        nature::Wet w = fluids.film(a->lying ? b.p - vec3{0, 0.010f, 0} : foot(*a));
        w.blood = std::max(w.blood, sat(a->sole * 1.5f));
        const float s = nature::friction(b.mat, b.ground, w) / nature::friction(b.mat, b.ground);
        b.slick = approach(b.slick, s, 12, 1 / 60.f);
    }
}
// Off the ground by its own strength: never harder than its legs are, never further sideways than the ground holds it, and whatever it
// kicks away from gets the same kick the other way. In the air there is nothing to kick.
void Stage::kick(Actor& a, vec3 dv) {
    phys::Body& b = phys.bodies[size_t(a.body)];
    b.wake();
    if (!phys.supported(a.body)) return;
    const vec3 v = nature::spring(muscles(a), dv, footing(a));
    b.v += v;
    int under = 0;
    for (const auto& t : phys.touches) under += (t.a == a.body && t.n.y > 0.5f) || (t.b == a.body && t.n.y < -0.5f);
    for (const auto& t : phys.touches) if ((t.a == a.body && t.n.y > 0.5f) || (t.b == a.body && t.n.y < -0.5f)) {
        phys::Body& o = phys.bodies[size_t(t.a == a.body ? t.b : t.a)];
        if (!o.held && b.invM > 0) o.wake(), o.v += v * (-o.invM / (b.invM * float(under)));
    }
}
float Stage::vim(const Actor& a) const {
    const Eraser& e = a.e;
    const Mind& m = e.mind;
    return (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood) * (1 - 0.35f * m.phys[FATIGUE]) * (0.7f + 0.5f * m.trait[VIGOUR]) * smooth(0.15f, 0.55f, m.phys[AWAKE]) * (1 + 0.25f * m.phys[ADRENALINE] + 0.25f * m.high)
         * (0.35f + 0.65f * sat(1.4f * e.organs.air)) * (0.55f + 0.45f * std::max(e.organs.leg(0), e.organs.leg(1))) * (0.7f + 0.3f * e.organs.works(anat::O_PANCREAS))
         / (1 + 0.45f * (nature::stiffens(10 + 45 * m.phys[WARMTH]) - 1));                          // cold vinyl is stiff: every bend costs more
}
bool Stage::able(const Actor& a) const {
    const Mind& m = a.e.mind;
    return !a.e.dead && !a.pinned && corners(a) > 0 && a.e.organs.works(anat::O_SPINE) > 0.3f && a.e.blood > 0.35f && m.phys[AWAKE] > 0.35f && !m.out() && !m.ordeal.rules();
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
// What it stands on may be moving: the conveyor, the glass house while it is shoved, the little room in somebody's hand.
vec3 Stage::carried(const Actor& a) const {
    if (podThere && podBody >= 0 && inPod(foot(a))) return phys.bodies[size_t(podBody)].velAt(foot(a));
    if (site == HOME) return storeyOf(foot(a)) >= 0 && houseOf(foot(a)) == 0 ? shakeV : vec3{};
    if (site != FACTORY || belt < 0) return {};
    const phys::Static& s = phys.statics[size_t(belt)];
    const vec3 d = foot(a) - s.c;
    if (std::fabs(dot(d, s.r.c[0])) > s.h.x + 0.01f || std::fabs(dot(d, s.r.c[2])) > s.h.z + 0.01f || std::fabs(dot(d, s.r.c[1]) - s.h.y) > 0.012f) return {};
    return s.surfaceVel;
}
// The spot its foot is on goes with the ground, exactly as far as that has gone; and `lead` ahead of it, for the muscles to follow.
void Stage::ride(Actor& a, float dt) {
    Gait& g = a.gait;
    const vec3 v = carried(a);
    if (podThere && inPod(foot(a))) g.at = podP + rotate(podQ, rotate(conj(podWasQ_), g.at - podWas_)), g.lead = v * dt;
    else if (site == HOME) { if (storeyOf(foot(a)) >= 0 && houseOf(foot(a)) == 0) g.at += shakeP - shakeWas2_, g.lead = v * dt; else g.lead = {}; }
    else g.at += v * dt, g.lead = {};
}
// The ground is torn away sideways, or tilted, by more than the friction under its feet can take up: it falls like anything else.
bool Stage::unsteady(const Actor& a) const {
    vec3 pull{0, -9.81f, 0}, up{0, 1, 0};
    if (podThere && inPod(foot(a))) pull = fluids.pull[3], up = rotate(podQ, up);
    else if (site == HOME && storeyOf(foot(a)) >= 0 && houseOf(foot(a)) == 0) pull = fluids.pull[1];
    else return false;
    const float down = -dot(pull, up), side = length(pull + up * down);
    return down < 3 || side > 0.42f * down;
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
    bool free = true;
    phys.near(o + dir * (0.5f * dist), 0.5f * dist + 0.020f, [&](int i) {
        const phys::Static& s = phys.statics[size_t(i)];
        if (free && s.on && !s.disc)
            if (float t = phys::rayBox(o, dir, {s.c, s.r, s.h + vec3{0.006f, 0, 0.006f}}); t >= 0 && t < dist + 0.012f) free = false;
    });
    return free;
}
// Past whoever stands in the way, and past the places where one falls: they know what a chute, a press and a hole are.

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
        g.kind = Gait::Walk, g.yaw = heading(b.q), g.amp = 0, g.phase = 0, g.side = a.e.mind.why.due(0.5f) ? 1 : -1, g.off = 0;
        plant();
    }
    g.moved = true, ride(a, dt);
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
        step(foot(a), 0.035f + 0.045f * haste, a.e.mind.why.range(1.5f, 1.9f), fx);
        // blood under its feet is carried along
        if (a.sole > 0.02f && fluids.soil(g.at, {0, 1, 0}, 0.012f, 0.0046f, 1, {0.05f * a.sole, 0, 0.02f * a.sole, 0}, 1.57f - g.yaw, 0.34f)) a.sole *= 0.86f;
    }
    const float u = g.phase, lift = (0.12f + 0.05f * haste) * std::sin(PI * u), psi = -float(g.side) * g.amp * std::cos(PI * u);
    const quat q = axisAngle({0, 1, 0}, g.yaw + psi) * axisAngle({0, 0, 1}, -float(g.side) * lift);
    servo(b, g.at + g.lead, g.pivot, q, 1.1f, 0.024f, 30, 26);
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
    g.fast = std::min(lerp(0.27f, 0.70f, haste) * v * strong, 1.05f * far * 9.81f / (2 * g.high));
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
        const vec3 d = a.e.mind.why.dir();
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
    if (a.e.mind.why.due(0.22f)) cry(a, Voice::Effort, 0.25f, fx);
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
    via = steer(a, via, target, dt);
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

// Pain beyond bearing takes the body over, with all the strength there is. Twelve ways to fight it, and everybody has a few that are
// its own: which ones depends on its nature, on what kind of pain it is, on what it has just done, and on whether it lies or stands.
namespace { enum Throe { Leap, Fold, Stagger, Roll, Arch, Curl, Spin, Hammer, Kick, Flop, Scrabble, Quake, THROES }; }
void Stage::throes(Actor& a, float dt, Fx& fx) {
    Mind& m = a.e.mind;
    Gait& g = a.gait;
    Body& b = phys.bodies[size_t(a.body)];
    const Ordeal& o = m.ordeal;
    g.down = 0;
    const int way = m.nerve() == Mind::Nerve::Run || m.nerve() == Mind::Nerve::Stand ? 0 : m.nerve() == Mind::Nerve::Freeze ? 2 : int(a.e.seed % 3);
    // it does not grow weaker because it lasts: only blood loss and exhaustion take the force out of it
    const float k = (0.72f + 0.45f * o.force) * (0.62f + 0.48f * o.left()) * (0.62f + 0.48f * clampf(vim(a), 0, 1.3f)) * (o.kind == Ache::Stab ? 0.88f : 1.f);
    const bool ground = phys.supported(a.body), up = a.upAxis.y > 0.62f;
    const float side = o.part == P_ARM_R || o.part == P_RIGHT ? -1.f : o.part == P_ARM_L || o.part == P_LEFT ? 1.f : a.e.mind.why.due(0.5f) ? 1.f : -1.f;
    if (o.t < 0.10f && g.sink >= 0) {                              // it jolts as if it had touched fire
        g.sink = -1, g.fit = 0.20f, g.press = -0.17f, g.again = 0;
        b.wake(), kick(a, vec3{-side * 0.13f, 0.50f, 0.06f} * k), b.w += rotate(b.q, vec3{a.e.mind.why.range(-3.5f, 3.5f), a.e.mind.why.range(-8, 8), side * 3.0f} * k);
        return;
    }
    if (o.t >= 0.10f) g.sink = 0;
    // between the fits every muscle shakes
    b.wake(), b.w += rotate(b.q, vec3{a.e.mind.why.normal(), 0.6f * a.e.mind.why.normal(), a.e.mind.why.normal()}) * (34 * k * std::sqrt(dt) * (way == 2 ? 0.55f : 0.35f));
    g.press = 0.09f * std::sin(o.t * (way == 2 ? 41 : 23)) * k;
    if ((g.fit -= dt) > 0) return;
    if (!ground) { g.fit = 0.03f; return; }
    auto turn = [&](vec3 w) { b.w += rotate(b.q, w); };
    auto noise = [&](Snd s, float v, float lo, float hi) { fx.play(s, foot(a), v, rng.range(lo, hi)); };
    if (g.again <= 0) {                                            // what next? never the same thing twice running
        float w[THROES] = {};
        if (up) w[Leap] = way == 0 ? 1.1f : 0.25f, w[Fold] = way == 2 ? 0.9f : 0.7f, w[Stagger] = way == 0 ? 0.8f : 0.4f;
        else {
            w[Roll] = 1.0f, w[Arch] = way == 2 ? 1.2f : 0.9f, w[Curl] = way == 1 ? 0.6f : 0.25f, w[Spin] = way == 0 ? 0.7f : 0.35f, w[Hammer] = 0.35f + 0.6f * m.trait[TEMPER], w[Kick] = 0.8f;
            w[Flop] = 0.75f, w[Scrabble] = way == 0 ? 0.7f : 0.35f, w[Quake] = way == 2 ? 0.9f : 0.3f;
            if (o.kind == Ache::Maim) w[Roll] *= 1.3f, w[Flop] *= 1.3f;
            if (o.kind == Ache::Crush) w[Arch] *= 1.4f, w[Quake] *= 1.3f, w[Flop] *= 0.6f;
            if (o.kind == Ache::Stab) w[Curl] *= 1.8f, w[Kick] *= 1.3f;
        }
        for (int i = 0; i < THROES; i++) w[i] *= 0.45f + 1.1f * seedFloat(a.e.seed * 41 + uint64_t(i));      // its own way of suffering
        if (g.throe >= 0 && g.throe < THROES) w[g.throe] = 0;
        if (g.throeWas >= 0 && g.throeWas < THROES) w[g.throeWas] *= 0.4f;
        float sum = 0;
        for (float x : w) sum += x;
        float pick = a.e.mind.why.range(0, 1) * sum;
        int t = up ? int(Fold) : int(Roll);
        for (int i = 0; i < THROES; i++) if (w[i] > 0 && (pick -= w[i]) <= 0) { t = i; break; }
        g.throeWas = g.throe, g.throe = t, throes_[t]++;
        g.again = t == Roll ? a.e.mind.why.turn(3) + 2 : t == Hammer ? a.e.mind.why.turn(4) + 3 : t == Kick ? a.e.mind.why.turn(5) + 4 : t == Flop ? a.e.mind.why.turn(3) + 2 : t == Scrabble ? a.e.mind.why.turn(3) + 3 : t == Stagger ? a.e.mind.why.turn(3) + 2 : t == Spin ? a.e.mind.why.turn(2) + 2 : 1;
        if (a.e.mind.why.due(0.6f)) g.roll = -g.roll;
    }
    g.again--;
    const float s = float(g.roll), alt = g.again & 1 ? 1.f : -1.f;
    switch (up && g.throe > Stagger ? int(Fold) : !up && g.throe <= Stagger ? int(Roll) : g.throe) {
        case Leap: {                                               // leaps about without knowing where
            const float w = a.e.mind.why.range(0, 6.28f);
            kick(a, vec3{std::sin(w) * 0.32f, a.e.mind.why.range(0.45f, 0.72f), std::cos(w) * 0.32f} * k);
            turn({a.e.mind.why.range(-6, 6), a.e.mind.why.range(-12, 12), a.e.mind.why.range(-5, 5)});
            g.press = -0.15f, g.fit = a.e.mind.why.pause(0.22f, 0.34f), noise(Snd::Swish, 0.08f, 1.5f, 1.9f);
            break;
        }
        case Fold: {                                               // doubles over the wound and goes down
            const float ahead = way == 2 && a.e.mind.why.due(0.6f) ? -1.f : 1.f;
            b.v += vec3{0, 0.10f, 0}, turn({ahead * a.e.mind.why.range(8.5f, 12), a.e.mind.why.range(-3, 3), -side * a.e.mind.why.range(0, 4)});
            g.press = 0.18f, g.fit = a.e.mind.why.pause(0.35f, 0.6f), noise(Snd::Swish, 0.08f, 1.5f, 1.9f);
            break;
        }
        case Stagger:                                              // reels from one corner to the other, half falling
            b.v += rotate(b.q, vec3{alt * 0.20f, 0.14f, a.e.mind.why.range(-0.12f, 0.12f)}) * k, turn({a.e.mind.why.range(-3, 3), alt * a.e.mind.why.range(3, 7), -alt * a.e.mind.why.range(4, 7) * k});
            g.press = 0.08f * alt, g.fit = a.e.mind.why.pause(0.13f, 0.21f), noise(Snd::Tap, 0.07f, 1.1f, 1.5f);
            break;
        case Roll:                                                 // over and over its long edge, and then back
            b.v += vec3{0, 0.17f, 0} * k, turn({a.e.mind.why.range(-2, 2), s * a.e.mind.why.range(17, 30) * k, 0});
            g.fit = a.e.mind.why.pause(0.17f, 0.30f), noise(Snd::Slap, 0.09f + 0.08f * k, 0.9f, 1.3f);
            break;
        case Arch:                                                 // both ends whip, the middle leaves the floor
            b.v += vec3{0, a.e.mind.why.range(0.20f, 0.38f), 0} * k, turn({(a.e.mind.why.due(0.5f) ? 1.f : -1.f) * a.e.mind.why.range(8, 15) * k, a.e.mind.why.range(-4, 4), a.e.mind.why.range(-8, 8) * k});
            g.press = -0.17f * k, g.fit = a.e.mind.why.pause(0.15f, 0.30f), noise(Snd::Slap, 0.10f + 0.10f * k, 0.8f, 1.2f);
            break;
        case Curl: g.press = 0.20f * k, turn({4 * k, s * 3, 0}), g.fit = a.e.mind.why.pause(0.25f, 0.50f); break;                    // around it, as small as it can
        case Spin: {                                               // round and round on the floor
            b.v += vec3{a.e.mind.why.range(-0.08f, 0.08f), 0.10f, a.e.mind.why.range(-0.08f, 0.08f)} * k, b.w += vec3{0, s * a.e.mind.why.range(13, 22) * k, 0};
            g.fit = a.e.mind.why.pause(0.20f, 0.32f), noise(Snd::Rub, 0.12f, 1.1f, 1.5f);
            break;
        }
        case Hammer:                                               // beats its own head against the floor
            b.v += vec3{0, 0.07f, 0} * k, turn({alt * 11 * k, 0, a.e.mind.why.range(-1, 1)});
            g.press = 0.06f, g.fit = a.e.mind.why.pause(0.10f, 0.15f);
            if (alt < 0) noise(Snd::Thud, 0.10f + 0.10f * k, 1.4f, 1.8f);
            break;
        case Kick:                                                 // the lower end drums on the floor
            b.impulse(rotate(b.q, vec3{alt * 0.0016f, 0, alt * 0.0014f}) * k + vec3{0, 0.0012f * k, 0}, foot(a)), turn({alt * 5 * k, alt * 7 * k, 0});
            g.press = -0.07f * alt, g.fit = a.e.mind.why.pause(0.07f, 0.12f);
            if (g.again & 1) noise(Snd::Slap, 0.08f + 0.06f * k, 1.2f, 1.7f);
            break;
        case Flop:                                                 // like a fish on the quay
            b.v += vec3{a.e.mind.why.range(-0.10f, 0.10f), a.e.mind.why.range(0.36f, 0.56f), a.e.mind.why.range(-0.10f, 0.10f)} * k, turn({alt * a.e.mind.why.range(9, 14) * k, s * a.e.mind.why.range(2, 9), a.e.mind.why.range(-5, 5)});
            g.press = -0.18f * k, g.fit = a.e.mind.why.pause(0.16f, 0.26f), noise(Snd::Slap, 0.14f + 0.10f * k, 0.8f, 1.1f);
            break;
        case Scrabble: {                                           // away from it, blindly, though it goes along
            const vec3 d = rotate(b.q, vec3{0, 1, 0});
            b.v += (vec3{d.x, 0, d.z} * a.e.mind.why.range(0.16f, 0.30f) + vec3{0, 0.06f, 0}) * k, turn({0, alt * 6 * k, alt * 5 * k});
            g.press = -0.10f * alt, g.fit = a.e.mind.why.pause(0.12f, 0.20f), noise(Snd::Scratch, 0.10f, 1.0f, 1.4f);
            break;
        }
        default:                                                   // stiff as a board, and every fibre of it trembles
            turn({a.e.mind.why.range(-9, 9) * k, a.e.mind.why.range(-9, 9) * k, a.e.mind.why.range(-9, 9) * k}), g.press = -0.12f, g.fit = a.e.mind.why.pause(0.10f, 0.4f);
    }
}
// In somebody's fingers, under the press or on the needles it cannot get away; it fights all the same.
void Stage::writhe(Actor& a, float dt, Fx& fx) {
    const Mind& m = a.e.mind;
    Gait& g = a.gait;
    const Ordeal& o = m.ordeal;
    if (a.e.dead || m.out()) return;
    const float k = sat((o.tier() >= 3 ? (0.35f + 0.13f * float(o.tier())) * (0.35f + 0.65f * o.left()) * (0.6f + 0.4f * o.force) : 0.f) + 0.5f * std::max(m.painTotal() - 0.45f, 0.f)) * (0.55f + 0.5f * clampf(vim(a), 0, 1.3f));
    if (k < 0.12f || (g.fit -= dt) > 0) return;
    Body& b = phys.bodies[size_t(a.body)];
    g.roll = -g.roll;
    const bool burst = a.e.mind.why.due(0.3f);
    if (a.held) b.wake(), b.w += rotate(b.q, vec3{a.e.mind.why.range(-1, 1), 0.8f * float(g.roll), a.e.mind.why.range(-1, 1)}) * ((burst ? 34.f : 20.f) * k), b.v += b.w * 0.002f + rotate(b.q, vec3{a.e.mind.why.range(-0.25f, 0.25f), a.e.mind.why.range(-0.12f, 0.25f), a.e.mind.why.range(-0.2f, 0.2f)}) * k;
    g.press = (burst ? -0.20f : 0.13f * float(g.roll)) * k;
    g.fit = burst ? a.e.mind.why.pause(0.16f, 0.34f) : a.e.mind.why.pause(0.06f, 0.15f);
    writhes_++;
    if (a.held) fx.haptic(0.10f + 0.35f * k, burst ? 1 : 0);
    if (a.e.mind.why.due(0.25f)) fx.play(Snd::Squish, foot(a), 0.06f + 0.12f * k, rng.range(1.2f, 1.6f));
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
    if (g.spring < -0.32f || g.spring > 0.28f) g.spring = clampf(g.spring, -0.32f, 0.28f), g.springV = 0;
    a.sole = std::max(0.f, a.sole - 0.02f * dt);
    if (a.held) {
        const Gait was = g;
        g = Gait{}, g.spring = was.spring, g.springV = was.springV, g.fit = was.fit, g.roll = was.roll;
        writhe(a, dt, fx);
        return;
    }
    const bool gone = e.dead || m.out() || (m.phys[AWAKE] < 0.2f && a.will.nap <= 0);
    if (gone && !g.limp) {                                        // everything goes slack at once
        g.limp = true;
        stopGait(a);
        g.sink = 0, g.roll = a.e.mind.why.due(0.6f) ? 1 : -1;
    } else if (!gone && g.limp) g.limp = false, g.daze = 1.2f;
    if (gone && a.upAxis.y > 0.70f && a.guide.kind == Guide::None && a.place != AT_BOX && a.place != AT_PRESS && !a.pinned && !a.hidden) {
        // nothing holds it up any more: it sags, leans, and falls the way it leans
        g.press = 0.13f * smooth(0, 0.5f, g.sink += dt), b.wake();
        if (g.sink > 0.25f && phys.supported(a.body)) b.w += rotate(b.q, vec3{float(g.roll), 0, 0.22f * noise1(g.sink, a.e.id)}) * ((210 + 170 * std::min(g.sink, 2.f)) * dt);          // the floor takes three quarters of it
    }
    else if (gone) g.press = 0.03f;
    if (!gone && !a.hidden && (a.pinned || a.squash > 0 || a.place == AT_PRESS)) writhe(a, dt, fx);
    if (gone || a.guide.kind != Guide::None || a.squash > 0 || a.pinned || a.hidden || a.place == AT_BOX || a.place == AT_PRESS || a.place == AT_GATE) { if (g.kind != Gait::None) stopGait(a); return; }
    if (unsteady(a)) {                                            // whoever is shaken about does not walk
        if (g.kind != Gait::None) stopGait(a);
        if (a.guide.kind != Guide::None) letGo(a);
        g.daze = std::max(g.daze, 0.5f), b.wake(), a.will.stuck = std::max(0.f, a.will.stuck - dt);
        return;
    }
    const vec3 Y{0, 1, 0};
    const float v = clampf(vim(a), 0.2f, 1.4f);
    if (g.kind != Gait::None && g.kind != Gait::Walk && (m.ordeal.rules() || g.daze > 0) && g.kind != Gait::Air) stopGait(a);
    switch (g.kind) {
        case Gait::Walk:
            if (!g.moved) { const vec3 with = carried(a); stopGait(a); b.v = with + (b.v - with) * 0.35f, b.w *= 0.3f; }
            break;
        case Gait::Crouch: {
            g.t += dt, ride(a, dt);
            const float want = std::atan2(g.dir.x, g.dir.z), k = sat(g.t / g.span);
            g.yaw += clampf(wrap(want - g.yaw), -10 * dt, 10 * dt);
            servo(b, g.at + g.lead, g.pivot, axisAngle(Y, g.yaw) * axisAngle({1, 0, 0}, 0.13f * k), 1.4f, 0.032f, 26, 22);
            g.press = 0.17f * smooth(0, 0.8f, k), g.swing = -1;
            act(a, Act::LeapArms, a.order.target, 0.95f, 0.25f);
            if (g.t < g.span) break;
            const vec3 base = carried(a);
            b.held = false, b.through = true;
            b.v = base, kick(a, g.dir * g.fast + Y * g.high);
            b.w = vec3{0, wrap(want - g.yaw) / std::max(2 * g.high / 9.81f, 0.08f), 0};
            g.kind = Gait::Air, g.t = 0, g.press = -0.11f;
            m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.0022f * (0.6f + g.haste) * (1.3f - m.trait[VIGOUR]));
            fx.play(Snd::Whoosh, foot(a), 0.035f + 0.04f * g.haste, rng.range(1.6f, 2.0f));
            if (a.sole > 0.05f) {                                 // off a bloody floor
                fluids.soil(foot(a), {0, 1, 0}, 0.012f, 0.013f, 2, {0.06f * a.sole, 0, 0, 0}, std::atan2(-g.dir.z, -g.dir.x));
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
            if (a.upAxis.y < 0.72f || a.e.mind.why.due(slip)) {           // comes down badly
                g.kind = Gait::None, g.press = 0.08f, g.daze = a.e.mind.why.range(0.35f, 0.8f), b.w += cross(Y, g.dir) * a.e.mind.why.range(5, 9);
                break;
            }
            const vec3 c = e.centre() * 0.001f;
            g.kind = Gait::Land, g.t = 0, g.span = 0.070f, g.yaw = heading(b.q), g.pivot = vec3{0, e.lo.y * 0.001f, 0} - c;
            g.at = b.p + rotate(b.q, g.pivot) + g.dir * (0.016f * g.fast), g.at.y -= 0.0004f, g.press = 0.14f;
            step(foot(a), 0.08f + 0.08f * g.haste, a.e.mind.why.range(1.05f, 1.3f), fx), fx.play(Snd::Thud, foot(a), 0.025f + 0.035f * g.haste, rng.range(1.5f, 1.8f));
            if (g.haste > 0.5f && floorSnd(foot(a)) == Snd::Tap) fluids.puff(Puff::Dust, foot(a), {0, 0.03f, 0}, 0.004f, 0.8f, 0.05f + 0.05f * g.haste);
            break;
        }
        case Gait::Land:
            g.t += dt, ride(a, dt);
            servo(b, g.at + g.lead, g.pivot, axisAngle(Y, g.yaw), 2.6f, 0.06f, 34, 30);
            g.press = 0.14f * (1 - sat(g.t / g.span)), g.swing = 1 - 2 * sat(g.t / g.span);
            if (g.t > g.span) stopGait(a), b.v = carried(a), b.w = {};
            break;
        case Gait::Rise: {
            g.t += dt, ride(a, dt);
            const float u = sat(g.t / g.span);
            // how far up it has come: arms push in one go, one arm slips once, the corners alone need to rock
            static const float K[3][8] = {{0, 0.28f, 0.34f, 0.62f, 0.86f, 0.97f, 1, 1}, {0, 0.34f, 0.44f, 0.22f, 0.50f, 0.84f, 1, 1}, {0, 0.16f, 0.02f, 0.32f, 0.05f, 0.46f, 0.90f, 1}};
            const float x = u * 7, i0 = std::min(std::floor(x), 6.f), s = lerp(K[g.way][int(i0)], K[g.way][int(i0) + 1], smooth(0, 1, x - i0));
            const quat q = slerp(g.from, g.to, s);
            servo(b, g.at + g.lead, g.pivot, q, 1.7f, 0.05f, 26, 18);
            if (e.hands() && s < 0.8f) {
                Order o{Act::Prop, foot(a), 1.3f, 0.12f, {}, false};
                const float y = b.p.y - 0.012f;
                o.target = body::toWorld(a.g, {15, 30, 0}), o.target.y = y - 0.012f, a.order = o;
            } else if (e.hands()) act(a, Act::SwingArms, foot(a), 0.7f, 0.12f);
            g.press = 0.05f * std::sin(PI * u);
            // held down, or no room
            g.off = dot(a.upAxis, rotate(q, Y)) < 0.84f || length(b.target - b.p) > 0.014f ? g.off + dt : std::max(0.f, g.off - dt);
            if (g.off > 0.28f) { stopGait(a), g.rest = a.e.mind.why.pause(0.5f, 1.4f) * (1 + 0.6f * float(std::min(g.tries, 4))), g.tries++, a.will.stuck += 0.4f; break; }
            if (u >= 1 && a.upAxis.y > 0.985f) stopGait(a), b.v = carried(a), b.w = {}, g.down = 0, g.tries = 0;
            else if (g.t > g.span + 0.8f) stopGait(a), g.rest = 0.6f;
            break;
        }
        case Gait::Lower: {
            g.t += dt, ride(a, dt);
            const float u = sat(g.t / g.span);
            servo(b, g.at + g.lead, g.pivot, slerp(g.from, g.to, smooth(0, 1, u)), 1.4f, 0.04f, 20, 14);
            if (e.hands() && u > 0.3f) act(a, Act::Prop, foot(a) + vec3{0, -0.01f, 0}, 1.0f, 0.12f);
            if (u >= 1) stopGait(a), b.v = carried(a), b.w = {};
            break;
        }
        default: break;
    }
    g.moved = false;
    if (m.ordeal.rules() && g.kind == Gait::None) { throes(a, dt, fx); return; }
    // the worst is over, but it comes back in waves: a jerk, a kick, a cramp
    if (g.kind == Gait::None && !a.air && m.ordeal.tier() >= 3 && m.ordeal.left() > 0.08f && (g.fit -= dt) <= 0) {
        const float k = (0.4f + 0.6f * m.ordeal.force) * (0.35f + 0.65f * m.ordeal.left());
        g.fit = a.e.mind.why.pause(0.35f, 1.4f), g.press = (a.e.mind.why.due(0.5f) ? 0.17f : -0.13f) * k, spasms_++;
        if (phys.supported(a.body)) {
            b.wake();
            if (a.lying) b.v.y += 0.13f * k, b.w += rotate(b.q, vec3{a.e.mind.why.range(-7, 7), a.e.mind.why.range(-13, 13), a.e.mind.why.range(-3, 3)}) * k;
            else b.w += rotate(b.q, vec3{a.e.mind.why.range(-1.6f, 2.4f), a.e.mind.why.range(-3, 3), a.e.mind.why.range(-1.6f, 1.6f)}) * k;
        }
    } else if (m.ordeal.tier() < 3) g.fit = 0;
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
