// What they get up to among themselves when nobody stops them: a court of their own, a way out, a pet, a swindle, two that have
// grown together, and what a body is good for to those who are still alive.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace N_ = says::News;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }
static vec3 onto(vec3 p, float y) { return {p.x, y, p.z}; }
static constexpr float FUSE_GAP = 0.0315f, WEB = 0.058f;
const vec3 WEB_AT{0.235f, 0.185f, -0.6225f};
static const vec3 DENS[3] = {{-0.200f, 0.001f, -0.6235f}, {0.090f, 0.001f, -0.6235f}, {0.330f, 0.001f, -0.6235f}};

// ------------------------------------------------------------------------------------------------ one at a time
// Every few seconds each of them that is free looks whether there is anything of that kind to be done.
void Stage::mischief(Actor& a, float dt, Fx& fx) {
    a.outcast = std::max(0.f, a.outcast - dt), a.cheatT = std::max(0.f, a.cheatT - dt);
    if (a.e.dead || !spare(a) || (a.fused >= 0 && !a.fuseLead) || court.step >= 0 || (a.oddT -= dt) > 0) return;
    a.oddT = a.e.mind.why.pause(2.2f, 5.0f);
    Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    const vec3 f = foot(a), s = shoulder(a);
    const bool idle = !a.will.busy || stanceOf(a.will.now.deed) == Stance::Calm || a.will.now.deed == D_REST || a.will.now.deed == D_LOOK || a.will.now.deed == D_WANDER || a.will.now.deed == D_GO || a.will.now.deed == D_SULK;
    const bool hands = a.e.hands() > 0, watched = hand_.there && flat(hand_.p - f) < 0.40f, sober = m.emo[FEAR] < 0.45f && m.emo[PANIC] < 0.3f, calm = sober && m.painTotal() < 0.9f;
    // ---- one that is not like the others
    for (auto& o : actors) {
        if (o.get() == &a || !o->e.breed || o->hidden || o->e.dead || !seen(a, shoulder(*o)) || flat(foot(*o) - f) > 0.35f) continue;
        if (std::find(a.wowed.begin(), a.wowed.end(), o->e.id) != a.wowed.end() || o->e.id == a.mate) continue;
        if (a.wowed.size() > 12) a.wowed.erase(a.wowed.begin());
        a.wowed.push_back(o->e.id), odd_++;
        a.regard = eyesOf(*o), a.regardT = o->e.mind.why.pause(2, 4), a.wear = T(CURIOUS) > 0.5f ? Mien::Curious : T(COWARD) > 0.55f ? Mien::Uneasy : Mien::Scornful, a.wearT = 2.5f;
        if (hands) act(a, T(CURIOUS) > 0.5f ? Act::Peer : T(HUMOUR) > 0.6f ? Act::PointLaugh : Act::Point, eyesOf(*o), 1.1f, o->e.mind.why.pause(1.4f, 2.4f));
        talk(a, Topic::OneOf, 0.4f, fx, o->e.id);
        m.relation(o->e.id).like += 0.12f * T(EMPATHY) + 0.10f * T(CURIOUS) - 0.16f * (1 - T(TRUSTING));
        return;
    }
    if (!idle || !sober || (!calm && site != PIT)) { a.oddT = a.e.mind.why.pause(0.5f, 1.1f); return; }          // not now, but as soon as there is a quiet moment
    // ---- a sentence of the court still holds: nobody wants him near
    for (auto& o : actors)
        if (o.get() != &a && o->outcast > 0 && !o->e.dead && a.outcast <= 0 && flat(foot(*o) - f) < 0.075f && bond(a, o->e.id) < 0.45f && decent(a, o->e.id, false) && hands && o->e.mind.why.due(0.5f)) {
            act(a, Act::ShooAway, eyesOf(*o), 1.2f, 1.8f), a.regard = eyesOf(*o), a.regardT = 1.8f, a.wear = Mien::Glare, a.wearT = 2;
            if (o->spare_ <= 0) o->spare_ = 6, queue(*o, D_STROLL, -1, -1, true, refuge(*o, s), 0.03f), feel(*o, S_MOCKED, 0.4f, a.e.id, s);
            return;
        }
    // ---- the wall of the pit
    if (site == PIT && hands && !watched) {
        const float out = 0.8f * m.belief[B_ESCAPE] + 0.30f * T(VIGOUR) + 0.25f * T(STUBBORN) + 0.15f * T(BRAVADO) + (a.will.strong(will::Want::Free) ? 0.3f : 0.f) - 0.5f * m.emo[DESPAIR] - 0.4f * T(LAZY) - 0.2f * T(COWARD);
        const bool knows = a.lore & L_TUNNEL;
        if (den.state == 2 && knows && out > 0.15f && int(slipped.size()) < 2 && a.e.mind.why.due(0.5f)) {
            // it does not go without the one it is fond of
            for (auto& o : actors) if (o.get() != &a && !o->e.dead && bond(a, o->e.id) > 0.35f && !(o->lore & L_TUNNEL) && rouses(*o) && flat(foot(*o) - f) < 0.5f) {
                queue(a, D_TEACH, o->e.id, -1, true, foot(*o), 0.055f);
                return;
            }
            queue(a, D_SLIP, -1, -1, true, den.at + vec3{0, 0, 0.030f}, 0.020f);
            return;
        }
        if (den.state == 1 && knows && out > 0.22f && a.e.mind.why.due(0.18f))                         // two dig faster than one
            for (auto& o : actors) if (o.get() != &a && !o->e.dead && bond(a, o->e.id) > 0.30f && !(o->lore & L_TUNNEL) && rouses(*o) && flat(foot(*o) - f) < 0.4f) {
                queue(a, D_TEACH, o->e.id, -1, true, foot(*o), 0.055f);
                return;
            }
        if (den.state == 1 && knows && out > 0.22f && a.e.mind.why.due(0.55f)) { queue(a, D_DIG, -1, -1, true, den.at + vec3{a.e.mind.why.range(-0.012f, 0.012f), 0, 0.034f}, 0.020f); return; }
        if ((den.state == 0 || (den.state == 3 && den.days >= 4)) && out > 0.42f && T(CLEVER) + 0.4f * T(CURIOUS) > 0.70f && a.e.mind.why.due(0.10f)) {
            vec3 at = DENS[a.e.mind.why.turn(3)];
            if (den.state == 3 && flat(at - den.at) < 0.05f) at = DENS[size_t(at.x < 0 ? 2 : 0)];
            den = {1, at, 0, 0, T(CLEVER) > 0.75f && a.rag >= 0}, a.lore |= L_TUNNEL;
            talk(a, Topic::Dig, 0.25f, fx), queue(a, D_DIG, -1, -1, true, den.at + vec3{0, 0, 0.034f}, 0.020f);
            return;
        }
    }
    if (!calm) return;                                                                      // it hurts too much for anything else
    // ---- the spider: some cannot look at her, some bring her something
    if (site == PIT && spider.there && flat(onto(WEB_AT, f.y) - f) < 0.45f) {
        const bool friendly = std::find(spider.friends.begin(), spider.friends.end(), a.e.id) != spider.friends.end();
        const float heart = 0.5f * T(EMPATHY) + 0.4f * T(CURIOUS) + 0.25f * m.emo[LONELY] - 0.5f * T(COWARD) - 0.4f * T(CRUEL);
        if (a.webT <= 0 && flat(onto(WEB_AT, f.y) - f) < 0.30f) {
            a.webT = a.e.mind.why.pause(60, 160);
            a.regard = spider.p, a.regardT = 3;
            if (!friendly && heart < 0.05f && T(CRUEL) + 0.4f * T(BRAVADO) > 0.75f && hands) { queue(a, D_WEB, -1, 1, true, onto(WEB_AT, f.y) + vec3{0, 0, 0.040f}, 0.025f); return; }
            if (!friendly && heart < 0.10f) {
                a.wear = Mien::Dread, a.wearT = 2.5f, m.add(FEAR, 0.25f * T(COWARD) + 0.05f), act(a, T(COWARD) > 0.5f ? Act::PointTremble : Act::Point, spider.p, 1.2f, 1.8f), talk(a, Topic::Spider, 0.5f, fx);
                if (T(COWARD) > 0.5f) queue(a, D_STROLL, -1, -1, true, refuge(a, onto(WEB_AT, f.y)), 0.03f);
                return;
            }
            // a fly nobody eats lies about: that would be something for her
            const Fly* k = nullptr;
            for (const Fly& q : flies) if (q.state == Fly::Dead && !q.held && flat(q.p - f) < 0.4f && q.p.y < f.y + 0.03f) k = &q;
            if (heart > 0.22f || friendly) {
                if (!friendly && spider.friends.size() < 5) spider.friends.push_back(a.e.id), pets_++;
                queue(a, D_WEB, -1, k ? 2 : 0, true, k ? k->p : onto(WEB_AT, f.y) + vec3{0, 0, 0.045f}, 0.026f);
                return;
            }
        }
        a.webT -= 4;
        // whoever goes for her has to do with her friends
        if (friendly) for (auto& o : actors) if (o->will.busy && o->will.now.deed == D_WEB && o->will.now.thing == 1 && o.get() != &a && seen(a, shoulder(*o))) {
            queue(a, chance(a, *o) > 0.3f ? D_SHOVE : D_GLARE, o->e.id, -1, true, foot(*o), 0.04f), talk(a, Topic::Demand, 0.6f, fx, o->e.id), guarded_++;
            return;
        }
        if (friendly && hand_.there && (hand_.tool == 2 || hand_.tool == 1 || hand_.tool == 3) && length(hand_.p - spider.p) < 0.16f) {
            act(a, Act::WaveBoth, hand_.p, 1.4f, 2), a.wear = Mien::Panic, a.wearT = 2, talk(a, Topic::Plead, 0.8f, fx), guarded_++;
            return;
        }
    }
    // ---- for a few crumbs it shows you the way out; and then it goes and tells
    if (!line() && a.cheatT <= 0 && T(DECEIT) > 0.62f && T(GREED) > 0.5f && T(EMPATHY) < 0.5f && hands && a.e.mind.why.due(0.45f)) {
        Actor* v = nullptr;
        float best = 0.35f;
        for (auto& o : actors) {
            if (o.get() == &a || !spare(*o) || way(f, foot(*o)) > 1.1f || o->cheat == a.e.id || o->outcast > 0) continue;
            const Mind& q = o->e.mind;
            const float x = 0.6f * q.belief[B_ESCAPE] + 0.4f * q.emo[FEAR] + 0.35f * q.trait[TRUSTING] - 0.4f * (1 - q.trait[TRUSTING]) - 0.3f * q.trait[CLEVER] + 0.3f * sat(worth(o->purse, 3)) - 0.5f * std::max(0.f, bond(a, o->e.id));
            if (worth(o->purse, 3) > 0.08f && x > best) best = x, v = o.get();
        }
        if (v) { a.cheatT = a.e.mind.why.pause(80, 200), queue(a, D_SWINDLE, v->e.id, -1, true, foot(*v), 0.044f); return; }
    }
    // ---- a word in the giant's ear: who is digging, who wants to run
    if (hand_.there && !menaced(a) && hands && length(hand_.p - s) < 0.45f && a.tattle <= 0 && !line()) {
        const float spite = 0.5f * T(DECEIT) + 0.35f * T(SELFISH) + 0.25f * T(COWARD) + 0.25f * m.belief[B_HAND_KIND] - 0.6f * T(LOYAL) - 0.3f * T(EMPATHY);
        Actor* v = a.cheat >= 0 ? find(a.cheat) : nullptr;                                       // the one that has paid comes first
        if (v && v->e.dead) v = nullptr;
        if (!v && spite > 0.42f) for (auto& o : actors) if (o.get() != &a && !o->e.dead && bond(a, o->e.id) < 0.25f && o->will.busy && (o->will.now.deed == D_DIG || o->will.now.deed == D_PLOT || o->will.now.deed == D_ESCAPE) && seen(a, shoulder(*o))) v = o.get();
        if ((v && (spite > 0.2f || a.cheat >= 0)) || (spite > 0.42f && (den.state == 1 || den.state == 2) && (a.lore & L_TUNNEL))) { inform(a, v, fx); return; }
    }
    a.tattle -= 4;
    // ---- a body lies there. To those who live it is a shield, a step, a pillow
    if (a.bodyT > 0) a.bodyT -= 4;
    for (auto& o : actors) {
        if (!o->e.dead || o->held || o->hidden || !o->lying || o->e.volume < 0.45f) continue;
        const vec3 c = foot(*o);
        const float d = flat(boxOf(*o).c - f);
        if (d > 0.30f || way(f, onto(boxOf(*o).c, f.y)) > 0.5f) continue;
        const float qualm = 0.6f * T(EMPATHY) + 0.4f * T(CLEAN) + 0.8f * std::max(0.f, bond(a, o->e.id)) - 0.35f * m.scum() - 0.2f * (site == PIT);
        if (menaced(a) && hand_.there && qualm < 0.75f && !line()) {
            const vec3 away = normalize(onto(boxOf(*o).c - hand_.p, 0) + vec3{0, 0, 1e-4f});
            queue(a, D_BODY, o->e.id, 0, true, onto(boxOf(*o).c, f.y) + away * 0.030f, 0.020f);
            return;
        }
        if (a.bodyT > 0 || qualm > 0.38f || !o->e.mind.why.due(0.4f)) continue;
        a.bodyT = o->e.mind.why.pause(40, 120);
        if (m.phys[FATIGUE] > 0.45f || dark > 0.6f) { queue(a, D_BODY, o->e.id, 2, true, onto(boxOf(*o).c, f.y), 0.036f); return; }
        if (able(a) && T(AGILE) + T(CURIOUS) > 0.9f) { queue(a, D_BODY, o->e.id, 1, true, onto(boxOf(*o).c, f.y), 0.042f); return; }
        (void)c;
    }
    // ---- made by hand: a bed out of rags, a grip round a needle
    if (hands && a.makeT <= 0 && m.trait[CLEVER] + 0.3f * a.will.strong(will::Want::Make) > 0.55f && !line()) {
        a.makeT = 30;
        Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
        if (t && t->kind == Thing::Needle && !t->rounds && (a.rag >= 0 || (!a.e.naked() && a.e.sleeve.lost < 12))) { queue(a, D_MAKE, -1, t->id, true, f, 0.05f); return; }
        if (!nestOf(a) && things.size() < 40) {
            int n = 0;
            vec3 mid;
            for (const Loose& l : loose) if (l.body >= 0 && l.keeper < 0 && !l.held && way(f, phys.bodies[size_t(l.body)].p) < 0.4f) n++, mid = phys.bodies[size_t(l.body)].p;
            if (n >= 2) { queue(a, D_MAKE, -1, -2, true, onto(mid, f.y), 0.032f); return; }
        }
    }
    a.makeT -= 4;
}
// Points somebody out to the inspector. Whoever sees that will not forget it.
void Stage::inform(Actor& a, Actor* v, Fx& fx) {
    a.tattle = a.e.mind.why.pause(60, 180), informed_++;
    const vec3 at = v ? eyesOf(*v) : den.at + vec3{0, 0.02f, 0};
    act(a, Act::Point, at, 1.4f, 3), a.regard = hand_.p, a.regardT = 2.6f, a.wear = Mien::Scheming, a.wearT = 3;
    talk(a, Topic::Inform, 0.55f, fx);
    if (den.state == 1 || den.state == 2) den.shown = 9;
    if (v && a.cheat == v->e.id) a.cheat = -1;
    for (auto& k : actors) {
        if (k.get() == &a || k->e.dead || k->hidden || flat(foot(*k) - foot(a)) > 0.45f) continue;
        const bool concerned = k.get() == v || (!v && (k->lore & L_TUNNEL));
        // whoever it is about hears its own name, even with its back turned
        if (!seen(*k, shoulder(a)) && !(concerned && !k->e.mind.out() && k->e.mind.phys[AWAKE] > 0.3f && flat(foot(*k) - foot(a)) < 0.35f)) continue;
        if (!concerned && !(k->lore & L_TUNNEL)) continue;
        learnt(*k, Ken::Deed, a.e.id, N_::Traitor, foot(a), true, -1);
        Relation& r = k->e.mind.relation(a.e.id);
        r.like = std::max(-1.f, r.like - 0.55f), r.heat = sat(r.heat + 0.4f);
        feel(*k, S_BETRAYED, concerned ? 1.f : 0.5f, a.e.id, shoulder(a)), k->tale = {S_BETRAYED, a.e.id, -0.8f, 0};
        // and once the hand has gone he will hear about it
        if (concerned && k->e.hands() && k->e.mind.trait[GRUDGE] + k->e.mind.trait[TEMPER] + 0.3f * float(k->cheat == a.e.id) - 0.3f * k->e.mind.trait[COWARD] > 0.45f) k->vow = k->vow == -1 ? a.e.id : k->vow, k->payback = a.e.id, k->paybackT = k->e.mind.why.pause(6, 20);
    }
}

// ------------------------------------------------------------------------------------------------- doing it
bool Stage::outlaw(Actor& a, Actor* o, float dt, Fx& fx) {
    Will& w = a.will;
    Eraser& e = a.e;
    Mind& m = e.mind;
    Offer& now = w.now;
    const vec3 f = foot(a), s = shoulder(a);
    auto end = [&](float outcome) { a.foe = -1, a.waitT = 0, a.span = 0; came[now.deed][outcome > 0]++; w.finish(m, outcome); };
    auto next = [&](float span = 0) { w.step++, w.t = 0, a.waitT = 0, a.span = span; };
    auto go = [&](vec3 to, float reach, float h) { return travel(a, to, reach, dt, fx, h); };
    auto look = [&](vec3 p, float secs = 0.3f) { a.regard = p, a.regardT = secs; };
    const bool near = hand_.there && flat(hand_.p - f) < 0.34f;
    if (w.t > 45 || w.stuck > 7) { end(-0.3f); return true; }
    switch (now.deed) {
        case D_DIG: {
            if (den.state != 1) { end(0); break; }
            if (w.step == 0) { if (go(now.at, now.reach, 0.5f)) { if (a.e.mind.why.due(0.5f)) talk(a, Topic::Dig, 0.22f, fx); next(a.e.mind.why.pause(9, 20)); } break; }
            if (near || (hand_.there && flat(hand_.p - den.at) < 0.30f)) {
                // nothing to see here: stands before it with his hands behind his back
                if (w.step == 1) w.step = 2, w.t = 0, cry(a, Voice::Hum, 0.3f, fx);
                a.regard = eye, a.regardT = 0.4f, a.wear = Mien::Innocent, a.wearT = 0.5f, act(a, Act::HandsBehind, eye, 0.9f, 0.3f);
                if (w.t > 12) end(0.1f);
                break;
            }
            if (w.step == 2) w.step = 1, w.t = 0;
            look(den.at), act(a, Act::Dig, den.at + vec3{0, 0.012f, 0}, 1.3f, 0.3f), a.order.lean = {0.55f, 0, 0};
            den.deep = std::min(1.f, den.deep + dt * (0.6f + 0.6f * m.trait[VIGOUR]) * (a.item >= 0 && thing(a.item) && thing(a.item)->sharp() ? 1.6f : 1.f) / 200);
            // whoever stands by and sees it knows it from now on
            if (a.e.mind.why.builds(dt * 0.4f)) for (auto& k : actors) if (k.get() != &a && !k->e.dead && !(k->lore & L_TUNNEL) && flat(foot(*k) - f) < 0.16f && bond(*k, e.id) > -0.25f && seen(*k, den.at + vec3{0, 0.012f, 0})) {
                k->lore |= L_TUNNEL, k->e.mind.belief[B_ESCAPE] = sat(k->e.mind.belief[B_ESCAPE] + 0.15f), k->regard = den.at, k->regardT = 1.5f;
                break;
            }
            a.peckT -= dt, m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.006f * dt), e.dirt = sat(e.dirt + 0.004f * dt), dug_ += dt;
            if (a.peckT <= 0) {
                a.peckT = a.e.mind.why.pause(0.35f, 0.7f), fx.play(rng.chance(0.7f) ? Snd::Scratch : Snd::Rub, den.at, 0.22f, rng.range(0.7f, 1.0f));
                fluids.emit(den.at + vec3{a.e.mind.why.range(-0.01f, 0.01f), 0.014f, 0.004f}, vec3{a.e.mind.why.range(-0.10f, 0.10f), a.e.mind.why.range(0.15f, 0.40f), a.e.mind.why.range(0.10f, 0.35f)}, a.e.mind.why.range(0.0006f, 0.0013f), 3);
            }
            if (den.deep >= 1) {
                den.state = 2, den.shown = 0, fx.play(Snd::Crunch, den.at, 0.5f, 0.6f), feel(a, S_DOOR_OPEN, 1), act(a, Act::FistPump, s, 1.3f, 1.6f), talk(a, Topic::Found, 0.35f, fx);
                m.belief[B_ESCAPE] = 1, m.add(HOPE, 0.6f), end(1);
                break;
            }
            if (w.t > a.span) {
                // somebody else has to take over, or at least to keep a look-out
                for (auto& k : actors) if (k.get() != &a && spare(*k) && (k->lore & L_TUNNEL) && flat(foot(*k) - f) < 0.35f) { queue(*k, D_DIG, -1, -1, true, den.at + vec3{0, 0, 0.034f}, 0.020f); break; }
                act(a, Act::WipeBrow, s, 1, 1.4f), end(0.6f);
            }
            break;
        }
        case D_SLIP:
            if (den.state != 2) { end(-0.4f); break; }
            if (w.step == 0) {
                if (near) { a.wear = Mien::Innocent, a.wearT = 1; if (w.t > 6) end(0); break; }
                if (!go(now.at, now.reach, 0.85f)) break;
                look(eye, 0.8f), talk(a, a.e.mind.why.due(0.5f) ? Topic::Run : Topic::Leaving, 0.4f, fx), next(1.0f);
                break;
            }
            if (w.t < a.span) { act(a, w.t < 0.5f ? Act::Peer : Act::WaveBoth, w.t < 0.5f ? eye : s, 1.1f, 0.3f); break; }
            // head first, and it is gone; the game takes it from there
            if (std::find(slipped.begin(), slipped.end(), e.id) == slipped.end()) {
                slipped.push_back(e.id), fx.play(Snd::Cloth, den.at, 0.35f, 1.1f), fx.play(Snd::Scratch, den.at, 0.25f, 0.8f), feel(a, S_ESCAPED, 1);
                for (auto& k : actors) if (k.get() != &a && !k->e.dead && seen(*k, s)) { k->lore |= bond(*k, e.id) > 0.1f || k->e.mind.why.due(0.3f) ? uint32_t(L_TUNNEL) : 0u; k->e.mind.belief[B_ESCAPE] = sat(k->e.mind.belief[B_ESCAPE] + 0.25f); }
            }
            end(1);
            break;
        case D_WEB: {
            const vec3 under = onto(WEB_AT, f.y) + vec3{0, 0, 0.042f};
            if (!spider.there) { end(-0.2f); break; }
            if (now.thing == 2) {                                  // fetches the fly first
                Fly* k = nullptr;
                for (Fly& q : flies) if (q.state == Fly::Dead && !q.held && flat(q.p - now.at) < 0.03f) k = &q;
                if (w.step == 0) {
                    if (!k) { now.thing = 0, now.at = under; break; }
                    if (!go(now.at, 0.028f, 0.4f)) break;
                    act(a, Act::Reach, k->p, 1.2f, 0.7f), std::erase_if(flies, [&](const Fly& q) { return &q == k; }), a.carriesFly = true, now.thing = 0, now.at = under;
                    fx.play(Snd::Pat, s, 0.12f, 1.6f);
                    break;
                }
            }
            if (w.step == 0) { if (go(under, 0.024f, 0.45f)) next(now.thing == 1 ? 3.f : a.e.mind.why.pause(5, 9)); break; }
            look(spider.p);
            if (now.thing == 1) {                                  // tears at the threads
                act(a, Act::Punch, WEB_AT - vec3{0, 0.09f, 0}, 1.3f, 0.3f), a.wear = Mien::Gloat, a.wearT = 0.5f, spider.web = std::max(0.f, spider.web - 0.10f * dt), spider.scare = 3;
                if (w.t > a.span) { cry(a, Voice::Laugh, 0.5f, fx); for (int id : spider.friends) if (Actor* k = find(id); k && seen(*k, s)) k->e.mind.relation(e.id).like -= 0.35f, feel(*k, S_ROBBED, 0.4f, e.id, s); end(0.5f); }
                break;
            }
            if (a.carriesFly) {
                act(a, Act::Offer, WEB_AT - vec3{0, 0.07f, 0}, 1.4f, 0.4f), spider.call = 2;
                if (length(spider.p - (s + vec3{0, 0.035f, 0})) < 0.045f || w.t > 6) a.carriesFly = false, spider.full = std::min(1.f, spider.full + 0.5f), spider.call = 0, fed_++, m.add(JOY, 0.3f), m.emo[LONELY] *= 0.6f, act(a, Act::Clap, spider.p, 1, 1.5f), talk(a, Topic::Spider, 0.3f, fx), a.wear = Mien::Tender, a.wearT = 3, w.t = std::max(w.t, a.span - 2);
            } else {
                a.wear = Mien::Curious, a.wearT = 0.5f;
                if (a.order.left <= 0 && e.hands()) act(a, a.e.mind.why.due(0.4f) ? Act::Wave : a.e.mind.why.due(0.5f) ? Act::Peer : Act::HandsBehind, spider.p, 1, a.e.mind.why.pause(1.2f, 2.2f));
                if (a.e.mind.why.builds(dt * 0.14f)) talk(a, Topic::Spider, 0.25f, fx);
            }
            if (w.t > a.span) end(0.5f);
            break;
        }
        case D_SWINDLE:
            if (!o) { end(-0.2f); break; }
            if (w.step == 0) { if (go(onto(foot(*o), f.y), now.reach, 0.4f)) talk(a, Topic::Swindle, 0.24f, fx, o->e.id), a.wear = Mien::Scheming, a.wearT = 5, act(a, Act::CoverMouth, eyesOf(*o), 1.1f, 2.2f), o->regard = eyesOf(a), o->regardT = 4, o->think = std::max(o->think, 4.f), next(3.2f); break; }
            look(eyesOf(*o));
            if (w.t < a.span) { if (w.t > 1.8f) act(a, Act::MoneyRub, eyesOf(*o), 1.2f, 0.3f); break; }
            if (w.step == 1) {
                const Mind& q = o->e.mind;
                if (a.e.mind.why.due(0.35f + 0.5f * q.trait[TRUSTING] + 0.4f * q.belief[B_ESCAPE] + 0.3f * q.emo[FEAR] - 0.5f * (1 - q.trait[TRUSTING]) - 0.4f * std::max(0.f, bond(*o, e.id)))) {
                    pay(*o, a, std::max(0.2f, 0.6f * worth(o->purse, 3))), a.cheat = o->e.id, o->cheat = e.id, swindles_++;
                    o->e.mind.add(HOPE, 0.35f), o->e.mind.belief[B_ESCAPE] = sat(o->e.mind.belief[B_ESCAPE] + 0.3f), o->wear = Mien::Hopeful, o->wearT = 3, act(*o, Act::Clasp, eyesOf(a), 1, 1.8f);
                    // some of it is even true
                    if (site == PIT && den.state == 2 && a.e.mind.why.due(0.4f)) o->lore |= L_TUNNEL;
                    next(1.4f);
                } else { act(*o, Act::ShooAway, eyesOf(a), 1.1f, 1.5f), talk(*o, Topic::NegotiateNo, 0.4f, fx, e.id), end(-0.4f); }
                break;
            }
            act(a, Act::HandsBehind, s, 1, 1.5f), m.add(SWAGGER, 0.2f), end(0.9f);
            break;
        case D_BODY: {
            if (!o || !o->e.dead) { end(0); break; }
            const phys::Box b = boxOf(*o);
            if (now.thing == 0) {                                  // between itself and the hand
                if (!threat_ && w.t > 2) { end(0.6f); break; }
                const vec3 away = normalize(onto(b.c - hand_.p, 0) + vec3{0, 0, 1e-4f});
                if (w.step == 0) { if (go(onto(b.c, f.y) + away * 0.030f, 0.022f, 1)) next(a.e.mind.why.pause(4, 9)), shields_++; break; }
                look(hand_.there ? hand_.p : eye), act(a, Act::Cling, b.c + vec3{0, 0.01f, 0}, 1.2f, 0.3f), a.order.lean = {0.5f, 0, 0}, a.wear = Mien::Uneasy, a.wearT = 0.4f;
                if (w.t > a.span) end(0.7f);
                break;
            }
            if (now.thing == 1) {                                  // up on it, to see further
                if (w.step == 0) {
                    if (!go(onto(b.c, f.y), 0.040f, 0.4f)) break;
                    leap(a, onto(b.c, f.y + 2 * b.h.z), 0.5f, 1.0f), a.waitT = 0, steps_++, next(0.9f);
                    break;
                }
                if (w.step == 1) { if (w.t > a.span) next(a.e.mind.why.pause(3, 6)); break; }
                if (a.order.left <= 0) { const vec3 d = a.e.mind.why.dir(); look(s + onto(d, 0.05f) * 0.4f, 1.6f), act(a, a.e.mind.why.due(0.6f) ? Act::Telescope : Act::HandsHips, a.regard, 1.2f, 1.5f); }
                if (w.t > a.span) queue(a, D_STROLL, -1, -1, true, spot(a, 0.08f, 0.2f), 0.03f), end(0.6f);
                break;
            }
            if (w.step == 0) { if (go(onto(b.c, f.y), 0.036f, 0.25f)) next(a.e.mind.why.pause(10, 24)), pillows_++; break; }      // leans against it, lies down by it
            if (!a.lying && a.gait.kind == Gait::None && able(a) && w.t > 0.8f && w.t < 1.0f) lower(a);
            if (a.order.left <= 0 && e.hands()) act(a, a.e.mind.why.due(0.5f) ? Act::HandsLap : Act::ClaspOverhead, b.c, 0.7f, a.e.mind.why.pause(2, 4));
            m.phys[FATIGUE] = std::max(0.f, m.phys[FATIGUE] - 0.02f * dt), e.dirt = sat(e.dirt + 0.0015f * dt), e.mould = sat(e.mould + 0.0008f * dt * o->e.rot);
            if (w.t > a.span) end(0.5f);
            break;
        }
        case D_MAKE: {
            Thing* t = now.thing >= 0 ? thing(now.thing) : nullptr;
            if (w.step == 0) { if (go(now.at, now.reach, 0.4f)) talk(a, Topic::Craft, 0.3f, fx), next(a.e.mind.why.pause(5, 8)); break; }
            look(now.thing >= 0 ? restToWorld(a, {0, 34, 17}) : now.at);
            act(a, w.t < 0.5f * a.span ? Act::Rip : now.thing >= 0 ? Act::Wrap : Act::Knead, now.thing >= 0 ? restToWorld(a, {0, 34, 17}) : now.at, 1.15f, 0.3f), a.order.lean = {now.thing >= 0 ? 0.15f : 0.45f, 0, 0};
            a.peckT -= dt;
            if (a.peckT <= 0) a.peckT = a.e.mind.why.pause(0.5f, 1.1f), fx.play(w.t < 0.5f * a.span ? Snd::Paper : Snd::Cloth, s, 0.16f, rng.range(0.9f, 1.3f));
            if (w.t < a.span) break;
            if (now.thing >= 0) {
                if (!t || t->holder != e.id) { end(-0.3f); break; }
                t->rounds = 1, made_[0]++;                          // a strip wound round it: it does not slip in the hand any more
                if (a.rag >= 0) a.rag = -1; else e.sleeve.lost = std::min(e.sleeve.lost + 6.f, 40.f);
            } else {
                int n = 0;
                for (size_t i = 0; i < loose.size() && n < 2;) {
                    Loose& l = loose[i];
                    if (l.body >= 0 && l.keeper < 0 && !l.held && flat(phys.bodies[size_t(l.body)].p - now.at) < 0.42f) { removeBody(l.body), loose.erase(loose.begin() + long(i)), n++; continue; }
                    i++;
                }
                if (n < 2) { end(-0.3f); break; }
                Thing& b = put(Thing::Bale, f + vec3{0.02f, 0.012f, 0.02f});
                b.rounds = 1, b.owner = e.id, made_[1]++, a.turf.on = true, a.turf.at = f, a.turf.site = site;
                queue(a, D_NEST, -1, b.id, true, onto(f, f.y), 0.034f);
            }
            feel(a, S_GOT_BLADE, now.thing >= 0 ? 0.6f : 0.2f), act(a, Act::ThumbUp, s, 1.2f, 1.4f), m.add(JOY, 0.25f), m.add(SWAGGER, 0.15f), a.wear = Mien::Proud, a.wearT = 2, end(1);
            break;
        }
        case D_COURT:                                              // stands where it has been told to; the rest is up to the court
            if (court.step < 0) { end(0.3f); break; }
            w.t = std::min(w.t, 5.f);
            if (w.step == 0) { if (go(now.at, now.reach, 0.55f)) next(); break; }
            if (flat(now.at - f) > 0.05f) w.step = 0;
            break;
        case D_RETURN: if (homeward(a, dt, fx)) end(1); break;
        default: return false;
    }
    return true;
}

// ------------------------------------------------------------------------------------------------- the court
void Stage::courtOpen(Actor& accuser, Actor& accused, int crime, bool truly, Fx& fx) {
    std::vector<Actor*> ring;
    for (auto& k : actors) if (k.get() != &accuser && k.get() != &accused && spare(*k) && way(foot(*k), foot(accused)) < 0.75f && k->outcast <= 0) ring.push_back(k.get());
    if (ring.size() < 3) return;
    auto weight = [&](const Actor* k) {
        float x = 0.3f * k->e.mind.trait[DOMINANT] + 0.3f * k->e.mind.trait[DUTIFUL] + 0.1f * float(following(*k)) + 0.2f * (k->crewRank >= 3);
        for (auto& q : actors) if (const Relation* r = q->e.mind.knows(k->e.id)) x += 0.05f * r->respect;
        return x;
    };
    std::sort(ring.begin(), ring.end(), [&](const Actor* p, const Actor* q) { return weight(p) > weight(q); });
    if (ring.size() > 8) ring.resize(8);
    court = {}, court.step = 0, court.accused = accused.e.id, court.accuser = accuser.e.id, court.judge = ring[0]->e.id, court.crime = crime, court.truly = truly, court.at = onFloor(foot(accused), foot(accused));
    trials_++;
    const int n = int(ring.size()) + 1;
    auto call = [&](Actor& k, float phi, float r) {
        k.will.chained = 0;
        if (!excused(k)) k.will.drop();
        queue(k, D_COURT, -1, -1, true, onFloor(court.at + vec3{std::sin(phi), 0, std::cos(phi)} * r, court.at), 0.022f), k.think = 0;
    };
    call(accused, 0, 0.002f);
    for (int i = 0; i < int(ring.size()); i++) court.ring.push_back(ring[size_t(i)]->e.id), call(*ring[size_t(i)], PI + 6.283f * float(i) / float(n), 0.082f + 0.004f * float(std::max(0, n - 6)));
    court.ring.push_back(accuser.e.id), call(accuser, PI + 6.283f * float(n - 1) / float(n), 0.072f);
    talk(accuser, Topic::CaughtThief, 0.7f, fx, accused.e.id), act(accuser, Act::Point, eyesOf(accused), 1.4f, 2);
}
void Stage::courting(float dt, Fx& fx) {
    if (court.step < 0) {
        if ((court.wait -= dt) > 0 || line()) return;
        court.wait = why.range(8, 14);
        if (sentenceT_ > 0) return;
        for (auto& up : actors) {
            Actor& a = *up;
            if (!spare(a) || !a.e.hands()) continue;
            Mind& m = a.e.mind;
            const auto& log = m.annals.log;
            for (size_t i = log.size(); i-- > 0 && i + 14 > log.size();) {
                const Trace& t = log[i];
                if (t.src != Trace::Own || now() - t.at > 260) continue;
                if (t.what != S_ROBBED && t.what != S_BURGLED && t.what != S_HUMILIATED && t.what != S_BETRAYED && t.what != S_STABBED && t.what != S_EYE_LOST) continue;
                Actor* o = t.who > 0 ? find(t.who) : nullptr;
                bool truly = true;
                // it does not know who it was, or somebody it cannot stand would suit it better
                if ((!o || o->e.dead) || (m.trait[DECEIT] > 0.6f && a.e.mind.why.due(0.15f))) {
                    o = nullptr, truly = false;
                    float worst = 0.05f;
                    for (auto& k : actors) if (k.get() != &a && spare(*k) && k->e.id != t.who) if (const Relation* r = m.knows(k->e.id); r && -r->like + 0.2f * (1 - m.trait[TRUSTING]) > worst) worst = -r->like + 0.2f * (1 - m.trait[TRUSTING]), o = k.get();
                }
                if (!o || o->e.dead || !spare(*o) || way(foot(a), foot(*o)) > 0.8f) continue;
                if (a.e.mind.why.range(0, 1) > 0.35f + 0.4f * m.trait[DUTIFUL] + 0.3f * m.trait[SOCIAL]) continue;
                courtOpen(a, *o, t.what, truly, fx);
                if (court.step >= 0) return;
            }
        }
        return;
    }
    Actor *v = find(court.accused), *p = find(court.accuser), *j = find(court.judge);
    auto close = [&](float wait) { court.step = -1, court.wait = wait, sentenceT_ = wait; };
    if (!v || !p || !j || v->e.dead || p->e.dead || j->e.dead || v->held || p->held || j->held || threat_) { close(60); return; }      // a hand with a blade: every court is over
    court.t += dt;
    // everybody looks at the one in the middle; that one does not know where to look
    for (int id : court.ring) if (Actor* k = find(id); k && !k->e.dead && k->regardT <= 0) k->regard = eyesOf(*v), k->regardT = 0.6f;
    auto step = [&] { court.step++, court.t = 0; };
    Mind& q = v->e.mind;
    switch (court.step) {
        case 0: {                                                  // until they have come together
            int there = 0;
            for (int id : court.ring) if (const Actor* k = find(id)) there += flat(foot(*k) - court.at) < 0.125f;
            if ((there + 1 >= int(court.ring.size()) && court.t > 1.5f) || court.t > 14) {
                if (there < 3) { close(30); break; }
                step(), talk(*j, Topic::Trial, 0.7f, fx), act(*j, Act::ArmsWide, eyesOf(*v), 1.2f, 2.4f), j->wear = Mien::Glare, j->wearT = 4;
                v->wear = q.trait[BRAVADO] > 0.6f ? Mien::Scornful : Mien::Dread, v->wearT = 6, act(*v, q.trait[BRAVADO] > 0.6f ? Act::Crossed : Act::HugSelf, shoulder(*j), 1.1f, 3);
            }
            break;
        }
        case 1:
            if (court.t < 2.8f) break;
            step(), talk(*p, Topic::Stolen, 0.75f, fx, v->e.id), act(*p, Act::Point, eyesOf(*v), 1.45f, 2.6f), p->wear = Mien::Indignant, p->wearT = 3;
            break;
        case 2:
            if (court.t < 2.8f) break;
            // he owns up to it, or he does not
            court.admits = court.truly && why.due(0.15f + 0.5f * q.trait[DUTIFUL] + 0.35f * q.emo[SHAME] + 0.2f * q.trait[EMPATHY] - 0.4f * q.trait[DECEIT]);
            step(), talk(*v, court.admits ? Topic::Sorry : Topic::NotMe, 0.7f, fx);
            act(*v, court.admits ? Act::Grovel : Act::PalmsOut, eyesOf(*j), 1.35f, 2.8f), v->wear = court.admits ? Mien::Mortified : court.truly ? Mien::Innocent : Mien::Panic, v->wearT = 3;
            break;
        case 3: {                                                  // one after the other
            if (court.t < 1.25f) break;
            court.t = 0;
            if (court.speaker >= int(court.ring.size()) - 1) { step(); break; }
            Actor* k = find(court.ring[size_t(court.speaker++)]);
            if (!k || k->e.dead) break;
            Mind& x = k->e.mind;
            const Relation *rv = x.knows(v->e.id), *rp = x.knows(p->e.id);
            const bool saw = std::any_of(k->ken.begin(), k->ken.end(), [&](const Ken& n) { return n.kind == Ken::Deed && n.id == v->e.id && (n.what == N_::Thief || n.what == N_::Brute || n.what == N_::Cruel || n.what == N_::Traitor); });
            const float say = 0.6f * ((rp ? rp->like : 0.f) - (rv ? rv->like + rv->bond : 0.f)) + (saw ? 0.55f : 0.f) + 0.2f * (1 - x.trait[TRUSTING]) + 0.15f * x.trait[CRUEL] - 0.3f * x.trait[EMPATHY] + (court.admits ? 0.35f : 0.f) + 0.18f * why.normal();
            const bool guilty = say > 0.02f;
            (guilty ? court.yes : court.no)++;
            act(*k, guilty ? Act::ThumbDown : Act::ThumbUp, eyesOf(*j), 1.35f, 1.6f), k->wear = guilty ? Mien::Scornful : Mien::Tender, k->wearT = 2;
            if (court.speaker < 4 || why.due(0.4f)) talk(*k, guilty ? Topic::Guilty : Topic::Forgive, 0.5f, fx, v->e.id);
            feel(*v, guilty ? S_ACCUSED : S_CALMED, 0.35f, k->e.id, shoulder(*k));
            Relation& r = q.relation(k->e.id);
            r.like = clampf(r.like + (guilty ? -0.08f : 0.12f), -1, 1);
            break;
        }
        case 4: {
            if (court.t < 0.9f) break;
            court.guilty = court.yes > court.no && !(court.admits && j->e.mind.trait[EMPATHY] > 0.55f && court.yes - court.no < 3);
            step(), act(*j, court.guilty ? Act::ThumbDown : Act::Pat, eyesOf(*v), 1.5f, 2.4f), talk(*j, court.guilty ? Topic::Guilty : Topic::Forgive, 0.8f, fx, v->e.id);
            verdicts_[court.guilty]++, wrongs_ += court.guilty != court.truly;
            if (court.guilty) {
                v->outcast = why.range(150, 260), v->turf.on = false, v->gang = -1, v->crewRank = 0;
                feel(*v, S_JUDGED, 1, j->e.id, shoulder(*j)), v->wear = Mien::Forlorn, v->wearT = 6, act(*v, Act::HeadInHands, court.at, 1.2f, 2.2f);
                for (int id : court.ring) if (Actor* k = find(id)) {
                    Relation& r = k->e.mind.relation(v->e.id);
                    r.like = std::max(-1.f, r.like - 0.18f), r.respect *= 0.6f;
                    learnt(*k, Ken::Deed, v->e.id, N_::Thief, court.at, false, p->e.id);
                }
                // whoever knows better about himself does not forget who brought it about
                if (!court.truly) q.relation(p->e.id).like = -0.9f, q.add(RAGE, 0.35f * q.trait[TEMPER]), q.trait[TRUSTING] = sat(q.trait[TRUSTING] - 0.08f), v->vow = v->vow == -1 && q.trait[GRUDGE] > 0.5f ? p->e.id : v->vow;
            } else {
                feel(*v, S_FORGIVEN, 1, j->e.id, shoulder(*j)), q.relation(j->e.id).like = sat(q.relation(j->e.id).like + 0.3f), closer(*v, *j, 0.05f), v->wear = Mien::Relieved, v->wearT = 4;
                if (!court.truly) p->e.mind.add(SHAME, 0.4f), p->wear = Mien::Mortified, p->wearT = 3;
                else p->e.mind.add(ANGER, 0.3f), p->wear = Mien::Scornful, p->wearT = 3;
            }
            break;
        }
        case 5:
            if (court.t < 2.4f) break;
            step();
            if (court.guilty) {
                for (int id : court.ring) if (Actor* k = find(id); k && k->e.hands()) act(*k, why.due(0.6f) ? Act::ShooAway : Act::ShakeFist, eyesOf(*v), 1.2f, why.range(1.4f, 2.4f));
                queue(*v, D_STROLL, -1, -1, true, refuge(*v, court.at), 0.03f);
            } else for (int id : court.ring) if (Actor* k = find(id); k && k->e.hands() && k != p) act(*k, why.due(0.5f) ? Act::Clap : Act::Shrug, eyesOf(*v), 1, why.range(1.2f, 2));
            break;
        default:
            if (court.t > 1.6f) close(why.range(90, 200));
    }
}

// ------------------------------------------------------------------------------------------------ grown together
void Stage::fuse(Actor& a, Actor& b) {
    if (a.fused >= 0 || b.fused >= 0 || a.body < 0 || b.body < 0) return;
    phys::Body &p = phys.bodies[size_t(a.body)], &q = phys.bodies[size_t(b.body)];
    a.fused = b.e.id, b.fused = a.e.id, a.fuseLead = true, b.fuseLead = false, a.fuseT = b.fuseT = a.e.mind.why.pause(14, 30), a.strain = b.strain = 0;
    // side by side, both facing the same way, stuck along the whole edge
    const bool right = dot(q.p - p.p, rotate(p.q, {1, 0, 0})) >= 0;
    b.fuseAt = {right ? 0.0295f : -0.0295f, 0.5f * (b.tall - a.tall), 0}, b.fuseQ = {};
    a.fuseAt = b.fuseAt * -1.f, a.fuseQ = {};
    feel(a, S_FUSED, 1, b.e.id, shoulder(b)), feel(b, S_FUSED, 1, a.e.id, shoulder(a)), fusions_++;
    a.will.drop(), b.will.drop(), stopGait(b);
}
void Stage::unfuse(Actor& a, bool torn, Fx& fx) {
    Actor* b = find(a.fused);
    for (Actor* k : {&a, b}) {
        if (!k) continue;
        if (k->body >= 0) { phys::Body& q = phys.bodies[size_t(k->body)]; if (!k->held && !k->pinned) q.held = false, q.mask = 1, q.wake(); }
        if (torn && b) {
            // the skin of the one stays on the other
            const float side = k->fuseAt.x > 0 ? 15.f : -15.f;
            for (float y : {14.f, 27.f, 41.f, 55.f}) k->e.gouge({-side, y + a.e.mind.why.range(-3, 3), a.e.mind.why.range(-3, 3)}, a.e.mind.why.range(2.6f, 4.2f), true);
            if (k->tile < 0) k->tile = tiles->take(k->e.id, fx);
            refit(*k), feel(*k, S_TEAR, 1, k == &a ? b->e.id : a.e.id, shoulder(*k)), cry(*k, Voice::Scream, 0.95f, fx);
        }
    }
    if (torn && b) fx.play(Snd::Rip, shoulder(a), 0.8f, 0.8f), fx.play(Snd::Squish, shoulder(a), 0.5f, 1), fx.haptic(1, 2), torn_++;
    for (Actor* k : {&a, b}) if (k) k->fused = -1, k->fuseLead = false, k->strain = 0, k->nearT = -120;
}
void Stage::joined(float dt, Fx& fx) {
    for (size_t i = 0; i < actors.size(); i++) {
        Actor& a = *actors[i];
        if (a.fused >= 0) {
            Actor* b = find(a.fused);
            if (!b) { if ((a.missT += dt) > 2.5f) a.missT = 0, unfuse(a, false, fx); continue; }      // it is on its way: one after the other they come down the shaft
            a.missT = 0;
            if (b->fused != a.e.id || a.e.dead != b->e.dead || a.body < 0 || b->body < 0) { unfuse(a, false, fx); continue; }
            if (!a.fuseLead) continue;
            if (b->held && !a.held) { std::swap(a.fuseLead, b->fuseLead); continue; }      // the one in the hand decides
            phys::Body &p = phys.bodies[size_t(a.body)], &q = phys.bodies[size_t(b->body)];
            const vec3 to = p.p + rotate(p.q, b->fuseAt);
            const quat tq = normalize(p.q * b->fuseQ);
            q.held = true, q.through = p.held && p.through, q.target = to, q.targetQ = tq, q.holdForce = 6, q.holdTorque = 0.3f, q.holdRate = 60, q.holdRateQ = 45, q.wake();
            b->air = false;
            // where the one has no room, the other cannot stand either: the seam pulls back
            if (const vec3 miss = onto(q.p - to, 0); !p.held && length(miss) > 0.0025f) p.wake(), p.v += miss * std::min(1.f, 26 * dt) * 6.f;
            // on three legs: the one that is taken along holds on
            if (!a.held && a.gait.kind == Gait::Walk && b->e.hands() && b->order.left <= 0) act(*b, a.e.mind.why.due(0.6f) ? Act::Cling : Act::Balance, shoulder(a), 1.1f, 0.8f);
            // pulled at: the seam gives way when it is torn about hard enough
            const float jerk = length(p.v - q.v) + 0.35f * length(p.v) * float(a.held);
            a.strain = std::max(0.f, a.strain + dt * (a.held ? 1.1f * std::max(0.f, jerk - 0.55f) : 0.f) - 0.06f * dt);
            if (a.held && a.strain > 0.12f && a.e.mind.why.builds(dt * 2)) feel(a, S_STRETCH, 0.6f, -1, shoulder(a)), feel(*b, S_STRETCH, 0.6f, -1, shoulder(*b)), fx.play(Snd::Creak, shoulder(a), 0.3f, 1.5f), fx.haptic(0.4f, 1);
            if (a.strain > 0.75f) { unfuse(a, true, fx); continue; }
            // left, right, left: whose turn is it to say where to?
            if ((a.fuseT -= dt) <= 0 && !a.held && !a.e.dead) {
                a.fuseT = b->fuseT = a.e.mind.why.pause(16, 34);
                if (!a.lying && a.gait.kind == Gait::None && a.guide.kind == Guide::None) {
                    std::swap(a.fuseLead, b->fuseLead), a.will.drop(), stopGait(a), q.held = false, q.wake();
                    if (a.e.mind.why.due(0.6f)) talk(a.e.mind.why.due(0.5f) ? a : *b, Topic::Fused, 0.4f, fx), act(*b, a.e.mind.why.due(0.5f) ? Act::Point : Act::ElbowOut, eyesOf(a), 1.1f, 1.6f);
                    closer(a, *b, 0.02f), a.e.mind.relation(b->e.id).shared++, b->e.mind.relation(a.e.id).shared++;
                    continue;
                }
            }
            continue;
        }
        // ---- on a hot day vinyl goes soft: two that lie side by side long enough do not come apart again
        if (heat_ < 0.5f || site != HOME || a.held || a.e.dead || a.pinned || a.e.volume < 0.8f) { a.nearT = std::min(a.nearT, 0.f); continue; }
        Actor* o = nullptr;
        for (size_t k = i + 1; k < actors.size(); k++) {
            Actor& b = *actors[k];
            if (b.fused >= 0 || b.held || b.e.dead || b.pinned || b.e.volume < 0.8f || b.lying != a.lying) continue;
            const vec3 d = phys.bodies[size_t(b.body)].p - phys.bodies[size_t(a.body)].p;
            if (length(d) < FUSE_GAP + 0.008f && length(phys.bodies[size_t(a.body)].v) < 0.02f && length(phys.bodies[size_t(b.body)].v) < 0.02f) o = &b;
        }
        a.nearT = o ? a.nearT + dt * heat_ : std::max(std::min(a.nearT, 0.f), a.nearT - 2 * dt);
        if (a.nearT < 0) a.nearT = std::min(0.f, a.nearT + dt);
        if (o && a.nearT > 25) fuse(a, *o), talk(a, Topic::Fused, 0.5f, fx, o->e.id), fx.play(Snd::Squish, shoulder(a), 0.25f, 0.8f);
    }
}

// ------------------------------------------------------------------------------------------------ the spider
void Stage::weave(float dt, Fx& fx) {
    if (!spider.there || site != PIT) return;
    spider.t += dt, spider.scare = std::max(0.f, spider.scare - dt), spider.call = std::max(0.f, spider.call - dt), spider.wait -= dt;
    if (spider.p.y <= 0) spider.p = WEB_AT;
    spider.full = std::max(0.f, spider.full - dt / 900), spider.web = std::min(1.f, spider.web + dt / 1500 * (0.3f + spider.full));
    std::erase_if(spider.friends, [&](int id) { const Actor* k = find(id); return !k || k->e.dead; });
    // ---- flies that come too close do not leave again
    for (size_t i = 0; i < flies.size(); i++) {
        Fly& k = flies[i];
        if (k.state == Fly::Dead || k.held) continue;
        if (k.state == Fly::Roam && why.builds(dt * 0.012f)) k.goal = WEB_AT + vec3{why.range(-0.03f, 0.03f), why.range(-0.03f, 0.03f), 0.006f};
        const vec3 d = k.p - WEB_AT;
        if (spider.web > 0.3f && std::fabs(d.z) < 0.014f && d.x * d.x + d.y * d.y < WEB * WEB && spider.caught.size() < 5) {
            spider.caught.push_back({k.p, k.size, 1}), spider.wait = std::min(spider.wait, why.range(0.4f, 1.2f)), snared_++;
            fx.play(Snd::Flap, k.p, 0.10f, 2.2f);
            flies.erase(flies.begin() + long(i)), i--;
        }
    }
    // ---- where does she want to be?
    const bool hand = hand_.there && length(hand_.p - spider.p) < 0.09f;
    vec3 to = spider.to;
    float pace = 0.035f;
    if (hand || spider.scare > 0) to = WEB_AT + vec3{-0.05f, 0.085f, 0}, pace = 0.16f, spider.wait = 2;
    else if (spider.call > 0) {                                    // somebody holds something up: she comes down on a thread
        for (auto& a : actors) if (a->carriesFly) to = shoulder(*a) + vec3{0, 0.034f, 0.0f};
        pace = 0.05f;
    } else if (!spider.caught.empty()) {
        to = spider.caught[0].p, pace = 0.09f;
        if (length(spider.p - to) < 0.004f) {
            spider.caught[0].left -= dt / 9, spider.full = std::min(1.f, spider.full + dt / 25);
            if (spider.caught[0].left <= 0) spider.caught.erase(spider.caught.begin());
        }
    } else if (spider.wait <= 0) {
        spider.wait = why.range(4, 14);
        const float phi = why.range(0, 6.283f), r = why.due(0.4f) ? 0.f : why.range(0.01f, WEB * 0.8f);
        to = WEB_AT + vec3{std::cos(phi) * r, std::sin(phi) * r, 0};
        if (!spider.friends.empty() && why.due(0.25f)) to = WEB_AT - vec3{0, why.range(0.07f, 0.11f), 0};        // hangs down a little way and has a look at them
    }
    spider.to = to;
    const vec3 d = to - spider.p;
    const float l = length(d), go = std::min(l, pace * dt);
    if (l > 1e-5f) spider.p += d * (go / l), spider.walk += go * 260;
}

// ------------------------------------------------------------------------------------------------- every tick
void Stage::outlaws(float dt, Fx& fx) {
    sentenceT_ = std::max(0.f, sentenceT_ - dt), den.shown = std::max(0.f, den.shown - dt);
    courting(dt, fx), weave(dt, fx), signals(dt, fx);
    for (auto& up : actors) {
        Actor& a = *up;
        a.spare_ = std::max(0.f, a.spare_ - dt);
        // the reckoning with the one that told
        if (a.payback >= 0 && !hand_.there && (a.paybackT -= dt) <= 0) {
            if (Actor* o = find(a.payback); o && !o->e.dead && spare(a) && way(foot(a), foot(*o)) < 0.8f) {
                paybacks_++, talk(a, Topic::Betrayed, 0.8f, fx, o->e.id), queue(a, strikes(a, *o) ? D_FIGHT : D_QUARREL, o->e.id, -1, true, foot(*o), strikes(a, *o) ? 0.034f : 0.05f);
                a.payback = -1;
            } else if (!o || o->e.dead || a.e.dead) a.payback = -1; else a.paybackT = 5;
        }
    }
    // ---- mould goes from skin to skin, where they lie close together
    if ((mouldT_ -= dt) > 0) return;
    mouldT_ = 0.5f;
    for (auto& up : actors) {
        Actor& a = *up;
        if (a.e.dead || a.hidden) continue;
        for (auto& ok : actors) {
            Actor& o = *ok;
            if (&o == &a || o.hidden || o.e.mould < 0.16f || o.e.mould <= a.e.mould + 0.03f) continue;
            const float d = flat(boxOf(o).c - boxOf(a).c);
            if (d > 0.046f) continue;
            const float before = a.e.mould;
            a.e.mould = sat(a.e.mould + 0.5f * 0.0011f * o.e.mould * (1 - d / 0.060f) * (1.25f - 0.6f * a.e.mind.phys[IMMUNITY]) * (0.6f + 0.8f * a.e.dirt));
            if (before < 0.10f && a.e.mould >= 0.10f) moulded_++;
            // seen in time it takes a step back
            if (o.e.mould > 0.30f && a.shunT <= 0 && spare(a) && a.e.mind.trait[CLEAN] + (1 - a.e.mind.trait[TRUSTING]) > 0.9f && seen(a, shoulder(o)) && bond(a, o.e.id) < 0.5f)
                a.shunT = 40, talk(a, Topic::Mould, 0.4f, fx, o.e.id), act(a, Act::Dust, shoulder(a), 1.1f, 1.6f), queue(a, D_STROLL, -1, -1, true, refuge(a, shoulder(o)), 0.03f);
        }
    }
}
void Stage::outlawsNight() {
    if (den.state == 3) den.days++;
    if (den.state == 1) for (auto& a : actors) if (!a->e.dead && (a->lore & L_TUNNEL) && a->e.hands() && a->e.mind.belief[B_ESCAPE] > 0.2f) den.deep = std::min(1.f, den.deep + 0.12f);
    if (den.state == 1 && den.deep >= 1) den.state = 2;
    if (site == PIT) {
        if (!spider.there && age > 0.3f && why.due(0.12f)) spider = {}, spider.there = true, spider.p = WEB_AT, spider.to = WEB_AT;
        spider.caught.clear(), spider.web = std::min(1.f, spider.web + 0.45f), spider.full = std::max(0.f, spider.full - 0.2f);
    }
    for (auto& a : actors) a->outcast = 0;
}

// ------------------------------------------------------------------------------------------------ what one of them knows
// Learned by itself, handed on by word of mouth (D_TEACH), lost with the last one that knew it.
void Stage::lore(Actor& a, float dt, Fx&) {
    if (a.e.dead) return;
    const bool out = site == HOME && storeyOf(foot(a)) < 0 && !inPod(foot(a)) && !a.held;
    a.outT = out ? a.outT + dt : 0;
    if (a.e.mind.phys[AWAKE] < 0.3f || !a.e.mind.why.builds(dt * 0.25f)) return;
    Mind& m = a.e.mind;
    auto got = [&](uint32_t bit, int k) { if (!(a.lore & bit)) a.lore |= bit, lores_[k]++; };
    // how to read the hand: whoever has been held often enough
    if (std::max(m.expects(C_HAND, O_CARE), m.expects(C_HAND, O_PAIN)) > 0.45f && m.trait[CLEVER] + 0.3f * m.trait[MEMORY] > 0.62f) got(L_HAND, 1);
    if (a.wise > 0.45f) got(L_ORDER, 4);
    if (a.lore & L_ORDER) a.wise = std::max(a.wise, 0.32f);
    // ---- out of the open house, seen everything there is to see: and now home
    if (!out || a.stray || !spare(a) || a.outT < 9 || threat_) return;
    const float fond = std::max(0.f, m.trust) + 0.5f * m.belief[B_HAND_KIND] - 0.6f * m.belief[B_HAND_CRUEL] + 0.25f * m.trait[LOYAL];
    if (fond < 0.34f || a.e.mind.why.range(0, 1) > 0.10f + 0.02f * (a.outT - 9) + 0.4f * m.phys[FATIGUE]) return;
    bool open = false;
    for (int h = 0; h < 1 + int(second.w > 0); h++) open |= cages[h].door && !cages[h].cloth;
    if (open) queue(a, D_RETURN, -1, -1, true, foot(a), 0.02f);
}
// Up the wire stand and over the sill. Only for those who want to.
bool Stage::homeward(Actor& a, float dt, Fx& fx) {
    Will& w = a.will;
    Mind& m = a.e.mind;
    phys::Body& b = phys.bodies[size_t(a.body)];
    const vec3 f = foot(a);
    constexpr float DESK = -0.125f;
    int h = 0;
    if (second.w > 0 && cages[1].door && (!cages[0].door || std::fabs(f.x - plan(1).x0) < std::fabs(f.x - plan(0).x0))) h = 1;
    const TankPlan& tp = plan(h);
    if (w.step == 0) {
        if (!cages[h].door || storeyOf(f) >= 0) return true;
        w.now.at = vec3{clampf(f.x, tp.x0 - tp.w / 2 + 0.045f, tp.x0 + tp.w / 2 - 0.045f), DESK, tp.d / 2 + 0.030f};
        if (!travel(a, w.now.at, 0.020f, dt, fx, 0.45f)) return false;
        if (!a.e.hands()) {                                       // it cannot: looks up at him until he does it
            a.regard = eye, a.regardT = 1;
            if (w.t > 6) return true;
            if (w.t < 1.2f && a.speaking <= 0) talk(a, Topic::Demand, 0.4f, fx);
            return false;
        }
        w.step = 1, w.t = 0, w.was = foot(a), stopGait(a);
        return false;
    }
    if (a.held || !cages[h].door) { a.climbs = false, b.held = a.held, b.through = true; return true; }
    // grips the sill, a foot on the cross bar, and up
    const float T1 = 0.9f, T2 = 1.1f, T3 = 1.5f, t = w.t, bar = DESK * 0.65f, z0 = tp.d / 2 + 0.017f, x = clampf(w.was.x, tp.x0 - tp.w / 2 + 0.03f, tp.x0 + tp.w / 2 - 0.03f);
    vec3 at{x, DESK, z0};
    float nod = 0;
    if (t < T1) at = lerp(w.was, at, smooth(0, 1, t / T1));
    else if (t < T1 + T2) at.y = lerp(DESK, bar, smooth(0, 1, (t - T1) / T2)), nod = 0.10f * std::sin((t - T1) / T2 * PI);
    else {
        const float u = std::min(1.f, (t - T1 - T2) / T3);
        at.y = lerp(bar, 0.004f, smooth(0, 0.75f, u)), at.z = lerp(z0, tp.d / 2 - 0.030f, smooth(0.55f, 1, u)), nod = 0.45f * std::sin(u * PI);
    }
    const quat q = axisAngle({0, 1, 0}, PI) * axisAngle({1, 0, 0}, nod);
    a.climbs = true, b.held = true, b.through = true, b.grip = {}, b.targetQ = q, b.target = at + rotate(q, a.e.centre() * 0.001f), b.holdForce = 2.2f, b.holdTorque = 0.05f, b.holdRate = 14, b.holdRateQ = 9, b.wake();
    a.regard = vec3{x, 0.05f, 0}, a.regardT = 0.3f;
    Order o{Act::Climb, {x + 0.010f, 0.002f, tp.d / 2 - 0.002f}, 1.5f, 0.25f, {}, true};
    o.target2 = {x - 0.010f, 0.002f, tp.d / 2 - 0.002f};
    a.order = o;
    if (int(t * 1.6f) != int((t - dt) * 1.6f)) fx.play(Snd::Ladder, f, 0.14f, rng.range(0.8f, 1.05f)), m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.015f);
    if (t < T1 + T2 + T3) return false;
    a.climbs = false, b.held = false, b.through = true, b.v = b.w = {}, b.wake(), transform(a);
    returns_++, a.outT = 0, a.stray = false, feel(a, S_HOME, 1), m.add(RELIEF, 0.3f), m.add(JOY, 0.2f), act(a, Act::Dust, shoulder(a), 1, 1.2f);
    if (a.e.mind.why.due(0.6f)) cry(a, Voice::Sigh, 0.4f, fx);
    return true;
}

// ---------------------------------------------------------------------------------------------------- the silent signs
// The hand comes: one that keeps a look-out says so with its own hands, always the same sign for the same thing, and whoever had
// something to hide has never done anything.
void Stage::signals(float dt, Fx& fx) {
    signWait_ = std::max(0.f, signWait_ - dt);
    auto shady = [](const Actor& a) { const Deed d = a.will.now.deed; return a.will.busy && (d == D_DIG || d == D_SLIP || d == D_PLOT || d == D_SWINDLE || d == D_BURGLE || d == D_COURT || d == D_CRAFT || d == D_INVENT); };
    if (!hand_.there) {
        if (!signOn_) return;
        // he has gone again
        if ((signGone_ += dt) < 2.2f) return;
        signOn_ = false;
        if (Actor* a = find(signer_); a && !a->e.dead && !a->held && a->e.hands()) {
            act(*a, Act::ThumbUp, shoulder(*a), 1.2f, 1.5f), clears_++;
            for (auto& o : actors) if (o->signT > 0 && !o->e.dead) o->signT = 0, o->regard = eyesOf(*a), o->regardT = 1.2f, o->think = std::min(o->think, 0.6f);
        }
        return;
    }
    signGone_ = 0;
    for (auto& o : actors) if (o->signT > 0 && !o->held && !o->e.dead) {      // whistles to itself
        o->signT -= dt, o->wear = Mien::Innocent, o->wearT = 0.4f;
        if (o->order.left <= 0 && o->e.hands()) act(*o, Act::HandsBehind, eye, 0.9f, 0.6f);
    }
    if (signOn_ || signWait_ > 0) return;
    int n = 0;
    vec3 mid;
    for (auto& a : actors) if (!a->e.dead && !a->held && shady(*a)) n++, mid += foot(*a);
    if (!n) return;
    mid = mid * (1.f / float(n));
    if (length(hand_.p - mid) > 0.55f) return;
    Actor* best = nullptr;
    float top = 0.25f;
    for (auto& a : actors) {
        if (a->e.dead || a->held || a->hidden || a->lying || !a->e.hands() || flat(foot(*a) - mid) > 0.35f || !seen(*a, hand_.p) || a->e.mind.trait[DECEIT] + a->e.mind.trait[SELFISH] > 1.5f) continue;
        const float x = 0.4f * a->e.mind.trait[FOCUS] + 0.3f * a->e.mind.trait[LOYAL] + 0.3f * a->e.mind.trait[JUMPY] + 0.35f * float(!shady(*a)) + 0.3f * float((a->lore & L_HAND) != 0) + 0.1f * a->e.mind.why.range(0, 1);
        if (x > top) top = x, best = a.get();
    }
    if (!best) return;
    signOn_ = true, signWait_ = 9, signer_ = best->e.id, signals_++;
    // bare hand: finger to the mouth. Blade: hand to the throat. Cloth: dusts itself off. Pistol: covers its ears.
    const Act k = hand_.tool == 1 || hand_.tool == 3 ? Act::ClutchThroat : hand_.tool == 2 ? Act::Dust : hand_.tool == 4 ? Act::CoverEars : Act::Hush;
    if (shady(*best)) best->will.drop(), best->will.chained = 0;
    act(*best, k, eyesOf(*best), 1.3f, 1.8f), best->regard = mid + vec3{0, 0.05f, 0}, best->regardT = 1.4f, best->think = 1.6f;
    if (length(hand_.p - shoulder(*best)) > 0.14f && why.due(0.5f)) talk(*best, Topic::Signal, 0.16f, fx);
    for (auto& o : actors) {
        if (o.get() == best || !shady(*o) || o->e.dead || o->held) continue;
        if (!seen(*o, eyesOf(*best)) && flat(foot(*o) - foot(*best)) > 0.09f) continue;      // did not see it: is caught at it
        o->will.drop(), o->will.chained = 0, o->think = o->e.mind.why.pause(1.5f, 3), o->signT = o->e.mind.why.pause(4, 8), letGo(*o);
        o->regard = o->e.mind.why.due(0.5f) ? eye : shoulder(*o) + onto(o->e.mind.why.dir(), 0) * 0.2f, o->regardT = 1.5f;
        if (o->e.mind.why.due(0.4f)) cry(*o, Voice::Hum, 0.25f, fx);
    }
}

// ------------------------------------------------------------------------------------------------ all at once
// Nobody has set this up. It takes hatred in several of them, some fellow feeling, and one that others follow.
int Stage::rise(Fx& fx) {
    std::vector<Actor*> mob;
    float bond_ = 0;
    int n = 0;
    for (auto& up : actors) {
        Actor& a = *up;
        const Mind& m = a.e.mind;
        if (a.e.dead || a.held || a.hidden || a.place == AT_BOX || m.phys[AWAKE] < 0.4f || !a.e.hands() || m.ordeal.rules() || m.out()) continue;
        const float hate = 0.55f * m.belief[B_HAND_CRUEL] + 0.30f * m.emo[RAGE] + 0.20f * m.emo[ANGER] + 0.35f * std::max(0.f, -m.trust) + 0.15f * m.trait[GRUDGE] - 0.30f * m.trait[COWARD];
        if (hate > 0.48f) mob.push_back(&a);
    }
    if (mob.size() < 3) return 0;
    for (Actor* a : mob) for (Actor* o : mob) if (a != o) { const Relation* r = a->e.mind.knows(o->e.id); bond_ += (r ? r->like + 0.5f * r->respect : 0.f) + 0.25f * a->e.mind.social, n++; }
    if (bond_ / float(n) < 0.06f) return 0;
    Actor* head = nullptr;
    float top = 0.62f;
    for (Actor* a : mob) {
        const Mind& m = a->e.mind;
        const float x = 0.45f * m.trait[DOMINANT] + 0.4f * m.trait[BRAVADO] + 0.3f * m.trait[VIGOUR] + 0.2f * float(a->crewRank >= 3) + 0.1f * float(following(*a)) - 0.3f * m.trait[COWARD];
        if (x > top) top = x, head = a;
    }
    if (!head) return 0;
    talk(*head, Topic::Rebel, 1, fx), act(*head, Act::FistPump, hand_.there ? hand_.p : eye, 1.5f, 2);
    for (Actor* a : mob) {
        letGo(*a), a->will.drop(), a->will.chained = 0, a->wear = Mien::Glare, a->wearT = 6, a->e.mind.add(RAGE, 0.35f), a->e.mind.emo[FEAR] *= 0.5f;
        a->e.mind.relation(head->e.id).respect = sat(a->e.mind.relation(head->e.id).respect + 0.2f);
        if (a != head && a->speaking <= 0 && why.due(0.3f)) cry(*a, Voice::Angry, 0.8f, fx);
        const vec3 at = hand_.there ? hand_.p : eye;
        a->regard = at, a->regardT = 5;
        if (hand_.there && flat(hand_.p - foot(*a)) < 0.30f) {
            if (able(*a) && !a->lying) leap(*a, onto(hand_.p, foot(*a).y), 1, 1.3f);
            queue(*a, D_STRIKE, -1, -1, true, foot(*a), 1);
        } else if (line() && (a->place == AT_BELT || a->place == AT_TABLE)) queue(*a, D_BOLT, -1, -1, true, foot(*a) + vec3{-0.06f, 0, 0.08f}, 0.03f);
        else if (site == PIT) queue(*a, den.state == 2 ? D_SLIP : D_WALL, -1, -1, true, den.state == 2 ? den.at + vec3{0, 0, 0.030f} : foot(*a), 0.03f), act(*a, Act::ShakeFist, at, 1.4f, 2);
        else act(*a, Act::ShakeFist, at, 1.4f, 2.4f);
    }
    risings_++;
    return int(mob.size());
}
