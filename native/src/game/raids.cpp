// What a community undertakes together against the human, or for those he holds: raids on his home and his hand, the belt brought to a standstill,
// comrades fetched out of the works and the pit; and what such a people becomes in the course of it.
#include <algorithm>

#include "game/game.h"
#include "game/poi.h"
#include "game/stage.h"

using namespace rules;
using namespace mind;
using namespace will;
using life::Commune;
using life::Tour;
using life::War;
using phys::Body;
namespace A_ = says::Army;
namespace B_ = says::ArmyBack;
namespace R_ = says::Save;
namespace T_ = says::Tide;

namespace {
float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
constexpr float WALL_TOP = 0.07f, CELLAR = -0.58f;                    // the pit stands on the floor of the cellar like a box
const vec3 WALL{0.22f, 0, 0.955f}, OUT{0, 0, 1};                     // where they come over it: the kerb in front, 7 cm thick and as high
const vec3 GAP_{0.465f, 0.001f, -0.540f};                            // between the crates, as in nights.cpp
constexpr float JAM = 75;                                             // s until the belt runs again by itself
constexpr int DRESSING = 800;                                        // yen, for a hand that has been cut to pieces
}  // namespace

// ------------------------------------------------------------------------------------------------- what they hold against him
// He has laid hands on one of theirs. Those who are still on speaking terms with it will know.
void Stage::wronged(Actor& a, float how) {
    for (Commune& c : communes) {
        if (!c.mate(a.e.id)) continue;
        c.grudge = std::min(3.f, c.grudge + (c.people ? 0.30f : 0.14f) * how);
        if (!c.people || how < 0.4f || c.wary) continue;
        c.wary = true;                                               // and that is not forgotten as long as he lives
        for (const Commune::Mate& k : c.all) if (Actor* o = someone(k.id); o && !o->e.dead) {
            Mind& m = o->e.mind;
            m.belief[B_HAND_CRUEL] = std::max(m.belief[B_HAND_CRUEL], 0.9f), m.trust = std::min(m.trust, -0.25f), m.add(ANGER, 0.5f);
        }
    }
}
bool Stage::fit(const Actor& a) const {
    const Mind& m = a.e.mind;
    return !a.e.dead && !a.held && a.e.hands() && a.e.sees() && a.e.blood > 0.55f && !m.out() && m.phys[AWAKE] > 0.3f && a.e.sick() < 0.6f && !a.e.naked();
}
// Would it go along of its own free will?
bool Stage::willing(const Commune& c, const Actor& a) const {
    const Mind& m = a.e.mind;
    float dear = 0;
    for (const Held& h : held_) if (h.site != site) dear = std::max(dear, bond(a, h.id));
    return 0.30f * m.trait[LOYAL] + 0.35f * bond(a, c.lead) + 0.25f * m.trait[BRAVADO] + 0.20f * m.social + 0.25f * (m.emo[ANGER] + m.emo[RAGE]) + 0.10f * std::min(c.grudge, 2.f) + 0.4f * dear + 0.15f * float(c.people)
         - 0.45f * m.trait[COWARD] - 0.45f * m.emo[FEAR] - 0.35f * std::max(m.trust, 0.f) - 0.2f * m.trait[LAZY] > 0.12f;
}
// Everybody who is there answers, one after the other, each in his own way.
void Stage::cheer(const std::vector<Actor*>& in, const Actor& to, Move m, int arg, float after) {
    int n = 0;
    for (Actor* o : in) {
        if (o == &to || o->body < 0 || o->e.dead || o->e.mind.out() || !o->e.organs.hears() || n >= 4) continue;
        Line x{m, arg};
        if (!sayable(*o, x)) continue;
        replies_.push_back({after + 0.9f * float(n++), o->e.id, to.e.id, x, 3});
    }
}

// ------------------------------------------------------------------------------------------------- what becomes of such a community
void Stage::regime(Commune& c, const std::vector<Actor*>& in, Fx& fx) {
    Actor* l = someone(c.lead);
    if (!l) return;
    const Mind& m = l->e.mind;
    const int n = int(c.all.size());
    // enough of them, often enough together, and one mind: a family that has no end to it
    if (!c.people && n >= 8 && c.spirit > 0.55f && c.met >= 4) {
        c.people = true, c.spirit = sat(c.spirit + 0.2f);
        if (l->body >= 0) speaks(*l, {Move::Army, A_::One}, -1, 0.9f, fx), cheer(in, *l, Move::ArmyBack, B_::Shout, l->speaking + 0.3f);
        for (Actor* a : in) a->e.mind.add(JOY, 0.5f), a->e.mind.add(HOPE, 0.4f), a->e.mind.emo[LONELY] = 0;
    }
    const float tyrant = 0.50f * m.trait[DOMINANT] + 0.35f * m.trait[CRUEL] + 0.20f * m.trait[GREED] - 0.45f * m.trait[EMPATHY] - 0.15f * m.trait[POLITE] + 0.06f * float(std::min(c.war.won, 5)) + 0.10f * std::min(c.grudge, 2.f);
    const uint8_t was = c.rule;
    c.rule = n < 5 ? Commune::Circle : tyrant > 0.46f ? Commune::Dictator : c.people && n >= 12 ? Commune::State : Commune::Chief;
    if (c.rule != was && c.rule == Commune::Dictator && l->body >= 0) speaks(*l, {Move::Army, A_::Law}, in.size() > 1 ? (in[0] == l ? in[1] : in[0])->e.id : -1, 0.8f, fx);
    // ---- who does what: whoever is best at it, and stays at it as long as he can
    const int want[Commune::OFFICES] = {0, 1, n > 1, n >= 4 ? n / 4 + int(c.wary) : 0, n >= 4 ? n / 4 : 0, n >= 4 ? 1 + n / 10 : 0, n >= 5 ? 1 + n / 12 : 0, n >= 8 ? 1 : 0, n >= 6 ? 1 : 0};
    int have[Commune::OFFICES] = {};
    for (Commune::Mate& k : c.all) {
        k.office = k.id == c.lead ? Commune::Leader : k.id == c.second ? Commune::Deputy : k.office == Commune::Leader || k.office == Commune::Deputy ? Commune::Plain : k.office;
        const Actor* a = someone(k.id);
        if (k.office > Commune::Deputy && (!a || a->e.dead || !a->e.hands() || have[k.office] >= want[k.office])) k.office = Commune::Plain;
        have[k.office]++;
    }
    for (int j : {Commune::Keeper, Commune::Teacher, Commune::Nurse, Commune::Scout, Commune::Guard, Commune::Forager}) while (have[j] < want[j]) {      // what few can do comes first
        Commune::Mate* best = nullptr;
        float top = 0.02f;
        for (Commune::Mate& k : c.all) {
            const Actor* a = k.office == Commune::Plain ? someone(k.id) : nullptr;
            if (!a || a->e.dead || !a->e.hands()) continue;
            const Mind& q = a->e.mind;
            const float x = j == Commune::Guard ? 0.5f * q.trait[BRAVADO] + 0.5f * might(*a) - 0.4f * q.trait[COWARD] : j == Commune::Forager ? 0.4f * q.trait[AGILE] + 0.3f * q.trait[VIGOUR] - 0.3f * q.trait[LAZY] + 0.2f
                : j == Commune::Nurse ? 0.6f * q.trait[EMPATHY] + 0.3f * q.trait[CLEVER] : j == Commune::Scout ? 0.4f * q.trait[CURIOUS] + 0.02f * float(std::min(a->atlas.outside(), 20)) + 0.2f * q.trait[AGILE]
                : j == Commune::Teacher ? 0.5f * q.trait[CLEVER] + 0.3f * q.trait[MEMORY] : 0.5f * q.trait[DUTIFUL] - 0.3f * q.trait[GREED] - 0.3f * q.trait[DECEIT];
            if (x > top) top = x, best = &k;
        }
        if (!best) break;
        best->office = uint8_t(j), have[j]++;
        if (Actor* a = someone(best->id)) a->e.mind.add(SWAGGER, 0.25f);
        if (best->id != c.lead && l->body >= 0 && find(best->id)) speaks(*l, {Move::Army, A_::Duty}, best->id, 0.6f, fx);
    }
    for (Actor* a : in) a->drill = std::min(1.f, a->drill + 0.05f), a->e.mind.social = std::min(0.97f, a->e.mind.social + 0.01f);
    if (l->body >= 0) {
        if (c.people && c.met % 3 == 0) speaks(*l, {Move::Army, c.met % 2 ? A_::Shared : A_::Health}, in.size() > 1 ? (in[0] == l ? in[1] : in[0])->e.id : -1, 0.6f, fx);
        else if (c.wary && c.met % 3 == 1) speaks(*l, {Move::Army, A_::Wary}, -1, 0.7f, fx), cheer(in, *l, Move::ArmyBack, B_::Yes, l->speaking + 0.3f);
    }
    // ---- under one who gives nothing but orders it ferments, until there is somebody who dares
    float dislike = 0;
    int asked = 0;
    Actor* rebel = nullptr;
    float top = 0.35f;
    for (Actor* a : in) if (a != l) {
        const Relation* r = a->e.mind.knows(c.lead);
        dislike += r ? sat(-r->like + 0.5f * r->fear + 0.2f - 0.4f * r->bond) : 0.2f, asked++;
        if (const float x = 0.4f * a->e.mind.trait[BRAVADO] + 0.3f * a->e.mind.trait[DOMINANT] + 0.3f * a->e.mind.social - (r ? r->like : 0.f); x > top && fit(*a)) top = x, rebel = a;
    }
    if (asked) c.unrest = sat(lerp(c.unrest, dislike / float(asked), 0.4f) + (c.rule == Commune::Dictator ? 0.08f : -0.05f));
    if (c.rule == Commune::Dictator && c.unrest > 0.55f && rebel && asked >= 3) {
        c.lead = rebel->e.id, c.second = deputy(c), c.unrest = 0.1f, c.coups++, coups_++, c.rule = Commune::Chief;
        if (rebel->body >= 0) speaks(*rebel, {Move::ArmyBack, B_::Rebel}, l->e.id, 1, fx), act(*rebel, Act::ShakeFist, eyesOf(*l), 1.4f, 2);
        l->e.mind.add(SHAME, 0.7f), l->e.mind.add(RAGE, 0.5f), l->e.mind.relation(rebel->e.id).like = -0.9f;
        for (Actor* a : in) tide(*a, T_::NewLead, rebel->e.id, a->body >= 0 ? foot(*a) : a->tour.at, 0.8f), a->e.mind.add(RELIEF, 0.4f);
        if (Commune::Mate* k = c.mate(l->e.id)) k->office = Commune::Plain;
        if (Commune::Mate* k = c.mate(rebel->e.id)) k->office = Commune::Leader;
    }
}
// What belongs to all of them is shared, the old and the ill first; and whoever is looked after like that stays well for much longer.
void Stage::familyNight() {
    for (Commune& c : communes) {
        std::vector<Actor*> in;
        for (const Commune::Mate& k : c.all) if (Actor* a = someone(k.id); a && !a->e.dead) in.push_back(a);
        if (in.size() < 2) continue;
        int nurses = 0, foragers = 0;
        for (const Commune::Mate& k : c.all) nurses += k.office == Commune::Nurse, foragers += k.office == Commune::Forager;
        c.store = std::min(60.f, c.store + 1.6f * float(foragers));
        std::sort(in.begin(), in.end(), [](const Actor* a, const Actor* b) { return a->e.mind.starved() + a->e.sick() > b->e.mind.starved() + b->e.sick(); });
        for (Actor* a : in) if (const float t = std::min(c.store, 2.f * sat(a->e.mind.starved())); t > 0.05f) a->e.mind.eat(t * 4), c.store -= t;
        // not alone, enough to eat, somebody to see to the wounds: the years weigh less. In a great family hardly at all
        const float well = (c.people ? 0.80f : 0.30f) * (0.6f + 0.4f * std::min(1.f, float(nurses) * 8 / float(in.size()))) * (0.5f + 0.5f * c.spirit);
        for (Actor* a : in) a->e.healthy += well, a->e.life += 0.9f * well;
    }
}

// ------------------------------------------------------------------------------------------------- the council of war
// Nothing is decided by lot: what they hold against him, whom they miss, what they know of the works, how the last one went, and how many would go.
void Stage::warCouncil(Commune& c, const std::vector<Actor*>& in, Fx& fx) {
    War& w = c.war;
    Actor* l = someone(c.lead);
    if (w.step != War::Rest || w.next > 0 || !l || site != HOME || in.size() < 2) return;
    std::vector<Actor*> can, go, no;
    for (Actor* a : in) if (fit(*a) && !a->lodger && (a->body < 0 || a->tour.away() || (site == HOME && storeyOf(foot(*a)) < 0 && !inPod(foot(*a))) || mayLeave(*a))) can.push_back(a);
    const bool orders = c.rule >= Commune::Dictator;
    for (Actor* a : can) (willing(c, *a) || a == l ? go : no).push_back(a);
    if (int(can.size()) < (c.people ? 2 : 3)) return;
    float trust = 0, cruel = 0, soft = 0, knows = 0;
    for (Actor* a : can) {
        const Mind& m = a->e.mind;
        trust += std::max(m.trust, 0.f), cruel += m.belief[B_HAND_CRUEL], soft += m.trait[EMPATHY];
        for (const life::Known& k : a->atlas.all) if (k.site != HOME) { knows += 1; break; }
    }
    const float n = float(can.size());
    trust /= n, cruel /= n, soft /= n, knows /= n;
    float miss[2] = {-9, -9};                                        // in the works, in the pit
    for (const Held& h : held_) for (Actor* a : can) if (float& x = miss[h.site == PIT]; h.site != HOME) x = std::max(x, 0.8f * bond(*a, h.id) + (c.people ? 0.30f : 0.f) + 0.2f * soft + 0.1f * h.state);
    const Mind& lm = l->e.mind;
    float worth[War::AIMS] = {0, 0.25f * c.grudge + 0.30f * cruel + 0.25f * lm.trait[BRAVADO] + (c.wary ? 0.35f : 0.f) - 0.45f * trust - 0.15f,
                              0.18f * c.grudge + 0.30f * knows + 0.20f * lm.trait[CLEVER] + (c.wary ? 0.25f : 0.f) - 0.35f * trust - 0.15f, miss[0] + 0.2f * knows - 0.12f, miss[1] + 0.2f * knows - 0.05f};
    for (int i = 1; i < War::AIMS; i++) worth[i] += 0.03f * n - (w.last == i ? w.lastWon ? 0.18f : 0.30f : 0.f);      // what has just been done can wait; what has just gone wrong all the more
    int best = 0;
    for (int i = 1; i < War::AIMS; i++) if (worth[i] > worth[best] || !best) best = i;
    if (worth[best] < 0.42f || (!orders && int(go.size()) < std::max(2, int(can.size() + 1) / 2))) return;
    // ---- it is settled. Who will not go of his own accord has to where there is one who can order it, and some will not even then
    w.aim = War::Aim(best), w.step = War::Muster, w.t = 0, w.men.clear(), w.freed.clear(), w.hits = 0, w.stopped = false, w.lead = l->e.id;
    if (orders) for (Actor* a : no) {
        const Mind& m = a->e.mind;
        Commune::Mate* k = c.mate(a->e.id);
        const Relation* r = m.knows(c.lead);
        if (m.trait[BRAVADO] + 0.5f * m.trait[STUBBORN] - (r ? r->like + 0.6f * r->fear : 0.f) > 0.95f) {
            c.unrest = sat(c.unrest + 0.15f);
            if (a->body >= 0) speaks(*a, {Move::ArmyBack, m.trait[EMPATHY] > 0.55f ? B_::NoWar : B_::Rebel}, l->e.id, 0.8f, fx);
            if (l->body >= 0) replies_.push_back({2.5f, l->e.id, a->e.id, {Move::Army, A_::Punish}, 3});
            if (k && ++k->refused >= 2) { expel(c, a->e.id, fx); w.next = 40; }
        } else go.push_back(a), conscripts_++;
    }
    std::sort(go.begin(), go.end(), [&](const Actor* a, const Actor* b) { return might(*a) + 0.3f * a->e.mind.trait[BRAVADO] > might(*b) + 0.3f * b->e.mind.trait[BRAVADO]; });
    const int crew = int(go.size());
    for (int i = 0; i < crew; i++) {
        const Actor& a = *go[size_t(i)];
        const Commune::Mate* k = c.mate(a.e.id);
        War::Man q;
        q.id = a.e.id, q.forced = std::find(no.begin(), no.end(), go[size_t(i)]) != no.end();
        q.role = k && k->office == Commune::Nurse && crew > 3 ? War::Healer : i == crew - 1 && crew > 2 ? War::Lookout : i == 1 && best >= War::Works ? War::Rope : War::First;
        w.men.push_back(q);
    }
    static const int CALL[War::AIMS] = {0, A_::Desk, A_::Line, A_::Rescue, A_::Pit};
    if (l->body >= 0) {
        speaks(*l, {Move::Army, best == War::Player && w.fought ? A_::Face : CALL[best]}, go.size() > 1 ? (go[0] == l ? go[1] : go[0])->e.id : -1, 0.9f, fx);
        act(*l, Act::FistPump, eye, 1.3f, 2);
    }
    for (Actor* a : go) a->war = c.id, a->warRole = w.man(a->e.id)->role, a->warT = 0;
}
bool Stage::marchTo(Actor& a, vec3 goal, int lead) {
    Tour& t = a.tour;
    const vec3 f = a.body >= 0 ? foot(a) : t.at;
    std::vector<uint16_t> p;
    if (!route(crossing(f), crossing(goal), p)) return false;
    if (!t.away()) t.seen = t.days = t.hops = 0, trips_++;
    t.leg = Tour::War, t.goal = -1, t.party = lead, t.path = std::move(p), t.step = 0, t.at = f, t.t = t.stuck = t.wait = 0;
    if (a.body >= 0) a.will.drop(), queue(a, D_JOURNEY, -1, -1, true, f, 1);
    return true;
}
// Once a second for every community: where they are with it.
// What nobody leaves for the sake of an order.
static bool pressing(Deed d) {
    switch (d) {
        case D_FLEE: case D_RETREAT: case D_FIGHT: case D_GRAPPLE: case D_NURSE: case D_DRESS: case D_LICKWOUND: case D_PUTTY: case D_ATTEND: case D_DRAG: case D_FREE: case D_SHIELD: case D_PEE: case D_MOURN: case D_KEEP: case D_RAID: case D_SAVE: case D_FEND: case D_DEFEND: return true;
        default: return false;
    }
}
// Called up, and not yet on the march: nobody sets out for the town now.
bool Stage::calledUp(const Actor& a) const {
    if (const life::Commune* c = communeOf(a.e.id); c && c->war.step == War::Muster) for (const War::Man& m : c->war.men) if (m.id == a.e.id) return true;
    return false;
}
void Stage::campaign(Commune& c, float h, Fx& fx) {
    War& w = c.war;
    w.next = std::max(0.f, w.next - h);
    if (w.step == War::Rest) { if (c.wary) c.hour = std::min(c.hour, 90.f); return; }
    w.t += h;
    Actor* l = someone(w.lead);
    // the dead, and those he has got hold of, are missing from now on
    std::erase_if(w.men, [&](const War::Man& m) {
        const Actor* a = someone(m.id);
        if (!a || (!a->e.dead && (w.step == War::Muster || a->war == c.id))) return false;
        return true;
    });
    auto stand = [&] {                                               // off with everything
        for (const War::Man& m : w.men) if (Actor* a = someone(m.id); a && a->war == c.id) { a->war = -1; if (a->tour.leg == Tour::War) turnBack(*a); }
        w.step = War::Rest, w.men.clear();
    };
    if (w.men.empty()) { w.step = War::Rest, w.last = w.aim, w.lastWon = false, w.lost++, w.fought++, w.next = 200, c.spirit = sat(c.spirit - 0.3f); return; }
    std::vector<Actor*> here;
    for (const War::Man& m : w.men) if (Actor* a = someone(m.id)) here.push_back(a);
    switch (w.step) {
        case War::Muster: {                                          // they fall in, count, and are told who does what
            const int at = int(w.t), was = int(w.t - h);
            if (l && l->body >= 0) {
                if (at >= 3 && was < 3) speaks(*l, {Move::Army, A_::FallIn}, -1, 0.9f, fx), cheer(here, *l, Move::ArmyBack, B_::Here, l->speaking + 0.2f);
                if (at >= 8 && was < 8) speaks(*l, {Move::Army, A_::Roles}, here.size() > 1 ? (here[0] == l ? here[1] : here[0])->e.id : -1, 0.8f, fx);
                if (at >= 12 && was < 12) speaks(*l, {Move::Army, A_::Go}, -1, 1, fx), cheer(here, *l, Move::ArmyBack, B_::Shout, l->speaking + 0.1f);
                // it has been called up: whatever can wait is left where it is
                if (at >= 4 && was < 4) for (Actor* a : here) if (a != l && a->body >= 0 && a->will.busy && !a->tour.away() && !pressing(a->will.now.deed)) a->will.interrupt(), a->foe = -1;
                for (Actor* a : here) if (a != l && a->body >= 0 && !a->tour.away() && !a->will.busy && flat(foot(*a) - foot(*l)) > 0.09f) queue(*a, D_STROLL, -1, -1, true, foot(*l) + vec3{0.05f * std::sin(float(a->e.id)), 0, 0.05f}, 0.03f);
            }
            if (w.t < 14) return;
            const vec3 to = w.aim == War::Player ? poi::NODE[poi::TABLE_NODE] : vec3{-90.2f, -2.5f, -31};
            for (Actor* a : here) {
                if (w.aim == War::Player && a->body >= 0 && !a->tour.away()) continue;      // they live on his table
                if (!marchTo(*a, to, w.lead)) a->war = -1;
            }
            std::erase_if(w.men, [&](const War::Man& m) { const Actor* a = someone(m.id); return a && a->war != c.id; });
            w.step = War::March, w.t = 0, w.fought++;
            break;
        }
        case War::March: {
            bool all = true;
            for (Actor* a : here) {
                const bool there = a->tour.leg != Tour::War || size_t(a->tour.step) >= a->tour.path.size();
                all &= there;
                if (there && a->tour.leg == Tour::Home && a->body < 0) a->war = -1;
            }
            if (!all && w.t < 700) return;
            w.t = 0;
            if (w.aim != War::Player) { w.step = War::Wait; break; }
            if (storm.on || afar_) return;                           // others are at it already; or he is not at home
            storm = {}, storm.on = true, storm.aim = War::Player, storm.commune = c.id, storm.lead = w.lead, storm.way = here[0]->body >= 0 ? foot(*here[0]) : poi::NODE[poi::TABLE_NODE], storms_++;
            w.step = War::Strike;
            for (Actor* a : here) if (a->body < 0) a->tour.wait = 0;
            break;
        }
        case War::Wait: if (w.t > 3000) stand(), w.next = 100; break;
        case War::Strike:
            if (w.aim != War::Player) break;                         // the game sees to that: it happens elsewhere
            if (storm.on && storm.commune == c.id) { w.hits = storm.hits; break; }
            w.step = War::Back, w.t = 0;
            break;
        case War::Back: {
            bool all = true;
            for (const War::Man& m : w.men) { const Actor* a = someone(m.id); all &= a && a->tour.leg != Tour::War && (a->tour.leg != Tour::Back || a->tour.den < 0 || a->body >= 0); }
            if (!all && w.t < 60) return;
            const bool won = w.aim == War::Player ? w.hits >= 3 : w.aim == War::Line ? w.stopped : !w.freed.empty();
            (won ? w.won : w.lost)++, w.saved += int(w.freed.size()), w.stops += w.stopped, w.last = w.aim, w.lastWon = won;
            for (Actor* a : here) {
                const int what = w.aim == War::Line && won ? T_::LineStop : w.aim >= War::Works && won ? T_::Rescued : won ? T_::Raid : T_::RaidLost;
                tide(*a, what, w.aim >= War::Works && won ? w.freed[0] : -1, a->body >= 0 ? foot(*a) : a->tour.at, 0.9f);
                a->war = -1, a->merit = std::min(1.f, a->merit + 0.2f), a->e.mind.social = std::min(0.97f, a->e.mind.social + 0.03f);
                won ? a->e.mind.add(SWAGGER, 0.6f) : a->e.mind.add(SHAME, 0.3f);
                for (Actor* o : here) if (o->e.id > a->e.id) closer(*a, *o, 0.06f);
            }
            if (l && l->body >= 0) {
                speaks(*l, {Move::Army, won ? w.freed.empty() ? A_::Hit : A_::Grown : c.wary || l->e.mind.trait[STUBBORN] > 0.55f ? A_::Again : A_::LostIt}, -1, 0.9f, fx);
                cheer(here, *l, Move::ArmyBack, won ? B_::Shout : B_::Next, l->speaking + 0.3f);
            }
            // who has not come back is dead or in his hands: they do not count on him any more, but they will not forget him
            for (const War::Man& m : w.men) if (!someone(m.id)) c.dead++, std::erase_if(c.all, [&](const Commune::Mate& k) { return k.id == m.id; });
            // whom they have brought out belongs to them from now on, if it wants to
            for (int id : w.freed) if (!c.mate(id)) c.all.push_back({id, 0, true, false}), c.joined++;
            life::Minutes q;
            q.day = day, q.hour = dayT_, q.place = c.place, q.people = uint8_t(std::min<size_t>(here.size(), 255)), q.lead = c.lead, q.joined = c.joined, q.left = c.left, q.dead = c.dead, q.plan = int8_t(20 + int(w.aim) + (won ? 10 : 0));
            c.book.push_back(std::move(q));
            c.spirit = sat(c.spirit + (won ? 0.15f : -0.15f)), c.grudge = won && !c.wary ? 0.7f * c.grudge : c.grudge;
            w.next = c.wary ? 50.f : c.people ? 90.f : 240.f;        // whoever has touched one of theirs gets no rest any more
            w.step = War::Rest, w.men.clear(), w.freed.clear();
            break;
        }
        default: break;
    }
}

// ------------------------------------------------------------------------------------------------- on the spot
void Stage::storming(float dt, Fx& fx) {
    Storm& q = storm;
    for (auto& a : actors) { a->warT = std::max(0.f, a->warT - dt); if (a->war >= 0 && a->place == AT_BOX) a->war = -1; }
    if (site != HOME) for (auto& a : actors) if (a->war >= 0 && (!q.on || a->war != q.commune)) a->war = -1;      // caught, and nobody comes back for it
    for (auto& a : actors) if (a->ledBy >= 0 && !(a->will.busy && a->will.now.deed == D_SAVE)) if (const Actor* k = q.on ? find(a->ledBy) : nullptr; !k || k->e.dead || k->war < 0) a->ledBy = -1;      // whoever led it by the hand is not here any more
    if (!q.on) return;
    q.t += dt, q.call = std::max(0.f, q.call - dt);
    int in = 0, up = 0;
    Actor* head = nullptr;
    for (auto& a : actors) {
        if (a->war != q.commune) continue;
        if (a->e.dead) { a->war = -1, q.lost++; continue; }
        in++;
        const bool ok = fit(*a);
        up += ok;
        if (ok && (!head || a->e.id == q.lead)) head = a.get();
        if (a->held || a->guide.kind != Guide::None || a->air || a->pinned || a->dying > 0 || a->e.mind.out()) continue;
        if (a->will.busy && (a->will.now.deed == D_RAID || a->will.now.deed == D_SAVE || a->will.now.deed == D_NURSE || a->will.now.deed == D_DRESS || (a->will.now.deed == D_FLEE && !q.back))) continue;
        if (a->e.mind.emo[PANIC] > 0.8f && !q.back) continue;
        Offer o;
        o.deed = q.aim >= War::Works ? D_SAVE : D_RAID, o.thing = 0, o.at = foot(*a), o.reach = 1, o.value = 1, o.meant = true;
        a->will.drop(), a->will.begin(o), a->waitT = 0.6f * a->e.mind.why.lean(uint32_t(a->e.id));
    }
    q.men = std::max(q.men, in);
    static const float LONG[War::AIMS] = {0, 75, 110, 170, 260};
    if (!q.back && in && (q.done || 2 * up < q.men || q.t > LONG[q.aim])) {
        q.back = true;
        if (head) speaks(*head, {Move::Army, A_::Back}, -1, 1, fx), act(*head, Act::Beckon, q.way, 1.3f, 1.5f);
        for (auto& a : actors) if (a->war == q.commune && a->will.busy && (a->will.now.deed == D_RAID || (a->will.now.deed == D_SAVE && a->will.step < 3))) a->will.step = 0, a->waitT = 0;
    }
    if (q.aim == War::Player) {
        if (!q.back) return;
        // on his table they simply scatter: some live there, the others climb down again
        for (auto& a : actors) if (a->war == q.commune) {
            if (a->will.busy && a->will.now.deed == D_RAID) a->will.drop();
            if (a->tour.leg == Tour::War) { turnBack(*a); queue(*a, D_JOURNEY, -1, -1, true, foot(*a), 1); }
        }
        q.on = false;
        return;
    }
    if ((q.t > 25 && !in && q.out.empty()) || q.t > LONG[q.aim] + 120) q.on = false;
}
// Wedged in somewhere: nobody stays there for good. It braces itself and jumps out, each time another way.
void Stage::frees(Actor& a, float dt) {
    const vec3 f = foot(a);
    if (a.air || a.guide.kind != Guide::None || flat(f - a.wedgeP) > 0.012f) { a.wedgeP = f, a.wedgeT = 0; return; }
    if ((a.wedgeT += dt) < 3) return;
    a.wedgeT = 1, a.wedged++;
    const float phi = 2.4f * float(a.wedged);
    Body& b = phys.bodies[size_t(a.body)];
    stopGait(a), b.wake(), kick(a, vec3{std::cos(phi) * 0.32f, 0.62f, std::sin(phi) * 0.32f});
    act(a, Act::LeapArms, f + vec3{0, 0.1f, 0}, 1.3f, 0.5f);
}
// A place beside somebody where one can stand; false: there is none, only the edge.
bool Stage::besides(const Actor& o, vec3 from, vec3& at) const {
    const vec3 v = foot(o);
    float best = 1e9f;
    for (int i = 0; i < 24; i++) {
        const float phi = float(i) * PI / 12, r = i & 1 ? 0.050f : 0.072f;
        const vec3 p{v.x + std::cos(phi) * r, from.y, v.z + std::sin(phi) * r};
        if (p.x < lo.x + 0.03f || p.x > hi.x - 0.03f || p.z < lo.z + 0.03f || p.z > hi.z - 0.02f) continue;
        const float g = phys.cast(p + vec3{0, 0.075f, 0}, {0, -1, 0}, 0.14f, [](int) { return true; });
        if (g < 0 || 0.075f - g > 0.012f || 0.075f - g < -0.045f) continue;                 // (it may be in the middle of a step)
        if (const float d = flat(p - from); d < best) best = d, at = p;
    }
    return best < 1e8f;
}
// Home the way they came. True as soon as it is outside.
bool Stage::withdraws(Actor& a, float dt, Fx& fx) {
    const vec3 f = foot(a);
    auto gone = [&] {
        if (std::find(storm.out.begin(), storm.out.end(), a.e.id) == storm.out.end()) storm.out.push_back(a.e.id), fx.play(Snd::Cloth, f, 0.25f, 1.2f);
        return true;
    };
    if (a.guide.kind != Guide::None) return false;
    if (site == FACTORY) {
        if (rooted(a)) return false;
        if (flat(storm.way - f) < 0.034f || f.y < -0.5f) return gone();      // (or over the edge of the bench, and across the floor of the hall)
        frees(a, dt);
        travel(a, storm.way, 0.030f, dt, fx, 0.9f);
        return false;
    }
    if (site != PIT) return true;
    // over the wall, and down on the other side
    const float k = dot(f - WALL, OUT);
    if (f.y < -0.30f || k > 0.060f) return gone();
    frees(a, dt);
    const vec3 side{f.x < WALL.x - 0.03f || f.x > WALL.x + 0.03f ? WALL.x : f.x, 0, 0};
    if (f.y > 0.6f * WALL_TOP) { scale(a, vec3{f.x, CELLAR, WALL.z + 0.080f}, false); return false; }
    const vec3 under = vec3{side.x, f.y, WALL.z - 0.056f};
    if (std::fabs(under.x - f.x) > 0.02f || under.z - f.z > 0.018f) { travel(a, under, 0.010f, dt, fx, 0.8f); return false; }
    if (!a.e.hands()) { const Actor* by = a.ledBy >= 0 ? find(a.ledBy) : nullptr; if (!by || flat(foot(*by) - f) > 0.11f) return false; }        // it waits for somebody to lift it
    scale(a, vec3{f.x, WALL_TOP, WALL.z}, false);
    return false;
}
// His hand first, wherever it can be got at; then what is his.
bool Stage::raids(Actor& a, float dt, Fx& fx) {
    Storm& q = storm;
    Will& w = a.will;
    Mind& m = a.e.mind;
    auto end = [&](float v) { came[D_RAID][v > 0]++, a.waitT = 0, w.finish(m, v); };
    if (!q.on || a.war != q.commune) { end(0); return true; }
    w.t = std::min(w.t, 20.f), w.stuck = 0;
    if (q.back) { if (withdraws(a, dt, fx)) end(0.5f); return true; }
    const vec3 f = foot(a), s = shoulder(a);
    a.waitT -= dt;
    a.wear = m.trait[COWARD] > 0.55f ? Mien::Dread : Mien::Furious, a.wearT = 0.5f;
    const Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
    const bool sharp = t && t->sharp(), hand = hand_.there && hand_.p.y - f.y < 0.16f && flat(hand_.p - f) < 0.45f;
    int by = 0, all = 0;
    for (auto& o : actors) if (o->war == q.commune && !o->e.dead) by += int(o->e.id < a.e.id), all++;
    const float phi = 6.2832f * float(by) / float(std::max(all, 1));
    if (a.warRole == War::Healer) for (auto& o : actors)
        if (o.get() != &a && o->war == q.commune && !o->e.dead && !o->held && o->e.bleeding() > 0.15f && flat(foot(*o) - f) < 0.5f) { queue(a, D_NURSE, o->e.id, -1, true, foot(*o), 0.045f); return true; }
    if (a.warRole == War::Lookout) {                               // a little apart, with its eyes on him
        const vec3 post = onFloor(q.way + vec3{0.05f, 0, 0.07f}, f);
        if (flat(post - f) > 0.05f && w.step == 0) { if (travel(a, post, 0.04f, dt, fx, 0.7f)) w.step = 1; return true; }
        a.regard = hand_.there ? hand_.p : eye, a.regardT = 0.5f;
        if (a.waitT <= 0) {
            a.waitT = 3.5f;
            act(a, hand ? Act::PointTremble : Act::Peer, a.regard, 1.2f, 1.6f);
            if (hand && q.call <= 0) { q.call = 5; speaks(a, {Move::Lead, says::Lead::Behind}, q.lead, 0.9f, fx); }
        }
        return true;
    }
    auto strike = [&](vec3 at, float hard) {
        act(a, sharp ? Act::Stab : a.warN % 3 == 2 ? Act::Push : Act::Punch, at, 1.6f, 0.45f);
        fx.play(sharp ? Snd::Stab : Snd::Slap, at, 0.45f, 0.95f + 0.05f * float(a.warN % 3));
        a.waitT = 0.7f + 0.4f * m.phys[FATIGUE], a.warN++, q.hits++, m.phys[FATIGUE] = sat(m.phys[FATIGUE] + 0.03f * hard);
        if (q.call <= 0 && a.warN % 3 == 1) { q.call = 4; speaks(a, {Move::Army, q.hits < 5 ? A_::Enemy : A_::Hit}, -1, 0.9f, fx); }
    };
    if (hand && hand_.holding != a.e.id) {
        const vec3 under = onFloor(hand_.p + vec3{std::cos(phi), 0, std::sin(phi)} * 0.026f, f);
        a.regard = hand_.p, a.regardT = 0.3f;
        if (flat(hand_.p - f) > 0.045f) { travel(a, under, 0.018f, dt, fx, 1); return true; }
        if (a.waitT > 0) return true;
        const float up = hand_.p.y - s.y;
        if (up > 0.022f && !a.air) { phys.bodies[size_t(a.body)].v.y += std::min(1.15f, std::sqrt(2 * 9.81f * (up + 0.006f))), a.waitT = 0.16f; act(a, Act::LeapArms, hand_.p, 1.4f, 0.4f); return true; }
        if (length(hand_.p - s) < 0.060f || up < 0.03f) {
            strike(hand_.p, 1), stings += (sharp ? 0.036f : 0.011f) * (0.6f + might(a));
            fluids.spray(hand_.p, normalize(s - hand_.p), 0.5f, 0.5f, sharp ? 10 : 2, 0.0009f, 0, -1);
        } else a.waitT = 0.3f;
        return true;
    }
    if (q.aim == War::Line) {                                        // the drive of the belt
        if (flat(q.mark - f) > 0.066f) frees(a, dt);
        const vec3 at = onFloor(q.mark + vec3{std::cos(phi), 0, std::sin(phi)} * 0.022f, f);
        a.regard = q.mark, a.regardT = 0.3f;
        if (flat(q.mark - f) > 0.066f) { travel(a, at, 0.018f, dt, fx, 1); return true; }
        if (a.waitT > 0) return true;
        strike(q.mark + vec3{0, 0.022f, 0}, 0.8f);
        q.jam = std::min(1.f, q.jam + 0.030f * (0.6f + might(a)) * (sharp ? 1.7f : 1.f));
        if (q.jam >= 1 && !q.done) q.done = true, fx.play(Snd::Clank, q.mark, 0.9f, 0.6f), fx.play(Snd::Crunch, q.mark, 0.6f, 0.7f), fx.haptic(0.6f, 2);
        return true;
    }
    // ---- his home. Those he keeps shut in come first
    for (int k = 0; k < 2; k++) {
        const TankPlan& tp = plan(k);
        Cage& c = cages[size_t(k)];
        if (tp.w <= 0 || c.door) continue;
        int shut = 0;
        for (auto& o : actors) shut += !o->e.dead && o->war != q.commune && std::fabs(foot(*o).x - tp.x0) < tp.w / 2 && std::fabs(foot(*o).z) < tp.d / 2 && foot(*o).y > tp.level(0) - 0.01f;
        if (!shut) continue;
        const vec3 front = onFloor({tp.x0 + 0.02f * std::cos(phi), f.y, tp.d / 2 + 0.045f + 0.01f * std::sin(phi)}, f);
        if (flat(front - f) > 0.03f) { travel(a, front, 0.02f, dt, fx, 0.9f); return true; }
        a.regard = {tp.x0, tp.level(0) + 0.04f, tp.d / 2}, a.regardT = 0.3f;
        if (a.waitT > 0) return true;
        strike(a.regard, 0.6f), fx.play(Snd::Clank, a.regard, 0.25f, 1.4f);
        c.seat = std::max(0.f, c.seat - 0.09f * (0.6f + might(a)));  // the lever gives way, a little with every blow
        if (c.seat <= 0) c.door = true, c.latched = false, c.seat = 0, q.hits += 3, fx.play(Snd::Door, a.regard, 0.6f, 1.2f), speaks(a, {Move::Save, R_::Free}, -1, 1, fx);
        return true;
    }
    for (const Feeder& d : feeders) if (d.there && d.white && *d.white > 0.3f && std::fabs(d.at.y - f.y) < 0.03f) {      // what there is to eat belongs to all of them now
        if (flat(d.at - f) > 0.040f) { travel(a, onFloor(d.at + vec3{std::cos(phi), 0, std::sin(phi)} * 0.030f, f), 0.015f, dt, fx, 0.9f); return true; }
        if (a.waitT > 0) return true;
        const float take = std::min(*d.white, 0.8f);
        *d.white -= take, a.waitT = 0.9f, q.hits++, m.eat(1.5f * take), act(a, Act::Eat, d.at, 1.2f, 0.7f), fx.play(Snd::Pour, d.at, 0.2f, 1.3f);
        for (Commune& c : communes) if (c.id == q.commune) c.store += 0.7f * take;
        return true;
    }
    // ---- nothing left but him: to the edge, and there it shows him what it thinks of him
    const vec3 edge = onFloor(vec3{clampf(eye.x, lo.x + 0.08f, hi.x - 0.08f) + 0.05f * std::cos(phi), f.y, hi.z - 0.05f}, f);
    if (flat(edge - f) > 0.05f && w.step == 0) { if (travel(a, edge, 0.03f, dt, fx, 0.8f)) w.step = 1; return true; }
    a.regard = eye, a.regardT = 0.4f;
    if (a.waitT <= 0) {
        a.waitT = 2.6f, q.hits += a.warN < 1, a.warN++;
        act(a, a.warN % 2 ? Act::ShakeFist : Act::PoundGround, eye, 1.4f, 1.8f);
        if (q.call <= 0) { q.call = 5; speaks(a, {Move::Army, a.warN % 2 ? A_::Touched : A_::Never}, -1, 1, fx); }
    }
    return true;
}

// ------------------------------------------------------------------------------------------------- to get them out
Actor* Stage::captive(Actor& a) {
    Actor* best = nullptr;
    float top = -1.2f;
    for (auto& o : actors) {
        if (o.get() == &a || o->e.dead || o->war >= 0 || o->ledBy >= 0 || o->held || o->hidden || o->pinned || o->lodger || o->place == AT_BOX || o->place == AT_PRESS || o->warT > 0 || o->guide.kind != Guide::None) continue;
        float x = 0;                                                 // one of them is enough for one of those
        for (auto& k : actors) if (k->war >= 0 && k.get() != &a && k->will.busy && k->will.now.deed == D_SAVE && k->will.now.who == o->e.id) x -= 0.6f;
        x += bond(a, o->e.id) + 0.25f * o->e.mind.show(FEAR) + 0.2f * sat(o->e.mind.starved()) - 0.9f * flat(foot(*o) - foot(a)) - (o->e.hands() ? 0.f : 0.15f);
        if (vec3 at; x > top && besides(*o, foot(a), at)) top = x, best = o.get();
    }
    return best;
}
// Does it believe him? What it has to lose here, what it knows of him, and how much of it is left that can hope.
float Stage::persuaded(const Actor& o, const Actor& by) const {
    const Mind& m = o.e.mind;
    return 0.10f + 0.55f * bond(o, by.e.id) + 0.30f * m.emo[FEAR] + 0.35f * m.belief[B_HAND_CRUEL] + 0.25f * m.belief[B_ESCAPE] + 0.20f * m.trait[TRUSTING] + (site == PIT ? 0.18f : 0.f) + 0.2f * sat(m.starved())
         - 0.70f * std::max(m.trust, 0.f) - 0.25f * m.emo[DESPAIR] - 0.15f * m.trait[COWARD] - 0.10f * m.trait[STUBBORN];
}
bool Stage::saves(Actor& a, float dt, Fx& fx) {
    Storm& q = storm;
    Will& w = a.will;
    Offer& now = w.now;
    Mind& m = a.e.mind;
    auto end = [&](float v) { came[D_SAVE][v > 0]++, a.waitT = 0, w.finish(m, v); };
    auto next = [&](float wait) { w.step++, a.waitT = wait; };
    const vec3 f = foot(a);
    w.t = std::min(w.t, 20.f), w.stuck = 0, a.waitT -= dt;
    // ---- the one who is being fetched
    if (now.thing == 1) {
        Actor* k = find(a.ledBy);
        if (!k || k->e.dead || k->held || !q.on) {                   // he who came for it is gone: it goes on by itself, if it can
            if (site == PIT && f.y > 0.6f * WALL_TOP) { if (withdraws(a, dt, fx)) end(1); return true; }
            a.ledBy = -1, a.warT = 40, a.escapee = site == FACTORY && !rooted(a), end(-0.3f);
            return true;
        }
        a.wear = m.emo[FEAR] > 0.5f ? Mien::Dread : Mien::Hopeful, a.wearT = 0.5f, m.add(HOPE, 0.02f * dt);
        if (rooted(a)) {                                             // down from the line
            a.place = AT_LOOSE, a.bolted = a.escapee = false, a.slot = -1, stopGait(a);
            Body& b = phys.bodies[size_t(a.body)];
            b.wake(), kick(a, normalize(vec3{foot(*k).x - f.x, 0, foot(*k).z - f.z}) * 0.35f + vec3{0, 0.45f, 0});
            return true;
        }
        if (withdraws(a, dt, fx)) end(1);
        return true;
    }
    if (!q.on || a.war != q.commune) { end(0); return true; }
    Actor* o = now.who >= 0 ? find(now.who) : nullptr;
    if (q.back && w.step < 3) { if (o && o->ledBy == a.e.id) o->ledBy = -1; now.who = -1, o = nullptr; if (withdraws(a, dt, fx)) end(0.3f); return true; }
    if (a.guide.kind != Guide::None) return true;
    if (f.y < -0.3f && site == PIT) { scale(a, vec3{f.x, WALL_TOP, WALL.z}, false); return true; }      // up from the floor of the cellar
    if (f.y > 0.6f * WALL_TOP && site == PIT && w.step < 3) { scale(a, vec3{f.x, 0, WALL.z - 0.072f}, false); return true; }
    if (a.warRole == War::Lookout) {
        const vec3 post = site == PIT ? vec3{WALL.x + 0.07f, f.y, WALL.z - 0.09f} : onFloor(q.way + vec3{-0.05f, 0, 0.05f}, f);
        if (flat(post - f) > 0.05f) { travel(a, post, 0.03f, dt, fx, 0.7f); return true; }
        a.regard = hand_.there ? hand_.p : eye, a.regardT = 0.5f;
        if (a.waitT <= 0) { a.waitT = 4, act(a, Act::Peer, a.regard, 1.2f, 2); if (hand_.there && flat(hand_.p - f) < 0.35f && q.call <= 0) { q.call = 6; speaks(a, {Move::Save, R_::Quick}, -1, 0.9f, fx); } }
        return true;
    }
    if (o && (o->e.dead || o->held || o->hidden || (w.step >= 3 && o->ledBy != a.e.id))) { if (o->ledBy == a.e.id) o->ledBy = -1; o = nullptr, now.who = -1, w.step = 0; }
    if (!o && w.step >= 3) {                                         // it is outside: once more, or home
        q.freed++, rescued_++, w.step = 0, now.who = -1;
        if (q.freed >= std::max(2, q.men)) q.done = true;
        return true;
    }
    if (!o) {
        o = captive(a);
        if (!o) { if (withdraws(a, dt, fx)) end(0.2f); return true; }
        now.who = o->e.id, w.step = 0, a.warN = 0;
    }
    const vec3 v = foot(*o);
    a.regard = eyesOf(*o), a.regardT = 0.4f;
    if (w.step < 3 && flat(v - f) > (rooted(*o) ? 0.085f : 0.060f)) {
        vec3 at;
        if (!besides(*o, f, at)) { now.who = -1, w.step = 0; return true; }
        frees(a, dt), travel(a, at, 0.012f, dt, fx, 1);
        return true;
    }
    switch (w.step) {
        case 0:                                                      // who he is, and what he wants
            if (a.waitT > 0) break;
            if (!speaks(a, {Move::Save, R_::Call}, o->e.id, 0.7f, fx) && (a.waitT = 0.5f, a.warN++ < 6)) break;
            act(a, Act::Beckon, eyesOf(*o), 1.2f, 1.6f), o->regard = eyesOf(a), o->regardT = 3, a.warN = 0, next(3.2f);
            break;
        case 1: {                                                    // it weighs it up; every reason he gives has to be one that is true of it
            if (a.waitT > 0) break;
            const float x = persuaded(*o, a) + 0.14f * float(a.warN);
            if (x > 0.52f) {
                if (!speaks(*o, {Move::SaveBack, says::SaveBack::Go}, a.e.id, 0.7f, fx) && a.hushed++ < 6) { a.waitT = 0.4f; break; }      // it says yes, as soon as it can make itself heard
                a.hushed = 0, next(1.2f);
                break;
            }
            const bool tried = a.warN >= 3;
            if (tried && bond(a, o->e.id) < 0.30f && m.trait[DOMINANT] + 0.5f * m.trait[STUBBORN] < 0.85f) {      // it does not want to
                refusedHelp_++, o->warT = 90, o->regardT = 0, now.who = -1, w.step = 0;
                break;
            }
            if (tried) { speaks(a, {Move::Save, R_::Force}, o->e.id, 0.9f, fx), o->e.mind.add(FEAR, 0.2f), next(1); break; }
            const Mind& k = o->e.mind;
            const int say = o->e.bleeding() > 0.12f && !(o->said_ & 1) ? R_::Hurt : k.starved() > 0.4f && !(o->said_ & 2) ? R_::Food : site == PIT && !(o->said_ & 4) ? R_::Dumped : site == FACTORY && !(o->said_ & 8) ? R_::Boxed
                : a.visits > 0 && !(o->said_ & 16) ? R_::Same : !(o->said_ & 32) ? R_::Friends : R_::Free;
            if (!speaks(a, {Move::Save, say}, o->e.id, 0.7f, fx) && a.hushed++ < 6) { a.waitT = 0.6f; break; }      // everybody shouts at once: in the end he shows it with his hands
            a.hushed = 0;
            o->said_ |= uint8_t(say == R_::Hurt ? 1 : say == R_::Food ? 2 : say == R_::Dumped ? 4 : say == R_::Boxed ? 8 : say == R_::Same ? 16 : 32);
            act(a, a.warN % 2 ? Act::HandOnChest : Act::Point, a.warN % 2 ? eyesOf(*o) : q.way, 1.1f, 1.8f), a.warN++, argued_++, a.waitT = 3.4f;
            break;
        }
        case 2: {                                                    // hand in hand, or by the scruff of its neck
            if (a.waitT > 0) break;
            o->ledBy = a.e.id, o->will.drop();
            Offer k;
            k.deed = D_SAVE, k.who = -1, k.thing = 1, k.at = v, k.reach = 1, k.value = 1, k.meant = true;
            o->will.begin(k), closer(a, *o, 0.08f), next(0);
            break;
        }
        default: {
            // it has let go of him and does something else: he takes its hand once more, twice; then it stays where it wants to be
            if (o->guide.kind == Guide::None && !(o->will.busy && o->will.now.deed == D_SAVE && o->will.now.thing == 1)) {
                if (o->will.busy && pressing(o->will.now.deed) && w.t < 12) { a.regard = eyesOf(*o); break; }
                o->ledBy = -1;
                if (a.hushed++ < 3 && flat(v - f) < 0.5f) { w.step = 2, w.t = 0, a.waitT = 0.4f; break; }
                o->warT = 90, now.who = -1, w.step = 0;
                break;
            }
            const vec3 to = site == PIT ? vec3{WALL.x, v.y, WALL.z - 0.056f} : q.way;
            const bool climbs = o->guide.kind != Guide::None, weak = !o->e.hands() || o->e.blood < 0.6f || o->lying;
            if (climbs) {                                            // from below, from above: with a hand on it all the time
                if (a.waitT <= 0) { a.waitT = 4.5f; speaks(a, {Move::Save, o->guide.phase < 1 ? R_::Climb : o->guide.phase == 1 ? R_::Grab : R_::Pull}, o->e.id, 0.8f, fx); }
                act(a, Act::Push, restToWorld(*o, {0, 20, -8}), 1.3f, 0.3f);
                break;
            }
            if (v.y < -0.3f || (site == PIT && v.y > 0.6f * WALL_TOP)) { if (withdraws(a, dt, fx)) end(1); break; }
            if (flat(v - f) > 0.075f && flat(to - f) < flat(to - v)) { a.regard = eyesOf(*o); if (a.waitT <= 0) { a.waitT = 5; speaks(a, {Move::Save, R_::Behind}, o->e.id, 0.8f, fx), act(a, Act::Beckon, eyesOf(*o), 1.2f, 1.2f); } break; }
            // it goes ahead, but not where the other one has to go up: there it steps aside for him
            const bool room = site != PIT || flat(to - v) > 0.10f;
            travel(a, onFloor(room ? lerp(v, to, 0.05f) + normalize(vec3{to.x - v.x + 1e-4f, 0, to.z - v.z}) * 0.045f : to + vec3{v.x > to.x ? -0.058f : 0.058f, 0, -0.006f}, f), room ? 0.02f : 0.012f, dt, fx, 0.8f);
            // it lies there and will not get up by itself: with a hand under its arms it does
            if (o->lying && flat(v - f) < 0.10f && o->gait.kind == Gait::None && o->gait.rest <= 0 && o->gait.daze <= 0 && able(*o)) { act(a, Act::Haul, shoulder(*o), 1.4f, 0.6f), rise(*o, fx); break; }
            if (o->gait.kind == Gait::Rise) break;
            if (weak && flat(v - f) < 0.075f) { act(a, Act::Haul, shoulder(*o), 1.4f, 0.3f); if (flat(to - v) > (o->lying ? 0.075f : 0.02f)) tug(*o, normalize(vec3{to.x - v.x, 0, to.z - v.z}) * 0.055f, dt); }
            break;
        }
    }
    return true;
}

// ------------------------------------------------------------------------------------------------- between the places
// Out there life goes on while he is at work: they walk, meet, plan.
void Stage::afar(float dt, Fx& fx) {
    afar_ = true, watcher = {0, 900, 0};
    for (auto& a : actors) a->breath = 9;                            // (those in his home are as he has left them)
    roam(dt, fx), community(dt, fx), storming(dt, fx);
    for (auto& a : actors) a->breath = 0;
    afar_ = false;
}
void Game::campaigns(float dt, Fx& fx) {
    // ---- who is where, as far as word of it gets out
    if ((heldT_ -= dt) <= 0) {
        heldT_ = 2, home.held_.clear();
        for (Stage* s : {&factory, &pit}) for (auto& a : s->actors)
            if (!a->e.dead && !a->hidden && a->war < 0) home.held_.push_back({a->e.id, uint8_t(s->site), sat(a->e.mind.emo[FEAR] + a->e.bleeding() + 0.5f * a->e.mind.starved())});
    }
    // ---- the belt will not turn until somebody has seen to the drive
    static const vec3 DRIVE = BELT_END - vec3{-0.6f, 0, 0.8f} * 0.045f - vec3{0, BELT_END.y - 0.001f, 0};
    if (jam_ > 0) {
        bool near = false;
        for (auto& a : factory.actors) near |= a->war >= 0 && !a->e.dead && !a->held && flat(factory.foot(*a) - DRIVE) < 0.08f;
        const bool mends = site_ == FACTORY && hand_.there && !ghost_ && !held.kind && flat(hand_.p - DRIVE) < 0.07f && hand_.p.y < 0.12f;
        if (!near) jam_ -= dt * (mends ? 6.f : 1.f);
        if (mends && int(jam_ * 0.5f) != int((jam_ + dt * 6) * 0.5f)) fx.play(Snd::Clank, DRIVE, 0.35f, 1.1f), fx.haptic(0.3f, 1);
        if (jam_ <= 0) jam_ = 0, fx.play(Snd::PowerOn, DRIVE, 0.6f, 1.1f);
    }
    for (Commune& c : home.communes) {
        War& w = c.war;
        if (w.aim == War::Player) continue;
        Stage& s = w.aim == War::Pit ? pit : factory;
        if (w.step == War::Wait) {
            if (s.storm.on || (w.aim != War::Pit && (phase != Phase::Work || clock < 15 || dark_.left > 0))) continue;
            s.storm = {}, s.storm.on = true, s.storm.aim = w.aim, s.storm.commune = c.id, s.storm.lead = w.lead, s.storms_++;
            s.storm.way = w.aim == War::Pit ? vec3{WALL.x, 0, WALL.z} : GAP_, s.storm.mark = DRIVE;
            w.step = War::Strike, w.t = 0, raidT_ = 6, raidAt_ = s.site;
            for (War::Man& m : w.men) m.in = false;
        }
        if (w.step != War::Strike) continue;
        if (!s.storm.on || s.storm.commune != c.id) { w.step = War::Back, w.t = 0; continue; }
        if (w.aim == War::Pit) pitAwake_ = std::max(pitAwake_, 2.f);
        // one after the other: through the gap between the crates, or up out of the cellar
        if ((s.storm.wait -= dt) <= 0) for (War::Man& m : w.men) {
            if (m.in) continue;
            m.in = true, s.storm.wait = 1.4f;
            const auto it = std::find_if(home.rovers.begin(), home.rovers.end(), [&](auto& a) { return a->e.id == m.id; });
            if (it == home.rovers.end() || (*it)->e.dead) continue;
            auto up = std::move(*it);
            home.rovers.erase(it);
            const float x = 0.018f * (float(m.id % 5) - 2);
            up->place = w.aim == War::Pit ? AT_PIT : AT_LOOSE, up->war = c.id, up->warRole = m.role, up->tour.path.clear(), up->tour.step = 0, up->escapee = up->bolted = false, up->ledBy = -1, up->talking = -1;
            Actor& a = s.spawn(std::move(up), w.aim == War::Pit ? vec3{WALL.x + x, CELLAR + 0.002f, WALL.z + 0.080f} : GAP_ + vec3{0, 0.001f, 0.004f}, w.aim == War::Pit ? PI : 0);
            s.repaint(a, fx), fx.play(Snd::Scratch, s.foot(a), 0.2f, 0.9f), a.e.mind.phys[AWAKE] = 1;
            break;
        }
        if (s.storm.done && w.aim == War::Line && !w.stopped) w.stopped = true, jam_ = JAM, raidT_ = 6, raidAt_ = FACTORY;
        w.hits = s.storm.hits;
    }
    // ---- and those who are outside again
    for (Stage* s : {&factory, &pit}) while (!s->storm.out.empty()) { const int id = s->storm.out.back(); s->storm.out.pop_back(); outside(*s, id, fx); }
    // ---- what they do to his hand
    float& got = stage().stings;
    if (got > 0) sore_ += got, raw_ = 1, fx.haptic(sat(0.4f + 3 * got), 1), got = 0;
    sore_ = std::max(0.f, sore_ - dt / 260), numb_ = std::max(0.f, numb_ - dt), raidT_ = std::max(0.f, raidT_ - dt), raw_ = std::max(0.f, raw_ - 1.5f * dt);
    if (sore_ >= 1) {                                                // it hurts too much: he pulls it away, and has it seen to
        sore_ = 0.35f, numb_ = 6, charge(DRESSING), fx.haptic(1, 3), fx.play(Snd::Slap, ear, 0.5f, 0.6f);
        if (held.kind) drop({}, fx);
        tool = T_HAND, touches.clear();
    }
}
// Out of the works or the pit, and into the world.
void Game::outside(Stage& s, int id, Fx& fx) {
    Actor* o = s.find(id);
    if (!o || o->held) return;
    auto up = s.take(id);
    Actor& a = *up;
    if (a.tile >= 0) tiles.drop(a.tile), a.tile = -1;
    const bool man = a.war >= 0;
    Commune* c = nullptr;
    for (Commune& k : home.communes) if (k.id == s.storm.commune) c = &k;
    a.place = AT_HOME, a.escapee = a.bolted = a.lodger = false, a.ledBy = -1, a.order = {}, a.slot = -1;
    a.tour.at = poi::NODE[home.crossing(vec3{-90.2f, -2.5f, -31})], a.tour.path.clear(), a.tour.step = 0;
    if (!man) {
        freed_++;
        const Actor* l = c ? home.someone(c->lead) : nullptr;
        const bool theirs = c && c->scale == Commune::House && roomFor() > 0;      // his table is where they live
        a.homeOwned = false, a.tour.den = theirs ? int16_t(-1) : l && l->tour.den >= 0 ? l->tour.den : int16_t(a.e.id * 7919 % poi::OUTSIDE), a.tour.leg = Tour::Out;
        a.e.mind.add(RELIEF, 0.8f), a.e.mind.add(JOY, 0.5f), a.e.mind.add(HOPE, 0.6f), a.e.mind.belief[B_ESCAPE] = 1, a.e.mind.feel(S_RESCUED, 1);
        if (c) c->war.freed.push_back(id);
    } else a.tour.leg = Tour::War;
    home.turnBack(a), home.rovers.push_back(std::move(up));
    if (!man) home.befalls(*home.rovers.back(), T_::Rescued, 0.9f, 3);
    (void)fx;
}
// The day at the works is over: whoever is still in there gets out as best he can.
void Game::pullOut(Fx& fx) {
    if (!factory.storm.on) return;
    std::vector<int> ids;
    for (auto& a : factory.actors) if ((a->war >= 0 || a->ledBy >= 0) && !a->e.dead && !a->held) ids.push_back(a->e.id);
    for (int id : ids) outside(factory, id, fx);
    factory.storm.on = false;
}
