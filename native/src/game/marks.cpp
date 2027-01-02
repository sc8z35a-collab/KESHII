// The ways of its own: what makes one of them behave where all others would not (REQUIREMENTS 541-556). Two to four of them are strong in each
// (will::marks); they come out of its character and its past and never by lot. None of them breaks into danger, pain or a cry for help, and
// where face, hands or words do not agree because of one of them there is a reason: it hides something, or feels two things at once.
#include "game/stage.h"

#include <utility>

using namespace mind;
using namespace will;
using heart::Feel;
using heart::Sort;
namespace W_ = says::Ways;
static constexpr float STRONG = 0.5f;            // of a mark: it is one of those that make it what it is
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

// Things one does not do lightly.
static bool heavy(const Offer& o) {
    switch (o.deed) {
        case D_ESCAPE: case D_BOLT: case D_VOW: case D_RALLY: case D_PLOT: case D_STAB: case D_SHOOT: case D_TRAP: case D_SAVE: case D_RAID: case D_JOURNEY: case D_FREE: case D_DIG: case D_SLIP: case D_BODY: case D_SWINDLE: case D_TELLON: return true;
        case D_FIGHT: case D_ROB: case D_BURGLE: case D_COURT: case D_SHARE: case D_SORRY: return o.wish > 0.25f || o.like > 0.35f;
        default: return o.wish > 0.55f;
    }
}
// It has time for such things: awake, whole enough, in nobody's hand and in no danger.
bool Stage::atEase(const Actor& a) const {
    const Mind& m = a.e.mind;
    return !a.e.dead && !a.held && !a.hidden && !a.air && !a.pinned && a.dying <= 0 && a.perilT <= 0 && !m.out() && !m.ordeal.rules() && m.phys[AWAKE] > 0.35f && a.will.nap <= 0 && m.emo[PANIC] < 0.25f && m.painTotal() < 0.45f && m.ordeal.tier() < 2;
}
// Whether the inspector is looking at it, or somebody whom it had better not cross.
bool Stage::watched(const Actor& a, int but) const {
    if (hand_.there && (focus == a.e.id || length(hand_.p - shoulder(a)) < 0.22f)) return true;
    for (const auto& o : actors)
        if (o.get() != &a && o->e.id != but && !o->e.dead && !o->hidden && o->e.sees() && o->e.mind.phys[AWAKE] > 0.4f && length(shoulder(*o) - shoulder(a)) < 0.16f && seen(*o, shoulder(a))) return true;
    return false;
}
Ways::Custom* Stage::customWith(Actor& a, int id) {
    for (Ways::Custom& c : a.ways.customs) if (c.with == id) return &c;
    return nullptr;
}

// ------------------------------------------------------------------------------------------------- what it makes of what can be done
// Called with everything that can be done here (Stage::society), before it thinks about it.
void Stage::quirks(Actor& a, std::vector<Offer>& menu) {
    const Will& w = a.will;
    Ways& y = a.ways;
    if (!atEase(a)) return;
    const vec3 s = shoulder(a);
    // ---- its wish before its own good: now and then what it lives for comes before box, belly and bed (542)
    if (w.has(Mark::Pays) > STRONG && y.pay <= 0 && w.wishing() && w.wishing()->power > 0.45f) {
        Offer* best = nullptr;
        float instinct = 0;
        for (Offer& o : menu) {
            if (o.wish > 0.12f && !lifeSaving(o.deed) && (!best || o.wish > best->wish)) best = &o;
            if (o.wish <= 0 && !lifeSaving(o.deed)) { Want why; float gain; if (const float x = w.pull(a.e.mind, o, &why, &gain); why == Want::Box || why == Want::Fed || why == Want::Rest || why == Want::Clean || why == Want::Human) instinct = std::max(instinct, x); }
        }
        if (best) if (const float x = w.pull(a.e.mind, *best); instinct > x && instinct < x + 0.45f) best->wish += instinct - x + 0.12f, best->meant = true, y.choice = {uint8_t(best->deed), 0, true, best->who, 0};
    }
    // ---- good as long as somebody looks (543)
    if (w.has(Mark::Sly) > STRONG) {
        const bool eyes = watched(a, -1);
        for (Offer& o : menu) {
            const Sort k = heart::sort(o.deed);
            if (k == Sort::Harm || k == Sort::Take) {
                if (Will::urgent(o.deed) || o.sore > 0.8f) continue;                    // that is rage, not reckoning
                if (eyes) o.value -= 0.45f * w.has(Mark::Sly); else if (k == Sort::Take) o.value += 0.22f * w.has(Mark::Sly);
            } else if (k == Sort::Help && !lifeSaving(o.deed)) o.value += (eyes ? 0.25f : -0.20f) * w.has(Mark::Sly);
        }
    }
    // ---- a bad name: it makes itself useful where that is seen, and looks for whoever has started it (553)
    if (y.smear.state && w.has(Mark::Fame) > STRONG) {
        for (Offer& o : menu) if (heart::sort(o.deed) == Sort::Help) o.value += 0.25f * w.has(Mark::Fame);
        if (y.smear.state == 3) if (const Actor* o = find(y.smear.by); o && !o->e.dead && !o->hidden && a.regards(y.smear.by)) propose(a, menu, D_QUARREL, foot(*o), 0.045f, 0.45f + 0.35f * a.e.mind.trait[TEMPER], y.smear.by);
    }
    // ---- where it once left somebody it does not go (555)
    for (const Ways::Regret& r : y.regrets) if (r.site == site) for (Offer& o : menu)
        if (!Will::urgent(o.deed) && o.reach < 0.9f && flat(o.at - r.at) < 0.09f && std::fabs(o.at.y - r.at.y) < 0.10f && flat(s - r.at) > flat(o.at - r.at)) {
            o.value -= 0.7f * r.weight;
            if (lived_ - y.shunned > 150 && o.value + 0.7f * r.weight > 0.35f) y.shunned = lived_, y.lull = -1;        // it has thought of going there: Stage::manners says so
        }
    // ---- its corner, always the same one (550)
    if (w.has(Mark::Fussy) > STRONG && y.seatSite == site && y.settled >= 2 && !rooted(a)) {
        const float off = flat(foot(a) - y.seat);
        if (off > 0.035f) propose(a, menu, D_GO, y.seat, 0.022f, (0.10f + 0.30f * a.e.mind.need[N_REST] + 0.15f * sat(y.seatT / 60)) * w.has(Mark::Fussy));
        else for (Offer& o : menu) if (o.deed == D_REST || o.deed == D_LOOK || o.deed == D_HUM) o.value += 0.18f * w.has(Mark::Fussy);
    }
    // ---- beside its friend, without a word (556)
    if (w.has(Mark::Silent) > STRONG && y.silenceWait <= 0 && y.silence <= 0 && !rooted(a) && !a.e.mind.starved())
        if (Actor* o = dearest(a, 0.30f); o && atEase(*o) && o->talking < 0 && !o->will.busy && length(foot(*o) - foot(a)) > 0.045f && length(foot(*o) - foot(a)) < 0.5f)
            propose(a, menu, D_GO, foot(*o), 0.040f, 0.22f + 0.35f * bond(a, o->e.id));
}

// ------------------------------------------------------------------------------------------------- what is seen of it
// The face it wants the others to see, if that is not the one it has.
Mien Stage::publicFace(const Actor& a) const {
    const Mind& m = a.e.mind;
    const Will& w = a.will;
    const Feel f = a.heart.feel;
    const heart::Mask dark = heart::of(Feel::Afraid, Feel::Angry, Feel::Spite, Feel::Ashamed, Feel::Grief, Feel::Worried);
    if (a.heart.power < 0.22f || a.heart.power > 0.85f || m.emo[PANIC] > 0.2f || m.painTotal() > 0.3f || m.emo[RAGE] > 0.5f) return Mien::Count;      // too little to hide, or too much
    // strong ones it flatters, weak ones it looks down upon (554)
    if (w.has(Mark::TwoFaced) > STRONG) {
        const Actor* near = nullptr;
        for (const auto& o : actors) if (o.get() != &a && !o->e.dead && !o->hidden && a.regards(o->e.id) && (!near || length(foot(*o) - foot(a)) < length(foot(*near) - foot(a)))) near = o.get();
        if (near && length(foot(*near) - foot(a)) < 0.14f && bond(a, near->e.id) < 0.4f) {
            const float k = might(*near) / std::max(might(a), 0.05f);
            if (k > 1.25f && dark & heart::one(f)) return Mien::Smile;
            if (k < 0.75f && heart::one(f) & heart::of(Feel::Afraid, Feel::Worried, Feel::Ashamed)) return Mien::Smug;
        }
    }
    if (w.has(Mark::Sly) > STRONG && heart::one(f) & heart::of(Feel::Spite, Feel::Angry) && watched(a, a.heart.about)) return Mien::Innocent;
    if (w.has(Mark::Leaks) > STRONG && heart::one(f) & heart::of(Feel::Grief, Feel::Afraid, Feel::Ashamed) && watched(a, -1)) return Mien::Calm;
    return Mien::Count;
}
void Stage::masks(Actor& a, float dt) {
    Ways& y = a.ways;
    const float leaks = a.will.has(Mark::Leaks);
    y.hide = std::max(0.f, y.hide - dt), y.leak = std::max(0.f, y.leak - dt), y.hideWait = std::max(0.f, y.hideWait - dt), y.hands = std::max(0.f, y.hands - dt);
    if (y.hide > 0 && (a.heart.power > 0.9f || a.e.mind.emo[PANIC] > 0.3f || a.held)) y.hide = 0;                     // it cannot keep it up
    if (y.hide <= 0 && y.hideWait <= 0 && a.wearT <= 0 && a.speaking <= 0) {
        y.hideWait = 0.8f;
        if (const Mien k = publicFace(a); k != Mien::Count) {
            // for the blink of an eye before that, what it really feels (546)
            y.face = uint8_t(k), y.leak = leaks > STRONG ? 0.22f + 0.16f * leaks : 0.f, y.hide = y.leak + a.e.mind.why.pause(2.5f, 6), y.hideWait = y.hide + a.e.mind.why.pause(5, 16), hidden_++, leaked_ += y.leak > 0;
        }
    }
    // two things at once: the face has the one, the hands have the other (547)
    if (a.will.has(Mark::Mixed) > STRONG && y.hands <= 0 && a.order.left <= 0.05f && a.e.hands() && a.talking < 0 && !a.will.busy && a.heart.power > 0.25f) {
        y.hands = 4;
        const heart::Heart& h = a.heart;
        int k = -1;
        for (int i = 0; i < heart::FEELS; i++) if (Feel(i) != h.feel && Feel(i) != Feel::Calm && h.score[size_t(i)] > 0.62f * h.power && (k < 0 || h.score[size_t(i)] > h.score[size_t(k)])) k = i;
        if (k >= 0 && heart::gestures(Feel(k)) > 0) {
            const Act what = heart::gesture(Feel(k), a.e.mind.why.turn(heart::gestures(Feel(k))));
            a.order = {what, a.regard, 0.9f, 1.8f, {}, false}, y.hands = a.e.mind.why.pause(9, 25), mixed_++;
            if (y.hide <= 0) y.face = uint8_t(heart::look(h.feel, h.power)), y.hide = 1.8f;
        }
    }
}

// ------------------------------------------------------------------------------------------------- one after the other
static bool spareTime(const Will& w) { return !w.busy || (Will::idle(w.now.deed) && !w.now.meant); }      // nothing that matters to it
void Stage::manners(Actor& a, float dt, Fx& fx) {
    if (a.e.dead) return;
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    Will& w = a.will;
    masks(a, dt);
    for (float* t : {&y.grave, &y.pay, &y.seatSay, &y.ventWait, &y.testWait, &y.silenceWait, &y.excuse}) *t = std::max(0.f, *t - dt);
    y.choice.t += dt, y.smear.t += dt, y.bears.t += dt;
    if (y.silence > 0) sitsWith(a, dt);
    if (y.test > 0) testing(a, dt, fx);
    // ---- a decision that weighs: it stops, it turns it over, and says so when it has made up its mind (544)
    if (w.busy && (w.done != y.began || w.now.deed != y.was)) {
        y.began = w.done, y.was = w.now.deed;
        const bool paid = y.choice.paid && y.choice.state == 0 && y.choice.deed == w.now.deed;
        if (atEase(a) && w.step == 0 && (paid || (y.grave <= 0 && heavy(w.now) && !Will::urgent(w.now.deed)))) {
            y.choice = {uint8_t(w.now.deed), 1, paid, w.now.who, 0}, y.grave = 240, grave_++;
            if (paid) y.pay = 420, paid_++;
            w.poise = std::max(w.poise, 1.5f + 0.9f * w.has(Mark::Wavers)), w.calm = std::max(w.calm, 40.f);
            a.wear = Mien::Thinking, a.wearT = 1.2f;
            if (a.e.hands() && !a.item) act(a, Act::ChinRub, a.regard, 0.9f, 1.2f);
            if (!paid && a.talking < 0) saying(a, Move::Ways, W_::Torn, 0.25f, fx);
        } else if (y.choice.state == 0) y.choice.paid = false;
    }
    if (y.choice.state == 1) {
        if (!w.busy || w.now.deed != y.choice.deed) y.choice = {};                              // something came between: then it was no decision
        else if (w.poise <= 0) {
            a.wear = anyOf(a, {Mien::Proud, Mien::Glare, Mien::Calm}), a.wearT = 1.4f;
            if (a.speaking <= 0 && a.talking < 0) saying(a, Move::Ways, y.choice.paid ? W_::First : W_::Decided, 0.4f, fx);
            y.choice.state = 2, y.choice.t = 0, decided_++;
        }
    }
    // ---- once in a while it looks at itself
    if ((y.think -= dt) > 0) return;
    const float span = 0.5f + 0.02f * float(a.e.id % 10);
    y.think = span;
    if (y.excuse <= 0 && w.over != D_REST && w.overWas < -0.12f && (!w.busy || w.t < 12)) excuses(a, fx);          // what it did last came to nothing
    if (!atEase(a) || a.speaking > 0) return;
    Actor* near = nullptr;
    among(a, 0.11f, &near);
    const bool free = a.talking < 0 && hasFloor(a, 1) && (!near || (near->talking < 0 && near->speaking <= 0));
    const Relation* r = near ? m.knows(near->e.id) : nullptr;
    // ... and tells why, to a friend, or to itself in a quiet hour
    if (free && y.choice.state == 2 && y.choice.t > 40 && !w.busy && (near ? r && r->like > 0.25f : y.choice.t > 90))
        if (saying(a, Move::Ways, W_::Why, 0.35f, fx, near ? near->e.id : -1)) y.choice.state = 3, explained_++;
    if (y.lull < 0) { y.lull = 0; if (free) saying(a, Move::Ways, W_::Shun, 0.3f, fx, r && r->like > 0 ? near->e.id : -1), a.wear = Mien::Forlorn, a.wearT = 2, shunned_++; }
    regretful(a, near, free, fx);
    if (w.has(Mark::Fussy) > STRONG) corner_(a, span, fx);
    vents(a, near, free, fx);
    if (free && near) renown(a, *near, fx);
    if (w.has(Mark::Tests) > STRONG) tests(a, free, fx);
    if (near && free) customs(a, *near, fx);
    // with the one it likes best of those beside it nothing has to be said for a while
    if (y.silence <= 0 && y.silenceWait <= 0 && a.talking < 0 && w.has(Mark::Silent) > STRONG && spareTime(w)) {
        Actor* dear = nullptr;
        for (auto& o : actors)
            if (o.get() != &a && !o->e.dead && !o->hidden && !o->held && o->talking < 0 && o->speaking <= 0 && o->ways.silence <= 0 && flat(foot(*o) - foot(a)) < 0.09f && std::fabs(foot(*o).y - foot(a).y) < 0.03f
                && bond(a, o->e.id) > (dear ? bond(a, dear->e.id) : 0.3f) && atEase(*o) && spareTime(o->will)) dear = o.get();
        if (dear) {
            const float t = m.why.pause(18, 45);
            for (Actor* k : {&a, dear}) { if (k->will.busy) k->will.drop(); k->ways.silence = t, k->ways.with = (k == &a ? dear : &a)->e.id, k->ways.silenceWait = t + 150; }
            silences_++;
        }
    }
}

// It did not come off: it never wanted it, or somebody else was to blame. What happened stays as it was, in its memory too; only what it says of it
// and how it feels about it change (545).
void Stage::excuses(Actor& a, Fx& fx) {
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    if (a.will.has(Mark::Excuses) <= STRONG || !atEase(a) || a.talking >= 0 || a.speaking > 0 || !hasFloor(a, 1) || heart::sort(a.will.over) == Sort::Own) return;
    if (!saying(a, Move::Ways, a.will.overWho >= 0 && m.trait[PRIDE] < m.trait[DECEIT] + 0.1f ? W_::NotMyFault : W_::Sour, 0.35f, fx)) return;
    y.excuse = 150, excused_++;
    a.wear = Mien::Smug, a.wearT = 1.6f;
    m.emo[SHAME] *= 0.6f, m.emo[SADNESS] *= 0.75f, m.add(SWAGGER, 0.08f);
}

// Always the same place, and woe betide whoever sits there (550).
void Stage::corner_(Actor& a, float dt, Fx& fx) {
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    const vec3 f = foot(a);
    const bool rests = !a.will.busy || Will::idle(a.will.now.deed) || a.will.now.deed == D_REST;
    if (y.seatSite != site) { if (rests && !rooted(a)) y.seat = f, y.seatSite = uint8_t(site), y.settled = 1, y.seatT = 0; return; }
    const bool there = flat(f - y.seat) < 0.04f && std::fabs(f.y - y.seat.y) < 0.03f;
    if (there) {
        if (y.seatT > 20) y.settled = uint8_t(std::min(int(y.settled) + 1, 200)), m.ease(1.5f);        // back again
        y.seatT = 0, m.need[N_REST] = std::max(0.f, m.need[N_REST] - 0.01f * dt);
        return;
    }
    y.seatT += dt;
    if (y.settled < 2 && rests && y.seatT > 90) { y.seat = f, y.settled = 1, y.seatT = 0; return; }     // it has not found it yet
    if (y.settled < 2 || y.seatSay > 0 || a.talking >= 0 || !hasFloor(a, 1)) return;
    if (flat(f - y.seat) < 0.11f) for (auto& o : actors)
        if (o.get() != &a && !o->e.dead && !o->hidden && !o->held && flat(foot(*o) - y.seat) < 0.035f && a.regards(o->e.id) && bond(a, o->e.id) < 0.65f) {
            a.wear = Mien::Annoyed, a.wearT = 2, m.vexed(o->e.id, 0.10f + 0.10f * m.trait[TEMPER]);
            if (saying(a, Move::Ways, W_::Spot, 0.5f, fx, o->e.id)) {
                y.seatSay = 60, claimed_++;
                // a kind one, or a weaker one, makes room for it
                const Relation* r = o->e.mind.knows(a.e.id);
                if (!rooted(*o) && o->e.mind.trait[POLITE] + 0.6f * (r ? r->like : 0.f) + 0.5f * (might(a) - might(*o)) > 0.45f) queue(*o, D_GO, -1, -1, true, aside(*o, y.seat), 0.03f);
            }
            return;
        }
    if (y.seatT > 45 && flat(f - y.seat) > 0.08f && rests) { if (saying(a, Move::Ways, W_::Unsettled, 0.25f, fx)) y.seatSay = 240, a.wear = Mien::Uneasy, a.wearT = 2, m.add(INTEREST, -0.02f), unsettled_++; }
}

// Angry with one it dares not touch, it snaps at another who has done nothing. Words and a turned back, never a blow; and later it knows (551).
void Stage::vents(Actor& a, Actor* near, bool free, Fx& fx) {
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    if (y.ventOn >= 0) {
        y.ventT += y.think;
        Actor* o = find(y.ventOn);
        if (!o || o->e.dead || y.ventT > 260) { y.ventOn = -1; return; }
        if (y.ventT < 18 || m.emo[ANGER] > 0.22f) return;
        if (flat(foot(*o) - foot(a)) > 0.11f) { if (y.ventT > 40 && !a.will.busy && !rooted(a) && a.regards(o->e.id)) queue(a, D_GO, o->e.id, -1, false, foot(*o), 0.05f); return; }
        if (!free || !saying(a, Move::Ways, W_::VentRue, 0.35f, fx, o->e.id)) return;
        a.wear = Mien::Bashful, a.wearT = 2.4f, rued_++;
        Relation& r = o->e.mind.relation(a.e.id);
        r.like = std::min(1.f, r.like + 0.05f * o->e.mind.trait[EMPATHY] + 0.02f), o->e.mind.emo[DISTRESS] *= 0.7f, m.ease(2);
        y.ventOn = -1;
        return;
    }
    if (a.will.has(Mark::Vents) <= STRONG || y.ventWait > 0 || !near || !free || a.heart.feel != Feel::Angry || a.heart.power < 0.3f) return;
    if (a.heart.about == near->e.id || near->e.id == a.foe) return;                             // that one it means
    const Actor* cause = a.heart.about >= 0 ? find(a.heart.about) : nullptr;
    if (cause && might(*cause) < 0.95f * might(a) && a.regards(cause->e.id)) return;            // it can have it out with him himself
    if (might(*near) > 1.35f * might(a)) return;                                                // ... nor does it snap at just anybody
    if (!saying(a, Move::Ways, W_::Vent, 0.6f, fx, near->e.id)) return;
    y.ventOn = near->e.id, y.ventT = 0, y.ventWait = 200, vented_++;
    a.wear = Mien::Glare, a.wearT = 1.8f;
    if (a.e.hands()) act(a, Act::ShooAway, shoulder(*near), 1.0f, 1.2f);
    m.emo[ANGER] *= 0.72f;
    Relation& r = near->e.mind.relation(a.e.id);
    r.like = std::max(-1.f, r.like - 0.05f), near->e.mind.add(DISTRESS, 0.10f * (0.5f + near->e.mind.trait[TOUCHY]));
}

// Does he lose his temper over a trifle? As long as it does not trust him it finds that out by itself (552).
void Stage::tests(Actor& a, bool free, Fx& fx) {
    Ways& y = a.ways;
    const Mind& m = a.e.mind;
    if (y.test > 0 || y.testWait > 0 || !free || !hand_.there || m.trust > 0.25f || m.trust < -0.75f || length(hand_.p - shoulder(a)) > 0.3f || hand_.holding || hand_.tool == 1 || hand_.tool == 3) return;
    vec3 out = hand_.p - shoulder(a);
    out.y = 0, out = len2(out) > 1e-8f ? normalize(out) : vec3{0, 0, 1};
    if (a.item >= 0) dropItem(a, out * 0.18f + vec3{0, 0.12f, 0});
    else if (a.purse.x + a.purse.y > 0.06f) {
        // no toy in its hands: then a few crumbs
        const bool black = a.purse.y > 0.04f;
        float& p = black ? a.purse.y : a.purse.x;
        const float ml = std::min(p, 0.05f);
        p -= ml;
        Crumbs k;
        k.p = foot(a) + out * 0.03f, k.ml = ml, k.black = black;
        crumbs.push_back(k);
        fx.play(Snd::Crunch, k.p, 0.15f, 1.6f);
    } else return;
    y.test = 7, y.testTrust = m.trust, y.testWait = 240, tested_++;
    a.wear = Mien::Innocent, a.wearT = 1.6f, a.regard = hand_.p, a.regardT = 5;
    saying(a, Move::Ways, W_::Slipped, 0.35f, fx);
}
void Stage::testing(Actor& a, float dt, Fx& fx) {
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    const bool struck = a.held || a.agony.byHand > 0 || harm_ > 0.9f || m.trust < y.testTrust - 0.04f;
    y.test -= dt;
    if (!struck && y.test > 0) { if (hand_.there) a.regard = hand_.p, a.regardT = std::max(a.regardT, 0.4f); return; }
    y.test = 0, y.tests = uint8_t(std::min(y.tests + 1, 250));
    if (struck) {
        m.trust = std::max(-1.f, m.trust - 0.04f), m.belief[B_HAND_CRUEL] = sat(m.belief[B_HAND_CRUEL] + 0.06f), a.wear = Mien::Resigned, a.wearT = 2, y.testWait = 900, failed_test_++;
        saying(a, Move::Ways, W_::KnewIt, 0.4f, fx);
    } else {
        m.trust = std::min(1.f, m.trust + 0.05f), m.belief[B_HAND_KIND] = sat(m.belief[B_HAND_KIND] + 0.05f), a.wear = Mien::Curious, a.wearT = 2;
        saying(a, Move::Ways, W_::StillKind, 0.35f, fx);
    }
}

// What is said of it, and of its friends (553).
void Stage::rumoured(Actor& hearer, int of, int by, int news) {
    if (news > says::News::Armed || by == of || by < 0) return;                                  // only what is bad for one's name
    if (hearer.e.id == of) {
        Ways::Smear& s = hearer.ways.smear;
        s.state = 3, s.what = uint8_t(news), s.by = by, s.t = 0, s.denied = 0, smeared_++;
    } else if (const Relation* r = hearer.e.mind.knows(of); r && r->like > 0.25f && hearer.ways.bears.of < 0) hearer.ways.bears = {of, by, 0};
}
void Stage::renown(Actor& a, Actor& o, Fx& fx) {
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    // its friend ought to know
    if (y.bears.of >= 0) {
        if (y.bears.t > 600) y.bears = {};
        else if (y.bears.of == o.e.id) {
            if (!saying(a, Move::Ways, W_::Slander, 0.35f, fx, o.e.id)) return;
            Ways::Smear& s = o.ways.smear;
            if (s.state < 2) s = {uint8_t(m.why.due(0.5f + 0.4f * m.trait[TALKATIVE]) ? 3 : 1), 0, 0, y.bears.by, 0};
            y.bears = {}, passedOn_++;
            return;
        }
    }
    Ways::Smear& s = y.smear;
    if (!s.state) return;
    if (s.t > 900) { s = {}; return; }
    if (a.will.has(Mark::Fame) <= STRONG || s.t < 4) return;
    // whoever has heard it is told that it is not so; and asked who said it
    const bool knows = std::any_of(o.ken.begin(), o.ken.end(), [&](const Ken& k) { return k.kind == Ken::Deed && k.id == a.e.id && k.what <= says::News::Armed && !k.saw; });
    if (s.by == o.e.id && s.state == 3) { if (Relation& r = m.relation(o.e.id); r.ire < 0.4f) m.vexed(o.e.id, 0.25f); return; }
    if (knows && s.denied < 4) {
        if (!saying(a, Move::Ways, W_::NotTrue, 0.45f, fx, o.e.id)) return;
        s.denied++, s.t = 5, denied_++;
        a.wear = Mien::Indignant, a.wearT = 1.6f;
        const Relation* r = o.e.mind.knows(a.e.id);
        if (o.e.mind.trait[TRUSTING] + 0.8f * (r ? r->like : 0.f) > 0.45f) std::erase_if(o.ken, [&](const Ken& k) { return k.kind == Ken::Deed && k.id == a.e.id && k.what <= says::News::Armed && !k.saw; });
    } else if (s.state == 1) {
        if (!saying(a, Move::Ways, W_::WhoSaid, 0.5f, fx, o.e.id)) return;
        s.state = 2, a.wear = Mien::Wary, a.wearT = 1.8f, askedWho_++;
    } else if (s.state == 2 && s.t > 25 && std::any_of(o.ken.begin(), o.ken.end(), [&](const Ken& k) { return k.kind == Ken::Deed && k.id == a.e.id && k.from == s.by; })) s.state = 3, s.t = 5;      // that one has had it from him as well
}

// What only the two of them say and do; and the one who is left goes on with it (549).
void Stage::customs(Actor& a, Actor& o, Fx& fx) {
    if (a.will.has(Mark::Habits) <= STRONG && o.will.has(Mark::Habits) <= STRONG) return;
    const float tie = std::min(bond(a, o.e.id), bond(o, a.e.id));
    Ways::Custom* c = customWith(a, o.e.id);
    if (!c) {
        if (tie < 0.35f || a.ways.customs.size() >= 4 || o.ways.customs.size() >= 4) return;
        // out of what the two of them are; the same pair always comes to the same
        const uint32_t k = uint32_t(std::min(a.e.id, o.e.id)) * 0x9E3779B1u ^ uint32_t(std::max(a.e.id, o.e.id)) * 0x85EBCA6Bu;
        for (auto [x, z] : {std::pair{&a, &o}, std::pair{&o, &a}}) if (!customWith(*x, z->e.id)) x->ways.customs.push_back({z->e.id, uint8_t((k >> 8) % 12), uint8_t((k >> 16) % 4), 0.22f, lived_ - 45});
        return;
    }
    if (lived_ - c->at < 70) { if (!a.regards(o.e.id)) return; c->grown = std::min(1.f, c->grown + 0.002f); return; }
    Ways::Custom* d = customWith(o, a.e.id);
    if (!d) { o.ways.customs.push_back({a.e.id, c->word, c->hand, c->grown, lived_}); return; }
    c->grown = std::min(1.f, c->grown + 0.12f + 0.2f * tie), d->grown = c->grown;
    if (c->grown < 0.3f || !saying(a, Move::Pet, c->word, 0.45f, fx, o.e.id)) { c->at = d->at = lived_ - 40; return; }
    c->at = d->at = lived_, greeted_++;
    static constexpr Act HANDS[] = {Act::HighFive, Act::HoldHand, Act::FistPump, Act::Salute};
    for (auto [x, z] : {std::pair{&a, &o}, std::pair{&o, &a}}) {
        if (x->e.hands()) x->order = {HANDS[c->hand], shoulder(*z), 1.1f, 1.4f, {}, false};
        x->wear = Mien::Beam, x->wearT = 1.6f, x->regard = eyesOf(*z), x->regardT = 1.8f, x->e.mind.add(JOY, 0.08f), x->e.mind.emo[LONELY] *= 0.8f;
    }
    closer(a, o, 0.01f);
    replies_.push_back({0.9f, o.e.id, a.e.id, {Move::Pet, c->word}, 3, 0});
}

// Left alone in the worst moment, and dead since: that place, and that day, stay with it (555).
void Stage::forsook(Actor& a, const Actor& dead) {
    if (a.e.mind.trait[EMPATHY] < 0.25f || a.ways.regrets.size() >= 6) return;
    const Relation* r = a.e.mind.knows(dead.e.id);
    if (!r || r->like + r->bond < 0.2f) return;
    const auto away = [](Deed d) { return d == D_FLEE || d == D_HIDE || d == D_RETREAT || d == D_BOLT || d == D_KEEPOFF; };
    if (!(a.will.busy && away(a.will.now.deed)) && !(a.will.gap < 25 && away(a.will.over)) && a.fled < 0) return;
    a.ways.regrets.push_back({dead.e.id, uint8_t(site), false, foot(dead), now(), sat((0.4f + 0.5f * r->bond + 0.3f * std::max(r->like, 0.f)) * (0.5f + 0.7f * a.will.has(Mark::Regrets)))});
    a.e.mind.add(SHAME, 0.3f), a.guilt = std::max(a.guilt, 0.7f), regretted_++;
}
void Stage::regretful(Actor& a, Actor* near, bool free, Fx& fx) {
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    for (Ways::Regret& r : y.regrets) {
        if (r.site == site && flat(foot(a) - r.at) < 0.07f && std::fabs(foot(a).y - r.at.y) < 0.05f) {
            m.add(SHAME, 0.03f * r.weight), m.add(SADNESS, 0.03f * r.weight);
            if (a.heart.held > 1.5f && a.wearT <= 0) a.wear = Mien::Forlorn, a.wearT = 1.5f;
        }
        // it takes half a life until it can speak of it
        const float years = float(now() - std::min(r.born, now())) / 1000;
        if (r.told || !free || !near || !(a.e.old() || years > 0.35f * a.e.life) || bond(a, near->e.id) < 0.25f || a.will.busy) continue;
        if (!saying(a, Move::Ways, W_::LeftBehind, 0.3f, fx, near->e.id)) continue;
        r.told = true, r.weight *= 0.6f, confessed_++;
        a.wear = Mien::Sad, a.wearT = 3, m.ease(8), closer(a, *near, 0.06f);
    }
    // the word that nobody answers any more
    for (Ways::Custom& c : y.customs) {
        if (!free || near || lived_ - c.at < 260 || c.grown < 0.4f) continue;
        const bool gone = a.loss.who == c.with || std::any_of(a.tidings.begin(), a.tidings.end(), [&](const life::Tiding& t) { return t.about == c.with && (t.what == says::Tide::Died || t.what == says::Tide::HKilled); });
        if (!gone || a.will.busy) continue;
        if (!saying(a, Move::Pet, c.word, 0.25f, fx)) continue;
        c.at = lived_, alone_++;
        a.wear = Mien::Forlorn, a.wearT = 3.5f, m.add(LONELY, 0.10f), m.add(SADNESS, 0.08f);
    }
}

// Nothing is said, and nothing has to be (556).
void Stage::sitsWith(Actor& a, float dt) {
    Ways& y = a.ways;
    Mind& m = a.e.mind;
    Actor* o = find(y.with);
    y.silence -= dt;
    if (!o || o->e.dead || !atEase(a) || a.talking >= 0 || flat(foot(*o) - foot(a)) > 0.11f || o->ways.silence <= 0) { y.silence = 0; return; }
    a.think = std::max(a.think, 0.4f), a.mute = std::max(a.mute, 1.f);
    if (a.order.left <= 0.1f && a.e.hands()) act(a, Act::HandsLap, foot(a), 0.6f, 4);
    if (a.wearT <= 0.1f) a.wear = Mien::Calm, a.wearT = 1;
    // both look the same way
    if (a.regardT < 0.3f) a.regard = shoulder(a.e.id < o->e.id ? a : *o) + exitDir * 0.3f + vec3{0, 0.02f, 0}, a.regardT = 2;
    m.stress = std::max(0.f, m.stress - 0.02f * dt), m.emo[LONELY] *= std::exp(-dt / 20), m.need[N_COMPANY] = std::max(0.f, m.need[N_COMPANY] - 0.012f * dt);
    if (y.silence <= 0) closer(a, *o, 0.02f);
}

// How long it takes before it answers: bad news, an insult and a lie of its own want a moment; pain, danger and fright do not (548).
float Stage::lull(const Actor& a, const Line& heard) const {
    const Mind& m = a.e.mind;
    if (a.heart.feel == Feel::Pain || m.emo[PANIC] > 0.2f || m.emo[FEAR] > 0.6f || a.perilT > 0 || m.painTotal() > 0.4f) return 0;
    const says::Word* w = word(heard.move, heard.arg);
    const char tone = w ? w->tone : toneOf(heard);
    float x = tone == 's' ? 0.75f : tone == 'd' ? 0.55f : 0;
    if (heard.move == Move::Scorn || heard.move == Move::Quar) x = std::max(x, 0.6f);
    if (m.trait[DECEIT] > 0.55f && asks(heard)) x = std::max(x, 0.45f * m.trait[DECEIT]);          // it makes something up
    return x * (1.25f - 0.6f * m.trait[IMPULSE]) * (0.7f + 0.6f * m.trait[TOUCHY]);
}
