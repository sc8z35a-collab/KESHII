// To the human himself. Whoever sees no way out but his mercy cries to him, begs him, says it is sorry, and swears never to do it
// again. Whether it keeps that word is another matter: it depends on what sort of an eraser it is, and on how deep the fear sits.
#include "game/stage.h"

using namespace mind;
using namespace will;

// Does it think that only he can stop it?
bool Stage::pleads(const Actor& a) const {
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    const float x = 0.34f + 0.32f * T(COWARD) + 0.25f * T(TEARFUL) + 0.15f * T(POLITE) + 0.12f * T(TRUSTING) - 0.35f * T(STUBBORN) - 0.28f * T(BRAVADO) - 0.22f * T(PRIDE) - 0.30f * m.emo[RAGE]
                  + 0.45f * a.agony.level + 0.18f * float(a.held || a.pinned || a.place == AT_PRESS) + 0.12f * float(!a.e.hands()) + 0.15f * m.belief[B_HAND_KIND] - 0.15f * m.high + 0.24f * (seedFloat(a.e.seed * 19 + 3) - 0.5f);
    return x > 0.40f;
}
// strike: the moment it hurts; otherwise what comes after. False: it has no words for that.
bool Stage::implore(Actor& a, float x, bool strike, Fx& fx) {
    Mind& m = a.e.mind;
    Actor::Agony& w = a.agony;
    auto T = [&](Trait t) { return m.trait[t]; };
    const bool beg = pleads(a);
    Topic t = Topic::HumanOw;
    if (strike) t = x > 0.85f && a.e.mind.why.due(0.55f) ? Topic::Writhe : Topic::HumanOw;
    else {
        struct K { Topic t; float w; };
        const K k[] = {{Topic::HumanStop, beg ? 1.1f : 0.f}, {Topic::HumanSorry, beg ? 0.45f + 0.5f * T(COWARD) + 0.3f * T(POLITE) : 0.f}, {Topic::HumanSwear, beg ? 0.40f + 0.4f * T(COWARD) + 0.3f * T(DECEIT) : 0.f},
                       {Topic::HumanWhy, 0.7f}, {Topic::HumanOw, 0.35f + 0.6f * x}, {Topic::Writhe, m.ordeal.rules() ? 0.6f : 0.f}, {Topic::Hate, beg ? 0.f : 0.5f * T(GRUDGE) + 0.4f * T(TEMPER)}};
        float sum = 0;
        for (const K& q : k) sum += q.t == w.said ? 0.f : q.w;
        float pick = a.e.mind.why.range(0, 1) * sum;
        for (const K& q : k) if (q.t != w.said && q.w > 0 && (pick -= q.w) <= 0) { t = q.t; break; }
    }
    a.breath = 0;
    const float force = strike ? 0.62f + 0.45f * x : 0.55f + 0.40f * x;
    if (say(a, t, force, fx, -1, strike || force > 0.75f ? 3 : 2) <= 0) return false;          // it cries that out, whoever else may be talking
    w.said = t, w.force = force, w.strain = sat(1.3f * force - 0.45f), w.hoarse = sat(w.hoarse + 0.04f * force), a.rank = force > 0.75f ? 3 : 2, a.a.voiceWait = std::max(a.a.voiceWait, 1.2f + 1.5f * force);
    if (force > 0.8f) tell(S_SCREAM, foot(a), 0.6f, 0.5f * force, a.e.id, a.e.id);
    outcries_++;
    if (t == Topic::HumanStop || t == Topic::HumanSorry || t == Topic::HumanSwear) {
        implored_++, a.wear = anyOf(a, {Mien::Begging, Mien::Begging, Mien::Bawling, Mien::Howl}), a.wearT = 1.8f, w.thrash = std::max(w.thrash, 1.2f);
        const vec3 to = hand_.there ? hand_.p : shoulder(a) + a.g.r2 * 0.1f;
        a.regard = to, a.regardT = 2;
        if (a.e.hands()) act(a, a.held ? anyOf(a, {Act::ReachOut, Act::Clasp, Act::Beg}) : anyOf(a, {Act::ReachOut, Act::Supplicate, Act::Clasp, Act::Grovel, Act::Beg}), to, 1.6f, a.e.mind.why.pause(1.0f, 1.8f));
        if (t == Topic::HumanSwear) swear(a);
    }
    return true;
}
static int breach(Deed d) {
    switch (d) {
        case D_BOLT: case D_ESCAPE: case D_SLIP: case D_PLOT: case D_DIG: case D_KNOCK: return Oath::Flee;
        case D_FIGHT: case D_BULLY: case D_STAB: case D_SHOVE: case D_GOUGE: case D_SHOOT: case D_STRIPROB: case D_HUMILIATE: case D_THREAT: case D_TRAP: return Oath::Harm;
        case D_ROB: case D_BURGLE: case D_LOOT: case D_SKIN: return Oath::Steal;
        default: return 0;
    }
}
void Stage::swear(Actor& a) {
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    Oath& o = a.oath;
    int what = 0;
    if (lived_ - a.fought < 180) what |= Oath::Harm;
    if (m.misdeed > 0.05f) what |= Oath::Steal;
    if (!what || a.wriggle > 0.1f || a.bolted || a.escapee || a.climbs) what |= Oath::Flee;
    const bool again = o.left > 0;
    o.what |= what, o.left = a.e.mind.why.pause(300, 900);
    // fear keeps many a promise that honesty would not
    if (!again) o.firm = sat(0.52f + 0.22f * std::max(m.emo[FEAR], m.emo[PANIC]) + 0.50f * T(DUTIFUL) + 0.30f * T(COWARD) + 0.25f * m.belief[B_HAND_CRUEL] + 0.15f * T(TRUSTING) + 0.10f * T(LOYAL) - 0.45f * T(DECEIT) - 0.30f * T(STUBBORN) - 0.20f * T(GRUDGE) - 0.20f * T(BRAVADO) + a.e.mind.why.range(-0.15f, 0.15f));
    else o.firm = sat(o.firm + 0.08f);
    sworn_++;
}
// About to do it after all: does the word hold? Whoever is attacked may defend itself.
bool Stage::holds(Actor& a, Deed d, int who) {
    const int sin = breach(d) & a.oath.what;
    if (!sin || (sin == Oath::Harm && a.foeT > 0 && a.lastFoe == who)) return false;
    return a.e.mind.why.due(1.25f * a.oath.firm - 0.12f);
}
// What it has sworn not to do looks less inviting, the more it means to keep its word.
void Stage::minds(Actor& a, std::vector<Offer>& menu) {
    for (Offer& o : menu) if (breach(o.deed) & a.oath.what) o.veto = 2.2f * a.oath.firm;
}
void Stage::oaths(Actor& a, float dt, Fx& fx) {
    Oath& o = a.oath;
    if (o.left <= 0 || a.e.dead) return;
    o.quiet = std::max(0.f, o.quiet - dt);
    const int sin = a.will.busy && a.will.step > 0 ? breach(a.will.now.deed) & o.what : 0;
    if (sin && !(sin == Oath::Harm && a.foeT > 0 && a.lastFoe == a.will.now.who)) {      // whoever is attacked may defend itself              // so much for that
        oathBroken_++;
        if (a.speaking <= 0) talk(a, Topic::SwearBroken, 0.4f, fx);
        if (a.e.mind.trait[DUTIFUL] > 0.55f) a.e.mind.add(SHAME, 0.2f), a.guilt = std::max(a.guilt, 0.7f);
        o = {};
        return;
    }
    if ((o.left -= dt) <= 0) { oathKept_++, a.e.mind.add(SWAGGER, 0.08f), o = {}; return; }
    // it would like to, but it has promised
    if (o.quiet <= 0 && o.firm > 0.45f && !a.held && a.talking < 0 && a.speaking <= 0) {
        bool wants = (o.what & Oath::Harm) && a.e.mind.emo[ANGER] > 0.35f;
        wants |= (o.what & Oath::Flee) && a.e.mind.need[N_FREEDOM] > 0.55f;
        wants |= (o.what & Oath::Steal) && a.e.mind.need[N_FOOD] > 0.55f;
        o.quiet = wants ? a.e.mind.why.range(50, 140) : a.e.mind.why.range(8, 20);
        if (wants && talk(a, Topic::SwearKept, 0.35f, fx) && a.e.hands() && a.order.left <= 0.05f) act(a, anyOf(a, {Act::Crossed, Act::HandsBehind, Act::BiteFist, Act::Facepalm}), shoulder(a), 0.9f, 2);
    }
}
