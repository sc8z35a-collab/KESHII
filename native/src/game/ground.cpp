// A place of one's own: looked for, marked, shown to others, held, shared, lost and taken back.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace T_ = says::Turf;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static constexpr float RIM = 0.052f;

// How well a place would suit this one. Everybody wants something else of it.
float Stage::prime(const Actor& a, vec3 p) const {
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    float wall = 1;
    for (int k = 0; k < 8; k++) if (way(p, p + vec3{std::cos(float(k) * 0.785f), 0, std::sin(float(k) * 0.785f)} * 0.075f) > 1) wall -= 0.18f;      // 1: open on all sides
    float food = 0, near = 0, others = 0;
    for (const Crumbs& k : crumbs) if (k.ml > 0.05f) food = std::max(food, 1 - flat(k.p - p) / 0.35f);
    for (auto& o : actors) if (o.get() != &a && !o->e.dead) {
        const float d = flat(foot(*o) - p);
        near += 0.25f * sat(1 - d / 0.12f) * (bond(a, o->e.id) > 0.3f ? -0.8f : 1.f);
        if (o->turf.on) others = std::max(others, sat(1.4f - std::min(flat(o->turf.at - p), o->turf.two ? flat(o->turf.other - p) : 9.f) / (2 * RIM)));
    }
    float s = (0.25f + 0.55f * T(COWARD) - 0.3f * T(CLAUSTRO)) * (1 - wall) + (0.25f + 0.4f * T(GREED)) * food - near * (0.4f + 0.5f * (1 - T(SOCIAL))) - 1.6f * others * (1.2f - 0.6f * T(DOMINANT)) - 0.6f * filthAt(p) * (0.4f + T(CLEAN));
    const int place = placeName(p, -1);
    if (place >= 0 && place < 32) s += 0.5f * m.annals.home[size_t(site)][size_t(place)] - 0.8f * m.annals.dread[size_t(site)][size_t(place)];         // it remembers what has happened there
    if (const Crew* c = const_cast<Stage*>(this)->crewOf(a); c && c->settled) s += 0.5f * sat(1.3f - flat(c->home - p) / 0.25f);
    return s;
}
// The border: a line of pencil dust, rubbed into the floor. A cloth takes it away again.
void Stage::border(vec3 at, float how) {
    for (int k = 0; k < 40; k++) {
        const float phi = 6.283f * float(k) / 40 + 0.02f * why.range(0, 1);
        if (why.range(0, 1) > how) continue;
        const vec3 p = at + vec3{std::cos(phi), 0, std::sin(phi)} * (RIM - 0.004f + 0.0015f * why.range(0, 1));
        fluids.soil(p, {0, 1, 0}, 0.012f, why.range(0.0024f, 0.0038f), 6, {0, 0, 0, why.range(0.35f, 0.6f)}, 1.57f - phi, 2.0f);
    }
}
float Stage::borderLeft(vec3 at) const {
    float sum = 0;
    int n = 0;
    for (int k = 0; k < 16; k++) {
        const vec3 p = at + vec3{std::cos(float(k) * 0.3927f), 0, std::sin(float(k) * 0.3927f)} * (RIM - 0.0035f);
        for (const Patch& q : fluids.patches) if (vec2 uv; q.n.y > 0.7f && q.at(p, 0.012f, uv)) { sum += q.soiled(uv), n++; break; }
    }
    return n ? sum / float(n) : 1;
}
void Stage::ousted(Actor& a, Actor* by, Fx& fx) {
    a.lost = {true, a.turf.two ? a.turf.other : a.turf.at, by ? by->e.id : -1, a.e.mind.why.range(14, 40)};
    if (a.turf.two) a.turf.two = false; else a.turf.on = false;
    lostTurf++;
    feel(a, S_ROOM_LOST, 0.8f, by ? by->e.id : -1), a.e.mind.relation(by ? by->e.id : a.e.id).like -= by ? 0.3f : 0.f;
    saying(a, Move::Turf, T_::Lost, 0.45f, fx), a.wear = Mien::Forlorn, a.wearT = 3;
    if (by && !by->turf.on) by->turf = {true, a.lost.at, 0, false, {}, site}, feel(*by, S_ROOM_GOT, 0.6f, a.e.id), by->e.mind.add(SWAGGER, 0.3f), border(a.lost.at, 0.6f), saying(*by, Move::Turf, T_::Mark, 0.5f, fx);
    queue(a, D_STROLL, -1, -1, true, refuge(a, by ? shoulder(*by) : a.lost.at), 0.03f);
}
// Every tick for each of them that is free.
void Stage::ground(Actor& a, float dt, Fx& fx) {
    a.warnT = std::max(0.f, a.warnT - dt), a.turfT = std::max(0.f, a.turfT - dt);
    if (a.e.dead || line() || !spare(a)) return;
    Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    const vec3 f = foot(a);
    // ---- it has none yet, and would like one
    if (!a.turf.on) {
        if (a.lost.on && (a.lost.t -= dt) <= 0) {                  // it has been thinking about it all this time
            Actor* o = find(a.lost.by);
            float back = 0;
            for (auto& k : actors) if (k.get() != &a && k->gang >= 0 && k->gang == a.gang && !k->e.dead && way(foot(*k), f) < 0.4f) back += 0.15f;
            if (!o || o->e.dead || !o->turf.on || !owns(*o, a.lost.at, 0.03f)) { if (way(f, a.lost.at) < 2) queue(a, D_STAKE, -1, -1, true, a.lost.at, 0.02f); a.lost = {}; return; }
            if (chance(a, *o) + back + 0.3f * T(GRUDGE) + 0.2f * T(STUBBORN) - 0.3f * T(COWARD) > 0.62f) {
                a.lost.t = 16;
                saying(a, Move::Turf, T_::Retake, 0.7f, fx, o->e.id), act(a, Act::ShakeFist, eyesOf(*o), 1.3f, 1.6f), a.wear = Mien::Roar, a.wearT = 2, retakes_++;
                if (Crew* c = crewOf(a); c && c->lead == a.e.id && o->gang != a.gang) crewOpen(*c, Crew::Defend, o->e.id);
                a.warnWho = o->e.id, a.warnStep = 3, a.warnT = 7;
                queue(a, strikes(a, *o) ? D_FIGHT : D_SHOVE, o->e.id, -1, true, foot(*o), 0.034f);
            } else a.lost.t = a.e.mind.why.range(20, 50), m.add(ANGER, 0.12f);
            return;
        }
        if (a.lost.on && a.warnStep == 3 && a.warnT <= 0) {        // is he gone?
            a.warnStep = 0;
            if (Actor* o = find(a.lost.by); o && o->turf.on && (o->lying || o->e.mind.out() || (o->will.busy && o->will.now.deed == D_FLEE) || flat(foot(*o) - a.lost.at) > 0.09f) && flat(f - a.lost.at) < 0.16f) {
                o->turf.on = false, a.turf = {true, a.lost.at, 0, false, {}, site}, a.lost = {}, border(a.turf.at, 0.8f), won_++;
                feel(a, S_ROOM_GOT, 1, o->e.id), feel(*o, S_ROOM_LOST, 0.6f, a.e.id), saying(a, Move::Turf, T_::Mark, 0.6f, fx), act(a, Act::FistPump, shoulder(a), 1.3f, 1.5f);
            }
        }
        const float want = 0.35f * T(DOMINANT) + 0.3f * T(PRIDE) + 0.25f * T(GREED) + 0.3f * m.need[N_PRIVACY] + 0.25f * T(CLAUSTRO) + 0.2f * T(CLEAN) - 0.2f * T(LAZY);
        if (a.turfT <= 0 && !a.will.busy && want > 0.42f && a.e.hands() && a.e.mind.why.builds(dt * 0.10f * want)) {
            a.turfT = 30;
            vec3 best = f;
            float top = prime(a, f);
            for (int k = 0; k < 9; k++) if (const vec3 p = spot(a, 0.05f, 0.45f); way(f, p) < 1.5f) if (const float x = prime(a, p) + 0.1f * a.e.mind.why.range(0, 1); x > top) top = x, best = p;
            if (top > -0.1f) queue(a, D_STAKE, -1, -1, true, best, 0.02f);
        }
        // whoever is asked to leave leaves, brings something, or stands there with folded arms: see below
        return;
    }
    if (way(f, a.turf.at) > 0.6f && (!a.turf.two || way(f, a.turf.other) > 0.6f)) return;
    const vec3 home = a.turf.two && flat(a.turf.other - f) < flat(a.turf.at - f) ? a.turf.other : a.turf.at;
    // the border has been wiped away
    if (a.turfT <= 0 && !a.will.busy && flat(home - f) < 0.12f && a.e.hands()) {
        a.turfT = a.e.mind.why.pause(14, 26);
        if (borderLeft(home) < 0.06f) {
            saying(a, Move::Turf, T_::Mark, 0.4f, fx), act(a, Act::Scribble, home + vec3{0.03f, 0.002f, 0}, 1.2f, 2.2f), a.order.lean = {0.35f, 0, 0}, border(home, 0.9f), marked_++;
            fx.play(Snd::Rub, home, 0.18f, 1.3f);
            return;
        }
    }
    if (a.warnT > 0) {
        // it has told him, and waits to see whether he goes
        const Actor* k = a.warnStep > 0 && a.warnWho >= 0 ? find(a.warnWho) : nullptr;
        const Stance as = stanceOf(a.will.now.deed);
        const bool other = a.will.busy && (engaging(a.will.now.deed) || as == Stance::Hostile || as == Stance::Scared || as == Stance::Hurt || as == Stance::Sad || a.will.now.deed == D_NEST || a.will.now.deed == D_EAT || a.will.now.deed == D_FEAST || a.will.now.deed == D_DRESS || a.will.now.deed == D_LICKWOUND);
        if (k && !other && !a.held && a.talking < 0 && m.ordeal.tier() < 2 && !k->e.dead && !k->hidden && owns(a, foot(*k), RIM) && seen(a, shoulder(*k))) a.will.hold(0.3f), a.regard = eyesOf(*k), a.regardT = std::max(a.regardT, 0.3f);
        return;
    }
    // ---- somebody stands on it
    Actor* o = nullptr;
    float dn = RIM;
    for (auto& k : actors) if (k.get() != &a && !k->e.dead && !k->held && !k->hidden && !k->air && (owns(a, foot(*k), RIM))) if (const float d = flat(foot(*k) - home); d < dn && seen(a, shoulder(*k))) dn = d, o = k.get();
    if (!o) { if (a.warnStep < 3) a.warnWho = -1, a.warnStep = 0; return; }
    const vec3 eyes = eyesOf(*o), s = shoulder(a);
    Mind& q = o->e.mind;
    Relation& r = m.relation(o->e.id);
    if (welcome(*o, a)) {
        if (a.greeted == o->e.id || o->will.busy || !spare(*o)) return;
        a.greeted = o->e.id, a.warnT = 4, a.regard = eyes, a.regardT = 2, a.wear = Mien::Smile, a.wearT = 2;
        saying(a, Move::Turf, T_::ComeIn, 0.4f, fx, o->e.id), act(a, a.e.mind.why.due(0.5f) ? Act::Beckon : Act::ArmsWide, eyes, 1.1f, 1.6f), guests_++;
        o->regard = eyesOf(a), o->regardT = 2;
        turfDue_.push_back({2.2f, o->e.id, a.e.id, q.trait[POLITE] + q.trait[EMPATHY] > 0.95f && std::max(o->purse.x, o->purse.y) > 0.08f ? int(T_::Gift) : int(T_::Nice)});
        return;
    }
    if (o->foe == a.e.id || a.foe == o->e.id || q.out()) return;
    if (a.warnWho != o->e.id) a.warnWho = o->e.id, a.warnStep = 0;
    a.regard = eyes, a.regardT = 2, trespasses_++;
    // from its straw, or over its meal, it tells the other one so without getting up; only for the last step does it leave that
    const bool sits = a.warnStep < 2 && (a.will.now.deed == D_NEST || a.will.now.deed == D_EAT || a.will.now.deed == D_FEAST || a.will.now.deed == D_DRESS || a.will.now.deed == D_LICKWOUND);
    if (a.will.busy && engaging(a.will.now.deed)) return;
    if (a.will.busy && a.will.now.deed != D_PATROL && !sits) a.will.interrupt();                           // what it was at waits
    a.think = 2;
    const float nerve = 0.5f + 0.5f * (might(a) - might(*o)) + 0.3f * T(BRAVADO) + 0.25f * T(TEMPER) - 0.45f * T(COWARD);
    switch (a.warnStep) {
        case 0:
            saying(a, Move::Turf, T_::Mine, 0.5f, fx, o->e.id), act(a, a.e.mind.why.due(0.4f) ? Act::Point : a.e.mind.why.due(0.5f) ? Act::HandsHips : Act::PalmsOut, a.e.mind.why.due(0.4f) ? home : eyes, 1.2f, 1.8f), a.order.lean = {0.08f, 0, 0}, a.wear = Mien::Annoyed, a.wearT = 2;
            if (spare(*o)) o->will.hold(1.7f);                     // he stops, and turns round
            feel(*o, S_TRESPASS, 0.4f, a.e.id, s), a.warnStep = 1, a.warnT = a.e.mind.why.pause(3.2f, 4.6f);
            turfDue_.push_back({1.6f, o->e.id, a.e.id, -1});
            break;
        case 1:
            if (nerve < 0.30f) { a.warnStep = 0, a.warnT = 12, act(a, Act::WringHands, eyes, 1, 2), a.wear = Mien::Uneasy, a.wearT = 3, r.like -= 0.1f, r.fear = sat(r.fear + 0.1f); if (q.trait[DOMINANT] + q.trait[SELFISH] > 1.1f) ousted(a, o, fx); break; }
            saying(a, Move::Turf, T_::BackOff, 0.7f, fx, o->e.id), act(a, a.e.mind.why.due(0.5f) ? Act::CountFingers : Act::ShakeFist, eyes, 1.35f, 2), a.order.lean = {0.16f, 0, 0}, a.wear = Mien::Glare, a.wearT = 2.5f;
            if (spare(*o)) o->will.hold(1.5f);
            feel(*o, S_TRESPASS, 0.8f, a.e.id, s), a.warnStep = 2, a.warnT = a.e.mind.why.pause(2.6f, 3.6f), r.like -= 0.06f;
            turfDue_.push_back({1.4f, o->e.id, a.e.id, -2});
            break;
        default:
            a.warnStep = 0, a.warnT = 9, evictions_++;
            if (Crew* c = crewOf(a); c && c->doing == Crew::Nothing && o->gang != a.gang) crewOpen(*c, Crew::Defend, o->e.id);
            queue(a, strikes(a, *o) ? D_FIGHT : D_SHOVE, o->e.id, -1, true, foot(*o), 0.034f);
            break;
    }
}
// How the other one takes it. what: a line to say; -1 has been told once, -2 has been told twice.
void Stage::turfAnswers(float dt, Fx& fx) {
    for (size_t i = 0; i < turfDue_.size();) {
        if ((turfDue_[i].wait -= dt) > 0) { i++; continue; }
        const auto d = turfDue_[i];
        turfDue_[i] = turfDue_.back(), turfDue_.pop_back();
        Actor *o = find(d.id), *host = find(d.host);
        if (!o || !host || !spare(*o) || !host->turf.on) continue;
        Mind& q = o->e.mind;
        auto T = [&](Trait t) { return q.trait[t]; };
        if (d.what >= 0) {
            if (d.what == T_::Gift && pay(*o, *host, 0.12f) > 0) host->e.mind.relation(o->e.id).like += 0.08f, act(*host, Act::HandOnChest, eyesOf(*o), 1.1f, 1.5f), presents_++;
            saying(*o, Move::Turf, d.what, 0.4f, fx, d.host), act(*o, d.what == T_::Gift ? Act::Reach : why.due(0.5f) ? Act::Peer : Act::ThumbUp, eyesOf(*host), 1.1f, 1.8f), o->wear = Mien::Smile, o->wearT = 2, closer(*o, *host, 0.02f);
            continue;
        }
        if (!owns(*host, foot(*o), RIM + 0.01f)) continue;         // has gone already
        const Relation* r = q.knows(d.host);
        const float stay = 0.5f * T(STUBBORN) + 0.4f * T(DOMINANT) + 0.3f * T(BRAVADO) + 0.4f * (chance(*o, *host) - 0.5f) - 0.4f * T(POLITE) - 0.3f * (r ? r->respect : 0.f) - 0.3f * T(COWARD) + 0.25f * why.range(0, 1) - (d.what == -2 ? 0.2f : 0.f);
        o->regard = eyesOf(*host), o->regardT = 1.5f;
        if (stay < 0.42f) {
            const bool pays = T(POLITE) > 0.5f && std::max(o->purse.x, o->purse.y) > 0.1f && why.due(0.5f);
            if (pays && pay(*o, *host, 0.12f) > 0) {               // makes up for it, and may stay a while
                saying(*o, Move::Turf, T_::Gift, 0.4f, fx, d.host), act(*o, Act::Reach, eyesOf(*host), 1.1f, 1.6f), pledge(*host, *o, Pact::Lease, 70), presents_++, host->e.mind.relation(o->e.id).like += 0.06f;
                continue;
            }
            saying(*o, Move::Turf, T_::Leaving, 0.4f, fx, d.host), act(*o, why.due(0.5f) ? Act::PalmsOut : Act::Shrug, eyesOf(*host), 1.1f, 1.2f), left_++;
            o->will.drop(), queue(*o, D_STROLL, -1, -1, true, refuge(*o, host->turf.at), 0.03f), q.relation(d.host).respect = sat(q.relation(d.host).respect + 0.03f);
        } else act(*o, why.due(0.5f) ? Act::Crossed : why.due(0.5f) ? Act::Akanbe : Act::HandsHips, eyesOf(*host), 1.2f, 2.4f), o->wear = Mien::Scornful, o->wearT = 2.5f, o->think = std::max(o->think, 3.f);
    }
}
