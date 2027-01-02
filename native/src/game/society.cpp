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
int Stage::storeyOf(vec3 p) const {
    if (site != HOME) return 0;
    const int h = houseOf(p);
    return h < 0 ? -1 : plan(h).storey(p.y - (h ? 0.f : shakeP.y));
}
float Stage::way(vec3 a, vec3 b) const {
    float l = flat(b - a);
    if (site == FACTORY && penned({a.x, 0.007f, a.z}) != penned({b.x, 0.007f, b.z})) return 9;     // the rim (measured from the shoulder)
    if (site != HOME) return l;
    if (inPod(a) != inPod(b)) return podGate() && storeyOf(a) < 0 && storeyOf(b) < 0 ? l : 9;
    int s = storeyOf(a), t = storeyOf(b);
    if (s < 0) return t < 0 ? l : 9;                             // the tank stands on legs: nobody climbs back in
    if (t < 0) return cageAt(a).door ? l : 9;                    // over the sill
    if (houseOf(a) != houseOf(b)) return 9;                      // two walls of glass between them
    if (s == t) return l + (plan().room(a) != plan().room(b) ? 0.08f : 0.f);
    return l + 0.30f * float(std::abs(s - t));
}
void Stage::openDoor(bool open, Fx& fx, int h) {
    Cage& c = cages[h];
    if (c.door == open) return;
    c.door = open, c.latched = false, c.seat = 0;
    vec3 at{plan(h).x0, plan(h).h() * 0.5f, plan(h).d / 2};
    if (open) fx.play(Snd::Latch, at, 0.8f, 1.05f);
    else fx.play(Snd::GlassKnock, at, 0.35f, 1.15f), fx.play(Snd::Door, at, 0.12f, 1.7f);
    fx.haptic(0.5f, 1);
    if (open) for (auto& a : actors) feel(*a, S_DOOR_OPEN, houseOf(foot(*a)) == h ? 0.9f : 0.3f, -1, houseOf(foot(*a)) == h ? vec3{foot(*a).x, foot(*a).y + 0.03f, plan(h).d / 2} : at);
}
void Stage::openWindow(bool open, Fx& fx, int h) {
    if (cages[h].window == open) return;
    cages[h].window = open;
    vec3 at{plan(h).x0, plan(h).h(), 0};
    fx.play(Snd::Latch, at, 0.6f, open ? 1.12f : 1), fx.haptic(0.4f, 1);
    if (open) for (auto& a : actors) if (int s = storeyOf(foot(*a)); houseOf(foot(*a)) == h) feel(*a, S_DOOR_OPEN, s == plan(h).floors - 1 ? 0.8f : 0.35f, -1, at);
}
void Stage::cover(bool on, Fx& fx, int h) {
    if (cages[h].cloth == on) return;
    cages[h].cloth = on;
    fx.play(Snd::Cloth, {plan(h).x0, plan(h).h(), 0}, 0.8f, on ? 0.95f : 1.05f), fx.haptic(0.4f, 1);
    if (on) for (auto& a : actors) if (houseOf(foot(*a)) == h) feel(*a, S_COVERED, 0.8f);
}
void Stage::tapGlass(vec3 at, float force, Fx& fx) {
    fx.play(force > 0.6f ? Snd::GlassKnock : Snd::GlassTap, at, 0.35f + 0.5f * force, rng.range(0.94f, 1.06f)), fx.haptic(0.25f + 0.4f * force, 1);
    tell(S_GLASS_TAP, at, 0.30f + 0.25f * force, 0.5f + 0.5f * force);
    for (auto& a : actors)
        if (length(foot(*a) - at) < 0.16f) a->regard = at, a->regardT = a->e.mind.why.pause(0.8f, 2.5f);
}
// Shoving the whole glass house: it is a body on elastic feet (houseShell), its floors and panes go with it (Static::rides), and
// everybody inside is carried by nothing but the friction under their feet.
void Stage::shaking(float dt, Fx& fx) {
    if (houseBody_ < 0) return;
    const vec3 was = shakeV;
    shakeWas2_ = shakeP;
    const Body& h = phys.bodies[size_t(houseBody_)];
    shakeP = h.p - vec3{0, plan().h() * 0.5f, 0}, shakeV = h.v;
    if (len2(shakeP) < 4e-10f) shakeP = {};
    shakeA = approach(shakeA, (shakeV - was) * (1 / std::max(dt, 1e-3f)), 40, dt);
    if (len2(shakeA) < 1e-6f) shakeA = {};
    const float hard = length(vec3{shakeA.x, 0, shakeA.z});
    if (hard > 3.5f) {
        if (why.builds(dt * 9)) fx.play(Snd::Rattle, {rng.range(-0.1f, 0.1f), 0.04f, 0}, sat(hard * 0.03f), rng.range(0.85f, 1.15f));
        fx.haptic(sat(hard * 0.02f), 1);
        for (auto& up : actors) {
            Actor& o = *up;
            if (o.held || o.e.dead || storeyOf(foot(o)) < 0) continue;
            if (o.e.mind.why.builds(dt * 2.2f)) feel(o, S_SHAKE, sat(hard / 16));
            if (o.guide.kind == Guide::Ladder && o.e.mind.why.builds(dt * hard * 0.12f)) letGo(o), feel(o, S_FALL, 0.7f);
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
    else if (t.kind == Thing::Eyeball) b.ball = true, b.h = {0.0036f, 0.0036f, 0.0036f}, b.mass(0.0012f), b.restitution = 0.30f, b.friction = 0.7f, b.angDamp = 2.2f, b.linDamp = 0.5f;
    else if (t.kind == Thing::Putty) b.h = {0.0080f, 0.0055f, 0.0065f}, b.mass(0.004f), b.restitution = 0.08f, b.friction = 0.95f, b.angDamp = 3;
    else if (t.kind == Thing::Gun) b.h = {0.0026f, 0.0110f, 0.0060f}, b.mass(0.004f), b.restitution = 0.2f, b.friction = 0.5f, b.mat = phys::M_WOOD, b.angDamp = 2;
    else if (t.kind == Thing::Chip) b.h = {0.0022f, 0.0008f, 0.0030f}, b.mass(0.0006f), b.restitution = 0.25f, b.friction = 0.5f, b.angDamp = 2;
    else if (t.kind == Thing::Lead) b.h = {0.0007f, 0.0200f, 0.0007f}, b.mass(0.0012f), b.restitution = 0.35f, b.friction = 0.35f, b.angDamp = 2;
    else if (t.kind == Thing::Bale) b.h = {0.0170f, 0.0105f, 0.0115f}, b.mass(0.016f), b.restitution = 0.05f, b.friction = 0.95f, b.angDamp = 3;
    else if (t.kind == Thing::Mikan) b.h = {0.0075f, 0.0036f, 0.0040f}, b.mass(0.002f), b.restitution = 0.10f, b.friction = 0.8f, b.angDamp = 3;
    else b.h = {0.0024f, 0.0215f, 0.0013f}, b.mass(0.004f), b.restitution = 0.25f, b.friction = 0.35f, b.mat = phys::M_METAL, b.angDamp = 2;
    return b;
}
Thing& Stage::put(Thing::Kind k, vec3 at, vec3 vel) {
    Thing t;
    t.kind = k, t.id = (*nextId)++, t.seed = why.range(0, 1);
    Body b = thingBody(t);
    b.p = at, b.v = vel, b.q = axisAngle(why.dir(), t.sharp() ? 1.4f : why.range(0, 3));
    t.body = phys.add(b);
    things.push_back(t);
    return things.back();
}
void Stage::dropItem(Actor& a, vec3 vel) {
    Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
    a.item = -1;
    if (!t) return;
    t->holder = -1;
    if (t->body >= 0) { Body& b = phys.bodies[size_t(t->body)]; b.held = false, b.mask = 1, b.v = phys.bodies[size_t(a.body)].v + vel, b.w = a.e.mind.why.dir() * 5, b.wake(); }
}
void Stage::belongings(float dt) {
    for (Thing& t : things) {
        if (t.body < 0) {                         // just loaded
            Body b = thingBody(t);
            b.p = t.restP, b.q = normalize(t.restQ);
            t.body = phys.add(b);
        }
        Body& b = phys.bodies[size_t(t.body)];
        // through a crack between two floors, where nothing is under it any more: it lies again where it lay, a little further in
        if (t.holder < 0 && !t.held) {
            if (len2(b.v) < 1e-4f) t.restP = b.p;
            else if (b.v.y < -2.5f && phys.cast(b.p, {0, -1, 0}, 40, [](int) { return true; }) < 0) b.p = b.p0 = t.restP + normalize(vec3{-t.restP.x, 0, -t.restP.z}) * 0.05f + vec3{0, 0.015f, 0}, b.v = b.w = {};
        }
        if (t.holder < 0) continue;
        Actor* a = find(t.holder);
        if (a && t.kind == Thing::Bale && a->load == t.id) {              // hugged to the chest with both arms, or dragged by one
            b.mask = 0, b.held = true, b.gravity = 1, b.grip = {}, b.target = restToWorld(*a, {0, 24, 21}), b.targetQ = phys.bodies[size_t(a->body)].q, b.holdForce = 6, b.holdTorque = 0.2f, b.holdRate = 40, b.holdRateQ = 24, b.wake();
            act(*a, Act::Hug, b.p, 1.2f, 0.2f);
            continue;
        }
        if (!a || a->item != t.id) { t.holder = -1, b.held = false, b.mask = 1; continue; }
        if (!a->e.arm[size_t(t.side)].usable()) t.side ^= 1;
        if (!a->e.arm[size_t(t.side)].usable() || a->e.dead || a->e.mind.phys[AWAKE] < 0.15f) { dropItem(*a); continue; }
        // it lies across the palm, the point beyond the thumb; out of use it is slipped between sleeve and back, point down
        const ArmGpu& k = a->arms[t.side];
        const will::Deed d = a->will.busy ? a->will.now.deed : D_REST;
        const bool drawn = a->foe >= 0 || a->e.naked() || a->lying || a->e.sleeve.lost > 16 || (a->order.left > 0 && (a->order.act == Act::Stab || a->order.act == Act::Aim || a->order.act == Act::Reload || a->order.act == Act::Grip))
            || d == D_STAB || d == D_THREAT || d == D_SHOOT || d == D_PATROL || d == D_COMMAND || d == D_SWAT || d == D_TOLL || d == D_HOLD || d == D_CRAFT || d == D_PICK || d == D_STAKE || a->e.mind.emo[RAGE] > 0.55f;
        t.away = clampf(t.away + dt * (drawn ? -6.f : a->order.left <= 0 ? 1.1f : 0.f), 0, 1);
        if (t.away > 0.6f) {
            b.mask = 0, b.held = true, b.gravity = 1, b.grip = {};
            b.target = restToWorld(*a, {t.side ? 7.f : -7.f, 42.f - a->e.sleeve.lost + b.h.y * 330, -9.6f}), b.targetQ = phys.bodies[size_t(a->body)].q * axisAngle({0, 0, 1}, PI + (t.side ? 0.16f : -0.16f)), b.holdForce = 6, b.holdTorque = 0.2f, b.holdRate = 60, b.holdRateQ = 34, b.wake();
            continue;
        }
        b.mask = 0, b.held = true, b.gravity = 1, b.grip = {0, -b.h.y * 0.62f, 0};
        const vec3 thumb = k.hx * k.side;
        vec3 up = normalize(thumb * 0.85f + k.hy * 0.45f + vec3{0, 0.25f, 0});
        if (a->order.left > 0 && a->order.act == Act::Stab) up = normalize(normalize(a->order.target - k.w) + thumb * 0.30f + k.hy * 0.2f);
        if (t.kind == Thing::Gun) up = normalize(k.hy + (a->order.left > 0 && a->order.act == Act::Aim ? normalize(a->order.target - k.w) * 2.f : vec3{}));
        b.target = body::palmCentre(k), b.targetQ = fromTo({0, 1, 0}, up), b.holdForce = 6, b.holdTorque = 0.2f, b.holdRate = 60, b.holdRateQ = 34, b.wake();
    }
    for (Bit& k : bits) if (k.keeper >= 0) {
        const Actor* a = find(k.keeper);
        if (a && !a->e.dead && a->keep.token == k.id && !k.held) continue;
        k.keeper = -1;
        if (k.body >= 0 && !k.held) { Body& b = phys.bodies[size_t(k.body)]; b.held = false, b.mask = 1, b.wake(); }
    }
    for (Loose& l : loose) {
        if (l.keeper < 0 || l.body < 0) continue;
        Body& b = phys.bodies[size_t(l.body)];
        Actor* a = find(l.keeper);
        if (!a || a->relic != l.id || a->e.dead || l.held) {
            if (a && a->relic == l.id && !l.held) a->relic = 0;              // taken by the hand: that it notices itself, see keeping()
            l.keeper = -1;
            if (!l.held) b.held = false;
            b.mask = 1;
            continue;
        }
        // pressed to the chest with both arms while the loss is fresh and whenever it takes it out; otherwise on its back
        const bool out = a->e.hands() && ((a->loss.stage == Loss::Pain && a->loss.t < 25) || (a->order.left > 0 && a->order.act == Act::Cradle));
        b.mask = 0, b.held = true, b.grip = {}, b.target = restToWorld(*a, out ? vec3{0, 30, 17} : vec3{0, 34, -14}), b.targetQ = phys.bodies[size_t(a->body)].q * axisAngle({0, 0, 1}, 0.25f), b.holdForce = 3, b.holdTorque = 0.1f, b.wake();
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
    if (const Thing* t = a.item >= 0 ? const_cast<Stage*>(this)->thing(a.item) : nullptr; t && (t->sharp() || t->kind == Thing::Gun)) s += 0.8f;
    s *= (a.grabT[0] > 0 ? 0.55f : 1.f) * (a.grabT[1] > 0 ? 0.55f : 1.f);
    vec3 f = foot(a);
    for (auto& o : actors)
        if (o.get() != &a && !o->e.dead && ((a.gang >= 0 && o->gang == a.gang) || o->ward == e.id || sworn(*o, e.id, Pact::Help) || sworn(*o, e.id, Pact::Stay)) && len2(foot(*o) - f) < 0.16f * 0.16f) s += 0.18f;
    return s;
}
float Stage::chance(const Actor& a, const Actor& o) const { return 1 / (1 + std::exp(-4.5f * (might(a) - might(o)))); }
bool Stage::talk(Actor& a, Topic t, float force, Fx& fx, int to) {
    if (const Actor* o = to >= 0 ? find(to) : nullptr; o && !decent(a, *o, {Move::Count, 0, -1, t})) return false;
    if (a.speaking > 0.05f || a.e.dead || !hasFloor(a, 1) || !mayTalk(a, t, force)) return false;
    for (const Actor::Spoke& k : a.spoke) if (k.t == t && k.at > 0 && force < 0.8f && lived_ - k.at < 75) return false;      // it has said so already
    say(a, t, force, fx, to);
    return true;
}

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
    if (ph < 0.42f && std::fmod((a.a.actT[0] - dt) * 0.85f, 1.f) >= 0.42f && a.e.mind.why.due(0.35f)) fx.play(Snd::Rub, foot(a), 0.05f + 0.05f * haste, rng.range(1.1f, 1.5f));
}
// True once its arms can reach `goal`. Without legs the only way to get anywhere is to let itself fall and crawl; between
// the storeys there are the ladders, and for those one needs hands.
bool Stage::travel(Actor& a, vec3 goal, float reach, float dt, Fx& fx, float haste) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    vec3 f = foot(a), s = shoulder(a);
    Body& b_ = phys.bodies[size_t(a.body)];
    if (!e.sees()) haste *= 0.35f;                                 // one hand before the other, in the dark
    int my = storeyOf(f), to = storeyOf(goal);
    if (a.fused >= 0 && !a.fuseLead) return flat(goal - s) < reach;       // his legs are not its own at the moment
    const TankPlan& tp = planAt(f);
    bool tank = site == HOME && my >= 0;
    if (tank && to >= 0 && houseOf(goal) != houseOf(f)) { a.will.stuck += dt; return false; }
    int r0 = tank ? tp.room(vec3{s.x, f.y, s.z}) : 0, r1 = tank && to == my ? tp.room(goal) : 0;
    if ((!tank || my == to || to < 0) && r0 == r1 && flat(goal - s) < reach) return faces(a, goal, dt, fx);
    const bool walks = corners(a) > 0 && able(a);
    if (!walks && !e.hands()) {                                   // it knows where it wants to be, and that is all
        if (a.e.mind.why.builds(dt * 0.5f)) feel(a, S_CANT_CLIMB, 0.8f);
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
        if (!e.hands()) {                                         // rungs are for hands
            if (a.e.mind.why.builds(dt * 0.5f)) feel(a, S_CANT_CLIMB, 0.8f);
            a.will.stuck += dt;
            return false;
        }
        via = {tp.ladders[size_t(best)].x, tp.level(my), -tp.d / 2 + 0.034f};
        if (!r0 && flat(via - s) < 0.032f) {
            bool taken = false;
            for (auto& o : actors) taken |= o->guide.kind == Guide::Ladder && o->guide.ladder == best;
            a.waitT += dt;
            if (taken) {
                act(a, Act::Reach, via + vec3{0, 0.05f, 0}, 0.8f, 0.3f);
                if (a.waitT > 2.5f && a.e.mind.why.builds(dt * 0.5f)) talk(a, Topic::Climb, 0.35f + 0.3f * m.emo[ANGER], fx);
                return false;
            }
            a.waitT = 0;
            stopGait(a);
            a.guide = Guide{};
            a.guide.kind = Guide::Ladder, a.guide.ladder = best, a.guide.dir = up ? 1 : -1;
            if (a.e.mind.why.due(0.25f)) talk(a, Topic::Climb, 0.3f, fx);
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
    if (walks) { roam(a, via, haste, dt, fx, a.will.busy ? a.will.now.who : -1); return false; }
    if (!a.lying) {
        a.waitT += dt;
        if (a.waitT < 0.35f || a.air) return false;
        a.waitT = -0.9f;
        vec3 d = via - f;
        d.y = 0;
        if (len2(d) > 1e-6f) {
            Body& b = phys.bodies[size_t(a.body)];
            d = normalize(d);
            if (a.will.stuck > 1) d = rotate(axisAngle({0, 1, 0}, a.e.mind.why.range(-1.6f, 1.6f)), d);        // no room that way
            a.will.stuck += 0.5f;
            float side = std::fabs(dot(d, a.g.r0));                  // over the broad side takes more swing
            b.wake(), b.w += cross(vec3{0, 1, 0}, d) * (11.f + 3 * side), b.v += d * (0.10f + 0.16f * side);
        }
        return false;
    }
    // half through a doorway: straight on, turning can wait
    if (tank && tp.rooms && my == tp.floors - 1)
        if (int rs = tp.room(vec3{s.x, f.y, s.z}), rf = tp.room(f); rs != rf) via = vec3{s.x + (tp.doorway(rs ? rs : rf, rs != 0).x - tp.doorway(rs ? rs : rf, rs == 0).x) * 1.2f, f.y, tp.d / 2 - TankPlan::GAP / 2};
    via = steer(a, via, a.will.busy ? a.will.now.who : -1, dt);
    act(a, Act::Crawl, via, 1.15f, 0.25f);
    crawl(a, via, dt, haste, fx);
    // somebody lies in the way: over it, on the elbows
    if (a.will.stuck > 0.9f && !a.air && a.e.mind.why.builds(dt * 2.5f)) {
        vec3 d = normalize(vec3{via.x - s.x, 0, via.z - s.z} + vec3{1e-5f, 0, 0}), head = f + a.upAxis * 0.070f;
        for (auto& o : actors)
            if (o.get() != &a && o->guide.kind == Guide::None && !o->held && phys::rayBox(vec3{s.x, head.y, s.z}, d, boxOf(*o), nullptr) >= 0 && phys::rayBox(vec3{s.x, head.y, s.z}, d, boxOf(*o), nullptr) < 0.050f) {
                a.guide = Guide{}, a.guide.kind = Guide::Over, a.guide.at = f, a.guide.along = d, a.guide.q = b_.q;
                if (!o->e.dead && o->e.mind.why.due(0.5f)) feel(*o, S_PUSHED, 0.3f, a.e.id, s);
                a.will.stuck = 0.4f;
                break;
            }
    }
    // no headway: a little to one side
    if (length(f - a.will.was) > 0.006f) a.will.was = f, a.will.stuck = std::max(0.f, a.will.stuck - 0.5f);
    else {
        a.will.stuck += dt;
        if (a.will.stuck > 1.6f && a.e.mind.why.builds(dt * 2)) phys.bodies[size_t(a.body)].impulse(normalize(cross(a.upAxis, vec3{0, 1, 0})) * (a.e.mind.why.due(0.5f) ? 0.0016f : -0.0016f) + vec3{0, 0.0012f, 0}, s);
    }
    return false;
}
void Stage::letGo(Actor& a) {
    if (a.guide.kind == Guide::None) return;
    a.guide = Guide{};
    if (a.body < 0 || a.held) return;
    Body& b = phys.bodies[size_t(a.body)];
    b.held = false, b.through = true, b.wake();
    a.gait.daze = std::max(a.gait.daze, 0.05f);
    if (site == HOME && storeyOf(foot(a)) >= 0) {                  // no part of it may stick in the glass when the walls count again
        mat3 r = toMat(b.q);
        vec3 half{std::fabs(r.c[0].x) * b.h.x + std::fabs(r.c[1].x) * b.h.y + std::fabs(r.c[2].x) * b.h.z, 0, std::fabs(r.c[0].z) * b.h.x + std::fabs(r.c[1].z) * b.h.y + std::fabs(r.c[2].z) * b.h.z};
        const TankPlan& tp = planAt(b.p);
        const vec3 by = houseOf(b.p) == 0 ? shakeP : vec3{};
        b.p.x = clampf(b.p.x, by.x + tp.x0 - tp.w / 2 + half.x, by.x + tp.x0 + tp.w / 2 - half.x);
        float z0 = by.z - tp.d / 2 + half.z, z1 = by.z + tp.d / 2 - half.z;
        if (z0 < z1) b.p.z = cageAt(b.p).door ? std::max(b.p.z, z0) : clampf(b.p.z, z0, z1);
        transform(a);
    }
}
void Stage::guided(Actor& a, float dt, Fx& fx) {
    Guide& g = a.guide;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Body& b = phys.bodies[size_t(a.body)];
    if (a.held) { a.guide = Guide{}, b.through = true; return; }
    // without arms nobody gets up a wall alone; hoisted by the one who has come for it, it does
    const Actor* by = a.ledBy >= 0 ? find(a.ledBy) : nullptr;
    const bool hoisted = g.kind == Guide::Scale && by && (g.phase > 0 || flat(foot(*by) - foot(a)) < 0.12f);
    if (e.dead || m.phys[AWAKE] < 0.2f || !((g.kind != Guide::Ladder && g.kind != Guide::Scale) || e.hands() || hoisted)) { b.mask = 1, letGo(a); return; }
    g.t += dt;
    if (g.kind == Guide::Scale || g.kind == Guide::Slip) { scaling(a, dt, fx); return; }
    float weak = (1 - 0.5f * m.stiff()) * (0.4f + 0.6f * e.blood) * (1 - 0.4f * m.phys[FATIGUE]);
    const vec3 sway = g.kind == Guide::Ladder && houseOf(foot(a)) == 0 && site == HOME ? shakeP + shakeV * dt : vec3{};      // the ladder is part of the house
    auto hold = [&](vec3 ft, quat q, float force, float rate, float rateQ) {
        b.held = true, b.through = g.kind == Guide::Ladder, b.grip = {}, b.targetQ = q, b.target = ft + sway + rotate(q, e.centre() * 0.001f), b.holdForce = force, b.holdTorque = 0.035f, b.holdRate = rate, b.holdRateQ = rateQ, b.wake();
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
    const TankPlan& tp = planAt(foot(a));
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
            (k ? o.target2 : o.target) = p + sway;
        }
        a.order = o;                                              // it faces the wall: its left arm is at smaller x
    };
    if (g.phase == 0) {                                           // takes hold and pulls itself upright
        float y = (g.dir > 0 ? bottom : top) + 0.0012f;
        hold({l.x, y, z}, wall, 1.2f, 7, 5);
        rungs(y);
        if (a.upAxis.y > 0.965f && length(foot(a) - sway - vec3{l.x, y, z}) < 0.007f) g.phase = 1, g.y = y, g.stroke = 0, g.t = 0;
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
            if (a.e.mind.why.due(0.18f)) cry(a, Voice::Effort, 0.2f, fx);
            float slip = 0.004f + 0.05f * sq(m.phys[FATIGUE]) + 0.04f * m.phys[TREMOR] + (e.hands() == 1 ? 0.035f : 0.f) + 0.05f * m.stiff();
            if (a.e.mind.why.due(slip)) { letGo(a), b.w += a.e.mind.why.dir() * 2, feel(a, S_FALL, 0.6f), a.will.stuck += 1; return; }
        }
        // somebody lies across the hole or hangs on to its feet
        if (std::fabs(foot(a).y - y) > 0.020f && g.t > 1) { letGo(a), a.will.stuck += 2; return; }
        if (there) g.phase = 2, g.t = 0;
    } else if (g.dir > 0) {                                       // over the edge, turns round and lets itself fall forward
        float u = sat(g.t / 0.75f);
        const bool stands = corners(a) > 0;
        quat q = axisAngle({1, 0, 0}, stands ? 0.f : 0.6f * smooth(0.75f, 1.15f, g.t)) * axisAngle({0, 1, 0}, PI * (1 - smooth(0.15f, 1, u)));
        hold({l.x, top + 0.0025f, lerp(z, -tp.d / 2 + TankPlan::HOLE_D + 0.012f, smooth(0, 0.7f, u))}, q, 1.8f, 16, 12);
        act(a, Act::Brace, foot(a), 1, 0.2f);
        if (stands ? g.t > 0.85f : g.t > 1.2f) { letGo(a); if (!stands) b.w += vec3{2.6f, 0, 0}, b.v += vec3{0, 0, 0.06f}; }
    } else {                                                      // down: lets go and tips backward
        const bool stands = corners(a) > 0;
        hold({l.x, bottom + 0.0012f, z + (stands ? 0.014f * smooth(0, 0.35f, g.t) : 0.004f)}, axisAngle({1, 0, 0}, stands ? 0.f : 0.5f * smooth(0, 0.5f, g.t)) * wall, 1.6f, 16, 12);
        if (g.t > (stands ? 0.4f : 0.55f)) { letGo(a); if (!stands) b.w += vec3{2.2f, 0, 0}; }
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
        const TankPlan& tp = planAt(f);
        if (storeyOf(f) >= 0) {
            for (int k = 0; k < tp.floors; k++)
                for (int c = 0; c < 4; c++) {
                    vec3 p{tp.x0 + (c & 1 ? 1.f : -1.f) * (tp.w / 2 - 0.030f), tp.level(k), c & 2 ? tp.d / 2 - 0.022f : -tp.d / 2 + 0.045f};
                    int r = tp.room(p);
                    if (r && cage.owner[r - 1] != a.e.id) continue;
                    if (feeder.there && k == 0 && c == 1) continue;
                    test(p, r ? 0.35f : 0);
                }
        } else for (vec3 p : {vec3{-0.33f, lo.y, 0.24f}, vec3{0.36f, lo.y, 0.10f}, vec3{0.38f, lo.y, 0.32f}, vec3{-0.10f, lo.y, -0.14f}, vec3{0.12f, lo.y, -0.16f}, vec3{-0.36f, lo.y, -0.10f}}) test(p, p.z < 0 ? 0.2f : 0);
    } else if (site == PIT) {
        for (vec3 p : {vec3{-1.33f, 0, -0.38f}, vec3{-0.93f, 0, -0.46f}, vec3{-1.36f, 0, 0.34f}, vec3{1.50f, 0, -0.05f}, vec3{-1.50f, 0, 0.84f}, vec3{1.50f, 0, 0.84f}, vec3{-0.24f, 0, -0.56f}, vec3{0.26f, 0, -0.56f}, vec3{0.02f, 0, 0.84f}, vec3{-0.70f, 0, -0.10f}, vec3{1.16f, 0, -0.38f}, vec3{0.66f, 0, 0.84f}}) test(p, p.y == 0 && std::fabs(p.x) > 0.9f && p.z < 0.4f ? 0.15f : 0);
    } else {
        for (vec3 p : {vec3{-0.36f, 0, 0.10f}, vec3{-0.55f, 0, 0.08f}, vec3{0.34f, 0, 0.13f}, vec3{0.12f, 0, 0.17f}, vec3{0.54f, 0, 0.17f}, vec3{-0.40f, 0, -0.10f}, vec3{0.33f, 0, -0.06f}}) test(p, 0);
    }
    return best;
}

// Everybody knows, more or less, where one ends up: down the shaft, under the ram, a storey lower, outside.
int Stage::pitfalls(vec3 from, Pitfall* out) const {
    int n = 0;
    if (site == FACTORY) out[n++] = {{-0.232f, 0.018f, -0.004f}, 0.036f};
    else if (site == PIT) out[n++] = {{-0.455f, 0.048f, -0.235f}, 0.056f};
    else if (const int k = storeyOf(from); k >= 0) {
        const TankPlan& tp = planAt(from);
        for (const Ladder& l : tp.ladders) if (l.from == k - 1 && n < 10) out[n++] = {{l.x, tp.level(k), -tp.d / 2 + TankPlan::HOLE_D / 2}, 0.017f};
        if (cageAt(from).door) out[n++] = {{from.x, from.y, tp.d / 2 + 0.040f}, 0.030f};
    }
    return n;
}
vec3 Stage::sorest(const Actor& a) const {
    const Eraser& e = a.e;
    vec3 r{0, 30, 9};
    float top = 0.01f;
    for (const Wound& w : e.wound)
        if (w.on() && w.bleed > top) top = w.bleed, r = vmin(vmax(e.centre() + w.n * (w.d - dot(w.n, e.centre())), e.lo), e.hi);
    for (const Nick& k : e.nick) if (k.r > 0 && k.bleed > top) top = k.bleed, r = k.c;
    for (int i = 0; i < 2; i++) if (e.arm[size_t(i)].bleed * 0.6f > top) top = e.arm[size_t(i)].bleed * 0.6f, r = {i ? -15.f : 15.f, 45, 1};
    return r;
}

// ------------------------------------------------------------------------------------- what the moment offers
// What it thinks of the one it is about, how that has gone before, and how it stands there.
void Stage::weigh(Actor& a, Offer& o) const {
    const Mind& m = a.e.mind;
    o.place = m.spot(), o.how = 0;
    if (a.item >= 0) o.how |= Skill::Armed;
    int eyes = 0, mates = 0;
    for (const Glimpse& g : a.regard_) if (g.who >= 0 && g.who != o.who && !g.dead && g.fresh(lived_) && len2(g.where - shoulder(a)) < sq(0.25f)) {
        const Actor* k = a.gang >= 0 ? find(g.who) : nullptr;
        if (k && k->gang == a.gang) mates++; else if (g.doing != Glimpse::Sleeps && !g.still) eyes++;
    }
    if (mates) o.how |= Skill::Backed;
    if (!eyes && !(hand_.there && length(hand_.p - shoulder(a)) < 0.4f)) o.how |= Skill::Unseen;
    if (o.who >= 0) {
        const Relation* r = m.knows(o.who);
        const Actor* k = find(o.who);
        if (r) o.like = std::min(1.f, r->like + 0.7f * r->bond), o.fear = r->fear;
        // what he has been to it all its life counts when the quarrel, or the favour, is long forgotten (REQUIREMENTS 592)
        if (const float life = m.annals.history(o.who); life != 0) o.like = clampf(o.like + 0.35f * life, -1, 1), o.fear = std::max(o.fear, 0.5f * std::max(-life, 0.f) * (0.3f + 0.7f * m.trait[COWARD]));
        o.strange = strange(a, o.who);
        const float his = k ? might(*k) / std::max(might(a), 0.1f) : 1;
        if (k) o.how |= his > 1.35f ? Skill::Weak : his < 0.75f ? Skill::Strong : 0;
        // angry at that one, or only in its way: some let it out on whoever is there, most readily on somebody weaker
        const float anger = std::max({m.emo[ANGER], m.emo[RAGE], 0.05f}), out_ = sat(0.25f * m.trait[TEMPER] + 0.25f * m.trait[IMPULSE] + 0.50f * m.trait[CRUEL] - 0.60f * m.trait[EMPATHY] - 0.12f);
        o.sore = sat(std::max((r ? r->ire : 0.f) / anger, out_ * (k ? clampf(1.6f - 0.8f * his, 0.2f, 1.2f) : 1.f)));
        o.veto = qualms(a, o.deed, o.who);
    }
    o.past = a.will.skill.expects(o.deed, o.who, o.place, o.how);
    o.word = promised(a, o.deed), o.wish = longs(a, o);
}
// Somebody calls it, or something comes up: is that worth more to it than what it is at?
bool Stage::heeds(Actor& a, Deed d, int who, vec3 at, float word) {
    if (!consent(a, d, who)) return false;
    Offer o;
    o.deed = d, o.who = who, o.at = at, o.value = 0.7f, o.far = way(foot(a), at);
    weigh(a, o), o.word = std::max(o.word, word);
    if (!a.will.made) character(a);
    a.will.wants.look(a.e.mind, a.will.bent), station(a, a.will.wants);
    const float have = a.will.busy ? a.will.pull(a.e.mind, a.will.now) + (Will::idle(a.will.now.deed) ? 0.f : 0.12f) + (a.will.now.meant ? 0.10f : 0.f) : 0.10f;
    return a.will.pull(a.e.mind, o) > have;
}
bool Stage::fancies(Actor& a, Deed d, int with) {
    Offer o;
    o.deed = d, o.who = with, o.at = foot(a), o.value = 0.55f;
    weigh(a, o);
    if (!a.will.made) character(a);
    a.will.wants.look(a.e.mind, a.will.bent), station(a, a.will.wants);
    return a.will.pull(a.e.mind, o) > 0.18f + 0.10f * a.e.mind.trait[STUBBORN];
}
// Is the other one there for that at all? (Not in the hand, not out of sight, and with the dead there is little left to do.)
bool Stage::toBeHad(Deed d, const Actor* o) {
    if (d == D_FEND || d == D_RAID || d == D_SAVE) return true;                // they go by the place
    if (!o || o->hidden || (o->held && d != D_DEFEND)) return false;
    if (!o->e.dead) return true;
    switch (d) {
        case D_BODY: case D_KEEP: case D_DEFEND: case D_MOURN: case D_SKIN: case D_CHECK: case D_HAUL: case D_LOOT: case D_STRIPROB: case D_HUG: return true;
        default: return false;
    }
}
bool Stage::propose(Actor& a, std::vector<Offer>& out, Deed d, vec3 at, float reach, float value, int who, int thg, float odds, float risk) {
    if (a.e.organs.works(anat::O_THOUGHT) < 0.3f) switch (d) {       // without that part of the brain nothing is planned any more
        case D_REST: case D_LOOK: case D_GO: case D_WANDER: case D_FLEE: case D_EAT: case D_SLEEP: case D_SOB: case D_PANT: case D_PEE: case D_HUM: break;
        default: return false;
    }
    // no light: it can only want what it touches, hears or has under its feet, and gropes about without knowing where
    if (!a.e.sees() && d != D_WANDER && d != D_STROLL && d != D_GO && d != D_FLEE && reach < 0.9f && !sensed(a, at, who)) return false;
    const float w = way(shoulder(a), at);
    // whoever cannot move takes what is within reach
    if (w - reach > 0.01f && (w > 5 || (rooted(a)) || (!a.e.hands() && !corners(a)))) return false;
    Offer o;
    o.deed = d, o.at = at, o.reach = reach, o.value = value, o.who = who, o.thing = thg, o.odds = odds, o.risk = risk;
    weigh(a, o);
    if (o.veto > 1.5f) return false;
    o.far = std::max(0.f, w - reach);
    if (who >= 0) {
        // whoever has never met it has a look at it first
        if (const Glimpse* g = a.regards(who); o.strange > 0.6f && (!g || g->sure < 0.30f) && d != D_FLEE && d != D_FIGHT && d != D_RETREAT) return false;
        const Actor* k = find(who);
        if (!toBeHad(d, k)) return false;
        // one does not walk into a conversation with one's fists
        if (k && stanceOf(d) == Stance::Hostile && o.like > -0.6f && k->talking >= 0) return false;
        // they have shaken hands on it, or belong together
        if (k && (stanceOf(d) == Stance::Hostile || d == D_ROB || d == D_TRAP || d == D_STRIPROB || d == D_SHOVE) && bound(a, *k)) return false;
        // words come before blows
        if (k && (d == D_FIGHT || d == D_BULLY || d == D_STAB) && !strikes(a, *k)) {
            if (d != D_FIGHT || lived_ - a.argued < 25) return false;
            o.deed = D_QUARREL, o.reach = std::max(reach, 0.055f), o.value *= 0.6f, o.risk = 0.1f, o.thing = -1;
        }
    }
    out.push_back(o);
    return true;
}
void Stage::offers(Actor& a, std::vector<Offer>& out) {
    out.clear();
    Eraser& e = a.e;
    Mind& m = e.mind;
    const vec3 f = foot(a), s = shoulder(a), head = f + a.upAxis * 0.056f;
    const int hands = e.hands();
    const bool walks = corners(a) > 0;
    const float hd = menaced(a) ? length(hand_.p - s) : 10;         // a hand that does nothing is only a hand
    const bool tank = site == HOME, line = rooted(a);
    Pitfall pit[12];
    const int pits = pitfalls(f, pit);
    const TankPlan& tp = planAt(f);
    Cage& here = cageAt(f);
    const Feeder& dish = feederAt(f);
    const int my = storeyOf(f), room = tank && my >= 0 ? tp.room(vec3{s.x, f.y, s.z}) : 0;
    auto offer = [&](Deed d, vec3 at, float reach, float value, int who = -1, int thg = -1, float odds = 1, float risk = 0) { return propose(a, out, d, at, reach, value, who, thg, odds, risk); };
    offer(D_REST, f, 1, 0);
    // ---- alone with itself
    offer(D_LOOK, f, 1, 0.2f * a.e.mind.why.range(0, 1));
    offer(D_HUM, f, 1, 0), offer(D_SULK, f, 1, 0), offer(D_GLARE, f, 1, 0);
    if (hands) offer(D_GROOM, f, 1, sat(1.5f * std::max(e.dirt, e.mould)));
    if (!line) {
        offer(D_SLEEP, f, 1, 0);
        vec3 p = f;
        float lure = 0;
        if (tank && my >= 0) {
            p = spot(a, 0.05f, 0.35f);
            const int k = std::max(storeyOf(p), 0);
            // upstairs one has a view and fewer neighbours, and a crowded floor drives them away
            int here = 0, there = 0;
            for (auto& o : actors) if (int l = storeyOf(foot(*o)); l == my) here++; else if (l == k) there++;
            if (k != my) lure = sat(0.16f * float(k > my) + 0.045f * float(here - there) + 0.30f * a.waitUp);
            if (int r = tp.room(p); r && cage.owner[r - 1] != e.id) p.x *= 0.45f;
        } else p = spot(a, 0.04f, 0.22f);
        offer(D_WANDER, p, 0.03f, lure);
        offer(D_HIDE, a.bare.hide > 0 && e.naked() ? lonely(a) : refuge(a, eye), 0.03f, e.naked() ? 1.f : 0.25f);
        offer(D_PLOT, f, 1, 0);
    }
    serverOffers(a, out);
    preyOffers(a, out);
    if (site == HOME) { journeyOffers(a, out); if (a.tour.begs && !a.tour.away()) propose(a, out, D_BEGHOME, foot(a), 1, 1.4f); }
    councilOffers(a, out);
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
            }
            // whoever is hungry enough eats the dead, too
            if (hands && !line && d < 0.3f && (o.e.deadDays < 1 || m.hunger > 14) && (e.damage() > 0.02f || m.hunger > 10)) offer(D_SKIN, c, 0.036f, sat(5 * e.damage() + 0.4f * m.emo[CRAVING] + 0.5f * m.starved()), o.e.id);
            // nobody cares to stand beside it
            if (sight < 0.11f && !line) offer(D_FLEE, refuge(a, c), 0.03f, 0.55f * sat(1.4f - sight / 0.11f) * m.emo[FEAR]);
            continue;
        }
        const Glimpse* const g = a.regards(o.e.id);                              // what it has seen of that one; nothing: it does not know that it is there
        if (!g || lived_ - g->at > 90) continue;
        bool near = d < (line ? 0.075f : 0.32f) && sight < 0.33f && lived_ - g->at < 6;
        bool after = o.will.busy && o.will.now.who == e.id && (o.will.now.deed == D_FIGHT || o.will.now.deed == D_BULLY || o.will.now.deed == D_SKIN || o.will.now.deed == D_ROB || o.will.now.deed == D_STAB || o.will.now.deed == D_GRAPPLE || o.will.now.deed == D_THREAT || (o.will.now.deed == D_TRAP && o.will.step > 0));
        if (after && sight < 0.16f) attacker = &o;
        float hate = std::max(-like, 0.f);
        if (!near) {
            // a grudge is worth a long way, a friend sometimes too
            if (!line && d < 1.2f && hate > 0.45f && hands) offer(D_FIGHT, c, 0.034f, 0.1f, o.e.id, -1, chance(a, o), 0.5f);
            if (!line && d < 1.2f && known >= 0.12f && (like > 0.35f || (like > -0.2f && urgeToTell(a, o) > 0.45f)) && mayTalkTo(a, o, -1)) offer(D_CHAT, c, 0.085f, std::max(urgeToTell(a, o), 0.22f + 0.28f * m.trait[TALKATIVE] + 0.20f * std::max(like, 0.f)), o.e.id);
            continue;
        }
        float odds = chance(a, o);
        // ---- those who are hurt, and those the hand is reaching for
        const float hv = menaced(a) ? length(hand_.p - c) : 10;
        if (hands && (g->wound > 0.12f || g->still || g->hurt > 0.6f)) offer(D_NURSE, c, 0.041f, sat(0.65f * g->wound + 0.45f * g->hurt + (g->still ? 0.35f : 0.f)), o.e.id);
        if (hands && !line && o.lying && hd < 0.5f && (g->still || g->hurt > 0.5f || o.e.hands() == 0)) offer(D_DRAG, c, 0.042f, sat(1.3f - hv / 0.35f), o.e.id);
        if (hands && hv < 0.20f && hd < 0.4f && (!line || d < 0.055f)) {
            vec3 q = c + normalize(vec3{hand_.p.x - c.x, 0, hand_.p.z - c.z} + vec3{0, 0, 1e-4f}) * 0.036f;
            q.y = p.y;
            offer(D_SHIELD, line ? f : q, line ? 1.f : 0.014f, sat(1.3f - hv / 0.20f), o.e.id);
        }
        if (hands && hd < 0.28f && d < 0.13f) offer(D_OFFER, c, 0.043f, sat(1.3f - hd / 0.24f), o.e.id);
        if (hands && !o.air && o.guide.kind == Guide::None) {
            float best = 0;
            int which = -1;
            for (int k = 0; k < pits; k++) {
                const float g = flat(pit[k].at - p), far = pit[k].r + (tank ? 0.055f : 0.115f);
                if (g > 0.02f && g < far && 1.25f - g / far > best) best = 1.25f - g / far, which = k;
            }
            // unnoticed, from behind, at the right spot: planned rather than fought
            if (which >= 0) offer(D_TRAP, line ? f : c, line ? 1.f : 0.044f, sat(best), o.e.id, 200 + which, sat(odds + 0.22f), 0.30f);
        }
        bool calm = !o.will.busy || (o.will.now.deed != D_SLEEP && o.will.now.deed != D_FIGHT && o.will.now.deed != D_FLEE);
        if (calm && mayTalkTo(a, o, -1)) {
            if (known < 0.12f) offer(D_GREET, c, 0.10f, 0.5f - 3.5f * std::max(g->plight() - 0.25f, 0.f), o.e.id);          // "good day" to somebody in tears?
            if (known >= 0.12f) offer(D_CHAT, c, 0.085f, std::max(urgeToTell(a, o), 0.22f + 0.28f * m.trait[TALKATIVE] + 0.20f * std::max(like, 0.f)), o.e.id);          // one does not chat with somebody one has not even said hello to
            if (std::fabs(a.tale.charge) > 0.15f && a.tale.about >= 0 && a.tale.about != o.e.id && a.tale.hops < 6) offer(D_RUMOUR, c, 0.075f, sat(std::fabs(a.tale.charge)), o.e.id);
        }
        if (a.speaking <= 0) {
            if (like < 0.25f) offer(D_INSULT, f, 1, 0, o.e.id);
            const bool known = (o.e.naked() || o.e.mind.shamed > 0) && knowing(a, says::News::Shame, o.e.id) > 0;          // it was naked, and everybody knows
            float butt = o.e.naked() ? 0.9f : known ? 0.65f : o.e.hands() == 0 ? 0.7f : g->sad > 0.5f ? 0.55f : o.lying && !a.lying ? 0.5f : 0.05f;
            if (like < 0.3f) offer(D_MOCK, f, 1, butt, o.e.id);
        }
        if (hands) {
            bool mine = room && cage.owner[room - 1] == e.id;                     // an intruder
            bool rival = tank && ((mine && tp.room(p) == room) || (here.hoarder == e.id && length(p - dish.at) < 0.09f)) && !welcome(o, a);
            if (!o.lying) offer(D_SHOVE, c, 0.040f, rival ? 0.7f : line ? 0.25f : 0.1f, o.e.id, -1, odds, 0.15f);
            offer(D_FIGHT, c, 0.034f, after ? 0.75f : rival ? 0.8f : 0, o.e.id, -1, odds, 0.4f);
            if (!line) {
                bool ours = false;
                for (auto& k : actors) ours |= k->will.busy && k->will.now.who == o.e.id && (k->will.now.deed == D_FIGHT || k->will.now.deed == D_BULLY) && k.get() != &a && ((a.gang >= 0 && k->gang == a.gang) || (m.knows(k->e.id) && m.knows(k->e.id)->like > 0.2f));
                if (odds > 0.55f || ours) offer(D_BULLY, c, 0.034f, ours ? 0.9f : 0.5f * (odds - 0.5f) + 0.25f * hate + ((o.e.naked() || o.e.mind.shamed > 0) && knowing(a, says::News::Shame, o.e.id) > 0 ? 0.40f : 0.f), o.e.id, -1, odds, 0.25f);
                bool helpless = o.lying && (o.e.hands() == 0 || g->still || g->weak > 0.5f || g->hurt > 0.6f || odds > 0.85f);
                // hungry enough, it does not wait until somebody lies there: asleep or weaker will do
                if (m.hunger > 12 && (o.will.nap > 0 || odds > 0.6f)) helpless = true;
                if (helpless && (site == PIT || e.damage() > 0.03f || m.need[N_FOOD] > 0.6f)) offer(D_SKIN, c, 0.036f, sat(5 * e.damage() + 0.5f * m.need[N_FOOD] + (e.old() ? 0.3f : 0.f)), o.e.id, -1, odds, 0.3f);
                if (worth(o.purse, 3) > 0.25f) offer(D_ROB, c, 0.036f, sat(0.4f * worth(o.purse, 3)), o.e.id, -1, odds, 0.35f);
                if (o.lying && o.guide.kind == Guide::None && o.will.nap <= 0) offer(D_HELP, c, 0.045f, sat(0.5f * std::max({g->sad, g->afraid, g->hurt, g->weak}) + 0.3f), o.e.id, -1, a.lying ? 0.5f : 1.f);
                if (g->sad > 0.4f) offer(D_COMFORT, c, 0.040f, g->sad, o.e.id);
                if (worth(a.purse, 3) > 0.3f && g->hungry > 0.25f) offer(D_SHARE, c, 0.05f, sat(0.3f + g->hungry), o.e.id);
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
    if (a.speaking <= 1)
        for (const Crumbs& k : crumbs)
            if (k.ml > 0.02f && (k.owner < 0 || k.owner == e.id) && length(k.p - s) < (k.food || k.black ? 0.45f : 0.7f)) offer(D_EAT, k.p, 0.042f, k.food ? 0.65f : k.black ? 0.65f : 1.f);
    if (tank && dish.there && my >= 0 && dish.white && *dish.white + *dish.black > 0.4f) {
        offer(D_SEEK, dish.at + vec3{-0.004f, 0, 0.012f}, 0.040f, 0.4f);
        if (hands && (here.hoarder < 0 || here.hoarder == e.id)) offer(D_HOARD, dish.at + vec3{-0.012f, 0, 0.022f}, 0.045f, 0);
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
        if (t.sharp() || t.kind == Thing::Gun) { if (hands && a.item < 0) offer(D_PICK, p, 0.036f, t.kind == Thing::Gun ? 1.f : 0.8f, -1, t.id); }
        else if (hands && (t.kind == Thing::Ball || t.kind == Thing::Block)) offer(D_PLAY, p, 0.036f, t.kind == Thing::Ball ? 0.35f : 0.2f, -1, t.id);
    }
    // ---- out of here
    if (tank && my >= 0) {
        if (here.door) {
            // who is fond of the hand has nothing to run from; at most it goes for a look round, and comes back
            const float fond = std::max(0.f, m.trust) + 0.5f * m.belief[B_HAND_KIND] - 0.6f * m.belief[B_HAND_CRUEL];
            offer(D_ESCAPE, {f.x, f.y, tp.d / 2 + 0.05f}, 0.012f, 0.75f - 1.1f * sat(fond) + 0.25f * m.trait[CURIOUS] * float(a.outT <= 0));
            if (flat(vec3{0, 0, tp.d / 2 - f.z}) > 0.05f) offer(D_WANDER, {f.x, f.y, tp.d / 2 - 0.022f}, 0.03f, 0.4f);
        } else if (hands) offer(D_KNOCK, {f.x, f.y, tp.d / 2 - 0.004f}, 0.030f, 0);
    } else if (site == PIT && hands) {
        offer(D_ESCAPE, a.e.mind.why.due(0.5f) ? vec3{0, 0, -0.585f} : vec3{0.47f, 0, -0.30f}, 0.05f, 0.1f, -1, -1, 0.15f);
        vec3 w = 1.60f - std::fabs(f.x) < f.z + 0.625f ? vec3{sgn(f.x) * 1.577f, f.y, f.z} : vec3{f.x, f.y, -0.605f};
        offer(D_LICK, w, 0.030f, 0), offer(D_WALL, w, 0.034f, 0);
        vec2 uv;
        if (fluids.patches[0].at(f, 0.05f, uv)) offer(D_SCRUB, f, 1, fluids.patches[0].soiled(uv));
    } else if (tank && my < 0 && !inPod(f)) offer(D_ESCAPE, refuge(a, eye), 0.03f, 0.4f);
    if (tank && hands && my >= 0 && !here.door) offer(D_WALL, {f.x, f.y, f.z > 0 ? tp.d / 2 : -tp.d / 2}, 0.034f, 0);
    // ---- the inspector
    if (hands && hd < 0.20f) offer(D_BEG, f, 1, sat(1.2f - hd / 0.2f));
    if (hands && hd < 0.045f) offer(D_STRIKE, f, 1, 0.5f);
    if (!line && hd < 0.22f) offer(D_FLEE, refuge(a, hand_.p), 0.03f, 0.55f * sat(1.3f - hd / 0.22f));
    if (menaceR > 0) if (const float md = flat(menace - f); md < menaceR) offer(D_FLEE, refuge(a, menace), 0.03f, 1.1f * sat(1.4f - md / menaceR));
    // one bolting unsettles the rest, but they do not all go at once
    if (line && (a.place == AT_BELT || a.place == AT_TABLE) && (hands || walks) && !a.pinned && boltT <= 0 && std::count_if(actors.begin(), actors.end(), [](auto& o) { return o->bolted && o->place == AT_LOOSE; }) < 5) {
        // over the edge of the belt, or off the turntable
        vec3 side = a.place == AT_BELT ? vec3{-0.6f, 0, 0.8f} : normalize(vec3{f.x * 0.2f - 0.25f, 0, 0.45f});
        Offer o;
        o.deed = D_BOLT, o.at = f + side * 0.1f, o.reach = 0.03f;
        o.value = (a.place == AT_BELT ? 0.3f : hd < 0.14f ? -0.35f : -0.16f) + 0.30f * outage;     // nobody runs under the very hand
        out.push_back(o);
    }
    // ---- vermin
    if (hands)
        for (const Fly& k : flies) {
            float d = length(k.p - head);
            if (k.held || d > 0.075f) continue;
            if (k.state != Fly::Dead && k.state != Fly::Feign) offer(D_SWAT, f, 1, sat(1.2f - d / 0.07f));
            else if (site != FACTORY) offer(D_EATFLY, f, 1, a.lore & L_FLYCURE && (e.ill > 0.12f || e.health.sickness() > 0.15f || m.painTotal() > 0.35f) ? 0.7f : 0.f);
        }
    (void)attacker;
    prospects(a, out);
}

// ------------------------------------------------------------------------------------------------------ blows
bool Stage::beaten(const Actor& a) const {
    const Mind& m = a.e.mind;
    float s = 0.60f * m.painTotal() + 0.45f * m.emo[FEAR] + 0.35f * m.emo[PANIC] + 1.6f * (1 - a.e.blood) + 0.35f * m.emo[DESPAIR] + (a.lying ? 0.12f : 0.f) + (a.e.hands() ? 0.f : 0.3f);
    return s - 0.40f * m.emo[RAGE] - 0.25f * m.trait[STUBBORN] - 0.20f * m.trait[DOMINANT] > 0.42f;
}
// How a blow is dealt depends on who deals it, how the other one stands and what is left to hit with. Each has its wind-up,
// the instant in which it lands, and what it does to the body it lands on; and the one who gets it may see it coming.
static constexpr float SPAN[int(Swing::Count)] = {0.26f, 0.38f, 0.40f, 0.42f, 0.48f, 0.38f, 0.32f, 0.34f, 0.44f, 0.50f, 0.52f, 0.30f, 0.60f, 0.62f, 0.34f, 1.1f};
static constexpr float FORCE[int(Swing::Count)] = {0.60f, 1.15f, 1.10f, 1.20f, 1.25f, 1.00f, 0.45f, 0.60f, 1.15f, 1.10f, 1.35f, 0.95f, 1.30f, 1.50f, 0.70f, 0.50f};
static Swing choose(const Actor& a, const Actor& foe, float gap, Rng& r) {
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    float w[int(Swing::Count)] = {};
    auto put = [&](Swing k, float v) { w[int(k)] = v; };
    if (a.lying) put(Swing::Jab, 1), put(Swing::Slap, 0.8f), put(Swing::Elbow, 0.9f), put(Swing::Hammer, 0.4f);
    else if (foe.lying) put(Swing::Stomp, 1.1f), put(Swing::Pummel, 1.1f), put(Swing::Hammer, 0.6f), put(Swing::Throttle, 0.25f + 0.8f * T(CRUEL)), put(Swing::BodyBlow, 0.3f);
    else {
        const float power = T(DOMINANT) + T(VIGOUR), soft = T(COWARD) + 0.4f;
        put(Swing::Jab, 0.9f), put(Swing::Cross, 0.35f + 0.5f * power), put(Swing::Hook, 0.35f + 0.5f * power), put(Swing::Uppercut, 0.15f + 0.4f * power + 0.3f * T(AGILE));
        put(Swing::BodyBlow, 0.6f), put(Swing::Slap, 0.2f + 0.7f * soft + 0.4f * T(HUMOUR) + 0.5f * m.emo[CONTEMPT]), put(Swing::Backhand, 0.2f + 0.7f * m.emo[CONTEMPT] + 0.3f * T(DOMINANT));
        put(Swing::Headbutt, 0.2f + 0.5f * T(BRAVADO) + 0.4f * T(STUBBORN)), put(Swing::Charge, 0.25f + 0.5f * T(IMPULSE)), put(Swing::DoubleFist, 0.15f + 0.5f * (1 - T(FOCUS)));
        put(Swing::Hammer, 0.2f + 0.4f * (1 - T(FOCUS))), put(Swing::Elbow, 0.25f + 0.5f * T(CRUEL)), put(Swing::Spin, 0.05f + 0.45f * T(AGILE) * T(BRAVADO)), put(Swing::Throttle, 0.05f + 0.5f * T(CRUEL) * m.emo[RAGE]);
        if (gap > 0.036f) for (Swing k : {Swing::Hook, Swing::Uppercut, Swing::Elbow, Swing::Headbutt, Swing::BodyBlow, Swing::Throttle}) w[int(k)] *= 0.25f;
        if (gap > 0.036f) w[int(Swing::Charge)] *= 2.6f;
    }
    if (a.e.hands() < 2) for (int k = 0; k < int(Swing::Count); k++) if (twoHanded(Swing(k)) && Swing(k) != Swing::Headbutt && Swing(k) != Swing::Charge && Swing(k) != Swing::Stomp) w[k] = 0;
    if (!a.lying && !foe.lying && a.upAxis.y < 0.8f) w[int(Swing::Spin)] = w[int(Swing::Charge)] = 0;
    w[int(a.blow.kind)] *= 0.25f;
    float all = 0;
    for (float v : w) all += v;
    float x = r.f() * all;
    for (int k = 0; k < int(Swing::Count); k++) if ((x -= w[k]) <= 0 && w[k] > 0) return Swing(k);
    return Swing::Jab;
}
bool Stage::strikes(Actor& a, Actor& foe, float dt, bool blade, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    // the nearest part of it
    vec3 s = shoulder(a), at;
    auto nearest = [&](std::initializer_list<vec3> l) {
        float best = 1e9f;
        for (vec3 k : l) {
            const vec3 w = restToWorld(foe, k);
            const float d = length(w - s) - (k.y > 50 ? 0.004f : 0.f);
            if (d < best) best = d, at = w;
        }
    };
    a.foe = foe.e.id;
    const float weak = (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood) * (1 - 0.3f * m.phys[FATIGUE]);
    if (blade) {
        // stuck in the body: it has to be worked out again
        if (a.lodged > 0) {
            a.lodged -= dt * clampf(weak, 0.3f, 1.2f);
            at = restToWorld(foe, a.lodgedAt);
            act(a, Act::Stab, at, 1.5f, 0.2f);
            Body &p = phys.bodies[size_t(a.body)], &q = phys.bodies[size_t(foe.body)];
            const vec3 d = normalize(vec3{s.x - at.x, 0, s.z - at.z} + vec3{1e-5f, 0, 0});
            const float jerk = std::max(0.f, std::sin(time * 17 + float(e.id))) * 1.3f;
            p.wake(), q.wake(), p.v += d * (0.9f * jerk * dt), q.v += d * (0.7f * jerk * dt), q.w += cross(vec3{0, 1, 0}, d) * (6 * jerk * dt);
            if (a.e.mind.why.builds(dt * 5)) feel(foe, S_WOUND_THROB, 0.9f, e.id, at, P_CHEST), foe.a.reel = std::max(foe.a.reel, 0.6f), fx.play(Snd::Squish, at, 0.30f, rng.range(1.0f, 1.5f));
            if (a.lodged <= 0) {
                const vec3 out = normalize(at - boxOf(foe).c + vec3{0, 0.004f, 0});
                fluids.spray(at, out + vec3{0, 0.35f, 0}, 1.3f, 0.45f, 90, 0.0012f, 0, foe.e.id);
                fx.play(Snd::Squish, at, 0.6f, 0.8f), fx.play(Snd::Swish, at, 0.25f, 1.3f);
                for (Hole& h : foe.e.hole) if (length(h.at - a.lodgedAt) < 6) h.bleed = 1;
                for (Nick& k : foe.e.nick) if (k.r > 0 && length(k.c - a.lodgedAt) < 6) k.bleed = 1;
                if (!foe.e.dead) cry(foe, Voice::Scream, 1, fx);
                knock(foe, out * -0.002f, at, 0.3f), a.peckT = a.e.mind.why.pause(0.45f, 0.9f);
            }
            return false;
        }
        nearest({{0, 56, 8}, {0, 56, -8}, {14, 52, 0}, {-14, 52, 0}, {0, 30, 8}, {0, 30, -8}});
        act(a, Act::Stab, at, 1.35f, 0.25f);
        a.peckT -= dt;
        if (a.peckT > 0) return false;
        a.peckT = a.e.mind.why.pause(0.42f, 0.75f) / std::max(weak, 0.2f);
        if (length(at - s) > 0.046f) return false;
        m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.010f);
        foe.think = std::min(foe.think, 0.12f), foe.struckBy = e.id, foe.struckT = 3;
        if (foe.guide.kind != Guide::None && a.e.mind.why.due(0.5f)) letGo(foe);
        stab(a, foe, fx);
        return true;
    }
    Actor::Blow& w = a.blow;
    if (!w.on) {
        nearest({{0, 56, 8}, {0, 56, -8}, {14, 52, 0}, {-14, 52, 0}});
        // guard up, circling, until the next one
        if (e.hands()) act(a, Act::Fists, at, 1.2f, 0.25f), a.order.lean = {0.10f, 0.05f * std::sin(time * 3 + float(e.id)), 0};
        if ((a.peckT -= dt) > 0) return false;
        const float gap = length(at - s);
        if (gap > 0.060f) return false;
        w.kind = choose(a, foe, gap, rng), w.t = 0, w.on = true, w.done = false;
        w.span = SPAN[int(w.kind)] / clampf(0.55f + 0.5f * weak + 0.2f * m.emo[RAGE], 0.5f, 1.35f);
        w.arm = !e.arm[0].usable() ? -1 : !e.arm[1].usable() ? 1 : -w.arm;
        if (a.e.mind.why.due(0.30f + 0.3f * m.trait[LOUD]) && a.speaking <= 0) cry(a, Voice::Effort, 0.45f + 0.2f * m.emo[RAGE], fx);
    }
    w.t += dt;
    const float u = std::min(w.t / w.span, 1.f);
    const Swing k = w.kind;
    const bool low = k == Swing::BodyBlow || k == Swing::Uppercut || k == Swing::Charge;
    if (low) nearest({{0, 34, 8}, {0, 34, -8}, {13, 34, 0}, {-13, 34, 0}});
    else nearest({{0, 56, 8}, {0, 56, -8}, {14, 54, 0}, {-14, 54, 0}});
    if (foe.lying) at = lerp(at, boxOf(foe).c, 0.4f);
    act(a, Act::Blow, at, 1.45f, 0.2f);
    a.order.ph = u, a.order.style = k, a.order.arm = w.arm;
    // the whole body goes into it: back, then through
    const float back = smooth(0, 0.24f, u) * (1 - smooth(0.24f, CONTACT, u)), thru = smooth(0.24f, CONTACT, u) * (1 - smooth(0.55f, 1, u)), side = float(w.arm);
    switch (k) {
        case Swing::Hook: case Swing::Slap: case Swing::Elbow: a.order.lean = {0.12f * thru, 0.08f * side * back, side * (0.45f * back - 0.55f * thru)}; break;
        case Swing::Backhand: a.order.lean = {0.08f * thru, 0, -side * (0.40f * back - 0.50f * thru)}; break;
        case Swing::Uppercut: a.order.lean = {0.30f * back - 0.16f * thru, 0.10f * side * back, -side * 0.25f * thru}; break;
        case Swing::Hammer: case Swing::DoubleFist: case Swing::Pummel: a.order.lean = {-0.26f * back + 0.42f * thru, 0, 0}; break;
        case Swing::Headbutt: a.order.lean = {-0.35f * back + 0.60f * thru, 0, 0}; break;
        case Swing::Charge: a.order.lean = {0.35f * back + 0.45f * thru, 0, side * 0.2f * thru}; break;
        case Swing::Stomp: a.order.lean = {-0.18f * back + 0.20f * thru, 0, 0}; break;
        case Swing::Throttle: a.order.lean = {0.28f, 0.10f * std::sin(time * 23), 0}; break;
        default: a.order.lean = {-0.14f * back + 0.26f * thru, 0, side * (0.22f * back - 0.30f * thru)};
    }
    Body& b = phys.bodies[size_t(a.body)];
    const vec3 d = at - s, dir = normalize(vec3{d.x, 0.002f, d.z} + vec3{1e-5f, 0, 0});
    if (!w.done && u >= CONTACT - 0.12f && u - dt / w.span < CONTACT - 0.12f && !a.lying && !a.air) {
        if (k == Swing::Charge) b.wake(), kick(a, dir * 0.45f);
        else if (k == Swing::Spin) b.wake(), b.w.y = 14 * side;
        else if (k == Swing::Stomp) b.wake(), kick(a, dir * 0.10f + vec3{0, 0.55f, 0});
        else if (k == Swing::Cross || k == Swing::DoubleFist) b.wake(), kick(a, dir * 0.12f);
    }
    // hands round its neck: it lasts as long as it lasts
    if (k == Swing::Throttle && u > 0.25f && u < 0.9f && length(d) < 0.050f && a.e.mind.why.builds(dt * 6)) {
        feel(foe, S_SQUEEZE, 0.55f, e.id, s, P_FACE), foe.e.mind.phys[BREATH] = sat(foe.e.mind.phys[BREATH] + 0.12f), foe.a.gore = std::max(foe.a.gore, 0.2f);
        if (foe.e.hands()) act(foe, Act::ClutchThroat, s, 1.4f, 0.5f);
    }
    bool landed = false;
    if (!w.done && u >= CONTACT) {
        w.done = true;
        m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.008f * FORCE[int(k)]);
        const Mind& q = foe.e.mind;
        const bool sees = !foe.lying && !foe.air && q.phys[AWAKE] > 0.5f && q.stiff() < 0.4f && foe.gait.kind == Gait::None && corners(foe) == 2;
        if (length(d) > 0.050f || (sees && a.e.mind.why.due(0.05f + 0.32f * q.trait[AGILE] * vim(foe) + (foe.foe == e.id ? 0.08f : -0.04f)))) {
            // past it: the one who missed is carried on by its own swing
            fx.play(Snd::Swish, at, 0.30f, rng.range(1.0f, 1.4f));
            if (length(d) <= 0.050f) knock(foe, normalize(cross(vec3{0, 1, 0}, dir)) * (a.e.mind.why.due(0.5f) ? 0.004f : -0.004f) - dir * -0.002f, foot(foe) + vec3{0, 0.02f, 0}, 0);
            knock(a, dir * 0.0032f * FORCE[int(k)], s, 0.12f);
            if (a.e.mind.why.due(0.25f) && foe.speaking <= 0 && q.trait[BRAVADO] > 0.55f) cry(foe, Voice::Taunt, 0.35f, fx);
        } else {
            const bool guard = foe.order.left > 0 && (foe.order.act == Act::Fists || foe.order.act == Act::Shield || foe.order.act == Act::ArmOverBrow || foe.order.act == Act::PalmsOut) && foe.e.hands() && a.e.mind.why.due(0.55f);
            const float p = (0.35f + 0.65f * m.trait[VIGOUR]) * weak * FORCE[int(k)] * (1 + 0.35f * m.emo[RAGE]);
            // now and then everything goes into one blow: then one of the two goes down, sometimes the one who struck
            const bool full = !guard && a.e.mind.why.due(0.10f + 0.24f * m.emo[RAGE] + 0.10f * m.trait[IMPULSE]);
            const float hit = p * (guard ? 0.4f : full ? a.e.mind.why.size(1.35f, 1.9f) : a.e.mind.why.size(0.7f, 1.1f));
            const vec3 r = worldToRest(foe, at), across = normalize(cross(vec3{0, 1, 0}, dir)) * -side;
            vec3 push = dir * 0.0098f + vec3{0, 0.0012f, 0};
            switch (k) {
                case Swing::Hook: case Swing::Slap: case Swing::Elbow: push = dir * 0.0045f + across * 0.0085f; break;
                case Swing::Backhand: case Swing::Spin: push = dir * 0.0045f - across * 0.0090f; break;
                case Swing::Uppercut: push = dir * 0.0050f + vec3{0, 0.0080f, 0}; break;
                case Swing::Hammer: case Swing::Stomp: case Swing::Pummel: push = dir * 0.0030f - vec3{0, 0.0070f, 0}; break;
                case Swing::Charge: push = dir * 0.0150f; break;
                case Swing::DoubleFist: push = dir * 0.0085f - vec3{0, 0.0030f, 0}; break;
                case Swing::Throttle: push = dir * 0.0020f; break;
                default: break;
            }
            foe.think = std::min(foe.think, 0.12f), foe.struckBy = e.id, foe.struckT = 3;
            if (foe.guide.kind != Guide::None && a.e.mind.why.due(0.5f)) letGo(foe);
            feel(foe, S_PUNCHED, sat(0.30f + 0.5f * hit), e.id, s, low ? P_BELLY : r.y > 44 ? P_FACE : P_CHEST);
            knock(foe, push * hit, at, guard ? 0.08f : 0.25f + 0.5f * hit);
            knock(a, dir * (-0.0040f * hit), s, full ? 0.4f : 0.08f);
            hurt(foe, {a.e.mind.why.range(-6, 6) + clampf(r.x, -8, 8), r.y, r.z}, (guard ? 0.08f : 0.20f) + 0.5f * hit * a.e.mind.why.range(0.4f, 1), fx);
            if (k == Swing::BodyBlow && hit > 0.6f) foe.e.inner = sat(foe.e.inner + 0.15f), foe.a.reel = std::max(foe.a.reel, 0.7f);
            if (k == Swing::Headbutt && hit > 0.7f) feel(a, S_IMPACT, 0.30f, e.id, at, P_HEAD);
            if (!guard && foe.e.hands() && !foe.e.mind.ordeal.rules() && a.e.mind.why.due(0.35f)) act(foe, low ? Act::GripBelly : Act::CoverEye, at, 1.25f, 0.45f);
            for (Limb& l : e.arm) l.sore = sat(l.sore + 0.04f), l.blood = sat(l.blood + (foe.e.bleeding() > 0 || foe.e.bruise > 0.4f ? 0.05f : 0.f));
            fx.play(guard ? Snd::Knock : k == Swing::Slap || k == Swing::Backhand ? Snd::Slap : k == Swing::Stomp || k == Swing::Charge ? Snd::Thud : rng.chance(0.3f) ? Snd::Slap : Snd::Punch, at, 0.32f + 0.32f * std::min(p, 1.4f), rng.range(0.9f, 1.25f) * (hit > 1 ? 0.85f : 1.f));
            landed = true;
        }
    }
    if (u >= 1) {
        w.on = false, a.order.lean = {};
        a.peckT = (w.kind == Swing::Jab || w.kind == Swing::Pummel ? a.e.mind.why.range(0.03f, 0.14f) : a.e.mind.why.range(0.08f, 0.40f)) / std::max(weak, 0.25f);
        // steps back to take a run at it again
        if (!a.lying && !foe.lying && corners(a) == 2 && a.gait.kind == Gait::None && a.e.mind.why.due(0.14f + 0.12f * m.trait[AGILE]) && open(a, dir * -1.f, 0.05f)) leap(a, foot(a) - dir * 0.035f, 0.7f, 0.5f), a.peckT += 0.2f;
    }
    return landed;
}
void Stage::stab(Actor& a, Actor& v, Fx& fx) {
    Thing* t = thing(a.item);
    if (!t) return;
    bool blade = t->kind == Thing::Blade;
    vec3 r = worldToRest(v, a.order.target);
    r = vmin(vmax(r, v.e.lo), v.e.hi);
    const vec3 from = worldToRest(v, shoulder(a));
    // the side it comes from is the side it goes in at
    const bool flank = std::fabs(from.x) - 15 > std::fabs(from.z) - 8;
    vec3 n = flank ? vec3{sgn(from.x), 0, 0} : vec3{0, 0, from.z >= 0 ? 1.f : -1.f};
    if (flank) r.x = n.x * 15; else r.z = n.z * 8;
    vec3 way = normalize(r - from);
    if (dot(way, n) > -0.5f) way = normalize(way - n * (0.5f + dot(way, n)));
    const float push = (0.5f + 0.5f * a.e.mind.trait[VIGOUR]) * (1 + 0.5f * a.e.mind.emo[RAGE]) * (0.4f + 0.6f * std::max(a.e.arm[0].nerve, a.e.arm[1].nerve)) / (0.7f + 0.6f * v.e.tough);
    const float deep = (blade ? 5.f : 8.f) + (blade ? 9.f : 11.f) * push;
    // a pencil lead snaps where it meets bone, unless there is hardly any strength left in what it goes into
    if (t->kind == Thing::Lead && v.e.blood * v.e.mind.trait[VIGOUR] > 0.25f && [&] { for (float w = 0; w < deep; w += 0.4f) if (anat::at(r + way * w) == anat::T_BONE) return true; return false; }()) {
        const vec3 p = phys.bodies[size_t(t->body)].p;
        fx.play(Snd::LeadSnap, p, 0.55f, rng.range(0.9f, 1.15f)), feel(v, S_POKE, 0.4f, a.e.id, p), talk(a, Topic::LeadSnap, 0.4f, fx);
        // the stump of it goes into the hand that pushed
        Limb& l = a.e.arm[a.e.arm[1].cut > a.e.arm[0].cut + 0.1f ? 1 : 0];
        l.sore = std::max(l.sore, 0.6f), l.bleed = std::max(l.bleed, 0.12f), a.e.toll.folly = sat(a.e.toll.folly + 0.12f), feel(a, S_POKE, 0.35f, a.e.id, p);
        a.item = -1, removeBody(t->body);
        std::erase_if(things, [&](const Thing& k) { return &k == t; });
        return;
    }
    if (v.tile < 0) v.tile = tiles->take(v.e.id, fx);
    culprit_ = a.e.id;
    // an arm held before the body gets it first
    const vec3 where = restToWorld(v, r);
    int shield = -1;
    float along01 = 0.5f, nearest = 0.007f;
    for (int k = 0; k < 2; k++) if (v.e.arm[size_t(k)].cut > 0.5f) for (int half = 0; half < 2; half++) {
        const vec3 p = half ? v.arms[k].e : lerp(v.arms[k].s, v.arms[k].e, 0.45f), q = half ? v.arms[k].w : v.arms[k].e, u = q - p;
        const float h = sat(dot(where - p, u) / std::max(len2(u), 1e-9f)), d = length(p + u * h - where);
        if (d < nearest) nearest = d, shield = k, along01 = 0.5f * (float(half) + h);
    }
    if (shield >= 0 && blade && push > 1.05f) severArm(v, shield, clampf(along01, 0.12f, 0.9f), 2, fx);
    else if (shield >= 0) {
        Limb& l = v.e.arm[size_t(shield)];
        l.harm = sat(l.harm + 0.45f * push), l.bleed = std::max(l.bleed, blade ? 0.7f : 0.35f), l.blood = sat(l.blood + 0.5f), l.sore = 1;
        if (const float through = deep - 3; !blade && through > 2) v.e.pierce(r, n, 0.75f, way, through, 0.75f);        // a thin point goes through the arm and on into the body
    } else if (!blade || a.e.mind.emo[RAGE] < 0.62f) {               // straight in; if it is long enough it comes out on the other side
        v.e.pierce(r, n, blade ? 1.1f : 0.85f, way, deep, blade ? 1.5f : 0.75f);
        if (blade) v.e.slash(r, n, {0, 1, 0}, 1.9f, deep);
        const float thick = flank ? 30 / std::max(std::fabs(way.x), 0.1f) : 16 / std::max(std::fabs(way.z), 0.1f);
        if (const vec3 q = r + way * thick; deep > thick && v.e.pierce(q, n * -1.f, 0.7f))
            v.e.sleeve.pierce(q, 0.9f), fluids.spray(restToWorld(v, q), body::dirWorld(v.g, n * -1.f) + vec3{0, 0.1f, 0}, 1.1f, 0.35f, 40, 0.0010f, 0, v.e.id);
    } else {                                                          // in a rage it does not thrust, it slashes: the edge parts the rubber and takes nothing away
        const float swing = float(a.a.leadNow_);
        v.e.slash(r, n, flank ? vec3{0, -0.6f, 0.8f * swing} : vec3{swing, -0.6f, 0}, 4 + 5 * push, 1.2f + 4.2f * push);
    }
    v.e.sleeve.pierce(r, blade ? 2.4f : 0.9f);
    a.lodged = 0.25f + 0.05f * deep, a.lodgedAt = r;
    culprit_ = -1;
    vec3 at = restToWorld(v, r), out = body::dirWorld(v.g, n);
    fluids.spray(at, out + vec3{0, 0.3f, 0}, blade ? 1.2f : 1.0f, 0.6f, blade ? 80 : 44, 0.0011f, 0, v.e.id);
    if (v.tile >= 0) for (int i = 0; i < 4; i++) fluids.ooze(v.e.id, v.tile, r + vec3{a.e.mind.why.range(-3, 3), a.e.mind.why.range(-9, 1), 0}, n, a.e.mind.why.range(1, 2.8f), 5, {0.10f, 0, 0, 0}, a.e.mind.why.range(0, 6));
    t->blood = sat(t->blood + 0.35f);
    for (Limb& l : a.e.arm) l.blood = sat(l.blood + 0.25f);
    feel(v, S_STABBED, 1, a.e.id, shoulder(a), r.y > 44 ? P_FACE : P_CHEST);
    if (!v.e.dead) say(v, Topic::Stabbed, 1, fx);
    knock(v, -out * 0.0055f, at, 0.7f);
    tell(S_SEE_CUT, at, 0.45f, 0.8f, v.e.id, v.e.id);
    fx.play(Snd::Stab, at, 0.8f, blade ? 0.9f : 1.15f), fx.haptic(0.5f, 1);
}
// One of them has had enough.
void Stage::yield(Actor& l, Actor& w, Fx& fx) {
    talk(l, Topic::Lose, 0.55f, fx);
    feel(w, S_WON_FIGHT, 1, l.e.id), befalls(l, says::Tide::LostFight, 0.6f);
    if (l.e.mind.why.due(0.6f)) talk(w, Topic::Win, 0.5f, fx);
    Relation &rl = l.e.mind.relation(w.e.id), &rw = w.e.mind.relation(l.e.id);
    rl.fear = sat(rl.fear + 0.35f), rl.respect = sat(rl.respect + 0.3f);
    rl.heat = rw.heat = 0.1f;                                      // settled, for now
    rw.fear *= 0.4f, rw.like = std::min(rw.like + 0.12f, 1.f);
    // what they fought about changes hands
    int room = w.will.now.deed == D_CLAIM && (w.will.now.thing == 101 || w.will.now.thing == 102) ? w.will.now.thing - 100 : 0;      // (other deeds mean other things by that number)
    if (!room && site == HOME) room = plan().room(foot(l)) && cage.owner[plan().room(foot(l)) - 1] == l.e.id && w.will.now.deed == D_CLAIM ? plan().room(foot(l)) : 0;
    if (room) {
        cage.owner[room - 1] = w.e.id;
        feel(w, S_ROOM_GOT, 1), feel(l, S_ROOM_LOST, 1, w.e.id);
    }
    if (Cage& c = cageAt(foot(l)); c.hoarder == l.e.id && length(foot(l) - feederAt(foot(l)).at) < 0.1f) c.hoarder = w.e.id;
    if (l.will.busy && l.will.now.who == w.e.id) l.will.finish(l.e.mind, -1);
    w.gloat = 1;
    if (w.e.mind.trait[EMPATHY] > 0.55f || (w.e.mind.quiet && !w.e.mind.snapped)) w.guilt = 1, w.gloat = 0;
    if (l.e.hands() || corners(l)) {
        Offer o;
        o.deed = D_FLEE, o.who = w.e.id, o.at = refuge(l, foot(w)), o.reach = 0.03f, o.value = 0.9f;
        l.will.begin(o), l.will.was = foot(l);
    }
    w.blow.on = l.blow.on = false, w.lodged = 0;
    l.think = 2;
    aftermath(w, l, fx);
}
void Stage::bite(Actor& a, Crumbs& k, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    float bit = std::min(k.ml, 0.35f);
    k.ml -= bit;
    {   // out of the dirt, or where somebody has been sick
        float bad = sq(filthAt(k.p)) * 0.10f * (k.food ? 1.6f : 1.f);
        for (const Taint& t : taints_) if (len2(t.p - k.p) < sq(0.03f)) dose(a, t.germ, 0.6f * t.s * plague::kind(t.germ).food);
        for (int g = 0; g < plague::GERMS; g++) dose(a, g, 0.25f * e.health.skin[size_t(g)] * plague::kind(g).food * (e.health.load[size_t(g)] > 0 ? 0.f : 1.f));
        dose(a, plague::Gripe, bad);
    }
    if (k.food == 0 && m.belief[B_FED] > 0.72f && m.trait[GREED] > 0.45f && worth(a.purse, 3) < 4) {
        (k.black ? a.purse.y : a.purse.x) += bit;                 // enough for now; the rest goes into the sleeve
        feel(a, S_PAID, 0.5f, -1, k.p);
        act(a, Act::Clutch, restToWorld(a, {0, 34, 12}), 1.2f, 1.2f);
        return;
    }
    if (k.food == 0) {
        const float empty = m.hunger;
        feel(a, k.black ? S_ATE_BLACK : S_ATE_WHITE, 1, -1, k.p);
        m.hunger = std::max(0.f, empty - (k.black ? 11.5f : 14.5f) * bit);      // it fills as much as there is of it
        (k.black ? eatenBlack : eatenWhite)[e.id] += bit;
        if (!k.black) m.white += bit;
    } else {                                                      // people's food: the body cannot cope
        const float ate = eatenJunk[e.id] += k.food == 1 ? bit : 0.f;      // a little cup of it is a treat; a trough full of it makes them ill
        m.eat((k.food == 1 ? 12.f : 3.5f) * bit);                      // it does fill, for the moment
        a.gas += (k.food == 1 ? 0.40f : 0.10f) * bit / 0.35f;
        a.bladder = sat(a.bladder + (k.food == 2 ? 0.42f : 0.15f) * bit / 0.35f), m.add(JOY, 0.18f), m.phys[CORTISOL] *= 0.9f, m.phys[WARMTH] = sat(m.phys[WARMTH] + 0.2f);
        if (a.e.mind.why.due(0.35f)) talk(a, Topic::CupJoy, 0.4f, fx);
        if (ate > 1.5f) {
            feel(a, S_ATE_JUNK, 1, -1, k.p);
            e.ill = sat(e.ill + 0.10f), e.life = std::max(e.age + 20, e.life - 45), e.healthy -= 60;
            if (a.e.mind.why.due(0.25f)) e.mould = sat(e.mould + 0.15f);
        }
    }
    a.a.chew = 1.8f;
    act(a, Act::Eat, k.p, 1.2f, 1.8f);
    fx.play(k.food == 2 ? Snd::Pour : Snd::Crunch, k.p, 0.10f, 1.6f);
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
    if (now.deed == D_TRAP && w.step >= 2 && (!o || o->e.dead)) {                 // gone, for good
        a.gloat = 1, a.foe = -1, came[D_TRAP][1]++;
        feel(a, S_WON_FIGHT, 0.8f, now.who), cry(a, Voice::Laugh, 0.6f, fx), act(a, Act::ChestThump, f, 1.2f, 2);
        w.finish(m, 1);
        return;
    }
    if (now.who >= 0 && !toBeHad(now.deed, o)) {
        if (o && o->e.dead && (now.deed == D_FIGHT || now.deed == D_STAB || now.deed == D_BULLY)) feel(a, S_WON_FIGHT, 0.7f, o->e.id);
        a.foe = -1, w.finish(m, o && o->e.dead ? 0.4f : -0.05f);
        return;
    }
    vec3 at = now.at;
    if (o) at = boxOf(*o).c, at.y = foot(*o).y;
    // Out of sight is out of sight (588): whoever is after somebody goes to where he last saw it, looks about there, and gives up when nobody is there.
    if (o && !o->e.dead && stanceOf(now.deed) == Stance::Hostile && now.deed != D_SHOOT) {
        const Glimpse* g = a.regards(o->e.id);
        const float gap = flat(at - f), gone = g ? float(lived_ - g->at) : 99.f;
        const bool heard = o->speaking > 0 && gap < 0.25f;
        if (gone > 0.45f && !heard && gap > 0.045f && a.guide.kind == Guide::None && !rooted(a)) {
            const vec3 last = g && gone < 40 ? onFloor(g->where, f) : now.at;
            if (flat(last - f) > 0.040f && a.vainT <= 0) { travel(a, last, 0.030f, dt, fx, 0.3f + 0.6f * m.arousal()); if (w.t > 12) a.vainT = 0.01f; return; }
            a.vainT += dt, a.regard = s + vec3{0.12f * std::sin(1.9f * a.vainT + float(a.e.id)), 0.01f, 0.12f * std::cos(1.9f * a.vainT + float(a.e.id))}, a.regardT = 0.2f;
            if (a.vainT > 1.4f + 1.6f * m.trait[PATIENT]) {
                a.vainT = 0, a.foe = -1, came[now.deed][0]++, lostSight_++, o->e.mind.add(RELIEF, o->will.busy && o->will.now.deed == D_HIDE ? 0.25f : 0.f);
                a.wear = Mien::Curious, a.wearT = 1.5f, w.finish(m, -0.15f);
            }
            return;
        }
        a.vainT = 0;
    }
    if (now.deed >= D_QUARREL && feud(a, o, dt, fx)) return;
    if ((now.deed >= D_BALE) && treat(a, o, dt, fx)) return;
    if (now.deed >= D_CHERISH && cherished(a, o, at, dt, fx)) return;
    if (now.deed >= D_DIG && outlaw(a, o, dt, fx)) return;
    auto end = [&](float outcome) { a.foe = -1; a.waitT = 0; if (now.deed < DEED_COUNT) came[now.deed][outcome > 0]++; if (o && now.deed == D_FIGHT) m.relation(o->e.id).heat *= 0.3f; w.finish(m, outcome); };
    auto next = [&] { w.step++, w.t = 0, a.waitT = 0; };
    // Too long, or no way through.
    if (w.t > 45 || w.stuck > 7) { if (now.deed == D_CLAIM || now.deed == D_ESCAPE) m.add(ANGER, 0.15f); end(-0.4f); return; }
    auto go = [&](vec3 to, float reach, float haste) { return travel(a, to, reach, dt, fx, haste); };
    const float haste = 0.25f + 0.6f * m.arousal();
    auto expel = [&](Actor& v, vec3 from) { Offer q; q.deed = D_FLEE, q.who = -1, q.at = refuge(v, from), q.reach = 0.03f, q.value = 0.8f; if (v.e.hands() || corners(v)) v.will.begin(q), v.will.was = foot(v), v.think = 1.5f; };

    switch (now.deed) {
        case D_REST: if (w.t > 3 + 5 * m.trait[LAZY]) end(0.1f); break;
        case D_LOOK:
            if (w.step == 0) {
                // at whatever moves most, or out through the glass
                vec3 p = eye;
                float top = 0.02f;
                for (auto& k : actors) if (k.get() != &a && k->body >= 0) { float v = length(phys.bodies[size_t(k->body)].v) + 0.2f * k->e.mind.arousal() - 0.3f * length(foot(*k) - f); if (v > top) top = v, p = restToWorld(*k, {0, 55, 8}); }
                a.regard = p, a.regardT = a.e.mind.why.pause(2, 4);
                if (a.e.mind.why.due(0.2f)) talk(a, Topic::Mutter, 0.15f, fx);
                next();
            } else if (w.t > 3) end(0.1f);
            break;
        case D_GO:
            if (go(now.at, now.reach, haste)) end(0.3f);
            else if (w.t > 25) end(-0.05f);
            break;
        case D_WANDER:
            if (go(now.at, now.reach, haste * 0.8f)) { feel(a, S_PLAYED, 0.15f); a.waitUp = 0; end(0.35f); }
            break;
        // a conversation carries itself, see dialogue.cpp
        case D_GREET: case D_CHAT: case D_RUMOUR:
            if (w.step == 0) {
                if (!go(at, now.reach, haste)) break;
                if (!converse(a, *o, now.deed == D_RUMOUR ? AIM_NEWS : now.deed == D_GREET ? AIM_NAME : now.thing >= 1000 ? now.thing - 1000 : -1, fx)) {
                    // he is talking, or somebody beside them is: it waits until he has time for it, longer if it has come for something
                    const bool soon = o->talking >= 0 || o->speaking > 0 || a.speaking > 0 || !convos_.empty();
                    if (w.t < (now.thing >= 1000 ? 14.f : soon && !o->held && !o->e.dead && !o->hidden ? 3 + 6 * m.trait[PATIENT] : 0.f)) { a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 0.4f; break; }
                    end(-0.02f);
                    break;
                }
                next();
            } else if (a.talking < 0) end(0.2f);
            else w.t = 1;
            break;
        case D_INSULT:
            if (w.step == 0) {
                a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 1.8f;
                talk(a, Topic::Insult, 0.4f + 0.35f * m.show(ANGER), fx, o->e.id);
                static const Act SNAP[] = {Act::Point, Act::ShakeFist, Act::Flick, Act::HandsHips, Act::Shrug};
                if (e.hands()) act(a, SNAP[a.e.mind.why.turn(5)], a.regard, 1.0f, 1.5f);
                feel(*o, S_MOCKED, 0.7f, e.id, s), next();
            } else if (w.t > 1.8f) m.emo[ANGER] *= 0.85f, end(0.25f);
            break;
        case D_MOCK:
            if (w.step == 0) {
                a.regard = restToWorld(*o, {0, 40, 8}), a.regardT = 2;
                if (a.e.mind.why.due(0.5f)) talk(a, Topic::Bully, 0.4f, fx, o->e.id);
                else cry(a, Voice::Laugh, 0.45f, fx);
                static const Act JEER[] = {Act::PointLaugh, Act::PointLaugh, Act::SlowClap, Act::Akanbe, Act::FingerWag, Act::HoldSides, Act::Dance, Act::HandsHips};
                if (e.hands()) act(a, JEER[a.e.mind.why.turn(8)], a.regard, 1.1f, a.e.mind.why.pause(1.4f, 2.4f));
                a.gloat = std::max(a.gloat, 0.6f);
                feel(*o, S_MOCKED, 0.65f, e.id, s), next();
            } else if (w.t > 2) end(0.4f);
            break;
        case D_SHOVE:
            if (w.step == 0) {
                if (!go(at, now.reach, haste + 0.2f)) break;
                vec3 d = normalize(foot(*o) - f + vec3{0, 0.002f, 0});
                const float hit = (0.5f + m.trait[VIGOUR]) * clampf(vim(a), 0.4f, 1.2f);
                o->struckBy = e.id, o->struckT = 4;
                knock(*o, d * (0.0082f * hit), foot(*o) + vec3{0, 0.05f, 0}, 0.4f);
                knock(a, d * (-0.0030f * hit), s, 0.1f);
                feel(*o, S_PUSHED, 0.75f, e.id, s), o->think = std::min(o->think, 0.2f);
                fx.play(Snd::Slap, foot(*o), 0.3f, 1.2f);
                act(a, Act::Push, foot(*o) + vec3{0, 0.05f, 0}, 1.3f, 0.6f);
                if (a.e.mind.why.due(0.4f)) talk(a, now.value > 0.5f ? Topic::Mine : Topic::Insult, 0.45f, fx, o->e.id);
                next();
            } else {                                                 // it stays where it is and waits to see whether that was enough
                a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = 0.3f;
                if (a.order.left <= 0 && e.hands()) act(a, fitting(a, {Act::HandsHips, Act::Crossed, Act::Fists, Act::Dust}), a.regard, 1, 1.4f);
                if (w.t > 1.3f + 1.2f * m.trait[PRIDE]) end(o->lying ? 0.6f : 0.2f);
            }
            break;
        case D_FIGHT: case D_BULLY: case D_STAB: {
            bool knife = now.deed == D_STAB && a.item >= 0;
            auto grapple = [&] { Offer g = now; g.deed = D_GRAPPLE, g.thing = -1, warm(a, *o, 1), w.begin(g), counts[D_GRAPPLE]++; };
            if (w.step == 0) {
                if (a.e.mind.why.due(0.55f)) talk(a, knife ? Topic::Threaten : now.deed == D_BULLY ? Topic::Bully : Topic::Fight, 0.55f, fx, now.deed == D_BULLY ? o->e.id : -1);
                // not alone: two to hold it, one to hit it
                if (a.gang >= 0 && o->e.hands() && now.deed != D_STAB) {
                    int side = 0;
                    for (auto& k : actors) if (k.get() != &a && k.get() != o && !k->e.dead && !k->held && k->gang == a.gang && k->e.hands() && side < 2 && length(foot(*k) - f) < 0.4f && bond(*k, o->e.id) < 0.2f && !(k->will.busy && k->will.now.deed == D_FLEE)) { if (!side) talk(a, Topic::HoldHim, 0.6f, fx); queue(*k, D_HOLDARM, o->e.id, side++, true, foot(*o), 0.04f); }
                }
                // half dead already, or bare hands against a blade: nobody made it do that
                if (beaten(a) || e.blood < 0.55f || (o->item >= 0 && a.item < 0)) e.toll.folly = sat(e.toll.folly + 0.16f);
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
                if (beaten(*o)) { if (savage(a, *o)) { grapple(); break; } yield(*o, a, fx); end(1); break; }
            }
            if (!e.hands() || beaten(a)) { if (o->will.busy && o->will.now.who == e.id) yield(a, *o, fx); end(-0.8f); break; }
            if (w.t > 5 && w.step == 1) { w.step = 2; if ((o->lying || a.e.mind.why.due(0.4f)) && savage(a, *o)) { grapple(); break; } }
            if (w.t > 6 + 3 * m.trait[CRUEL]) { end(0.1f), part(a, *o, fx); break; }
            break;
        }
        case D_SKIN:
            if (w.step == 0) {
                if (w.t < dt * 1.5f) a.bites = 0;
                if (go(at, now.reach, haste)) { if (!o->e.dead) talk(a, m.hunger > 10 ? a.e.mind.why.turn(2) ? Topic::Famished : Topic::EatOther : Topic::Bully, 0.45f, fx, o->e.id); next(); }
                break;
            }
            act(a, Act::Cling, restToWorld(*o, {0, 40, 8}), 1.25f, 0.3f);
            if (w.step == 1) {
                if (w.t < 1.1f) break;
                // tears a strip out of the other one and stuffs it into its own wounds
                vec3 r = worldToRest(*o, s);
                r = vmin(vmax(r, o->e.lo), o->e.hi);
                if (std::fabs(r.x) < 12) r.z = r.z >= 0 ? 8.f : -8.f;
                if (r.y > 44 && r.z > 0) r.y = 41;
                // where it is open already the teeth go deeper, down to what lies inside
                if (m.hunger > 10) for (const Nick& n : o->e.nick) if (n.r > 1 && n.raw > 0.5f && n.healed < 0.6f && length(n.c - r) < 22) { r = n.c - normalize(vec3{n.c.x * 0.5f, 0, n.c.z + 1e-4f}) * (0.5f * n.r); break; }
                float rad = a.e.mind.why.range(1.5f, 2.5f) * (m.hunger > 10 ? 1.25f : 1.f);
                if (o->e.gouge(r, rad, true)) {
                    if (o->tile < 0) o->tile = tiles->take(o->e.id, fx);
                    refit(*o);
                    vec3 p = restToWorld(*o, r);
                    fluids.spray(p, normalize(s - p + vec3{0, 0.02f, 0}), 0.8f, 0.8f, 46, 0.0011f, 0, o->e.id);
                    fx.play(Snd::Rip, p, 0.45f, 1.35f), fx.play(Snd::Squish, p, 0.3f, 1.3f);
                    if (!o->e.dead) feel(*o, S_ROBBED, 1, e.id, s), feel(*o, S_WOUND_THROB, 1, e.id, p, P_CHEST), cry(*o, Voice::Scream, 0.8f, fx), talk(*o, Topic::EatenAlive, 0.8f, fx, e.id), tell(S_SEE_TORN, p, 0.4f, 0.6f, o->e.id, o->e.id);
                    eatenWhite[e.id] += 0.55f * rad;                               // rubber is rubber: it heals with it and lives longer
                    feel(a, S_ATE_WHITE, 0.7f), a.a.chew = 2, a.bites++, regrow(a, 0.16f * rad, fx);
                    for (Limb& l : e.arm) l.blood = sat(l.blood + 0.2f);
                }
                next();
            } else if (w.t > 1.6f) {
                // one mouthful is not enough for an empty stomach, as long as nobody stops it
                if (m.hunger > 8 && a.bites < 5 && (o->e.dead || o->lying || o->will.nap > 0 || a.e.mind.why.due(chance(a, *o)))) { w.step = 1, w.t = 0; break; }
                if (a.bites && e.damage() < 0.35f) talk(a, Topic::Regrown, 0.35f, fx);
                end(0.9f);
            }
            break;
        case D_ROB:
            if (w.step == 0) { if (go(at, now.reach, haste + 0.2f)) next(); break; }
            if (w.step == 1) {
                act(a, Act::Cling, restToWorld(*o, {0, 34, 9}), 1.25f, 0.3f);
                if (w.t < 0.7f) break;
                if (a.e.mind.why.due(chance(a, *o))) {
                    float got = pay(*o, a, worth(o->purse, 3) * a.e.mind.why.range(0.5f, 1));
                    feel(*o, S_ROBBED, sat(0.5f + got), e.id, s), talk(a, Topic::Mine, 0.45f, fx, o->e.id);
                    a.gloat = std::max(a.gloat, 0.7f);
                    next();
                } else { feel(*o, S_ROBBED, 0.5f, e.id, s), o->think = 0.1f, end(-0.5f); }
            } else if (w.t > 1) end(0.8f);
            break;
        case D_FLEE:
            if (w.step == 0 && a.e.mind.why.due(0.45f)) talk(a, Topic::Flee, 0.5f, fx);
            w.step = 1;
            if (go(now.at, now.reach, 1)) end(0.3f);
            else if (w.t > 9) end(0);
            break;
        case D_HIDE:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) next(); break; }
            if (a.bare.hide > 0) { if (e.hands() && a.order.left <= 0.05f) act(a, anyOf(a, {Act::HugLow, Act::HideBody, Act::BawlRub, Act::FaceBuried, Act::NapeCover}), f, 1.2f, 2.5f), a.order.lean = {0.34f, 0, 0}; break; }          // see shame.cpp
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
                    if (site == HOME) o->guide.at.y = planAt(foot(*o)).level(std::max(storeyOf(foot(*o)), 0)) + 0.0006f + (storeyOf(foot(*o)) < 0 ? lo.y : 0.f);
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
            if (w.step == 0) {
                if (worth(a.purse, 3) < 0.03f) { end(-0.1f); break; }
                if (!go(at, now.reach, haste)) break;
                pay(a, *o, 0.9f), feel(*o, S_HELPED, 0.7f, e.id, s), act(a, Act::Reach, restToWorld(*o, {0, 40, 8}), 1.2f, 1.2f), next(), brought_++;
                // the hungry and the sick eat it at once; the greedy nurse wants to see something for it later
                Mind& om = o->e.mind;
                if (om.need[N_FOOD] > 0.2f && o->purse.y + o->purse.x > 0.05f) { const float k = std::min(0.25f, std::max(o->purse.x, o->purse.y)); const bool wh = o->purse.x > o->purse.y; (wh ? o->purse.x : o->purse.y) -= k, om.feel(wh ? S_ATE_WHITE : S_ATE_BLACK, 0.6f), om.need[N_FOOD] = std::max(0.f, om.need[N_FOOD] - k); }
                if (m.trait[GREED] > 0.6f && m.trait[EMPATHY] < 0.5f) lend(a, *o, 0.6f); else closer(*o, a, 0.05f);
                break;
            }
            if (w.t > 1.2f) end(0.6f);
            break;
        case D_EAT: {
            if (w.step > 0) { if (w.t > 1.9f) end(0.8f); break; }
            Crumbs* k = nullptr;
            for (Crumbs& c : crumbs) if (c.ml > 0.02f && length(c.p - now.at) < 0.03f && (!k || length(c.p - s) < length(k->p - s))) k = &c;
            if (!k) { sighted(a, says::Tide::CrumbGone, now.at, 0.3f), end(-0.2f); break; }      // gone: somebody was quicker
            if (go(k->p, now.reach, haste + 0.3f * m.emo[CRAVING])) bite(a, *k, fx), next();
            break;
        }
        case D_SEEK: {
            Feeder& dish = feederAt(f);
            Cage& here = cageAt(f);
            if (w.step > 0) { if (w.t > 1.9f) end(0.9f); break; }
            if (!dish.there || !dish.white) { end(-0.3f); break; }
            Actor* boss = here.hoarder >= 0 && here.hoarder != e.id ? find(here.hoarder) : nullptr;
            bool guarded = boss && !boss->e.dead && length(shoulder(*boss) - dish.at) < 0.075f && boss->e.hands();
            if (guarded && flat(dish.at - s) < 0.085f) {
                // pays, pleads or fights for it
                float price = 0.45f;
                boss->regard = restToWorld(a, {0, 55, 8}), boss->regardT = 2;
                if (a.e.mind.why.due(0.6f)) talk(*boss, worth(a.purse, 3) >= price ? Topic::Price : Topic::Feeder, 0.45f, fx);
                if (worth(a.purse, 3) >= price && chance(a, *boss) < 0.7f) pay(a, *boss, price);
                else { feel(a, S_ROBBED, 0.5f, boss->e.id, shoulder(*boss)), act(*boss, Act::PushAway, shoulder(a), 1.1f, 0.8f), end(-0.6f); break; }
            }
            if (!go(now.at, now.reach, haste + 0.3f * m.need[N_FOOD])) break;
            act(a, Act::Reach, dish.at + vec3{0, 0.02f, 0}, 1.2f, 0.4f);
            if (dish.wait > 0) break;
            bool black = a.e.mind.why.range(0, 1) > dish.mix;
            if ((black ? *dish.black : *dish.white) < 0.35f) black = !black;
            float& from = black ? *dish.black : *dish.white;
            if (from < 0.35f) { end(-0.5f); break; }
            from -= 0.35f, dish.wait = 1.4f;
            fx.play(Snd::Rub, dish.at, 0.18f, 1.6f);
            Crumbs k{dish.at, 0.35f, black, 0};
            bite(a, k, fx), next();
            break;
        }
        case D_HOARD:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) cageAt(f).hoarder = e.id, talk(a, Topic::Feeder, 0.4f, fx), next(); break; }
            if (a.e.mind.why.builds(dt * 0.15f)) act(a, Act::Crossed, f, 0.8f, 3);
            if (w.t > 14 + 14 * m.trait[GREED]) end(0.3f);
            break;
        case D_TOLL:
            if (w.step == 0) { if (go(at, now.reach, haste)) { talk(a, Topic::Rent, 0.45f, fx, o->e.id), act(a, Act::Reach, restToWorld(*o, {0, 40, 8}), 1, 1.5f), next(); } break; }
            if (w.t < 1.3f) break;
            if (a.e.mind.why.due(0.35f + 0.65f * chance(a, *o)) && worth(o->purse, 3) > 0.1f) {
                if (m.relation(o->e.id).owes > 0.05f) repay(*o, a, fx);
                else pay(*o, a, 0.6f), pledge(a, *o, Pact::Lease, 200);                 // it has paid its rent and may stay
                end(0.7f);
            } else { m.vexed(o->e.id, 0.25f), m.relation(o->e.id).like -= 0.12f; end(-0.4f); }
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
                if (w.step == 0) { next(); if (a.e.mind.why.due(0.3f)) talk(a, Topic::Calm, 0.25f, fx); }
                if (w.t > 12 + 12 * m.trait[TOUCHY]) end(0.5f);
            }
            break;
        case D_HIRE:
            if (w.step == 0) { if (go(at, now.reach, haste)) talk(a, Topic::Guard, 0.35f, fx, o->e.id), next(); break; }
            if (w.t < 1.4f) break;
            if (a.e.mind.why.due(0.3f + 0.6f * o->e.mind.trait[GREED] + 0.3f * o->e.mind.relation(e.id).like)) { const float wage = pay(a, *o, 0.9f); pledge(*o, a, Pact::Guard, 240, wage), o->ward = e.id, o->wardT = 240, end(0.8f); }
            else end(-0.4f);
            break;
        case D_BORROW:
            if (w.step == 0) { if (go(at, now.reach, haste)) talk(a, Topic::Loan, 0.35f, fx, o->e.id), next(); break; }
            if (w.t < 1.4f) break;
            if (a.e.mind.why.due(0.25f + 0.5f * o->e.mind.relation(e.id).like + 0.35f * o->e.mind.trait[GREED])) {
                float got = pay(*o, a, 0.9f);
                lend(*o, a, got * 1.4f);                                          // nothing is lent for nothing
                end(0.7f);
            } else m.relation(o->e.id).like -= 0.10f, talk(*o, Topic::Mine, 0.35f, fx), end(-0.5f);
            break;
        case D_ESCAPE:
            if (site == HOME) {
                if (storeyOf(f) >= 0 && !cageAt(f).door) { end(-0.5f); break; }
                if (w.step == 0 && a.e.mind.why.due(0.4f)) talk(a, Topic::Run, 0.4f, fx);
                w.step = 1;
                bool out = storeyOf(f) < 0 && now.value > 0.5f;
                if (out) { feel(a, S_ESCAPED, 1), a.tale = {S_ESCAPED, -1, 0.8f, 0}, end(1); break; }
                if (go(now.at, now.reach, 1)) end(0.4f);
                break;
            }
            if (w.step == 0) { if (go(now.at, now.reach, haste)) next(); break; }
            act(a, Act::Reach, now.at + vec3{0, 0.09f, 0}, 1.2f, 0.4f);           // too high, too smooth
            if (a.e.mind.why.builds(dt * 2)) fx.play(Snd::Rub, s, 0.12f, 1.3f), b.impulse({a.e.mind.why.range(-0.001f, 0.001f), 0.002f, 0}, s);
            if (w.t > 3) { talk(a, Topic::PlotFail, 0.4f, fx), m.belief[B_ESCAPE] *= 0.75f, m.add(DESPAIR, 0.04f), end(-0.7f); }
            break;
        case D_PLOT:
            if (w.step == 0) {
                a.regard = site == HOME ? vec3{planAt(f).x0, planAt(f).h(), 0} : a.e.mind.why.due(0.5f) ? vec3{0, 0.24f, -0.6f} : vec3{0.47f, 0.35f, -0.3f}, a.regardT = 5;
                if (e.hands()) act(a, a.e.mind.why.due(0.5f) ? Act::Crossed : Act::CoverMouth, a.regard, 0.9f, 4);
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
            if (Relation& r = o->e.mind.relation(e.id); a.e.mind.why.due(0.30f + 0.5f * r.like + 0.4f * r.respect + 0.3f * o->e.mind.trait[SOCIAL] + 0.3f * o->e.mind.social - 0.3f * o->e.mind.trait[DOMINANT])) {
                a.gang = e.id, o->gang = e.id;
                feel(a, S_GANG, 1, o->e.id), feel(*o, S_GANG, 1, e.id, s), end(0.8f);
            } else end(-0.3f);
            break;
        case D_LICK:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) next(); break; }
            a.a.lick = 0.3f, a.regard = now.at, a.regardT = 0.3f;
            if (a.e.mind.why.builds(dt * 1.6f)) fx.play(Snd::Lick, s, 0.22f, rng.range(0.9f, 1.15f));
            if (w.t > 3 + 3 * a.e.mind.why.range(0, 1)) {
                e.mould = sat(e.mould + 0.006f * age), m.emo[BOREDOM] *= 0.6f, m.emo[CRAVING] *= 0.8f;
                if (a.e.mind.why.due(0.4f)) talk(a, Topic::Lick, 0.3f, fx);
                end(0.35f);
            }
            break;
        case D_GROOM:
            act(a, Act::Scratch, f, 0.95f, 0.4f);
            if (w.t > 2.5f) e.dirt = std::max(0.f, e.dirt - 0.012f), m.need[N_CLEAN] *= 0.8f, end(0.2f);
            break;
        case D_SCRUB:
            act(a, Act::Scratch, f, 0.95f, 0.4f);
            if (a.e.mind.why.builds(dt * 1.2f)) {
                vec2 uv;
                if (fluids.patches[0].at(f, 0.03f, uv)) fluids.wipe(0, uv, {sat(uv.x + a.e.mind.why.range(-0.02f, 0.02f)), sat(uv.y + a.e.mind.why.range(-0.02f, 0.02f))}, 0.012f, 0.35f), cleanse(f, 0.02f, 0.5f), fx.play(rng.chance(0.5f) ? Snd::Sweep : Snd::Wipe, f, 0.15f, 1.5f);
            }
            if (w.t > 5) { if (a.e.mind.why.due(0.3f)) talk(a, Topic::Cleaning, 0.3f, fx); end(0.25f); }
            break;
        case D_SLEEP:
            if (w.step == 0) { if (a.e.mind.why.due(0.4f)) talk(a, Topic::Sleepy, 0.2f, fx); next(); }
            if (!a.lying && a.gait.kind == Gait::None && w.t > 0.8f && able(a) && !a.air) lower(a);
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
                    if (const Relation* r = m.knows(q->e.id); r && r->like > 0 && (!mate || q->e.mind.why.due(0.4f))) mate = q.get();
            vec3 d = mate ? shoulder(*mate) - k.p : a.e.mind.why.dir();
            d.y = 0, d = normalize(d + vec3{1e-4f, 0, 0});
            float v = t->kind == Thing::Ball ? a.e.mind.why.range(0.35f, 0.8f) : a.e.mind.why.range(0.10f, 0.25f);
            k.wake(), k.v += d * v + vec3{0, a.e.mind.why.range(0.1f, 0.5f) * v, 0}, k.w += cross(vec3{0, 1, 0}, d) * (v / 0.0085f) * 0.6f;
            fx.play(t->kind == Thing::Ball ? Snd::Bounce : Snd::Tap, k.p, 0.3f, rng.range(0.9f, 1.15f));
            feel(a, S_PLAYED, 1, mate ? mate->e.id : -1);
            if (mate) feel(*mate, S_PLAYED, 0.6f, e.id, k.p), mate->regard = k.p, mate->regardT = 1.5f;
            if (a.e.mind.why.due(0.25f)) talk(a, Topic::Play, 0.4f, fx);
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
            if (w.step == 0) { if (a.e.mind.why.due(0.35f)) talk(a, Topic::Hate, 0.3f, fx); if (e.hands()) act(a, m.emo[RAGE] > 0.4f ? Act::Fists : Act::Crossed, eye, 1.0f, 3); next(); }
            else if (w.t > 4) end(0.05f);
            break;
        case D_MOURN:
            if (w.step == 0) { if (go(at, now.reach, haste)) { if (m.emo[GRIEF] > 0.25f) cry(a, Voice::Sob, 0.4f, fx); next(); } break; }
            if (w.step == 1) {
                a.regard = at, a.regardT = 0.3f;
                if (e.hands()) act(a, Act::HeadInHands, at, 0.9f, 0.4f);
                if (w.t < 3) break;
                if (o) memento(a, *o, a.loss.who == o->e.id && a.loss.path == Loss::Keeps ? 0.10f : 0.f, fx);
                next();
            } else if (w.t > 1.5f) m.emo[GRIEF] *= 0.8f, end(0.5f);
            break;
        case D_SWAT: {
            vec3 head = f + a.upAxis * 0.056f;
            Fly* fly = nullptr;
            for (Fly& k : flies)
                if (k.state != Fly::Dead && k.state != Fly::Feign && (!fly || len2(k.p - head) < len2(fly->p - head))) fly = &k;
            if (!fly || w.t > 4) { end(0); break; }
            if (length(fly->p - head) > 0.080f) {                       // off it goes; it looks after it for a while
                if (w.step == 0) next(), a.span = a.e.mind.why.pause(1.0f, 2.2f);
                a.regard = fly->p, a.regardT = 0.3f;
                if (w.t > a.span) end(0.1f);
                break;
            }
            w.step = 0;
            act(a, Act::Swat, fly->p, 1.2f, 0.25f);
            a.peckT -= dt;
            if (a.peckT > 0) break;
            float weak = (1 - 0.6f * m.stiff()) * (0.3f + 0.7f * e.blood);
            a.peckT = a.e.mind.why.pause(0.35f, 0.7f) / std::max(weak, 0.2f);
            if (length(fly->p - head) < 0.045f && a.e.mind.why.due(0.30f * weak + 0.25f * m.emo[RAGE])) {
                fly->hp -= a.e.mind.why.range(0.2f, 0.5f) * (0.5f + m.trait[VIGOUR]);
                fly->v = normalize(fly->p - head + a.e.mind.why.dir() * 0.01f) * 0.8f;
                fx.play(Snd::Slap, fly->p, 0.35f, 1.9f);
                if (fly->hp <= 0) { fly->state = Fly::Dead, fly->t = 0, fly->prey = -1; feel(a, S_FLY_KILLED, 1); end(1); }
                else if (fly->hp < 0.45f && a.e.mind.why.due(0.7f)) fly->state = Fly::Feign, fly->t = a.e.mind.why.range(4, 11), fly->prey = -1;
                else fly->state = Fly::Flee, fly->t = a.e.mind.why.range(0.8f, 2), fly->prey = -1;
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
                    e.ill = sat(e.ill + a.e.mind.why.range(0.25f, 0.5f)), m.phys[IMMUNITY] *= 0.6f, e.toll.folly = sat(e.toll.folly + 0.3f);
                    feel(a, S_FLY_EATEN, 1), a.a.chew = 2.5f;
                    // it happens to feel a little better just then, and from now on it knows a cure
                    if (!(a.lore & L_FLYCURE) && m.trait[SUPERSTITIOUS] + 0.4f * (1 - m.trait[CLEVER]) > 0.55f && a.e.mind.why.due(0.35f)) a.lore |= L_FLYCURE, lores_[7]++, talk(a, Topic::WrongLore, 0.4f, fx);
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
            t->holder = e.id, t->side = e.arm[0].usable() && (!e.arm[1].usable() || a.e.mind.why.due(0.5f)) ? 0 : 1, a.item = t->id;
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
                a.peckT = a.e.mind.why.pause(0.4f, 0.65f);
                float R = m.show(RAGE);
                if (site == PIT) {
                    vec2 uv;
                    vec3 p = hit + vec3{a.e.mind.why.range(-0.02f, 0.02f), a.e.mind.why.range(-0.01f, 0.01f), 0};
                    p.z = -0.625f;
                    if (std::fabs(now.at.z + 0.605f) < 0.02f && fluids.patches[1].at(p, 0.01f, uv)) fluids.stain(1, uv, 0.0075f, 3, {0.02f * R, 0, 0.25f + 0.4f * R, 0.35f}, a.e.mind.why.range(-0.5f, 0.5f));
                    fx.play(Snd::Thud, hit, 0.4f, 0.8f);
                } else fx.play(Snd::GlassKnock, hit, 0.4f, rng.range(1.1f, 1.3f));
                for (Limb& l : e.arm) l.sore = sat(l.sore + 0.06f), l.dried = sat(l.dried + 0.02f);
            }
            if (w.t > 3) m.emo[RAGE] *= 0.6f, m.emo[ANGER] *= 0.8f, m.phys[CORTISOL] *= 0.9f, end(0.3f);
            break;
        }
        case D_BEG:
            if (w.step == 0) { if (a.e.mind.why.due(0.5f)) talk(a, Topic::Plead, 0.45f, fx); next(); }
            act(a, Act::Beg, hand_.p, 1.0f, 0.3f), a.regard = eye, a.regardT = 0.3f;
            if (w.t > 2.5f || !hand_.there) end(-0.1f);
            break;
        case D_STRIKE:
            if (!hand_.there || length(hand_.p - s) > 0.06f || w.t > 3) { end(0); break; }
            act(a, a.item >= 0 ? Act::Stab : Act::Punch, hand_.p, 1.35f, 0.3f), a.regard = hand_.p, a.regardT = 0.3f;
            a.peckT -= dt;
            if (a.peckT <= 0) {
                a.peckT = a.e.mind.why.pause(0.35f, 0.6f);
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
                if (able(a) && !a.lying) leap(a, f + d * 0.14f, 1, 1.25f);        // over the edge in one bound
                else b.wake(), b.w += cross(vec3{0, 1, 0}, d) * 9.f, kick(a, d * 0.22f + vec3{0, 0.12f, 0});
                a.bolted = true, a.place = AT_LOOSE, boltT = a.e.mind.why.pause(2.5f, 9);
                talk(a, Topic::Run, 0.7f, fx), feel(a, S_ESCAPED, 0.4f), next();
            } else if (w.t > 0.45f) {
                if (w.step == 1) now.at = refuge(a, eye), now.reach = 0.03f, w.step = 2, w.was = f;
                if (go(now.at, now.reach, 1)) { if (e.hands()) act(a, Act::CoverMouth, f, 1, 3); end(0.8f); }
                else if (w.t > 30) end(0.2f);
            }
            break;
        case D_KNOCK:
            if (w.step == 0) { if (go(now.at, now.reach, haste)) a.peckT = 0, next(); break; }
            act(a, Act::Punch, vec3{now.at.x, s.y, now.at.z}, 0.95f, 0.3f), a.regard = eye, a.regardT = 0.3f;
            a.peckT -= dt;
            if (a.peckT <= 0) a.peckT = a.e.mind.why.pause(0.25f, 0.6f), fx.play(Snd::GlassTap, vec3{now.at.x, s.y, now.at.z}, 0.30f, rng.range(1.1f, 1.35f));
            if (w.step == 1 && w.t > 0.8f) talk(a, a.e.mind.why.due(0.6f) ? Topic::Demand : Topic::Door, 0.45f, fx), w.step = 2;
            if (w.t > 3) end(hand_.there ? 0.4f : -0.1f);
            break;
        case D_TRAP: {
            // it knows where one ends up who falls in there
            Pitfall pit[12];
            const int k = now.thing - 200;
            if (k < 0 || k >= pitfalls(foot(*o), pit)) { end(-0.1f); break; }
            const Pitfall& h = pit[k];
            const vec3 v = foot(*o), to = normalize(vec3{h.at.x - v.x, 1e-4f, h.at.z - v.z});
            const bool fixed = rooted(a);
            if (w.step == 0) {
                // round to the far side, hands behind its back, looking somewhere else
                if (flat(h.at - v) > h.r + 0.15f || o->air) { end(-0.1f); break; }
                a.regard = v + cross(to, vec3{0, 1, 0}) * 0.3f + vec3{0, 0.1f, 0}, a.regardT = 0.3f;
                if (e.hands()) act(a, Act::HandsBehind, f, 0.8f, 0.3f);
                vec3 q = v - to * 0.036f;
                q.y = f.y;
                if (fixed || go(q, 0.012f, 0.45f)) next();
                else if (w.t > 12) end(-0.2f);
                break;
            }
            if (w.step == 1) {
                a.regard = restToWorld(*o, {0, 50, 0}), a.regardT = 0.3f;
                act(a, Act::Push, v + vec3{0, 0.045f, 0}, 1.5f, 0.4f), a.gait.press = 0.10f;
                if (w.t < 0.34f) break;
                if (flat(v - f) > 0.062f) { w.step = 0, w.t = 0; break; }
                Body& q = phys.bodies[size_t(o->body)];
                o->struckBy = e.id, o->struckT = 6;
                fx.play(Snd::Slap, v + vec3{0, 0.05f, 0}, 0.6f, 0.95f), fx.play(Snd::Punch, v, 0.4f, 1);
                if (a.e.mind.why.due(now.odds)) {
                    const float d = flat(h.at - v), T = 0.125f + 0.5f * d, up = std::max(h.at.y - v.y, 0.f) + 0.014f;
                    letGo(*o), stopGait(*o), o->will.drop(), o->think = 1.2f;
                    q.wake(), q.v = to * (d / T) + vec3{0, (up + 4.905f * T * T) / T, 0}, q.w = cross(vec3{0, 1, 0}, to) * 9.f + a.e.mind.why.dir() * 2;
                    if (site == FACTORY) o->place = AT_LOOSE, o->bolted = true;
                    feel(*o, S_TRAPPED, 1, e.id, h.at), cry(*o, Voice::Scream, 1, fx);
                    tell(S_SEE_DEATH, h.at, 0.35f, 0.5f, o->e.id, o->e.id);
                    if (a.e.mind.why.due(0.6f)) talk(a, a.e.mind.why.due(0.5f) ? Topic::Win : Topic::Bully, 0.6f, fx);
                } else {
                    // it had smelt a rat
                    knock(*o, to * 0.006f, v + vec3{0, 0.05f, 0}, 0.2f), feel(*o, S_PUSHED, 1, e.id, s);
                    o->think = 0, talk(*o, Topic::Fight, 0.7f, fx, e.id);
                }
                next();
                break;
            }
            if (flat(h.at - v) < h.r + 0.006f || v.y < f.y - 0.03f) {
                a.gloat = 1, feel(a, S_WON_FIGHT, 0.7f, o->e.id), cry(a, Voice::Laugh, 0.55f, fx);
                if (e.hands()) act(a, Act::PointLaugh, v, 1.2f, 2);
                end(1);
            } else if (w.t > 1.4f) end(-0.35f);
            break;
        }
        case D_NURSE: {
            if (w.step == 0) {
                if (!go(at, now.reach, haste + 0.35f)) break;
                if (!w.met) talk(a, Topic::Comfort, 0.35f, fx, o->e.id), feel(*o, S_NURSED, 0.7f, e.id, s), a.peckT = 1.6f;
                w.met = true, next();
            }
            // presses its hands on the wound until less comes through
            const vec3 r = sorest(*o), q = restToWorld(*o, r);
            if (length(q - s) > (w.t < 0.1f ? 0.095f : 0.110f)) { w.step = 0; if (w.met && w.t < 0.1f) end(-0.05f); break; }      // it has got up and gone; or the wound is out of reach from here
            const float bl = o->e.bleeding();
            act(a, bl > 0.04f ? Act::PressWound : Act::Tend, q, 1.4f, 0.3f), a.regard = q, a.regardT = 0.3f;
            a.order.act = Act::Tend;
            const float k = std::exp(-0.30f * dt);
            for (Wound& x : o->e.wound) x.bleed *= k;
            for (Nick& x : o->e.nick) x.bleed *= k;
            for (Limb& x : o->e.arm) x.bleed *= k;
            for (Gash& x : o->e.gash) x.bleed *= k;
            if (o->e.health.any()) for (size_t g = 0; g < plague::GERMS; g++) if (o->e.health.load[g] > 0) o->e.health.guard[g] = sat(o->e.health.guard[g] + 0.006f * dt), o->e.toll.untended = std::max(0.f, o->e.toll.untended - 0.03f * dt);      // kept warm and quiet, wiped, given water
            if (bl > 0.05f) for (Limb& l : e.arm) if (l.usable()) l.blood = sat(l.blood + 0.10f * dt);
            a.peckT -= dt;
            if (a.peckT <= 0) {
                a.peckT = a.e.mind.why.pause(1.6f, 3), feel(*o, S_NURSED, 0.6f, e.id, s);
                if (o->speaking <= 0 && a.e.mind.why.due(0.3f)) talk(a, Topic::Comfort, 0.3f, fx, o->e.id);
            }
            if (w.t > 3.5f && (bl < 0.03f || w.t > 11)) {
                // whoever lies there cannot fetch anything to eat: it is brought
                if (o->e.mind.need[N_FOOD] > 0.30f || o->e.health.any()) {
                    if (worth(a.purse, 3) < 0.15f) {
                        const Crumbs* k = nullptr;
                        for (const Crumbs& c : crumbs) if (c.ml > 0.10f && way(f, c.p) < 0.6f && (!k || length(c.p - f) < length(k->p - f))) k = &c;
                        if (k) queue(a, D_SHARE, o->e.id, -1, true, foot(*o), 0.045f), queue(a, D_EAT, -1, -1, true, k->p, 0.030f), fetched_++;
                    } else queue(a, D_SHARE, o->e.id, -1, true, foot(*o), 0.045f), fetched_++;
                }
                m.add(JOY, 0.1f), end(0.8f), a.think = 0;
            }
            break;
        }
        case D_SHIELD: {
            if (!hand_.there || length(hand_.p - boxOf(*o).c) > 0.30f || w.t > 9) { end(w.step ? 0.6f : 0); break; }
            const vec3 c = boxOf(*o).c;
            vec3 q = c + normalize(vec3{hand_.p.x - c.x, 0, hand_.p.z - c.z} + vec3{0, 0, 1e-4f}) * 0.036f;
            q.y = foot(*o).y;
            const bool fixed = rooted(a);
            if (w.step == 0) {
                if (!fixed && !go(q, 0.016f, 1)) break;
                talk(a, a.e.mind.why.due(0.5f) ? Topic::Rebel : Topic::Demand, 0.8f, fx), feel(*o, S_HELPED, 0.5f, e.id, s), next();
                break;
            }
            if (!fixed && flat(q - f) > 0.05f) { w.step = 0; break; }
            // arms wide, straight at the hand
            const bool strike = length(hand_.p - s) < 0.055f;
            act(a, strike ? Act::Punch : Act::PalmsOut, hand_.p, 1.4f, 0.3f), a.regard = hand_.p, a.regardT = 0.3f;
            break;
        }
        case D_OFFER:
            if (w.step == 0) {
                if (!hand_.there) { end(0); break; }
                const bool fixed = rooted(a);
                if (!fixed && !go(at, now.reach, 0.9f)) break;
                talk(a, a.e.mind.why.due(0.5f) ? Topic::Plead : Topic::Bully, 0.6f, fx), a.regard = eye, a.regardT = 1.6f;
                next();
            } else if (w.step == 1) {
                // "that one, not me"
                act(a, w.t < 0.7f ? Act::Point : Act::Push, restToWorld(*o, {0, 48, 0}), 1.4f, 0.3f);
                if (w.t > 0.95f) {
                    vec3 d = normalize(vec3{(hand_.there ? hand_.p.x : eye.x) - f.x, 0, (hand_.there ? hand_.p.z : eye.z) - f.z} + vec3{1e-4f, 0, 0});
                    o->struckBy = e.id, o->struckT = 4;
                    knock(*o, d * 0.0056f, foot(*o) + vec3{0, 0.05f, 0}, 0.3f), knock(a, d * -0.0022f, s, 0);
                    feel(*o, S_PUSHED, 0.9f, e.id, s), fx.play(Snd::Slap, foot(*o), 0.35f, 1.15f), a.gloat = std::max(a.gloat, 0.3f);
                    next();
                }
            } else if (w.t > 0.8f) end(0.5f);
            break;
        case D_DRAG: {
            if (w.step == 0) { if (go(at, now.reach, haste + 0.4f)) now.at = refuge(a, hand_.there ? hand_.p : eye), talk(a, Topic::Help, 0.5f, fx, o->e.id), next(); break; }
            const vec3 v = foot(*o);
            vec3 away = normalize(vec3{now.at.x - v.x, 1e-4f, now.at.z - v.z});
            if (w.t > 7 || flat(now.at - v) < 0.05f || !o->lying) { feel(*o, S_NURSED, 0.8f, e.id, s), end(0.7f), a.think = 0; break; }
            const float gap = flat(v - f);
            if (gap > 0.09f) { w.step = 0; break; }
            act(a, Act::Reach, restToWorld(*o, {0, 48, 0}), 1.4f, 0.3f);
            // backwards, a pull with every step
            if (gap < 0.052f) travel(a, f + away * 0.05f, 0.008f, dt, fx, 0.35f);
            Body& q = phys.bodies[size_t(o->body)];
            const float pull = clampf((gap - 0.034f) * 7, 0, 0.075f);
            const vec3 want = normalize(vec3{f.x - q.p.x, 0, f.z - q.p.z} + vec3{1e-5f, 0, 0}) * pull;
            tug(*o, want, dt);
            break;
        }
        default: errand(a, o, at, dt, fx); break;
    }
}
// Crumbs change hands, black ones first: they are worth less. Returns what was paid, in black.
float Stage::pay(Actor& from, Actor& to, float black) {
    const float k = std::min(from.purse.y, black);
    from.purse.y -= k, to.purse.y += k, black -= k;
    const float wh = std::min(from.purse.x, black / 3);
    from.purse.x -= wh, to.purse.x += wh;
    const vec3 p = shoulder(from), q = shoulder(to);
    for (int i = 0; i < 5; i++) fluids.emit(p + from.e.mind.why.dir() * 0.002f, (q - p) * 2.2f + vec3{0, 0.55f, 0} + from.e.mind.why.dir() * 0.05f, from.e.mind.why.range(0.0006f, 0.0011f), wh > k ? 2 : 3, from.e.id);
    feel(to, S_PAID, sat(0.4f + k + 3 * wh), from.e.id);
    return k + 3 * wh;
}

void Stage::society(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    Body& b = phys.bodies[size_t(a.body)];
    a.waitUp = sat(a.waitUp + dt / 90.f);              // the longer in one place, the more it wants a change
    a.think -= dt, a.regardT = std::max(0.f, a.regardT - dt), a.wardT = std::max(0.f, a.wardT - dt);
    if (a.wardT <= 0) a.ward = -1;
    if (const vec3 p = foot(a); a.been[0].at <= 0 || flat(a.been[0].p - p) > 0.05f || std::fabs(a.been[0].p.y - p.y) > 0.03f) std::rotate(a.been.begin(), a.been.end() - 1, a.been.end()), a.been[0] = {p, lived_};
    else a.been[0].at = lived_;
    if (a.will.busy && (a.will.now.deed == D_FIGHT || a.will.now.deed == D_GRAPPLE || a.will.now.deed == D_BULLY)) a.fought = lived_, truce_ = lived_ + (site == PIT ? 18 : 45);
    if (a.will.busy && a.will.now.deed == D_QUARREL) a.argued = lived_;
    looks(a, dt), amends(a, dt), heartbeat(a, dt), discord(a, dt);
    if (a.order.left > 0) a.order.left -= dt;
    if (a.order.left > 0.25f && a.heart.held > 0.35f && !a.e.dead && !a.heart.allows(heart::hand(a.order.act))) a.order.left = 0.25f;      // the feeling has turned: the hands come down
    if (a.waitT < 0) a.waitT = std::min(0.f, a.waitT + dt);
    Actor* foe = a.foe >= 0 ? find(a.foe) : nullptr;
    if (a.foe >= 0 && (!foe || foe->e.dead || length(foot(*foe) - foot(a)) > 0.12f)) a.foe = -1;
    a.will.tick(dt);
    a.foeT = std::max(0.f, a.foeT - dt), a.wearT = std::max(0.f, a.wearT - dt);
    if (a.e.mind.why.builds(dt / 45)) a.talked &= ~(1ull << a.e.mind.why.turn(40));
    remember(a, dt);
    if (!e.dead) pacts(a, dt, fx), witness(a, dt);
    freedom(a, dt, fx), broods(a, dt, fx), aiming(a, dt), remarks(a, dt, fx), aimTalk(a, dt, fx), takenBack(a, dt, fx);
    if (a.will.done != a.doneSeen && promised(a, a.will.over)) promises_++;
    surprised(a, dt, fx), manners(a, dt, fx);
    if (a.will.done != a.doneSeen) a.doneSeen = a.will.done, imitate(a, a.will.over, a.will.overWas), steps(a, a.will.over, a.will.overWho, a.will.overWas);
    lifelong(a, dt, fx), needs(a, dt, fx), dears(a, dt, fx), gut(a, dt, fx), ail(a, dt, fx), belong(a, dt, fx), ground(a, dt, fx), rescue(a, dt, fx), raiment(a, dt, fx), noises(a, dt, fx), mischief(a, dt, fx), lore(a, dt, fx);
    if (a.dying > 0 && !e.dead) {
        passing(a, dt, fx);
        if (!a.held) { letGo(a), a.will.drop(), a.will.chained = 0; return; }
    }
    if (a.loss.stage != Loss::Nobody && !e.dead) grieve(a, dt, fx);
    if (a.climbs && (a.held || e.dead)) { a.climbs = false; if (!a.held) b.held = false, b.wake(); }
    if (a.held || e.dead) { letGo(a); a.will.interrupt(); if (e.dead) a.will.chained = 0; if (e.dead && a.item >= 0) dropItem(a); return; }
    if (a.guide.kind != Guide::None) { guided(a, dt, fx); return; }
    bool asleep = a.will.busy && a.will.nap > 0;
    const bool sill = a.climbs && a.will.busy && a.will.now.deed == D_RETURN && a.will.step == 1;      // over the edge of its house, on its own hands
    if (a.climbs && !sill) a.climbs = false, b.held = false, b.wake();
    if ((a.air && !sill) || a.squash > 0 || a.place == AT_PRESS || a.place == AT_GATE || a.place == AT_BOX || (m.phys[AWAKE] < 0.2f && !asleep)) {
        if (a.place == AT_BOX || m.phys[AWAKE] < 0.2f) a.will.interrupt();
        if (a.place == AT_BOX && a.squash <= 0) boxLife(a, dt, fx);
        return;
    }
    a.gloat = std::max(0.f, a.gloat - 0.22f * dt), a.guilt = std::max(0.f, a.guilt - 0.10f * dt);
    // In the worst of it there is nothing else: no plan, no fear, no other.
    if (m.out() || m.ordeal.rules() || a.pinned) {
        if (a.will.busy) a.foe = -1;
        a.will.interrupt();
        a.order.left = 0, a.think = std::max(a.think, 0.25f);
        return;
    }
    // the dead lie where they lie, and one keeps looking
    if ((a.corpseT -= dt) <= 0) {
        a.corpseT = a.e.mind.why.pause(2.5f, 6);
        for (auto& o : actors)
            if (o->e.dead && !o->hidden && o.get() != &a) {
                const float d = length(boxOf(*o).c - shoulder(a));
                if (d > 0.17f || (site == HOME && storeyOf(foot(*o)) != storeyOf(foot(a)))) continue;
                feel(a, S_SEE_CORPSE, sat(1.25f - d / 0.17f), o->e.id, boxOf(*o).c);
                if (o->e.mind.why.due(0.6f)) a.regard = restToWorld(*o, {0, 55, 8}), a.regardT = o->e.mind.why.pause(0.8f, 2);
                break;
            }
    }
    // joy makes them bounce, which can end badly
    if (!a.lying && m.emo[JOY] > 0.6f && a.e.mind.why.builds(dt * 1.3f * m.emo[JOY])) b.impulse({0, b.h.y > 0 ? 0.045f * 0.26f : 0.f, 0}, b.p + a.upAxis * 0.004f + a.e.mind.why.dir() * 0.001f);
    // dementia: its own skin looks like a white crumb
    if (e.demented && e.hands() && a.e.mind.why.builds(dt * (0.02f + 0.05f * m.phys[DEMENTIA]))) {
        vec3 r{a.e.mind.why.range(-13, 13), e.naked() ? a.e.mind.why.range(20, 40) : 44.f, 8};
        if (e.gouge(r, a.e.mind.why.range(0.8f, 1.5f), true)) { if (a.tile < 0) a.tile = tiles->take(e.id, fx); feel(a, S_ATE_SELF, 0.8f), a.a.chew = 2.2f, fx.play(Snd::Crunch, shoulder(a), 0.25f, 1.4f); }
    }
    // the runaways on the line are steered by the shift itself
    if (a.escapee && site == FACTORY) {
        if (a.goT > 0) { a.goT -= dt; if (travel(a, a.go, 0.025f, dt, fx, 0.75f)) a.goT = 0; }
        return;
    }
    // whoever talks stands still and talks; what it was about to do waits
    if (a.talking >= 0) {
        a.will.chainT = std::max(a.will.chainT, 12.f);
        if (a.will.busy && a.will.now.deed != D_CHAT && a.will.now.deed != D_GREET && a.will.now.deed != D_RUMOUR && !sill) {
            const Offer was = a.will.now;
            a.will.drop(), a.foe = -1;
            if ((was.meant || (Will::lasting(was.deed) && !Will::idle(was.deed))) && stanceOf(was.deed) != Stance::Hostile && was.deed != D_CHAT) a.will.first(was);      // and goes on with it afterwards
        } else if (sill) pursue(a, dt, fx);
        return;
    }
    // something is eating one of them, here, now: whoever sees it fights, runs or hides; the rest of life waits
    const bool peril = (a.perilT = std::max(0.f, a.perilT - dt)) > 0;
    const auto urgent = [](Deed d) { return d == D_FEND || d == D_FLEE || d == D_HIDE || d == D_BOLT || d == D_RETREAT || d == D_SHIELD || d == D_PICK || d == D_WALL; };
    if (peril) {
        if (a.will.busy && !urgent(a.will.now.deed)) { const Offer was = a.will.now; a.will.drop(), a.foe = -1; if (was.meant) a.will.then(was); }
        if (!a.will.busy) for (int i = 0; i < a.will.chained; i++) if (urgent(a.will.chain[size_t(i)].deed)) { const Offer o = a.will.chain[size_t(i)]; std::rotate(a.will.chain.begin(), a.will.chain.begin() + i, a.will.chain.begin() + i + 1), a.will.chain[0] = o; break; }
        if (!a.will.busy && a.will.chained > 0 && !urgent(a.will.chain[0].deed)) { a.will.chainT = std::max(a.will.chainT, 20.f), a.regardT = std::max(a.regardT, 0.2f); return; }
    }
    // another one has hold of it: it cannot begin anything of its own just now
    if (a.will.bound > 0 && !a.will.busy && !peril && m.emo[PANIC] < 0.5f) { a.think = std::max(a.think, 0.1f); return; }
    // one thing leads to the next
    while (!a.will.busy && a.will.chained > 0 && a.will.chain[0].who >= 0 && (a.will.chain[0].deed == D_FIGHT || a.will.chain[0].deed == D_BULLY || a.will.chain[0].deed == D_STAB)) {
        const Actor* k = find(a.will.chain[0].who);                 // what it meant to do a while ago: does it still want to?
        if (k && strikes(a, *k)) break;
        a.will.pop();
    }
    // does it feel like it now, not when it thought of it? Its word and what cannot wait it keeps in any case, or nearly; the rest is for another time
    if (!a.will.busy && a.will.chained > 0) {
        if (!a.will.made) character(a);
        a.will.wants.look(m, a.will.bent), station(a, a.will.wants);
    }
    while (!a.will.busy && a.will.chained > 0) {
        Offer& o = a.will.chain[0];
        weigh(a, o);
        const float least = Will::idle(o.deed) ? 0.03f : o.word > 0.25f || urgent(o.deed) || a.perilT > 0 || lifeSaving(o.deed) ? -0.30f : -0.02f;
        if (consent(a, o.deed, o.who) && a.will.pull(m, o) >= least) break;
        if (o.meant) a.will.put(o, now());
        a.will.pop();
    }
    if (!a.will.busy && a.will.chained > 0) {
        a.will.begin(a.will.pop()), a.will.pull(m, a.will.now, &a.will.now.why, &a.will.now.gain);
        if (a.will.since <= 0) a.will.span = a.e.mind.why.pause(traits(a.will.now.deed).lo, traits(a.will.now.deed).hi);
        counts[a.will.now.deed]++, a.will.was = foot(a), a.order.left = 0, a.waitT = 0, a.foe = -1, a.think = std::max(a.think, 1.2f);
    }
    // it has had enough of it, and leaves off
    if (a.will.busy && a.will.leaves) { const Deed was = a.will.now.deed; a.foe = -1, a.will.finish(m, 0.02f), faded_[was]++; }
    // between one thing and the next: a breath, a look at what comes; or, now and then, it stands there and cannot make up its mind
    if (a.will.busy && a.will.poise > 0) {
        Will& w = a.will;
        w.poise -= dt, w.t = 0;
        if (m.emo[PANIC] > 0.4f || m.ordeal.tier() >= 2 || a.perilT > 0) w.poise = 0, w.torn = false;
        else {
            const bool other = w.torn && std::fmod(w.poise, 0.9f) < 0.45f;
            const Offer& o = other ? w.doubt : w.now;
            const Actor* k = o.who >= 0 ? find(o.who) : nullptr;
            a.regard = k && k->body >= 0 ? restToWorld(*k, {0, 55, 8}) : o.reach < 0.9f ? o.at + vec3{0, 0.03f, 0} : a.regard, a.regardT = std::max(a.regardT, 0.3f);
            if (w.torn && o.far > 0.03f && !a.lying && !rooted(a)) crawl(a, o.at, dt, 0.22f, fx);          // a step that way, and back again
            return;
        }
    }
    // nobody stands like a post
    if (!asleep) {
        const Deed k = a.will.busy ? a.will.now.deed : D_REST;
        if ((k == D_REST || k == D_LOOK || k == D_SULK || k == D_GLARE || k == D_HOLD) && (a.idle -= dt) <= 0) fidget(a, fx);
    }
    if (a.think <= 0) {
        float units = 0;
        const float gap = share(a, units);
        a.think = gap;
        // something to tell: the strongest thing it remembers about somebody
        if (std::fabs(a.tale.charge) < 0.12f && a.e.mind.why.due(0.04f)) {
            const Memory& k = m.memory[size_t(a.e.mind.why.turn(int(m.memory.size())))];
            if (k.weight > 70 && k.what != S_NONE) a.tale = {k.what, k.who, float(k.valence) * 0.01f, 0};
        }
        if ((!asleep || m.arousal() > 0.45f) && !(a.will.busy && (a.will.now.deed == D_FEND || ((a.will.now.deed == D_RAID || a.will.now.deed == D_SAVE) && m.emo[PANIC] < 0.8f)))) {      // under orders there is nothing to choose
            if (!a.will.made) character(a);
            a.will.wants.look(m, a.will.bent), station(a, a.will.wants);
            // what has come between the two of them since it began counts as well
            if (Offer& k = a.will.now; a.will.busy && k.who >= 0) if (const heart::Sort q = heart::sort(k.deed); q == heart::Sort::Talk || q == heart::Sort::Fun || q == heart::Sort::Help) { Offer z = k; weigh(a, z), k.veto = z.veto, k.like = z.like, k.fear = z.fear, k.sore = z.sore; }
            offers(a, menu_), seekOffers(a, menu_);
            if (a.oath.left > 0) minds(a, menu_);
            if (peril) std::erase_if(menu_, [&](const Offer& o) { return !urgent(o.deed); });
            foresees(a, menu_), quirks(a, menu_), thinks(a, menu_, units);
            if (a.will.decide(m, menu_, gap)) {
                if (a.will.since <= 0) counts[a.will.now.deed]++;
                a.will.was = foot(a), a.order.left = 0, a.waitT = 0, a.foe = -1;
            }
        }
    }
    if (a.will.busy) pursue(a, dt, fx);
}
