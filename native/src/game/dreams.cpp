// What each of them lives for (REQUIREMENTS 528-530, 533, 536, 539, 540, 559, 590).
//
// A wish is born of what has happened to it, and of nothing else: here the traces of its life are gone over, one after the other, and what
// moved it is turned into something to want. What is so already it judges by what it has seen, heard or been told; from there the plan is made
// backwards (sim/wish.h). The step that is due only makes the matching deed more tempting: hunger, pain and fear still have their say, and
// whatever it does it does with the same deeds as everybody else. In the night after a day that shook it, one conclusion is drawn.
#include <algorithm>

#include "game/game.h"
#include "game/rules.h"

using namespace mind;
using namespace will;

namespace {
constexpr float DEEP = 0.55f;      // Mark::Dreams from here on: one that can carry a big wish
struct Seed { Dream what = Dream::None; float force = 0; };
float drawn(const Mind& m, Dream d) {                    // how much of this kind of wish is in its nature, 0..1
    auto T = [&](Trait t) { return m.trait[t]; };
    switch (d) {
        case Dream::Friend: return 0.50f * T(SOCIAL) + 0.25f * T(LOYAL) + 0.25f * T(TRUSTING);
        case Dream::Repay: return 0.45f * T(LOYAL) + 0.30f * T(EMPATHY) + 0.25f * T(PRIDE);
        case Dream::Guard: return 0.50f * T(EMPATHY) + 0.50f * T(LOYAL);
        case Dream::Rescue: return 0.35f * T(EMPATHY) + 0.40f * T(LOYAL) + 0.35f * T(BRAVADO) - 0.15f * T(COWARD);
        case Dream::Find: return 0.60f * T(LOYAL) + 0.30f * T(SOCIAL);
        case Dream::Remember: return 0.45f * T(LOYAL) + 0.25f * T(TEARFUL) + 0.30f * T(EMPATHY);
        case Dream::Amends: return 0.60f * T(EMPATHY) + 0.25f * T(POLITE) + 0.10f * T(SHAMEFUL) - 0.15f * T(PRIDE);
        case Dream::Even: return 0.60f * T(GRUDGE) + 0.25f * T(TEMPER) + 0.20f * T(PRIDE) - 0.20f * T(EMPATHY) - 0.25f * T(COWARD);
        case Dream::Respect: return 0.40f * T(PRIDE) + 0.35f * T(VAIN) + 0.20f * T(DOMINANT);
        case Dream::Lead: return 0.65f * T(DOMINANT) + 0.20f * T(BRAVADO) + 0.10f * T(SOCIAL);
        case Dream::Place: return 0.40f * T(TOUCHY) + 0.25f * T(GREED) + 0.25f * T(STUBBORN);
        case Dream::Store: return 0.50f * T(GREED) + 0.25f * T(CLEVER) + 0.20f * T(PATIENT);
        case Dream::Strong: return 0.35f * T(PRIDE) + 0.35f * T(VIGOUR) + 0.25f * T(STUBBORN);
        case Dream::Healthy: return 0.40f + 0.30f * T(COWARD) + 0.15f * T(PAINFUL);
        case Dream::Out: return 0.40f * T(CLAUSTRO) + 0.30f * T(STUBBORN) + 0.30f * T(CURIOUS);
        case Dream::See: return 0.75f * T(CURIOUS) + 0.20f * T(OPTIMIST);
        case Dream::Box: return 0.45f * T(DUTIFUL) + 0.30f * T(OPTIMIST) + 0.20f * T(VAIN);
        case Dream::Human: return 0.50f * T(TRUSTING) + 0.25f * T(SOCIAL) + 0.20f * T(OPTIMIST);
        case Dream::Have: return 0.50f * T(GREED) + 0.30f * T(OBSESSIVE) + 0.15f * T(JEALOUS);
        case Dream::Peace: return 0.35f * T(PATIENT) + 0.30f * T(EMPATHY) + 0.30f * T(POLITE);
        case Dream::Clean: return 0.70f * T(CLEAN) + 0.20f * T(OBSESSIVE);
        default: return 0;
    }
}
bool against(Dream a, Dream b) {                         // one cannot want both of the same one
    auto kind = [](Dream d) { return d == Dream::Friend || d == Dream::Repay || d == Dream::Guard || d == Dream::Rescue || d == Dream::Amends || d == Dream::Human; };
    return (a == Dream::Even && kind(b)) || (b == Dream::Even && kind(a));
}
bool byHand(Stim s) {                                    // that was the human
    switch (s) {
        case S_STROKE: case S_GIFT: case S_NURSED: case S_HUSHED: case S_WIPED: case S_RELEASED: case S_SLEEVE_ON: case S_PART_RETURNED: case S_PROMISE: case S_PASSED: case S_COMFORTED: case S_LIFT_ACCEPT: case S_HOME:
        case S_CUT: case S_TEAR: case S_THROWN: case S_SQUEEZE: case S_KNIFE_CUT: case S_SLEEVE_OFF: case S_STRETCH: case S_PINNED: case S_SHAKE: case S_GIFT_TAKEN: case S_POKE: case S_GRAB: case S_LIFT: case S_POCKETED: case S_LIFT_REJECT: case S_NOT_CHOSEN: case S_PART_BINNED: return true;
        default: return false;
    }
}
bool about(Dream d) { return d >= Dream::Friend && d <= Dream::Even; }
life::Goal goalOf(Dream d) {
    using G = life::Goal;
    switch (d) {
        case Dream::Friend: case Dream::Find: case Dream::Guard: return G::Friends;
        case Dream::Box: return G::Box;
        case Dream::See: case Dream::Out: return G::Travel;
        case Dream::Human: return G::Human;
        case Dream::Healthy: case Dream::Clean: return G::Health;
        case Dream::Lead: case Dream::Respect: return G::Role;
        case Dream::Peace: return G::Ease;
        default: return G::Count;
    }
}
}  // namespace

// What a wish of its own does to the order in which things count where it lives: next to nothing, unless it is a big one (559).
void Stage::dreamAims(Actor& a) const {
    for (const Yearning& w : a.will.wishes) {
        const life::Goal g = w.alive() ? goalOf(w.what) : life::Goal::Count;
        if (g == life::Goal::Count) continue;
        float& p = a.aims.pull[size_t(g)];
        p = std::max(p, w.big ? 1.05f * w.power : 0.5f * w.power);
    }
}

// ------------------------------------------------------------------------------------------------ what it knows
// What is so already, as far as it can tell: by what it has seen of the other, what it has been told, and its own body.
uint32_t Stage::grasps(const Actor& a, const Yearning& w) const {
    const Mind& m = a.e.mind;
    uint32_t f = w.got;
    auto set = [&](Fact k, bool so) { if (so) f |= flag(k); };
    if (w.who >= 0) {
        const Relation* r = m.knows(w.who);
        const Glimpse* g = a.regards(w.who);
        vec3 at;
        const bool saw = g && lived_ - g->at < 90;
        set(F_FOUND, saw || findFor(a, says::AskWhere::Them, w.who, at));
        if (r) {
            set(F_MET, r->known > 0.10f || r->named);
            set(F_LIKED, r->bond > 0.15f || (r->like > 0.25f && r->known > 0.25f && r->helped >= r->hurt));
            set(F_CLOSE, r->bond > 0.50f && r->like > 0.4f);
            set(F_SAID, r->sorry || (r->rue < 0.05f && r->harm < 0.02f)), set(F_FORGIVEN, r->eased || (r->rue < 0.05f && r->tHarm > 900));
            set(F_REPAID, r->help > 0.7f * r->helped && r->tHelp < r->tHelped);
            set(F_EVEN, r->harm > 0.6f * r->hurt && r->tHarm < r->tHurt);
        }
        if (saw) {
            set(F_CALM, g->angry < 0.35f && g->doing != Glimpse::Attacks);
            set(F_WELL, g->wound < 0.15f && g->hurt < 0.25f && g->sad < 0.35f && g->afraid < 0.35f && !g->still);
            set(F_FREE, !g->tied && g->at > lived_ - 12);
        } else set(F_CALM, true);
    } else {
        set(F_FOUND, true), set(F_CALM, true);
    }
    // ---- itself
    float ground = a.turf.on ? a.turf.had : 0;
    set(F_ARMED, a.item >= 0 && [&] { const Thing* t = const_cast<Stage*>(this)->thing(a.item); return t && (t->kind == Thing::Needle || t->kind == Thing::Blade || t->kind == Thing::Gun); }());
    int mates = 0;
    if (a.gang >= 0) for (const Glimpse& g : a.regard_) if (g.who >= 0 && !g.dead && g.fresh(lived_)) if (const Actor* k = find(g.who); k && k->gang == a.gang) mates++;
    set(F_BACKED, mates >= 2);
    set(F_FIT, m.painTotal() < 0.22f && a.e.blood > 0.82f && a.e.bleeding() < 0.04f && m.phys[FATIGUE] < 0.65f && m.starved() < 0.25f && a.e.sick() < 0.3f);
    set(F_FED, m.need[N_FOOD] < 0.30f), set(F_GOODS, a.purse.x + a.purse.y > 0.02f), set(F_STORE, ground > 0.6f), set(F_PLACE, a.turf.on);
    set(F_LORE, a.lore != 0), set(F_TOOL, a.putty > 0 || a.leads > 0);
    set(F_NAME, a.merit > 0.55f || a.crewRank >= 2), set(F_RANK, a.crewRank >= 3 || a.gang == a.e.id);
    set(F_OUT, a.tour.away() || (site == HOME && a.freeT > 4 && a.penT <= 0));
    set(F_TRUST, m.trust > 0.45f), set(F_CLEAN, a.e.dirt < 0.10f && m.squalor < 25);
    set(F_BOXED, a.place == AT_BOX || a.passed);
    if (w.what == Dream::See) for (const life::Known& k : a.atlas.all) if (int(k.spot) == w.thing && k.at >= w.born) f |= flag(F_THERE);
    if (w.what == Dream::Have) for (const Thing& t : things) if (int(t.kind) == w.thing && (t.holder == a.e.id || t.owner == a.e.id)) f |= flag(F_HAS);
    if (w.what == Dream::Healthy || w.what == Dream::Strong) { if (a.e.damage() > 0.35f) f &= ~flag(F_FIT); }
    return f;
}

// ------------------------------------------------------------------------------------------------ where a wish comes from
// What has just happened to it, or before its eyes, or what it was told: is there something in it that it could want from now on?
void Stage::kindle(Actor& a, const Trace& t) {
    if (t.weight < 26) return;
    const Mind& m = a.e.mind;
    const float v = float(t.valence) / 100, deep = float(t.weight) / 255 * std::fabs(v) * (t.src == Trace::Own ? 1.f : t.src == Trace::Saw ? 0.8f : 0.55f);
    if (deep < 0.03f) return;
    const int by = t.who == a.e.id ? -1 : t.who, to = t.whom == a.e.id ? -1 : t.whom;
    const Relation* r = by >= 0 ? m.knows(by) : nullptr;
    const Relation* h = to >= 0 ? m.knows(to) : nullptr;
    const float dear = h ? sat(0.5f * std::max(h->like, 0.f) + 0.8f * h->bond) : 0;
    // many small things from the same one weigh as much as a big one: what it has had from him, good and bad, all its life
    const Regard* all = by >= 0 ? m.annals.of(by) : nullptr;
    const float sum = all ? 0.35f * std::min(v > 0 ? all->good : all->bad, 1.2f) * (0.5f + 0.5f * (v > 0 ? all->good : all->bad) / (all->good + all->bad + 0.01f)) : 0;
    auto up = [&](Dream d, int who, float k, int thing = -1) { conceive(a, d, who, thing, (deep + (who == by ? sum : 0.7f * sum)) * k, &t); };
    const Stim s = Stim(t.what);
    const bool own = t.src == Trace::Own;
    if (own && v < 0) {
        if (by >= 0) {
            const bool blow = s == S_PUNCHED || s == S_STABBED || s == S_SHOT || s == S_PUSHED || s == S_HUMILIATED || s == S_ROBBED || s == S_BURGLED || s == S_BETRAYED || s == S_TRAPPED || s == S_SLEEVE_OFF || s == S_SLEEVE_TUG || s == S_MIKAN_LOST;
            if (blow || s == S_MOCKED || s == S_ACCUSED) up(Dream::Even, by, (blow ? 1.f : 0.6f) * (r ? 1 + 0.5f * r->ire - 0.6f * r->bond : 1.f));
            if (s == S_MOCKED || s == S_HUMILIATED || s == S_ACCUSED) up(Dream::Respect, -1, 0.8f);
            if (s == S_PUNCHED || s == S_STABBED || s == S_ROBBED || s == S_TRAPPED) up(Dream::Strong, -1, 0.75f), up(Dream::Place, -1, 0.25f + 0.65f * m.trait[COWARD]);
            if (s == S_ROBBED || s == S_BURGLED || s == S_MIKAN_LOST) up(Dream::Store, -1, 0.9f);
            if (s == S_TRESPASS || s == S_ROOM_LOST) up(Dream::Place, -1, 1.f);
        } else {
            const bool him = s == S_CUT || s == S_TEAR || s == S_THROWN || s == S_SQUEEZE || s == S_KNIFE_CUT || s == S_SLEEVE_OFF || s == S_STRETCH || s == S_PINNED || s == S_SHOT || s == S_SHAKE || s == S_BURN || s == S_GIFT_TAKEN || s == S_JUDGED;
            if (him) up(Dream::Even, -1, 0.75f * (0.6f + 0.8f * m.trait[BRAVADO])), up(Dream::Out, -1, 0.8f);
            if (s == S_PART_LOST || s == S_EYE_LOST || s == S_SICK || s == S_FEVER || s == S_VIRUS) up(Dream::Healthy, -1, 1.f);
            if (s == S_NOT_CHOSEN || s == S_LIFT_REJECT || s == S_UNSOLD) up(Dream::Box, -1, 1.f), up(Dream::Respect, -1, 0.5f);
            if (s == S_CHUTE_DROP || s == S_PIT_ARRIVE || s == S_POCKETED || s == S_TRAPPED || s == S_COVERED || s == S_BLACKOUT) up(Dream::Out, -1, 1.f);
            if (s == S_GIFT_TAKEN) up(Dream::Have, -1, 0.8f, int(Thing::Ball));
            if (s == S_BALE_LOST || s == S_ROOM_LOST) up(Dream::Place, -1, 1.f);
            if (s == S_ATE_SELF || s == S_ATE_JUNK) up(Dream::Store, -1, 1.f);
            if (s == S_DIRT || s == S_MOULD || s == S_BLOOD_ON_ME) up(Dream::Clean, -1, 0.8f);
            if (s == S_ALONE) up(Dream::Friend, -2, 0.8f);
        }
    } else if (own && v > 0) {
        if (by >= 0) {
            const bool big = s == S_HELPED || s == S_RESCUED || s == S_NURSED || s == S_DRESSED_WOUND || s == S_KEEPSAKE || s == S_WARNED || s == S_PAID;
            const bool warm = big || s == S_COMFORTED || s == S_CONSOLED || s == S_HUGGED || s == S_HUSHED || s == S_PLAYED || s == S_FORGIVEN;
            if (big) up(Dream::Repay, by, 1.1f);
            if ((warm || s == S_TALKED || s == S_COMPANY) && !(r && r->bond > 0.55f)) up(Dream::Friend, by, warm ? 0.8f : 0.5f);
        } else {
            if (s == S_STROKE || s == S_GIFT || s == S_NURSED || s == S_HUSHED || s == S_WIPED || s == S_RELEASED || s == S_SLEEVE_ON || s == S_PART_RETURNED) up(Dream::Human, -1, 0.9f);
            if (s == S_PROMISE || s == S_SHIP_HINT || s == S_PASSED) up(Dream::Box, -1, 1.f);
            if (s == S_WON_FIGHT || s == S_RALLIED) up(Dream::Lead, -1, 0.9f);
            if (s == S_ROOM_GOT || s == S_NEST || s == S_BALE_GOT) up(Dream::Place, -1, 0.6f);
            if (s == S_ESCAPED) up(Dream::See, -1, 0.9f, -1);
        }
    } else {
        if (to >= 0 && (s == S_FRIEND_DEAD || s == S_SEE_DEATH || s == S_SEE_CORPSE)) {
            if (dear > 0.2f) up(Dream::Remember, to, 1.4f * dear);
            if (dear > 0.2f && by >= 0) up(Dream::Even, by, 1.2f * dear);
            if (dear > 0.35f && by < 0 && m.trait[BRAVADO] + m.trait[GRUDGE] > 1.1f) up(Dream::Even, -1, 0.8f * dear);
        } else if (to >= 0 && dear > 0.15f && (s == S_FRIEND_DYING || s == S_SEE_TORN || s == S_SEE_CUT || s == S_SEE_BLOOD || s == S_SEE_NAKED || s == S_SCREAM)) up(Dream::Guard, to, 1.5f * dear);
        else if (to >= 0 && dear > 0.15f && (s == S_SEE_THROWN || s == S_PINNED || s == S_PARTED)) up(Dream::Rescue, to, 1.4f * dear), up(Dream::Find, to, 1.1f * dear);
        if (s == S_SEE_CHOSEN || s == S_SEE_PROMISE) up(Dream::Box, -1, 1.f);
        if (s == S_SEE_FIGHT) up(Dream::Peace, -1, 0.7f);
        if (s == S_SEE_DEATH || s == S_SCISSORS_SEEN || s == S_SEE_CUT) up(Dream::Out, -1, 0.5f), up(Dream::Healthy, -1, 0.3f);
    }
}
// A wish: it is there already and grows; or it is a new one, and something has to make room for it; or it goes against another one.
void Stage::conceive(Actor& a, Dream d, int who, int thing, float force, const Trace* why) {
    Will& w = a.will;
    const Mind& m = a.e.mind;
    if (who == -2) {                                     // somebody, anybody: whom does it like best of those it hardly knows?
        float top = -0.1f;
        for (const Relation& r : m.relations) if (r.bond < 0.4f && r.like > top && r.fear < 0.3f && a.regards(r.id)) top = r.like, who = r.id;
        if (who < 0) return;
    }
    if (who == a.e.id || (about(d) && who < 0 && d != Dream::Even)) return;
    if (d == Dream::See && thing < 0) {                  // something it has been told of and has never seen, or where it was well
        for (const life::Tiding& t : a.tidings) if (t.spot >= int8_t(life::Spot::Road) && t.about != a.e.id) { bool been = false; for (const life::Known& k : a.atlas.all) been |= int(k.spot) == t.spot; if (!been) thing = t.spot; }
        if (thing < 0) if (const life::Known* k = a.atlas.best(site, true)) thing = int(k->spot);
        if (thing < 0) return;
    }
    const float mine = force * (0.35f + 1.3f * std::max(drawn(m, d), 0.f)) * (0.70f + 0.75f * w.has(Mark::Dreams));
    for (Yearning& x : w.wishes) if (x.same(d, who, thing)) {
        if (x.state == Yearning::GivenUp || x.state == Yearning::Turned) { if (mine < 0.25f) return; x.state = Yearning::Alive, x.fails = 0, x.plan = {}, x.got = 0; }
        if (x.state == Yearning::Fulfilled) { if (m.now() - x.last < 400) return; x.state = Yearning::Alive, x.got = 0, x.plan = {}, x.power *= 0.5f; }
        x.power = sat(x.power + 0.55f * mine * (1 - x.power));
        if (why && why->weight * std::abs(why->valence) > x.why.weight * std::abs(x.why.valence)) x.why = *why;
        // one that has grown strong enough in somebody who dreams stays with it for good
        greatens(a, x);
        return;
    }
    // most of what happens leaves nothing behind that one would live for; in some hardly anything does
    if (mine < 0.10f + 0.06f * (1 - w.has(Mark::Dreams))) return;
    Yearning* slot = nullptr;
    for (Yearning& x : w.wishes) if (x.alive() && x.who == who && against(x.what, d)) {
        dreams_.clash++;
        if (x.power * (x.big ? 1.6f : 1.f) > mine) return;                    // the older one is the stronger one
        x.state = Yearning::Turned, slot = &x;                                    // and here it has turned into its opposite
    }
    if (!slot) for (Yearning& x : w.wishes) if (!x.alive() && (!slot || x.last < slot->last)) slot = &x;
    if (!slot) {
        for (Yearning& x : w.wishes) if (!x.big && (!slot || x.power < slot->power)) slot = &x;
        if (!slot || slot->power > mine) return;
    }
    *slot = Yearning{};
    slot->what = d, slot->who = who, slot->thing = thing, slot->power = sat(mine), slot->born = slot->last = m.now();
    if (why) slot->why = *why, slot->place = why->place;
    dreams_.born++, dreams_.of[size_t(d)]++;
    greatens(a, *slot);
}
// One that is strong enough, out of something that weighs enough, in somebody who dreams, stays with it for good: one at most.
void Stage::greatens(Actor& a, Yearning& x) {
    if (x.big || x.power < 0.62f || a.will.has(Mark::Dreams) < DEEP || x.why.weight < 100) return;
    for (const Yearning& y : a.will.wishes) if (y.alive() && y.big) return;
    x.big = true, dreams_.big++;
}

// ------------------------------------------------------------------------------------------------ what it means to do about it
// What each way would cost it: what it thinks of doing such a thing, how that went before, how sure it is.
static float yen(const Will& a, const Yearning& w) { return (w.big ? 1.25f : 0.80f) * std::sqrt(w.power) * (0.85f + 0.25f * a.has(Mark::Dreams)); }
void Stage::reckon(Actor& a, const Yearning& w, std::vector<float>& cost) {
    const auto& W = ways();
    const Mind& m = a.e.mind;
    cost.assign(W.size(), -1);
    const uint8_t here = uint8_t(1 << site);
    const bool dead = w.who >= 0 && [&] { const Glimpse* g = a.regards(w.who); return (g && g->dead) || w.what == Dream::Remember; }();
    int friends = 0;
    for (const Relation& r : m.relations) if (r.id != w.who && r.like > 0.25f && a.regards(r.id)) friends++;
    const uint32_t have = grasps(a, w);
    std::array<float, DEED_COUNT> seen{};
    std::array<bool, DEED_COUNT> did{};
    for (size_t i = 0; i < W.size(); i++) {
        const will::Means& y = W[i];
        if (!(y.where & here)) continue;
        if (y.with == will::Means::Him && w.who < 0) continue;
        if (y.with == will::Means::Friend && !friends) continue;
        if (y.with == will::Means::Him && dead != (y.deed == D_MOURN || y.deed == D_KEEP)) continue;
        if (y.with == will::Means::Giant && w.what == Dream::Even && w.who >= 0) continue;                 // that is between the two of them
        if (std::find(w.shut.begin(), w.shut.end(), int16_t(i)) != w.shut.end()) continue;
        Offer o;
        o.deed = Deed(y.deed), o.who = y.with == will::Means::Him ? w.who : -1, o.at = foot(a), o.value = 0.7f, o.odds = y.sure;
        weigh(a, o), o.wish = 0;
        if (o.veto > 1.5f) continue;
        float p;
        if (o.who < 0 && did[y.deed]) p = seen[y.deed];
        else { p = a.will.pull(m, o); if (o.who < 0) seen[y.deed] = p, did[y.deed] = true; }
        if (p < -0.8f) continue;                                               // never
        const bool now = !(y.needs & ~have);
        float c = (now ? (a.will.could[y.deed] > 0 ? 0.8f * (1 - a.will.could[y.deed]) : 2.6f) : a.will.could[y.deed] > 0 ? 0.25f : 0.8f) + 0.55f + 0.75f * (0.6f - clampf(p, -0.8f, 0.6f)) + 1.0f * (1 - y.sure) - 0.35f * o.past;
        for (const Insight& k : a.will.insights) switch (k.kind) {             // what the last days have taught it
            case Insight::Beware: if (y.with == will::Means::Him && k.who == w.who) c += 0.6f * k.force; if (y.with == will::Means::Giant && k.who < 0) c += 0.8f * k.force; break;
            case Insight::TrustHim: if (y.with == will::Means::Giant && k.who < 0) c -= 0.4f * k.force; break;
            case Insight::Together: c += (y.with == will::Means::Friend || y.with == will::Means::Anybody || (y.needs & flag(F_BACKED)) ? -0.35f : 0.f) * k.force; break;
            case Insight::ByMyself: c += (y.with == will::Means::Friend || y.with == will::Means::Anybody || (y.needs & flag(F_BACKED)) ? 0.6f : -0.1f) * k.force; break;
            case Insight::OtherWay: if (k.deed == y.deed) c += 0.9f * k.force; break;
            case Insight::ICan: if (k.deed == y.deed) c -= 0.45f * k.force; break;
            default: break;
        }
        // what it could hardly bring itself to do even for this
        c += 2.2f * std::max(0.f, 0.30f - (p + yen(a.will, w)));
        cost[i] = std::max(c, 0.15f);
    }
}
void Stage::devises(Actor& a, Yearning& w) {
    static thread_local std::vector<float> cost;
    const Mind& m = a.e.mind;
    reckon(a, w, cost);
    const float wit = 0.75f * m.trait[CLEVER] + 0.25f * m.trait[PATIENT];
    const int depth = wit < 0.34f ? 3 : wit < 0.62f ? 4 : 5, thoughts = std::max(6, int((24 + 110 * wit + (w.big ? 40 : 0)) * heads->power * heads->reach));
    int used = 0, more = 0;
    const uint32_t have = grasps(a, w);
    bool any = devise(goal(w.what), have, cost, depth, thoughts, w.plan, &used);
    if (const uint32_t other = goal(w.what, 1)) if (Plan p; devise(other, have, cost, depth, thoughts, p, &more) && (!any || p.hope > w.plan.hope * 1.1f)) w.plan = p, any = true;
    used += more;
    heads->pool = std::max(0.f, heads->pool - 0.4f * float(used)), heads->deep += used;
    w.plan.made = m.now(), w.waits = 0;
    if (w.plans < 65535) w.plans++;
    a.will.devised++, dreams_.plans++, dreams_.steps += any ? w.plan.n : 0;
    if (!any) dreams_.blank++;
    if (!any || w.plan.with >= 0) return;
}
// The way it was going does not lead there: another one, or none.
void Stage::thwarted(Actor& a, Yearning& w, bool tried) {
    Mind& m = a.e.mind;
    if (const will::Means* y = w.plan.due()) { w.shut[w.shutAt++ % w.shut.size()] = int16_t(y - ways().data()); if (tried) w.fails++; }
    w.plan = {}, w.waits = 0;
    a.will.changed++, dreams_.changed++;
    const float patience = (2.5f + 6 * m.trait[STUBBORN] + 2 * m.trait[OPTIMIST]) * (w.big ? 2.2f : 1.f);
    if (float(w.fails) > patience) renounce(a, w);
}
// It gives it up; or finds that it wants something else instead.
void Stage::renounce(Actor& a, Yearning& w) {
    Mind& m = a.e.mind;
    const Yearning old = w;
    w.state = Yearning::GivenUp, w.last = m.now(), dreams_.given++;
    m.add(SADNESS, 0.35f * old.power * (old.big ? 1.6f : 1.f)), m.add(RELIEF, 0.12f * m.trait[RESILIENT]);
    Dream next = Dream::None;
    switch (old.what) {
        case Dream::Even: next = m.trait[STUBBORN] + m.trait[PRIDE] > 0.9f ? Dream::Strong : Dream::Peace; break;
        case Dream::Rescue: next = Dream::Find; break;
        case Dream::Find: next = Dream::Remember; break;
        case Dream::Friend: next = Dream::Respect; break;
        case Dream::Box: next = m.trust > 0 ? Dream::Human : Dream::Out; break;
        case Dream::See: next = Dream::Out; break;
        case Dream::Human: next = m.trust < -0.2f ? Dream::Out : Dream::Friend; break;
        case Dream::Lead: next = Dream::Respect; break;
        case Dream::Out: next = Dream::Place; break;
        default: break;
    }
    if (next == Dream::None || old.power < 0.3f) return;
    w.state = Yearning::Turned, dreams_.turned++;
    conceive(a, next, about(next) && next != Dream::Friend ? old.who : next == Dream::Friend ? -2 : -1, -1, old.power, &old.why);
}
// It has come true.
void Stage::fulfilled(Actor& a, Yearning& w, Fx& fx) {
    Mind& m = a.e.mind;
    w.state = Yearning::Fulfilled, w.last = m.now(), dreams_.done++;
    const float x = sat(w.power + (w.big ? 0.4f : 0.f));
    m.add(JOY, 0.55f * x), m.add(RELIEF, 0.35f * x), m.add(HOPE, 0.2f * x), m.add(SADNESS, -0.2f * x);
    m.belief[B_WORTH] = sat(m.belief[B_WORTH] + 0.12f * x);
    if (w.what == Dream::Even && w.who >= 0 && m.trait[EMPATHY] > 0.55f) { Relation& r = m.relation(w.who); r.rue = sat(r.rue + 0.4f * x * m.trait[EMPATHY]); }       // and it does not feel as good as it had thought
    if (x > 0.45f && a.talking < 0 && a.speaking <= 0 && a.e.hands() && !rooted(a) && m.arousal() < 0.6f) act(a, w.what == Dream::Remember ? Act::Clasp : Act::Cheer, shoulder(a) + vec3{0, 0.08f, 0}, 0.8f + 0.5f * x, 1.4f);
    (void)fx;
}
// Has the step that was due been taken? (`d` with `who` is over, and how.)
void Stage::steps(Actor& a, Deed d, int who, float outcome) {
    std::erase_if(a.will.later, [&](const Errand& e) { return e.deed == uint8_t(d) && (e.who < 0 || e.who == who) && outcome > -0.2f; });
    for (Yearning& w : a.will.wishes) {
        const will::Means* y = w.alive() ? w.plan.due() : nullptr;
        if (!y || y->deed != uint8_t(d) || !suits(a, w, *y, who)) continue;
        if (w.tries < 65535) w.tries++;
        w.waits = 0;
        if (outcome > 0.05f) {
            // what it brings about shows later in what it sees; what nobody can see it keeps in mind
            constexpr uint32_t FELT = flag(F_FOUND) | flag(F_EVEN) | flag(F_HONOURED) | flag(F_PEACE) | flag(F_BACKED) | flag(F_STORE) | flag(F_TOOL) | flag(F_LORE) | flag(F_UNSEEN) | flag(F_BOXED) | flag(F_TOLD) | flag(F_REPAID) | flag(F_CALM) | flag(F_SAID) | flag(F_CLEAN);
            // asking round for him is no more than asking: it knows where he is when it has been told, or sees him
            const uint32_t made = y->makes & FELT & ~(y->deed == D_CHAT || y->deed == D_EXPLORE || y->deed == D_WANDER || y->deed == D_JOURNEY ? flag(F_FOUND) : 0u);
            w.got |= made, w.gotAt = a.e.mind.now(), w.last = w.gotAt, w.plan.at++, dreams_.taken++;
            w.power = sat(w.power + 0.05f);
            if (w.plan.at >= w.plan.n) w.plan.n = w.plan.at = 0;              // all done: the next look shows whether that was it
        } else if (outcome < -0.25f || a.will.skill.expects(d, who, Trace::DARK, 0) < -0.3f) thwarted(a, w, true);
        break;
    }
}
bool Stage::suits(const Actor& a, const Yearning& w, const will::Means& y, int who) const {
    switch (y.with) {
        case will::Means::Him: return who == w.who;
        case will::Means::Friend: { const Relation* r = who >= 0 ? a.e.mind.knows(who) : nullptr; return r && who != w.who && r->like + r->bond > 0.2f; }
        case will::Means::Anybody: return who >= 0 && who != w.who;
        default: return true;
    }
}
// Does this bring it nearer to what it wants?
float Stage::longs(const Actor& a, const Offer& o) const {
    float top = 0;
    for (const Yearning& w : a.will.wishes) {
        const will::Means* y = w.alive() ? w.plan.due() : nullptr;
        if (!y || y->deed != uint8_t(o.deed) || !suits(a, w, *y, o.who)) continue;
        top = std::max(top, yen(a.will, w) * (0.65f + 0.35f * w.plan.hope));
    }
    for (const Errand& e : a.will.later) if (e.deed == uint8_t(o.deed) && (e.who < 0 || e.who == o.who)) top = std::max(top, 0.30f * e.weight);
    return top;
}
// Which wish is it doing that for?
const will::Yearning* Stage::behind(const Actor& a, const Offer& o) const {
    const Yearning* b = nullptr;
    for (const Yearning& w : a.will.wishes) if (const will::Means* y = w.alive() ? w.plan.due() : nullptr; y && y->deed == uint8_t(o.deed) && suits(a, w, *y, o.who) && (!b || w.power > b->power)) b = &w;
    return b;
}
// Whom it is after is not here: it goes to where it saw him last, or where they say he is. He need not be there any more.
void Stage::seekOffers(Actor& a, std::vector<Offer>& out) {
    for (const Offer& o : out) a.will.could[o.deed] = 1;
    for (Yearning& w : a.will.wishes) {
        w.may = false;
        if (const will::Means* y = w.alive() ? w.plan.due() : nullptr) for (const Offer& o : out) if (o.deed == Deed(y->deed) && suits(a, w, *y, o.who)) { w.may = true; break; }
    }
    if (rooted(a) || a.held) return;
    for (const Yearning& w : a.will.wishes) {
        const will::Means* y = w.alive() ? w.plan.due() : nullptr;
        if (!y || y->with != will::Means::Him) continue;
        bool there = false;
        for (const Offer& o : out) there |= o.deed == y->deed && o.who == w.who;
        if (there) continue;
        const Glimpse* g = a.regards(w.who);
        vec3 at;
        if (g && lived_ - g->at < 90) at = g->where; else if (!findFor(a, says::AskWhere::Them, w.who, at)) continue;
        at.y = foot(a).y;
        if (way(foot(a), at) < 0.09f) continue;                                // it is standing there, and nothing comes of it
        const size_t n = out.size();
        if (propose(a, out, D_GO, at, 0.07f, 0.3f) && out.size() > n) out.back().wish = 0.8f * yen(a.will, w), out.back().thing = w.who;
    }
}

// Every few seconds: what has happened since; is it so already; what is to be done next?
void Stage::broods(Actor& a, float dt, Fx& fx) {
    Will& W = a.will;
    Mind& m = a.e.mind;
    if (a.e.dead || m.out()) return;
    for (Yearning& w : W.wishes) if (w.alive()) {
        // small wishes fade within a day or two, a big one hardly ever does
        w.power *= 1 - dt * (w.big ? 0.00003f : 0.0006f);
        if (const will::Means* y = w.plan.due(); y && !a.held && !(W.busy && W.now.deed == Deed(y->deed))) {
            w.waits += dt * (w.may ? 0.35f : 1.f);
        }
    }
    if ((W.brood -= dt) > 0) return;
    W.brood = 2.5f + 0.07f * float(a.e.id % 16) + 2 * (1 - m.trait[CLEVER]);
    if (!W.made) character(a);
    // ---- what has happened since it last thought about it
    const auto& log = m.annals.log;
    size_t fresh = std::min<size_t>(m.annals.lived - std::min(W.brought, m.annals.lived), 24);
    W.brought = m.annals.lived;
    for (size_t i = log.size() - std::min(fresh, log.size()); i < log.size(); i++) kindle(a, Trace(log[i]));
    for (const Relation& r : m.relations) if (r.rue > 0.35f && !r.eased) { conceive(a, Dream::Amends, r.id, -1, 0.35f * r.rue, nullptr); break; }
    if (m.starved() > 0.5f && W.brood > 3) conceive(a, Dream::Store, -1, -1, 0.10f * m.starved(), nullptr);
    if (m.trait[CURIOUS] > 0.6f && m.emo[BOREDOM] > 0.35f) conceive(a, Dream::See, -1, -1, 0.18f, nullptr);
    if (m.arousal() > 0.72f || a.perilT > 0) return;                            // this is not the time for it
    // ---- how it stands with what it wants
    Yearning* due = nullptr;
    for (Yearning& w : W.wishes) if (w.alive()) {
        constexpr uint32_t SHORT = flag(F_UNSEEN) | flag(F_BACKED) | flag(F_CALM) | flag(F_FOUND) | flag(F_BOXED);
        if (w.got & SHORT && m.now() - w.gotAt > 150) w.got &= ~SHORT;
        if (w.who >= 0) if (const Glimpse* g = a.regards(w.who); g && g->dead && w.what != Dream::Remember && w.what != Dream::Even) { w.state = Yearning::GivenUp, w.last = m.now(), dreams_.given++; continue; }
        if (w.power < 0.07f) { w.state = Yearning::GivenUp, w.last = m.now(), dreams_.faded++; continue; }
        const uint32_t have = grasps(a, w), want = goal(w.what), other = goal(w.what, 1);
        if (((have & want) == want || (other && (have & other) == other)) && m.now() - w.born > 8) { fulfilled(a, w, fx); continue; }
        // the step that is due is not needed any more, or there is no way of taking it
        while (const will::Means* y = w.plan.due()) if ((have & y->makes) == y->makes) w.plan.at++; else break;
        if (w.plan.n && w.waits > (35 + 70 * m.trait[PATIENT]) * (w.big ? 1.5f : 1.f)) thwarted(a, w, false);
        if (w.alive() && !w.plan.due() && (!due || w.power + float(w.big) > due->power + float(due->big)) && (w.plans == 0 || m.now() - w.plan.made > 12u)) due = &w;
    }
    if (due) devises(a, *due);
}

// ------------------------------------------------------------------------------------------------ the night after
// Only when the day has shaken it: one thing it takes from it. It is from its own life and from nothing else, and from tomorrow on it acts on it.
void Stage::ponders(Actor& a) {
    Mind& m = a.e.mind;
    Will& W = a.will;
    if (a.e.dead) return;
    for (Insight& k : W.insights) k.force *= 0.80f;
    std::erase_if(W.insights, [](const Insight& k) { return k.force < 0.12f; });
    std::erase_if(W.later, [&](const Errand& e) { return m.now() > e.born + 4000 && e.born; });
    for (Errand& e : W.later) { if (!e.born) e.born = m.now(); e.weight *= 0.9f; }
    for (Yearning& w : W.wishes) if (w.alive()) w.shut.fill(-1), w.plan = {}, w.waits = 0, w.got &= ~(flag(F_UNSEEN) | flag(F_BACKED) | flag(F_CALM) | flag(F_FOUND)), w.power *= w.big ? 0.99f : 0.72f;       // tomorrow it starts afresh
    // ---- how much has this day moved it?
    const auto& log = m.annals.log;
    const uint32_t now = m.now(), since = now > 1000 ? now - 1000 : 0;
    const Trace* top = nullptr;
    float sum = 0, most = 0;
    for (size_t i = log.size(); i-- > 0 && log[i].at >= since;) {
        const Trace& t = log[i];
        const float x = float(t.weight) / 255 * std::fabs(float(t.valence)) / 100 * (t.src == Trace::Own ? 1.f : t.src == Trace::Saw ? 0.75f : 0.4f);
        sum += x * x;
        if (x > most) most = x, top = &t;
    }
    if (!top || sum < 0.32f + 0.6f * m.trait[RESILIENT] || most < 0.35f) return;           // a day like any other
    dreams_.nights++;
    const bool own = top->src == Trace::Own, bad = top->valence < 0;
    const int by = top->who == a.e.id ? -1 : top->who;
    const Relation* r = by >= 0 ? m.knows(by) : nullptr;
    Insight k;
    k.at = now, k.force = sat(0.45f + 0.6f * most), k.why = *top, k.who = by;
    // what it wanted most, and how that went
    const Yearning* lost = nullptr;
    for (const Yearning& w : W.wishes) if (w.state != Yearning::Fulfilled && w.what != Dream::None && w.fails >= 2 && w.last + 1500 > now && (!lost || w.fails > lost->fails)) lost = &w;
    const Lesson* worst = nullptr;
    for (const Lesson& l : W.skill.all) if (l.at >= since && l.who < 0 && l.place == Trace::DARK && !l.how && l.n >= 2 && !Will::idle(Deed(l.deed)) && (!worst || l.win < worst->win)) worst = &l;
    if (lost && worst && worst->win < -0.15f && m.trait[CLEVER] + m.trait[LEARNING] > 0.8f) k.kind = Insight::OtherWay, k.deed = worst->deed, k.who = lost->who;
    else if (lost && lost->state == Yearning::GivenUp) k.kind = Insight::NotWorth, k.who = lost->who;
    else if (own && bad && r && r->rue > 0.3f) k.kind = Insight::MyFault;
    else if (own && bad && by >= 0) k.kind = m.trait[SOCIAL] + m.trait[LOYAL] > 1.15f && !W.has(Mark::Silent) ? Insight::Together : m.trait[TRUSTING] > 0.65f && r && r->like > 0.2f ? Insight::Speak : Insight::Beware;
    else if (own && bad && byHand(Stim(top->what)) && m.trait[BRAVADO] < 0.6f) k.kind = Insight::Beware;
    else if (own && bad) k.kind = top->place != Trace::DARK && m.trait[COWARD] > 0.5f ? Insight::StayAway : m.trait[STUBBORN] > 0.6f ? Insight::ICan : Insight::Together;
    else if (own) k.kind = by >= 0 || (m.trust > -0.1f && byHand(Stim(top->what))) ? Insight::TrustHim : Insight::ICan;
    else if (bad) k.kind = m.trait[SOCIAL] > 0.5f ? Insight::Together : m.trait[COWARD] > 0.55f ? Insight::StayAway : Insight::Speak;
    else k.kind = Insight::ICan;
    if (k.kind == Insight::ICan) { const Lesson* best = nullptr; for (const Lesson& l : W.skill.all) if (l.at >= since && l.who < 0 && l.place == Trace::DARK && !l.how && !Will::idle(Deed(l.deed)) && (!best || l.win > best->win)) best = &l; if (best) k.deed = best->deed; }
    // ---- and what it changes: tomorrow, and a little for good
    auto grow = [&](Want w, float x) { W.grown[size_t(w)] = clampf(W.grown[size_t(w)] + x * k.force, -0.4f, 0.6f); };
    switch (k.kind) {
        case Insight::Beware: if (by >= 0) { Relation& q = m.relation(by); q.fear = sat(q.fear + 0.12f * k.force), q.trust.lose(60 * k.force); } else m.trust = clampf(m.trust - 0.05f * k.force, -1, 1); grow(Want::Safe, 0.12f); break;
        case Insight::TrustHim: if (by >= 0) { Relation& q = m.relation(by); q.like = clampf(q.like + 0.10f * k.force, -1, 1), q.trust.gain(60 * k.force); } grow(by >= 0 ? Want::Close : Want::Human, 0.12f); break;
        case Insight::Together: grow(Want::Company, 0.14f); break;
        case Insight::ByMyself: grow(Want::Company, -0.10f), grow(Want::Free, 0.08f); break;
        case Insight::MyFault: if (by >= 0) conceive(a, Dream::Amends, by, -1, 0.6f * k.force, top); grow(Want::Peace, 0.10f); break;
        case Insight::ICan: grow(Want::Standing, 0.08f), m.belief[B_WORTH] = sat(m.belief[B_WORTH] + 0.08f * k.force); break;
        case Insight::StayAway: if (top->place != Trace::DARK) m.annals.dread[top->place / 32 & 3][top->place & 31] += 0.8f * k.force; break;
        case Insight::Speak: grow(Want::Tell, 0.12f); break;
        default: break;
    }
    dreams_.kinds[size_t(k.kind)]++;
    W.insights.push_back(k);
    if (W.insights.size() > 5) W.insights.erase(W.insights.begin());
}
