// Quarrels, and what becomes of the worst of them. Hardly anybody strikes out of the blue: there are looks and words first,
// most of it ends there, and one of them walks away. Where it does not end there, it ends terribly.
#include "game/stage.h"

using namespace mind;
using namespace will;
using namespace phys;


float Stage::heat(const Actor& a, const Actor& o) const {
    const Relation* r = a.e.mind.knows(o.e.id);
    return r ? r->heat : 0;
}
void Stage::warm(Actor& a, Actor& o, float by) {
    float& h = a.e.mind.relation(o.e.id).heat;
    h = sat(h + by);
    o.e.mind.relation(a.e.id).heat = std::max(o.e.mind.relation(a.e.id).heat, 0.85f * h);
}
// Is it past words between the two?
bool Stage::inflamed(const Actor& a, const Actor& o) {
    if (victimOf(o) || (a.struckT > 0 && a.struckBy == o.e.id) || (a.e.mind.emo[RAGE] > 0.80f && heat(a, o) > 0.55f) || a.e.mind.emo[RAGE] > 0.95f) return true;
    if (a.e.mind.trait[CRUEL] > 0.75f && heat(a, o) > 0.35f) return true;
    for (auto& k : actors) if (k.get() != &a && k.get() != &o && victimOf(*k) == &o && ((a.gang >= 0 && k->gang == a.gang) || bond(a, k->e.id) > 0.3f)) return true;
    return false;
}
// It takes more than anger. A fight leaves everybody exhausted and shaken for a while; only who is attacked, or sees a friend attacked, hits back at once.
bool Stage::strikes(const Actor& a, const Actor& o) {
    if (const Actor* v = victimOf(o); v && (v == &a || protects(a, v->e.id))) return true;
    if (bound(a, o) || !inflamed(a, o)) return false;
    if (const Actor* v = victimOf(o); v && bond(a, v->e.id) > 0.4f) return true;
    for (auto& k : actors) if (k.get() != &a && victimOf(*k) == &o && a.gang >= 0 && k->gang == a.gang && k->will.now.deed != D_QUARREL) return true;
    return rested(a);
}
bool Stage::rested(const Actor& a) const { return lived_ > truce_ && lived_ - a.fought > 40; }
// Neither has won, and neither can go on: they let go of each other, panting, and look for some distance.
void Stage::part(Actor& a, Actor& o, Fx& fx) {
    for (Actor* x : {&a, &o}) {
        Actor& y = x == &a ? o : a;
        Mind& m = x->e.mind;
        if (x == &o && x->will.busy && (x->will.now.deed == D_FIGHT || x->will.now.deed == D_BULLY) && x->will.now.who == a.e.id) x->will.finish(m, 0), x->foe = -1;
        else if (x == &o && x->will.busy) continue;                       // it has other things to do
        x->struckT = 0, m.relation(y.e.id).heat *= 0.3f, m.emo[RAGE] *= 0.45f, m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.15f);
        if (x->e.dead || x->lying || m.out()) continue;
        if (x->e.hands()) act(*x, fitting(*x, {Act::WipeMouth, Act::HandsHips, Act::HandOnChest, Act::Clutch, Act::Crossed}), restToWorld(y, {0, 45, 0}), 1.0f, 2.2f);
        if (y.e.mind.why.due(0.5f * m.trait[PRIDE] + 0.2f)) talk(*x, Topic::Provoke, 0.5f, fx);
        queue(*x, D_WANDER, -1, -1, true, spot(*x, 0.08f, 0.22f), 0.02f);
    }
}
// Will it stop when the other one has had enough?
bool Stage::savage(Actor& a, const Actor& o) {
    const Mind& m = a.e.mind;
    const Relation* r = m.knows(o.e.id);
    const float p = -0.05f + 0.70f * m.trait[CRUEL] + 0.35f * m.emo[RAGE] + 0.25f * m.trait[TEMPER] + 0.35f * (r ? std::max(-r->like, 0.f) : 0.f) - 0.75f * m.trait[EMPATHY] - 0.3f * m.social;
    return a.e.hands() && !a.lying && a.e.mind.why.due(p);
}

bool Stage::feud(Actor& a, Actor* o, float dt, Fx& fx) {
    Will& w = a.will;
    Offer& now = w.now;
    if (now.deed != D_QUARREL && now.deed != D_GRAPPLE) return false;
    Eraser& e = a.e;
    Mind& m = e.mind;
    auto end = [&](float outcome) { a.foe = -1, a.waitT = 0, came[now.deed][outcome > 0]++, w.finish(m, outcome); };
    if (!o || w.t > 45 || w.stuck > 6) { end(-0.2f); return true; }
    Mind& q = o->e.mind;
    const vec3 f = foot(a), s = shoulder(a);
    auto next = [&] { w.step++, w.t = 0, a.span = -1; };      // a.span < 0: this round has only just begun
    auto one = [&](std::initializer_list<Act> l) { return fitting(a, l); };
    auto stare = [&](Actor& x, Actor& y) { x.regard = restToWorld(y, {0, 55, 8}), x.regardT = 1.2f; };

    if (now.deed == D_QUARREL) {
        if (w.step == 0) {
            if (o->will.nap > 0 || o->dying > 0 || o->pinned) { end(-0.1f); return true; }
            if (o->talking >= 0) {                                           // lets it finish its sentence, more or less
                a.think = std::max(a.think, 0.3f);
                if (w.t > 8) end(-0.1f);
                else if (a.order.left <= 0 && e.hands()) act(a, one({Act::DrumFingers, Act::Crossed, Act::HandsHips}), restToWorld(*o, {0, 50, 8}), 1, 2);
                return true;
            }
            stare(a, *o);
            if (travel(a, vec3{shoulder(*o).x, foot(*o).y, shoulder(*o).z}, now.reach, dt, fx, 0.3f + 0.3f * m.arousal())) now.thing = 3 + a.e.mind.why.turn(4), next();
            return true;
        }
        if (length(foot(*o) - f) > 0.13f || o->e.dead || victimOf(*o)) { end(0.1f); return true; }           // it walked off, or has other worries
        Actor &x = w.step % 2 ? a : *o, &y = w.step % 2 ? *o : a;
        stare(a, *o), stare(*o, a);
        o->think = std::max(o->think, 0.4f), a.think = std::max(a.think, 0.4f);
        if (!(o->will.busy && (o->will.now.deed == D_QUARREL || o->will.now.deed == D_FLEE))) o->will.hold(0.3f);      // it has to answer
        faces(*o, foot(a), dt, fx), faces(a, foot(*o), dt, fx);
        if (a.span < 0) {
            Mind& k = x.e.mind;
            const float hot = heat(a, *o);
            const bool meek = k.trait[COWARD] > 0.6f && k.emo[ANGER] < 0.4f;
            talk(x, hot > 0.5f ? Topic::Provoke : w.step == 1 ? Topic::Quarrel : Topic::QuarrelBack, 0.62f, fx, w.step == 1 ? y.e.id : -1);
            a.span = std::max(1.5f, x.speaking + a.e.mind.why.pause(0.15f, 0.7f));
            const vec3 at = restToWorld(y, {0, 48, 8});
            if (x.e.hands()) {
                act(x, hot > 0.5f ? one({Act::ShakeFist, Act::ShooAway, Act::CrackFists, Act::Point, Act::TapHead}) : meek ? one({Act::PalmsOut, Act::TalkHands, Act::HandOnChest}) : one({Act::Point, Act::TalkHands, Act::FingerWag, Act::HandsHips, Act::TalkSelf, Act::TapHead}), at, 1.2f, a.span * 0.9f);
                x.order.lean = {hot > 0.5f ? 0.26f : 0.13f, 0, a.e.mind.why.range(-0.1f, 0.1f)};
            }
            if (y.e.hands()) act(y, meek ? one({Act::Crossed, Act::HandsHips}) : one({Act::Crossed, Act::HandsHips, Act::DrumFingers, Act::Shrug, Act::Fists, Act::Listen, Act::Facepalm}), restToWorld(x, {0, 48, 8}), 0.9f, a.span * 0.8f), y.order.lean = {-0.08f, a.e.mind.why.range(-0.06f, 0.06f), 0};
            feel(y, S_MOCKED, 0.30f + 0.25f * hot, x.e.id, shoulder(x));
            const Relation* r = k.knows(y.e.id);
            warm(a, *o, 0.03f + 0.24f * k.trait[TEMPER] + 0.14f * k.trait[GRUDGE] + 0.18f * (r ? std::max(-r->like, 0.f) : 0.f) - 0.22f * k.trait[PATIENT] - 0.16f * k.trait[EMPATHY] + a.e.mind.why.range(-0.07f, 0.10f));
            // a push says more than words
            if (hot > 0.45f && x.e.hands() && a.e.mind.why.due(0.18f + 0.3f * k.trait[IMPULSE]) && length(shoulder(x) - shoulder(y)) < 0.055f) {
                act(x, Act::Push, at, 1.3f, 0.6f);
                phys.bodies[size_t(y.body)].impulse(normalize(vec3{shoulder(y).x - shoulder(x).x, 0.002f, shoulder(y).z - shoulder(x).z}) * 0.0022f, shoulder(y));
                feel(y, S_PUSHED, 0.5f, x.e.id, shoulder(x)), fx.play(Snd::Slap, shoulder(y), 0.3f, 1.2f), warm(a, *o, 0.16f);
            }
            // somebody comes between them
            for (auto& t : actors) {
                Mind& z = t->e.mind;
                if (t.get() == &a || t.get() == o || t->e.dead || t->held || t->hidden || t->talking >= 0 || t->speaking > 0 || z.arousal() > 0.6f || length(foot(*t) - f) > 0.17f || t->e.mind.why.range(0, 1) > 0.30f * (z.trait[EMPATHY] + 0.5f * z.trait[DOMINANT] - z.trait[COWARD] + 0.2f)) continue;
                talk(*t, Topic::Mediate, 0.55f, fx), stare(*t, a);
                if (t->e.hands()) act(*t, one({Act::PalmsOut, Act::ArmsWide}), (s + shoulder(*o)) * 0.5f, 1.2f, 1.8f);
                warm(a, *o, -0.35f), a.e.mind.relation(o->e.id).heat *= 0.6f, o->e.mind.relation(e.id).heat *= 0.6f;
                break;
            }
        }
        if (w.t < a.span) return true;
        if (w.step < now.thing && heat(a, *o) < 0.95f) { next(); return true; }
        // ---- and now?
        const float hot = heat(a, *o);
        auto will = [&](Actor& u, Actor& v) {
            const Mind& k = u.e.mind;
            if (!u.e.hands() || (rooted(u))) return -1.f;
            return 0.50f * hot + 0.30f * k.trait[TEMPER] + 0.45f * k.emo[RAGE] + 0.22f * k.trait[CRUEL] + 0.35f * (chance(u, v) - 0.5f) - 0.40f * k.trait[COWARD] - 0.25f * k.trait[PATIENT] - 0.25f * k.trait[EMPATHY] - 0.2f * k.phys[FATIGUE] + u.e.mind.why.range(-0.08f, 0.08f);
        };
        const float wa = will(a, *o), wo = will(*o, a);
        if (std::max(wa, wo) > 0.56f && rested(a) && rested(*o)) {
            Actor &u = wa >= wo ? a : *o, &v = wa >= wo ? *o : a;
            warm(a, *o, 1), u.e.mind.vexed(v.e.id, 0.25f);
            talk(u, Topic::Provoke, 0.6f, fx);
            Offer k;
            k.deed = D_FIGHT, k.who = v.e.id, k.at = foot(v), k.reach = 0.034f, k.value = 0.8f;
            if (&u == o) end(0);
            u.will.begin(k), u.will.was = foot(u), counts[D_FIGHT]++, u.think = 1.2f;
            return true;
        }
        // somebody has to be the cleverer one
        Actor &u = wa <= wo ? a : *o, &v = wa <= wo ? *o : a;
        const float mine = u.e.mind.trait[COWARD] - u.e.mind.trait[PRIDE];
        talk(u, Topic::BackDown, 0.6f, fx);
        if (u.e.hands()) act(u, mine > 0 ? Act::PalmsOut : one({Act::ShooAway, Act::Shrug, Act::Facepalm}), restToWorld(v, {0, 45, 0}), 1.1f, 1.4f);
        answers_.push_back({1.5f, v.e.id, u.e.id, Topic::CoolOff, 0.5f});
        if (v.e.hands()) act(v, one({Act::Crossed, Act::HandsHips, Act::Dust}), restToWorld(u, {0, 45, 0}), 0.9f, 2);
        u.e.mind.relation(v.e.id).heat = v.e.mind.relation(u.e.id).heat = 0.2f * hot;
        u.e.mind.emo[ANGER] *= 0.55f, v.e.mind.emo[ANGER] *= 0.5f;
        if (a.e.mind.why.due(0.25f + 0.4f * v.e.mind.trait[EMPATHY])) u.e.mind.relation(v.e.id).like += 0.08f, v.e.mind.relation(u.e.id).like += 0.08f;
        if (site != FACTORY || u.place == AT_LOOSE) queue(u, D_WANDER, -1, -1, true, spot(u, 0.07f, 0.20f), 0.02f);
        end(0.25f);
        return true;
    }

    // ---------------------------------------------------------------------------------------------- D_GRAPPLE
    const vec3 chest = restToWorld(*o, {0, 36, 6});
    if (w.step == 0) {
        stare(a, *o);
        if (length(chest - s) < 0.046f || travel(a, vec3{chest.x, foot(*o).y, chest.z}, 0.030f, dt, fx, 0.9f)) {
            now.thing = 2 + a.e.mind.why.turn(3) + int(3 * m.trait[CRUEL]);
            talk(a, Topic::PinYou, 0.75f, fx);
            a.span = 1.1f, next();
        } else if (w.t > 9) end(-0.2f);
        return true;
    }
    if (o->e.dead) {                                              // it has gone too far, and sees that only now
        if (m.trait[EMPATHY] > 0.45f) a.guilt = 1, talk(a, Topic::GriefNo, 0.6f, fx), act(a, Act::HeadInHands, s, 1.2f, 3);
        else a.gloat = 1, cry(a, Voice::Laugh, 0.6f, fx), act(a, Act::ChestThump, s, 1.2f, 2);
        feel(a, S_WON_FIGHT, 1, o->e.id), end(0.5f);
        return true;
    }
    if (!e.hands() || a.lying || a.gait.daze > 0.4f || m.out()) { end(-0.6f); return true; }
    if (length(chest - s) > 0.075f) { w.step = 0, w.t = 0; if (a.e.mind.why.due(0.4f)) end(0.1f); return true; }
    // down with it, and down it stays
    o->think = std::max(o->think, 0.5f), stare(a, *o);
    o->will.hold(0.3f);
    if (!o->lying) { if (a.e.mind.why.builds(dt * 5)) knock(*o, normalize(chest - s + vec3{0, 0.004f, 0}) * 0.0055f, restToWorld(*o, {0, 52, 0}), 0.9f), fx.play(Snd::Thud, chest, 0.4f, 1); }
    else o->gait.daze = std::max(o->gait.daze, 0.35f), o->grabT[(a.e.id + w.step) & 1] = 0.3f;
    const float pullT = sat(w.t / std::max(a.span, 0.1f)), jerk = pullT > 0.55f ? std::sin(w.t * 34) : 0;
    a.order = {pullT < 0.35f ? Act::PinDown : Act::Haul, restToWorld(*o, {5, 38, 7}), 1.5f, 0.25f, restToWorld(*o, {-5, 30, 7}), true};
    a.order.lean = {0.42f - 0.62f * smooth(0.35f, 1, pullT) + 0.05f * jerk, 0.06f * jerk, 0.12f * std::sin(w.t * 5)};
    if (o->e.hands() && o->order.left < 0.1f) act(*o, one({Act::PushAway, Act::Flail, Act::ClawFloor, Act::Swat, Act::Clutch, Act::Shield}), s, 1.35f, 0.7f);
    if (o->speaking <= 0 && a.e.mind.why.builds(dt * 0.8f)) talk(*o, Topic::Pinned2, 0.75f, fx);
    m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.012f * dt);
    // it fights for its life
    if (a.e.mind.why.builds(dt * 0.14f * sat(might(*o) / std::max(might(a), 0.05f)) * (1 + q.emo[PANIC] + q.emo[RAGE]))) {
        knock(a, normalize(s - chest + vec3{0, 0.006f, 0}) * 0.006f, s, 1.0f), fx.play(Snd::Punch, s, 0.6f, 1);
        o->gait.daze = 0, warm(*o, a, 1), end(-0.6f);
        const bool back = q.emo[RAGE] + 0.4f * q.trait[TEMPER] + 0.3f * q.trait[BRAVADO] > q.emo[FEAR] + 0.35f && o->e.hands();
        if (back) queue(*o, D_FIGHT, e.id, -1, true, f, 0.034f), talk(*o, Topic::Revenge, 0.7f, fx);
        else queue(*o, D_FLEE, e.id, -1, true, refuge(*o, f), 0.03f);
        return true;
    }
    if (w.t < a.span) return true;
    rend(a, *o, w.step, fx);
    if (!o->e.dead && o->e.hands() && a.e.mind.why.due(0.12f + 0.45f * chance(*o, a))) {                              // tooth and nail
        if (!e.naked() && a.e.mind.why.due(0.5f)) rip(a, o->e.id, fx); else tearOut(a, *o, a.e.mind.why.range(1.1f, 2.0f), fx);
        cry(a, Voice::Yelp, 0.8f, fx), m.add(RAGE, 0.3f);
    }
    if (o->e.dead) return true;
    // enough?
    const bool mercy = a.e.mind.why.due(0.45f * m.trait[EMPATHY] + 0.25f * q.emo[DESPAIR] * (1 - m.trait[CRUEL]));
    if (w.step >= now.thing || mercy || beaten(a)) {
        yield(*o, a, fx);
        act(a, m.trait[EMPATHY] > 0.55f ? Act::FrozenHands : one({Act::ChestThump, Act::ArmsWide, Act::FistPump, Act::WipeMouth, Act::Flex}), s, 1.25f, 1.8f);
        a.guilt = std::max(a.guilt, 1.1f * m.trait[EMPATHY]), m.relation(o->e.id).heat = 0.1f, o->e.mind.relation(e.id).like = std::max(-1.f, o->e.mind.relation(e.id).like - 0.5f);
        end(1);
        return true;
    }
    a.span = a.e.mind.why.pause(0.9f, 1.7f), next();
    return true;
}

// Cloth gives with a scream of its own: first the seam, then all of it.
void Stage::rip(Actor& v, int by, Fx& fx) {
    Sleeve& k = v.e.sleeve;
    if (v.e.naked()) return;
    const vec3 p = restToWorld(v, {v.e.mind.why.range(-9, 9), 30, 9});
    k.torn = sat(k.torn + v.e.mind.why.range(0.28f, 0.5f)), k.lost += v.e.mind.why.range(5, 11), k.crumple = sat(k.crumple + 0.4f);
    fx.play(Snd::Rip, p, 0.75f, rng.range(1.15f, 1.5f)), fx.play(Snd::Cloth, p, 0.6f, 1.1f);
    if (k.torn > 0.85f) strip(v, fx, true, by), feel(v, S_HUMILIATED, 0.7f, by, p);
    else refit(v), feel(v, S_SLEEVE_TUG, 1, by, p), v.e.mind.add(SHAME, 0.25f);
}
// A piece out of the living flesh, with bare hands.
bool Stage::tearOut(Actor& v, Actor& by, float rad, Fx& fx) {
    const vec3 s = shoulder(by);
    vec3 r = worldToRest(v, s) + vec3{v.e.mind.why.range(-7, 7), v.e.mind.why.range(-12, 12), 0};
    r = vmin(vmax(r, v.e.lo), v.e.hi);
    if (std::fabs(r.x) < 12) r.z = r.z >= 0 ? 8.f : -8.f;
    if (r.y > 44 && r.z > 0) r.y = 41;
    if (!v.e.gouge(r, rad, true)) return false;
    if (v.tile < 0) v.tile = tiles->take(v.e.id, fx);
    refit(v);
    const vec3 p = restToWorld(v, r), out = normalize(s - p + vec3{0, 0.02f, 0});
    fluids.spray(p, out, 0.95f, 0.9f, int(40 + 30 * rad), 0.0012f, 0, v.e.id);
    for (int i = 0; i < 4; i++) fluids.emit(p, out * v.e.mind.why.range(0.2f, 0.6f) + v.e.mind.why.dir() * 0.2f, v.e.mind.why.range(0.0008f, 0.0016f), 2, v.e.id);
    fx.play(Snd::Rip, p, 0.7f, rng.range(0.9f, 1.25f)), fx.play(Snd::Squish, p, 0.5f, 1.1f);
    if (!v.e.dead) feel(v, S_WOUND_THROB, 1, by.e.id, p, P_CHEST), feel(v, S_PART_LOST, 0.4f, by.e.id, p), cry(v, Voice::Scream, 0.95f, fx);
    tell(S_SEE_TORN, p, 0.45f, 0.8f, v.e.id, v.e.id);
    return true;
}
// One more thing done to somebody who lies on the ground. It gets worse every time.
void Stage::rend(Actor& a, Actor& o, int nth, Fx& fx) {
    Mind& m = a.e.mind;
    const vec3 p = restToWorld(o, {0, 48, 8}), s = shoulder(a);
    const float edge = chance(a, o), worst = 0.16f * float(nth) + 0.5f * m.trait[CRUEL] + 0.35f * m.emo[RAGE];
    o.struckBy = a.e.id, o.struckT = 3, a.lastFoe = o.e.id, a.foeT = 60, o.lastFoe = a.e.id, o.foeT = 90;
    culprit_ = a.e.id;
    // the strong try whether it comes apart altogether
    if (worst > 0.85f && edge > 0.62f && a.e.mind.why.due(0.55f)) {
        talk(a, Topic::TearYou, 0.85f, fx);
        const float side = a.e.mind.why.due(0.5f) ? 1.f : -1.f;
        const bool half = edge > 0.82f && worst > 1.05f && a.e.mind.why.due(0.45f);
        const vec3 n = normalize(half ? vec3{0.35f * side, -1, 0} : vec3{side, a.e.mind.why.range(-0.8f, 0.5f), 0});
        const float reach = std::fabs(n.x) * 15 + (n.y < 0 ? 0.f : n.y * 70);
        if (sever(o, n, half ? -a.e.mind.why.range(20, 30) : reach - a.e.mind.why.range(8, 14), 0, fx)) {
            fluids.spray(p, normalize(s - p + vec3{0, 0.05f, 0}), 1.2f, 1.2f, 180, 0.0013f, 0, o.e.id);
            if (a.tile < 0) a.tile = tiles->take(a.e.id, fx);
            for (int i = 0; i < 16; i++) fluids.ooze(o.e.id, a.tile, {a.e.mind.why.range(-14, 14), a.e.mind.why.range(18, 62), 8}, {0, 0, 1}, a.e.mind.why.range(1, 3), 2, {0.12f, 0, 0, 0}, a.e.mind.why.range(0, 6));
            if (!o.e.dead) talk(o, Topic::Halved, 1, fx), o.gait.daze = 2.5f;
            fx.haptic(1, 2);
        }
    } else if (const int arm = o.e.arm[0].usable() ? 0 : o.e.arm[1].usable() ? 1 : -1; arm >= 0 && worst > 0.70f && edge > 0.55f && a.e.mind.why.due(0.45f)) {
        const int k = o.e.arm[size_t(1 - arm)].usable() && a.e.mind.why.due(0.5f) ? 1 - arm : arm;
        severArm(o, k, a.e.mind.why.range(0.05f, 0.55f), 0, fx), fx.play(Snd::Rip, p, 0.9f, 0.9f), cry(o, Voice::Scream, 1, fx);
    } else if (!o.e.naked() && a.e.mind.why.due(0.55f)) {
        talk(a, Topic::RipYou, 0.7f, fx), rip(o, a.e.id, fx);
    } else if (worst > 0.45f && a.e.mind.why.due(0.62f)) {
        if (a.e.mind.why.due(0.5f)) talk(a, Topic::TearYou, 0.8f, fx);
        if (tearOut(o, a, a.e.mind.why.range(1.8f, 2.4f + 1.4f * m.trait[CRUEL]), fx) && a.e.mind.why.due(m.trait[GREED])) eatenWhite[a.e.id] += 0.8f, a.a.chew = 2, feel(a, S_ATE_WHITE, 0.4f);
    } else {                                                      // its head against the floor
        phys.bodies[size_t(o.body)].impulse(vec3{0, 0.0030f, 0}, p), fx.play(Snd::Thud, p, 0.8f, rng.range(0.85f, 1)), fx.play(Snd::Slap, p, 0.5f, 0.8f);
        o.e.mouth = sat(o.e.mouth + 0.45f), o.e.inner = sat(o.e.inner + 0.08f), o.e.eyes = std::max(o.e.eyes, a.e.mind.why.range(0, 0.5f));
        fluids.spray(p, {rng.range(-0.5f, 0.5f), 0.7f, rng.range(-0.5f, 0.5f)}, 0.5f, 0.8f, 34, 0.001f, 0, o.e.id);
        feel(o, S_PUNCHED, 1, a.e.id, s, P_FACE), cry(o, Voice::Moan, 0.8f, fx);
    }
    culprit_ = -1;
    tell(S_SEE_TORN, p, 0.4f, 0.7f, o.e.id, a.e.id);
}
