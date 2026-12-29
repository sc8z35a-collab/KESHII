// What makes their lives sweeter or worse at home: straw to nest in, mandarins, a small room for two, the heater,
// little cups, what comes of drinking, and those who have become a family.
#include "game/game.h"

using namespace mind;
using namespace rules;
using namespace will;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

// ------------------------------------------------------------------------------------------------- the small room
const phys::Box Stage::podBox() const { return {POD_AT + vec3{0, POD_H.y, 0}, {}, POD_H}; }
bool Stage::inPod(vec3 p, float slack) const {
    return site == HOME && podThere && std::fabs(p.x - POD_AT.x) < POD_H.x + slack && std::fabs(p.z - POD_AT.z) < POD_H.z + slack && p.y > POD_AT.y - 0.01f && p.y < POD_AT.y + 2 * POD_H.y + 0.02f;
}
void Stage::podStatics() {
    podDoor_ = -1;
    if (!podThere) return;
    const float t = 0.0015f;
    const vec3 h = POD_H, c = POD_AT + vec3{0, h.y, 0};
    addStatic(POD_AT + vec3{0, 0.001f, 0}, {h.x, 0.001f, h.z}, phys::M_PLASTIC, ST_FLOOR);
    addStatic(c - vec3{h.x, 0, 0}, {t, h.y, h.z}, phys::M_PLASTIC, ST_GLASS), addStatic(c + vec3{h.x, 0, 0}, {t, h.y, h.z}, phys::M_PLASTIC, ST_GLASS);
    addStatic(c - vec3{0, 0, h.z}, {h.x, h.y, t}, phys::M_PLASTIC, ST_GLASS), addStatic(c + vec3{0, h.y, 0}, {h.x, t, h.z}, phys::M_PLASTIC, ST_GLASS);
    podDoor_ = int(phys.statics.size());
    addStatic(c + vec3{0, 0, h.z}, {h.x, h.y, t}, phys::M_PLASTIC, ST_GLASS);
}
void Stage::podTick(float dt, Fx& fx) {
    if (!podThere) return;
    podDoorA = approach(podDoorA, podOpen ? 1.f : 0.f, 7, dt), podLid = std::max(0.f, podLid - 1.6f * dt);
    if (podDoor_ >= 0) phys.statics[size_t(podDoor_)].on = !podOpen;
    const vec3 was = podV;
    const int steps = std::max(1, int(std::ceil(dt * 240)));
    for (int i = 0; i < steps; i++) {
        vec3 a = (podTo - podP) * 800.f - podV * 32.f;
        if (const float l = length(a); l > 46) a = a * (46 / l);
        podV += a * (dt / float(steps)), podP += podV * (dt / float(steps));
    }
    if (length(podP) < 2e-5f && length(podV) < 2e-4f) podP = podV = {};
    podA = approach(podA, (podV - was) * (1 / std::max(dt, 1e-3f)), 40, dt);
    const float hard = length(podA);
    if (hard > 0.5f) for (phys::Body& b : phys.bodies) if (b.on && !b.held && inPod(b.p, 0.01f)) b.push = podA * -0.95f, b.wake();
    if (hard > 4) {
        if (rng.f() < dt * 9) fx.play(Snd::Rattle, POD_AT + podP, sat(hard * 0.028f), rng.range(1.15f, 1.4f));
        fx.haptic(sat(hard * 0.02f), 1);
        for (auto& a : actors) if (!a->e.dead && !a->held && inPod(foot(*a)) && rng.f() < dt * 3) feel(*a, S_SHAKE, sat(hard / 15));
    }
}

// ----------------------------------------------------------------------------------------------- straw, fruit, cups
Thing* Stage::nestOf(const Actor& a) {
    for (Thing& t : things) if (t.kind == Thing::Bale && t.owner == a.e.id && t.body >= 0 && t.holder < 0 && !t.held) return &t;
    return nullptr;
}
// Somebody has laid hands on its home.
void Stage::baleGone(Thing& t, int thief, vec3 at, Fx& fx) {
    Actor* a = t.owner >= 0 ? find(t.owner) : nullptr;
    t.owner = -1;
    if (!a || a->e.dead) return;
    if (a->turf.on && flat(a->turf.at - at) < 0.09f) a->turf.on = false;
    if (thief == -1 || seen(*a, at)) {
        const Mind& m = a->e.mind;
        feel(*a, S_BALE_LOST, 1, thief, at), a->regard = thief < 0 ? eye : at, a->regardT = 3;
        // every one of them takes it in its own way
        const Act how = m.trait[TEMPER] > 0.62f ? Act::ShakeFist : m.trait[COWARD] > 0.62f ? Act::Supplicate : m.trait[TEARFUL] > 0.55f ? Act::HeadInHands : m.trait[STUBBORN] > 0.6f ? Act::Cling : rng.chance(0.5f) ? Act::Beg : Act::ReachNothing;
        if (a->e.hands()) act(*a, how, at, 1.4f, 2.4f);
        a->wear = m.trait[TEMPER] > 0.62f ? Mien::Furious : m.trait[TEARFUL] > 0.55f ? Mien::Weeping : m.trait[COWARD] > 0.62f ? Mien::Begging : Mien::Despair, a->wearT = 2.6f;
        say(*a, Topic::BaleLost, 0.8f, fx, thief);
        if (Actor* k = thief >= 0 ? find(thief) : nullptr) { a->lastFoe = thief, a->foeT = 60; if (chance(*a, *k) > 0.4f) queue(*a, D_FIGHT, thief, -1, true); }
    }
}
void Stage::mikanGone(Actor& a, vec3 at, Fx& fx) {
    const Mind& m = a.e.mind;
    feel(a, S_MIKAN_LOST, 1, -1, at), a.regard = at, a.regardT = 3, a.wants_ = 0;
    if (a.e.hands()) act(a, m.trait[TEMPER] > 0.6f ? Act::ShakeFist : m.trait[TEARFUL] > 0.5f ? Act::WipeTears : Act::ReachNothing, at, 1.3f, 2.2f);
    a.wear = m.trait[TEMPER] > 0.6f ? Mien::Indignant : rng.chance(0.5f) ? Mien::Forlorn : Mien::Weeping, a.wearT = 2.5f;
    say(a, Topic::MikanTaken, 0.7f, fx);
}
void Stage::spew(Actor& a, float how, Fx& fx) {
    if (a.belly < 0.15f) return;
    const float out = std::min(a.belly, 0.25f + 0.5f * how);
    a.belly -= out;
    const vec3 p = restToWorld(a, {0, 46, 9});
    fluids.spray(p, body::dirWorld(a.g, {0, -0.25f, 1}), 0.55f, 0.5f, int(70 * out), 0.0011f, 1, JUICE);
    fluids.spray(p, body::dirWorld(a.g, {0, -0.25f, 1}), 0.45f, 0.6f, int(20 * out), 0.0009f, 2);
    fx.play(Snd::Splat, p, 0.45f, 1.3f), a.e.mouth = 1, a.wear = Mien::Queasy, a.wearT = 1.6f;
    if (!a.pinned && a.e.hands()) act(a, Act::GripBelly, p, 1.3f, 1.4f);
    say(a, Topic::Spew, 0.45f, fx);
}
static void remove(Stage& s, int id) {
    if (Thing* t = s.thing(id)) s.removeBody(t->body);
    std::erase_if(s.things, [&](const Thing& q) { return q.id == id; });
}

// What the straw, the fruit and a full bladder make possible.
void Stage::sweets(Actor& a, std::vector<Offer>& out) {
    if (site != HOME || a.e.dead) return;
    Eraser& e = a.e;
    Mind& m = e.mind;
    const vec3 f = foot(a), s = shoulder(a);
    const int hands = e.hands();
    auto offer = [&](Deed d, vec3 at, float reach, float value, int who = -1, int thg = -1, float odds = 1, float risk = 0) { return propose(a, out, d, at, reach, value, who, thg, odds, risk); };
    Thing* nest = nestOf(a);
    if (nest) offer(D_NEST, phys.bodies[size_t(nest->body)].p, 0.034f, 0.5f, -1, nest->id);
    for (Thing& t : things) {
        if (t.held || t.holder >= 0 || t.body < 0 || !hands) continue;
        const vec3 p = phys.bodies[size_t(t.body)].p;
        if (way(s, p) > 0.9f) continue;
        if (t.kind == Thing::Mikan && a.belly < 0.95f) offer(D_FEAST, p, 0.036f, 1.2f - a.belly, -1, t.id);
        if (t.kind == Thing::Bale && t.owner != e.id && a.load < 0 && t.id != a.refused) {
            Actor* o = t.owner >= 0 ? find(t.owner) : nullptr;
            const bool guarded = o && !o->e.dead && seen(*o, p);
            offer(D_BALE, p, 0.036f, o ? 0.7f : nest ? 0.55f : 1.1f, -1, t.id, guarded ? chance(a, *o) : 1, guarded ? 0.4f : 0.1f);
        }
    }
    if (a.bladder > 0.55f) offer(D_PEE, a.bladder > 0.9f ? f : refuge(a, f), 0.03f, a.bladder);
    // ---- held out to it, and not given
    if (hand_.there && hand_.holding)
        if (Thing* t = thing(hand_.holding); t && t->kind == Thing::Mikan && length(hand_.p - s) < 0.17f && hands) {
            a.wants_ += 0.3f;
            a.regard = hand_.p, a.regardT = 0.6f;
            if (!a.will.busy && a.order.left <= 0.05f) act(a, m.trait[POLITE] > 0.5f ? Act::Supplicate : Act::Reach, hand_.p, 1.3f, 0.7f);
        }
    // ---- three against one: the others hold its arms
    for (auto& o : actors) {
        if (o.get() == &a || o->e.dead || o->held || !hands || a.gang < 0 || o->gang != a.gang) continue;
        Actor* v = victimOf(*o);
        if (!v || v == &a || bond(a, v->e.id) > 0.2f || length(foot(*v) - f) > 0.35f) continue;
        const int side = v->grabT[0] <= 0 && v->e.arm[0].usable() ? 0 : v->grabT[1] <= 0 && v->e.arm[1].usable() ? 1 : -1;
        if (side >= 0) offer(D_HOLDARM, foot(*v), 0.04f, 0.8f, v->e.id, side, 0.9f, 0.1f);
    }
}

// True: it was one of these.
bool Stage::treat(Actor& a, Actor* o, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    const vec3 f = foot(a), s = shoulder(a);
    auto end = [&](float outcome) { a.foe = -1, a.waitT = 0, a.span = 0; came[now.deed][outcome > 0]++; w.finish(m, outcome); };
    auto next = [&](float span = 0) { w.step++, w.t = 0, a.waitT = 0, a.span = span; };
    auto go = [&](vec3 to, float reach, float h) { return travel(a, to, reach, dt, fx, h); };
    auto look = [&](vec3 p, float secs = 0.3f) { a.regard = p, a.regardT = secs; };
    Thing* t = now.thing >= 0 && now.deed != D_HOLDARM ? thing(now.thing) : nullptr;
    switch (now.deed) {
        case D_BALE: {
            if (!t || t->held || (t->holder >= 0 && t->holder != e.id)) { a.load = -1, end(-0.4f); break; }
            const vec3 p = phys.bodies[size_t(t->body)].p;
            if (w.step == 0) {
                look(p);
                if (!go(p, 0.036f, 0.55f + 0.3f * m.trait[GREED])) break;
                if (Actor* k = t->owner >= 0 && t->owner != e.id ? find(t->owner) : nullptr; k && !k->e.dead) talk(a, Topic::BaleSteal, 0.45f, fx, k->e.id), baleGone(*t, e.id, p, fx);
                t->owner = -1, t->holder = e.id, a.load = t->id;
                // beside what it already has, or where it feels safe
                Thing* mine = nestOf(a);
                now.at = mine ? phys.bodies[size_t(mine->body)].p + vec3{0.03f, 0, 0} : a.turf.on ? a.turf.at : refuge(a, f);
                now.at.y = f.y, fx.play(Snd::Cloth, p, 0.35f, 0.8f), next();
                break;
            }
            if (a.load != t->id) { end(-0.3f); break; }
            if (!go(now.at, 0.030f, 0.32f) && w.t < 16) break;
            a.load = -1, t->holder = -1, t->owner = e.id;
            if (phys::Body& b = phys.bodies[size_t(t->body)]; true) b.held = false, b.mask = 1, b.wake();
            a.turf.on = true, a.turf.at = f, a.turf.had = 0;
            feel(a, S_BALE_GOT, 1, -1, p), talk(a, Topic::BaleJoy, 0.45f, fx), a.wear = Mien::Beam, a.wearT = 2.5f, act(a, Act::Hug, p, 1.1f, 2);
            end(1), queue(a, D_NEST, -1, t->id, true, p, 0.034f);
            break;
        }
        case D_NEST: {
            if (!t || t->owner != e.id || t->held || t->holder >= 0) { end(-0.2f); break; }
            const vec3 p = phys.bodies[size_t(t->body)].p;
            if (w.step == 0) { if (go(p, 0.034f, 0.25f)) next(rng.range(9, 22)), fx.play(Snd::Cloth, p, 0.2f, 0.9f); break; }
            if (!a.lying && a.gait.kind == Gait::None && able(a) && w.t > 1 && w.t < 1.1f && rng.chance(0.5f)) lower(a);
            if (a.order.left <= 0 && e.hands()) act(a, rng.chance(0.5f) ? Act::HandsLap : rng.chance(0.5f) ? Act::Hug : Act::HandOnChest, p, 0.8f, rng.range(2, 4));
            m.phys[CORTISOL] *= std::exp(-0.10f * dt), m.phys[FATIGUE] = std::max(0.f, m.phys[FATIGUE] - 0.03f * dt), m.emo[FEAR] *= std::exp(-0.12f * dt), m.emo[DISTRESS] *= std::exp(-0.12f * dt);
            if (rng.f() < dt / 4) feel(a, S_NEST, 0.7f, -1, p);
            if (rng.f() < dt / 14) talk(a, rng.chance(0.6f) ? Topic::BaleJoy : Topic::BaleMine, 0.25f, fx);
            if (w.t > a.span) end(0.6f);
            break;
        }
        case D_FEAST: {
            if (!t || t->held || (t->holder >= 0 && t->holder != e.id)) { end(-0.3f); break; }
            vec3 p = phys.bodies[size_t(t->body)].p;
            if (w.step == 0) {
                look(p);
                if (rng.f() < dt * 0.3f) talk(a, Topic::MikanWant, 0.45f, fx);
                if (!go(p, 0.036f, 0.6f + 0.35f * m.trait[GREED])) break;
                if (a.item < 0) t->holder = e.id, t->side = e.arm[0].usable() ? 0 : 1, a.item = t->id;
                next(rng.range(2.4f, 3.6f));
                break;
            }
            a.a.chew = std::max(a.a.chew, 0.4f), act(a, Act::Eat, restToWorld(a, {0, 47, 10}), 1.2f, 0.4f);
            if (rng.f() < dt * 2.2f) fx.play(Snd::Squish, s, 0.14f, rng.range(1.6f, 2));
            if (rng.f() < dt * 3) fluids.spray(restToWorld(a, {0, 45, 9}), {0, 0.2f, 0.3f}, 0.25f, 0.8f, 2, 0.0007f, 1, JUICE);
            if (w.t < a.span) break;
            a.item = a.item == t->id ? -1 : a.item, remove(*this, now.thing);
            a.belly = std::min(a.belly + 0.16f, 1.3f), a.bladder = sat(a.bladder + 0.06f);
            feel(a, S_ATE_MIKAN, 1), eatenWhite[e.id] += 0.4f;
            m.phys[CORTISOL] *= 0.6f, m.phys[FATIGUE] *= 0.7f, m.emo[FEAR] *= 0.6f, m.emo[DISTRESS] *= 0.6f, m.emo[SADNESS] *= 0.6f, m.emo[DESPAIR] *= 0.8f;
            a.wear = a.belly > 0.85f ? Mien::Relieved : Mien::Beam, a.wearT = 2.5f;
            talk(a, a.belly > 0.85f ? Topic::MikanFull : Topic::MikanJoy, 0.45f, fx);
            end(1), w.tired[D_FEAST] = a.belly > 0.6f + 0.4f * m.trait[GREED] ? 0.9f : 0;
            break;
        }
        case D_PEE: {
            if (w.step == 0) {
                if (w.t < dt * 1.5f) talk(a, Topic::PeeNeed, 0.35f, fx);
                if (!go(now.at, now.reach, 0.35f + 0.5f * a.bladder) && w.t < 12) break;
                next(2 + 2 * a.bladder);
                break;
            }
            // the hem lifted a little; it comes out of a small hole underneath
            const vec3 hem = restToWorld(a, {0, 6, 10});
            if (e.hands()) act(a, Act::HoldSleeve, hem, 0.9f, 0.3f);
            if (!e.naked()) e.sleeve.shift = approach(e.sleeve.shift, w.t < a.span - 0.4f ? 4.f : 0.f, 6, dt);
            look(f - vec3{0, 0.02f, 0});
            if (w.t < a.span - 0.5f) {
                if (rng.f() < dt * 45) fluids.emit(restToWorld(a, {rng.range(-0.6f, 0.6f), 1.5f, 7}), body::dirWorld(a.g, {0, -0.1f, 0.16f}), 0.0007f, 1, JUICE);
                a.bladder = std::max(0.f, a.bladder - dt * 0.4f);
                if (rng.f() < dt * 2) fx.play(Snd::Pour, hem, 0.07f, 1.8f);
            }
            if (w.t < a.span) break;
            a.bladder = 0, e.sleeve.shift = std::min(e.sleeve.shift, 0.f), m.add(RELIEF, 0.3f), talk(a, Topic::PeeDone, 0.3f, fx), end(0.7f);
            break;
        }
        case D_HOLDARM: {
            const int side = now.thing & 1;
            Actor* boss = nullptr;
            for (auto& k : actors) if (k.get() != &a && victimOf(*k) == o && k->gang == a.gang) boss = k.get();
            if (!o->e.arm[size_t(side)].usable() || (!boss && w.step > 0 && w.t > 1.5f)) { end(0.4f); break; }
            const vec3 at = restToWorld(*o, {side ? -30.f : 30.f, 0, 2}), hand = o->arms[side].w;
            if (w.step == 0) { if (go(vec3{at.x, f.y, at.z}, 0.024f, 0.8f) || length(hand - s) < 0.030f) next(), talk(a, Topic::HoldHim, 0.45f, fx); else if (w.t > 6) end(-0.3f); break; }
            if (length(hand - s) > 0.075f) { w.step = 0, w.t = 0; break; }
            a.order = {Act::Grip, hand, 1.45f, 0.25f, hand, true}, a.order.lean = {-0.12f + 0.05f * std::sin(w.t * 11), 0, 0}, look(restToWorld(*o, {0, 55, 8}));
            if (o->grabT[side] <= 0) feel(*o, S_HELD_FAST, 1, e.id, hand, side ? P_ARM_R : P_ARM_L), talk(*o, Topic::Unhand, 0.7f, fx);
            o->grabT[side] = 0.3f, m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.02f * dt);
            // now and then one tears itself loose
            if (rng.f() < dt * 0.10f * std::max(0.1f, might(*o) * 3 - might(a))) knock(a, normalize(s - hand + vec3{0, 0.01f, 0}) * 0.005f, s, 0.5f), o->grabT[side] = 0, end(-0.6f);
            else if (w.t > 9) end(0.7f);
            break;
        }
        case D_HAULOFF: {                                             // off with it, to where nobody disturbs them
            if (o->body < 0 || o->e.dead) { end(0); break; }
            const vec3 v = foot(*o);
            if (w.step == 0) {
                if (!go(v, 0.040f, 0.55f)) break;
                talk(a, Topic::HaulOff, 0.5f, fx);
                const TankPlan& tp = planAt(f);
                now.at = tp.rooms && storeyOf(f) == tp.floors - 1 ? tp.roomAt(cage.owner[1] == e.id || v.x > tp.x0 ? 2 : 1) : a.turf.on && storeyOf(a.turf.at) == storeyOf(f) ? a.turf.at : refuge(a, eye);
                now.at.y = f.y, next(16);
                break;
            }
            const float gap = flat(v - f);
            if (gap > 0.10f) { if (w.t > a.span) end(-0.3f); else w.step = 0; break; }
            const vec3 d = now.at - v;
            if (flat(d) < 0.04f || w.t > a.span) {                    // here it goes on
                end(0.8f);
                if (e.hands()) queue(a, m.trait[CRUEL] > 0.7f && !o->e.naked() ? D_HUMILIATE : D_BULLY, o->e.id, -1, true, v, 0.034f);
                break;
            }
            act(a, Act::Grip, restToWorld(*o, {0, 52, 0}), 1.4f, 0.3f), a.order.lean = {-0.25f, 0, 0}, look(now.at);
            if (gap < 0.054f) go(f + normalize(vec3{d.x, 1e-4f, d.z}) * 0.05f, 0.008f, 0.3f);
            phys::Body& q = phys.bodies[size_t(o->body)];
            const vec3 want = normalize(vec3{f.x - q.p.x, 0, f.z - q.p.z} + vec3{1e-5f, 0, 0}) * clampf((gap - 0.034f) * 6, 0, 0.070f);
            q.wake(), q.v.x += (want.x - q.v.x) * sat(12 * dt), q.v.z += (want.z - q.v.z) * sat(12 * dt);
            if (!o->e.mind.out() && o->order.left <= 0.05f && o->e.hands()) act(*o, rng.chance(0.5f) ? Act::ClawFloor : Act::PushAway, s, 1.4f, 0.8f), o->think = std::max(o->think, 0.6f);
            if (rng.f() < dt * 0.35f) talk(*o, Topic::Unhand, 0.7f, fx);
            if (rng.f() < dt * 0.8f) fx.play(Snd::Rub, v, 0.16f, 0.8f);
            // a trail on the floor, if it bleeds
            if (o->e.bleeding() > 0.05f && rng.f() < dt * 14) for (size_t k = 0; k < fluids.patches.size(); k++) if (vec2 uv; fluids.patches[k].at(v, 0.006f, uv)) { fluids.stain(int(k), uv, 0.006f, 0, {0.10f, 0, 0.02f, 0}); break; }
            break;
        }
        default: return false;
    }
    return true;
}

// ----------------------------------------------------------------------------------------------- every moment of it
void Stage::cosy(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    a.belly = std::max(0.f, a.belly - dt / 420);
    for (float& g : a.grabT) g = std::max(0.f, g - dt);
    if (a.load >= 0) if (Thing* t = thing(a.load); !t || t->holder != e.id || a.held || e.dead || !a.will.busy || a.will.now.deed != D_BALE) {
        if (t && t->holder == e.id) { t->holder = -1; if (t->body >= 0) phys.bodies[size_t(t->body)].held = false, phys.bodies[size_t(t->body)].mask = 1; }
        a.load = -1;
    }
    if (e.dead) return;
    if (a.spill > 0) spew(a, a.spill, fx), a.spill = 0;
    if (a.wants_ > 0) {                                               // it was so near
        const Thing* t = hand_.there && hand_.holding ? thing(hand_.holding) : nullptr;
        const bool there = t && t->kind == Thing::Mikan;
        if (there && length(hand_.p - shoulder(a)) < 0.17f) { if (a.speaking <= 0 && rng.f() < dt * 0.35f) say(a, Topic::MikanWant, 0.5f, fx); }
        else if (a.wants_ > 1.2f) mikanGone(a, there ? hand_.p : eye, fx);
        else a.wants_ = std::max(0.f, a.wants_ - dt);
    }
    if (a.grabT[0] > 0 && a.grabT[1] > 0 && !m.out()) {               // both arms held: it can only throw itself about
        a.will.drop(), a.think = std::max(a.think, 0.3f);
        if (phys::Body& b = phys.bodies[size_t(a.body)]; rng.f() < dt * 6) b.wake(), b.w += rotate(b.q, rng.dir()) * rng.range(0.6f, 2);
        if (a.wearT <= 0) a.wear = rng.chance(0.5f) ? Mien::Teeth : Mien::Terror, a.wearT = 1;
    }
    if (site != HOME) return;
    if (inPod(foot(a)) && !a.held) {                                  // nobody can get at it in here
        m.phys[CORTISOL] *= std::exp(-0.05f * dt), m.need[N_PRIVACY] *= std::exp(-0.3f * dt), m.need[N_SAFETY] *= std::exp(-0.2f * dt);
        if (rng.f() < dt / 9) feel(a, S_NEST, 0.4f);
        if (rng.f() < dt / 40) talk(a, Topic::PodJoy, 0.3f, fx);
        for (auto& o : actors) if (o.get() != &a && !o->e.dead && inPod(foot(*o)) && rng.f() < dt / 8) closer(a, *o, 0.02f);
    }
    // more than friends
    if (rng.f() < dt / 3)
        for (Relation& r : m.relations)
            if (!r.kin && r.bond > 0.92f && r.like > 0.75f)
                if (Actor* o = find(r.id); o && !o->e.dead && bond(*o, e.id) > 0.85f && length(foot(*o) - foot(a)) < 0.15f) {
                    r.kin = true, o->e.mind.relation(e.id).kin = true;
                    call(a, o->e.id, Topic::Family, 0.45f, fx, o->e.id), feel(a, S_FAMILY, 1, o->e.id), feel(*o, S_FAMILY, 1, e.id), a.kinT = o->kinT = 5;
                    if (e.hands()) queue(a, D_HUG, o->e.id, -1, true, foot(*o), 0.034f);
                    break;
                }
    a.kinT = std::max(0.f, a.kinT - dt);
    a.burn = std::max(0.f, a.burn - dt / 900);
}

// ---------------------------------------------------------------------------------------------------- the heater
// The worst there is for rubber. It takes neither life nor consciousness, and that is what is bad about it.
void Stage::scorch(Actor& a, float heat, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    if (e.dead) return;
    a.burn = sat(a.burn + heat * dt / 150);
    m.swoon = 0, m.torment = std::min(m.torment, 0.5f), m.phys[AWAKE] = std::max(m.phys[AWAKE], 0.92f), a.dying = 0, e.blood = std::max(e.blood, 0.62f), m.phys[SHOCK] = std::min(m.phys[SHOCK], 0.4f);
    if (heat < 0.12f) return;
    m.phys[SWEAT] = sat(m.phys[SWEAT] + 0.5f * dt), m.phys[WARMTH] = 1;
    if ((a.burnT -= dt) <= 0) a.burnT = rng.range(0.7f, 1.3f), feel(a, S_BURN, 0.55f + 0.45f * heat, -1, shoulder(a), rng.chance(0.6f) ? P_BACK : P_BASE);
    a.burnWay -= dt;
    if (a.burnWay <= 0) {                                             // no two moments of it look alike
        static const Mien FACE[] = {Mien::Scream, Mien::Howl, Mien::AgonyShut, Mien::AgonyWide, Mien::Contorted, Mien::Teeth, Mien::Groan, Mien::HeldBreath, Mien::Grimace, Mien::Begging, Mien::Despair, Mien::Weeping, Mien::Horror, Mien::Panic, Mien::Hollow, Mien::Choking, Mien::OneEye, Mien::Ouch, Mien::Terror, Mien::RolledEyes, Mien::Shivering, Mien::Furious, Mien::Roar, Mien::Cower};
        static const Act WAY[] = {Act::Flail, Act::ClawHead, Act::ReachNothing, Act::Convulse, Act::ArmsToHeaven, Act::FrozenHands, Act::Supplicate, Act::PushAway, Act::DragCheeks, Act::BiteFingers, Act::ShakeFist, Act::ClutchThroat, Act::ArmOverBrow, Act::ShakeHand, Act::Beg, Act::CoverEyes, Act::HugSelf, Act::ClaspOverhead, Act::RubSpot, Act::Rigid, Act::WipeBrow, Act::GripBelly};
        a.burnWay = rng.range(0.8f, 2.1f);
        a.wear = FACE[rng.below(int(std::size(FACE)))], a.wearT = a.burnWay + 0.2f;
        if (e.hands()) act(a, WAY[rng.below(int(std::size(WAY)))], rng.chance(0.5f) ? eye : shoulder(a) + rng.dir() * 0.05f, 1.5f, a.burnWay);
        a.order.lean = {rng.range(-0.1f, 0.35f), rng.range(-0.25f, 0.25f), rng.range(-0.3f, 0.3f)};
        // whom it trusts it calls by name
        if (a.speaking <= 0.1f) {
            Actor* pal = dearest(a, 0.10f);
            const float k = rng.f();
            if (pal && k < 0.30f) call(a, pal->e.id, Topic::HotHelp, 1, fx, pal->e.id), feel(*pal, S_SCREAM, 1, e.id, shoulder(a)), pal->regard = shoulder(a), pal->regardT = 3;
            else if (k < 0.62f) say(a, Topic::Hot, 1.1f, fx);
            else if (k < 0.85f) say(a, Topic::HotBeg, 0.9f, fx);
            else cry(a, Voice::Scream, 1.1f, fx);
        }
        for (auto& up : actors) {
            Actor& o = *up;
            if (&o == &a || o.e.dead || o.held || !rng.chance(0.12f)) continue;
            feel(o, S_SEE_TORN, 0.5f, e.id, shoulder(a)), o.regard = shoulder(a), o.regardT = 2.5f;
            const bool care = bond(o, e.id) > 0.15f || o.e.mind.trait[EMPATHY] + o.e.mind.social > 0.8f;
            if (care) { talk(o, Topic::HotSee, 0.6f, fx); if (o.e.hands() && storeyOf(foot(o)) >= 0) queue(o, D_WALL, -1, -1, true, {foot(o).x, foot(o).y, planAt(foot(o)).d / 2}, 0.034f); }
        }
    }
    // the surface goes brown and glossy, and sweats
    if (a.tile < 0) a.tile = tiles->take(e.id, fx);
    if (a.tile >= 0 && rng.f() < dt * 1.1f * heat) {
        const bool back = rng.chance(0.7f);
        fluids.onBody(a.tile, {rng.range(-13, 13), rng.range(4, 60), back ? -8.f : 8.f}, {0, 0, back ? -1.f : 1.f}, rng.range(2.5f, 5), 2, {0, 0.10f, 0.05f, back ? 0.16f : 0.05f}, rng.range(0, 6));
    }
    if (rng.f() < dt * 2.5f * heat) fluids.emit(restToWorld(a, {rng.range(-14, 14), rng.range(10, 60), 9}), {0, -0.05f, 0.05f}, 0.0006f, 1, e.id);
    if (rng.f() < dt * 0.5f * heat) fx.play(Snd::Steam, shoulder(a), 0.14f, rng.range(1.5f, 1.9f));
}

// --------------------------------------------------------------------------------------------------- the player's side
static const quat HEAT_Q = axisAngle({0, 1, 0}, 0.38f);
static const vec3 ROPES[2] = {{0, 20, 0}, {0, 40, 0}};
Actor* Game::onHeater() const {
    for (auto& a : home.actors) if (a->pinned && a->bind == 2) return a.get();
    return nullptr;
}
bool Game::overHeater(vec3 o, vec3 d, float* t) const {
    const float k = heater && atHome() ? phys::rayBox(o, d, {HEATER_AT + vec3{0, 0.052f, 0.004f}, toMat(HEAT_Q), {0.034f, 0.054f, 0.020f}}) : -1;
    if (t) *t = k;
    return k > 0;
}
void Game::tie(Actor& a, Fx& fx) {
    if (Actor* b = onHeater()) untie(*b, fx);
    a.pinned = true, a.bind = 2, a.pinT = 0, a.held = false, a.lying = false, a.slot = -1, a.place = AT_HOME, a.freed = 0;
    home.stopGait(a), a.will.drop(), a.will.chained = 0;
    std::erase_if(slides_, [&](const Slide& k) { return k.id == a.e.id; });
    home.feel(a, S_HELD_FAST, 1, -1, home.shoulder(a)), home.say(a, Topic::Unhand, 0.7f, fx);
    fx.play(Snd::Cloth, HEATER_AT, 0.6f, 0.9f), fx.play(Snd::Creak, HEATER_AT, 0.4f, 1.2f), fx.haptic(0.5f, 1);
}
void Game::untie(Actor& a, Fx& fx) {
    if (!a.pinned || a.bind != 2) return;
    a.pinned = false, a.bind = 0;
    if (a.body >= 0) home.phys.bodies[size_t(a.body)].held = false, home.phys.bodies[size_t(a.body)].mask = 1, home.phys.bodies[size_t(a.body)].wake();
    if (a.burn > 0.03f && !a.e.dead) home.say(a, Topic::HotAfter, 0.5f, fx), a.wear = Mien::Hollow, a.wearT = 3;
    fx.play(Snd::Cloth, HEATER_AT, 0.4f, 1.1f);
}
// The heater and the little room, every frame at home.
void Game::hearth(float dt, Fx& fx) {
    home.podTick(dt, fx);
    heatA_ = approach(heatA_, heater && heatOn ? 1.f : 0.f, heatOn ? 0.55f : 0.35f, dt);
    if (heatA_ > 0.3f && rng.f() < dt * 0.5f) fx.play(Snd::Clank, HEATER_AT, 0.05f, 2.2f);
    if (Actor* a = onHeater()) {
        if (a->held || !heater) { untie(*a, fx); return; }
        a->pinT += dt;
        phys::Body& b = home.phys.bodies[size_t(a->body)];
        b.held = true, b.through = true, b.mask = 1, b.grip = {}, b.targetQ = HEAT_Q, b.target = HEATER_AT + rotate(HEAT_Q, vec3{0, 0.014f, 0.0215f} + a->e.centre() * 0.001f);
        b.holdForce = 6, b.holdTorque = 0.3f, b.holdRate = 50, b.holdRateQ = 36, b.wake();
        home.scorch(*a, heatA_, dt, fx);
        if (heatA_ > 0.3f) a->e.mind.trust = std::max(-1.f, a->e.mind.trust - 0.02f * dt), a->e.mind.belief[B_HAND_CRUEL] = sat(a->e.mind.belief[B_HAND_CRUEL] + 0.02f * dt);
    }
    // ---- a finger on the little room: a tap turns the key, a drag lifts it and shakes it
    bool lifted = false;
    for (Touch& t : touches) {
        if (t.role == Touch::Heat) { if (t.up && !t.lost && t.travel < 0.02f) heatOn = !heatOn, fx.play(Snd::Click, HEATER_AT, 0.7f, 0.8f), fx.haptic(0.4f, 1); continue; }
        if (t.role != Touch::Pod) continue;
        if (t.up) {
            if (!t.lost && t.travel < 0.014f && t.t < 0.4f) home.podOpen = !home.podOpen, fx.play(home.podOpen ? Snd::Latch : Snd::Click, POD_AT, 0.7f, home.podOpen ? 1.3f : 1.0f), fx.haptic(0.4f, 1);
            continue;
        }
        if (t.travel < 0.014f) continue;
        const float k = 2 * cam.tanX / aspect() * std::max(0.1f, dot(t.hit - cam.pos, cam.fwd));
        const vec2 d = t.p - t.p0;
        vec3 to = cam.right * (d.x * k) + vec3{0, std::max(0.f, -d.y * k), 0} + normalize(vec3{cam.fwd.x, 0, cam.fwd.z}) * (-std::max(0.f, d.y) * k * 0.6f);
        if (const float l = length(to); l > 0.12f) to = to * (0.12f / l);
        home.podTo = to, lifted = true;
        if (!home.podOpen) continue;
        home.podOpen = false;                                          // nobody carries it about with the door open
    }
    if (!lifted) home.podTo = {};
}
void Game::drawHearth(SceneView& v) {
    if (home.podThere) {
        const vec3 S = POD_AT + home.podP, h = POD_H;
        const float t = 0.003f;
        auto slab = [&](vec3 at, vec3 size, quat q = {}) { PropDraw& p = prop(v, M_SLAB, trs(at + S, q, size)); p.clear = true; };
        slab({0, 0.001f, 0}, {2 * h.x, t, 2 * h.z}), slab({-h.x, h.y, 0}, {t, 2 * h.y, 2 * h.z}), slab({h.x, h.y, 0}, {t, 2 * h.y, 2 * h.z}), slab({0, h.y, -h.z}, {2 * h.x, 2 * h.y, t});
        const quat door = axisAngle({0, 1, 0}, -1.9f * smooth(0, 1, home.podDoorA)), lid = axisAngle({1, 0, 0}, -1.7f * smooth(0, 1, home.podLid));
        slab(vec3{-h.x, h.y, h.z} + rotate(door, {h.x, 0, 0}), {2 * h.x, 2 * h.y, t}, door);
        slab(vec3{0, 2 * h.y, -h.z} + rotate(lid, {0, 0, h.z}), {2 * h.x + t, t, 2 * h.z + t}, lid);
        const vec3 lock = vec3{-h.x, h.y, h.z} + rotate(door, {2 * h.x - 0.006f, 0, t});
        prop(v, M_CATCH, trs(lock + S, door)), prop(v, M_LEVER, trs(lock + S, door * axisAngle({0, 0, 1}, PI + 1.35f * home.podDoorA)));
        for (float x : {-1.f, 1.f}) prop(v, M_KNOB, trs(S + vec3{x * 0.012f, 2 * h.y, 0} * vec3{1, 1, 1}, {}));
    }
    if (heater) {
        const mat3 r = toMat(HEAT_Q);
        BoxGpu g;
        g.c = HEATER_AT + vec3{0, 0.052f, -0.004f}, g.ax = r.c[0], g.ay = r.c[1], g.az = r.c[2], g.hx = 0.030f, g.hy = 0.050f, g.hz = 0.008f;
        PropDraw& p = prop(v, M_HEATER, trs(HEATER_AT, HEAT_Q));
        p.skipBox = int(v.extraBoxes.size());
        v.extraBoxes.push_back(g);
        prop(v, M_HEATBAR, trs(HEATER_AT, HEAT_Q)).tint = {0.25f + 1.0f * heatA_, 0.10f + 0.20f * heatA_ * heatA_, 0.06f + 0.03f * heatA_, 0.02f + 1.0f * heatA_ * (0.95f + 0.05f * std::sin(phaseT_ * 31))};
        if (const Actor* a = onHeater()) for (const vec3& k : ROPES) if (a->e.holds({0, k.y, 0})) prop(v, M_ROPE, trs(HEATER_AT + rotate(HEAT_Q, vec3{0, 0.014f + 0.001f * k.y, 0.0215f}), HEAT_Q));
    }
}
