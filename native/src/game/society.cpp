// What they do to and with each other: the world as the will sees it, and the will carried out with two short arms.
//
// offers()  lists what is possible for one of them at this moment
// Will      picks one of them, or keeps at what it is doing
// pursue()  does it, step by step: getting there, the deed itself, what comes of it
#include "game/stage.h"

using namespace mind;
using namespace will;
using phys::Body;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }

// ----------------------------------------------------------------------------------------------- the building
int Stage::storeyOf(vec3 p) const { return site != HOME ? 0 : plan().inside(p) ? plan().storey(p.y) : -1; }
float Stage::way(vec3 a, vec3 b) const {
    float l = flat(b - a);
    if (site != HOME) return l;
    int s = storeyOf(a), t = storeyOf(b);
    if (s < 0) return t < 0 ? l : 9;                             // the tank stands on legs: nobody climbs back in
    if (t < 0) return cage.door ? l : 9;                         // over the sill
    if (s == t) return l + (plan().room(a) != plan().room(b) ? 0.08f : 0.f);
    return l + 0.30f * float(std::abs(s - t));
}
void Stage::openDoor(bool open, Fx& fx) {
    if (cage.door == open) return;
    cage.door = open;
    vec3 at{0, plan().h() * 0.5f, plan().d / 2};
    fx.play(Snd::Latch, at, 0.7f, open ? 1.f : 0.9f), fx.haptic(0.5f, 1);
    if (open) for (auto& a : actors) feel(*a, S_DOOR_OPEN, storeyOf(foot(*a)) >= 0 ? 0.9f : 0.3f, -1, {foot(*a).x, foot(*a).y + 0.03f, plan().d / 2});
}
void Stage::openWindow(bool open, Fx& fx) {
    if (cage.window == open) return;
    cage.window = open;
    vec3 at{0, plan().h(), 0};
    fx.play(Snd::Latch, at, 0.6f, open ? 1.12f : 1), fx.haptic(0.4f, 1);
    if (open) for (auto& a : actors) if (int s = storeyOf(foot(*a)); s >= 0) feel(*a, S_DOOR_OPEN, s == plan().floors - 1 ? 0.8f : 0.35f, -1, at);
}
void Stage::cover(bool on, Fx& fx) {
    if (cage.cloth == on) return;
    cage.cloth = on;
    fx.play(Snd::Cloth, {0, plan().h(), 0}, 0.8f, on ? 0.95f : 1.05f), fx.haptic(0.4f, 1);
    if (on) for (auto& a : actors) if (storeyOf(foot(*a)) >= 0) feel(*a, S_COVERED, 0.8f);
}
void Stage::tapGlass(vec3 at, float force, Fx& fx) {
    fx.play(force > 0.6f ? Snd::GlassKnock : Snd::GlassTap, at, 0.35f + 0.5f * force, rng.range(0.94f, 1.06f)), fx.haptic(0.25f + 0.4f * force, 1);
    tell(S_GLASS_TAP, at, 0.30f + 0.25f * force, 0.5f + 0.5f * force);
    for (auto& a : actors)
        if (length(foot(*a) - at) < 0.16f) a->regard = at, a->regardT = rng.range(0.8f, 2.5f);
}
// Shoving the whole glass house: it slides on its stand, everybody inside slides the other way.
void Stage::shaking(float dt, Fx& fx) {
    vec3 was = shakeV;
    vec3 a = (shakeTo - shakeP) * 900.f - shakeV * 34.f;
    float l = length(a);
    if (l > 42) a = a * (42 / l);
    shakeV += a * dt, shakeP += shakeV * dt;
    if (length(shakeP) < 2e-5f && length(shakeV) < 2e-4f) shakeP = shakeV = {};
    shakeA = approach(shakeA, (shakeV - was) * (1 / std::max(dt, 1e-3f)), 40, dt);
    float hard = length(vec3{shakeA.x, 0, shakeA.z});
    for (Body& b : phys.bodies) {
        if (!b.on) continue;
        b.push = {};
        if (hard > 0.4f && plan().inside(b.p, 0.01f)) b.push = -shakeA * 0.95f, b.wake();
    }
    if (hard > 3.5f) {
        if (rng.f() < dt * 9) fx.play(Snd::Rattle, {rng.range(-0.1f, 0.1f), 0.04f, 0}, sat(hard * 0.03f), rng.range(0.85f, 1.15f));
        fx.haptic(sat(hard * 0.02f), 1);
        for (auto& up : actors) {
            Actor& o = *up;
            if (o.held || o.e.dead || storeyOf(foot(o)) < 0) continue;
            if (rng.f() < dt * 2.2f) feel(o, S_SHAKE, sat(hard / 16));
            if (o.guide.kind == Guide::Ladder && rng.f() < dt * hard * 0.12f) letGo(o), feel(o, S_FALL, 0.7f);
        }
    }
}

// ------------------------------------------------------------------------------------------------- belongings
Thing* Stage::thing(int id) {
    for (Thing& t : things) if (t.id == id) return &t;
    return nullptr;
}
static Body thingBody(const Thing& t) {
    Body b;
    b.user = t.id;
    if (t.kind == Thing::Ball) b.ball = true, b.h = {0.0085f, 0.0085f, 0.0085f}, b.mass(0.006f), b.restitution = 0.72f, b.friction = 0.8f, b.angDamp = 1.1f, b.linDamp = 0.25f;
    else if (t.kind == Thing::Block) b.h = {0.0075f, 0.0075f, 0.0075f}, b.mass(0.005f), b.restitution = 0.25f, b.friction = 0.6f, b.mat = phys::M_WOOD;
    else if (t.kind == Thing::Needle) b.h = {0.0012f, 0.0175f, 0.0012f}, b.mass(0.003f), b.restitution = 0.3f, b.friction = 0.35f, b.mat = phys::M_METAL, b.angDamp = 2;
    else b.h = {0.0024f, 0.0215f, 0.0013f}, b.mass(0.004f), b.restitution = 0.25f, b.friction = 0.35f, b.mat = phys::M_METAL, b.angDamp = 2;
    return b;
}
Thing& Stage::put(Thing::Kind k, vec3 at, vec3 vel) {
    Thing t;
    t.kind = k, t.id = (*nextId)++, t.seed = rng.f();
    Body b = thingBody(t);
    b.p = at, b.v = vel, b.q = axisAngle(rng.dir(), t.sharp() ? 1.4f : rng.range(0, 3));
    t.body = phys.add(b);
    things.push_back(t);
    return things.back();
}
void Stage::dropItem(Actor& a, vec3 vel) {
    Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
    a.item = -1;
    if (!t) return;
    t->holder = -1;
    if (t->body >= 0) { Body& b = phys.bodies[size_t(t->body)]; b.held = false, b.mask = 1, b.v = phys.bodies[size_t(a.body)].v + vel, b.w = rng.dir() * 5, b.wake(); }
}
void Stage::belongings(float dt) {
    for (Thing& t : things) {
        if (t.body < 0) {                         // just loaded
            Body b = thingBody(t);
            b.p = t.restP, b.q = normalize(t.restQ);
            t.body = phys.add(b);
        }
        Body& b = phys.bodies[size_t(t.body)];
        if (t.holder < 0) continue;
        Actor* a = find(t.holder);
        if (!a || a->item != t.id) { t.holder = -1, b.held = false, b.mask = 1; continue; }
        if (!a->e.arm[size_t(t.side)].usable()) t.side ^= 1;
        if (!a->e.arm[size_t(t.side)].usable() || a->e.dead || a->e.mind.phys[AWAKE] < 0.15f) { dropItem(*a); continue; }
        // it lies across the palm, the point beyond the thumb
        const ArmGpu& k = a->arms[t.side];
        b.mask = 0, b.held = true, b.gravity = 1, b.grip = {0, -b.h.y * 0.62f, 0};
        vec3 up = normalize(k.hy * 0.35f + k.hx * (t.side ? 0.9f : -0.9f) * 0.2f + k.hz * -0.75f + vec3{0, 0.35f, 0});
        if (a->order.left > 0 && a->order.act == Act::Stab) up = normalize(k.hy + normalize(a->order.target - k.w) * 0.9f);
        b.target = body::palmCentre(k), b.targetQ = fromTo({0, 1, 0}, up), b.holdForce = 6, b.holdTorque = 0.2f, b.holdRate = 60, b.holdRateQ = 34, b.wake();
    }
    for (Loose& l : loose) {
        if (l.keeper < 0 || l.body < 0) continue;
        Body& b = phys.bodies[size_t(l.body)];
        Actor* a = find(l.keeper);
        if (!a || a->relic != l.id || a->e.dead || l.held || a->held || !a->e.hands()) {
            if (a && a->relic == l.id) a->relic = 0;
            l.keeper = -1;
            if (!l.held) b.held = false;
            b.mask = 1;
            continue;
        }
        // pressed to the chest with both arms
        b.mask = 0, b.held = true, b.grip = {}, b.target = restToWorld(*a, {0, 30, 17}), b.targetQ = phys.bodies[size_t(a->body)].q * axisAngle({0, 0, 1}, 0.25f), b.holdForce = 3, b.holdTorque = 0.1f, b.wake();
    }
    (void)dt;
}

// --------------------------------------------------------------------------------------------------- strength
float Stage::might(const Actor& a) const {
    const Eraser& e = a.e;
    const Mind& m = e.mind;
    if (e.dead) return 0;
    float s = (0.35f + 0.75f * m.trait[VIGOUR]) * (0.35f + 0.65f * e.blood) * (1 - 0.5f * m.phys[FATIGUE]) * (1 - 0.6f * m.stiff()) * (0.25f + 0.375f * float(e.hands())) * e.volume * (0.3f + 0.7f * m.phys[AWAKE]);
    s *= 1 + 0.35f * m.emo[RAGE];
    if (a.lying) s *= 0.75f;
    if (a.item >= 0) s += 0.8f;
    vec3 f = foot(a);
    for (auto& o : actors)
        if (o.get() != &a && !o->e.dead && ((a.gang >= 0 && o->gang == a.gang) || o->ward == e.id) && len2(foot(*o) - f) < 0.16f * 0.16f) s += 0.18f;
    return s;
}
float Stage::chance(const Actor& a, const Actor& o) const { return 1 / (1 + std::exp(-4.5f * (might(a) - might(o)))); }
bool Stage::talk(Actor& a, Topic t, float force, Fx& fx, int to) {
    if (a.speaking > 0.05f || a.e.dead || !mayTalk(a, t, force)) return false;
    say(a, t, force, fx, to);
    return true;
}
void Stage::act(Actor& a, Act k, vec3 at, float urge, float secs) { a.order = {k, at, urge, secs, {}, false}; }

// ----------------------------------------------------------------------------------------------- locomotion
// Drags itself head first; steers by pulling harder on one side.
void Stage::crawl(Actor& a, vec3 goal, float dt, float haste, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Body& b = phys.bodies[size_t(a.body)];
    vec3 want = goal - shoulder(a), ax = a.upAxis;
    want.y = 0, ax.y = 0;
    float far = length(want);
    if (far < 1e-4f || len2(ax) < 1e-6f || !e.hands()) return;
    want = want * (1 / far), ax = normalize(ax);
    float weak = (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood) * (1 - 0.35f * m.phys[FATIGUE]) * (0.7f + 0.5f * m.trait[VIGOUR]);
    float ph = std::fmod(a.a.actT[0] * 0.85f, 1.f), pull = ph > 0.42f ? 1.f : 0.f;
    float turn = cross(ax, want).y, ahead = dot(ax, want), power = weak * (e.hands() == 2 ? 1.f : 0.55f);
    b.wake();
    if (pull > 0) {
        // the arms take the weight off the ground while they pull
        b.friction = 0.015f;
        float ease = std::sin(sat((ph - 0.42f) / 0.58f) * PI);
        b.w.y = approach(b.w.y, clampf(turn * 5.f + (ahead < -0.3f ? sgn(turn) * 1.6f : 0.f), -4.2f, 4.2f) * power * (0.4f + 0.6f * ease), 50, dt);
        // what lies behind is reached by pushing backward while turning round
        vec3 v = ax * ((0.070f + 0.095f * haste) * power * (ahead > 0 ? ahead : 0.6f * ahead) * std::min(1.f, 0.35f + far / 0.03f) * (0.35f + ease));
        if (a.upAxis.y > 0.12f) b.w += cross(a.upAxis, ax) * (45.f * dt), v += cross(vec3{0, 1, 0}, ax) * (0.03f * sgn(turn));          // propped against something: slides down
        b.v.x = approach(b.v.x, v.x, 50, dt), b.v.z = approach(b.v.z, v.z, 50, dt);
    }
    m.phys[FATIGUE] = sat(m.phys[FATIGUE] + dt * (0.0025f + 0.004f * haste) * (1.3f - m.trait[VIGOUR]));
    if (ph < 0.42f && std::fmod((a.a.actT[0] - dt) * 0.85f, 1.f) >= 0.42f && rng.chance(0.35f)) fx.play(Snd::Rub, foot(a), 0.05f + 0.05f * haste, rng.range(1.1f, 1.5f));
}
// True once its arms can reach `goal`. Without legs the only way to get anywhere is to let itself fall and crawl; between
// the storeys there are the ladders, and for those one needs hands.
bool Stage::travel(Actor& a, vec3 goal, float reach, float dt, Fx& fx, float haste) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    vec3 f = foot(a), s = shoulder(a);
    Body& b_ = phys.bodies[size_t(a.body)];
    int my = storeyOf(f), to = storeyOf(goal);
    const TankPlan& tp = plan();
    bool tank = site == HOME && my >= 0;
    int r0 = tank ? tp.room(vec3{s.x, f.y, s.z}) : 0, r1 = tank && to == my ? tp.room(goal) : 0;
    if ((!tank || my == to || to < 0) && r0 == r1 && flat(goal - s) < reach) return true;
    if (!e.hands()) {                                             // it knows where it wants to be, and that is all
        if (rng.f() < dt * 0.5f) feel(a, S_CANT_CLIMB, 0.8f);
        a.will.stuck += dt;
        return false;
    }
    vec3 via = goal;
    if (tank && to >= 0 && my != to) {
        bool up = to > my;
        int best = -1;
        float bw = 1e9f;
        for (size_t i = 0; i < tp.ladders.size(); i++) {
            const struct Ladder& l = tp.ladders[i];
            if (l.from != (up ? my : my - 1)) continue;
            float w = std::fabs(l.x - s.x) + 0.35f * std::fabs(l.x - goal.x);
            for (auto& o : actors) if (o->guide.kind == Guide::Ladder && o->guide.ladder == int(i)) w += 0.10f;
            if (w < bw) bw = w, best = int(i);
        }
        if (best < 0) { a.will.stuck += dt; return false; }
        via = {tp.ladders[size_t(best)].x, tp.level(my), -tp.d / 2 + 0.034f};
        if (!r0 && flat(via - s) < 0.032f) {
            bool taken = false;
            for (auto& o : actors) taken |= o->guide.kind == Guide::Ladder && o->guide.ladder == best;
            a.waitT += dt;
            if (taken) {
                act(a, Act::Reach, via + vec3{0, 0.05f, 0}, 0.8f, 0.3f);
                if (a.waitT > 2.5f && rng.f() < dt * 0.5f) talk(a, Topic::Climb, 0.35f + 0.3f * m.emo[ANGER], fx);
                return false;
            }
            a.waitT = 0;
            a.guide = Guide{};
            a.guide.kind = Guide::Ladder, a.guide.ladder = best, a.guide.dir = up ? 1 : -1;
            if (rng.chance(0.25f)) talk(a, Topic::Climb, 0.3f, fx);
            return false;
        }
    }
    if (tank && r0 != r1) {
        // through the doorway: out of the one room first, then into the other
        int k = r0 ? r0 : r1;
        vec3 first = tp.doorway(k, r0 != 0), second = tp.doorway(k, r0 == 0);
        bool lined = std::fabs(s.z - first.z) < 0.010f && (s.x - first.x) * (second.x - first.x) > -0.0003f;
        via = lined ? second + (second - first) * 0.6f : first;
    }
    if (!a.lying) {
        a.waitT += dt;
        if (a.waitT < 0.35f || a.air) return false;
        a.waitT = -0.9f;
        vec3 d = via - f;
        d.y = 0;
        if (len2(d) > 1e-6f) {
            Body& b = phys.bodies[size_t(a.body)];
            d = normalize(d);
            if (a.will.stuck > 1) d = rotate(axisAngle({0, 1, 0}, rng.range(-1.6f, 1.6f)), d);        // no room that way
            a.will.stuck += 0.5f;
            float side = std::fabs(dot(d, a.g.r0));                  // over the broad side takes more swing
            b.wake(), b.w += cross(vec3{0, 1, 0}, d) * (11.f + 3 * side), b.v += d * (0.10f + 0.16f * side);
        }
        return false;
    }
    // half through a doorway: straight on, turning can wait
    if (tank && tp.rooms && my == tp.floors - 1)
        if (int rs = tp.room(vec3{s.x, f.y, s.z}), rf = tp.room(f); rs != rf) via = vec3{s.x + (tp.doorway(rs ? rs : rf, rs != 0).x - tp.doorway(rs ? rs : rf, rs == 0).x) * 1.2f, f.y, tp.d / 2 - TankPlan::GAP / 2};
    act(a, Act::Crawl, via, 1.15f, 0.25f);
    crawl(a, via, dt, haste, fx);
    // somebody lies in the way: over it, on the elbows
    if (a.will.stuck > 0.9f && !a.air && rng.f() < dt * 2.5f) {
        vec3 d = normalize(vec3{via.x - s.x, 0, via.z - s.z} + vec3{1e-5f, 0, 0}), head = f + a.upAxis * 0.070f;
        for (auto& o : actors)
            if (o.get() != &a && o->guide.kind == Guide::None && !o->held && phys::rayBox(vec3{s.x, head.y, s.z}, d, boxOf(*o), nullptr) >= 0 && phys::rayBox(vec3{s.x, head.y, s.z}, d, boxOf(*o), nullptr) < 0.050f) {
                a.guide = Guide{}, a.guide.kind = Guide::Over, a.guide.at = f, a.guide.along = d, a.guide.q = b_.q;
                if (!o->e.dead && rng.chance(0.5f)) feel(*o, S_PUSHED, 0.3f, a.e.id, s);
                a.will.stuck = 0.4f;
                break;
            }
    }
    // no headway: a little to one side
    if (length(f - a.will.was) > 0.006f) a.will.was = f, a.will.stuck = std::max(0.f, a.will.stuck - 0.5f);
    else {
        a.will.stuck += dt;
        if (a.will.stuck > 1.6f && rng.f() < dt * 2) phys.bodies[size_t(a.body)].impulse(normalize(cross(a.upAxis, vec3{0, 1, 0})) * (rng.chance(0.5f) ? 0.0016f : -0.0016f) + vec3{0, 0.0012f, 0}, s);
    }
    return false;
}
void Stage::letGo(Actor& a) {
    if (a.guide.kind == Guide::None) return;
    a.guide = Guide{};
    if (a.body < 0 || a.held) return;
    Body& b = phys.bodies[size_t(a.body)];
    b.held = false, b.through = true, b.wake();
    if (site == HOME && storeyOf(foot(a)) >= 0) {                  // no part of it may stick in the glass when the walls count again
        mat3 r = toMat(b.q);
        vec3 half{std::fabs(r.c[0].x) * b.h.x + std::fabs(r.c[1].x) * b.h.y + std::fabs(r.c[2].x) * b.h.z, 0, std::fabs(r.c[0].z) * b.h.x + std::fabs(r.c[1].z) * b.h.y + std::fabs(r.c[2].z) * b.h.z};
        const TankPlan& tp = plan();
        b.p.x = clampf(b.p.x, -tp.w / 2 + half.x, tp.w / 2 - half.x);
        float z0 = -tp.d / 2 + half.z, z1 = tp.d / 2 - half.z;
        if (z0 < z1) b.p.z = cage.door ? std::max(b.p.z, z0) : clampf(b.p.z, z0, z1);
        transform(a);
    }
}
void Stage::guided(Actor& a, float dt, Fx& fx) {
    Guide& g = a.guide;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Body& b = phys.bodies[size_t(a.body)];
    if (a.held) { a.guide = Guide{}, b.through = true; return; }
    if (e.dead || m.phys[AWAKE] < 0.2f || !(g.kind != Guide::Ladder || e.hands())) { letGo(a); return; }
    g.t += dt;
    float weak = (1 - 0.5f * m.stiff()) * (0.4f + 0.6f * e.blood) * (1 - 0.4f * m.phys[FATIGUE]);
    auto hold = [&](vec3 ft, quat q, float force, float rate, float rateQ) {
        b.held = true, b.through = g.kind == Guide::Ladder, b.grip = {}, b.targetQ = q, b.target = ft + rotate(q, e.centre() * 0.001f), b.holdForce = force, b.holdTorque = 0.035f, b.holdRate = rate, b.holdRateQ = rateQ, b.wake();
    };
    if (g.kind == Guide::Raise) {
        hold(g.at, axisAngle({0, 1, 0}, g.yaw), 1.5f, 8, 4.5f);
        act(a, Act::Brace, g.at, 0.9f, 0.2f);
        if (a.upAxis.y > 0.992f && g.t > 0.5f && length(b.w) < 0.8f) { letGo(a); b.v = b.w = {}; }
        else if (g.t > 2.6f) letGo(a);
        return;
    }
    if (g.kind == Guide::Over) {
        float u = g.t / 1.15f;
        hold(g.at + g.along * (0.080f * smooth(0.08f, 1, u)) + vec3{0, 0.026f * std::sin(std::min(1.f, 1.1f * u) * PI * 0.9f), 0}, axisAngle(normalize(cross(g.along, vec3{0, 1, 0})), 0.5f * std::sin(std::min(1.f, u) * PI)) * g.q, 1.5f, 11, 8);
        act(a, Act::Crawl, g.at + g.along * 0.1f, 1.2f, 0.2f);
        if (u >= 1) letGo(a);
        return;
    }
    const TankPlan& tp = plan();
    if (site != HOME || g.ladder < 0 || g.ladder >= int(tp.ladders.size())) { letGo(a); return; }
    const struct Ladder& l = tp.ladders[size_t(g.ladder)];
    const float bottom = tp.level(l.from), top = tp.level(l.from + 1), z = tp.foot(l).z;
    const quat wall = axisAngle({0, 1, 0}, PI);
    auto rungs = [&](float y) {
        // one hand holds while the other reaches for the next rung
        float at = (y + (body::SHOULDER_Y + 9) * 0.001f - bottom) / TankPlan::RUNG;
        Order o{Act::Climb, {}, 1.4f, 0.25f, {}, true};
        for (int k = 0; k < 2; k++) {
            float ph = g.stroke * 0.5f + (k ? 0.5f : 0.f), n = std::floor(ph), fr = ph - n;
            float r = g.phase == 1 ? std::floor(at) + (fr < 0.5f ? smooth(0, 0.35f, fr) * 1.6f : lerp(1.6f, -0.4f, (fr - 0.5f) * 2)) * float(g.dir) : std::floor(at);
            vec3 p{l.x + (k ? 0.0095f : -0.0095f), bottom + r * TankPlan::RUNG, -tp.d / 2 + 0.0035f + (fr < 0.35f && g.phase == 1 ? 0.004f * std::sin(fr / 0.35f * PI) : 0.f)};
            (k ? o.target2 : o.target) = p;
        }
        a.order = o;                                              // it faces the wall: its left arm is at smaller x
    };
    if (g.phase == 0) {                                           // takes hold and pulls itself upright
        float y = (g.dir > 0 ? bottom : top) + 0.0012f;
        hold({l.x, y, z}, wall, 1.2f, 7, 5);
        rungs(y);
        if (a.upAxis.y > 0.965f && length(foot(a) - vec3{l.x, y, z}) < 0.007f) g.phase = 1, g.y = y, g.stroke = 0, g.t = 0;
        else if (g.t > 3.2f) letGo(a), a.will.stuck += 1.5f;
    } else if (g.phase == 1) {
        float period = lerp(0.95f, 0.50f, m.trait[VIGOUR]) / weak * (e.hands() == 1 ? 1.5f : 1.f) * (1 - 0.3f * m.arousal());
        float was = g.stroke;
        g.stroke += dt / period;
        float n = std::floor(g.stroke), goal = g.dir > 0 ? top + 0.002f : bottom + 0.0012f;
        float y = g.y + float(g.dir) * TankPlan::RUNG * 1.9f * (n + smooth(0.30f, 0.95f, g.stroke - n));
        bool there = g.dir > 0 ? y >= goal : y <= goal;
        y = g.dir > 0 ? std::min(y, goal) : std::max(y, goal);
        hold({l.x + 0.0016f * std::sin(PI * g.stroke), y, z}, wall * axisAngle({0, 0, 1}, 0.055f * std::sin(PI * g.stroke)), 1.8f, 22, 14);
        rungs(y);
        if (std::floor(was) != n) {
            fx.play(Snd::Ladder, foot(a), 0.16f, rng.range(0.9f, 1.15f));
            m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.010f * (1.4f - m.trait[VIGOUR]));
            if (rng.chance(0.18f)) cry(a, Voice::Effort, 0.2f, fx);
            float slip = 0.004f + 0.05f * sq(m.phys[FATIGUE]) + 0.04f * m.phys[TREMOR] + (e.hands() == 1 ? 0.035f : 0.f) + 0.05f * m.stiff();
            if (rng.f() < slip) { letGo(a), b.w += rng.dir() * 2, feel(a, S_FALL, 0.6f), a.will.stuck += 1; return; }
        }
        // somebody lies across the hole or hangs on to its feet
        if (std::fabs(foot(a).y - y) > 0.020f && g.t > 1) { letGo(a), a.will.stuck += 2; return; }
        if (there) g.phase = 2, g.t = 0;
    } else if (g.dir > 0) {                                       // over the edge, turns round and lets itself fall forward
        float u = sat(g.t / 0.75f);
        quat q = axisAngle({1, 0, 0}, 0.6f * smooth(0.75f, 1.15f, g.t)) * axisAngle({0, 1, 0}, PI * (1 - smooth(0.15f, 1, u)));
        hold({l.x, top + 0.0025f, lerp(z, -tp.d / 2 + TankPlan::HOLE_D + 0.012f, smooth(0, 0.7f, u))}, q, 1.8f, 16, 12);
        act(a, Act::Brace, foot(a), 1, 0.2f);
        if (g.t > 1.2f) letGo(a), b.w += vec3{2.6f, 0, 0}, b.v += vec3{0, 0, 0.06f};
    } else {                                                      // down: lets go and tips backward
        hold({l.x, bottom + 0.0012f, z + 0.004f}, axisAngle({1, 0, 0}, 0.5f * smooth(0, 0.5f, g.t)) * wall, 1.6f, 16, 12);
        if (g.t > 0.55f) letGo(a), b.w += vec3{2.2f, 0, 0};
    }
}

// ------------------------------------------------------------------------------------------------ where to hide
vec3 Stage::refuge(const Actor& a, vec3 from) const {
    vec3 f = foot(a), best = f;
    float top = -1e9f;
    auto test = [&](vec3 p, float bonus) {
        float w = way(f, p);
        if (w > 2) return;
        float crowd = 0;
        for (auto& o : actors) if (o.get() != &a) crowd += len2(foot(*o) - p) < 0.045f * 0.045f;
        Rng r(uint64_t(a.e.id) * 77 + uint64_t(p.x * 1000 + p.z * 77 + p.y * 7));
        float s = std::min(length(p - from), 0.5f) * 1.6f - 0.5f * w - 0.10f * crowd + bonus + 0.08f * r.f();
        if (s > top) top = s, best = p;
    };
    if (site == HOME) {
        const TankPlan& tp = plan();
        if (storeyOf(f) >= 0) {
            for (int k = 0; k < tp.floors; k++)
                for (int c = 0; c < 4; c++) {
                    vec3 p{(c & 1 ? 1.f : -1.f) * (tp.w / 2 - 0.030f), tp.level(k), c & 2 ? tp.d / 2 - 0.022f : -tp.d / 2 + 0.045f};
                    int r = tp.room(p);
                    if (r && cage.owner[r - 1] != a.e.id) continue;
                    if (feeder.there && k == 0 && c == 1) continue;
                    test(p, r ? 0.35f : 0);
                }
        } else for (vec3 p : {vec3{-0.33f, lo.y, 0.24f}, vec3{0.36f, lo.y, 0.10f}, vec3{0.38f, lo.y, 0.32f}, vec3{-0.10f, lo.y, -0.14f}, vec3{0.12f, lo.y, -0.16f}, vec3{-0.36f, lo.y, -0.10f}}) test(p, p.z < 0 ? 0.2f : 0);
    } else if (site == PIT) {
        for (vec3 p : {vec3{-0.55f, 0, -0.55f}, vec3{0.55f, 0, -0.50f}, vec3{-0.55f, 0, 0.09f}, vec3{0.55f, 0, 0.09f}, vec3{-0.24f, 0, -0.56f}, vec3{0.26f, 0, -0.56f}, vec3{0.02f, 0, 0.11f}, vec3{-0.33f, 0, -0.24f}}) test(p, 0);
    } else {
        for (vec3 p : {vec3{-0.36f, 0, 0.10f}, vec3{-0.55f, 0, 0.08f}, vec3{0.34f, 0, 0.13f}, vec3{0.12f, 0, 0.17f}, vec3{0.54f, 0, 0.17f}, vec3{-0.40f, 0, -0.10f}, vec3{0.33f, 0, -0.06f}}) test(p, 0);
    }
    return best;
}

// ------------------------------------------------------------------------------------- what the moment offers
void Stage::offers(Actor& a, std::vector<Offer>& out) {
    out.clear();
    Eraser& e = a.e;
    Mind& m = e.mind;
    const vec3 f = foot(a), s = shoulder(a), head = f + a.upAxis * 0.056f;
    const int hands = e.hands();
    const bool tank = site == HOME, line = site == FACTORY && a.place != AT_LOOSE;
    const TankPlan& tp = plan();
    const int my = storeyOf(f), room = tank && my >= 0 ? tp.room(vec3{s.x, f.y, s.z}) : 0;
    auto offer = [&](Deed d, vec3 at, float reach, float value, int who = -1, int thg = -1, float odds = 1, float risk = 0) {
        Offer o;
        o.deed = d, o.at = at, o.reach = reach, o.value = value, o.who = who, o.thing = thg, o.odds = odds, o.risk = risk;
        float w = way(s, at);
        o.far = std::max(0.f, w - reach);
        // whoever cannot move takes what is within reach
        if (o.far > 0.01f && (w > 5 || line || (!hands && d != D_WANDER))) return;
        if (who >= 0) if (const Relation* r = m.knows(who)) o.like = r->like, o.fear = r->fear;
        out.push_back(o);
    };
    offer(D_REST, f, 1, 0);
    // ---- alone with itself
    offer(D_LOOK, f, 1, 0.2f * rng.f());
    offer(D_HUM, f, 1, 0), offer(D_SULK, f, 1, 0), offer(D_GLARE, f, 1, 0);
    if (hands) offer(D_GROOM, f, 1, sat(1.5f * std::max(e.dirt, e.mould)));
    if (!line) {
        offer(D_SLEEP, f, 1, 0);
        vec3 p = f;
        float lure = 0;
        if (tank && my >= 0) {
            int k = rng.chance(0.40f) ? my : rng.below(tp.floors);
            // upstairs one has a view and fewer neighbours, and a crowded floor drives them away
            int here = 0, there = 0;
            for (auto& o : actors) if (int l = storeyOf(foot(*o)); l == my) here++; else if (l == k) there++;
            if (k != my) lure = sat(0.16f * float(k > my) + 0.045f * float(here - there) + 0.30f * a.waitUp);
            p = {rng.range(-tp.w / 2 + 0.03f, tp.w / 2 - 0.03f), tp.level(k), rng.range(-tp.d / 2 + 0.045f, tp.d / 2 - 0.02f)};
            if (int r = tp.room(p); r && cage.owner[r - 1] != e.id) p.x *= 0.45f;
        } else p = vmin(vmax(f + rng.dir() * 0.22f, lo + vec3{0.04f, 0, 0.04f}), hi - vec3{0.04f, 0, 0.04f}), p.y = f.y;
        offer(D_WANDER, p, 0.03f, lure);
        offer(D_HIDE, refuge(a, eye), 0.03f, e.naked() ? 1.f : 0.25f);
        offer(D_PLOT, f, 1, 0);
    }
    // ---- the others
    Actor* attacker = nullptr;
    for (auto& up : actors) {
        Actor& o = *up;
        if (&o == &a || o.hidden || o.held) continue;
        vec3 p = foot(o), c = boxOf(o).c;
        float d = way(s, vec3{c.x, p.y, c.z}), sight = length(c - head);
        const Relation* r = m.knows(o.e.id);
        float like = r ? r->like : 0, awe = r ? r->fear : 0, known = r ? r->known : 0;
        if (o.e.dead) {
            if (o.e.deadDays < 1 && d < 0.5f && !line) {
                offer(D_MOURN, c, 0.05f, o.e.naked() ? 0 : 1, o.e.id);
                if (hands && d < 0.3f) offer(D_SKIN, c, 0.036f, sat(5 * e.damage() + 0.4f * m.emo[CRAVING]), o.e.id);
            }
            continue;
        }
        bool near = d < (line ? 0.075f : 0.32f) && sight < 0.33f;
        bool after = o.will.busy && o.will.now.who == e.id && (o.will.now.deed == D_FIGHT || o.will.now.deed == D_BULLY || o.will.now.deed == D_SKIN || o.will.now.deed == D_ROB || o.will.now.deed == D_STAB || o.will.now.deed == D_THREAT);
        if (after && sight < 0.16f) attacker = &o;
        float hate = std::max(-like, 0.f);
        if (!near) {
            // a grudge is worth a long way, a friend sometimes too
            if (!line && d < 1.2f && hate > 0.45f && hands) offer(D_FIGHT, c, 0.034f, 0.1f, o.e.id, -1, chance(a, o), 0.5f);
            if (!line && d < 1.2f && like > 0.35f) offer(D_CHAT, c, 0.085f, 0, o.e.id);
            continue;
        }
        float odds = chance(a, o);
        bool calm = !o.will.busy || (o.will.now.deed != D_SLEEP && o.will.now.deed != D_FIGHT && o.will.now.deed != D_FLEE);
        if (o.speaking <= 0 && a.speaking <= 0 && calm && o.will.nap <= 0) {
            if (known < 0.12f) offer(D_GREET, c, 0.10f, 0.5f, o.e.id);
            offer(D_CHAT, c, 0.085f, 0, o.e.id);
            if (std::fabs(a.tale.charge) > 0.15f && a.tale.about != o.e.id && a.tale.hops < 6) offer(D_RUMOUR, c, 0.075f, sat(std::fabs(a.tale.charge)), o.e.id);
        }
        if (a.speaking <= 0) {
            if (like < 0.25f) offer(D_INSULT, f, 1, 0, o.e.id);
            float butt = o.e.naked() ? 0.9f : o.e.hands() == 0 ? 0.7f : o.e.mind.phys[TEARS] > 0.4f ? 0.55f : o.lying && !a.lying ? 0.5f : 0.05f;
            if (like < 0.3f) offer(D_MOCK, f, 1, butt, o.e.id);
        }
        if (hands) {
            bool mine = room && cage.owner[room - 1] == e.id;                     // an intruder
            bool rival = tank && ((mine && tp.room(p) == room) || (cage.hoarder == e.id && length(p - feeder.at) < 0.09f));
            if (!o.lying) offer(D_SHOVE, c, 0.040f, rival ? 0.7f : line ? 0.25f : 0.1f, o.e.id, -1, odds, 0.15f);
            offer(D_FIGHT, c, 0.034f, after ? 0.75f : rival ? 0.8f : 0, o.e.id, -1, odds, 0.4f);
            if (!line) {
                bool ours = false;
                for (auto& k : actors) ours |= k->will.busy && k->will.now.who == o.e.id && (k->will.now.deed == D_FIGHT || k->will.now.deed == D_BULLY) && k.get() != &a && ((a.gang >= 0 && k->gang == a.gang) || (m.knows(k->e.id) && m.knows(k->e.id)->like > 0.2f));
                if (odds > 0.55f || ours) offer(D_BULLY, c, 0.034f, ours ? 0.9f : 0.5f * (odds - 0.5f) + 0.25f * hate, o.e.id, -1, odds, 0.25f);
                bool helpless = o.lying && (o.e.hands() == 0 || o.e.blood < 0.75f || o.e.mind.painTotal() > 0.4f || o.e.mind.emo[DESPAIR] > 0.7f || odds > 0.85f);
                if (helpless && (site == PIT || e.damage() > 0.03f || m.need[N_FOOD] > 0.6f)) offer(D_SKIN, c, 0.036f, sat(5 * e.damage() + 0.5f * m.need[N_FOOD] + (e.old() ? 0.3f : 0.f)), o.e.id, -1, odds, 0.3f);
                if (worth(o.purse, 3) > 0.25f) offer(D_ROB, c, 0.036f, sat(0.4f * worth(o.purse, 3)), o.e.id, -1, odds, 0.35f);
                if (o.lying && o.guide.kind == Guide::None && o.will.nap <= 0) offer(D_HELP, c, 0.045f, sat(0.5f * o.e.mind.emo[DISTRESS] + 0.3f), o.e.id, -1, a.lying ? 0.5f : 1.f);
                if (o.e.mind.phys[TEARS] > 0.35f || o.e.mind.emo[SADNESS] > 0.5f) offer(D_COMFORT, c, 0.040f, o.e.mind.phys[TEARS], o.e.id);
                if (worth(a.purse, 3) > 0.3f && o.e.mind.need[N_FOOD] > 0.45f) offer(D_SHARE, c, 0.05f, o.e.mind.need[N_FOOD], o.e.id);
                if (a.item >= 0) {
                    offer(D_STAB, c, 0.036f, after ? 0.8f : 0, o.e.id, a.item, sat(odds + 0.3f), 0.25f);
                    offer(D_THREAT, c, 0.09f, sat(0.3f * worth(o.purse, 3) + (rival ? 0.5f : 0.f)), o.e.id, a.item, sat(odds + 0.3f), 0.1f);
                }
                if (worth(a.purse, 3) > 0.9f && odds < 0.35f && like > -0.2f && o.ward != e.id) offer(D_HIRE, c, 0.085f, 0.5f, o.e.id);
                if (worth(o.purse, 3) > 0.8f && worth(a.purse, 3) < 0.3f) offer(D_BORROW, c, 0.085f, 0.4f, o.e.id);
                if (r && (r->owes > 0.1f || rival) && a.speaking <= 0) offer(D_TOLL, c, 0.09f, sat(0.5f * r->owes + (rival ? 0.5f : 0.f)), o.e.id, -1, odds);
                if (like > 0.05f && o.gang != e.id && (a.gang < 0 || a.gang == e.id) && calm) offer(D_RALLY, c, 0.085f, 0.3f, o.e.id);
            }
        }
        if (!line) {
            float menace = after ? 0.8f : o.item >= 0 && like < 0.1f ? 0.45f : 0.f;
            if (menace > 0 || awe > 0.3f) offer(D_FLEE, refuge(a, c), 0.03f, sat(menace + 0.3f * awe) * sat(1.5f - sight / 0.12f), o.e.id);
        }
    }
    // ---- food
    if (!line && a.speaking <= 1)
        for (const Crumbs& k : crumbs)
            if (k.ml > 0.02f && length(k.p - s) < 0.4f) offer(D_EAT, k.p, 0.042f, k.food ? 0.65f : k.black ? 0.55f : 1.f);
    if (tank && feeder.there && my >= 0 && feeder.white && *feeder.white + *feeder.black > 0.4f) {
        offer(D_SEEK, feeder.at + vec3{-0.004f, 0, 0.012f}, 0.040f, 0.4f);
        if (hands && (cage.hoarder < 0 || cage.hoarder == e.id)) offer(D_HOARD, feeder.at + vec3{-0.012f, 0, 0.022f}, 0.045f, 0);
    }
    // ---- a place of its own
    if (tank && tp.rooms && my >= 0)
        for (int k = 1; k <= 2; k++) {
            Actor* o = cage.owner[k - 1] >= 0 ? find(cage.owner[k - 1]) : nullptr;
            if (o == &a) { offer(D_HOLD, tp.roomAt(k), 0.035f, 0.5f, -1, 100 + k); continue; }
            if (cage.owner[0] == e.id || cage.owner[1] == e.id) continue;
            bool home = o && !o->e.dead && tp.room(foot(*o)) == k;
            offer(D_CLAIM, tp.roomAt(k), 0.040f, 1, home ? o->e.id : -1, 100 + k, home ? chance(a, *o) : o ? 0.8f : 1, home ? 0.45f : 0.1f);
        }
    // ---- toys and weapons
    for (const Thing& t : things) {
        if (t.held || t.holder >= 0 || t.body < 0 || line) continue;
        vec3 p = phys.bodies[size_t(t.body)].p;
        if (length(p - s) > 0.45f && way(s, p) > 0.7f) continue;
        if (t.sharp()) { if (hands && a.item < 0) offer(D_PICK, p, 0.036f, 0.8f, -1, t.id); }
        else if (hands) offer(D_PLAY, p, 0.036f, t.kind == Thing::Ball ? 0.35f : 0.2f, -1, t.id);
    }
    // ---- out of here
    if (tank && my >= 0) {
        if (cage.door) {
            offer(D_ESCAPE, {f.x, f.y, tp.d / 2 + 0.05f}, 0.012f, 0.75f);
            if (flat(vec3{0, 0, tp.d / 2 - f.z}) > 0.05f) offer(D_WANDER, {f.x, f.y, tp.d / 2 - 0.022f}, 0.03f, 0.4f);
        } else if (hands) offer(D_KNOCK, {f.x, f.y, tp.d / 2 - 0.004f}, 0.030f, 0);
    } else if (site == PIT && hands) {
        offer(D_ESCAPE, rng.chance(0.5f) ? vec3{0, 0, -0.585f} : vec3{0.47f, 0, -0.30f}, 0.05f, 0.1f, -1, -1, 0.15f);
        vec3 w = std::fabs(f.x) > 0.42f ? vec3{sgn(f.x) * 0.612f, f.y, f.z} : vec3{f.x, f.y, -0.605f};
        offer(D_LICK, w, 0.030f, 0), offer(D_WALL, w, 0.034f, 0);
        vec2 uv;
        if (fluids.patches[0].at(f, 0.05f, uv)) offer(D_SCRUB, f, 1, fluids.patches[0].soiled(uv));
    } else if (tank && my < 0) offer(D_ESCAPE, refuge(a, eye), 0.03f, 0.4f);
    if (tank && hands && my >= 0 && !cage.door) offer(D_WALL, {f.x, f.y, f.z > 0 ? tp.d / 2 : -tp.d / 2}, 0.034f, 0);
    // ---- the inspector
    float hd = hand_.there ? length(hand_.p - shoulder(a)) : 10;
    if (hands && hd < 0.20f) offer(D_BEG, f, 1, sat(1.2f - hd / 0.2f));
    if (hands && hd < 0.045f) offer(D_STRIKE, f, 1, 0.5f);
    if (!line && hd < 0.22f) offer(D_FLEE, refuge(a, hand_.p), 0.03f, 0.55f * sat(1.3f - hd / 0.22f));
    // one bolting unsettles the rest, but they do not all go at once
    if (line && (a.place == AT_BELT || a.place == AT_TABLE) && hands && boltT <= 0 && std::count_if(actors.begin(), actors.end(), [](auto& o) { return o->bolted && o->place == AT_LOOSE; }) < 3) {
        // over the edge of the belt, or off the turntable
        vec3 side = a.place == AT_BELT ? vec3{-0.6f, 0, 0.8f} : normalize(vec3{f.x * 0.2f - 0.25f, 0, 0.45f});
        Offer o;
        o.deed = D_BOLT, o.at = f + side * 0.1f, o.reach = 0.03f, o.value = 0.3f;
        out.push_back(o);
    }
    // ---- vermin
    if (hands)
        for (const Fly& k : flies) {
            float d = length(k.p - head);
            if (k.held || d > 0.075f) continue;
            if (k.state != Fly::Dead && k.state != Fly::Feign) offer(D_SWAT, f, 1, sat(1.2f - d / 0.07f));
            else if (site != FACTORY) offer(D_EATFLY, f, 1, 0);
        }
    (void)attacker;
}

// ------------------------------------------------------------------------------------------------------ blows
bool Stage::beaten(const Actor& a) const {
    const Mind& m = a.e.mind;
    float s = 0.60f * m.painTotal() + 0.45f * m.emo[FEAR] + 0.35f * m.emo[PANIC] + 1.6f * (1 - a.e.blood) + 0.35f * m.emo[DESPAIR] + (a.lying ? 0.12f : 0.f) + (a.e.hands() ? 0.f : 0.3f);
    return s - 0.40f * m.emo[RAGE] - 0.25f * m.trait[STUBBORN] - 0.20f * m.trait[DOMINANT] > 0.42f;
}
bool Stage::strikes(Actor& a, Actor& foe, float dt, bool blade, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    // the nearest part of it
    vec3 s = shoulder(a), at;
    float best = 1e9f;
    for (vec3 k : {vec3{0, 56, 8}, vec3{0, 56, -8}, vec3{14, 52, 0}, vec3{-14, 52, 0}, vec3{0, 26, 8}, vec3{0, 26, -8}}) {
        vec3 w = restToWorld(foe, k);
        float d = length(w - s) - (k.y > 50 ? 0.004f : 0.f);
        if (d < best) best = d, at = w;
    }
    act(a, blade ? Act::Stab : Act::Punch, at, 1.35f, 0.25f);
    a.foe = foe.e.id;
    a.peckT -= dt;
    if (a.peckT > 0) return false;
    float weak = (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood) * (1 - 0.3f * m.phys[FATIGUE]);
    a.peckT = rng.range(0.32f, 0.55f) / std::max(weak, 0.2f) * (blade ? 1.35f : 1.f);
    vec3 d = at - s;
    if (length(d) > 0.046f) return false;
    m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.008f);
    foe.think = std::min(foe.think, 0.12f);
    if (foe.guide.kind != Guide::None && rng.chance(0.5f)) letGo(foe);
    if (blade) { stab(a, foe, fx); return true; }
    float p = (0.35f + 0.65f * m.trait[VIGOUR]) * weak;
    vec3 r = worldToRest(foe, at);
    feel(foe, S_PUNCHED, 0.45f + 0.5f * p, e.id, s, r.y > 44 ? P_FACE : P_BELLY);
    phys.bodies[size_t(foe.body)].impulse(normalize(vec3{d.x, 0.002f, d.z}) * (0.0085f * p), at);
    hurt(foe, {rng.range(-6, 6) + clampf(r.x, -8, 8), r.y, r.z}, 0.24f + 0.5f * p * rng.f(), fx);
    for (Limb& l : e.arm) l.sore = sat(l.sore + 0.05f), l.blood = sat(l.blood + (foe.e.bleeding() > 0 || foe.e.bruise > 0.4f ? 0.05f : 0.f));
    fx.play(rng.chance(0.5f) ? Snd::Slap : Snd::Punch, at, 0.35f + 0.3f * p, rng.range(0.95f, 1.3f));
    return true;
}
void Stage::stab(Actor& a, Actor& v, Fx& fx) {
    Thing* t = thing(a.item);
    if (!t) return;
    bool blade = t->kind == Thing::Blade;
    vec3 r = worldToRest(v, a.order.target);
    r = vmin(vmax(r, v.e.lo), v.e.hi);
    vec3 n = std::fabs(r.x) > 12 ? vec3{sgn(r.x), 0, 0} : vec3{0, 0, r.z >= 0 ? 1.f : -1.f};
    if (std::fabs(r.x) <= 12) r.z = n.z * 8, r.x += rng.range(-5, 5), r.y += rng.range(-8, 4);
    if (v.tile < 0) v.tile = tiles->take(v.e.id, fx);
    culprit_ = a.e.id;
    int side = r.x > 0 ? 0 : 1;
    if (blade && rng.chance(0.16f) && v.e.arm[size_t(side)].cut > 0.5f) severArm(v, side, rng.range(0.2f, 0.7f), 2, fx);
    else if (blade && rng.chance(0.12f)) {
        vec3 cut = normalize(vec3{sgn(r.x) * rng.range(0.7f, 1), rng.range(-0.7f, 0.1f), 0});
        sever(v, cut, std::fabs(cut.x) * 15 + std::max(-cut.y, 0.f) * 0 - rng.range(3, 7), 2, fx);
    } else if (v.e.gouge(r, blade ? rng.range(1.6f, 2.8f) : rng.range(1.0f, 1.5f), true)) {
        for (Nick& k : v.e.nick) if (k.r > 0 && len2(k.c - r) < 9) k.bleed = std::max(k.bleed, blade ? 0.95f : 0.75f), k.fresh = 1;
        refit(v);
    }
    culprit_ = -1;
    vec3 at = restToWorld(v, r), out = body::dirWorld(v.g, n);
    fluids.spray(at, out + vec3{0, 0.3f, 0}, blade ? 1.0f : 0.8f, 0.6f, blade ? 26 : 14, 0.0009f, 0, v.e.id);
    if (v.tile >= 0) for (int i = 0; i < 4; i++) fluids.onBody(v.tile, r + vec3{rng.range(-3, 3), rng.range(-9, 1), 0}, n, rng.range(1, 2.8f), 5, {0.10f, 0, 0, 0}, rng.range(0, 6));
    t->blood = sat(t->blood + 0.35f);
    for (Limb& l : a.e.arm) l.blood = sat(l.blood + 0.25f);
    feel(v, S_STABBED, 1, a.e.id, shoulder(a), r.y > 44 ? P_FACE : P_CHEST);
    if (!v.e.dead) say(v, Topic::Stabbed, 1, fx);
    phys.bodies[size_t(v.body)].impulse(-out * 0.004f, at);
    tell(S_SEE_CUT, at, 0.45f, 0.8f, v.e.id, v.e.id);
    fx.play(Snd::Stab, at, 0.8f, blade ? 0.9f : 1.15f), fx.haptic(0.5f, 1);
    if (v.e.blood < rules::BLOOD_FATAL && !v.e.dead) kill(v, fx);
}
// One of them has had enough.
void Stage::yield(Actor& l, Actor& w, Fx& fx) {
    talk(l, Topic::Lose, 0.55f, fx);
    feel(w, S_WON_FIGHT, 1, l.e.id);
    if (rng.chance(0.6f)) talk(w, Topic::Win, 0.5f, fx);
    Relation &rl = l.e.mind.relation(w.e.id), &rw = w.e.mind.relation(l.e.id);
    rl.fear = sat(rl.fear + 0.35f), rl.respect = sat(rl.respect + 0.3f);
    rw.fear *= 0.4f, rw.like = std::min(rw.like + 0.12f, 1.f);
    // what they fought about changes hands
    int room = w.will.now.thing >= 100 ? w.will.now.thing - 100 : 0;
    if (!room && site == HOME) room = plan().room(foot(l)) && cage.owner[plan().room(foot(l)) - 1] == l.e.id && w.will.now.deed == D_CLAIM ? plan().room(foot(l)) : 0;
    if (room) {
        cage.owner[room - 1] = w.e.id;
        feel(w, S_ROOM_GOT, 1), feel(l, S_ROOM_LOST, 1, w.e.id);
    }
    if (cage.hoarder == l.e.id && length(foot(l) - feeder.at) < 0.1f) cage.hoarder = w.e.id;
    if (l.will.busy && l.will.now.who == w.e.id) l.will.finish(l.e.mind, -1);
    if (l.e.hands()) {
        Offer o;
        o.deed = D_FLEE, o.who = w.e.id, o.at = refuge(l, foot(w)), o.reach = 0.03f, o.value = 0.9f;
        l.will.begin(o), l.will.was = foot(l);
    }
    l.think = 2;
}
void Stage::bite(Actor& a, Crumbs& k, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    float bit = std::min(k.ml, 0.35f);
    k.ml -= bit;
    if (k.food == 0 && m.belief[B_FED] > 0.72f && m.trait[GREED] > 0.45f && worth(a.purse, 3) < 4) {
        (k.black ? a.purse.y : a.purse.x) += bit;                 // enough for now; the rest goes into the sleeve
        feel(a, S_PAID, 0.5f, -1, k.p);
        act(a, Act::Clutch, restToWorld(a, {0, 34, 12}), 1.2f, 1.2f);
        return;
    }
    if (k.food == 0) {
        feel(a, k.black ? S_ATE_BLACK : S_ATE_WHITE, 1, -1, k.p);
        (k.black ? eatenBlack : eatenWhite)[e.id] += bit;
    } else {                                                      // people's food: the body cannot cope
        feel(a, S_ATE_JUNK, 1, -1, k.p);
        e.ill = sat(e.ill + 0.10f), e.life = std::max(e.age + 20, e.life - 45), e.healthy -= 60;
        if (rng.chance(0.25f)) e.mould = sat(e.mould + 0.15f);
    }
    a.a.chew = 1.8f;
    act(a, Act::Eat, k.p, 1.2f, 1.8f);
    fx.play(Snd::Crunch, k.p, 0.10f, 1.6f);
}

// ------------------------------------------------------------------------------------------------ doing it
void Stage::pursue(Actor& a, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    Body& b = phys.bodies[size_t(a.body)];
    vec3 f = foot(a), s = shoulder(a);
    Actor* o = now.who >= 0 ? find(now.who) : nullptr;
    if (now.who >= 0 && (!o || o->held || o->hidden || (o->e.dead && now.deed != D_MOURN && now.deed != D_SKIN))) {
        if (o && o->e.dead && (now.deed == D_FIGHT || now.deed == D_STAB || now.deed == D_BULLY)) feel(a, S_WON_FIGHT, 0.7f, o->e.id);
        a.foe = -1, w.finish(m, o && o->e.dead ? 0.4f : -0.05f);
        return;
    }
    vec3 at = now.at;
    if (o) at = boxOf(*o).c, at.y = foot(*o).y;
    auto end = [&](float outcome) { a.foe = -1; a.waitT = 0; if (now.deed < DEED_COUNT) came[now.deed][outcome > 0]++; w.finish(m, outcome); };
    auto next = [&] { w.step++, w.t = 0, a.waitT = 0; };
    // Too long, or no way through.
    if (w.t > 45 || w.stuck > 7) { if (now.deed == D_CLAIM || now.deed == D_ESCAPE) m.add(ANGER, 0.15f); end(-0.4f); return; }
    auto go = [&](vec3 to, float reach, float haste) { return travel(a, to, reach, dt, fx, haste); };
    const float haste = 0.25f + 0.6f * m.arousal();
    auto pay = [&](Actor& from, Actor& to, float black) {
        // black ones first, they are worth less
        float k = std::min(from.purse.y, black);
        from.purse.y -= k, to.purse.y += k, black -= k;
        float wh = std::min(from.purse.x, black / 3);
        from.purse.x -= wh, to.purse.x += wh;
        vec3 p = shoulder(from), q = shoulder(to);
        for (int i = 0; i < 5; i++) fluids.emit(p + rng.dir() * 0.002f, (q - p) * 2.2f + vec3{0, 0.55f, 0} + rng.dir() * 0.05f, rng.range(0.0006f, 0.0011f), wh > k ? 2 : 3, from.e.id);
        feel(to, S_PAID, sat(0.4f + k + 3 * wh), from.e.id);
        return k + 3 * wh;
    };
    auto expel = [&](Actor& v, vec3 from) { Offer q; q.deed = D_FLEE, q.who = -1, q.at = refuge(v, from), q.reach = 0.03f, q.value = 0.8f; if (v.e.hands()) v.will.begin(q), v.will.was = foot(v), v.think = 1.5f; };

    switch (now.deed) {
        case D_REST: if (w.t > 3 + 5 * m.trait[LAZY]) end(0.1f); break;
        case D_LOOK:
            if (w.step == 0) {
                // at whatever moves most, or out through the glass
                vec3 p = eye;
                float top = 0.02f;
                for (auto& k : actors) if (k.get() != &a && k->body >= 0) { float v = length(phys.bodies[size_t(k->body)].v) + 0.2f * k->e.mind.arousal() - 0.3f * length(foot(*k) - f); if (v > top) top = v, p = restToWorld(*k, {0, 55, 8}); }
                a.regard = p, a.regardT = rng.range(2, 4);
                if (rng.chance(0.2f)) talk(a, Topic::Mutter, 0.15f, fx);
                next();
            } else if (w.t > 3) end(0.1f);
            break;
        case D_WANDER:
            if (go(now.at, now.reach, haste * 0.8f)) { feel(a, S_PLAYED, 0.15f); a.waitUp = 0; end(0.35f); }
            break;
        case D_GREET:
            if (w.step == 0 && go(at, now.reach, haste)) {
                talk(a, Topic::Greet, 0.35f, fx, o->e.id);
                act(a, Act::Wave, restToWorld(*o, {0, 55, 8}), 1.0f, 1.3f);
                feel(*o, S_TALKED, 0.4f, e.id, s), feel(a, S_TALKED, 0.4f, o->e.id);
                m.relation(o->e.id).known += 0.12f, o->e.mind.relation(e.id).known += 0.12f;
                o->regard = s, o->regardT = 1.5f, next();
            } else if (w.step > 0 && w.t > 1.6f) end(0.3f);
            break;
        case D_CHAT: {
            if (w.step == 0) { if (go(at, now.reach, haste)) next(); break; }
            a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 0.3f, o->regard = restToWorld(a, {0, 55, 8}), o->regardT = 0.4f;
            if (length(shoulder(*o) - s) > now.reach + 0.05f) { end(-0.05f); break; }
            // it takes two, and neither talks over the other
            if (a.speaking <= 0 && o->speaking <= 0 && w.t > 0.4f) {
                if (w.step > 1 + int(2.5f * m.trait[TALKATIVE]) || rng.chance(0.15f)) { end(0.45f + 0.3f * m.relation(o->e.id).like); break; }
                talk(a, Topic::Chat, 0.32f, fx, o->e.id);
                static const Act HANDS[] = {Act::Count, Act::Count, Act::Point, Act::RubHands, Act::Crossed, Act::Cheer};
                if (e.hands()) act(a, HANDS[rng.below(6)], a.regard, 0.75f, rng.range(0.8f, 1.8f));
                feel(*o, S_TALKED, 0.6f, e.id, s), feel(a, S_TALKED, 0.6f, o->e.id);
                Relation &r = m.relation(o->e.id), &q = o->e.mind.relation(e.id);
                r.known = sat(r.known + 0.06f), q.known = sat(q.known + 0.06f);
                w.step++, w.t = 0;
            }
            if (w.t > 7) end(0);
            break;
        }
        case D_RUMOUR:
            if (w.step == 0) {
                if (!go(at, now.reach, haste)) break;
                talk(a, Topic::Rumour, 0.26f, fx, o->e.id);
                act(a, Act::CoverMouth, a.regard, 0.9f, 1.8f);
                a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 2;
                Mind& q = o->e.mind;
                Tale t = a.tale;
                float trust = sat(0.30f + 0.5f * q.relation(e.id).like + 0.35f * q.trait[TRUSTING] + 0.2f * q.trait[SUPERSTITIOUS]);
                if (t.about >= 0 && t.about != o->e.id) {
                    Relation& r = q.relation(t.about);
                    r.like = clampf(r.like + 0.35f * trust * t.charge, -1, 1), r.fear = sat(r.fear + 0.25f * trust * std::max(-t.charge, 0.f)), r.known = sat(r.known + 0.05f);
                } else if (t.about < 0) {
                    auto lean = [&](Belief k, float to) { q.belief[k] = lerp(q.belief[k], to, 0.22f * trust * std::fabs(t.charge)); };
                    if (t.what == S_ESCAPED || t.what == S_DOOR_OPEN) lean(B_ESCAPE, 1);
                    else if (t.what == S_LIFT_ACCEPT || t.what == S_SEE_CHOSEN || t.what == S_CLEANED_PLACE) lean(B_SHIP, 1), lean(B_CLEANING_SHIPS, 1);
                    else if (t.charge < 0) lean(B_HAND_CRUEL, 1), lean(B_HAND_KIND, 0);
                    else lean(B_HAND_KIND, 1);
                }
                feel(*o, S_HEARD, sat(0.4f + std::fabs(t.charge)), e.id, s);
                // it grows in the telling, and the malicious put somebody else's name to it
                t.hops++, t.charge = clampf(t.charge * (0.72f + 0.55f * m.trait[DRAMA]), -1, 1);
                if (rng.f() < 0.18f * m.trait[DECEIT]) for (const Relation& r : m.relations) if (r.like < -0.4f && r.id != o->e.id) { t.about = r.id, t.charge = -std::fabs(t.charge); break; }
                if (std::fabs(t.charge) > std::fabs(o->tale.charge)) o->tale = t;
                a.tale.charge *= 0.6f;
                m.belief[B_WORTH] = sat(m.belief[B_WORTH] + 0.01f);
                next();
            } else if (w.t > 2) end(0.6f);
            break;
        case D_INSULT:
            if (w.step == 0) {
                a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 1.8f;
                talk(a, Topic::Insult, 0.4f + 0.35f * m.show(ANGER), fx, o->e.id);
                if (e.hands()) act(a, rng.chance(0.5f) ? Act::Point : Act::Fists, a.regard, 1.0f, 1.5f);
                feel(*o, S_MOCKED, 0.7f, e.id, s), next();
            } else if (w.t > 1.8f) m.emo[ANGER] *= 0.85f, end(0.25f);
            break;
        case D_MOCK:
            if (w.step == 0) {
                a.regard = restToWorld(*o, {0, 40, 8}), a.regardT = 2;
                if (rng.chance(0.5f)) talk(a, Topic::Bully, 0.4f, fx, o->e.id);
                else cry(a, Voice::Laugh, 0.45f, fx);
                if (e.hands()) act(a, Act::Point, a.regard, 1.0f, rng.range(1, 2));
                feel(*o, S_MOCKED, 0.65f, e.id, s), next();
            } else if (w.t > 2) end(0.4f);
            break;
        case D_SHOVE:
            if (w.step == 0) {
                if (!go(at, now.reach, haste + 0.2f)) break;
                vec3 d = normalize(foot(*o) - f + vec3{0, 0.002f, 0});
                phys.bodies[size_t(o->body)].impulse(d * (0.0075f * (0.5f + m.trait[VIGOUR])), foot(*o) + vec3{0, 0.05f, 0});
                feel(*o, S_PUSHED, 0.75f, e.id, s), o->think = std::min(o->think, 0.2f);
                fx.play(Snd::Slap, foot(*o), 0.3f, 1.2f);
                act(a, Act::PushAway, foot(*o) + vec3{0, 0.05f, 0}, 1.2f, 0.6f);
                if (rng.chance(0.4f)) talk(a, now.value > 0.5f ? Topic::Mine : Topic::Insult, 0.45f, fx, o->e.id);
                next();
            } else if (w.t > 0.9f) end(o->lying ? 0.6f : 0.2f);
            break;
        case D_FIGHT: case D_BULLY: case D_STAB: {
            bool knife = now.deed == D_STAB && a.item >= 0;
            if (w.step == 0) {
                if (rng.chance(0.55f)) talk(a, knife ? Topic::Threaten : now.deed == D_BULLY ? Topic::Bully : Topic::Fight, 0.55f, fx, now.deed == D_BULLY ? o->e.id : -1);
                a.peckT = 0.15f, next();
                break;
            }
            float d = 1e9f;
            for (vec3 k : {vec3{0, 56, 0}, vec3{0, 35, 0}, vec3{0, 14, 0}}) d = std::min(d, length(restToWorld(*o, k) - s));
            if (d > 0.040f) {
                if (w.t > 14) { end(-0.2f); break; }
                vec3 to = restToWorld(*o, {0, 50, 0});
                to.y = foot(*o).y;
                if (go(to, 0.024f, haste + 0.35f)) strikes(a, *o, dt, knife, fx);
                break;
            }
            if (strikes(a, *o, dt, knife, fx)) {
                m.emo[RAGE] *= 0.97f;
                if (o->e.dead) { end(0.6f); break; }
                if (beaten(*o)) { yield(*o, a, fx); end(1); break; }
            }
            if (!e.hands() || beaten(a)) { if (o->will.busy && o->will.now.who == e.id) yield(a, *o, fx); end(-0.8f); break; }
            if (w.t > 11) end(0.1f);
            break;
        }
        case D_SKIN:
            if (w.step == 0) { if (go(at, now.reach, haste)) { if (rng.chance(0.5f) && !o->e.dead) talk(a, Topic::Bully, 0.45f, fx); next(); } break; }
            act(a, Act::Cling, restToWorld(*o, {0, 40, 8}), 1.25f, 0.3f);
            if (w.step == 1) {
                if (w.t < 1.1f) break;
                // tears a strip out of the other one and stuffs it into its own wounds
                vec3 r = worldToRest(*o, s);
                r = vmin(vmax(r, o->e.lo), o->e.hi);
                if (std::fabs(r.x) < 12) r.z = r.z >= 0 ? 8.f : -8.f;
                if (r.y > 44 && r.z > 0) r.y = 41;
                float rad = rng.range(1.5f, 2.5f);
                if (o->e.gouge(r, rad, true)) {
                    if (o->tile < 0) o->tile = tiles->take(o->e.id, fx);
                    refit(*o);
                    vec3 p = restToWorld(*o, r);
                    fluids.spray(p, normalize(s - p + vec3{0, 0.02f, 0}), 0.6f, 0.8f, 12, 0.0009f, 0, o->e.id);
                    fx.play(Snd::Rip, p, 0.45f, 1.35f), fx.play(Snd::Squish, p, 0.3f, 1.3f);
                    if (!o->e.dead) feel(*o, S_ROBBED, 1, e.id, s), feel(*o, S_WOUND_THROB, 1, e.id, p, P_CHEST), cry(*o, Voice::Scream, 0.8f, fx), tell(S_SEE_TORN, p, 0.4f, 0.6f, o->e.id, o->e.id);
                    eatenWhite[e.id] += 0.55f * rad;                               // rubber is rubber: it heals with it and lives longer
                    feel(a, S_ATE_WHITE, 0.7f), a.a.chew = 2;
                    for (Limb& l : e.arm) l.blood = sat(l.blood + 0.2f);
                }
                next();
            } else if (w.t > 1.6f) end(0.9f);
            break;
        case D_ROB:
            if (w.step == 0) { if (go(at, now.reach, haste + 0.2f)) next(); break; }
            if (w.step == 1) {
                act(a, Act::Cling, restToWorld(*o, {0, 34, 9}), 1.25f, 0.3f);
                if (w.t < 0.7f) break;
                if (rng.f() < chance(a, *o)) {
                    float got = pay(*o, a, worth(o->purse, 3) * rng.range(0.5f, 1));
                    feel(*o, S_ROBBED, sat(0.5f + got), e.id, s), talk(a, Topic::Mine, 0.45f, fx, o->e.id);
                    next();
                } else { feel(*o, S_ROBBED, 0.5f, e.id, s), o->think = 0.1f, end(-0.5f); }
            } else if (w.t > 1) end(0.8f);
            break;
        case D_FLEE:
            if (w.step == 0 && rng.chance(0.45f)) talk(a, Topic::Flee, 0.5f, fx);
            w.step = 1;
            if (go(now.at, now.reach, 1)) end(0.3f);
            else if (w.t > 9) end(0);
            break;
        case D_HIDE:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) next(); break; }
            if (e.hands()) act(a, e.naked() ? Act::HideBody : Act::CoverEyes, f, 0.9f, 0.4f);
            if (w.t > 4 + 8 * m.emo[FEAR]) end(0.3f);
            break;
        case D_HELP:
            if (w.step == 0) {
                if (!go(at, now.reach, haste)) break;
                talk(a, Topic::Help, 0.35f, fx, o->e.id);
                if (o->guide.kind == Guide::None && o->lying) {
                    vec3 c = boxOf(*o).c, look = normalize(vec3{o->g.r2.x, 0, o->g.r2.z} + vec3{0, 0, 0.25f});
                    o->guide = Guide{}, o->guide.kind = Guide::Raise, o->guide.at = {c.x, foot(*o).y, c.z}, o->guide.yaw = std::atan2(look.x, look.z);
                    if (site == HOME) o->guide.at.y = plan().level(std::max(storeyOf(foot(*o)), 0)) + 0.0006f + (storeyOf(foot(*o)) < 0 ? lo.y : 0.f);
                    else o->guide.at.y = std::max(0.f, boxOf(*o).c.y - 0.012f);
                    o->will.drop(), o->think = 3;
                }
                next();
            } else {
                act(a, Act::Reach, restToWorld(*o, {0, 45, 0}), 1.25f, 0.3f);
                if (w.t > 1.6f) {
                    if (!o->lying) { feel(*o, S_HELPED, 1, e.id, s); m.add(JOY, 0.2f); end(0.9f); }
                    else end(-0.2f);
                }
            }
            break;
        case D_COMFORT:
            if (w.step == 0) { if (go(at, now.reach, haste)) { talk(a, Topic::Comfort, 0.3f, fx, o->e.id), feel(*o, S_COMFORTED, 0.8f, e.id, s), next(); } break; }
            act(a, Act::Hug, restToWorld(*o, {0, 48, 0}), 1.1f, 0.3f);
            if (w.t > 3) end(0.7f);
            break;
        case D_SHARE:
            if (w.step == 0) { if (go(at, now.reach, haste)) { pay(a, *o, 0.9f), feel(*o, S_HELPED, 0.7f, e.id, s), act(a, Act::Reach, restToWorld(*o, {0, 40, 8}), 1.2f, 1.2f), next(); } break; }
            if (w.t > 1.2f) end(0.6f);
            break;
        case D_EAT: {
            if (w.step > 0) { if (w.t > 1.9f) end(0.8f); break; }
            Crumbs* k = nullptr;
            for (Crumbs& c : crumbs) if (c.ml > 0.02f && length(c.p - now.at) < 0.03f && (!k || length(c.p - s) < length(k->p - s))) k = &c;
            if (!k) { end(-0.2f); break; }                                       // gone: somebody was quicker
            if (go(k->p, now.reach, haste + 0.3f * m.emo[CRAVING])) bite(a, *k, fx), next();
            break;
        }
        case D_SEEK: {
            if (w.step > 0) { if (w.t > 1.9f) end(0.9f); break; }
            if (!feeder.there || !feeder.white) { end(-0.3f); break; }
            Actor* boss = cage.hoarder >= 0 && cage.hoarder != e.id ? find(cage.hoarder) : nullptr;
            bool guarded = boss && !boss->e.dead && length(shoulder(*boss) - feeder.at) < 0.075f && boss->e.hands();
            if (guarded && flat(feeder.at - s) < 0.085f) {
                // pays, pleads or fights for it
                float price = 0.45f;
                boss->regard = restToWorld(a, {0, 55, 8}), boss->regardT = 2;
                if (rng.chance(0.6f)) talk(*boss, worth(a.purse, 3) >= price ? Topic::Price : Topic::Feeder, 0.45f, fx);
                if (worth(a.purse, 3) >= price && chance(a, *boss) < 0.7f) pay(a, *boss, price);
                else { feel(a, S_ROBBED, 0.5f, boss->e.id, shoulder(*boss)), act(*boss, Act::PushAway, shoulder(a), 1.1f, 0.8f), end(-0.6f); break; }
            }
            if (!go(now.at, now.reach, haste + 0.3f * m.need[N_FOOD])) break;
            act(a, Act::Reach, feeder.at + vec3{0, 0.02f, 0}, 1.2f, 0.4f);
            if (feeder.wait > 0) break;
            bool black = rng.f() > feeder.mix;
            if ((black ? *feeder.black : *feeder.white) < 0.35f) black = !black;
            float& from = black ? *feeder.black : *feeder.white;
            if (from < 0.35f) { end(-0.5f); break; }
            from -= 0.35f, feeder.wait = 1.4f;
            fx.play(Snd::Rub, feeder.at, 0.18f, 1.6f);
            Crumbs k{feeder.at, 0.35f, black, 0};
            bite(a, k, fx), next();
            break;
        }
        case D_HOARD:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) cage.hoarder = e.id, talk(a, Topic::Feeder, 0.4f, fx), next(); break; }
            if (rng.f() < dt * 0.15f) act(a, Act::Crossed, f, 0.8f, 3);
            if (w.t > 14 + 14 * m.trait[GREED]) end(0.3f);
            break;
        case D_TOLL:
            if (w.step == 0) { if (go(at, now.reach, haste)) { talk(a, Topic::Rent, 0.45f, fx, o->e.id), act(a, Act::Reach, restToWorld(*o, {0, 40, 8}), 1, 1.5f), next(); } break; }
            if (w.t < 1.3f) break;
            if (rng.f() < 0.35f + 0.65f * chance(a, *o) && worth(o->purse, 3) > 0.1f) {
                float got = pay(*o, a, 0.6f);
                m.relation(o->e.id).owes = std::max(0.f, m.relation(o->e.id).owes - got), end(0.7f);
            } else { m.add(ANGER, 0.25f), m.relation(o->e.id).like -= 0.12f; end(-0.4f); }
            break;
        case D_CLAIM: {
            int k = now.thing - 100;
            if (k < 1 || k > 2) { end(0); break; }
            Actor* own = cage.owner[k - 1] >= 0 ? find(cage.owner[k - 1]) : nullptr;
            bool in = own && own != &a && !own->e.dead && plan().room(shoulder(*own)) == k && !own->held;
            if (in && plan().room(vec3{s.x, f.y, s.z}) == k) {                    // face to face
                if (w.step == 0) { talk(a, Topic::RoomTake, 0.55f, fx, own->e.id), feel(*own, S_PUSHED, 0.6f, e.id, s), own->think = 0.1f, w.step = 1, w.t = 0, a.peckT = 0.2f; break; }
                now.who = own->e.id;
                float d = 1e9f;
                for (vec3 q : {vec3{0, 56, 0}, vec3{0, 35, 0}, vec3{0, 14, 0}}) d = std::min(d, length(restToWorld(*own, q) - s));
                if (d > 0.040f) { vec3 to = restToWorld(*own, {0, 45, 0}); to.y = foot(*own).y; go(to, 0.024f, 0.8f); }
                else if (strikes(a, *own, dt, a.item >= 0 && m.emo[RAGE] > 0.5f, fx)) {
                    if (own->e.dead) { cage.owner[k - 1] = e.id, feel(a, S_ROOM_GOT, 1), end(1); break; }
                    if (beaten(*own)) { yield(*own, a, fx), end(1); break; }
                }
                if (beaten(a) || !e.hands()) { yield(a, *own, fx), end(-1); break; }
                if (w.t > 20) end(-0.3f);
                break;
            }
            now.who = -1;
            if (go(plan().roomAt(k), 0.045f, haste + 0.2f) || (plan().room(vec3{s.x, f.y, s.z}) == k && plan().room(f) == k)) {
                if (own && own != &a) feel(*own, S_ROOM_LOST, 0.9f, e.id), talk(a, Topic::RoomTake, 0.45f, fx);
                else talk(a, Topic::Mine, 0.4f, fx);
                cage.owner[k - 1] = e.id, feel(a, S_ROOM_GOT, 1), end(1);
            }
            break;
        }
        case D_HOLD:
            if (go(now.at, now.reach, haste)) {
                if (w.step == 0) { next(); if (rng.chance(0.3f)) talk(a, Topic::Calm, 0.25f, fx); }
                if (w.t > 12 + 12 * m.trait[TOUCHY]) end(0.5f);
            }
            break;
        case D_HIRE:
            if (w.step == 0) { if (go(at, now.reach, haste)) talk(a, Topic::Guard, 0.35f, fx, o->e.id), next(); break; }
            if (w.t < 1.4f) break;
            if (rng.f() < 0.3f + 0.6f * o->e.mind.trait[GREED] + 0.3f * o->e.mind.relation(e.id).like) pay(a, *o, 0.9f), o->ward = e.id, o->wardT = 240, end(0.8f);
            else end(-0.4f);
            break;
        case D_BORROW:
            if (w.step == 0) { if (go(at, now.reach, haste)) talk(a, Topic::Loan, 0.35f, fx, o->e.id), next(); break; }
            if (w.t < 1.4f) break;
            if (rng.f() < 0.25f + 0.5f * o->e.mind.relation(e.id).like + 0.35f * o->e.mind.trait[GREED]) {
                float got = pay(*o, a, 0.9f);
                o->e.mind.relation(e.id).owes += got * 1.4f;                      // nothing is lent for nothing
                end(0.7f);
            } else m.relation(o->e.id).like -= 0.10f, talk(*o, Topic::Mine, 0.35f, fx), end(-0.5f);
            break;
        case D_ESCAPE:
            if (site == HOME) {
                if (storeyOf(f) >= 0 && !cage.door) { end(-0.5f); break; }
                if (w.step == 0 && rng.chance(0.4f)) talk(a, Topic::Run, 0.4f, fx);
                w.step = 1;
                bool out = storeyOf(f) < 0 && now.value > 0.5f;
                if (out) { feel(a, S_ESCAPED, 1), a.tale = {S_ESCAPED, -1, 0.8f, 0}, end(1); break; }
                if (go(now.at, now.reach, 1)) end(0.4f);
                break;
            }
            if (w.step == 0) { if (go(now.at, now.reach, haste)) next(); break; }
            act(a, Act::Reach, now.at + vec3{0, 0.09f, 0}, 1.2f, 0.4f);           // too high, too smooth
            if (rng.f() < dt * 2) fx.play(Snd::Rub, s, 0.12f, 1.3f), b.impulse({rng.range(-0.001f, 0.001f), 0.002f, 0}, s);
            if (w.t > 3) { talk(a, Topic::PlotFail, 0.4f, fx), m.belief[B_ESCAPE] *= 0.75f, m.add(DESPAIR, 0.04f), end(-0.7f); }
            break;
        case D_PLOT:
            if (w.step == 0) {
                a.regard = site == HOME ? vec3{0, plan().h(), 0} : rng.chance(0.5f) ? vec3{0, 0.24f, -0.6f} : vec3{0.47f, 0.35f, -0.3f}, a.regardT = 5;
                if (e.hands()) act(a, rng.chance(0.5f) ? Act::Crossed : Act::CoverMouth, a.regard, 0.9f, 4);
                next();
            } else if (w.t > 2.5f && w.step == 1) talk(a, Topic::Plot, 0.22f, fx), w.step = 2;
            else if (w.t > 6) {
                m.belief[B_ESCAPE] = sat(m.belief[B_ESCAPE] + 0.10f * m.trait[OPTIMIST] + 0.04f);
                if (std::fabs(a.tale.charge) < 0.3f) a.tale = {S_DOOR_OPEN, -1, 0.5f, 0};
                end(0.2f);
            }
            break;
        case D_RALLY:
            if (w.step == 0) { if (go(at, now.reach, haste)) talk(a, Topic::Gang, 0.35f, fx, o->e.id), next(); break; }
            if (w.t < 1.3f) break;
            if (Relation& r = o->e.mind.relation(e.id); rng.f() < 0.30f + 0.5f * r.like + 0.4f * r.respect + 0.3f * o->e.mind.trait[SOCIAL] + 0.3f * o->e.mind.social - 0.3f * o->e.mind.trait[DOMINANT]) {
                a.gang = e.id, o->gang = e.id;
                feel(a, S_GANG, 1, o->e.id), feel(*o, S_GANG, 1, e.id, s), end(0.8f);
            } else end(-0.3f);
            break;
        case D_LICK:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) next(); break; }
            a.a.lick = 0.3f, a.regard = now.at, a.regardT = 0.3f;
            if (rng.f() < dt * 1.6f) fx.play(Snd::Lick, s, 0.22f, rng.range(0.9f, 1.15f));
            if (w.t > 3 + 3 * rng.f()) {
                e.mould = sat(e.mould + 0.006f * age), m.emo[BOREDOM] *= 0.6f, m.emo[CRAVING] *= 0.8f;
                if (rng.chance(0.4f)) talk(a, Topic::Lick, 0.3f, fx);
                end(0.35f);
            }
            break;
        case D_GROOM:
            act(a, Act::Scratch, f, 0.95f, 0.4f);
            if (w.t > 2.5f) e.dirt = std::max(0.f, e.dirt - 0.012f), m.need[N_CLEAN] *= 0.8f, end(0.2f);
            break;
        case D_SCRUB:
            act(a, Act::Scratch, f, 0.95f, 0.4f);
            if (rng.f() < dt * 1.2f) {
                vec2 uv;
                if (fluids.patches[0].at(f, 0.03f, uv)) fluids.wipe(0, uv, {sat(uv.x + rng.range(-0.02f, 0.02f)), sat(uv.y + rng.range(-0.02f, 0.02f))}, 0.012f, 0.35f), fx.play(Snd::Wipe, f, 0.15f, 1.6f);
            }
            if (w.t > 5) { if (rng.chance(0.3f)) talk(a, Topic::Cleaning, 0.3f, fx); end(0.25f); }
            break;
        case D_SLEEP:
            if (w.step == 0) { if (rng.chance(0.4f)) talk(a, Topic::Sleepy, 0.2f, fx); next(); }
            if (w.t > 1.5f) w.nap = 1;
            if (m.arousal() > 0.45f || w.t > 40) w.nap = 0, end(m.arousal() > 0.45f ? -0.2f : 0.5f);
            break;
        case D_PLAY: {
            Thing* t = thing(now.thing);
            if (!t || t->held || t->holder >= 0 || t->body < 0) { end(-0.2f); break; }
            Body& k = phys.bodies[size_t(t->body)];
            if (!go(k.p, 0.036f, haste + 0.15f)) { if (w.t > 16) end(0); break; }
            act(a, t->kind == Thing::Ball ? Act::PushAway : Act::Cling, k.p, 1.2f, 0.4f);
            if (w.t < 0.5f) break;
            // to a friend if there is one, otherwise wherever
            Actor* mate = nullptr;
            for (auto& q : actors)
                if (q.get() != &a && !q->e.dead && !q->held && storeyOf(foot(*q)) == storeyOf(f) && length(foot(*q) - f) < 0.28f)
                    if (const Relation* r = m.knows(q->e.id); r && r->like > 0 && (!mate || rng.chance(0.4f))) mate = q.get();
            vec3 d = mate ? shoulder(*mate) - k.p : rng.dir();
            d.y = 0, d = normalize(d + vec3{1e-4f, 0, 0});
            float v = t->kind == Thing::Ball ? rng.range(0.35f, 0.8f) : rng.range(0.10f, 0.25f);
            k.wake(), k.v += d * v + vec3{0, rng.range(0.1f, 0.5f) * v, 0}, k.w += cross(vec3{0, 1, 0}, d) * (v / 0.0085f) * 0.6f;
            fx.play(t->kind == Thing::Ball ? Snd::Bounce : Snd::Tap, k.p, 0.3f, rng.range(0.9f, 1.15f));
            feel(a, S_PLAYED, 1, mate ? mate->e.id : -1);
            if (mate) feel(*mate, S_PLAYED, 0.6f, e.id, k.p), mate->regard = k.p, mate->regardT = 1.5f;
            if (rng.chance(0.25f)) talk(a, Topic::Play, 0.4f, fx);
            w.t = 0, w.step++;
            if (w.step > 3 + int(4 * m.trait[VIGOUR])) end(0.7f);
            break;
        }
        case D_HUM:
            if (w.step == 0) { cry(a, Voice::Hum, 0.25f, fx); next(); }
            else if (w.t > 2.5f) end(0.2f);
            break;
        case D_SULK:
            if (e.hands()) act(a, m.emo[ANGER] > 0.4f || m.emo[ENVY] > 0.4f ? Act::Crossed : Act::HeadInHands, f, 0.9f, 0.4f);
            if (w.t > 5) end(0);
            break;
        case D_GLARE:
            a.regard = eye, a.regardT = 0.3f;
            if (w.step == 0) { if (rng.chance(0.35f)) talk(a, Topic::Hate, 0.3f, fx); if (e.hands()) act(a, m.emo[RAGE] > 0.4f ? Act::Fists : Act::Crossed, eye, 1.0f, 3); next(); }
            else if (w.t > 4) end(0.05f);
            break;
        case D_MOURN:
            if (w.step == 0) { if (go(at, now.reach, haste)) { if (m.emo[GRIEF] > 0.25f) cry(a, Voice::Sob, 0.4f, fx); next(); } break; }
            if (w.step == 1) {
                a.regard = at, a.regardT = 0.3f;
                if (e.hands()) act(a, Act::HeadInHands, at, 0.9f, 0.4f);
                if (w.t < 3) break;
                if (o && !o->e.naked() && !a.relic && e.hands()) {               // something to remember it by, or simply a good sleeve
                    if (Loose* l = strip(*o, fx, false)) l->keeper = e.id, a.relic = l->id, talk(a, Topic::Memento, 0.35f, fx), feel(a, S_MEMENTO, 1);
                }
                next();
            } else if (w.t > 1.5f) m.emo[GRIEF] *= 0.8f, end(0.5f);
            break;
        case D_SWAT: {
            vec3 head = f + a.upAxis * 0.056f;
            Fly* fly = nullptr;
            for (Fly& k : flies)
                if (k.state != Fly::Dead && k.state != Fly::Feign && (!fly || len2(k.p - head) < len2(fly->p - head))) fly = &k;
            if (!fly || length(fly->p - head) > 0.080f || w.t > 4) { end(0); break; }
            act(a, Act::Swat, fly->p, 1.2f, 0.25f);
            a.peckT -= dt;
            if (a.peckT > 0) break;
            float weak = (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood);
            a.peckT = rng.range(0.35f, 0.7f) / std::max(weak, 0.2f);
            if (length(fly->p - head) < 0.045f && rng.f() < 0.30f * weak + 0.25f * m.emo[RAGE]) {
                fly->hp -= rng.range(0.2f, 0.5f) * (0.5f + m.trait[VIGOUR]);
                fly->v = normalize(fly->p - head + rng.dir() * 0.01f) * 0.8f;
                fx.play(Snd::Slap, fly->p, 0.35f, 1.9f);
                if (fly->hp <= 0) { fly->state = Fly::Dead, fly->t = 0, fly->prey = -1; feel(a, S_FLY_KILLED, 1); end(1); }
                else if (fly->hp < 0.45f && rng.chance(0.7f)) fly->state = Fly::Feign, fly->t = rng.range(4, 11), fly->prey = -1;
                else fly->state = Fly::Flee, fly->t = rng.range(0.8f, 2), fly->prey = -1;
            }
            break;
        }
        case D_EATFLY: {
            if (w.step > 0) { if (w.t > 2.5f) end(-0.3f); break; }
            vec3 head = f + a.upAxis * 0.056f;
            for (Fly& k : flies)
                if ((k.state == Fly::Dead || k.state == Fly::Feign) && !k.held && length(k.p - head) < 0.08f) {
                    // swallowed in a temper; the body will pay for it as long as it lives
                    fx.play(Snd::Crunch, k.p, 0.5f, 1.5f);
                    k.state = Fly::Dead, k.t = 1e9f;
                    e.ill = sat(e.ill + rng.range(0.25f, 0.5f)), m.phys[IMMUNITY] *= 0.6f;
                    feel(a, S_FLY_EATEN, 1), a.a.chew = 2.5f;
                    act(a, Act::Eat, k.p, 1.3f, 2.2f), next();
                    return;
                }
            end(-0.1f);
            break;
        }
        case D_PICK: {
            Thing* t = thing(now.thing);
            if (w.step > 0) { if (w.t > 1.5f) end(0.8f); break; }
            if (!t || t->held || t->holder >= 0 || t->body < 0 || a.item >= 0) { end(-0.3f); break; }
            vec3 p = phys.bodies[size_t(t->body)].p;
            if (!go(p, now.reach, haste + 0.3f)) break;
            t->holder = e.id, t->side = e.arm[0].usable() && (!e.arm[1].usable() || rng.chance(0.5f)) ? 0 : 1, a.item = t->id;
            fx.play(Snd::Needle, p, 0.5f, 1), talk(a, Topic::Found, 0.45f, fx);
            feel(a, S_GOT_BLADE, 1), m.add(SWAGGER, 0.3f);
            for (auto& q : actors) if (q.get() != &a && !q->e.dead && length(foot(*q) - f) < 0.22f) feel(*q, S_ARMED, 0.5f, e.id, p);
            act(a, Act::Cheer, p, 0.8f, 1.2f), next();
            break;
        }
        case D_THREAT:
            if (w.step == 0) {
                if (!go(at, now.reach, haste)) break;
                talk(a, Topic::Armed, 0.55f, fx, o->e.id);
                act(a, Act::Point, restToWorld(*o, {0, 52, 8}), 1.2f, 1.8f);
                feel(*o, S_ARMED, 0.9f, e.id, s), o->regard = s, o->regardT = 2, o->think = 0.8f, next();
            } else if (w.t > 1.6f) {
                Mind& q = o->e.mind;
                if (worth(o->purse, 3) > 0.2f && q.emo[FEAR] + 0.3f * q.trait[COWARD] > 0.4f) pay(*o, a, worth(o->purse, 3)), end(0.9f);
                else if (q.emo[FEAR] > 0.35f) expel(*o, s), end(0.5f);
                else { m.add(ANGER, 0.3f); end(-0.4f); }
            }
            break;
        case D_WALL: {
            if (w.step == 0) { if (go(now.at, now.reach, haste + 0.2f)) a.peckT = 0.1f, next(); break; }
            vec3 hit = vec3{now.at.x, s.y, now.at.z};
            act(a, Act::Punch, hit, 1.3f, 0.3f);
            a.peckT -= dt;
            if (a.peckT <= 0) {
                a.peckT = rng.range(0.4f, 0.65f);
                float R = m.show(RAGE);
                if (site == PIT) {
                    vec2 uv;
                    vec3 p = hit + vec3{rng.range(-0.02f, 0.02f), rng.range(-0.01f, 0.01f), 0};
                    p.z = -0.625f;
                    if (std::fabs(now.at.z + 0.605f) < 0.02f && fluids.patches[1].at(p, 0.01f, uv)) fluids.stain(1, uv, 0.0075f, 3, {0.02f * R, 0, 0.25f + 0.4f * R, 0.35f}, rng.range(-0.5f, 0.5f));
                    fx.play(Snd::Thud, hit, 0.4f, 0.8f);
                } else fx.play(Snd::GlassKnock, hit, 0.4f, rng.range(1.1f, 1.3f));
                for (Limb& l : e.arm) l.sore = sat(l.sore + 0.06f), l.dried = sat(l.dried + 0.02f);
            }
            if (w.t > 3) m.emo[RAGE] *= 0.6f, m.emo[ANGER] *= 0.8f, m.phys[CORTISOL] *= 0.9f, end(0.3f);
            break;
        }
        case D_BEG:
            if (w.step == 0) { if (rng.chance(0.5f)) talk(a, Topic::Plead, 0.45f, fx); next(); }
            act(a, Act::Beg, hand_.p, 1.0f, 0.3f), a.regard = eye, a.regardT = 0.3f;
            if (w.t > 2.5f || !hand_.there) end(-0.1f);
            break;
        case D_STRIKE:
            if (!hand_.there || length(hand_.p - s) > 0.06f || w.t > 3) { end(0); break; }
            act(a, a.item >= 0 ? Act::Stab : Act::Punch, hand_.p, 1.35f, 0.3f), a.regard = hand_.p, a.regardT = 0.3f;
            a.peckT -= dt;
            if (a.peckT <= 0) {
                a.peckT = rng.range(0.35f, 0.6f);
                if (length(hand_.p - s) < 0.05f) {
                    fx.play(a.item >= 0 ? Snd::Stab : Snd::Slap, hand_.p, 0.4f, 1.3f), fx.haptic(a.item >= 0 ? 0.9f : 0.35f, a.item >= 0 ? 2 : 1);
                    if (++w.step > 4) end(0.6f);
                }
            }
            break;
        case D_BOLT:
            // lets itself fall off the line and is gone
            if (w.step == 0) {
                vec3 d = normalize(vec3{now.at.x - f.x, 0, now.at.z - f.z});
                b.wake(), b.w += cross(vec3{0, 1, 0}, d) * 9.f, b.v += d * 0.22f + vec3{0, 0.12f, 0};
                a.bolted = true, a.place = AT_LOOSE, boltT = rng.range(5, 16);
                talk(a, Topic::Run, 0.7f, fx), feel(a, S_ESCAPED, 0.4f), next();
            } else if (w.t > 0.9f) {
                if (w.step == 1) now.at = refuge(a, eye), now.reach = 0.03f, w.step = 2, w.was = f;
                if (go(now.at, now.reach, 1)) { if (e.hands()) act(a, Act::CoverMouth, f, 1, 3); end(0.8f); }
                else if (w.t > 30) end(0.2f);
            }
            break;
        case D_KNOCK:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) a.peckT = 0, next(); break; }
            act(a, Act::Punch, vec3{now.at.x, s.y, now.at.z}, 0.95f, 0.3f), a.regard = eye, a.regardT = 0.3f;
            a.peckT -= dt;
            if (a.peckT <= 0) a.peckT = rng.range(0.25f, 0.6f), fx.play(Snd::GlassTap, vec3{now.at.x, s.y, now.at.z}, 0.30f, rng.range(1.1f, 1.35f));
            if (w.step == 1 && w.t > 0.8f) talk(a, rng.chance(0.6f) ? Topic::Demand : Topic::Door, 0.45f, fx), w.step = 2;
            if (w.t > 3) end(hand_.there ? 0.4f : -0.1f);
            break;
        default: end(0); break;
    }
}

void Stage::society(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Body& b = phys.bodies[size_t(a.body)];
    a.waitUp = sat(a.waitUp + dt / 90.f);              // the longer in one place, the more it wants a change
    a.think -= dt, a.regardT = std::max(0.f, a.regardT - dt), a.wardT = std::max(0.f, a.wardT - dt);
    if (a.wardT <= 0) a.ward = -1;
    if (a.order.left > 0) a.order.left -= dt;
    if (a.waitT < 0) a.waitT = std::min(0.f, a.waitT + dt);
    Actor* foe = a.foe >= 0 ? find(a.foe) : nullptr;
    if (a.foe >= 0 && (!foe || foe->e.dead || length(foot(*foe) - foot(a)) > 0.12f)) a.foe = -1;
    a.will.tick(dt);
    if (a.held || e.dead) { letGo(a); if (a.will.busy) a.will.drop(); if (e.dead && a.item >= 0) dropItem(a); return; }
    if (a.guide.kind != Guide::None) { guided(a, dt, fx); return; }
    bool asleep = a.will.busy && a.will.nap > 0;
    if (a.air || a.squash > 0 || a.place == AT_PRESS || a.place == AT_GATE || a.place == AT_BOX || (m.phys[AWAKE] < 0.2f && !asleep)) {
        if (a.place == AT_BOX || m.phys[AWAKE] < 0.2f) a.will.drop();
        return;
    }
    // joy makes them bounce, which can end badly
    if (!a.lying && m.emo[JOY] > 0.6f && rng.f() < dt * 1.3f * m.emo[JOY]) b.impulse({0, b.h.y > 0 ? 0.045f * 0.26f : 0.f, 0}, b.p + a.upAxis * 0.004f + rng.dir() * 0.001f);
    // dementia: its own skin looks like a white crumb
    if (e.demented && e.hands() && rng.f() < dt * (0.02f + 0.05f * m.phys[DEMENTIA])) {
        vec3 r{rng.range(-13, 13), e.naked() ? rng.range(20, 40) : 44.f, 8};
        if (e.gouge(r, rng.range(0.8f, 1.5f), true)) { if (a.tile < 0) a.tile = tiles->take(e.id, fx); feel(a, S_ATE_SELF, 0.8f), a.a.chew = 2.2f, fx.play(Snd::Crunch, shoulder(a), 0.25f, 1.4f); }
    }
    // the runaways on the line are steered by the shift itself
    if (a.escapee && site == FACTORY) {
        if (a.order.left > 0 && a.order.act == Act::Crawl) crawl(a, a.order.target, dt, 0.4f, fx);
        return;
    }
    if (a.think <= 0) {
        float gap = rng.range(0.20f, 0.42f) * (1 + 0.8f * m.stiff());
        a.think = gap;
        // something to tell: the strongest thing it remembers about somebody
        if (std::fabs(a.tale.charge) < 0.12f && rng.chance(0.04f)) {
            const Memory& k = m.memory[size_t(rng.below(int(m.memory.size())))];
            if (k.weight > 70 && k.what != S_NONE) a.tale = {k.what, k.who, float(k.valence) * 0.01f, 0};
        }
        if (!asleep || m.arousal() > 0.45f) {
            offers(a, menu_);
            if (a.will.decide(m, menu_, gap, rng)) counts[a.will.now.deed]++, a.will.was = foot(a), a.order.left = 0, a.waitT = 0, a.foe = -1;
        }
    }
    if (a.will.busy) pursue(a, dt, fx);
    else if (a.order.left > 0 && a.order.act == Act::Crawl) crawl(a, a.order.target, dt, 0.4f, fx);
}
