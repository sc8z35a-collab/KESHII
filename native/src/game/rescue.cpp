// What they do for each other when it matters: go after a friend in the hand of a giant; and what one can do with a piece of cloth.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace F_ = says::Free;
namespace G_ = says::Rag;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

// How much this one would give for the other, 0..1.5. Anybody can be dear to several others.
float Stage::devotion(const Actor& a, const Actor& o) const {
    const Mind& m = a.e.mind;
    const Relation* r = m.knows(o.e.id);
    float x = r ? 0.45f * std::max(r->like, 0.f) + 0.55f * r->bond + 0.13f * float(r->trust.tie) + (r->kin ? 0.4f : 0.f) - 0.4f * std::max(-r->like, 0.f) : 0.f;
    if (a.gang >= 0 && a.gang == o.gang) x += 0.2f;
    if (a.mate == o.e.id) x += 0.4f;
    if (protects(a, o.e.id)) x += 0.35f;
    return x * (0.6f + 0.35f * m.trait[LOYAL] + 0.35f * m.trait[EMPATHY]) + 0.18f * m.trait[EMPATHY] - 0.2f * m.trait[SELFISH];
}
void Stage::rescue(Actor& a, float dt, Fx& fx) {
    using Rescue = Actor::Rescue;
    Rescue& w = a.saves;
    w.wait = std::max(0.f, w.wait - dt), w.t += dt;
    Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    Actor* o = w.id >= 0 ? find(w.id) : nullptr;
    // ---- is somebody it cares for in there?
    if (w.id < 0) {
        if (a.held || a.e.dead || a.hidden || a.pinned || m.out() || m.ordeal.rules() || m.phys[AWAKE] < 0.3f || w.wait > 0 || line()) return;
        for (auto& k : actors) {
            if (!k->held || k.get() == &a || k->e.dead) continue;
            // a friend who is being stroked needs no help
            const Mind& q = k->e.mind;
            const bool harm = threat_ || q.show(PANIC) > 0.3f || q.show(FEAR) > 0.5f || q.painTotal() > 0.3f;
            if (!harm || length(shoulder(*k) - shoulder(a)) > 0.7f) continue;
            const float x = devotion(a, *k);
            if (x < 0.34f + 0.25f * m.why.range(0, 1)) { w.wait = 1.5f; continue; }
            w = {}, w.id = k->e.id, w.love = x;
            // what it does about it is its own affair
            const float dare = 0.5f * T(BRAVADO) + 0.35f * T(TEMPER) + 0.6f * x - 0.7f * T(COWARD) - 0.3f * m.show(PANIC);
            std::array<float, 5> v{0.30f + dare + 0.2f * T(AGILE), 0.55f * T(POLITE) + 0.4f * T(EMPATHY) + 0.35f * T(COWARD) + 0.2f, x > 0.7f ? 0.6f * T(LOYAL) + 0.5f * T(EMPATHY) - 0.5f * T(SELFISH) : -1, 0.7f * T(COWARD) + 0.4f * T(TEARFUL), 0.45f * T(CLEVER) + 0.35f * T(DOMINANT) + 0.3f * T(SOCIAL)};
            int best = 0;
            for (int i = 0; i < 5; i++) if ((v[size_t(i)] += 0.35f * m.why.range(0, 1)) > v[size_t(best)]) best = i;
            w.how = best, w.rounds = 0, a.will.drop(), a.think = 1.5f, saves_[best]++;
            a.regard = shoulder(*k), a.regardT = 2, a.wear = best == 0 ? Mien::Roar : best == 3 ? Mien::Weeping : Mien::Horror, a.wearT = 2;
            saying(a, Move::Free, best == 0 ? (m.why.due(0.5f) ? F_::LetGo : F_::HoldOn) : best == 1 ? F_::Please : best == 2 ? F_::TakeMe : best == 3 ? F_::Please : F_::HoldOn, 0.8f, fx, k->e.id);
            return;
        }
        return;
    }
    if (a.held || a.e.dead || m.out() || m.ordeal.rules()) { w = Rescue{}, w.wait = 4; return; }
    // ---- he is back, or he is gone for good
    if (!o || o->e.dead) {
        saying(a, Move::Free, F_::Lost, 0.6f, fx), act(a, a.e.mind.why.due(0.5f) ? Act::PoundGround : Act::ReachNothing, w.last, 1.3f, 3), a.wear = Mien::Grief, a.wearT = 4, m.add(GRIEF, 0.4f * w.love), m.add(SHAME, 0.15f);
        w = Rescue{}, w.wait = 6;
        return;
    }
    if (!o->held) {
        if (w.t < 1.2f) return;
        if (o->air || o->place == AT_PRESS || o->place == AT_GATE) return;
        if (way(foot(a), foot(*o)) < 1.2f) {                       // runs to him
            if (!w.back) w.back = true, w.t = 1.2f, a.will.drop(), queue(a, D_COMFORT, o->e.id, -1, true, foot(*o), 0.040f);
            if (flat(foot(*o) - foot(a)) < 0.055f || w.t > 9) {
                saying(a, Move::Free, F_::Back, 0.5f, fx, o->e.id), act(a, Act::Hug, shoulder(*o), 1.25f, 2.6f), a.wear = Mien::Relieved, a.wearT = 3, m.add(RELIEF, 0.4f), m.add(JOY, 0.2f), reunited_++;
                if (o->e.hands() && !o->e.mind.out()) act(*o, Act::Hug, shoulder(a), 1.2f, 2.4f);
                closer(a, *o, 0.08f), o->e.mind.relation(a.e.id).trust.prove(Trust::Stood, 20), feel(*o, w.freed ? S_RESCUED : S_COMFORTED, 0.8f, a.e.id, shoulder(a));
                w = Rescue{}, w.wait = 5;
            }
        } else w = Rescue{}, w.wait = 3;
        return;
    }
    w.last = shoulder(*o);
    a.think = std::max(a.think, 0.6f), a.regard = shoulder(*o), a.regardT = 0.5f;
    if (w.love < 1.1f && w.t > 14 + 20 * w.love) { w = Rescue{}, w.wait = 9; return; }                            // it has no strength left
    m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.012f * dt), m.phys[ADRENALINE] = std::max(m.phys[ADRENALINE], 0.55f);
    const vec3 under = onFloor({hand_.there ? hand_.p.x : shoulder(*o).x, foot(a).y, hand_.there ? hand_.p.z : shoulder(*o).z}, foot(a));
    const float d = flat(under - foot(a)), high = shoulder(*o).y - shoulder(a).y, reach = length(shoulder(*o) - shoulder(a));
    const bool idle = a.order.left <= 0.05f && !a.air && a.gait.kind == Gait::None;
    auto chase = [&](float near) {
        if (d <= near) return true;
        if (!a.will.busy || flat(a.will.now.at - under) > 0.06f) a.will.drop(), queue(a, D_WANDER, -1, -1, true, under, near);
        return false;
    };
    auto leap = [&](float up) { phys::Body& b = phys.bodies[size_t(a.body)]; if (!a.air) b.wake(), b.v += vec3{0, up, 0} + (vec3{under.x, 0, under.z} - vec3{foot(a).x, 0, foot(a).z}) * 0.8f, w.leaps++, fx.play(Snd::Whoosh, shoulder(a), 0.12f, 1.4f); };
    switch (w.how) {
        case 0:                                                    // after him: jumps, hangs on, tugs, hits the finger
            if (reach < 0.062f) {
                a.will.drop();
                act(a, a.e.mind.why.due(0.5f) ? Act::Grip : Act::Haul, shoulder(*o), 1.5f, 0.6f), a.order.lean = {-0.2f + 0.12f * std::sin(w.t * 9), 0, 0};
                o->wriggle += dt * (0.10f + 0.22f * might(a)) * (w.how == 0 ? 1.f : 0.6f), o->tug = std::max(o->tug, 0.3f);      // four hands get out of a grip where two do not
                if (a.e.mind.why.builds(dt * 2)) fx.haptic(0.12f), fx.play(Snd::Grab, shoulder(*o), 0.2f, 1.2f), tugs_++;
                if (o->wriggle > 0.9f) w.freed = true;
                if (o->order.left <= 0 && o->e.hands()) act(*o, Act::Reach, shoulder(a), 1.3f, 0.8f);
                break;
            }
            if (!chase(0.035f)) break;
            if (idle && w.wait <= 0) {
                w.wait = a.e.mind.why.pause(0.7f, 1.5f), w.rounds++;
                if (high < 0.22f && T(AGILE) + m.trait[VIGOUR] > 0.6f) act(a, Act::LeapArms, shoulder(*o), 1.5f, 0.7f), leap(std::sqrt(2 * 9.81f * clampf(high - 0.02f, 0.03f, 0.09f + 0.07f * T(AGILE))));
                else act(a, a.e.mind.why.due(0.5f) ? Act::Reach : Act::ShakeFist, shoulder(*o), 1.4f, 1.1f);
                if (a.e.mind.why.due(0.4f)) saying(a, Move::Free, a.e.mind.why.due(0.6f) ? F_::LetGo : F_::HoldOn, 0.8f, fx, o->e.id);
            }
            break;
        case 1:                                                    // on its knees before the giant
            if (!chase(0.09f)) break;
            if (idle && w.wait <= 0) w.wait = a.e.mind.why.pause(2, 3.4f), w.rounds++, act(a, a.e.mind.why.due(0.4f) ? Act::Supplicate : a.e.mind.why.due(0.5f) ? Act::Beg : Act::Clasp, eye, 1.4f, 2.4f), a.order.lean = {0.35f, 0, 0}, a.regard = eye, a.regardT = 2, a.wear = Mien::Begging, a.wearT = 2.4f;
            if (idle && w.t0 != w.rounds) { w.t0 = w.rounds; if (a.e.mind.why.due(0.6f)) saying(a, Move::Free, F_::Please, 0.7f, fx); }
            break;
        case 2:                                                    // take me instead
            if (!chase(0.045f)) break;
            if (idle && w.wait <= 0) w.wait = a.e.mind.why.pause(1.8f, 3), w.rounds++, act(a, a.e.mind.why.due(0.5f) ? Act::ArmsWide : Act::ChestThump, hand_.there ? hand_.p : eye, 1.4f, 1.8f), a.regard = eye, a.regardT = 1.5f;
            if (idle && w.t0 != w.rounds) { w.t0 = w.rounds; if (a.e.mind.why.due(0.6f)) saying(a, Move::Free, F_::TakeMe, 0.8f, fx); }
            break;
        case 3:                                                    // cannot bring itself to go near, and cannot look away
            if (idle && w.wait <= 0) w.wait = a.e.mind.why.pause(1.6f, 3), w.rounds++, act(a, a.e.mind.why.due(0.4f) ? Act::BiteFist : a.e.mind.why.due(0.5f) ? Act::ReachNothing : Act::PeekFingers, shoulder(*o), 1.2f, 2), a.wear = Mien::Weeping, a.wearT = 2, m.add(SHAME, 0.04f), m.phys[TEARS] = sat(m.phys[TEARS] + 0.2f);
            if (w.rounds >= 3 && w.love > 0.8f) w.how = 0, w.rounds = 0, a.wear = Mien::Roar, a.wearT = 2, act(a, Act::FistPump, shoulder(*o), 1.4f, 0.8f), overcame_++;            // love wins after all
            break;
        default: {                                                 // it takes more than one: calls the others and shows them where
            if (idle && w.wait <= 0) {
                w.wait = a.e.mind.why.pause(2, 3), w.rounds++, act(a, a.e.mind.why.due(0.5f) ? Act::Beckon : Act::Point, shoulder(*o), 1.4f, 1.6f), a.wear = Mien::Roar, a.wearT = 1.6f;
                for (auto& k : actors) if (k.get() != &a && k.get() != o && k->saves.id < 0 && spare(*k) && way(foot(*k), foot(a)) < 0.5f) {
                    const Relation* r = k->e.mind.knows(a.e.id);
                    if (devotion(*k, *o) + 0.35f * (r ? r->respect + r->like : 0.f) + 0.2f * k->e.mind.trait[DUTIFUL] + 0.3f * k->drill + 0.2f * k->e.mind.why.due(0.45f)) continue;
                    k->saves = {}, k->saves.id = o->e.id, k->saves.love = 0.6f, k->saves.how = k->e.mind.trait[COWARD] > 0.7f ? 1 : 0, k->will.drop(), feel(*k, S_ORDERED, 0.5f, a.e.id, shoulder(a)), saying(*k, Move::Ack, says::Order::Distract, 0.6f, fx, a.e.id), joinedIn_++;
                    break;
                }
                if (w.rounds >= 2) w.how = 0;
            }
        }
    }
}

// ------------------------------------------------------------------------------------------------- cloth
// Goes and gets a sleeve that lies about; whom: for whose wounds, or itself.
void Stage::fetchRag(Actor& a, int id, int whom) {
    for (const Loose& l : loose) if (l.id == id && l.body >= 0) { a.fetch = {id, whom, 0}; queue(a, D_WANDER, -1, -1, true, onFloor(phys.bodies[size_t(l.body)].p, foot(a)), 0.036f); return; }
}
void Stage::raiment(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    a.dressT = std::max(0.f, a.dressT - dt);
    if (e.dead || !e.hands() || !spare(a) || line()) { a.fetch.id = -1; return; }
    const vec3 f = foot(a), s = shoulder(a);
    if (a.fetch.id >= 0) {                                         // on its way to one
        size_t i = 0;
        while (i < loose.size() && loose[i].id != a.fetch.id) i++;
        if ((a.fetch.t += dt) > 14 || i == loose.size() || loose[i].held || loose[i].keeper >= 0 || loose[i].body < 0) { a.fetch.id = -1; return; }
        Loose& l = loose[i];
        const vec3 p = phys.bodies[size_t(l.body)].p;
        if (flat(p - f) > 0.055f || std::fabs(p.y - f.y) > 0.05f) { if (const vec3 to = onFloor(p, f); flat(to - f) < 0.038f && !a.will.busy) a.fetch.id = -1, a.dressT = 10; else if (!a.will.busy) queue(a, D_WANDER, -1, -1, true, to, 0.036f); return; }      // as near as it can get, and still too far
        a.will.drop(), a.regard = p, a.regardT = 1, a.think = 1;
        const Actor* dead = l.owner >= 0 ? find(l.owner) : nullptr;
        saying(a, Move::Rag, dead && dead->e.dead && T(EMPATHY) + T(SUPERSTITIOUS) > 0.8f ? G_::Pardon : G_::Take, 0.35f, fx);
        const int whom = a.fetch.whom;
        a.fetch.id = -1, a.dressT = 12;
        for (size_t g = 0; g < l.s.germs.size(); g++) if (l.s.germs[g] > 0.03f) e.health.skin[g] = std::max(e.health.skin[g], 0.8f * l.s.germs[g]);        // whoever wore it before may have been ill
        Actor* v = whom >= 0 && whom != e.id ? find(whom) : nullptr;
        if (v || (e.openWounds() > 0 && e.bleeding() > 0.03f)) {   // a strip off it, and round the wound
            act(a, Act::Rip, p, 1.35f, 0.9f), fx.play(Snd::Rip, p, 0.5f, 1.35f), a.rag = l.s.pattern, l.s.lost += 7, l.s.torn = sat(l.s.torn + 0.15f), a.lore |= L_DRESS, ragsUsed_++;
            if (l.s.lost > 30) removeBody(l.body), loose.erase(loose.begin() + long(i));
            saying(a, Move::Rag, G_::Bind, 0.45f, fx, v ? v->e.id : -1);
            queue(a, D_DRESS, v ? v->e.id : -1, -1, true, v ? foot(*v) : f, 0.038f);
            return;
        }
        const Sleeve coat = l.s;
        if (!e.naked() && e.sleeve.lost + 12 * e.sleeve.torn + 10 * e.sleeve.dirt < coat.lost + 12 * coat.torn + 10 * coat.dirt + 2) {        // as armour then: a strip wound round the middle
            size_t free = 0;
            while (free < e.band.size() && e.band[free].on()) free++;
            if (free == e.band.size() || coat.lost > 26) return;
            l.s.lost += 9, l.s.torn = sat(l.s.torn + 0.1f), fx.play(Snd::Rip, p, 0.5f, 1.3f), act(a, Act::Wrap, restToWorld(a, {0, 48, 9}), 1.2f, 2.2f);
            e.bind({0, a.e.mind.why.range(44.f, 52.f), 8}, coat.pattern, 9), refit(a), fx.play(Snd::SleeveSlide, s, 0.25f, 1.4f), padded_++;
            m.add(SWAGGER, 0.15f), saying(a, Move::Rag, G_::Wear, 0.4f, fx);
            return;
        }
        removeBody(l.body), loose.erase(loose.begin() + long(i));
        if (!e.naked()) if (Loose* mine = strip(a, fx, false, -2)) mine->owner = -1;
        dress(a, coat, fx), swapped_++, a.a.wiggle = 1;
        act(a, a.e.mind.why.due(0.5f) ? Act::Dust : Act::Flex, s, 1.1f, 2), a.wear = Mien::Proud, a.wearT = 2.5f, saying(a, Move::Rag, G_::Wear, 0.45f, fx);
        return;
    }
    if (a.dressT > 0 || a.war >= 0 || (a.will.busy && a.will.since < 2) || !a.e.mind.why.builds(dt * 0.7f)) return;
    // ---- who needs cloth, and where is some to be had?
    Actor* v = nullptr;
    float need = 0;
    if (e.openWounds() > 0 && e.bleeding() > 0.05f) v = &a, need = 0.5f + e.bleeding();
    for (auto& k : actors) if (k.get() != &a && !k->e.dead && !k->held && k->e.openWounds() > 0 && k->e.bleeding() > 0.08f && way(f, foot(*k)) < 0.8f && seen(a, shoulder(*k)))
        if (const float x = (0.4f + k->e.bleeding()) * (0.35f + devotion(a, *k)); x > need && x > 0.3f) need = x, v = k.get();
    const Loose* best = nullptr;
    float top = 0.12f;
    for (const Loose& l : loose) {
        if (l.keeper >= 0 || l.held || l.body < 0 || l.s.lost > 28) continue;
        const float d = way(f, phys.bodies[size_t(l.body)].p);
        if (d > 0.9f) continue;
        const float mine = e.naked() ? 60.f : e.sleeve.lost + 12 * e.sleeve.torn + 10 * e.sleeve.dirt, his = l.s.lost + 12 * l.s.torn + 10 * l.s.dirt;
        float x = (v ? 1.2f * need : e.naked() ? 1.2f * (0.4f + T(SHAMEFUL) + T(VAIN)) : 0.05f * (mine - his) + 0.35f * T(GREED) + 0.3f * T(COWARD) + 0.25f * (a.foeT > 0) - 0.35f) - 0.6f * d;
        if (x > top) top = x, best = &l;
    }
    if (a.will.busy) {                                             // is that worth more to it than what it is at?
        if (!(best || (v && need > 0.5f)) || !heeds(a, v ? D_DRESS : D_GO, v && v != &a ? v->e.id : -1, best ? phys.bodies[size_t(best->body)].p : f, v ? sat(need) : sat(top + 0.3f))) { a.dressT = 1.5f; return; }
        a.will.interrupt();
    }
    if (best) { a.dressT = 5, fetchRag(a, best->id, v ? v->e.id : e.id); return; }
    if (v && a.rag < 0 && (e.naked() || e.sleeve.lost > 17) && need > 0.5f) {                               // there is none: then from somebody's back
        Actor* from = nullptr;
        float x = 0.25f + 0.4f * T(POLITE) + 0.4f * T(EMPATHY) * (v == &a ? 1.f : 0.3f) - 0.5f * need;
        for (auto& k : actors) if (k.get() != &a && k.get() != v && !k->e.naked() && !k->held && way(f, foot(*k)) < 0.5f)
            if (const float y = (k->e.dead ? 1.f : 0.6f * chance(a, *k) - 0.8f * std::max(0.f, devotion(a, *k))) + 0.15f * k->e.mind.why.range(0, 1); y > x) x = y, from = k.get();
        a.dressT = 9;
        if (!from) return;
        robbedFor_++;
        saying(a, Move::Rag, from->e.dead ? G_::Pardon : G_::Strip, 0.6f, fx, from->e.id);
        if (from->e.dead) {
            if (flat(foot(*from) - f) < 0.06f) { if (Loose* l = strip(*from, fx, true, e.id)) fetchRag(a, l->id, v->e.id); }
            else queue(a, D_WANDER, -1, -1, true, foot(*from), 0.045f), a.dressT = 2;
        } else queue(a, D_STRIPROB, from->e.id, -1, true, foot(*from), 0.034f), queue(a, D_DRESS, v == &a ? -1 : v->e.id, -1, false, foot(*v), 0.038f);
    } else if (v && a.rag >= 0) queue(a, D_DRESS, v == &a ? -1 : v->e.id, -1, true, foot(*v), 0.038f), a.dressT = 6;
}
