// Two of them talking. A conversation is one thing that belongs to both: they take turns, every sentence is a move with a
// meaning (audio/moves.h), the answer is chosen from the answers that meaning allows by what the listener feels, knows and
// wants, and what has been said takes effect: they learn, believe, trust, hand things over, go where they were told to go
// and do together what they agreed on. Whoever was lied to finds out when it gets there.
#include "game/stage.h"

using namespace mind;
using namespace will;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static float worth(vec2 purse, float rate) { return purse.x * rate + purse.y; }

namespace P = says::Propose;
namespace N_ = says::News;
namespace S_ = says::State;
namespace G = says::AskItem;
enum Spot { HERE, THERE, UP, DOWN, LADDER, ROOM, DOOR, CORNER, DISH, GLASS, TURF, DRAIN, LIFT, PRESS, WALL, HOLE, BELT, TABLE, BOX, DESK, BLOOD, DEAD };

// ------------------------------------------------------------------------------------------------- what is known
static int relation(const Actor& me, const Actor& you) {
    const Relation* r = me.e.mind.knows(you.e.id);
    if (!r || r->known < 0.12f) return says::Hail::Stranger;
    if (r->like < -0.35f) return says::Hail::Foe;
    if (r->trust.tie >= Tie::Family) return says::Hail::Family;
    return r->trust.tie >= Tie::Friend || r->bond > 0.45f ? says::Hail::Friend : says::Hail::Mate;
}
// How it is, if it says the truth.
int Stage::condition(const Actor& a) {
    const Mind& m = a.e.mind;
    const Eraser& e = a.e;
    if (e.bleeding() > 0.18f) return S_::Bleeding;
    if (m.painTotal() > 0.32f) return S_::Pain;
    if (m.emo[GRIEF] > 0.35f) return S_::Grief;
    if (std::max(m.emo[FEAR], m.emo[PANIC]) > 0.42f) return S_::Scared;
    if (e.naked() || m.emo[SHAME] > 0.45f) return S_::Ashamed;
    if (std::max(m.emo[ANGER], m.emo[RAGE]) > 0.38f) return S_::Angry;
    if (e.ill > 0.3f || m.phys[INFECTION] > 0.35f) return S_::Sick;
    if (m.emo[SADNESS] > 0.40f) return S_::Sad;
    if (m.high > 0.25f) return S_::High;
    if (m.need[N_FOOD] > 0.60f) return S_::Hungry;
    if (m.emo[JOY] > 0.40f) return S_::Great;
    if (m.phys[SLEEPDEBT] > 0.65f) return S_::Sleepy;
    if (m.phys[FATIGUE] > 0.60f) return S_::Tired;
    if (m.emo[LONELY] > 0.45f) return S_::Lonely;
    if (m.emo[BOREDOM] > 0.45f) return S_::Bored;
    if (e.old()) return S_::Old;
    return S_::Fine;
}
// How it seems to be to somebody who stands before it: what shows, and what it has said about itself.
int Stage::looksLike(const Actor& me, const Actor& o) {
    const Glimpse* g = me.regards(o.e.id);
    if (!g) return S_::Fine;
    if (g->wound > 0.45f) return S_::Bleeding;
    if (g->hurt > 0.5f) return S_::Pain;
    if (g->sad > 0.7f) return g->doing == Glimpse::Mourns ? S_::Grief : S_::Sad;
    if (g->afraid > 0.5f) return S_::Scared;
    if (g->bare) return S_::Ashamed;
    if (g->angry > 0.5f) return S_::Angry;
    if (g->sad > 0.45f) return S_::Sad;
    if (g->hungry > 0.3f) return S_::Hungry;
    if (g->glad > 0.5f) return S_::Great;
    if (g->weak > 0.6f) return S_::Sick;
    return S_::Fine;
}
// Which entry of the list of things that happen to one; -1: nothing worth telling.
int Stage::pastOf(const Memory& k) {
    namespace X = says::Past;
    const int by = k.who >= 0 ? 0 : 1;
    if (k.who < -1 && k.what != S_FRIEND_DEAD && k.what != S_SEE_DEATH && k.what != S_FLY_PECK && k.what != S_NOT_CHOSEN && k.what != S_LIFT_REJECT && k.what != S_PROMISE && k.what != S_FALL && k.what != S_WON_FIGHT && k.what != S_ESCAPED) return -1;      // nobody did it
    switch (k.what) {
        case S_PUNCHED: return X::HitThem + by;
        case S_ROBBED: return X::RobbedThem + by;
        case S_SLEEVE_OFF: case S_HUMILIATED: return X::StrippedThem + by;
        case S_CUT: case S_KNIFE_CUT: return X::CutThem + by;
        case S_TEAR: return X::TornThem + by;
        case S_THROWN: return X::ThrownThem + by;
        case S_PINNED: return X::PinnedThem + by;
        case S_SHOT: return X::ShotThem + by;
        case S_STABBED: return X::StabbedThem + by;
        case S_PUSHED: return X::PushedThem + by;
        case S_BURGLED: return k.who >= 0 ? X::BurgledThem : X::BurgledUnknown;
        case S_EYE_LOST: return X::BlindedThem + by;
        case S_BETRAYED: return X::BetrayedThem + by;
        case S_MOCKED: return X::MockedThem + by;
        case S_STROKE: return X::StrokedThem + by;
        case S_NURSED: case S_DRESSED_WOUND: return X::TreatedThem + by;
        case S_GIFT: return X::ClothedThem + by;
        case S_RESCUED: case S_HELPED: return X::SavedThem + by;
        case S_FRIEND_DEAD: return X::LostFriend;
        case S_SEE_DEATH: return X::SawDeath;
        case S_FLY_PECK: return X::Pecked;
        case S_NOT_CHOSEN: case S_LIFT_REJECT: case S_PROMISE: return X::Rejected;
        case S_FALL: return X::Fell;
        case S_WON_FIGHT: return X::Won;
        case S_ESCAPED: return X::Fled;
        default: return -1;
    }
}
static bool goodPast(int k) { return (k >= says::Past::FedThem && k <= says::Past::SavedUnknown) || k == says::Past::Won || k == says::Past::Fled; }
static bool namedPast(int k) { return k < says::Past::LostFriend && k % 3 == 0; }

// The word for a place, as the speaker would put it.
int Stage::placeOf(vec3 p, const Actor& me) const {
    const vec3 f = foot(me);
    if (length(p - f) < 0.055f) return HERE;
    if (site == HOME) if (const int k = storeyOf(p), my = storeyOf(f); k >= 0 && my >= 0 && k != my) return k > my ? UP : DOWN;
    return placeName(p, -1);
}
// The same, whoever says it. but: whose own body there does not count.
int Stage::placeName(vec3 p, int but) const {
    if (site == HOME) {
        const int k = storeyOf(p);
        if (k < 0) return DESK;
        const TankPlan& tp = planAt(p);
        if (tp.room(p)) return ROOM;
        if (feederAt(p).there && k == 0 && flat(p - feederAt(p).at) < 0.06f) return DISH;
        for (auto& a : actors) if (owns(*a, p, 0.05f)) return TURF;
        for (const Ladder& l : tp.ladders) if (l.from == k && std::fabs(l.x - p.x) < 0.03f && p.z < -tp.d / 2 + 0.05f) return LADDER;
        if (std::fabs(p.x - tp.x0) > tp.w / 2 - 0.045f) return CORNER;
        if (p.z > tp.d / 2 - 0.04f) return std::fabs(p.x - tp.x0) < 0.04f && k == 0 ? DOOR : GLASS;
    } else if (site == PIT) {
        if (flat(p - vec3{0.02f, 0, -0.24f}) < 0.09f) return DRAIN;
        if (flat(p - vec3{0.47f, 0, -0.30f}) < 0.14f) return LIFT;
        if (flat(p - vec3{-0.455f, 0, -0.235f}) < 0.15f) return PRESS;
        for (auto& a : actors) if (a->e.dead && a->e.id != but && flat(foot(*a) - p) < 0.06f) return DEAD;
        for (auto& a : actors) if (owns(*a, p, 0.05f)) return TURF;
        if (std::fabs(p.x) > 1.46f || p.z < -0.5f) return WALL;
    } else {
        if (boxR > 0 && flat(p - boxAt) < 0.10f) return BOX;
        if (flat(p) < 0.08f && p.y > 0.02f) return TABLE;
        if (p.x < -0.10f && p.y > 0.02f) return BELT;
    }
    return THERE;
}
// ----------------------------------------------------------------------------------------------- plans for two
bool Stage::feasible(Actor& a, Actor& o, int plan, int& who) {
    const vec3 f = foot(a);
    const bool line = rooted(a), fit = (corners(a) || a.e.hands()) && (corners(o) || o.e.hands());
    const int my = storeyOf(f);
    vec3 at;
    who = -1;
    auto foe = [&](bool rich) {
        float top = 0.30f;
        for (const Relation& r : a.e.mind.relations) {
            if (r.id == o.e.id) continue;
            Actor* x = find(r.id);
            if (!x || x->e.dead || x->held || x->hidden || way(f, foot(*x)) > 1.2f || bond(o, r.id) > 0.3f) continue;
            const float s = rich ? 0.3f * worth(x->purse, 3) - 0.4f * r.like : -r.like;
            if (s > top && (!rich || worth(x->purse, 3) > 0.3f)) top = s, who = r.id;
        }
        return who >= 0;
    };
    if (line) return plan == P::Gang || (plan == P::Beg && hand_.there) || (plan == P::Escape && boltT <= 0 && !a.pinned);
    if (!fit) return plan == P::Gang || plan == P::Share || plan == P::Nap;
    switch (plan) {
        case P::Stroll: case P::Explore: return site != HOME || my >= 0;
        case P::Climb: return site == HOME && my >= 0 && planAt(f).floors > my + 1 && a.e.hands() && o.e.hands();
        case P::Eat: return findFor(a, says::AskWhere::Food, -1, at);
        case P::Nap: return !a.e.mind.painTotal() || a.e.mind.painTotal() < 0.3f;
        case P::Play: return findFor(a, says::AskWhere::Toy, -1, at) || a.e.mind.emo[JOY] > 0.3f;
        case P::Hide: return hand_.there || a.e.mind.emo[FEAR] > 0.35f;
        case P::Escape: return site != HOME || my >= 0;
        case P::Attack: return a.e.hands() && foe(false);
        case P::Rob: return a.e.hands() && foe(true);
        case P::Rescue:
            for (auto& x : actors)
                if (x.get() != &a && x.get() != &o && !x->e.dead && !x->held && (x->pinned || x->dying > 0 || x->e.bleeding() > 0.25f || x->e.mind.out()) && (bond(a, x->e.id) > 0.1f || a.e.mind.trait[EMPATHY] > 0.5f)) { who = x->e.id; return true; }
            for (auto& x : actors) if (Actor* v = victimOf(*x); v && v != &a && v != &o && x.get() != &o && x.get() != &a) { who = v->e.id; return true; }
            return false;
        case P::Board: return boxR > 0;
        case P::Beg: return hand_.there && a.e.hands();
        case P::Share: return worth(a.purse, 3) > 0.4f || worth(o.purse, 3) > 0.4f;
        case P::Guard: return a.turf.on || o.turf.on || site == PIT;
        case P::Gang: return a.gang < 0 || a.gang != o.gang;
        case P::Door: return site == HOME && my >= 0;
        case P::Dress: return (a.e.openWounds() > 0 && o.e.hands() > 0 && (!o.e.naked() || o.rag >= 0)) || (o.e.openWounds() > 0 && a.e.hands() > 0 && (!a.e.naked() || a.rag >= 0));
    }
    return false;
}
// How much that plan pulls at it, about 0..1, and what speaks against it.
float Stage::keen(const Actor& a, const Actor& with, int plan, int who, int& why) const {
    namespace D = says::Decline;
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    auto E = [&](Emo t) { return m.emo[t]; };
    const Relation* r = m.knows(with.e.id);
    const float like = r ? r->like : 0, love = r ? r->bond : 0;
    float s = 0.18f + 0.42f * like + 0.45f * love + 0.16f * (T(TRUSTING) - 0.5f) + 0.14f * T(SOCIAL) + 0.2f * m.social;
    float x = 0;
    int no = D::Dull;
    switch (plan) {
        case P::Stroll: x = 0.35f + 0.4f * E(BOREDOM) + 0.3f * T(VIGOUR) - 0.4f * T(LAZY) - 0.5f * m.phys[FATIGUE]; no = m.phys[FATIGUE] > 0.5f || T(LAZY) > 0.6f ? D::Tired : D::Dull; break;
        case P::Explore: x = 0.2f + 0.6f * T(CURIOUS) + 0.3f * E(BOREDOM) - 0.45f * T(COWARD) - 0.3f * T(LAZY); no = T(COWARD) > 0.5f ? D::Scared : D::Dull; break;
        case P::Climb: x = 0.25f + 0.4f * T(AGILE) + 0.3f * E(BOREDOM) - 0.45f * T(COWARD) - 0.4f * m.phys[FATIGUE]; no = T(COWARD) > 0.5f ? D::Scared : D::Tired; break;
        case P::Eat: x = 0.35f + 0.8f * m.need[N_FOOD] + 0.3f * E(CRAVING); no = D::Busy; break;
        case P::Nap: x = 0.7f * m.phys[SLEEPDEBT] + 0.5f * m.phys[FATIGUE] + 0.3f * T(LAZY); no = D::Dull; break;
        case P::Play: x = 0.25f + 0.5f * E(BOREDOM) + 0.35f * T(HUMOUR) - 0.3f * sat((a.e.months - 24) / 24); no = E(SADNESS) > 0.35f ? D::Sad : D::Dull; break;
        case P::Hide: x = 0.2f + 0.8f * E(FEAR) + 0.3f * T(COWARD) - 0.3f * T(BRAVADO); no = D::Hopeless; break;
        case P::Escape: x = 0.8f * m.need[N_FREEDOM] + 0.4f * m.belief[B_ESCAPE] - 0.35f * T(COWARD) - 0.3f * T(DUTIFUL) - 0.4f * E(DESPAIR); no = E(DESPAIR) > 0.4f ? D::Hopeless : T(DUTIFUL) > 0.6f ? D::Forbidden : D::Scared; break;
        case P::Attack: case P::Rob: {
            const Relation* v = m.knows(who);
            x = 0.15f + (v ? -0.8f * v->like - 0.6f * v->bond - 0.5f * v->fear * T(COWARD) : 0.f) + 0.35f * T(CRUEL) + 0.25f * E(ANGER) - 0.6f * T(EMPATHY) + (plan == P::Rob ? 0.45f * T(GREED) : 0.25f * T(DOMINANT));
            no = v && v->fear > 0.45f ? D::Scared : T(EMPATHY) > 0.5f || (v && v->like > 0.1f) ? D::Wrong : D::Hopeless;
            break;
        }
        case P::Rescue: { const Relation* v = m.knows(who); x = 0.1f + 0.8f * T(EMPATHY) + (v ? 0.7f * v->like + 0.8f * v->bond : 0.f) - 0.4f * T(COWARD) - 0.4f * T(SELFISH); no = T(COWARD) > 0.5f ? D::Scared : D::Dull; break; }
        case P::Board: x = 0.4f + 0.7f * m.belief[B_SHIP] * m.need[N_SHIPPING] - (m.contrary ? 1.5f : 0.f) - 0.3f * T(COWARD); no = m.contrary ? D::Wrong : D::Forbidden; break;
        case P::Beg: x = 0.3f + 0.5f * m.belief[B_HAND_KIND] + 0.4f * E(FEAR) - 0.6f * T(PRIDE); no = T(PRIDE) > 0.5f ? D::Wrong : D::Hopeless; break;
        case P::Share: x = worth(a.purse, 3) > worth(with.purse, 3) ? 0.6f * T(EMPATHY) + 0.4f * love - 0.8f * T(GREED) : 1.f; no = D::Distrust; break;
        case P::Guard: x = 0.35f + 0.4f * T(DUTIFUL) + 0.4f * m.mood[FEAR] - 0.4f * T(LAZY); no = D::Tired; break;
        case P::Gang: x = 0.25f + 0.4f * T(SOCIAL) + 0.4f * m.mood[FEAR] + (r ? 0.4f * r->respect : 0.f) - 0.35f * T(PRIDE); no = T(SOCIAL) < 0.35f ? D::Alone : D::Distrust; break;
        case P::Door: x = 0.3f + 0.5f * T(CURIOUS) + 0.4f * m.need[N_FREEDOM] - 0.3f * T(COWARD); no = D::Forbidden; break;
        case P::Dress: x = a.e.openWounds() > 0 ? 0.9f : 0.2f + 0.7f * T(EMPATHY) + 0.5f * love - 0.4f * T(SHAMEFUL); no = D::Busy; break;
    }
    if (like < -0.3f) no = D::Dislike;
    else if (T(TRUSTING) < 0.3f && like < 0.1f && (plan == P::Gang || plan == P::Share || plan == P::Escape || plan == P::Eat)) no = D::Distrust;
    else if (m.painTotal() > 0.35f && plan != P::Dress && plan != P::Nap) no = D::Hurts, x -= 0.35f;
    else if (E(GRIEF) > 0.5f) no = D::Sad, x -= 0.4f;
    why = no;
    return s + 0.62f * x;
}
// They have shaken hands on it.
void Stage::together(Actor& a, Actor& o, int plan, int who, Fx& fx) {
    const vec3 f = foot(a), g = foot(o);
    vec3 at;
    a.think = o.think = 0;
    const int ca = a.will.chained, co = o.will.chained;
    auto both = [&](Deed d, int whom, int thg, vec3 pa, vec3 po, float reach) { queue(a, d, whom, thg, true, pa, reach), queue(o, d, whom, thg, true, po, reach); };
    closer(a, o, 0.03f);
    switch (plan) {
        case P::Climb: {
            const TankPlan& tp = planAt(f);
            const int k = std::min(storeyOf(f) + 1, tp.floors - 1);
            const float x = tp.x0 + a.e.mind.why.range(-0.3f, 0.3f) * tp.w;
            both(D_WANDER, -1, -1, {x - 0.025f, tp.level(k), 0.01f}, {x + 0.025f, tp.level(k), 0.02f}, 0.03f);
            break;
        }
        case P::Eat:
            for (Actor* x : {&a, &o}) if (findFor(*x, says::AskWhere::Food, -1, at)) {
                const bool dish = feederAt(foot(*x)).there && flat(at - feederAt(foot(*x)).at) < 0.01f;
                queue(*x, dish ? D_SEEK : D_EAT, -1, -1, true, dish ? at + vec3{-0.004f, 0, 0.012f} : at, 0.042f);
            }
            break;
        case P::Nap: both(D_SLEEP, -1, -1, f, g, 1); break;
        case P::Hide: both(D_HIDE, -1, -1, refuge(a, threat_ ? hand_.p : eye), refuge(o, threat_ ? hand_.p : eye), 0.03f); break;
        case P::Escape: {
            for (Actor* x : {&a, &o}) x->e.mind.belief[B_ESCAPE] = sat(x->e.mind.belief[B_ESCAPE] + 0.12f);
            if (site == HOME && cageAt(f).door) { const float z = planAt(f).d / 2 + 0.05f; both(D_ESCAPE, -1, -1, {f.x, f.y, z}, {g.x, g.y, z}, 0.012f); }
            else if (rooted(a)) for (Actor* x : {&a, &o}) queue(*x, D_BOLT, -1, -1, true, foot(*x) + (x->place == AT_BELT ? vec3{-0.06f, 0, 0.08f} : vec3{-0.02f, 0, 0.045f}), 0.03f);
            else if (site == PIT) { const vec3 w = a.e.mind.why.due(0.5f) ? vec3{0, 0, -0.585f} : vec3{0.47f, 0, -0.30f}; both(D_ESCAPE, -1, -1, w, w + vec3{0.05f, 0, 0}, 0.05f); }
            else both(D_PLOT, -1, -1, f, g, 1);
            break;
        }
        case P::Attack: case P::Rob:
            if (who >= 0) if (Actor* v = find(who)) both(plan == P::Rob ? D_ROB : D_FIGHT, who, -1, foot(*v), foot(*v), 0.036f);
            break;
        case P::Rescue:
            if (Actor* v = who >= 0 ? find(who) : nullptr) {
                Actor* bad = nullptr;
                for (auto& x : actors) if (victimOf(*x) == v) bad = x.get();
                if (bad && bad != &a && bad != &o) both(D_FIGHT, bad->e.id, -1, foot(*bad), foot(*bad), 0.034f);
                else both(v->tied() ? D_FREE : D_ATTEND, who, -1, foot(*v), foot(*v), 0.042f);
            }
            break;
        case P::Board: both(D_BOARD, -1, -1, boxFront, boxFront, 0.026f); break;
        case P::Beg: both(boxR > 0 ? D_APPEAL : D_BEG, -1, -1, f, g, 1); break;
        case P::Share: {
            Actor &rich = worth(a.purse, 3) > worth(o.purse, 3) ? a : o, &poor = &rich == &a ? o : a;
            pay(rich, poor, 0.5f * (worth(rich.purse, 3) - worth(poor.purse, 3))), closer(a, o, 0.05f);
            break;
        }
        case P::Guard: {
            Actor &w = a.e.mind.phys[FATIGUE] < o.e.mind.phys[FATIGUE] ? a : o, &n = &w == &a ? o : a;      // the fresher one stands guard
            queue(n, D_SLEEP, -1, -1, true, foot(n), 1), queue(w, D_HOLD, -1, -1, true, foot(n) + normalize(foot(w) - foot(n) + vec3{1e-4f, 0, 0}) * 0.05f, 0.03f);
            pledge(w, n, Pact::Guard, 90);
            break;
        }
        case P::Gang: {
            Actor& l = a.e.mind.trait[DOMINANT] >= o.e.mind.trait[DOMINANT] ? a : o;
            const int g0 = l.gang >= 0 && l.gang != a.e.id && l.gang != o.e.id ? l.gang : l.e.id;
            a.gang = o.gang = g0, a.will.chained = o.will.chained = 0, truce(a, o, 300), pledge(a, o, Pact::Help, 600), pledge(o, a, Pact::Help, 600), feel(a, S_GANG, 1, o.e.id), feel(o, S_GANG, 1, a.e.id);
            break;
        }
        case P::Door: { const vec3 d{planAt(f).x0, planAt(f).level(std::max(storeyOf(f), 0)), planAt(f).d / 2 - 0.016f}; both(D_EXPLORE, -1, 303, d + vec3{-0.02f, 0, 0}, d + vec3{0.02f, 0, 0}, 0.036f); break; }
        case P::Dress: {
            const bool me = a.e.openWounds() > 0;
            Actor &hurt = me ? a : o, &well = me ? o : a;
            queue(well, D_DRESS, hurt.e.id, -1, true, foot(hurt), 0.038f), queue(hurt, D_REST, -1, -1, true, foot(hurt), 1);
            break;
        }
        case P::Play:
            if (findFor(a, says::AskWhere::Toy, -1, at)) {
                int id = -1;
                for (const Thing& t : things) if (t.body >= 0 && length(phys.bodies[size_t(t.body)].p - at) < 1e-3f) id = t.id;
                both(D_PLAY, -1, id, at, at, 0.036f);
                break;
            }
            [[fallthrough]];
        default: queue(a, D_ADVENTURE, o.e.id, -1, true, g, 0.06f); break;
    }
    // both are as good as their word
    if (a.will.chained > ca || (ca == int(a.will.chain.size()))) join(a, o);
    if (o.will.chained > co) join(o, a);
    (void)fx;
}

// ------------------------------------------------------------------------------------------------- belongings
bool Stage::has(const Actor& a, int good) {
    Thing* t = a.item >= 0 ? thing(a.item) : nullptr;
    switch (good) {
        case G::White: return a.purse.x > 0.12f;
        case G::Black: return a.purse.y > 0.2f;
        case G::Needle: return t && t->kind == Thing::Needle && a.gifted != t->id;
        case G::Blade: return t && t->kind == Thing::Blade && a.gifted != t->id;
        case G::Ball: return t && t->kind == Thing::Ball;
        case G::Block: return t && t->kind == Thing::Block;
        case G::Rag: return a.rag >= 0 || (!a.e.naked() && 41 - a.e.sleeve.lost > 26 && a.e.hands());
        case G::Putty: return a.putty > 0;
        case G::Lead: return a.leads > 0;
        case G::Place: return a.turf.on || cage.owner[0] == a.e.id || cage.owner[1] == a.e.id || cageAt(foot(a)).hoarder == a.e.id;
    }
    return false;
}
// What it would like to have of that one; -1: nothing.
int Stage::covets(const Actor& a, const Actor& o) {
    const Mind& m = a.e.mind;
    float top = 0.30f;
    int k = -1;
    auto w = [&](int g, float s) { if (s + 0.15f * a.e.mind.why.range(0, 1) > top && has(o, g)) top = s, k = g; };
    const float need = m.need[N_FOOD] + 0.5f * m.emo[CRAVING] + 0.25f * m.trait[GREED];
    w(G::White, 0.8f * need), w(G::Black, 0.55f * need);
    if (a.e.openWounds() > 0 && a.rag < 0) w(G::Rag, 0.9f), w(G::Putty, 1.f);
    if (a.item < 0 && a.e.hands()) w(G::Blade, 0.6f * m.mood[FEAR] + 0.4f * m.emo[ANGER] + 0.25f * m.trait[DOMINANT]), w(G::Needle, 0.5f * m.mood[FEAR] + 0.35f * m.emo[ANGER] + 0.25f * m.trait[DOMINANT]);
    if (a.lore & L_GUN && a.leads == 0) w(G::Lead, 0.8f);
    w(G::Place, 0.55f * m.need[N_PRIVACY] + 0.3f * m.trait[DOMINANT]);
    return k;
}
void Stage::handOver(Actor& from, Actor& to, int good, Fx& fx) {
    const vec3 p = shoulder(from), q = shoulder(to);
    if (from.e.hands()) act(from, Act::Reach, q, 1.2f, 0.9f);
    if (to.e.hands()) act(to, Act::Reach, p, 1.1f, 0.9f);
    switch (good) {
        case G::White: { const float k = std::min(from.purse.x, 0.45f); from.purse.x -= k, to.purse.x += k; for (int i = 0; i < 4; i++) fluids.emit(p, (q - p) * 2.2f + vec3{0, 0.55f, 0} + from.e.mind.why.dir() * 0.05f, 0.0009f, 2, from.e.id); break; }
        case G::Black: { const float k = std::min(from.purse.y, 0.8f); from.purse.y -= k, to.purse.y += k; for (int i = 0; i < 4; i++) fluids.emit(p, (q - p) * 2.2f + vec3{0, 0.55f, 0} + from.e.mind.why.dir() * 0.05f, 0.0009f, 3, from.e.id); break; }
        case G::Ball: case G::Block: case G::Needle: case G::Blade:
            if (Thing* t = from.item >= 0 ? thing(from.item) : nullptr) {
                from.item = -1;
                if (to.item < 0 && to.e.hands()) t->holder = to.e.id, t->side = to.e.arm[0].usable() ? 0 : 1, to.item = t->id, feel(to, t->sharp() ? S_ARMED : S_PLAYED, 0.7f, from.e.id);
                else t->holder = -1;
            }
            break;
        case G::Rag:
            if (from.rag >= 0) to.rag = from.rag, to.ragOf = -1, from.rag = -1;
            else from.e.sleeve.lost += from.e.mind.why.range(4.5f, 6), from.e.sleeve.torn = sat(from.e.sleeve.torn + 0.05f), to.rag = from.e.sleeve.pattern, fx.play(Snd::Rip, p, 0.5f, rng.range(1.25f, 1.5f));
            break;
        case G::Putty: from.putty--, to.putty++; break;
        case G::Lead: from.leads--, to.leads++; break;
        case G::Place: {
            cede(from, to, fx);
            break;
        }
    }
    if (good <= G::Black) feel(to, S_PAID, 0.7f, from.e.id);
    else feel(to, S_HELPED, 0.5f, from.e.id);
}

// ------------------------------------------------------------------------------------------------ the conversation
Convo* Stage::convoOf(int id) {
    for (Convo& c : convos_) if (!c.over && (c.who[0] == id || c.who[1] == id)) return &c;
    return nullptr;
}
// What keeps it from talking to that one, or from going on with it: says::BreakOff; -2 it cannot; -3 its heart is not in it; -1 nothing.
int Stage::unfit(const Actor& k, int with) const {
    const Mind& m = k.e.mind;
    namespace B = says::BreakOff;
    if (k.held) return B::Hand;
    if (k.e.dead || k.hidden || m.out() || m.ordeal.rules() || k.dying > 0 || k.air || k.place == AT_GATE || k.place == AT_PRESS) return -2;
    if (k.struckT > 0 && k.struckBy >= 0 && k.struckBy != k.e.id && k.struckBy != with) return -2;
    if (m.emo[PANIC] > 0.55f) return B::Panic;
    if (menaced(k) && length(hand_.p - shoulder(k)) < 0.12f) return B::Hand;
    if (m.ordeal.tier() >= 2) return B::Hurt;
    if (k.heart.held > 1.0f && k.heart.power > 0.55f && !moved(k, under(k, D_CHAT))) return k.heart.feel == heart::Feel::Pain ? int(B::Hurt) : -3;
    return -1;
}
// Could the two of them talk just now?
bool Stage::mayTalkTo(const Actor& a, const Actor& o, int aim) const {
    if (a.ways.silence > 0 || o.ways.silence > 0) return false;                               // nothing has to be said just now
    if (a.talking >= 0 || o.talking >= 0 || a.speaking > 0 || o.speaking > 0 || o.held || o.e.dead || o.hidden || convos_.size() >= 6) return false;
    if (unfit(a, o.e.id) != -1 || unfit(o, a.e.id) != -1) return false;                       // it would only be broken off again
    for (const Actor* k : {&a, &o}) if (k->e.organs.hears() < 0.25f || k->e.organs.speaks() < 0.12f || k->e.organs.works(anat::O_THOUGHT) < 0.3f) return false;       // ears, a throat and a head to do it with
    const Mind &m = a.e.mind, &q = o.e.mind;
    if (q.phys[AWAKE] < 0.35f || o.will.nap > 0 || q.out() || q.ordeal.rules() || o.dying > 0 || m.ordeal.rules()) return false;
    if (q.emo[PANIC] > 0.6f || (o.will.busy && (stanceOf(o.will.now.deed) == Stance::Hostile || stanceOf(o.will.now.deed) == Stance::Scared) && o.will.now.deed != D_GLARE)) return false;
    if (aim < 0 && ((a.refusedBy == o.e.id && a.refusedT > 0) || absorbed(o))) return false;
    if ((a.excused && a.refusedBy == o.e.id) || (o.excused && o.refusedBy == a.e.id)) return false;                  // one of them has only just said that it has to go
    // one conversation at a time, or two where there is a crowd; after it, peace for a while
    const bool mine = a.e.id == focus || o.e.id == focus;
    int near = 0;
    bool amid = false;
    for (const Convo& k : convos_) if (const Actor* x = find(k.who[0]); x && !k.over) if (const float d = length(foot(*x) - foot(a)); d < 0.35f) near++, amid |= d < (rooted(a) ? 0.03f : 0.06f);
    return mine || !(near >= 4 || amid || (near >= 2 && peace_ > 0));
}
bool Stage::converse(Actor& a, Actor& o, int aim, Fx& fx) {
    if (!mayTalkTo(a, o, aim)) return false;
    Mind &m = a.e.mind, &q = o.e.mind;
    const bool mine = a.e.id == focus || o.e.id == focus;
    // they were broken off: they go on where they were
    if (Convo old; aim < 0 && resume(a, o, old)) {
        a.talking = o.e.id, o.talking = a.e.id, a.order.left = o.order.left = 0, a.lastTalk = o.e.id, o.lastTalk = a.e.id;
        convos_.push_back(old);
        return true;
    }
    Convo c;
    c.who[0] = a.e.id, c.who[1] = o.e.id;
    c.budget = 5 + int(7 * m.trait[TALKATIVE] + 4 * std::max(m.relation(o.e.id).like, 0.f) + 4 * q.trait[TALKATIVE] + (mine ? 3.f : 0.f)) + a.e.mind.why.turn(4);
    c.budget = std::max(4, c.budget - int(6 * sat(std::max(m.hunger, q.hunger) / 9)));      // with an empty stomach one keeps it short
    c.aim = aim;
    a.talking = o.e.id, o.talking = a.e.id;
    a.order.left = o.order.left = 0;
    const bool lately = a.talked >> 40 & 1 && relation(a, o) != says::Hail::Stranger && a.lastTalk == o.e.id;       // no need to greet again
    if (lately || !a.e.mind.why.due(relation(a, o) == says::Hail::Stranger ? 1.f : 0.75f)) { if (!purpose(c, a, o)) c.put({Move::Hail, relation(a, o)}); }
    else c.put({Move::Hail, relation(a, o)});
    a.talked |= 1ull << 40, a.lastTalk = o.e.id, o.lastTalk = a.e.id;
    convos_.push_back(c);
    (void)fx;
    return true;
}
// What the heart has to say when it cannot say that.
Line Stage::instead(const Actor& a, Move was) const {
    if (was == Move::Agree || was == Move::Counter || was == Move::Decline) {      // it has been asked to come along: no, and why not
        namespace D = says::Decline;
        switch (a.heart.feel) {
            case heart::Feel::Pain: return {Move::Decline, D::Hurts};
            case heart::Feel::Grief: case heart::Feel::Numb: case heart::Feel::Sorry: case heart::Feel::Ashamed: return {Move::Decline, D::Sad};
            case heart::Feel::Afraid: return {Move::Decline, D::Scared};
            case heart::Feel::Angry: case heart::Feel::Spite: return {Move::Decline, D::Dislike};
            case heart::Feel::Tired: return {Move::Decline, D::Tired};
            default: return {Move::Decline, D::Busy};
        }
    }
    switch (a.heart.feel) {
        case heart::Feel::Angry: case heart::Feel::Spite: return {Move::NoTalk, says::NoTalk::Angry};
        case heart::Feel::Grief: case heart::Feel::Numb: return {Move::NoTalk, says::NoTalk::Sad};
        case heart::Feel::Afraid: return {Move::NoTalk, says::NoTalk::Scared};
        case heart::Feel::Pain: return {Move::State, a.e.bleeding() > 0.1f ? int(S_::Bleeding) : int(S_::Pain)};
        case heart::Feel::Worried: case heart::Feel::Sorry: return {Move::Aizuchi, says::Aizuchi::Sorrow};
        default: return {Move::Aizuchi, says::Aizuchi::Listen};
    }
}
// Something was said to me. What did he mean by it, what is he to me, how do I feel: that makes the answer.
Line Stage::answer(Actor& me, Actor& you, Topic t, int odd) {
    using heart::Speech;
    const Mind& m = me.e.mind;
    const Relation r = me.e.mind.relation(you.e.id);
    const heart::Heart& h = me.heart;
    auto T = [&](Trait k) { return m.trait[k]; };
    const heart::Sense s = heart::sense(t, odd);
    const float like = r.like + 0.6f * r.bond, soft = 0.6f * T(EMPATHY) + 0.5f * like + 0.35f * h.score[size_t(heart::Feel::Worried)] - 0.3f * T(SELFISH);
    const bool foe = like < -0.35f, meek = h.score[size_t(heart::Feel::Afraid)] + 0.5f * r.fear + 0.3f * T(COWARD) > 0.65f, hot = h.score[size_t(heart::Feel::Angry)] + 0.4f * T(TEMPER) + 0.3f * T(PRIDE) > 0.62f;
    auto topic = [](Topic k) { Line l; l.topic = k; return l; };
    const Line none{};
    const int his = looksLike(me, you);
    // ---- a few things have an answer of their own
    switch (t) {
        case Topic::Rent: return topic(Topic::RentBack);
        case Topic::Command: case Topic::Boss: return hot && !meek && like < 0.2f ? topic(Topic::InsultBack) : topic(Topic::CommandBack);
        case Topic::Mediate: return topic(Topic::MediateBack);
        case Topic::StripRob: return topic(Topic::StripBack);
        case Topic::CaughtThief: case Topic::Thief: case Topic::Stolen: return topic(Topic::ThiefBack);
        case Topic::LastWords: return topic(Topic::LastReply);
        case Topic::Negotiate: return topic(like > -0.2f || meek ? Topic::NegotiateBack : Topic::NegotiateNo);
        case Topic::Teach: return topic(Topic::TeachBack);
        case Topic::Bandage: case Topic::BandageOwn: return topic(Topic::BandageBack);
        case Topic::Console: return topic(Topic::ConsoleBack);
        case Topic::BoxSqueeze: return topic(Topic::BoxSqueezeBack);
        case Topic::Quarrel: case Topic::Provoke: return topic(meek ? Topic::BackDown : Topic::QuarrelBack);
        case Topic::Chat: return topic(Topic::ChatBack);
        case Topic::SorryBack: case Topic::GreetBack: case Topic::HelpBack: case Topic::ChatBack: case Topic::InsultBack: case Topic::RumourBack: case Topic::BandageBack: case Topic::ConsoleBack: case Topic::LastReply: return none;       // that was one already
        default: break;
    }
    switch (s.speech) {
        case Speech::Greet: return foe ? Line{Move::NoTalk, says::NoTalk::Hate} : topic(Topic::GreetBack);
        case Speech::Bye: return {Move::ByeBack};
        case Speech::Ask: return foe ? Line{Move::WontTell, says::WontTell::Ask} : like > 0 || T(TALKATIVE) > 0.5f ? topic(Topic::ChatBack) : Line{Move::Aizuchi, says::Aizuchi::Listen};
        case Speech::Beg:
            if (soft > 0.35f) return {Move::Care, his == S_::Fine || his == S_::Great ? int(S_::Scared) : his};
            return foe && callous(me) ? Line{Move::Scorn, his == S_::Fine || his == S_::Great ? int(S_::Scared) : his} : meek ? Line{Move::Decline, says::Decline::Scared} : Line{Move::Decline, says::Decline::Busy};
        case Speech::Offer: return foe ? Line{Move::Decline, says::Decline::Distrust} : topic(Topic::HelpBack);
        case Speech::Order: return meek || like > 0.1f || r.respect > 0.4f ? Line{Move::Ack, says::Order::Back} : hot ? topic(Topic::InsultBack) : Line{Move::Decline, says::Decline::Dislike};
        case Speech::Threat: return meek ? topic(Topic::Bullied) : hot ? topic(Topic::InsultBack) : topic(Topic::BackDown);
        case Speech::Insult: case Speech::Mock:
            if (hot && !meek) return topic(Topic::InsultBack);
            return like > 0.3f && T(HUMOUR) > 0.45f ? Line{Move::LaughOff} : Line{Move::NoTalk, meek ? int(says::NoTalk::Scared) : int(says::NoTalk::Sad)};
        case Speech::Comfort: return foe && !(m.phys[TEARS] > 0.4f) ? Line{Move::NoTalk, says::NoTalk::Angry} : topic(Topic::ConsoleBack);
        case Speech::Moan:
            if (soft > 0.30f) return {Move::Care, his == S_::Fine || his == S_::Great ? int(S_::Sad) : his};
            return foe && callous(me) ? Line{Move::Scorn, his == S_::Fine || his == S_::Great ? int(S_::Sad) : his} : Line{Move::Aizuchi, says::Aizuchi::Sorrow};
        case Speech::News: return topic(Topic::RumourBack);
        case Speech::Boast: return like > 0.15f || T(POLITE) > 0.6f ? Line{Move::Aizuchi, says::Aizuchi::Wow} : foe || T(JEALOUS) > 0.6f ? Line{Move::NoTalk, says::NoTalk::Angry} : Line{Move::Aizuchi, says::Aizuchi::Listen};
        case Speech::Sorry: return r.eased || like > 0.2f || (T(EMPATHY) > 0.5f && T(GRUDGE) < 0.5f && !hot) ? topic(Topic::SorryBack) : topic(Topic::InsultBack);
        case Speech::Thanks: return {Move::Welcome};
        case Speech::Warn: return like > -0.2f ? Line{Move::Thanks, says::Thanks::Info} : Line{Move::Aizuchi, says::Aizuchi::Listen};
        case Speech::Accuse: return topic(meek || T(EMPATHY) > 0.6f ? Topic::Sorry : Topic::NotMe);
        case Speech::Refuse: return hot ? topic(Topic::InsultBack) : Line{Move::LetItBe};
        case Speech::Yield: return topic(Topic::CoolOff);
        case Speech::Praise: return {Move::Flattered};
        case Speech::Say: return like > 0.05f || T(SOCIAL) > 0.5f ? topic(Topic::ChatBack) : Line{Move::Aizuchi, says::Aizuchi::Listen};
        default: return none;
    }
}
// Whoever is spoken to answers, and if there is nothing more urgent they go on from there: a remark is the beginning of a conversation.
bool Stage::takeUp(Actor& me, Actor& you, Line l, Fx& fx) {
    if (l.topic == Topic::Count && l.move == Move::Count) return false;
    if (l.topic == Topic::Count && !moved(me, heart::words(l.move, l.arg))) l = instead(me, l.move);
    if (l.topic != Topic::Count && !moved(me, heart::words(l.topic))) l = instead(me, l.move);
    const bool fight = you.foe == me.e.id || me.foe == you.e.id || (you.will.busy && stanceOf(you.will.now.deed) == Stance::Hostile), room = convos_.size() < 6 && me.talking < 0 && you.talking < 0 && !(you.will.busy && engaging(you.will.now.deed)) && !(me.will.busy && engaging(me.will.now.deed));
    const auto able = [](const Actor& k) { return !k.held && !k.e.dead && !k.hidden && !k.air && k.dying <= 0 && !k.e.mind.out() && !k.e.mind.ordeal.rules() && k.e.mind.phys[AWAKE] > 0.4f && k.e.organs.hears() > 0.25f && k.e.organs.speaks() > 0.12f && k.e.mind.emo[PANIC] < 0.5f; };
    Convo c;
    c.who[0] = me.e.id, c.who[1] = you.e.id;
    if (!fight && room && able(me) && able(you) && length(shoulder(me) - shoulder(you)) < 0.17f && l.move != Move::NoTalk) {
        c.budget = 3 + int(5 * me.e.mind.trait[TALKATIVE] + 3 * you.e.mind.trait[TALKATIVE] + 3 * std::max(me.e.mind.relation(you.e.id).like, 0.f)), c.turns = 1;
        me.talking = you.e.id, you.talking = me.e.id, me.talked |= 1ull << 40, you.talked |= 1ull << 40, me.lastTalk = you.e.id, you.lastTalk = me.e.id;
        c.put(l), c.wait = 0.02f;
        convos_.push_back(c), taken_++;
        return true;
    }
    utter(c, me, you, l, fx);
    return true;
}
void Stage::part(Convo& c, float outcome) {
    if (c.over) return;
    // whoever has talked is no stranger any more
    if (c.turns >= 2) if (Actor *x = find(c.who[0]), *y = find(c.who[1]); x && y) for (int k = 0; k < 2; k++, std::swap(x, y)) { Relation& r = x->e.mind.relation(y->e.id); r.known = std::max(r.known, 0.16f); }
    c.over = true, peace_ = std::max(peace_, why.range(0.5f, 2.0f));
    for (int k : c.who)
        if (Actor* a = find(k)) {
            a->talking = -1, a->mute = std::max(a->mute, 5.f);
            if (c.bye || c.leaves) a->refusedT = a->refusedBy == (k == c.who[0] ? c.who[1] : c.who[0]) ? std::max(a->refusedT, 30.f) : 30.f, a->refusedBy = k == c.who[0] ? c.who[1] : c.who[0], a->excused = true;      // good-bye means good-bye
            if (a->will.busy && (a->will.now.deed == D_CHAT || a->will.now.deed == D_GREET || a->will.now.deed == D_RUMOUR)) came[a->will.now.deed][outcome > 0]++, a->will.finish(a->e.mind, outcome);
            a->think = std::min(a->think, 0.3f);
        }
}

// What I want of you: the strongest reason to go on talking that has not been spent yet.
// Nobody begins what it has no words for.
bool Stage::sayable(const Actor& by, const Line& l) const { return !bank || !bank->ready() || bank->has(audio::TALK, says::BASE[int(l.move)] + l.arg, by.e.look.voiceOf()); }
// Something to talk about for a while that suits the place, the two of them and the state they are in.
int Stage::tale(const Actor& me, const Actor& you) {
    const int here = site == HOME ? 1 : site == PIT ? 2 : site == FACTORY ? 4 : 0;
    const bool friends = bond(me, you.e.id) > 0.3f || (me.e.mind.knows(you.e.id) && me.e.mind.knows(you.e.id)->like > 0.45f), hurt = you.e.bleeding() > 0.04f || you.e.mind.painTotal() > 0.3f;
    int best = -1;
    float top = -1;
    for (int i = 0; i < says::TALES; i++) {
        const int k = says::TALE_SETTING[i];
        if (std::find(told_.begin(), told_.end(), i) != told_.end()) continue;
        if (k == 8 ? !friends : k == 16 ? !hurt : k && !(k & here)) continue;
        bool all = true;
        for (int j = 0; j < int(says::TALE_LINES[i]); j++) all &= sayable(j % 2 ? you : me, {Move::Tale, i * 8 + j});
        if (!all) continue;
        if (const float w = me.e.mind.why.lean(uint32_t(i) * 131 + 3) + (k == 16 ? 1.2f : k ? 0.45f : 0.f); w > top) top = w, best = i;
    }
    return best;
}
// Where it has that from. Only a liar who dares says he was there when he was not.
int Stage::sourceOf(const Convo& c, const Actor& me) const {
    const int k = knowing(me, c.news, c.person);
    if (c.lied || !k) return me.e.mind.trait[DECEIT] > 0.6f && me.e.mind.trait[BRAVADO] > 0.5f && c.lied ? says::Source::Saw : says::Source::Vague;
    return k == 2 ? says::Source::Saw : says::Source::Heard;
}
bool Stage::purpose(Convo& c, Actor& me, Actor& you, float least) {
    Mind& m = me.e.mind;
    const Relation r = m.relation(you.e.id);
    auto T = [&](Trait t) { return m.trait[t]; };
    auto E = [&](Emo t) { return m.emo[t]; };
    struct Want { float w; int aim; Line l; int plan = -1, who = -1, thing = -1; };
    Want best{least, -1, {}};
    auto want = [&](float w, int aim, Line l, int plan = -1, int who = -1, int thg = -1) {
        if (c.done >> aim & 1) return;
        if (l.topic == Topic::Count && l.move != Move::Tale && !sayable(me, l)) return;
        if (me.talked >> aim & 1) w *= 0.62f;                     // they have been over that already today
        const float old = l.topic == Topic::Count ? stale(me, you.e.id, int(l.move), l.arg) : 0;
        if (c.aim != aim && l.move != Move::Remind && l.move != Move::PaidBack) w *= 1 - 0.75f * old;      // and nobody likes to hear the same thing again
        // everybody has his own subjects; what hangs together with the last one comes easier; and whatever is out of keeping with how it feels, harder
        w += 0.20f * m.why.lean(uint32_t(int(l.move) * 4096 + l.arg + 77)) + kinship(c, l, aim, who) + (c.aim == aim ? 1.f : 0.f);
        if (l.topic == Topic::Count && !me.heart.allows(heart::words(l.move, l.arg))) w -= 0.35f;
        if (w > best.w) best = {w, aim, l, plan, who, thg};
    };
    const Wanting wish = want;
    matters(c, me, you, wish), tidingsFor(me, you, wish);
    const float hate = std::max(-r.like, 0.f), kind = T(EMPATHY) + 0.6f * std::max(r.like, 0.f) + 0.6f * r.bond - 0.5f * T(SELFISH);
    // ---- something between the two of them
    for (const Memory& k : m.memory) {
        if (k.who != you.e.id || k.weight < 60 || day - k.day > 6) continue;
        namespace A = says::Accuse;
        const int crime = k.what == S_ROBBED || k.what == S_BURGLED ? A::Stole : k.what == S_PUNCHED || k.what == S_STABBED ? A::Hit : k.what == S_BETRAYED ? A::Lied : k.what == S_SLEEVE_OFF ? A::Tore : k.what == S_PUSHED ? A::Pushed : k.what == S_ROOM_LOST ? A::Room : -1;
        if (crime >= 0 && !(me.settled >> crime & 1)) want(0.55f + 0.5f * T(GRUDGE) + 0.4f * E(ANGER) - 0.8f * r.fear * T(COWARD), AIM_ACCUSE, {Move::Accuse, crime});
    }
    if (Pact* p = pact(me, you.e.id, Pact::Pay); p && worth(me.purse, 3) > 0.8f * p->ml) want(0.5f + 0.6f * honest(me, you.e.id) + (honest(me, you.e.id) > 0.55f ? 0.9f : 0.f), AIM_PAY, {Move::PaidBack});      // an honest one brings it up before anything else
    if (const Relation* q = m.knows(you.e.id); q && q->owes > 0.15f) { const Pact* p = pact(you, me.e.id, Pact::Pay); want(!p || p->left < 0 ? 0.75f + 0.5f * T(GREED) : 0.15f + 0.4f * T(GREED), AIM_REMIND, {Move::Remind, says::Promise::Pay}); }
    else if (c.aim == AIM_REMIND) {                          // something else was promised, and has not been kept
        const bool blab = m.relation(you.e.id).like < 0.3f;
        want(0.7f, AIM_REMIND, {Move::Remind, blab ? says::Promise::Secret : says::Promise::Help});
    }
    // ---- how is it?
    const Glimpse* const g = me.regards(you.e.id);
    const int sight = g ? sightOf(*g) : 0;
    if (hate < 0.4f) want((sight ? 0.45f : 0.10f) + 0.45f * kind, AIM_STATE, {Move::AskState, sight});
    if (!r.named) want(0.55f, AIM_NAME, {Move::AskName});
    // ---- needs
    if (const int g = covets(me, you); g >= 0) want(0.35f + 0.5f * m.need[N_FOOD] + 0.3f * T(GREED) - 0.3f * T(PRIDE), AIM_ITEM, {Move::AskItem, g}, -1, -1, g);
    {
        namespace W = says::AskWhere;
        vec3 at;
        if (me.e.naked()) want(0.75f, AIM_WHERE, {Move::AskWhere, W::Sleeve});
        if (m.need[N_FOOD] > 0.4f && !(c.done >> AIM_SWAP & 1)) want(0.2f + 0.7f * m.need[N_FOOD], AIM_WHERE, {Move::AskWhere, W::Food});
        if (m.emo[BOREDOM] > 0.35f && findFor(me, W::Toy, -1, at)) want(0.2f + 0.4f * E(BOREDOM), AIM_WHERE, {Move::AskWhere, W::Toy});
        if (m.need[N_FREEDOM] > 0.5f) want(0.5f * m.need[N_FREEDOM], AIM_WHERE, {Move::AskWhere, W::Exit});
        if (me.item < 0 && me.e.hands() && (E(ANGER) > 0.3f || m.mood[FEAR] > 0.4f)) want(0.3f + 0.3f * T(DOMINANT), AIM_WHERE, {Move::AskWhere, W::Blade});
        if (Actor* d = dearest(me, 0.25f); d && d != &you && !seen(me, shoulder(*d))) want(0.35f + 0.5f * bond(me, d->e.id), AIM_WHERE, {Move::AskWhere, W::Friend, d->e.id}, -1, d->e.id);
        // whom it is looking for: anybody here who has seen him?
        for (const will::Yearning& w : me.will.wishes) if (const will::Means* y = w.alive() && w.who >= 0 && w.who != you.e.id ? w.plan.due() : nullptr; y && y->makes & will::flag(will::F_FOUND) && y->deed == D_CHAT && find(w.who)) want(0.55f + 0.4f * w.power, AIM_WHERE, {Move::AskWhere, w.what == will::Dream::Even ? W::Them : W::Friend, w.who}, -1, w.who);
        if (me.vow >= 0 && me.vow != you.e.id) if (Actor* v = find(me.vow); v && !v->e.dead) want(0.7f, AIM_WHERE, {Move::AskWhere, W::Them, me.vow}, -1, me.vow);
    }
    // ---- something to do together
    for (int k = 0; k < int(says::ARGS[int(Move::Propose)]); k++) {
        int who = -1, why = 0;
        if (hate > 0.25f || !feasible(me, you, k, who)) continue;
        want(0.80f * keen(me, you, k, who, why) + (k == P::Dress ? 0.25f : k == P::Rescue ? 0.35f : 0.f) - 0.02f, AIM_PLAN, {Move::Propose, k, who}, k, who);
    }
    // ---- about the others
    auto gossip = [&](int kind, int about, float w, bool lie = false) {
        const int sure = knowing(me, kind, about);
        if (!sure && !lie) return;                                    // not a word about what it knows nothing of
        if (sure == 1) w *= 0.75f;
        const uint16_t key = uint16_t(kind * 1000 + about % 1000);
        for (uint16_t g : me.gossip) if (g == key) return;
        if (reckons(me, kind, about, you.e.id)) { if (lie) return; w *= 0.3f; }      // that one was there, or has it from here: no news to it, and no use lying
        for (const Pact& p : me.pacts) if (p.kind == Pact::Secret && p.about == about && p.what == kind) { if (p.to == you.e.id || honest(me, p.to) > 0.35f + 0.5f * m.why.lean(uint32_t(about * 31 + kind))) return; }      // it has given its word
        want(w, AIM_NEWS, {Move::News, kind, about}, -1, about);
    };
    const float chatty = 0.20f + 0.35f * T(TALKATIVE) + 0.15f * E(BOREDOM);
    if (me.tale.about >= 0 && me.tale.about != you.e.id && me.tale.about != me.e.id && std::fabs(me.tale.charge) > 0.12f)
        if (const int k = newsOf(me.tale.what); k >= 0) gossip(k, me.tale.about, chatty + 0.5f * std::fabs(me.tale.charge) + 0.25f);
    for (const Memory& k : m.memory)
        if (k.who >= 0 && k.who != you.e.id && k.who != me.e.id && k.weight > 70 && day - k.day < 8) if (const int n = newsOf(k.what); n >= 0) gossip(n, k.who, chatty + 0.25f);
    for (auto& up : actors) {
        const Actor& x = *up;
        if (&x == &me || &x == &you || x.e.dead || x.hidden || length(shoulder(x) - shoulder(me)) > 0.6f) continue;
        const int id = x.e.id;
        if (x.dying > 0) gossip(N_::Dying, id, 1.1f);
        else if (x.e.bleeding() > 0.2f) gossip(N_::Hurt, id, chatty + 0.35f);
        if (x.e.naked()) gossip(N_::Shame, id, chatty + 0.10f);
        if (Thing* t = x.item >= 0 ? thing(x.item) : nullptr; t && (t->sharp() || t->kind == Thing::Gun)) gossip(N_::Armed, id, chatty + 0.30f);
        if (following(x) > 1) gossip(N_::Leader, id, chatty);
        if (x.mate >= 0 && x.mate != me.e.id && x.mate != you.e.id) gossip(N_::Couple, id, chatty - 0.05f);
        if (cage.owner[0] == id || cage.owner[1] == id) gossip(N_::Room, id, chatty + 0.1f * E(ENVY));
        if (worth(x.purse, 3) > 1.2f) gossip(N_::Rich, id, chatty + 0.2f * T(GREED));
        if (x.e.ill > 0.4f) gossip(N_::Sick, id, chatty + 0.15f);
        if (x.e.demented) gossip(N_::Mad, id, chatty + 0.1f);
        if (x.e.blood < 0.7f && x.e.bleeding() < 0.1f) gossip(N_::Weak, id, chatty - 0.05f);
        if (x.passed) gossip(N_::Boxer, id, chatty + 0.15f);
    }
    // a slander, made up on the spot
    if (T(DECEIT) > 0.6f)
        for (const Relation& q : m.relations) if (q.like < -0.4f && q.id != you.e.id && find(q.id)) { const Actor* x = find(q.id); gossip(worth(x->purse, 3) > 0.3f || x->item >= 0 ? N_::Thief : N_::Traitor, q.id, 0.5f * T(DECEIT), true); if (best.who == q.id && best.aim == AIM_NEWS) c.lied = !knowing(me, best.l.arg, q.id); break; }
    // ---- warnings
    if (kind > 0.25f) {
        namespace W = says::Warn;
        if (site == PIT) want(0.25f * kind + 0.15f, AIM_WARN, {Move::Warn, !flies.empty() ? W::Fly : m.belief[B_HAND_CRUEL] > 0.5f || m.trait[CLAUSTRO] > 0.5f ? W::Press : W::Drain});
        else if (site == HOME && storeyOf(foot(me)) > 0) want(0.22f * kind, AIM_WARN, {Move::Warn, W::Hole});
        else if (site == FACTORY) want(0.25f * kind + 0.2f * m.belief[B_HAND_CRUEL], AIM_WARN, {Move::Warn, m.belief[B_HAND_CRUEL] + 0.3f * float(hand_.there) > 0.45f ? W::Hand : W::Scissors});
        if (you.e.exposed() > 0.1f) want(0.35f * kind + 0.2f, AIM_WARN, {Move::Warn, W::Rot});
        if (int(flies.size()) > 1) want(0.3f * kind, AIM_WARN, {Move::Warn, W::Fly});
        for (auto& x : actors) if (Thing* t = x->item >= 0 ? thing(x->item) : nullptr; t && t->sharp() && x.get() != &me && x.get() != &you && knowing(me, N_::Armed, x->e.id)) want(0.5f * kind + 0.2f, AIM_WARN, {Move::Warn, W::Armed, x->e.id}, -1, x->e.id);
        for (const Relation& q : m.relations) if (q.fear > 0.5f && q.id != you.e.id && find(q.id)) { want(0.4f * kind + 0.2f, AIM_WARN, {Move::Warn, W::Brute, q.id}, -1, q.id); break; }
    }
    // ---- about the two of them
    {
        namespace X = says::Tease;
        const float mean = 0.25f * T(HUMOUR) + 0.45f * E(CONTEMPT) + 0.35f * hate + 0.25f * T(CRUEL) - 0.5f * T(EMPATHY) - 0.35f * r.fear - 0.2f * T(POLITE) + (r.bond > 0.4f ? 0.25f * T(HUMOUR) : 0.f);
        const int k = you.e.naked() ? X::Naked : you.e.hands() == 0 ? X::Armless : you.e.volume < 0.75f ? X::Short : you.e.mould > 0.4f ? X::Dark : you.e.sleeve.torn > 0.5f || you.e.sleeve.lost > 10 ? X::Rag : you.e.mind.phys[TEARS] > 0.35f ? X::Crybaby : you.e.old() ? X::Aged : you.e.dirt > 0.45f ? X::Filthy : might(you) < 0.55f * might(me) ? X::Feeble : -1;
        if (k >= 0) want(0.30f + mean, AIM_TEASE, {Move::Tease, k});
        namespace Y = says::Praise;
        const int g = might(you) > 1.3f * might(me) ? Y::Strong : you.e.mind.trait[EMPATHY] > 0.6f ? Y::Kind : you.e.dirt + you.e.mould < 0.08f && me.e.dirt > 0.1f ? Y::Clean : you.e.mind.trait[BRAVADO] > 0.65f ? Y::Brave : you.e.sleeve.torn < 0.1f && !you.e.naked() ? Y::Cloth : you.e.mind.trait[CLEVER] > 0.6f ? Y::Smart : Y::Quick;
        want(0.12f + 0.30f * T(POLITE) + 0.35f * std::max(r.like, 0.f) + 0.25f * r.respect + 0.2f * T(DECEIT) - 0.5f * hate - 0.3f * T(PRIDE), AIM_PRAISE, {Move::Praise, g});
    }
    // ---- something out of its life, told at length
    if (c.turns < c.budget && hate < 0.35f) {
        Line l{};
        if (const int i = story(me, you, l); i >= 0) {
            const Trace& t = m.annals.log[size_t(i)];
            const int had = best.aim;
            want(0.16f + 0.30f * T(TALKATIVE) + 0.0022f * float(t.weight) + 0.15f * T(DRAMA) + 0.25f * r.bond + 0.15f * E(LONELY) - (t.valence < 0 ? 0.2f * T(PRIDE) : 0.f), AIM_RECALL, l, -1, l.about);
            if (best.aim == AIM_RECALL && had != AIM_RECALL) c.telling = t, c.telling.end = Trace::DARK, c.facts = 0, c.teller = me.e.id;
        }
    }
    // ---- its own story
    {
        int w = 0, id = -1, who = -1;
        for (const Memory& k : m.memory) if (const int x = pastOf(k); x >= 0 && k.weight > w && k.who != you.e.id && day - k.day < 12) w = k.weight, id = x, who = k.who;
        if (id >= 0 && hate < 0.3f) want(0.10f + 0.30f * T(TALKATIVE) + 0.002f * float(w) + 0.2f * T(DRAMA) - 0.2f * T(PRIDE), AIM_PAST, {Move::Past, id, namedPast(id) ? who : -1}, -1, who);
    }
    // ---- things in general
    {
        // what weighs on it itself, or what everybody ought to have an opinion on: that is what it asks after
        constexpr int ASK[3][8] = {{0, 1, 2, 3, 4, 8, 11, 1}, {3, 7, 8, 9, 10, 12, 13, 0}, {0, 5, 6, 7, 8, 12, 13, 9}};
        int k = 0;
        float top = -9;
        for (int x : ASK[int(site)]) if (const float w = std::fabs(opinion(me, x)) + 0.5f * m.why.lean(uint32_t(x * 131 + 7)) - 1.2f * stale(me, you.e.id, int(Move::AskView), x) - 0.3f * stale(me, -1, int(Move::AskView), x); w > top) top = w, k = x;
        want(0.18f + 0.18f * T(CURIOUS) + 0.18f * T(TALKATIVE) + 0.15f * std::max(r.like, 0.f) - 0.4f * hate, AIM_VIEW, {Move::AskView, k});
        if (m.arousal() < 0.4f && you.e.mind.arousal() < 0.4f && hate < 0.1f) if (const int tl = tale(me, you); tl >= 0) want(0.30f + 0.35f * r.bond + 0.25f * std::max(r.like, 0.f) + 0.2f * E(LONELY) + 0.15f * T(CURIOUS), AIM_TALE, {Move::Tale, tl * 8});
        if (r.bond > 0.45f) want(0.25f + 0.35f * r.bond + 0.2f * E(FEAR), AIM_PROMISE, {Move::Promise, r.bond > 0.65f ? says::Promise::Stay : says::Promise::Help});
    }
    if (best.aim < 0) return false;
    c.done |= 1u << best.aim, me.talked |= 1ull << best.aim;
    c.plan = best.plan, c.person = best.who, c.thing = best.thing, c.urged = false;
    if (const int k = bridge(c, me, you, best.l, best.aim, best.who, best.w); k >= 0) best.l.link = int8_t(k), bridged_++;
    c.themeWho = best.who >= 0 ? best.who : best.l.whom, c.themeSpot = best.l.spot, c.quizzed = 0, c.themeTone = toneOf(best.l), c.matter = matter(best.l);
    c.last = best.aim;
    if (best.aim == AIM_RECALL) me.recounted[size_t(me.recountedAt++) % me.recounted.size()] = c.telling.at * 31u + c.telling.what; else if (best.aim != AIM_PAST) c.teller = -1;
    if (best.aim == AIM_PAST) c.teller = -1;
    if (best.aim == AIM_NEWS) me.gossip[size_t(me.gossipAt++) % me.gossip.size()] = uint16_t(best.l.arg * 1000 + best.who % 1000), c.news = best.l.arg;
    else c.lied = false;
    c.put(best.l);
    return true;
}

// The answer. Every move allows a handful of replies; which one it is depends on who is asked, and by whom.
void Stage::reply(Convo& c, Actor& me, Actor& you, const Line& l) {
    Mind& m = me.e.mind;
    Relation& r = m.relation(you.e.id);
    auto T = [&](Trait t) { return m.trait[t]; };
    auto E = [&](Emo t) { return m.emo[t]; };
    auto put = [&](Move k, int arg = 0, int about = -1) { c.put({k, arg, about}); };
    const float warm = clampf(0.55f * r.like + 0.6f * r.bond + 0.45f * (T(EMPATHY) - 0.45f) + 0.2f * (T(POLITE) - 0.4f) + 0.3f * m.social - 0.4f * E(ANGER) - 0.3f * E(CONTEMPT), -1, 1);
    const float faith = sat(0.35f + 0.45f * r.like + 0.35f * r.bond + 0.4f * (T(TRUSTING) - 0.4f) - 0.2f * T(CLEVER) * T(TOUCHY));
    const float bite = 0.5f * T(TEMPER) + 0.6f * E(ANGER) + 0.3f * T(PRIDE) - 0.5f * r.fear * T(COWARD) - 0.4f * std::max(r.like, 0.f);
    const bool shy = T(COWARD) > 0.55f || r.fear > 0.4f;
    // a debt is not carried away again when the money is there and so is the one it belongs to
    auto square = [&] {
        const Pact* p = pact(me, you.e.id, Pact::Pay);
        if (!p || c.done >> AIM_PAY & 1 || worth(me.purse, 3) < 0.8f * p->ml || honest(me, you.e.id) < 0.42f || !sayable(me, {Move::PaidBack})) return false;
        c.done |= 1u << AIM_PAY, put(Move::PaidBack);
        return true;
    };
    auto onward = [&] {
        if (square()) return;
        if (c.turns >= 3 * c.budget || !purpose(c, me, you, c.turns < c.budget ? 0.22f : 0.62f)) put(Move::Bye, r.like < -0.3f ? says::Bye::Cold : m.emo[GRIEF] > 0.5f || m.emo[SADNESS] > 0.6f ? says::Bye::Sad : r.bond > 0.3f ? says::Bye::Friend : says::Bye::Mate); };
    auto truth = [&](int asked) {
        namespace A = says::AskState;
        const int s = condition(me);
        const bool closed = warm < -0.25f || (T(PRIDE) > 0.65f && r.bond < 0.3f) || T(TOUCHY) > 0.75f;
        switch (asked) {
            case A::Wound: return closed ? me.e.mind.why.due(0.5f) ? int(S_::Private) : int(S_::Fine) : s == S_::Bleeding || s == S_::Pain || s == S_::Scared ? s : me.e.bleeding() > 0.05f ? int(S_::Bleeding) : int(S_::Pain);
            case A::Crying: return closed ? int(S_::Private) : s == S_::Grief || s == S_::Pain || s == S_::Scared || s == S_::Bleeding || s == S_::Lonely ? s : int(S_::Sad);
            case A::Angry: return closed ? int(S_::Private) : int(S_::Angry);
            case A::Shaking: return closed ? int(S_::Fine) : s == S_::Bleeding || s == S_::Pain || s == S_::Sick || s == S_::Grief ? s : int(S_::Scared);
            case A::Naked: return closed ? int(S_::Private) : int(S_::Ashamed);
            case A::Alone: return closed ? int(S_::Fine) : s == S_::Grief || s == S_::Sad ? s : int(S_::Lonely);
            case A::Sick: return closed ? int(S_::Fine) : int(S_::Sick);
            default: return closed && s != S_::Fine && s != S_::Great ? me.e.mind.why.due(0.5f) ? int(S_::Fine) : int(S_::Private) : s;
        }
    };

    if (l.topic == Topic::Count && l.move >= says::WORD_FIRST && l.move < Move::Count) {
        if (c.turns >= c.budget + 6) { onward(); return; }
        if (l.move == Move::Tide || l.move == Move::Told) { if (!grasps(c, me, you, l)) onward(); return; }
        if (l.move == Move::Grasp) { if (!explains(c, me, you, l)) onward(); return; }
        if (informs(c, me, you, l)) return;
        if (Line x; worded(me, you, l, x)) c.put(x); else onward();
        return;
    }
    switch (l.move) {
        case Move::Hail: {
            if (l.arg == says::Hail::Foe && r.like > -0.35f && r.known > 0.12f) { put(Move::HailBack, says::Hail::Mate); break; }
            // not now
            if (r.like < -0.55f && !shy) { put(Move::NoTalk, says::NoTalk::Hate); break; }
            if (E(GRIEF) > 0.65f || E(DESPAIR) > 0.65f) { put(Move::NoTalk, says::NoTalk::Sad); break; }
            if (std::max(E(ANGER), E(RAGE)) > 0.65f && warm < 0.4f) { put(Move::NoTalk, says::NoTalk::Angry); break; }
            if (std::max(E(FEAR), E(PANIC)) > 0.65f) { put(Move::NoTalk, says::NoTalk::Scared); break; }
            if (r.known > 0.12f && me.e.mind.why.due(0.25f + 0.25f * T(TALKATIVE)) && purpose(c, me, you)) break;      // it has been waiting for somebody to tell this to
            // some begin with who they are, some with how the other one looks
            if (!r.named && me.e.mind.why.due(0.10f + 0.25f * T(SOCIAL))) { put(Move::MyName, 0, me.e.id); if (me.e.mind.why.due(0.4f)) put(Move::AskName), c.done |= 1u << AIM_NAME; break; }
            if (r.known > 0.12f && looksLike(me, you) != S_::Fine && looksLike(me, you) != S_::Great && T(EMPATHY) > 0.45f && me.e.mind.why.due(0.35f)) { put(Move::AskState, says::AskState::General), c.done |= 1u << AIM_STATE; break; }
            put(Move::HailBack, l.arg == says::Hail::Stranger ? int(says::Hail::Stranger) : relation(me, you));
            if (!r.named && me.e.mind.why.due(0.45f)) put(Move::AskName), c.done |= 1u << AIM_NAME;
            else if (me.e.mind.why.due(0.4f)) c.carry = true;
            break;
        }
        case Move::HailBack:
            if (l.arg == says::Hail::Foe) { c.done |= 1u << AIM_VIEW | 1u << AIM_TALE | 1u << AIM_PRAISE; if (warm > -0.2f && !purpose(c, me, you)) put(Move::Bye, says::Bye::Cold); if (!c.n) { if (bite > 0.4f) c.put({Move::Count, 0, -1, Topic::Insult}); else put(Move::Bye, says::Bye::Cold); } break; }
            onward();
            break;
        case Move::NoTalk: me.refusedBy = you.e.id, me.refusedT = l.arg == says::NoTalk::Busy ? 40.f : 100.f; l.arg == says::NoTalk::Sad && warm > 0.1f ? put(Move::Aizuchi, says::Aizuchi::Sorrow) : put(Move::LetItBe, says::LetItBe::Later); if (l.arg == says::NoTalk::Angry || l.arg == says::NoTalk::Hate || l.arg == says::NoTalk::Busy) c.n = 0, put(Move::Bye, says::Bye::Cold); c.bye = true; break;
        case Move::AskName:
            if (warm < -0.4f) { put(Move::WontTell, says::WontTell::Ask); break; }
            if (!r.named && !(c.named & 1 << c.side(you.e.id)) && T(TOUCHY) + T(DOMINANT) > 1.1f && me.e.mind.why.due(0.4f)) { put(Move::AskName); break; }      // "you first"
            put(Move::MyName, 0, me.e.id);
            if (!r.named && !(c.named & 1 << c.side(you.e.id)) && me.e.mind.why.due(0.3f + 0.4f * T(POLITE))) put(Move::AskName);
            else if (me.e.mind.why.due(0.55f)) c.carry = true;
            break;
        case Move::MyName:
            if (!(c.named & 1 << c.side(me.e.id)) && !you.e.mind.named(me.e.id) && me.e.mind.why.due(0.6f + 0.4f * T(POLITE))) { put(Move::MyName, 0, me.e.id), c.carry = me.e.mind.why.due(0.6f); break; }
            if (me.e.mind.why.due(0.45f)) { onward(); break; }               // straight to what it has on its mind
            put(Move::Aizuchi, says::Aizuchi::Name, you.e.id), c.carry = true;
            break;

        // ---- how are you
        case Move::AskState: {
            const int s = truth(l.arg);
            put(Move::State, s);
            if (l.arg == says::AskState::General && warm > 0 && me.e.mind.why.due(0.55f) && !(c.done >> AIMS & 1)) put(Move::AndYou), c.done |= 1u << AIMS;
            break;
        }
        case Move::AndYou: put(Move::State, truth(says::AskState::General)); break;
        case Move::State: {
            const bool bad = l.arg != S_::Fine && l.arg != S_::Great && l.arg != S_::High;
            if (l.arg == S_::Private) { warm > 0.2f ? put(Move::Care, l.arg) : warm < -0.3f ? put(Move::Scorn, l.arg) : put(Move::LetItBe, says::LetItBe::Leave); break; }
            if (warm + 0.25f * me.e.mind.why.normal() < -0.12f) { put(Move::Scorn, l.arg); break; }
            put(Move::Care, l.arg);
            if (!bad) break;
            int who = -1, why = 0;
            // not only words
            if ((l.arg == S_::Bleeding || l.arg == S_::Pain) && feasible(me, you, P::Dress, who) && keen(me, you, P::Dress, who, why) > 0.42f) put(Move::Propose, P::Dress), c.plan = P::Dress, c.person = -1, c.done |= 1u << AIM_PLAN;
            else if (l.arg == S_::Hungry && me.purse.x > 0.3f && warm - 0.5f * T(GREED) > 0.05f) put(Move::Give, G::White), c.thing = G::White;
            else if (l.arg == S_::Hungry && feasible(me, you, P::Eat, who)) put(Move::Propose, P::Eat), c.plan = P::Eat, c.person = -1, c.done |= 1u << AIM_PLAN;
            else if ((l.arg == S_::Lonely || l.arg == S_::Bored) && feasible(me, you, P::Stroll, who)) { const int k = l.arg == S_::Bored && feasible(me, you, P::Play, who) ? P::Play : P::Stroll; put(Move::Propose, k), c.plan = k, c.person = -1, c.done |= 1u << AIM_PLAN; }
            else if ((l.arg == S_::Scared || l.arg == S_::Grief || l.arg == S_::Sad) && r.bond > 0.25f) put(Move::Promise, says::Promise::Stay);
            else if ((l.arg == S_::Angry || l.arg == S_::Sad || l.arg == S_::Pain || l.arg == S_::Bleeding) && !(c.done >> AIM_PAST & 1)) put(Move::AskPast, says::AskPast::What), c.done |= 1u << AIM_PAST;
            else if ((l.arg == S_::Sleepy || l.arg == S_::Tired) && feasible(me, you, P::Nap, who) && keen(me, you, P::Nap, who, why) > 0.45f) put(Move::Propose, P::Nap), c.plan = P::Nap, c.person = -1, c.done |= 1u << AIM_PLAN;
            break;
        }
        case Move::Care: if (l.arg == S_::Fine || l.arg == S_::Great || l.arg == S_::High || l.arg == S_::Private) onward(); else put(Move::Thanks, says::Thanks::Kind), c.carry = true; break;
        case Move::Scorn: if (bite > 0.30f) c.put({Move::Count, 0, -1, Topic::InsultBack}), c.sour = true; else put(Move::Bye, m.phys[TEARS] > 0.3f || T(TEARFUL) > 0.6f ? says::Bye::Sad : says::Bye::Cold); break;

        // ---- a memory, handed on piece by piece: what, how it felt, where, when, how it ended, and what one learns from it
        case Move::Theirs: if (c.teller != you.e.id) { put(Move::Aizuchi, says::Aizuchi::Wow), c.carry = true; break; } [[fallthrough]];
        case Move::PastAt: case Move::PastFelt: case Move::PastEnd: case Move::AskThen: case Move::AskFelt: case Move::Lesson: case Move::Taught: case Move::SameHere: recount(c, me, you, l, warm); break;

        // ---- what happened
        case Move::AskPast: {
            if (c.teller == me.e.id) { recount(c, me, you, l, warm); break; }
            namespace A = says::AskPast;
            int w = 0, id = -1, who = -1, when = 0;
            for (const Memory& k : m.memory) if (const int x = pastOf(k); x >= 0 && k.weight > w && (l.arg != A::Who || k.who >= 0)) w = k.weight, id = x, who = k.who, when = day - k.day;
            if (l.arg == A::What) {
                if (warm < -0.3f) put(Move::WontTell, says::WontTell::Ask);
                else if (id < 0) put(Move::Past, says::Past::Nothing);
                else if (namedPast(id) && who == you.e.id) { r.fear > 0.35f && T(COWARD) > 0.4f ? put(Move::WontTell, says::WontTell::Afraid) : put(Move::NoTalk, says::NoTalk::Hate); }
                else if (namedPast(id) && m.relation(who).fear > 0.5f && T(COWARD) > 0.5f && r.bond < 0.4f) put(Move::Past, id + 2);         // "somebody": afraid to say who
                else put(Move::Past, id, namedPast(id) ? who : -1), c.person = who;
            } else if (l.arg == A::Who) {
                if (who < 0) put(Move::DontKnow, says::DontKnow::Who);
                else if (m.relation(who).fear > 0.5f && r.bond < 0.5f && !me.e.mind.why.due(T(BRAVADO))) put(Move::WontTell, says::WontTell::Afraid);
                else put(Move::Past, id, who), c.person = who;
            } else put(Move::When, when <= 0 ? me.e.mind.why.due(0.4f) ? says::When::Now : says::When::Today : when < 8 ? says::When::Before : says::When::Old);
            break;
        }
        case Move::When: if (c.teller == you.e.id) { recount(c, me, you, l, warm); break; } put(Move::Aizuchi, warm > 0.1f ? says::Aizuchi::Sorrow : says::Aizuchi::Listen), c.carry = true; break;
        case Move::Past: {
            if (c.teller == you.e.id && warm > -0.25f) { recount(c, me, you, l, warm); break; }
            const int k = l.arg;
            namespace X = says::Past;
            if (k == X::Nothing) { put(Move::Aizuchi, says::Aizuchi::Listen), c.carry = true; break; }
            if (goodPast(k)) {
                if (warm > -0.05f) put(Move::Care, S_::Great); else put(Move::Scorn, S_::Great);
                break;
            }
            if (warm < -0.25f) { put(Move::Scorn, k == X::LostFriend || k == X::SawDeath ? S_::Grief : S_::Sad); break; }
            const bool hidden = k < X::LostFriend && k % 3 == 2;
            if (hidden && !(c.done >> (AIMS + 1) & 1)) { put(Move::Aizuchi, says::Aizuchi::Wow), put(Move::AskPast, says::AskPast::Who), c.done |= 1u << (AIMS + 1); break; }
            int why = 0;
            if (namedPast(k) && l.about >= 0 && l.about != me.e.id && !(c.done >> AIM_PLAN & 1) && me.e.hands()) if (Actor* v = find(l.about); v && !v->e.dead && !v->held && (site != FACTORY || me.place == AT_LOOSE) && keen(me, you, P::Attack, l.about, why) > 0.38f) {
                put(Move::Aizuchi, says::Aizuchi::Wow), put(Move::Propose, P::Attack, l.about), c.plan = P::Attack, c.person = l.about, c.done |= 1u << AIM_PLAN;
                break;
            }
            put(Move::Care, k == X::LostFriend || k == X::SawDeath ? S_::Grief : k < X::BetrayedThem ? S_::Pain : S_::Sad);
            if (me.e.mind.why.due(0.3f) && !(c.done >> (AIMS + 2) & 1)) put(Move::AskPast, says::AskPast::When), c.done |= 1u << (AIMS + 2);
            break;
        }

        // ---- news of somebody
        case Move::News: {
            enum { SHOCK, SIDE, AGAINST, DOUBT, COLD };
            const Relation* x = m.knows(l.about);
            const float like = x ? x->like + 0.6f * x->bond : 0;
            const int sort = l.arg <= N_::Armed ? 0 : l.arg <= N_::Couple ? 1 : 2;
            c.news = l.arg, c.person = l.about;
            int how = SHOCK;
            if (l.about == me.e.id) how = sort == 0 ? DOUBT : COLD;
            else if (faith < 0.24f && sort != 1) how = DOUBT;
            else if (sort == 0) how = like > 0.30f ? SIDE : like < -0.15f || T(TEMPER) > 0.6f ? AGAINST : me.e.mind.why.due(0.55f) ? SHOCK : AGAINST;
            else if (sort == 1) how = like > 0.25f ? SIDE : like < -0.15f || T(JEALOUS) > 0.6f ? AGAINST : me.e.mind.why.due(0.5f) ? SHOCK : COLD;
            else how = like > 0.20f || T(EMPATHY) > 0.6f ? SIDE : like < -0.25f || T(CRUEL) > 0.7f ? AGAINST : me.e.mind.why.due(0.5f) ? SHOCK : COLD;
            if (E(BOREDOM) > 0.6f && how == SHOCK && T(EMPATHY) < 0.35f) how = COLD;
            put(Move::React, l.arg * 5 + how);
            if (sort != 1 && how != COLD && how != DOUBT && r.bond + 0.5f * r.like > 0.25f && me.e.mind.why.due(0.5f)) put(Move::Promise, says::Promise::Secret);       // between the two of us
            break;
        }
        case Move::React: {
            const int kind = l.arg / 5, how = l.arg % 5, sort = kind <= N_::Armed ? 0 : kind <= N_::Couple ? 1 : 2;
            int why = 0;
            if (how == 0 || how == 3) put(Move::Source, sourceOf(c, me));
            else if (how == 4) onward();
            else if (how == 1 && sort == 2) {                         // "where is he?"
                if (vec3 at; findFor(me, says::AskWhere::Friend, c.person, at)) c.spot = at, put(Move::Where, placeOf(c.spot, me) * 2);
                else put(Move::DontKnow, says::DontKnow::Where);
            } else if (how == 2 && sort == 0 && !(c.done >> AIM_PLAN & 1) && me.e.hands() && (site != FACTORY || me.place == AT_LOOSE) && find(c.person) && !find(c.person)->e.dead && keen(me, you, P::Attack, c.person, why) > 0.40f)
                put(Move::Same), put(Move::Propose, P::Attack, c.person), c.plan = P::Attack, c.done |= 1u << AIM_PLAN;
            else if (how == 1 && sort == 0) put(Move::Differ), c.carry = false;
            else { const float mine = m.relation(c.person).like; put((how == 1) == (mine > -0.1f) ? Move::Same : Move::Differ); }
            break;
        }
        case Move::AskSource: put(Move::Source, sourceOf(c, me)); break;
        case Move::Source:
            if (l.arg == says::Source::Vague && faith < 0.6f) { put(Move::Differ), r.like = std::max(-1.f, r.like - 0.03f); break; }
            put(Move::Aizuchi, c.news >= N_::Weak && T(EMPATHY) > 0.35f ? says::Aizuchi::Sorrow : says::Aizuchi::Listen), c.carry = true;
            break;

        // ---- where is it
        case Move::AskWhere: {
            namespace W = says::AskWhere;
            vec3 at;
            const bool there = findFor(me, l.arg, l.about, at);
            const bool person = l.arg == W::Them || l.arg == W::Friend;
            const bool traitor = l.arg == W::Them && l.about >= 0 && bond(me, l.about) > 0.35f;                 // it will not give a friend away
            if (warm < -0.35f && T(DECEIT) < 0.5f) { put(Move::WontTell, says::WontTell::Ask); break; }
            if (traitor && T(DECEIT) < 0.4f) { put(Move::WontTell, says::WontTell::Ask); break; }
            const bool lie = (traitor || warm < -0.15f || (l.arg == W::Food && m.need[N_FOOD] > 0.5f)) && T(DECEIT) + 0.3f * T(GREED) > 0.55f && (site != FACTORY || me.place == AT_LOOSE);
            if (lie) { c.spot = spot(me, 0.10f, 0.3f), c.told = true, c.lied = true, c.seek = l.arg, put(Move::Where, placeOf(c.spot, me) * 2 + !person); break; }
            if (!there || l.arg == W::Exit) { put(Move::DontKnow, l.arg == W::Exit && !there ? says::DontKnow::What : says::DontKnow::Where); break; }
            c.spot = at, c.told = true, c.lied = false, c.seek = l.arg, put(Move::Where, placeOf(at, me) * 2 + !person);
            break;
        }
        case Move::Where: {                                       // off it goes, or there is more to say first
            c.going = true;
            const float r1 = me.e.mind.why.range(0, 1);
            int who = -1;
            if (r1 < 0.16f && r.bond > 0.1f && feasible(me, you, P::Stroll, who) && !(c.done >> AIM_PLAN & 1)) put(Move::Thanks, says::Thanks::Info), put(Move::Propose, P::Stroll), c.plan = P::Stroll, c.person = -1, c.done |= 1u << AIM_PLAN;       // "come with me"
            else if (r1 < 0.34f) put(Move::Aizuchi, says::Aizuchi::Wow), put(Move::Thanks, says::Thanks::Info), c.carry = me.e.mind.why.due(0.4f);
            else if (r1 < 0.46f && warm > 0) put(Move::Praise, T(POLITE) > 0.5f ? says::Praise::Kind : says::Praise::Smart);
            else if (r1 < 0.56f && T(GREED) < 0.6f && warm > -0.1f) put(Move::Thanks, says::Thanks::Info), put(Move::Promise, says::Promise::Pay);
            else if (r1 < 0.72f) put(Move::Thanks, says::Thanks::Info), c.carry = true;
            else put(Move::Thanks, says::Thanks::Info);
            break;
        }
        case Move::DontKnow: put(Move::Aizuchi, says::Aizuchi::Listen), c.carry = true; break;
        case Move::WontTell: if (bite > 0.35f) c.put({Move::Count, 0, -1, Topic::InsultBack}), c.sour = true; else put(Move::LetItBe, says::LetItBe::Leave), c.carry = true; break;
        case Move::AskGo: { const int p = me.will.busy ? placeOf(me.will.now.at, me) : 0; p > 0 ? put(Move::Going, p - 1) : put(Move::NoTalk, says::NoTalk::Busy); break; }
        case Move::Going: put(Move::Aizuchi, says::Aizuchi::Listen), c.carry = true; break;
        case Move::AskDoing: put(Move::NoTalk, says::NoTalk::Busy); break;
        case Move::Doing: put(Move::Aizuchi, says::Aizuchi::Listen), c.carry = true; break;

        // ---- a plan
        case Move::Propose: case Move::Urge: case Move::Counter: {
            int why = 0, who = -1;
            float s = keen(me, you, l.arg, l.about, why) + (l.move == Move::Urge ? 0.10f + 0.12f * r.fear : 0.f) + 0.12f * me.e.mind.why.normal();
            if (c.turns < 2 && me.e.mind.why.due(0.2f)) s -= 0.05f;
            c.plan = l.arg, c.person = l.about;
            if (s > 0.36f) { put(Move::Agree, l.arg, l.about); break; }
            // something else instead
            if (l.move == Move::Propose && warm > 0.05f && me.e.mind.why.due(0.5f)) {
                int best = -1, w2 = 0;
                float top = 0.40f;
                for (int k = 0; k < int(says::ARGS[int(Move::Propose)]); k++) { int w = -1, y = 0; if (k == l.arg || k == P::Attack || k == P::Rob || k == P::Rescue || !feasible(me, you, k, w)) continue; const float v = keen(me, you, k, w, y); if (v > top) top = v, best = k, w2 = w; }
                if (best >= 0) { put(Move::Counter, best, -1), c.plan = best, c.person = w2; break; }
            }
            put(Move::Decline, why);
            (void)who;
            break;
        }
        case Move::Agree: put(Move::Aizuchi, says::Aizuchi::Go), c.bye = true; break;
        case Move::Decline:
            if (!c.urged && (l.arg == says::Decline::Tired || l.arg == says::Decline::Scared || l.arg == says::Decline::Busy || l.arg == says::Decline::Dull || l.arg == says::Decline::Hopeless || l.arg == says::Decline::Forbidden) && me.e.mind.why.due(0.25f + 0.5f * T(STUBBORN))) { c.urged = true, put(Move::Urge, c.plan, c.person); break; }
            put(Move::LetItBe), c.carry = warm > 0 && me.e.mind.why.due(0.4f), c.bye = !c.carry;
            break;
        case Move::LetItBe: c.bye ? void() : onward(); break;

        // ---- give and take
        case Move::AskItem: {
            const bool got = has(me, l.arg);
            c.thing = l.arg;
            if (!got) { put(Move::Lack, l.arg); break; }
            const float give = 0.45f * r.like + 0.8f * r.bond + 0.45f * T(EMPATHY) + 0.35f * m.social - 0.55f * T(GREED) - 0.35f * T(SELFISH) + 0.45f * r.fear * T(COWARD) - (l.arg == G::Place ? 0.35f : 0.f) - (l.arg == G::Rag ? 0.2f + 0.3f * T(SHAMEFUL) : 0.f) + 0.12f * me.e.mind.why.normal();
            if (give > 0.10f) { put(Move::Give, l.arg); break; }
            if (const int g = covets(me, you); g >= 0 && g != l.arg && r.like > -0.4f) { put(Move::Trade, g), c.price = g; break; }
            put(Move::Deny, l.arg);
            break;
        }
        case Move::Give: put(Move::Thanks, says::Thanks::Item); break;
        case Move::Deny:
            if (T(GREED) * 0.6f + 0.5f * E(ANGER) + 0.35f * T(DOMINANT) - 0.7f * r.fear - 0.5f * std::max(r.like, 0.f) > 0.42f && chance(me, you) > 0.45f && (site != FACTORY || me.place == AT_LOOSE)) { c.put({Move::Count, 0, -1, Topic::Threaten}), c.rob = true, c.bye = true; break; }
            put(Move::Aizuchi, says::Aizuchi::Listen), c.carry = true, r.like = std::max(-1.f, r.like - 0.05f);
            break;
        case Move::Trade: {
            if (!has(me, l.arg)) { put(Move::Lack, l.arg); break; }
            // crumbs for something that keeps one alive is cheap
            const float ok = 0.74f + 0.4f * m.need[N_FOOD] - 0.5f * T(GREED) + 0.3f * std::max(r.like, 0.f) - (l.arg == G::Place ? 0.3f : 0.f) + 0.12f * me.e.mind.why.normal();
            put(ok > 0.42f ? Move::Deal : Move::NoDeal);
            break;
        }
        case Move::Lack: put(Move::Aizuchi, says::Aizuchi::Listen), c.carry = true; break;
        case Move::Deal: put(Move::Deal), c.bye = true; break;
        case Move::NoDeal: put(Move::Bye, r.like > 0.2f ? says::Bye::Mate : says::Bye::Cold); break;

        // ---- danger
        case Move::Warn: {
            const Relation* x = l.about >= 0 ? m.knows(l.about) : nullptr;
            const bool scoff = (x && x->like > 0.35f) || faith < 0.22f || T(BRAVADO) - 0.6f * T(COWARD) - 0.3f * r.respect + 0.15f * me.e.mind.why.normal() > 0.45f;
            put(scoff ? Move::Scoff : Move::Heed, l.arg, scoff ? -1 : l.about);
            break;
        }
        case Move::Heed: put(Move::Aizuchi, says::Aizuchi::Good), c.carry = true; break;
        case Move::Scoff: if (bite > 0.5f) put(Move::Bye, says::Bye::Cold); else onward(); break;

        // ---- guilt
        case Move::Accuse: {
            // it knows quite well whether it did
            const float honest = 0.5f * T(EMPATHY) + 0.35f * T(POLITE) + 0.5f * me.guilt + 0.35f * r.like + 0.5f * r.fear - 0.6f * T(DECEIT) - 0.3f * T(PRIDE) + 0.25f + 0.12f * me.e.mind.why.normal()
                + ([&] { for (int n : {N_::Thief, N_::Brute, N_::Cruel}) if (reckons(me, n, me.e.id, you.e.id) && knowing(me, n, me.e.id)) return true; return false; }() ? 0.22f : 0.f);      // it was seen at it, and by this very one: what is the use of denying it
            c.crime = l.arg;
            if (honest > 0.42f) put(Move::Admit, l.arg);
            else if (honest > 0.22f) put(Move::Excuse, l.arg);
            else {
                int who = -1;
                if (T(DECEIT) > 0.5f) for (const Relation& q : m.relations) if (q.like < -0.1f && q.id != you.e.id && find(q.id)) { who = q.id; break; }
                if (who >= 0 && l.arg != says::Accuse::Owes) put(Move::Blame, l.arg, who), c.person = who; else put(Move::DenyIt, l.arg);
            }
            break;
        }
        case Move::Admit: case Move::Excuse: {
            const float s = 0.30f + 0.5f * r.like + 0.6f * r.bond + 0.4f * T(EMPATHY) - 0.55f * T(GRUDGE) - 0.4f * E(ANGER) + (l.move == Move::Admit ? 0.22f : 0.f) + 0.12f * me.e.mind.why.normal();
            put(s > 0.18f ? Move::Forgive : Move::NoForgive);
            break;
        }
        case Move::DenyIt: put(faith + 0.15f * me.e.mind.why.normal() > 0.62f ? Move::Forgive : Move::NoForgive); break;
        case Move::Blame:
            if (faith + 0.2f * me.e.mind.why.normal() > 0.48f) put(Move::Aizuchi, says::Aizuchi::Wow), c.blamed = true, c.carry = false, c.bye = true;
            else put(Move::NoForgive);
            break;
        case Move::Forgive: put(Move::Promise, says::Promise::Help); break;
        case Move::NoForgive: if (bite > 0.35f) c.put({Move::Count, 0, -1, Topic::InsultBack}); else put(Move::Bye, says::Bye::Sad); c.bye = true, c.sour = true; break;
        case Move::Promise: put(Move::Thanks, says::Thanks::Word); break;
        case Move::Remind:
            if (l.arg != says::Promise::Pay) { put(Move::Promise, l.arg); break; }
            if (worth(me.purse, 3) > 0.3f && 0.3f + 0.4f * honest(me, you.e.id) + T(POLITE) + r.fear + r.like - T(GREED) > 0.3f) put(Move::PaidBack);
            else put(Move::NotYet), put(Move::Promise, says::Promise::Pay);
            break;
        case Move::PaidBack: put(Move::Thanks, says::Thanks::Item); break;
        case Move::NotYet: put(Move::LetItBe, says::LetItBe::Wait); break;

        // ---- opinions
        case Move::AskView: {
            const float g = opinion(me, l.arg);
            put(Move::View, l.arg * 3 + (g > 0.12f ? says::View::HumanGood : g < -0.12f ? says::View::HumanBad : says::View::HumanPlain) - says::View::HumanGood);
            c.view |= 1 << c.side(me.e.id);
            break;
        }
        case Move::View: {
            const int k = l.arg / 3, theirs = l.arg % 3;
            const float g = opinion(me, k);
            const int mine = g > 0.12f ? 0 : g < -0.12f ? 1 : 2;
            if (mine == theirs || (theirs == 2 && me.e.mind.why.due(0.6f))) put(Move::Same);
            else {
                put(Move::Differ);
                if (!(c.view >> c.side(me.e.id) & 1)) put(Move::View, k * 3 + mine), c.view |= 1 << c.side(me.e.id);
            }
            break;
        }
        case Move::Same: case Move::Differ: onward(); break;
        case Move::Tease:
            if (r.bond > 0.35f || (T(HUMOUR) > 0.6f && E(ANGER) < 0.3f)) put(Move::LaughOff);
            else put(Move::Retort, l.arg), c.sour = bite > 0.45f;
            break;
        case Move::Retort:
            if (T(CRUEL) + E(CONTEMPT) > 0.8f) c.put({Move::Count, 0, -1, Topic::Bully}), c.sour = true, c.bye = true;
            else put(warm > 0 ? Move::LaughOff : Move::Bye, warm > 0 ? 0 : says::Bye::Cold);
            break;
        case Move::LaughOff: onward(); break;
        case Move::Praise: put(Move::Flattered, l.arg); break;
        case Move::Flattered: onward(); break;
        case Move::Thanks:
            if (me.e.mind.why.due(l.arg == says::Thanks::Word || l.arg == says::Thanks::Kind || l.arg == says::Thanks::Company ? 0.7f : 0.35f)) onward();
            else put(Move::Welcome), c.carry = me.e.mind.why.due(0.35f);
            break;
        case Move::Welcome: onward(); break;
        case Move::Bye: square(), put(Move::ByeBack), c.bye = true; break;
        case Move::Aizuchi: onward(); break;
        case Move::Tale: {
            const int t = l.arg / 8, j = l.arg % 8 + 1;
            if (j < int(says::TALE_LINES[t])) put(Move::Tale, t * 8 + j); else onward();
            break;
        }
        case Move::ByeBack: case Move::BreakOff: c.bye = true; break;
        case Move::Count: if (c.sour && bite > 0.45f && !c.bye) c.put({Move::Count, 0, -1, Topic::Insult}); else if (!c.bye) put(Move::Bye, says::Bye::Cold); c.bye = true; break;
        default: onward(); break;                                                     // said in passing: a nod, and on
    }
}
// What it thinks of the world, -1 bad .. 1 good.
float Stage::opinion(const Actor& a, int view) const {
    namespace V = says::AskView;
    const Mind& m = a.e.mind;
    const float o = m.trait[OPTIMIST] - 0.5f, d = m.emo[DESPAIR];
    switch (view) {
        case V::Human: return m.trust + 0.9f * m.belief[B_HAND_KIND] - 0.9f * m.belief[B_HAND_CRUEL];
        case V::Ship: return 1.2f * (m.belief[B_SHIP] - 0.45f) + 0.5f * o - (m.contrary ? 1.2f : 0.f) + 0.3f;
        case V::Box: return 0.4f + 0.5f * o - 0.8f * m.trait[CLAUSTRO] - (m.contrary ? 1.f : 0.f);
        case V::Pit: return site == PIT ? 0.6f * o + 0.3f * m.trait[RESILIENT] - 0.35f : -0.8f;
        case V::Scissors: return m.trait[BRAVADO] > 0.75f ? 0.2f : -0.9f;
        case V::Cage: return 0.35f + 0.5f * o - 0.7f * m.need[N_FREEDOM] - 0.4f * m.need[N_PRIVACY];
        case V::Food: return m.belief[B_FED] - 0.45f - 0.4f * m.need[N_FOOD] + 0.3f * o;
        case V::Fly: return m.emo[CRAVING] > 0.5f ? 0.2f : -0.7f;
        case V::Future: return 1.2f * o + 0.6f * m.emo[HOPE] - 1.2f * d;
        case V::Death: return d > 0.5f ? 0.4f : -0.7f + 0.5f * m.trait[RESILIENT];
        case V::Dirt: return -0.9f * m.trait[CLEAN] + 0.3f;
        case V::Boss: return -0.4f + 0.7f * m.belief[B_HAND_CRUEL] * m.trait[DUTIFUL];
        case V::Night: return 0.3f - 0.8f * m.trait[JUMPY] + 0.4f * m.need[N_REST];
        case V::Life: return 0.9f * o + 0.5f * m.emo[JOY] - d - 0.5f * m.emo[SADNESS];
    }
    return 0;
}

// What has been said has been said: it changes both of them.
void Stage::heard(Convo& c, Actor& by, Actor& to, const Line& l, Fx& fx) {
    Mind &m = by.e.mind, &q = to.e.mind;
    const vec3 s = shoulder(by);
    Relation &rq = q.relation(by.e.id), &rm = m.relation(to.e.id);
    rq.known = sat(rq.known + 0.03f), rm.known = sat(rm.known + 0.02f);
    q.need[N_COMPANY] *= 0.93f, m.need[N_COMPANY] *= 0.93f, q.emo[LONELY] *= 0.95f, q.emo[BOREDOM] *= 0.94f, m.emo[BOREDOM] *= 0.95f;
    const float faith = sat(0.35f + 0.45f * rq.like + 0.35f * rq.bond + 0.3f * q.trait[TRUSTING]);
    if (l.topic == Topic::Count && (l.move == Move::Tide || l.move == Move::Told)) informed(c, by, to, l);
    if (l.topic == Topic::Count) lands(&c, by, to, l, fx);
    if (l.about >= 0 && l.about != by.e.id && l.about != to.e.id && m.named(l.about)) q.relation(l.about).named = true;        // a name goes from mouth to mouth
    switch (l.move) {
        case Move::Hail: case Move::HailBack: feel(to, S_TALKED, l.arg == says::Hail::Foe ? 0.f : 0.5f, by.e.id, s); break;
        case Move::MyName: rq.known = sat(rq.known + 0.25f), rq.named = true, c.named |= 1 << c.side(by.e.id); break;
        case Move::Care: feel(to, S_COMFORTED, 0.45f, by.e.id, s), closer(by, to, 0.018f); break;
        case Move::Scorn: feel(to, S_MOCKED, 0.45f, by.e.id, s); break;
        case Move::Tease: feel(to, S_MOCKED, rq.bond > 0.35f ? 0.15f : 0.5f, by.e.id, s); break;
        case Move::Praise: feel(to, S_TALKED, 1, by.e.id, s), q.add(SWAGGER, 0.12f), q.add(JOY, 0.08f), rq.like = std::min(1.f, rq.like + 0.05f); break;
        case Move::Same: closer(by, to, 0.02f); break;
        case Move::Differ: rq.like = std::max(-1.f, rq.like - 0.015f * (1 + q.trait[TOUCHY])); break;
        case Move::View: {
            // opinions rub off
            const int k = l.arg / 3;
            const float w = (l.arg % 3 == 0 ? 1.f : l.arg % 3 == 1 ? -1.f : 0.f) * 0.06f * faith;
            namespace V = says::AskView;
            if (k == V::Human) q.belief[B_HAND_KIND] = sat(q.belief[B_HAND_KIND] + w), q.belief[B_HAND_CRUEL] = sat(q.belief[B_HAND_CRUEL] - w);
            else if (k == V::Ship || k == V::Box) q.belief[B_SHIP] = sat(q.belief[B_SHIP] + w);
            else if (k == V::Pit || k == V::Death) q.belief[B_DEATH] = sat(q.belief[B_DEATH] - w);
            else if (w < 0) q.add(SADNESS, 0.03f);
            else q.add(HOPE, 0.03f);
            break;
        }
        case Move::News: {
            if (l.about < 0 || l.about == to.e.id) { if (l.arg <= N_::Traitor) feel(to, S_ACCUSED, 0.5f, by.e.id, s); break; }
            Relation& x = q.relation(l.about);
            const float bad = l.arg <= N_::Armed ? 1.f : l.arg == N_::Kind ? -0.8f : 0.f;
            x.like = clampf(x.like - 0.28f * faith * bad * (1 - 0.7f * x.bond), -1, 1), x.fear = sat(x.fear + 0.2f * faith * std::max(bad, 0.f) * (0.4f + q.trait[COWARD])), x.known = sat(x.known + 0.04f);
            if (faith > 0.24f) learnt(to, Ken::Deed, l.about, l.arg, s, false, by.e.id);
            reckon(by, l.arg, l.about, to.e.id);
            rumoured(to, l.about, by.e.id, l.arg);
            if (l.arg == N_::Rich || l.arg == N_::Room) q.add(ENVY, 0.10f * faith);
            for (Pact& p : by.pacts) if (p.kind == Pact::Secret && p.about == l.about && p.what == l.arg && p.to != to.e.id) p.strikes++;      // so much for its word
            to.gossip[size_t(to.gossipAt++) % to.gossip.size()] = uint16_t(l.arg * 1000 + l.about % 1000);
            // it passes from mouth to mouth and grows
            if (std::fabs(by.tale.charge) > std::fabs(to.tale.charge) && by.tale.about == l.about) to.tale = by.tale, to.tale.hops++, to.tale.charge = clampf(to.tale.charge * (0.72f + 0.55f * q.trait[DRAMA]), -1, 1);
            by.tale.charge *= 0.6f;
            if ((l.arg == N_::Hurt || l.arg == N_::Dying) && bond(to, l.about) > 0.12f) feel(to, S_FRIEND_DYING, 0.6f, l.about, s);
            break;
        }
        case Move::Theirs: c.facts |= 8; if (c.teller == by.e.id) handOn(c, by, to); if (l.about >= 0 && c.telling.valence < 0) q.relation(l.about).known = std::max(q.relation(l.about).known, 0.05f), feel(to, S_TALKED, 0.5f, by.e.id, s); break;
        case Move::PastAt: c.facts |= 1; if (c.teller == by.e.id) handOn(c, by, to); break;
        case Move::PastEnd: c.facts |= 2; if (c.teller == by.e.id) c.telling.end = uint8_t(l.arg), handOn(c, by, to); closer(by, to, 0.015f); break;
        case Move::PastFelt: c.facts |= 4; closer(by, to, 0.02f + 0.02f * q.trait[EMPATHY]), q.add(l.arg == says::PastFelt::Happy || l.arg == says::PastFelt::Warm ? JOY : l.arg == says::PastFelt::Angry ? ANGER : SADNESS, 0.08f * q.trait[EMPATHY]), m.emo[DISTRESS] *= 0.9f, m.phys[CORTISOL] *= 0.95f; break;
        case Move::Lesson: beware(to, l.arg, 0.4f + 0.6f * faith); break;
        case Move::Taught: rq.like = std::min(1.f, rq.like + 0.03f), rq.respect = sat(rq.respect + 0.04f); break;
        case Move::SameHere: closer(by, to, l.arg == says::SameHere::Me ? 0.05f : 0.015f); break;
        case Move::Past: if (c.teller == by.e.id) { c.facts |= l.about >= 0 ? 8 : 0; handOn(c, by, to); } if (!goodPast(l.arg) && l.arg != says::Past::Nothing) q.add(l.about >= 0 && bond(to, by.e.id) > 0.2f ? ANGER : SADNESS, 0.10f * q.trait[EMPATHY]), closer(by, to, 0.02f); if (l.about >= 0 && l.about != to.e.id && !goodPast(l.arg)) q.relation(l.about).like = std::max(-1.f, q.relation(l.about).like - 0.12f * faith); break;
        case Move::Where:
            if (c.told) to.told = {by.e.id, c.seek, c.person, c.spot, 40, c.lied};
            else to.told = {by.e.id, says::AskWhere::Friend, c.person, c.spot, 40};
            break;
        case Move::Agree: together(by, to, l.arg, l.about, fx), c.agreed = true; break;
        case Move::Give: if (has(by, l.arg)) handOver(by, to, l.arg, fx), closer(by, to, 0.05f), q.relation(by.e.id).trust.prove(Trust::Shared, 10), l.arg <= G::Black && m.trait[GREED] > 0.5f ? lend(by, to, 0.4f) : void(); break;
        case Move::Deny: q.vexed(by.e.id, 0.10f); break;
        case Move::Deal:
            // the one asked first gives what was asked for, and gets the price
            if (!c.struck && c.price >= 0 && c.thing >= 0) {
                c.struck = true;
                Actor &gives = has(to, c.thing) ? to : by, &pays = &gives == &to ? by : to;
                if (has(gives, c.thing)) {
                    const bool can = has(pays, c.price);
                    handOver(gives, pays, c.thing, fx), closer(by, to, 0.03f), agreed[Pact::Lease]++;
                    if (can) handOver(pays, gives, c.price, fx); else lend(gives, pays, 1);                  // on credit
                }
            }
            break;
        case Move::PaidBack: repay(by, to, fx), rq.like = std::min(1.f, rq.like + 0.08f); break;
        case Move::NotYet: rq.like = std::max(-1.f, rq.like - 0.05f); if (Pact* p = pact(by, to.e.id, Pact::Pay); p && p->left < 5) p->strikes++, p->left = std::max(p->left, 60.f); break;
        case Move::Warn: feel(to, S_WARNED, 0.5f, by.e.id, s); if (l.about >= 0) q.relation(l.about).fear = sat(q.relation(l.about).fear + 0.12f * faith); else if (l.arg == says::Warn::Hand) q.belief[B_HAND_CRUEL] = sat(q.belief[B_HAND_CRUEL] + 0.05f * faith); break;
        case Move::Accuse: feel(to, S_ACCUSED, 0.6f, by.e.id, s), by.settled |= 1u << l.arg; break;
        case Move::Admit: q.emo[ANGER] *= 0.75f; break;
        case Move::Blame: break;
        case Move::Forgive:
            feel(to, S_FORGIVEN, 1, by.e.id, s), rm.like = std::max(rm.like, 0.f) + 0.05f, m.emo[ANGER] *= 0.5f, closer(by, to, 0.05f), truce(by, to, 300);
            for (Memory& k : m.memory) if (k.who == to.e.id && k.valence < 0) k.weight = uint8_t(k.weight / 3);
            break;
        case Move::NoForgive: m.vexed(to.e.id, 0.12f), q.add(FEAR, 0.08f), rm.like = std::max(-1.f, rm.like - 0.15f); break;
        case Move::Promise:
            if (l.arg == says::Promise::Stay) pledge(by, to, Pact::Stay, 300);
            else if (l.arg == says::Promise::Help) pledge(by, to, Pact::Help, 600);
            else if (l.arg == says::Promise::Secret) { if (c.news >= 0 && c.person >= 0) pledge(by, to, Pact::Secret, 900, 0, c.person, c.news); }
            else if (rq.owes > 0) pledge(by, to, Pact::Pay, 60, rq.owes);
            if (l.arg == says::Promise::Stay) closer(by, to, 0.07f), q.emo[FEAR] *= 0.85f, q.emo[GRIEF] *= 0.92f; else if (l.arg == says::Promise::Help) closer(by, to, 0.03f); break;
        case Move::Thanks: rq.like = std::min(1.f, rq.like + 0.04f), rm.like = std::min(1.f, rm.like + 0.03f), feel(to, S_TALKED, 0.6f, by.e.id, s); break;
        case Move::Tale: closer(by, to, 0.012f); if (l.arg % 8 == 0) feel(to, S_TALKED, 0.8f, by.e.id, s); break;
        case Move::AskState: if (l.arg) closer(by, to, 0.01f); break;
        case Move::Count: if (l.topic == Topic::Insult || l.topic == Topic::InsultBack || l.topic == Topic::Bully) feel(to, S_MOCKED, 0.6f, by.e.id, s); else if (l.topic == Topic::Threaten) feel(to, S_ARMED, 0.5f, by.e.id, s); break;
        default: break;
    }
}

// Mouth, face and hands go together.
void Stage::utter(Convo& c, Actor& a, Actor& o, const Line& l, Fx& fx) {
    struct Turn { int& v; const int was; ~Turn() { v = was; } } turn_{voicing_, voicing_};
    voicing_ = a.e.id;
    a.said = Topic::Count, a.sound = Voice::None, a.rank = 1, a.breath = 0;
    const vec3 face = restToWorld(o, {0, 55, 8});
    const bool hush_ = l.move == Move::News || l.move == Move::Source || (l.move == Move::Propose && (l.arg == P::Escape || l.arg == P::Rob || l.arg == P::Attack)) || (l.move == Move::WontTell && l.arg == says::WontTell::Afraid);
    if (l.about >= 0 && l.about != a.e.id && !a.e.mind.named(l.about) && a.e.hands()) if (const Actor* x = find(l.about)) act(a, Act::Point, restToWorld(*x, {0, 50, 0}), 1.1f, 1.6f);      // no name for it: that one there
    const float force = l.move == Move::BreakOff ? 0.75f : l.move == Move::NoForgive || l.move == Move::Accuse ? 0.55f : hush_ ? 0.22f : 0.36f, g = 0.40f + 0.65f * force;
    if (l.topic != Topic::Count) say(a, l.topic, force + 0.15f, fx);
    else {
        if (!pronounce(a, l, g, fx, &o, &c)) a.speaking = l.about >= 0 ? 2.2f : 1.5f;
    }
    if (l.move == Move::Tale && l.arg % 8 == 0) { told_.push_back(l.arg / 8); if (told_.size() > 45) told_.erase(told_.begin()); }
    remembers(a, o.e.id, l);
    if (onLine) onLine(a, o, l);
    // ---- the face
    using enum Mien;
    auto wear = [&](std::initializer_list<Mien> k) { a.wear = anyOf(a, k), a.wearT = 0.6f + (a.speaking > 0 ? a.speaking : 1.5f); };
    auto hands = [&](std::initializer_list<Act> k, float p, float secs = 1.5f, vec3 at = {}) { if (a.e.hands() && a.e.mind.why.due(p)) act(a, anyOf(a, k), len2(at) > 0 ? at : face, 0.95f, secs); };
    Actor* third = l.about >= 0 ? find(l.about) : nullptr;
    const vec3 there = third && third != &a ? restToWorld(*third, {0, 45, 0}) : face;
    a.order.lean = {};
    if (const says::Word* k = l.topic == Topic::Count ? word(l.move, l.arg) : nullptr) {
        const bool him = l.move == Move::OfHuman || (l.move == Move::Tide && l.arg >= says::Tide::HFed && l.arg <= says::Tide::HSpared);
        toneFace(a, k->tone, him && length(eye - shoulder(a)) < 2 ? eye : there, a.speaking);
        if (k->tone == 'k') a.order.lean = {0.22f, 0, 0};
        o.regard = restToWorld(a, {0, 55, 8}), o.regardT = 0.6f + a.speaking;
        return;
    }
    switch (l.move) {
        case Move::Hail: case Move::HailBack:
            if (l.arg == says::Hail::Foe) wear({Scornful, Annoyed, Wary}), hands({Act::Crossed, Act::HandsHips}, 0.5f);
            else if (l.arg >= says::Hail::Friend) wear({Beam, Smile, Tender}), hands({Act::Wave, Act::Cheer, Act::Beckon, Act::Pat}, 0.9f);
            else wear({Smile, Calm, Curious}), hands({Act::Wave, Act::Shrug, Act::HandsBehind}, 0.7f, 1.2f);
            break;
        case Move::AskState: case Move::Care: wear({Tender, Uneasy, Sad}), hands({Act::Reach, Act::Pat, Act::HandOnChest, Act::HoldHand}, 0.6f); a.order.lean = {0.12f, 0, 0}; break;
        case Move::State:
            betrays(a, l.arg);
            switch (l.arg) {
                case S_::Pain: case S_::Bleeding: wear({Grimace, Wince, Teeth}), hands({Act::HoldWound, Act::GripBelly}, 0.9f, 2, restToWorld(a, sorest(a))); break;
                case S_::Scared: wear({Dread, Nervous, Uneasy}), hands({Act::HugSelf, Act::WringHands, Act::BiteFingers}, 0.8f, 2); break;
                case S_::Sad: case S_::Grief: case S_::Lonely: wear({Sad, Forlorn, Weeping}), hands({Act::WipeTears, Act::HugSelf, Act::HandsLap}, 0.7f, 2); break;
                case S_::Angry: wear({Furious, Annoyed}), hands({Act::Fists, Act::ShakeFist}, 0.8f); break;
                case S_::Hungry: wear({Forlorn, Greedy}), hands({Act::GripBelly}, 0.8f, 2); break;
                case S_::Ashamed: wear({Bashful, Mortified}), hands({Act::HideBody}, 1, 2.5f); break;
                case S_::Sleepy: case S_::Tired: wear({Sleepy}), hands({Act::Stretch, Act::WipeBrow}, 0.7f); break;
                case S_::Bored: wear({Bored}), hands({Act::Shrug, Act::DrumFingers}, 0.7f); break;
                case S_::Sick: wear({Queasy}), hands({Act::GripBelly, Act::HandOnChest}, 0.7f, 2); break;
                case S_::High: wear({High}), hands({Act::Dance, Act::SwingArms}, 0.9f, 2); break;
                case S_::Private: wear({Wary, Annoyed}), hands({Act::Crossed, Act::Shrug}, 0.7f); break;
                case S_::Old: wear({Resigned, Calm}), hands({Act::RubArm}, 0.6f); break;
                default: wear({Smile, Proud, Calm}), hands({Act::Shrug, Act::HandsHips, Act::ChestThump}, 0.6f);
            }
            break;
        case Move::Scorn: case Move::Tease: case Move::Scoff: wear({Sneer, Scornful, Laugh, TongueOut}), hands({Act::PointLaugh, Act::Flick, Act::Shrug, Act::FingerWag, Act::Akanbe}, 0.9f); break;
        case Move::Theirs: wear({Uneasy, Shocked, Curious, Thinking}), hands({Act::Point, Act::TalkHands, Act::PalmsOut, Act::CoverMouth}, 0.9f, 1.8f, there); a.order.lean = {0.15f, 0, 0}; break;
        case Move::PastAt: wear({Thinking, Calm}), hands({Act::Point, Act::TalkHands, Act::ChinRub}, 0.9f, 1.7f); break;
        case Move::PastEnd: c.telling.valence > 0 || l.arg == says::PastEnd::Healed || l.arg == says::PastEnd::Avenged || l.arg == says::PastEnd::Saved ? wear({Relieved, Proud, Smile}) : wear({Resigned, Sad, Hollow}); hands({Act::TalkHands, Act::Shrug, Act::HandOnChest, Act::ThumbUp}, 0.85f); break;
        case Move::PastFelt:
            switch (l.arg) {
                case says::PastFelt::Scared: wear({Dread, Uneasy, Shivering}), hands({Act::HugSelf, Act::PeekFingers, Act::WringHands}, 0.95f, 2); break;
                case says::PastFelt::Hurt: wear({Wince, Grimace}), hands({Act::PressWound, Act::RubSpot}, 0.95f, 2, restToWorld(a, sorest(a))); break;
                case says::PastFelt::Angry: wear({Furious, Grudge}), hands({Act::ShakeFist, Act::Fists}, 0.95f, 2); break;
                case says::PastFelt::Happy: wear({Beam, Laugh}), hands({Act::FistPump, Act::ArmsWide, Act::HoldSides}, 0.95f, 2); break;
                case says::PastFelt::Warm: wear({Tender, Smile}), hands({Act::HandOnChest, Act::HugSelf}, 0.95f, 2); break;
                case says::PastFelt::Ashamed: wear({Mortified, Bashful}), hands({Act::Facepalm, Act::NapeCover}, 0.95f, 2); break;
                default: wear({Hollow, Sad}), hands({Act::HandsLap, Act::PalmsUpLimp}, 0.95f, 2);
            }
            break;
        case Move::AskThen: case Move::AskFelt: wear({Curious, Uneasy, Tender}), hands({Act::Listen, Act::ChinRub, Act::Beckon}, 0.7f); a.order.lean = {0.16f, 0, 0}; break;
        case Move::Lesson: wear({Wary, Thinking}), hands({Act::FingerWag, Act::TapHead, Act::Point}, 0.95f, 1.8f); break;
        case Move::Taught: wear({Calm, Smile, Thinking}), hands({Act::Salute, Act::ThumbUp, Act::HandOnChest, Act::TapHead}, 0.7f); break;
        case Move::SameHere: l.arg == says::SameHere::Me ? wear({Sad, Tender, Shocked}) : wear({Calm, Thinking}); hands({Act::HandOnChest, Act::TalkSelf, Act::Pat}, 0.85f); break;
        case Move::Past: { const bool g2 = goodPast(l.arg); g2 ? wear({Beam, Proud, Tender}) : l.arg == says::Past::LostFriend || l.arg == says::Past::SawDeath ? wear({Grief, Hollow, Weeping}) : a.e.mind.trait[TEMPER] > 0.5f ? wear({Indignant, Furious, Grudge}) : wear({Sad, Wince, Forlorn}); hands(g2 ? std::initializer_list<Act>{Act::ChestThump, Act::Cheer} : std::initializer_list<Act>{Act::ShakeFist, Act::HoldWound, Act::HugSelf, Act::ClawHead}, 0.85f, 1.8f); break; }
        case Move::News: wear({Scheming, Wary, Curious}), hands({Act::CoverMouth, Act::Point}, 0.95f, 1.9f, there); a.order.lean = {0.22f, 0, 0}; break;
        case Move::React:
            switch (l.arg % 5) {
                case 0: wear({Shocked, Horror}), hands({Act::CoverMouth, Act::PalmsOut, Act::HandsKnees}, 0.8f); break;
                case 1: l.arg / 5 >= N_::Weak ? wear({Dread, Uneasy, Shocked}) : l.arg / 5 >= N_::Kind ? wear({Smile, Beam}) : wear({Indignant, Annoyed}); hands({Act::HandOnChest, Act::PalmsOut}, 0.6f); break;
                case 2: l.arg / 5 >= N_::Weak ? wear({Gloat, Sneer}) : wear({Glare, Grudge, Jealous}); hands({Act::ShakeFist, Act::CrackFists, Act::Fists}, 0.7f); break;
                case 3: wear({Wary, Thinking, Scornful}), hands({Act::ChinRub, Act::Crossed, Act::FingerWag}, 0.8f); break;
                default: wear({Bored, Calm}), hands({Act::Shrug}, 0.7f);
            }
            break;
        case Move::Where: case Move::Going: wear({Calm, Thinking, Smile}), hands({Act::Point}, 1, 1.6f, c.spot + vec3{0, 0.03f, 0}); break;
        case Move::Propose: case Move::Urge: case Move::Counter:
            if (l.arg == P::Attack || l.arg == P::Rob) wear({Scheming, Grudge, Smug}), hands({Act::CrackFists, Act::Point, Act::CoverMouth}, 0.95f, 1.7f, there);
            else if (l.arg == P::Escape || l.arg == P::Hide) wear({Scheming, Nervous, Wary}), hands({Act::CoverMouth, Act::Beckon}, 0.95f, 1.7f);
            else if (l.arg == P::Rescue || l.arg == P::Dress) wear({Uneasy, Tender}), hands({Act::Beckon, Act::Point}, 0.95f, 1.5f, there);
            else wear({Smile, Beam, Hopeful}), hands({Act::Beckon, Act::Pat, Act::Point, Act::Cheer}, 0.95f, 1.5f);
            break;
        case Move::Agree: case Move::Deal: wear({Smile, Beam, Proud, Smug}), hands({Act::Pat, Act::Cheer, Act::CrackFists, Act::ShakeHand}, 0.9f, 1.3f); break;
        case Move::Decline: case Move::Deny: case Move::NoDeal: wear({Annoyed, Wary, Uneasy}), hands({Act::PalmsOut, Act::Crossed, Act::Shrug}, 0.85f); break;
        case Move::AskItem: wear({Greedy, Begging, Hopeful}), hands({a.e.mind.trait[DOMINANT] > 0.6f ? Act::MoneyRub : Act::Supplicate, Act::Reach}, 0.95f, 1.7f); break;
        case Move::Give: case Move::PaidBack: wear({Smile, Tender, Proud}); break;
        case Move::Warn: wear({Dread, Wary, Uneasy}), hands({Act::PointTremble, Act::FingerWag, Act::PalmsOut}, 0.9f, 1.7f, there); break;
        case Move::Heed: wear({Uneasy, Nervous, Relieved}), hands({Act::CoverMouth, Act::HandOnChest}, 0.6f); break;
        case Move::Accuse: wear({Glare, Indignant, Furious}), hands({Act::Point, Act::ShakeFist}, 1, 1.8f); a.order.lean = {0.18f, 0, 0}; break;
        case Move::Admit: case Move::Excuse: wear({Sad, Mortified, Uneasy}), hands({Act::Clasp, Act::NapeCover, Act::Supplicate, Act::Grovel}, 0.9f, 1.8f); a.order.lean = {0.2f, 0, 0}; break;
        case Move::DenyIt: case Move::Blame: wear({Indignant, Innocent, Nervous}), hands({Act::PalmsOut, Act::Point, Act::Shrug}, 0.9f, 1.6f, there); break;
        case Move::Forgive: wear({Relieved, Tender, Smile}), hands({Act::Pat, Act::ShakeHand}, 0.8f); break;
        case Move::NoForgive: wear({Furious, Glare, Grudge}), hands({Act::Fists, Act::ShakeFist, Act::CrackFists}, 0.95f, 1.8f); break;
        case Move::Retort: wear({Indignant, Furious, Mortified}), hands({Act::Point, Act::ShakeFist, Act::HandsHips}, 0.9f); break;
        case Move::LaughOff: wear({Laugh, Beam}), hands({Act::HoldSides, Act::Pat}, 0.8f); break;
        case Move::Praise: wear({Beam, Smile, Innocent}), hands({Act::SlowClap, Act::Cheer, Act::Point}, 0.8f); break;
        case Move::Flattered: wear({Bashful, Proud, Smug}), hands({Act::NapeCover, Act::ChestThump, Act::RubArm}, 0.85f); break;
        case Move::Thanks: case Move::Welcome: wear({Smile, Relieved, Tender}), hands({Act::HandOnChest, Act::Wave, Act::Clasp}, 0.6f, 1.2f); break;
        case Move::Bye: case Move::ByeBack: l.move == Move::Bye && l.arg == says::Bye::Cold ? wear({Annoyed, Scornful}) : l.move == Move::Bye && l.arg == says::Bye::Sad ? wear({Forlorn, Sad}) : wear({Smile, Calm}); hands({Act::Wave}, l.move == Move::Bye && l.arg >= says::Bye::Cold ? 0.f : 0.8f, 1.1f); break;
        case Move::BreakOff: l.arg == says::BreakOff::Hurt ? wear({Grimace}) : wear({Shocked, Panic, Dread}); break;
        case Move::NoTalk: l.arg == says::NoTalk::Sad ? wear({Hollow, Sad}) : l.arg == says::NoTalk::Scared ? wear({Dread, Terror}) : wear({Annoyed, Glare}); hands({Act::PushAway, Act::PalmsOut}, 0.7f); break;
        case Move::Aizuchi: l.arg == says::Aizuchi::Wow ? wear({Shocked, Curious}) : l.arg == says::Aizuchi::Sorrow ? wear({Sad, Tender}) : wear({Calm, Smile, Thinking}); break;
        case Move::Promise: wear({Tender, Proud}), hands({Act::ChestThump, Act::ShakeHand, Act::HoldHand}, 0.9f); break;
        case Move::View: case Move::Differ: case Move::Same: case Move::AskView: case Move::Tale: wear({Thinking, Calm, Curious, Resigned}), hands({Act::ChinRub, Act::Shrug, Act::Steeple, Act::Point, Act::HandsBehind, Act::PalmsUpLimp}, 0.55f, 1.8f); break;
        case Move::Dread: wear({Dread, Uneasy, Nervous}), hands({Act::HugSelf, Act::PointTremble, Act::BiteFingers}, 0.8f, 1.8f); break;
        case Move::Pain: wear({Wince, Grimace}), hands({Act::PressWound, Act::HoldWound}, 0.8f, 1.8f, restToWorld(a, sorest(a))); break;
        case Move::Ill: l.arg == says::Ill::Better ? wear({Relieved, Smile}) : l.arg == says::Ill::Away || l.arg == says::Ill::Dirty || l.arg == says::Ill::Apart ? wear({Wary, Uneasy, Queasy}) : wear({Queasy, Uneasy, Tender}); hands({Act::PalmsOut, Act::CoverMouth, Act::HandOnChest}, 0.7f); break;
        case Move::Wind: l.arg == says::Wind::Laugh || l.arg == says::Wind::Proud ? wear({Laugh, Beam}) : l.arg == says::Wind::Kind ? wear({Tender, Smile}) : l.arg == says::Wind::Stink ? wear({Scornful, Queasy}) : wear({Bashful, Innocent, Curious}); hands({Act::HoldSides, Act::ShooAway, Act::Shrug, Act::CoverMouth}, 0.8f); break;
        case Move::Rally: case Move::Order: wear({Proud, Glare, Calm}), hands({Act::Point, Act::FistPump, Act::Beckon}, 0.9f); break;
        case Move::Ack: wear({Calm, Proud, Smile}), hands({Act::Salute, Act::ThumbUp}, 0.9f, 1); break;
        case Move::Turf: l.arg == says::Turf::ComeIn || l.arg == says::Turf::Gift || l.arg == says::Turf::Nice ? wear({Smile, Proud, Tender}) : l.arg == says::Turf::Lost || l.arg == says::Turf::Leaving ? wear({Forlorn, Annoyed}) : wear({Glare, Annoyed, Proud}); hands({Act::Point, Act::HandsHips, Act::PalmsOut}, 0.8f); break;
        case Move::Count: wear({Furious, Glare, Scornful}), hands({Act::ShakeFist, Act::Point}, 0.9f); break;
        default: wear({Curious, Calm, Thinking}), hands({Act::Shrug, Act::ChinRub, Act::PalmsOut}, 0.5f);
    }
    // the listener's face follows
    o.regard = restToWorld(a, {0, 55, 8}), o.regardT = 0.6f + a.speaking;
}

// The two of them have the word between them. They listen when everybody listens to one, they let a scream pass and somebody's words right
// beside them; but they do not wait until the whole room is silent.
bool Stage::turnIn(const Convo& c, const Actor& me) const {
    if (me.speaking > 0.06f) return false;
    for (auto& up : actors) {
        const Actor& k = *up;
        if (&k == &me || k.hidden || k.speaking <= 0.10f) continue;
        if (k.e.id == c.who[0] || k.e.id == c.who[1]) return false;
        const float d = k.body >= 0 && me.body >= 0 ? length(foot(k) - foot(me)) : 0;
        const bool star = k.held || k.e.id == focus || k.place == AT_PRESS;
        if (c.stalled < (star ? 3.f : k.rank >= 3 && d < 0.35f ? 1.8f : d < 0.10f ? 0.8f : 0.f)) return false;
    }
    return true;
}
bool Stage::awaited(const Actor& a) {
    const Deed d = a.will.chain[0].deed;
    return a.will.chained > 0 && a.will.chain[0].meant && d != D_CHAT && d != D_GREET && d != D_RUMOUR && !Will::idle(d);
}
void Stage::dialogue(float dt, Fx& fx) {
    peace_ = std::max(0.f, peace_ - dt);
    for (Happening& h : events_) h.t += dt;
    std::erase_if(events_, [](const Happening& h) { return h.t > 8; });
    for (Convo& c : convos_) {
        if (c.over) continue;
        Actor *a = find(c.who[0]), *b = find(c.who[1]);
        if (!a || !b) { part(c, 0); continue; }
        quiet_ = std::max(quiet_, 1.f);                           // the others keep it down
        // ---- does it still hold?
        Actor* broken = nullptr;
        int cause = -1;
        for (Actor* k : {a, b}) {
            if (const int why_ = unfit(*k, k == a ? b->e.id : a->e.id); why_ != -1) broken = k, cause = why_;
        }
        if (!broken && length(shoulder(*a) - shoulder(*b)) > 0.19f) broken = a, cause = -2;
        if (!broken && why.builds(dt * 0.10f))
            for (auto& x : actors) if (Actor* v = victimOf(*x); v && v != a && v != b && x.get() != a && x.get() != b && x->will.step > 0 && length(shoulder(*x) - shoulder(*a)) < 0.22f) { broken = x->e.mind.why.due(0.5f) ? a : b, cause = says::BreakOff::Fight; break; }
        if (broken) {
            Actor* other = broken == a ? b : a;
            for (Actor* k : {a, b}) if (k->speaking > 0 && (k == broken || cause != says::BreakOff::Fight)) hush(*k, fx);
            // the one who still can says so
            Actor* s = cause == says::BreakOff::Hand && broken->held ? other : broken;
            if (cause == -3 && s->speaking <= 0) { Line l = instead(*s); if (l.move == Move::NoTalk) utter(c, *s, s == a ? *b : *a, l, fx); }
            if (cause >= 0 && !c.leaves && !c.bye && !s->e.dead && !s->held && !s->e.mind.ordeal.rules() && s->speaking <= 0) utter(c, *s, s == a ? *b : *a, {Move::BreakOff, cause}, fx);
            shelve(c), part(c, -0.05f);
            continue;
        }
        // ---- eyes on each other, feet still
        for (Actor* k : {a, b}) {
            Actor* o = k == a ? b : a;
            k->think = std::max(k->think, 0.3f), k->will.waits = std::max(k->will.waits, 0.2f);      // what it still means to do is not forgotten over it
            if (k->regardT < 0.2f) k->regard = restToWorld(*o, {0, 55, 8}), k->regardT = 0.35f;
            faces(*k, foot(*o), dt, fx);
        }
        c.t += dt, c.lull = std::max(0.f, c.lull - dt), c.chimed = std::max(0.f, c.chimed - dt);
        if (c.t > 240) { part(c, 0.2f); continue; }
        Actor &me = c.turn ? *b : *a, &you = c.turn ? *a : *b;
        if (me.speaking > 0.03f) continue;
        if (c.open) {                                             // that line is out
            c.open = false;
            const Line l = c.line[c.at - 1];
            heard(c, me, you, l, fx), overheard(c, me, you, l, fx);
            if (const int w = l.about >= 0 ? l.about : l.whom; w >= 0 && w != me.e.id && w != you.e.id) c.spoken = w, c.since = 0; else c.since++;
            if (asks(l)) c.query = l, c.asker = me.e.id, c.n = c.at, c.carry = false; else if (answers(c.query, l) && c.asker == you.e.id) c.query = {};
            if (c.at < c.n) c.wait = why.range(0.12f, 0.35f);
            else {
                // now the other one has the word
                c.turn ^= 1, c.turns++;
                const Mind& q = you.e.mind;
                c.wait = why.range(0.15f, 0.45f) + 0.25f * q.stiff() + 0.12f * (1 - q.trait[CLEVER]) + lull(you, l);
                c.n = c.at = 0, c.ready = false, c.answering = 0;
                const bool closing = c.bye;
                if (c.carry && !closing && l.move != Move::BreakOff) { c.carry = false; c.turn ^= 1; if (c.turns >= c.budget || !purpose(c, me, you)) c.put({Move::Bye, bond(me, you.e.id) > 0.3f ? says::Bye::Friend : says::Bye::Mate}); }      // it goes on speaking after that small sound
                else if (closing && l.move != Move::Bye) { finale(c, *a, *b, fx); part(c, 0.35f + (c.agreed ? 0.3f : 0.f) + 0.2f * you.e.mind.relation(me.e.id).like); }
                else reply(c, you, me, l);
                if (!c.over && !c.n) { finale(c, *a, *b, fx); part(c, 0.3f); }
            }
            continue;
        }
        // one of them has something to see to that has been waiting: it says so, and they go on another time, from here
        if (c.at == 0 && c.n && !c.ready) settle(c, me, you), c.ready = true;
        const bool amid = c.n && (c.line[0].move == Move::Agree || (c.line[0].move == Move::Tale && c.line[0].arg % 8 && c.turns < 60));       // they have only just agreed on something, or are in the middle of a story
        if (c.at == 0 && !c.leaves && !c.bye && !amid && (c.called & 1 << c.side(me.e.id) || (c.turns - c.from >= 3 + int(4 * me.e.mind.trait[POLITE] + 4 * me.e.mind.trait[TALKATIVE]) && awaited(me)))) {
            // what it has been asked it answers first
            if (c.answering) {
                c.n = c.answering;
                Line& l = c.line[c.n - 1];
                if (l.move == Move::Counter) l = {Move::Decline, says::Decline::Busy}; else if (l.move == Move::Trade) l = {Move::Deny, c.thing};
            } else shelve(c), c.n = 0;
            c.leaves = true, c.carry = false, c.put({Move::BreakOff, says::BreakOff::Need}), c.wait = std::min(c.wait, 0.2f), me.refusedBy = you.e.id, me.refusedT = 12, me.excused = true;
        }
        if ((c.wait -= dt) > 0) continue;
        if (c.at >= c.n) { part(c, 0); continue; }
        me.breath = 0;
        if (!turnIn(c, me)) { c.wait = 0.10f, c.stalled += 0.10f; continue; }      // it does not talk into somebody else's words
        c.stalled = 0;
        if (Line x; !c.answering && remark(c, me, you, x)) { utter(c, me, you, x, fx), c.wait = 0.25f; continue; }      // what goes on round them comes first
        if (Line& l = c.line[c.at]; (l.topic == Topic::Count && !moved(me, heart::words(l.move, l.arg))) || !decent(me, you, l)) {       // it was going to say something that it does not feel
            l = c.answering == c.at + 1 ? owed(me, you, c.reply) : instead(me, l.move);
            if (l.move == Move::NoTalk) c.n = c.at + 1, c.bye = true, you.refusedBy = me.e.id, you.refusedT = l.arg == says::NoTalk::Sad ? 60.f : 110.f;
        }
        utter(c, me, you, c.line[c.at], fx), c.at++, c.open = true;
    }
    std::erase_if(convos_, [](const Convo& c) { return c.over; });
    // ---- whoever was told where to go
    for (auto& up : actors) {
        Actor& a = *up;
        if (a.told.from < 0 || a.e.dead || a.held || a.talking >= 0) continue;
        a.told.left -= dt;
        namespace W = says::AskWhere;
        const float d = flat(a.told.at - foot(a));
        if (d < 0.055f && std::fabs(a.told.at.y - foot(a).y) < 0.03f) {
            vec3 at;
            const bool true_ = findFor(a, a.told.what, a.told.who, at) && length(at - foot(a)) < 0.10f;
            Relation& r = a.e.mind.relation(a.told.from);
            if (true_) r.like = std::min(1.f, r.like + 0.08f), r.respect = sat(r.respect + 0.05f);
            else if (!a.told.lied) a.wear = Mien::Uneasy, a.wearT = 1.5f;          // it had been there, once
            else if (a.told.what != W::Them && a.told.what != W::Friend) {      // people walk away, crumbs do not
                feel(a, S_BETRAYED, 0.55f, a.told.from), a.settled &= ~(1u << says::Accuse::Lied);
                a.wear = Mien::Indignant, a.wearT = 2.5f;
                if (a.e.hands()) act(a, Act::ShakeFist, restToWorld(a, {0, 60, 40}), 1.1f, 1.6f);
            }
            a.told.from = -1;
        } else if (a.told.left <= 0) a.told.from = -1;
    }
}
// How often it has said that to that one, and how long ago: 0 never, 1 just now.
float Stage::stale(const Actor& a, int to, int move, int arg) const {
    float w = 0;
    for (const Actor::Voiced& v : a.voiced) if (v.what == uint32_t(move * 4096 + arg)) {
        const float age = std::max(0.f, float(now()) - float(v.at)) / 1000;            // days
        w = std::max(w, (v.to == to ? 1.f : 0.45f) / (1 + (v.to == to ? 0.5f : 2.f) * age));
    }
    return w;
}
// Something happens beside them, or one of them sees what the other has: nobody just goes on talking then.
bool Stage::remark(Convo& c, Actor& me, Actor& you, Line& out) {
    if (c.t < 1.5f || c.lull > 0) return false;
    const Mind& m = me.e.mind;
    auto fits = [&](int bit, Move k, int arg, int about = -1) {
        if (c.noted >> bit & 1) return false;
        Line l{k, arg, about};
        if (!sayable(me, l)) return false;
        c.noted |= 1u << bit, out = l, c.lull = 4;
        return true;
    };
    for (const Happening& h : events_) {
        if (h.t > 3.5f || h.who == me.e.id || length(h.at - shoulder(me)) > 0.24f) continue;
        namespace W = says::Wind;
        const bool fun = m.trait[HUMOUR] > 0.5f, his = h.who == you.e.id;
        if (h.kind == Happening::Fart && fits(0, Move::Wind, fun ? int(W::Laugh) : his ? int(W::Stink) : me.e.mind.why.due(0.5f) ? int(W::Who) : int(W::Stink))) return true;
        if (h.kind == Happening::Pee && fits(1, Move::Wind, his ? m.trait[EMPATHY] > 0.55f ? int(W::Kind) : int(W::See) : int(W::See))) return true;
        if (h.kind == Happening::Cough && fits(2, Move::Ill, his ? m.trait[EMPATHY] > 0.6f ? int(says::Ill::Cover) : int(says::Ill::Away) : int(says::Ill::Apart))) return true;
        if (h.kind == Happening::Death && fits(3, Move::Dread, m.trait[COWARD] > 0.5f ? says::Dread::Rising : says::Dread::Uneasy)) return true;
        if (h.kind == Happening::Bang && fits(4, Move::Warn, says::Warn::Gun)) return true;
    }
    if (menaced(me) && length(hand_.p - shoulder(me)) < 0.20f && fits(5, Move::Warn, says::Warn::Hand)) return true;
    for (const Fly& f : flies) if (f.wing > 0 && length(f.p - shoulder(you)) < 0.05f && fits(6, Move::Warn, says::Warn::Fly)) return true;
    if (you.e.bleeding() > 0.10f && m.trait[EMPATHY] > 0.35f && fits(7, Move::AskState, says::AskState::Wound)) return true;
    if (dark > 0.6f && m.trait[COWARD] > 0.5f && me.e.mind.why.due(0.2f) && fits(8, Move::Warn, says::Warn::Dark)) return true;
    return false;
}
// Those who stand by have ears as well: they take in what is said, and one of them puts in a word of his own.
void Stage::overheard(Convo& c, Actor& by, Actor& to, const Line& l, Fx& fx) {
    const bool memory = c.teller == by.e.id && (l.move == Move::Past || l.move == Move::Theirs || l.move == Move::PastEnd || l.move == Move::PastAt), news = l.move == Move::News;
    Actor* third = nullptr;
    float top = 0.55f;
    if (news && l.about >= 0) if (Actor* x = find(l.about); x && x != &by && x != &to && !x->e.dead && !x->hidden && x->e.hears() && x->e.mind.phys[AWAKE] > 0.3f && x->will.nap <= 0 && length(shoulder(*x) - shoulder(by)) < 0.14f) rumoured(*x, x->e.id, by.e.id, l.arg);      // it hears itself spoken of
    for (auto& up : actors) {
        Actor& x = *up;
        if (&x == &by || &x == &to || x.e.dead || x.hidden || x.talking >= 0 || x.e.mind.out() || x.will.nap > 0 || x.dying > 0 || x.e.mind.phys[AWAKE] < 0.3f || length(shoulder(x) - shoulder(by)) > 0.17f) continue;
        const Mind& m = x.e.mind;
        const float ear = 0.25f + 0.5f * m.trait[CURIOUS] - 0.5f * m.arousal();
        if (memory && x.e.mind.why.due(ear)) handOn(c, by, x), listeners++;
        if (l.topic == Topic::Count && (l.move == Move::Tide || l.move == Move::Told) && l.whom != x.e.id && x.e.mind.why.due(ear)) { Convo k; informed(k, by, x, l), listeners++; }
        if (news && l.about >= 0 && l.about != x.e.id && x.e.mind.why.due(ear)) {       // that is how a rumour gets about
            x.gossip[size_t(x.gossipAt++) % x.gossip.size()] = uint16_t(l.arg * 1000 + l.about % 1000), listeners++;
            Relation& r = x.e.mind.relation(l.about);
            const bool bad = l.arg <= N_::Armed;
            r.like = clampf(r.like + (bad ? -0.05f : 0.02f) * sat(0.4f + 0.5f * bond(x, by.e.id) + 0.4f * m.trait[TRUSTING]), -1, 1);
        }
        if (const Relation* q = m.knows(by.e.id); x.speaking > 0 || x.held || c.chimed > 0 || (q && q->like < -0.4f)) continue;
        const float w = 0.45f * m.trait[TALKATIVE] + 0.35f * m.trait[SOCIAL] + 0.2f * m.trait[CURIOUS] - 0.3f * m.trait[COWARD] + 0.5f * x.e.mind.why.range(0, 1) - (x.will.busy && stanceOf(x.will.now.deed) != Stance::Calm ? 0.4f : 0.f);
        if (w > top) top = w, third = &x;
    }
    if (!third || !by.e.mind.why.due(0.35f)) return;
    Mind& m = third->e.mind;
    Line o{Move::Aizuchi, says::Aizuchi::Listen};
    switch (l.move) {
        case Move::Tide: case Move::Told: o = {Move::Echo, l.arg}; break;
        case Move::News: { const Relation* x = m.knows(l.about); const float like = x ? x->like : 0; o = {Move::React, l.arg * 5 + (l.about == third->e.id ? 3 : like > 0.25f ? 1 : like < -0.15f ? 2 : by.e.mind.why.due(0.5f) ? 0 : 4)}; break; }
        case Move::Past: case Move::Theirs: case Move::PastEnd: {
            const int k = memory ? m.annals.find(c.telling, 900) : -1;
            if (k >= 0 && m.annals.log[size_t(k)].from != by.e.id) o = {Move::SameHere, m.annals.log[size_t(k)].src == Trace::Saw ? says::SameHere::Saw : says::SameHere::Heard};
            else o.arg = c.teller >= 0 && c.telling.valence < 0 ? says::Aizuchi::Sorrow : says::Aizuchi::Wow;
            break;
        }
        case Move::View: case Move::Praise: case Move::Accuse: o = {bond(*third, by.e.id) + third->e.mind.relation(by.e.id).like + 0.4f * by.e.mind.why.normal() > 0 ? Move::Same : Move::Differ}; break;
        case Move::Warn: o = {m.trait[BRAVADO] > 0.65f ? Move::Scoff : Move::Heed, l.arg}; break;
        case Move::Tease: if (m.trait[HUMOUR] > 0.45f) { cry(*third, Voice::Laugh, 0.35f, fx), c.chimed = 5, chimes++; return; } return;
        case Move::State: o.arg = l.arg == S_::Fine || l.arg == S_::Great || l.arg == S_::High || l.arg == S_::Private ? int(says::Aizuchi::Listen) : int(says::Aizuchi::Sorrow); break;
        case Move::Lesson: o.arg = by.e.mind.why.due(0.5f) ? says::Aizuchi::Wow : says::Aizuchi::Yes; break;
        default: return;
    }
    if (!sayable(*third, o)) return;
    third->regard = restToWorld(by, {0, 55, 8}), third->regardT = 2.5f, third->think = std::max(third->think, 1.2f);
    if (!saying(*third, o.move, o.arg, 0.3f, fx)) third->speaking = std::max(third->speaking, bank && bank->ready() ? 0.f : 1.2f);
    if (onLine) onLine(*third, by, o);
    if (third->e.hands() && third->order.left <= 0.05f) act(*third, o.move == Move::Differ ? Act::Crossed : o.arg == says::Aizuchi::Sorrow ? Act::HandOnChest : by.e.mind.why.due(0.5f) ? Act::Listen : Act::TalkHands, third->regard, 0.9f, 1.5f);
    for (Actor* k : {&by, &to}) k->regard = restToWorld(*third, {0, 55, 8}), k->regardT = 1.1f;         // they turn round to it
    c.wait += std::max(third->speaking, 0.4f) + 0.2f, c.chimed = 7, chimes++;
    closer(by, *third, 0.01f);
}
void Stage::happen(Happening::Kind k, int who, vec3 at) { events_.push_back({k, who, at, 0}); if (events_.size() > 24) events_.erase(events_.begin()); happened[k]++; }
// How it ends: they go and do what came of it.
void Stage::finale(Convo& c, Actor& a, Actor& b, Fx& fx) {
    for (Actor* k : {&a, &b}) {
        Actor& o = k == &a ? b : a;
        if (k->told.from == o.e.id && k->told.left > 39) queue(*k, D_WANDER, -1, -1, true, k->told.at, 0.035f), k->think = 0;
        const bool loose_ = site != FACTORY || k->place == AT_LOOSE;
        if (c.rob && c.line[0].move == Move::Count && k == (c.turn ? &a : &b)) { if (loose_ && c.thing <= G::Black) queue(*k, D_ROB, o.e.id, -1, true, foot(o), 0.036f); else if (loose_) queue(*k, D_FIGHT, o.e.id, -1, true, foot(o), 0.034f); k->think = 0; }
        else if (c.sour && loose_ && k->e.hands() && !c.rob) {
            const Mind& m = k->e.mind;
            const Relation& r = k->e.mind.relation(o.e.id);
            if (0.5f * m.emo[ANGER] + 0.5f * m.emo[RAGE] + 0.35f * m.trait[TEMPER] + 0.3f * std::max(-r.like, 0.f) - 0.5f * r.fear + 0.2f * o.e.mind.why.range(0, 1) > 0.52f) { queue(*k, o.e.mind.why.due(0.4f) ? D_SHOVE : D_FIGHT, o.e.id, -1, true, foot(o), 0.034f), k->think = 0; break; }
        }
    }
    if (c.blamed && c.person >= 0)
        for (Actor* k : {&a, &b}) if (k->e.id == c.who[0]) { Relation& r = k->e.mind.relation(c.person); r.like = std::max(-1.f, r.like - 0.25f); }
    (void)fx;
}

Convo Stage::said(Actor& by, Actor& to, std::initializer_list<Line> lines, Fx& fx) {
    Convo c;
    c.who[0] = by.e.id, c.who[1] = to.e.id;
    int k = 0;
    for (const Line& l : lines) {
        Actor &x = k % 2 ? to : by, &y = k % 2 ? by : to;
        if (l.move == Move::AskItem) c.thing = l.arg;
        if (l.move == Move::Trade) c.price = l.arg;
        if (l.move == Move::News) c.news = l.arg, c.person = l.about;
        heard(c, x, y, l, fx), k++;
    }
    return c;
}
