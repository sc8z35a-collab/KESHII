// What it loves and will not give away: one cloth, one toy, one place; and the dead it goes on living with.
#include "game/stage.h"

using namespace mind;
using namespace will;
using life::Dear;
using life::Keep;
using phys::Body;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static bool toyKind(int k) { return k == Thing::Ball || k == Thing::Block; }

// ------------------------------------------------------------------------------------------------- taken from it
// Nothing makes any of them as angry as that. what: 1 the cloth, 2 the toy, 4 the place; by: -1 the inspector.
void Stage::bereft(Actor& a, int what, int by, Fx& fx) {
    Dear& d = a.dear;
    Mind& m = a.e.mind;
    if (a.e.dead || (d.gone & what)) return;
    const float love = what == 1 ? d.ofCloth : what == 2 ? d.ofToy : d.ofPlace[size_t(site)];
    if (love < 0.15f) { if (what == 2) d.toy = -1, d.ofToy = 0; return; }
    d.gone |= uint8_t(what), d.thief = by, d.since = 0, d.cry = (18 + 45 * love) * (0.7f + 0.6f * m.trait[TEARFUL] + 0.4f * m.trait[GRUDGE]), takings_++;
    if (by == a.e.id) by = d.thief = -2;
    m.add(ANGER, 0.55f + 0.45f * love), m.add(RAGE, love * (0.25f + 0.6f * m.trait[TEMPER])), m.add(SADNESS, 0.45f * love), m.add(DISTRESS, 0.7f * love);
    m.emo[JOY] = 0, m.stress += 4 * love, m.phys[TEARS] = sat(m.phys[TEARS] + 0.6f * love), m.wept = m.dry = 0;
    if (by >= 0) { Relation& r = m.relation(by); r.like = clampf(r.like - 0.7f * love, -1, 1), r.hurt = sat(r.hurt + 0.5f * love), r.tHurt = 0, r.eased = false; }
    else if (by == -1) m.trust = clampf(m.trust - 0.35f * love, -1, 1), m.belief[B_HAND_CRUEL] = sat(m.belief[B_HAND_CRUEL] + 0.2f * love);
    a.wear = m.trait[TEMPER] > m.trait[TEARFUL] ? Mien::Furious : Mien::Bawling, a.wearT = 4;
    a.think = 0, aside(a);
    cry(a, m.trait[TEMPER] > m.trait[TEARFUL] ? Voice::Angry : Voice::Sob, 0.8f, fx);
    if (by >= -1) say(a, Topic::DearTaken, 0.9f, fx, by, 2);
    const vec3 at = what == 4 ? d.place[size_t(site)] : by >= 0 ? foot(*find(by)) : foot(a);
    queue(a, D_RECLAIM, by >= 0 ? by : -1, what == 2 ? d.toy : -1, true, at, 0.044f);
}
void Stage::regained(Actor& a, int what, Fx& fx) {
    Dear& d = a.dear;
    Mind& m = a.e.mind;
    if (!(d.gone & what)) return;
    d.gone &= uint8_t(~what), returned_++;
    const float love = what == 1 ? d.ofCloth : what == 2 ? d.ofToy : d.ofPlace[size_t(site)];
    if (!d.gone) d.cry = 0;
    m.add(JOY, 0.5f + 0.5f * love), m.emo[RAGE] *= 0.3f, m.emo[ANGER] *= 0.4f, m.emo[DISTRESS] *= 0.3f, m.ease(3 * love);
    if (d.thief == -1 && (what != 4)) m.trust = clampf(m.trust + 0.22f * love, -1, 1);        // he has given it back: that counts for something, though not for everything
    if (d.thief >= 0) { Relation& r = m.relation(d.thief); r.like = clampf(r.like + 0.15f * love, -1, 1); }
    if (!d.gone) d.thief = -2;
    a.wear = Mien::Relieved, a.wearT = 4;
    if (a.speaking > 0.05f && (a.said == Topic::DearTaken || a.said == Topic::DearLost)) hush(a, fx);           // it was still crying for it
    talk(a, Topic::DearBack, 0.6f, fx);
    if (what == 2) queue(a, D_CHERISH, -1, d.toy, true, {}, 0.035f);
}
static float fondness(const Mind& m) { return 0.6f + 0.6f * m.trait[LOYAL] + 0.4f * m.trait[OBSESSIVE]; }

void Stage::dears(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    if (e.dead || a.hidden || m.out()) return;
    Dear& d = a.dear;
    const vec3 f = foot(a);
    d.since += dt;
    // ---- the cloth: the one it was born with, unless it has lived in another one for long
    if (!e.naked()) {
        if (d.cloth < 0) d.cloth = e.sleeve.pattern, d.ofCloth = 0.25f + 0.4f * m.why.lean(0xC107u);
        if (e.sleeve.pattern == d.cloth) { d.ofCloth = std::min(1.f, d.ofCloth + dt * 0.0007f * fondness(m)); if (d.gone & 1) regained(a, 1, fx); }
        else if ((d.ofCloth -= dt * 0.0011f) < 0.12f) d.cloth = e.sleeve.pattern, d.ofCloth = 0.2f, d.gone &= 6;
    }
    // ---- the toy
    Thing* t = d.toy >= 0 ? thing(d.toy) : nullptr;
    if (d.toy >= 0 && t) {
        const Actor* o = t->holder >= 0 && t->holder != e.id ? find(t->holder) : nullptr;
        const float far = length(phys.bodies[size_t(std::max(t->body, 0))].p - f);
        if (!(d.gone & 2) && t->held && far < 0.6f) bereft(a, 2, -1, fx);
        else if (!(d.gone & 2) && o && !o->e.dead && bond(a, o->e.id) < 0.5f && far < 0.6f) bereft(a, 2, o->e.id, fx);
        else if ((d.gone & 2) && !t->held && !o && far < 0.09f) regained(a, 2, fx);
    } else if (d.toy >= 0 && !(d.gone & 2) && d.since > 3) bereft(a, 2, harm_ > 0.1f || hand_.there ? -1 : -2, fx), talk(a, Topic::DearLost, 0.4f, fx);
    else if (d.toy < 0 && m.why.builds(dt * 0.3f)) {
        float top = 0.35f;
        for (const Thing& k : things)
            if (toyKind(k.kind) && !k.held && k.holder < 0 && k.body >= 0 && length(phys.bodies[size_t(k.body)].p - f) < 0.4f)
                if (const float s = m.why.lean(uint32_t(k.id) * 0x9E3779B1u + 77); s > top) top = s, d.toy = k.id, d.kind = k.kind, d.ofToy = 0.15f + 0.3f * (s - 0.35f);
    }
    // ---- the place: where it has been at ease for long
    vec3& home = d.place[size_t(site)];
    float& love = d.ofPlace[size_t(site)];
    const bool calm = !a.held && !a.air && m.emo[FEAR] + m.emo[PANIC] + m.emo[DISTRESS] < 0.25f && !rooted(a);
    if (calm) {
        if (love <= 0) { if (d.since > 14 || a.turf.on) home = a.turf.on && a.turf.site == site ? a.turf.at : f, love = 0.16f + 0.2f * m.why.lean(0x40EEu); }
        else if (len2(home - f) < sq(0.05f)) love = std::min(1.f, love + dt * 0.0016f * fondness(m) * (1 + m.emo[JOY])), d.gone &= 3;
        else if (a.turf.on && a.turf.site == site && len2(home - a.turf.at) > sq(0.08f) && (love -= dt * 0.0006f) < 0.12f) home = a.turf.at, love = 0.2f;
    }
    if (love > 0.35f && calm && !(d.gone & 4) && len2(home - f) > sq(0.05f) && m.why.builds(dt * 0.4f))
        for (auto& o : actors)
            if (o.get() != &a && !o->e.dead && !o->held && flat(foot(*o) - home) < 0.024f && std::fabs(foot(*o).y - home.y) < 0.02f && lived_ - o->been[0].at < 1 && bond(a, o->e.id) < 0.35f && bond(*o, e.id) < 0.5f && o->waitUp > 0.12f && length(home - f) < 0.35f) { bereft(a, 4, o->e.id, fx); break; }
    // ---- while the wound is fresh: it does not think of much else
    if (d.cry > 0) {
        d.cry -= dt;
        const float x = sat(d.cry / 20);
        m.emo[ANGER] = std::max(m.emo[ANGER], 0.45f * x), m.emo[SADNESS] = std::max(m.emo[SADNESS], 0.35f * x), m.stress += 0.02f * dt;
        if (!a.held && a.speaking <= 0 && m.why.builds(dt * 0.16f)) {
            if (m.why.turn(3) == 0) cry(a, Voice::Sob, 0.5f, fx);
            else talk(a, d.thief == -2 || d.since > 25 ? Topic::DearLost : Topic::DearTaken, 0.6f, fx, d.thief >= -1 && d.since < 25 ? d.thief : -1);
        }
        if (!a.held && !a.will.busy && d.since > 9 && d.thief != -2 && m.why.builds(dt * 0.06f)) queue(a, D_RECLAIM, d.thief >= 0 ? d.thief : -1, d.gone & 2 ? d.toy : -1, true, d.thief >= 0 && find(d.thief) ? foot(*find(d.thief)) : f, 0.044f);
    }
    keeping(a, dt, fx);
}

// ------------------------------------------------------------------------------------------------- the dead one it will not leave
// Two hands under the arms carry part of the weight: what is left on the floor slides. Without that nobody could move one as heavy as himself.
void Stage::tug(Actor& o, vec3 want, float dt) {
    if (o.body < 0) return;
    Body& q = phys.bodies[size_t(o.body)];
    o.tugT = 0.12f, q.friction = 0.03f, q.wake();
    q.v.x += (want.x - q.v.x) * sat(30 * dt), q.v.z += (want.z - q.v.z) * sat(30 * dt);
}
bool Stage::dragDead(Actor& a, Actor& o, vec3 to, float reach, float dt, Fx& fx) {
    const vec3 f = foot(a), v = foot(o);
    if (o.body < 0) return true;
    const float gap = flat(v - f);
    if (gap > 0.095f) { travel(a, v, 0.040f, dt, fx, 0.6f); return false; }
    if (flat(to - v) < reach) return true;
    act(a, Act::Reach, restToWorld(o, {0, 50, 0}), 1.4f, 0.3f), a.order.lean = {0.25f, 0, 0};
    if (gap < 0.058f) travel(a, to, 0.02f, dt, fx, 0.25f);
    Body& q = phys.bodies[size_t(o.body)];
    const vec3 want = normalize(vec3{f.x - q.p.x, 0, f.z - q.p.z} + vec3{1e-5f, 0, 0}) * clampf((gap - 0.034f) * 6, 0, 0.060f);
    tug(o, want, dt), hauled_ += std::max(0.f, dot(q.v, want) / std::max(length(want), 1e-4f)) * dt;
    if (a.e.mind.why.builds(dt * 0.6f)) fx.play(Snd::Rub, v, 0.14f, 0.8f);
    return false;
}
// How it lives on with that is a matter of what it is like, and of how much that one was to it.
Keep::How Stage::keepsHow(const Actor& a, const Actor& o) const {
    const Mind& m = a.e.mind;
    const float love = a.loss.depth;
    if (love < 0.5f || !a.e.hands()) return Keep::None;
    const float v[] = {0.05f + 0.9f * m.trait[LOYAL] + 0.6f * m.trait[OBSESSIVE] + 0.4f * love - 0.25f * m.trait[CLEAN] - (rooted(a) ? 9.f : 0.f),
                       0.55f + 0.5f * m.trait[EMPATHY] + 0.4f * m.trait[RESILIENT] + 0.3f * m.trait[CLEVER],
                       -0.15f + 0.5f * m.trait[OBSESSIVE] + 0.6f * m.trait[CRUEL] + 0.06f * m.hunger + 0.4f * m.phys[DEMENTIA],
                       0.40f + 0.6f * m.trait[SUPERSTITIOUS] + 0.4f * m.trait[SOCIAL] + 0.3f * m.social - (rooted(a) ? 9.f : 0.f)};
    int best = 0;
    float top = -9;
    for (int i = 0; i < 4; i++) if (const float s = v[i] + 0.35f * m.why.lean(0x5AD0u + uint32_t(i)); s > top) top = s, best = i;
    (void)o;
    return Keep::How(best + 1);
}
// Something of the dead one, to have it about itself from now on. Who wants that follows from what that one was to it and from its own nature:
// the loyal, the tender, those who cling to things and those who believe in signs do; the hardy, the cold and the neat look ahead.
// What it takes: the sleeve, or, if it does not shrink from that, a small piece; and its favourite thing goes over to it as well.
bool Stage::memento(Actor& a, Actor& o, float urge, Fx& fx) {
    const Mind& m = a.e.mind;
    if (!a.e.hands() || a.keep.token || a.relic || a.held) return false;
    const Relation* r = m.knows(o.e.id);
    const float love = std::max(a.loss.who == o.e.id ? a.loss.depth : 0.f, r ? std::max(r->bond, 0.f) : 0.f);
    const float want = love * (0.30f + 0.45f * m.trait[LOYAL] + 0.35f * m.trait[EMPATHY] + 0.30f * m.trait[OBSESSIVE] + 0.30f * m.trait[SUPERSTITIOUS]) - 0.25f * m.trait[RESILIENT] - 0.20f * m.trait[CRUEL] - 0.10f * m.trait[CLEAN] + urge;
    if (love < 0.3f || want < 0.46f) return false;
    const float piece = 0.55f * m.trait[OBSESSIVE] + 0.45f * m.trait[SUPERSTITIOUS] + 0.4f * m.trait[CRUEL] + 0.5f * m.phys[DEMENTIA] - 0.5f * m.trait[CLEAN], cloth = 0.10f + 0.35f * m.trait[EMPATHY];
    bool got = false;
    for (int i = 0; i < 2 && !got; i++)
        if ((i == 0) == (piece > cloth)) {
            const int side = o.e.arm[0].whole() ? 0 : 1;                       // (a dead arm obeys nobody, but it is still there)
            if (!o.e.arm[size_t(side)].whole()) continue;
            o.e.arm[size_t(side)].len = std::min(o.e.arm[size_t(side)].len, 1.f);
            culprit_ = a.e.id;                                                 // not the inspector's doing
            if (severArm(o, side, 0.55f, 1, fx)) a.keep.token = bits.back().id, bits.back().keeper = a.e.id, got = true, tookOf_[0]++;
            culprit_ = -1;
        } else if (!o.e.naked()) if (Loose* l = strip(o, fx, false, -2)) l->keeper = a.e.id, a.relic = l->id, got = true, tookOf_[1]++;
    if (!got) return false;                                                    // somebody was there before it
    if (Thing* t = o.dear.toy >= 0 ? thing(o.dear.toy) : nullptr; t && a.dear.ofToy < 0.5f && !t->held) a.dear.toy = t->id, a.dear.kind = t->kind, a.dear.ofToy = 0.4f + 0.6f * love, tookOf_[2]++;
    tokens_++, act(a, Act::Cradle, restToWorld(a, {0, 32, 15}), 1.1f, 4), a.wear = Mien::Tender, a.wearT = 4;
    talk(a, a.relic ? Topic::Memento : Topic::KeepToken, 0.4f, fx), feel(a, S_MEMENTO, 1);
    return true;
}
void Stage::keeping(Actor& a, float dt, Fx& fx) {
    Keep& k = a.keep;
    Eraser& e = a.e;
    Mind& m = e.mind;
    // ---- the piece it carries: slipped between sleeve and back, or held in the hand when it thinks of that one
    if (a.relic) {
        Loose* l = looseSleeve(a.relic);
        if (!l || l->held) a.relic = 0, m.add(GRIEF, 0.6f), m.add(RAGE, 0.5f), m.stress += 3, a.dear.cry = 30, a.dear.since = 0, a.dear.thief = -1, say(a, Topic::DearTaken, 0.8f, fx, -1, 2);
        else if (spare(a) && a.speaking <= 0 && m.why.builds(dt * (0.004f + 0.02f * m.emo[GRIEF]))) act(a, Act::Cradle, restToWorld(a, {0, 32, 15}), 1.1f, 5), a.wear = Mien::Tender, a.wearT = 4, talk(a, Topic::Keepsake, 0.28f, fx), m.ease(1);
    }
    if (k.token) {
        Bit* b = bit(k.token);
        if (!b || b->held) { k.token = 0; m.add(GRIEF, 0.6f), m.add(RAGE, 0.6f), m.stress += 3, a.dear.cry = 30, a.dear.since = 0, a.dear.thief = -1, say(a, Topic::DearTaken, 0.8f, fx, -1, 2); if (b) b->keeper = -1; }
        else {
            Body& q = phys.bodies[size_t(b->body)];
            const bool out = a.order.left > 0 && a.order.act == Act::Cradle;
            b->keeper = e.id, q.mask = 0, q.held = true, q.gravity = 1, q.grip = {}, q.target = out ? restToWorld(a, {0, 32, 15}) : restToWorld(a, {0, 36, -10.5f}), q.targetQ = phys.bodies[size_t(a.body)].q;
            q.holdForce = 3, q.holdTorque = 0.1f, q.holdRate = 50, q.holdRateQ = 30, q.wake();
            if (spare(a) && a.speaking <= 0 && m.why.builds(dt * (0.004f + 0.02f * m.emo[GRIEF]))) act(a, Act::Cradle, restToWorld(a, {0, 32, 15}), 1.1f, 4), a.wear = Mien::Tender, a.wearT = 4, talk(a, Topic::KeepToken, 0.28f, fx), m.ease(1);
        }
    }
    if (k.how == Keep::None || k.who < 0) return;
    Actor* o = find(k.who);
    // ---- somebody has hold of it
    k.rage = std::max(0.f, k.rage - dt);
    Body& me = phys.bodies[size_t(a.body)];
    if (k.cling > 0) {
        if (!o || !o->held || a.held || !e.hands()) k.cling = 0;
        else {
            // it hangs on to it with both arms, up into the air if need be; shaking makes that shorter
            const Body& q = phys.bodies[size_t(o->body)];
            k.cling -= dt * (1 + 9 * std::min(length(q.v), 1.f));
            const vec3 side = normalize(vec3{me.p.x - q.p.x, 0, me.p.z - q.p.z} + vec3{1e-4f, 0, 0});
            me.held = true, me.gravity = 1, me.grip = {}, me.target = q.p + side * 0.024f - vec3{0, 0.012f, 0}, me.targetQ = me.q, me.holdForce = 5, me.holdTorque = 0.05f, me.holdRate = 30, me.holdRateQ = 8, me.wake();
            act(a, Act::Hug, q.p, 1.5f, 0.3f), a.wear = Mien::Roar, a.wearT = 0.6f, a.regard = eye, a.regardT = 0.3f;
            if (a.speaking <= 0 && m.why.builds(dt * 1.2f)) m.why.turn(3) ? void(say(a, Topic::KeepRage, 1, fx, -1, 2)) : void(cry(a, Voice::Scream, 0.9f, fx));
            fx.haptic(0.15f);
        }
        if (k.cling <= 0) me.held = false, me.wake(), a.think = 0.6f, m.add(DESPAIR, 0.5f), cry(a, Voice::Sob, 0.9f, fx);
    }
    if (!o || o->hidden) {                                                    // it is gone
        if (k.gone > 0 || k.how == Keep::Rite) { if ((k.gone -= dt) <= 0) k = {.token = k.token}; return; }
        const bool taken = k.how == Keep::Lives || k.rage > 0;
        k.gone = 1.5f;
        if (!taken) return;
        robbedDead_++;
        m.add(RAGE, 0.9f), m.add(DESPAIR, 0.8f * a.loss.depth), m.add(GRIEF, 0.9f), m.stress += 9, m.trust = clampf(m.trust - 0.6f, -1, 1), m.belief[B_HAND_CRUEL] = sat(m.belief[B_HAND_CRUEL] + 0.4f), m.wept = m.dry = 0;
        a.vow = m.trait[GRUDGE] > 0.5f ? -2 : a.vow, a.dear.cry = std::max(a.dear.cry, 60.f + 60 * a.loss.depth), a.dear.since = 0, a.dear.thief = -1, a.loss.stage = Loss::Pain, a.loss.path = Loss::Empty, a.loss.t = 6;
        say(a, Topic::KeepRage, 1, fx, -1, 3), a.wear = Mien::Bawling, a.wearT = 8;
        if (!a.held) queue(a, D_SOB);
        return;
    }
    if (k.how == Keep::Eaten && k.eaten) return;
    const vec3 c = boxOf(*o).c;
    const float d = length(c - shoulder(a));
    int robber = -2;
    if (o->held || (hand_.there && hand_.holding == 0 && length(hand_.p - c) < 0.05f && d < 0.25f)) robber = -1;
    for (auto& q : actors)
        if (q.get() != &a && !q->e.dead && q->will.busy && q->will.now.who == k.who && length(foot(*q) - foot(*o)) < 0.09f && !q->keepsWith(k.who))
            switch (q->will.now.deed) { case D_HAUL: case D_LOOT: case D_SKIN: case D_GOUGE: case D_BODY: case D_STRIPROB: case D_HUMILIATE: case D_HAULOFF: robber = q->e.id; break; default: break; }
    if (robber != -2 && d < 0.35f && !a.held && !m.ordeal.rules()) {
        if (k.rage <= 0) {
            guardedDead_++;
            m.add(RAGE, 0.95f), m.add(DISTRESS, 0.8f), m.stress += 2, a.think = 0, aside(a), m.wept = m.dry = 0;
            say(a, Topic::KeepRage, 1, fx, robber, 3), a.wear = Mien::Roar, a.wearT = 3;
            if (robber >= 0) { Relation& r = m.relation(robber); r.like = clampf(r.like - 0.8f, -1, 1), r.hurt = 1, r.tHurt = 0; }
            queue(a, D_DEFEND, k.who, -1, true, foot(*o), 0.045f);
        }
        k.rage = 6, k.robber = robber, m.emo[RAGE] = std::max(m.emo[RAGE], 0.7f), m.phys[TEARS] = std::max(m.phys[TEARS], 0.6f);
        if (o->held && k.cling <= 0 && !k.clung && d < 0.062f && e.hands()) k.cling = 2.2f + 3.5f * a.loss.depth + 1.5f * m.trait[VIGOUR], k.clung = true, letGo(a), a.will.interrupt();
    }
    if (!o->held) k.clung = false;
    // ---- otherwise its days are spent with that one
    if (spare(a) && !a.will.busy && !a.will.chained && k.rage <= 0 && m.why.builds(dt * (k.leg == Keep::Settled ? 0.035f : 0.12f))) queue(a, D_KEEP, k.who, -1, true, foot(*o), 0.042f);
}
// A new day beside it.
void Stage::dearNight() {
    for (auto& up : actors) {
        Actor& a = *up;
        a.dear.cry = 0;
        Keep& k = a.keep;
        if (a.e.dead || k.how != Keep::Lives || !find(k.who)) continue;
        k.days++, k.rounds = 0;
        // one day it can let go: then it takes a piece of it along and lays the rest to rest
        const Mind& m = a.e.mind;
        if (k.days > 6 + int(22 * m.trait[LOYAL] + 10 * m.trait[OBSESSIVE] + 8 * a.loss.depth)) k.how = m.trait[SUPERSTITIOUS] + m.trait[SOCIAL] > 0.9f ? Keep::Rite : Keep::Token, k.leg = Keep::ToOwn;
    }
}

// ------------------------------------------------------------------------------------------------- the deeds that come of it
bool Stage::cherished(Actor& a, Actor* o, vec3 at, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    Dear& d = a.dear;
    const vec3 f = foot(a), s = shoulder(a);
    const float haste = 0.25f + 0.6f * m.arousal();
    auto end = [&](float outcome) { a.foe = -1, a.waitT = 0, a.span = 0; came[now.deed][outcome > 0]++; w.finish(m, outcome); };
    auto next = [&](float span = 0) { w.step++, w.t = 0, a.waitT = 0, a.span = span; };
    auto go = [&](vec3 to, float reach, float h) { return rooted(a) || travel(a, to, reach, dt, fx, h); };
    auto look = [&](vec3 p, float secs = 0.3f) { a.regard = p, a.regardT = secs; };
    const bool fresh = w.t < dt * 1.5f;
    if (now.deed == D_SERVER) return atServer(a, dt, fx);
    if (now.deed == D_JOURNEY) return journey(a, dt, fx);
    if (now.deed == D_COUNCIL) return sits(a, dt, fx);
    if (o && regards(a, *o, at, dt, fx)) return true;
    if (now.deed == D_BEGHOME) return begsHome(a, dt, fx);
    if (now.deed == D_FEND) return fends(a, dt, fx);
    if (now.deed == D_RAID) return raids(a, dt, fx);
    if (now.deed == D_SAVE) return saves(a, dt, fx);
    switch (now.deed) {
        case D_CHERISH: {
            Thing* t = now.thing >= 0 ? thing(now.thing) : nullptr;
            if (now.thing >= 0) {                                             // with its toy
                if (!t || t->held || (t->holder >= 0 && t->holder != e.id) || t->body < 0) { end(-0.2f); break; }
                Body& b = phys.bodies[size_t(t->body)];
                if (w.step == 0) { if (go(b.p, 0.034f, haste)) next(m.why.pause(4, 9)), talk(a, Topic::DearTell, 0.3f, fx); break; }
                if (w.step == 1) {
                    if (flat(b.p - f) > 0.07f) { w.step = 0; break; }
                    look(b.p), act(a, w.t > 0.55f * a.span ? Act::Pat : Act::Hug, b.p, 1.1f, 0.3f), a.wear = Mien::Tender, a.wearT = 0.5f;
                    if (!b.held && len2(b.v) > 1e-5f) b.v *= 1 - sat(6 * dt);          // under its hands it lies still
                    if (w.t > a.span) d.ofToy = std::min(1.f, d.ofToy + 0.05f * fondness(m)), m.ease(1.5f), m.add(JOY, 0.25f), feel(a, S_PLAYED, 0.5f), next(9);
                    break;
                }
                // home with it: pushed along, little by little
                const vec3 home = d.ofPlace[size_t(site)] > 0 ? d.place[size_t(site)] : a.turf.on ? a.turf.at : b.p;
                const vec3 way = vec3{home.x - b.p.x, 0, home.z - b.p.z};
                if (length(way) < 0.06f || w.t > a.span || std::fabs(home.y - b.p.y) > 0.03f || rooted(a)) { end(0.8f); break; }
                if (!go(b.p - normalize(way) * 0.026f, 0.020f, 0.4f)) break;
                if (b.v.x * b.v.x + b.v.z * b.v.z < 4e-4f) act(a, Act::PushAway, b.p, 1.1f, 0.4f), b.wake(), b.v += normalize(way) * (t->kind == Thing::Ball ? 0.10f : 0.13f), fx.play(Snd::Tap, b.p, 0.12f, 1.2f);
                break;
            }
            if (now.reach > 0.9f) {                                           // with its cloth, wherever it is
                if (e.naked() || e.sleeve.pattern != d.cloth) { end(0); break; }
                if (fresh) a.span = m.why.pause(3, 5), talk(a, Topic::DearTell, 0.26f, fx);
                look(restToWorld(a, {0, 28, 12})), act(a, w.t > 0.5f * a.span ? Act::HugSelf : Act::Pat, restToWorld(a, {4.f * std::sin(w.t * 3), 26, 9}), 1, 0.3f);
                e.sleeve.crumple = std::max(0.f, e.sleeve.crumple - 0.03f * dt);
                if (w.t > a.span) d.ofCloth = std::min(1.f, d.ofCloth + 0.04f), m.ease(1), end(0.6f);
                break;
            }
            // at its place: sits, looks, is at peace
            if (w.step == 0) { if (go(at, 0.024f, haste)) next(m.why.pause(9, 22)), talk(a, Topic::DearPlace, 0.28f, fx); break; }
            if (e.hands() && a.order.left <= 0.1f) act(a, anyOf(a, {Act::HandsLap, Act::Stretch, Act::HandsBehind, Act::Sway}), s, 0.8f, 3);
            m.ease(0.10f * dt), m.emo[FEAR] *= 1 - sat(0.1f * dt);
            if (w.t > a.span) d.ofPlace[size_t(site)] = std::min(1.f, d.ofPlace[size_t(site)] + 0.05f * fondness(m)), end(0.8f);
            break;
        }
        case D_RECLAIM: {
            const float fury = 0.35f + 0.65f * std::max({m.emo[ANGER], m.emo[RAGE], 0.4f});
            if (!d.gone) { end(0.8f); break; }
            if (o) {                                                          // from one of its own kind: words, then hands
                if (o->e.dead || o->held) { end(0); break; }
                if (w.step == 0) { if (!go(foot(*o), 0.044f, 0.9f)) { if (w.t > 14) end(-0.4f); break; } next(1.0f), look(restToWorld(*o, {0, 55, 8}), 1), act(a, anyOf(a, {Act::ShakeFist, Act::Fists, Act::Clasp}), shoulder(*o), 1.4f, 1), say(a, Topic::DearTaken, 0.9f, fx, o->e.id, 2), o->regard = s, o->regardT = 1.5f; break; }
                if (w.step == 1) {
                    if (w.t < a.span) break;
                    // whoever has a heart gives it back
                    const float soft = o->e.mind.trait[EMPATHY] + 0.7f * bond(*o, e.id) + 0.3f * o->e.mind.emo[FEAR] - 0.5f * o->e.mind.trait[GREED] - 0.4f * o->e.mind.trait[CRUEL];
                    if (o->e.mind.why.due(sat(soft))) { yieldDear(*o, a, fx), talk(*o, Topic::Sorry, 0.4f, fx, e.id), end(0.9f); break; }
                    next(0.8f);
                    break;
                }
                if (flat(foot(*o) - f) > 0.075f) { w.step = 0, w.t = 0; break; }
                act(a, Act::Cling, restToWorld(*o, {0, 34, 8}), 1.5f, 0.3f), a.order.lean = {-0.2f, 0.15f * std::sin(w.t * 9), 0};
                if (w.t < a.span) break;
                // it fights for that harder than for its own skin
                if (m.why.due(sat(chance(a, *o) + 0.3f * fury))) { knock(*o, normalize(foot(*o) - f + vec3{1e-4f, 0, 0}) * 0.003f, shoulder(*o), 0.4f), feel(*o, S_PUSHED, 0.6f, e.id, s), yieldDear(*o, a, fx), end(1); break; }
                feel(a, S_PUSHED, 0.4f, o->e.id, shoulder(*o)), m.add(RAGE, 0.15f), fx.play(Snd::Rub, s, 0.3f, 1.2f);
                w.t = 0;
                if (++a.marks > 3 + int(4 * m.trait[STUBBORN] + 2 * fury)) a.marks = 0, queue(a, D_SOB), end(-0.6f);
                break;
            }
            // from the human: up towards it, as high as it can
            Thing* t = (d.gone & 2) ? thing(d.toy) : nullptr;
            const vec3 it = t && t->body >= 0 ? phys.bodies[size_t(t->body)].p : hand_.there ? hand_.p : eye;
            look(d.thief == -1 ? eye : it, 0.3f);
            if (flat(it - f) > 0.045f && it.y - f.y < 0.4f && !rooted(a)) travel(a, {it.x, f.y, it.z}, 0.03f, dt, fx, 0.95f);
            else if (it.y - s.y < 0.10f && it.y - s.y > 0.02f && w.step < 6 && w.t > 0.9f && !rooted(a)) leap(a, {it.x, f.y, it.z}, 0.5f, 1.0f), w.t = 0, w.step++;
            if (a.order.left <= 0.05f) act(a, m.trait[TEMPER] > 0.5f && !m.why.turn(2) ? Act::ShakeFist : Act::Reach, it, 1.5f, 1.2f);
            if (a.speaking <= 0 && m.why.builds(dt * 0.7f)) say(a, Topic::DearTaken, 0.9f, fx, -1, 2);
            // it holds on to whatever it can get hold of
            if (hand_.there && t && t->held && length(it - s) < 0.045f && e.hands()) act(a, Act::Cling, it, 1.5f, 0.3f), fx.haptic(0.12f), m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.01f * dt);
            if (d.since > 20 + 20 * m.trait[STUBBORN]) queue(a, D_SOB), end(-0.7f);
            break;
        }
        case D_DEFEND: {
            Keep& k = a.keep;
            if (!o || !o->e.dead) { end(0); break; }
            if (k.rage <= 0) { act(a, Act::StrokeHead, restToWorld(*o, {0, 64, 6}), 1.1f, 2.5f), talk(a, Topic::KeepStay, 0.3f, fx), end(0.8f); break; }
            Actor* thief = k.robber >= 0 ? find(k.robber) : nullptr;
            const vec3 foe = thief ? shoulder(*thief) : hand_.there ? hand_.p : eye;
            const vec3 v = foot(*o), out = normalize(vec3{foe.x - v.x, 0, foe.z - v.z} + vec3{1e-4f, 0, 0});
            look(foe);
            if (o->held && k.cling <= 0) { if (flat(v - f) > 0.02f) travel(a, {v.x, f.y, v.z}, 0.015f, dt, fx, 1); act(a, Act::Reach, boxOf(*o).c, 1.5f, 0.4f); }
            else if (thief && !thief->held && flat(foot(*thief) - f) < 0.055f) {
                act(a, Act::PushAway, shoulder(*thief), 1.6f, 0.5f);
                if (w.t > 0.7f) w.t = 0, knock(*thief, normalize(foot(*thief) - f + vec3{1e-4f, 0, 0}) * 0.0045f, shoulder(*thief), 0.6f), feel(*thief, S_PUSHED, 0.8f, e.id, s), m.why.due(0.5f) ? thief->will.drop() : void(), thief->think = 0.8f, fx.play(Snd::Punch, shoulder(*thief), 0.4f, 1.1f);
            } else if (flat(v + out * 0.03f - f) > 0.02f && !rooted(a)) travel(a, onFloor(v + out * 0.032f, v), 0.014f, dt, fx, 1);
            else act(a, Act::ArmsWide, foe, 1.5f, 0.4f);
            if (a.speaking <= 0 && m.why.builds(dt * 0.8f)) say(a, Topic::KeepRage, 0.95f, fx, k.robber, 2);
            a.wear = m.why.turn(2) ? Mien::Roar : Mien::Bawling, a.wearT = 0.6f;
            if (thief && !rooted(a) && w.step == 0 && flat(foot(*thief) - f) > 0.07f && flat(foot(*thief) - v) < 0.05f) travel(a, foot(*thief), 0.045f, dt, fx, 1);
            break;
        }
        case D_KEEP: {
            Keep& k = a.keep;
            if (!o || o->held || (k.how != Keep::Lives && k.who != now.who && w.step < 50)) { end(0); break; }
            const vec3 v = foot(*o), head = restToWorld(*o, {0, 64, 6});
            if (w.step >= 50) {                                               // stands round it with the others
                const float phi = 2.39996f * float(e.id % 97);
                if (w.step == 50) { if (travel(a, onFloor(v + vec3{std::sin(phi), 0, std::cos(phi)} * 0.062f, v), 0.018f, dt, fx, 0.4f) || w.t > 9) next(m.why.pause(9, 13)); break; }
                look(head), act(a, Act::Clasp, s + vec3{0, 0.01f, 0}, 0.9f, 0.4f), a.order.lean = {0.22f, 0, 0}, a.wear = Mien::Grief, a.wearT = 0.5f;
                if (a.speaking <= 0 && m.why.builds(dt * 0.12f)) talk(a, Topic::KeepRite, 0.32f, fx);
                if (w.t > a.span) memento(a, *o, 0, fx), m.emo[GRIEF] *= 0.6f, m.ease(1), end(0.7f);
                break;
            }
            if (w.step == 0) {
                look(head);
                if (!go(v, 0.042f, 0.5f)) break;
                k.leg == Keep::ToOwn && !k.rounds ? talk(a, Topic::KeepHome, 0.36f, fx) : talk(a, Topic::KeepStay, 0.3f, fx);
                act(a, Act::StrokeHead, head, 1.1f, 2), next(2.2f);
                break;
            }
            if (w.step == 1) {
                if (w.t < a.span) break;
                if (k.how == Keep::Token) {                                   // a small piece of it, for good
                    memento(a, *o, 0.20f, fx), a.loss.path = Loss::Keeps, m.ease(3), k.how = Keep::None, end(0.9f);
                    break;
                }
                if (k.how != Keep::Lives) memento(a, *o, 0, fx);
                if (k.how == Keep::Eaten) { w.step = 20, w.t = 0, a.span = 1.4f, talk(a, Topic::KeepEat, 0.4f, fx); break; }
                if (k.how == Keep::Rite) {                                    // all who knew it
                    int n = 0;
                    for (auto& q : actors)
                        if (q.get() != &a && !q->e.dead && spare(*q) && way(foot(*q), v) < 0.7f)
                            if (const Relation* r = q->e.mind.knows(k.who); (r && r->like > 0) || bond(*q, e.id) > 0.3f) { tide(*q, says::Tide::Rite, k.who, v, 0.6f), queue(*q, D_KEEP, k.who, -1, true, v, 0.05f); if (q->will.chained && q->will.chain[0].deed == D_KEEP) q->rite = true, n++; }
                    tide(a, says::Tide::Rite, k.who, v, 0.7f), rites_++, a.rite = true, k.rite = true, say(a, Topic::KeepRite, 0.45f, fx), k.how = Keep::None, m.emo[GRIEF] *= 0.75f, w.step = 51, w.t = 0, a.span = 12 + float(n);
                    break;
                }
                // it goes on living with it
                vec3 to = v;
                const int host = storeyOf(v);
                auto within = [&](vec3 p) { return storeyOf(p) == host ? p : onFloor(vec3{p.x, v.y, p.z}, v); };
                switch (k.leg) {
                    case Keep::ToOwn: to = a.turf.on && a.turf.site == site ? a.turf.at : d.ofPlace[size_t(site)] > 0 ? d.place[size_t(site)] : refuge(a, eye); break;
                    case Keep::ToFavourite: to = d.ofPlace[size_t(site)] > 0 ? d.place[size_t(site)] : spot(a, 0.10f, 0.3f); break;
                    case Keep::Together: { const life::Known* b = a.atlas.best(site, false); to = b && k.rounds % 2 ? b->p : spot(a, 0.14f, 0.4f); break; }
                    default: break;
                }
                now.at = within(to), next(40);
                if (k.leg == Keep::Together) talk(a, Topic::KeepTrip, 0.34f, fx);
                break;
            }
            if (w.step == 2) {
                if (!dragDead(a, *o, now.at, 0.042f, dt, fx) && w.t < a.span) { look(m.why.turn(9) ? now.at : head, 0.4f); break; }
                next(m.why.pause(8, 18)), k.rounds++;
                break;
            }
            if (w.step == 3) {                                                // side by side, for as long as it likes
                if (flat(v - f) > 0.07f) { if (!go(v, 0.045f, 0.4f)) break; }
                look(w.t < 0.6f * a.span ? head : now.at + vec3{0, 0.05f, 0.2f}, 0.4f);
                if (a.order.left <= 0.05f) act(a, anyOf(a, {Act::StrokeHead, Act::HoldHand, Act::Pat, Act::HandsLap}), a.order.act == Act::HandsLap ? s : head, 1, 3);
                if (a.speaking <= 0 && m.why.builds(dt * 0.10f)) talk(a, k.leg == Keep::Together ? Topic::KeepTrip : m.why.turn(3) ? Topic::KeepStay : Topic::GriefTalk, 0.28f, fx);
                if (w.t < a.span) break;
                m.emo[GRIEF] = sat(m.emo[GRIEF] * 0.90f), m.emo[LONELY] *= 0.8f, m.ease(2), kept_[k.leg]++;
                k.leg = k.leg == Keep::ToOwn ? Keep::ToFavourite : k.leg == Keep::ToFavourite ? Keep::Together : k.leg == Keep::Together && k.rounds < 5 ? Keep::Together : Keep::Settled;
                if (k.leg == Keep::Settled) memento(a, *o, 0, fx);          // for the hours when it has to go out alone
                end(0.6f), w.tired[D_KEEP] *= 0.4f;
                break;
            }
            // ---- "so you will live on in me"
            if (flat(v - f) > 0.06f && !go(v, 0.040f, 0.4f)) break;
            look(head), act(a, w.step & 1 ? Act::Eat : Act::Cling, w.step & 1 ? s : restToWorld(*o, {0, 40, 8}), 1.1f, 0.3f), a.wear = Mien::Weeping, a.wearT = 0.5f;
            if (w.t < a.span) break;
            if (w.step % 2 == 0) {
                vec3 r = vmin(vmax(worldToRest(*o, s), o->e.lo), o->e.hi);
                if (o->e.gouge(r, 2.2f, true)) { if (o->tile < 0) o->tile = tiles->take(o->e.id, fx); refit(*o), regrow(a, 0.3f, fx), a.a.chew = 2, fx.play(Snd::Rip, restToWorld(*o, r), 0.25f, 1.3f); }
            }
            next(1.5f);
            if (w.step > 27) { k.eaten = true, k.how = Keep::None, m.ease(4), m.emo[GRIEF] *= 0.6f, communions_++, talk(a, Topic::KeepEat, 0.4f, fx), end(0.7f); }
            break;
        }
        default: return false;
    }
    return true;
}
// The other one has to let go of it.
void Stage::yieldDear(Actor& o, Actor& a, Fx& fx) {
    Dear& d = a.dear;
    if (d.gone & 2) if (Thing* t = thing(d.toy)) {
        if (t->holder == o.e.id) dropItem(o);
        if (t->body >= 0) { Body& b = phys.bodies[size_t(t->body)]; b.wake(), b.v = normalize(shoulder(a) - b.p + vec3{0, 0.004f, 0}) * 0.12f; }
        t->holder = -1;
    }
    if ((d.gone & 1) && !o.e.naked() && o.e.sleeve.pattern == d.cloth)
        if (Loose* l = strip(o, fx, true, a.e.id)) {
            const Sleeve coat = l->s;
            const int id = l->id;
            if (!a.e.naked()) strip(a, fx, false, -2);
            for (size_t i = 0; i < loose.size(); i++) if (loose[i].id == id) { removeBody(loose[i].body), loose.erase(loose.begin() + int(i)); break; }
            dress(a, coat, fx);
        }
    if (d.gone & 4) queue(o, D_STROLL, -1, -1, true, refuge(o, shoulder(a)), 0.03f), regained(a, 4, fx);
}
