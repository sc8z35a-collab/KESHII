// Only what it has seen, heard or suffered can come over its lips. Everybody keeps a small book of what it knows: who was
// where, what lies where, who did what to whom, and whether it was there or was merely told.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace N_ = says::News;
namespace W = says::AskWhere;

static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

Ken* Stage::ken(Actor& a, Ken::Kind k, int id, int what) {
    for (Ken& e : a.ken) if (e.kind == k && e.id == id && e.what == what) return &e;
    return nullptr;
}
void Stage::learnt(Actor& a, Ken::Kind k, int id, int what, vec3 at, bool saw, int from) {
    if (Ken* e = ken(a, k, id, what)) {
        if (saw || !e->saw) e->saw |= saw, e->from = from;
        e->at = at, e->when = lived_, e->day = day, e->n = uint16_t(std::min(int(e->n) + 1, 9999));
        return;
    }
    if (a.ken.size() >= 64) {                                 // the oldest goes first; a deed is kept longer than the place of a crumb
        size_t old = 0;
        auto age = [&](const Ken& e) { return float(day - e.day) * 600 + float(lived_ - e.when) - (e.kind == Ken::Deed ? 900.f : 0.f); };
        for (size_t i = 1; i < a.ken.size(); i++) if (age(a.ken[i]) > age(a.ken[old])) old = i;
        a.ken[old] = a.ken.back(), a.ken.pop_back();
    }
    a.ken.push_back({k, saw, id, what, from, 1, day, lived_, at});
}
// 0 it knows nothing of it, 1 it has been told, 2 it was there.
int Stage::knowing(const Actor& a, int news, int who) const {
    int best = 0;
    for (const Ken& e : a.ken) if (e.kind == Ken::Deed && e.id == who && e.what == news && day - e.day < 14) best = std::max(best, e.saw ? 2 : 1);
    if (best < 2) for (const Memory& k : a.e.mind.memory) if (k.who == who && k.weight > 0 && newsOf(k.what) == news) best = 2;      // it was done to itself, or before its eyes
    return best;
}
// What the others know cannot be looked up in their heads. Whoever stood there with its eyes on it knows; whoever it has told, or was told by; and
// everybody knows what he has done himself. All the rest it takes for strangers to the thing, also when it is wrong about that.
void Stage::reckon(Actor& a, int news, int who, int other) {
    if (other == a.e.id) return;
    if (Ken* e = ken(a, Ken::Deed, who, news)) if (std::find(e->too.begin(), e->too.end(), other) == e->too.end()) e->too[e->tooAt++ % e->too.size()] = other;
}
bool Stage::reckons(const Actor& a, int news, int who, int other) const {
    if (other == who) return true;
    for (const Ken& e : a.ken) if (e.kind == Ken::Deed && e.id == who && e.what == news) if (e.from == other || std::find(e.too.begin(), e.too.end(), other) != e.too.end()) return true;
    return false;
}
int Stage::newsOf(Stim s) {
    switch (s) {
        case S_ROBBED: case S_BURGLED: case S_GIFT_TAKEN: return N_::Thief;
        case S_PUNCHED: case S_PUSHED: case S_SEE_FIGHT: return N_::Brute;
        case S_STABBED: case S_SHOT: case S_EYE_LOST: case S_HUMILIATED: case S_SLEEVE_OFF: return N_::Cruel;
        case S_SEE_DEATH: case S_FRIEND_DEAD: return N_::Killer;
        case S_BETRAYED: return N_::Traitor;
        case S_GUN_DRAWN: case S_AIMED: return N_::Armed;
        case S_HELPED: case S_NURSED: case S_RESCUED: case S_COMFORTED: case S_CONSOLED: case S_DRESSED_WOUND: return N_::Kind;
        case S_PASSED: case S_BOXED: case S_SEE_CHOSEN: return N_::Boxer;
        case S_ROOM_LOST: return N_::Room;
        default: return -1;
    }
}
// A look around, three times a second.
void Stage::witness(Actor& a, float dt) {
    if (a.e.dead || a.hidden || (a.kenT -= dt) > 0) return;
    a.kenT += 0.33f + 0.05f * a.e.mind.why.pause(0, 1);
    if (a.e.mind.out() || a.e.mind.phys[AWAKE] < 0.35f || a.will.nap > 0 || !a.e.sees()) return;
    auto lies = [&](Ken::Kind k, int id, vec3 p) { if (seen(a, p)) learnt(a, k, id, 0, p, true, -1); };
    for (auto& up : actors) {
        Actor& x = *up;
        if (&x == &a || x.hidden) continue;
        const vec3 s = shoulder(x);
        if (!seen(a, s)) continue;
        const int id = x.e.id;
        learnt(a, Ken::Who, id, 0, foot(x), true, -1);
        auto deed = [&](int news) { learnt(a, Ken::Deed, id, news, foot(x), true, -1); };
        if (x.e.dead) continue;
        if (x.dying > 0) deed(N_::Dying);
        if (x.e.bleeding() > 0.06f || x.e.exposed() > 0.15f) deed(N_::Hurt);
        if (x.e.naked()) deed(N_::Shame);
        if (x.e.ill > 0.3f || x.e.sick() > 0.45f) deed(N_::Sick);
        if (x.e.blood < 0.7f) deed(N_::Weak);
        if (x.e.demented) deed(N_::Mad);
        if (x.passed) deed(N_::Boxer);
        if (Thing* t = x.item >= 0 ? thing(x.item) : nullptr; t && (t->sharp() || t->kind == Thing::Gun)) deed(N_::Armed);
        if (x.purse.x * 3 + x.purse.y > 1.2f) deed(N_::Rich);
        if (following(x) > 1) deed(N_::Leader);
        if (x.mate >= 0 && x.mate != a.e.id) if (Actor* o = find(x.mate); o && seen(a, shoulder(*o)) && flat(foot(*o) - foot(x)) < 0.10f) deed(N_::Couple);
        if ((cage.owner[0] == id || cage.owner[1] == id) && planAt(foot(x)).room(foot(x))) deed(N_::Room);
        // what is it doing there, and to whom?
        if (Actor* v = victimOf(x); v && x.will.step > 0 && flat(foot(*v) - foot(x)) < 0.09f) {
            const Deed d = x.will.now.deed;
            const int news = d == D_ROB ? N_::Thief : d == D_FIGHT || d == D_GRAPPLE || d == D_BULLY ? N_::Brute : N_::Cruel;
            deed(news), reckon(a, news, id, v->e.id);
            for (auto& o : actors) if (o.get() != &a && o.get() != &x && !o->e.dead && !o->hidden && flat(foot(*o) - foot(x)) < 0.5f && seen(a, shoulder(*o)) && dot(body::dirWorld(o->g, {0, 0, 1}), normalize(s - shoulder(*o))) > 0.4f) reckon(a, news, id, o->e.id);
            if (seen(x, shoulder(a))) learnt(x, Ken::Deed, id, news, foot(x), true, -1), reckon(x, news, id, a.e.id);      // and it has noticed that somebody saw it
        }
        if (x.will.busy && x.will.step > 0 && (x.will.now.deed == D_NURSE || x.will.now.deed == D_DRESS || x.will.now.deed == D_CONSOLE || x.will.now.deed == D_HELP)) deed(N_::Kind);
    }
    for (size_t i = 0; i < crumbs.size(); i++) if (const Crumbs& k = crumbs[i]; k.food == 0 && k.ml > 0.05f && k.owner < 0) lies(Ken::Food, int(i), k.p);
    if (site == HOME) if (const Feeder d = feederAt(foot(a)); d.there && d.white && *d.white + *d.black > 0.4f) lies(Ken::Food, 1000, d.at);
    for (const Thing& t : things) {
        if (t.body < 0 || t.holder >= 0) continue;
        const vec3 p = phys.bodies[size_t(t.body)].p;
        if (t.kind == Thing::Ball || t.kind == Thing::Block) lies(Ken::Toy, t.id, p);
        else if (t.sharp()) lies(Ken::Blade, t.id, p);
    }
    for (const Loose& l : loose) if (l.body >= 0 && l.keeper < 0 && !l.held) lies(Ken::Sleeve, l.id, phys.bodies[size_t(l.body)].p);
    // and what is no longer where it was
    std::erase_if(a.ken, [&](const Ken& e) {
        if (e.kind == Ken::Deed || e.when > lived_ - 0.01) return false;
        return seen(a, e.at) || (e.kind != Ken::Who && !exists(e));
    });
}
// Things are eaten and swept away while nobody looks. It does not know that yet, but the book must not point at nothing.
bool Stage::exists(const Ken& e) {
    switch (e.kind) {
        case Ken::Food: return e.id >= 1000 || (size_t(e.id) < crumbs.size() && crumbs[size_t(e.id)].ml > 0.05f && flat(crumbs[size_t(e.id)].p - e.at) < 0.03f);
        case Ken::Toy: case Ken::Blade: { const Thing* t = thing(e.id); return t && t->holder < 0; }
        case Ken::Sleeve: return std::any_of(loose.begin(), loose.end(), [&](const Loose& l) { return l.id == e.id && l.keeper < 0; });
        default: return true;
    }
}
// What it wants to find, as far as it knows: the nearest one it has seen itself or been told of.
bool Stage::findFor(const Actor& me, int what, int who, vec3& at) const {
    const vec3 f = foot(me);
    if (what == W::Exit) {
        if (site == HOME && storeyOf(f) >= 0) at = {planAt(f).x0, planAt(f).level(0), planAt(f).d / 2 - 0.02f};
        else if (site == PIT) at = {0.47f, f.y, -0.30f};
        else return false;
        return true;
    }
    const bool person = what == W::Them || what == W::Friend;
    const Ken::Kind k = person ? Ken::Who : what == W::Food ? Ken::Food : what == W::Toy ? Ken::Toy : what == W::Blade ? Ken::Blade : Ken::Sleeve;
    float best = 1.6f;
    bool any = false;
    for (const Ken& e : me.ken) {
        if (e.kind != k || (person && e.id != who)) continue;
        if (person && (day != e.day || lived_ - e.when > 40)) continue;                    // it may be anywhere by now
        if (const float d = way(f, e.at); d < best) best = d, at = e.at, any = true;
    }
    return any;
}

// ------------------------------------------------------------------------------------------------- is it so?
// Whether a sentence of this kind can be true where and how it is right now. Opinions, wishes and cries always are.
bool Stage::truth(const Actor& a, Topic t, int to) const {
    const Mind& m = a.e.mind;
    const vec3 f = foot(a);
    const Actor* o = nullptr;
    for (auto& x : actors) if (x->e.id == to) o = x.get();
    auto near = [&](auto&& is, float r = 0.6f) { for (auto& x : actors) if (x.get() != &a && !x->hidden && flat(foot(*x) - f) < r && is(*x)) return true; return false; };
    auto any = [&](auto&& is) { return is(a) || near(is); };
    auto have = [&](int kind) { for (const Thing& k : things) if (int(k.kind) == kind) return true; return false; };
    auto remembers = [&](std::initializer_list<Stim> s) { for (const Memory& k : m.memory) if (k.weight > 0) for (Stim x : s) if (k.what == x) return true; return false; };
    const bool hand = hand_.there;
    switch (t) {
        case Topic::HandNear: return a.held ? fears(a) > 0.25f || a.agony.byHand > 0 : menaced(a);
        case Topic::WarnHand: return threat_ && fears(a) > 0.2f;
        // to him, and only for what his own hand has just done to it: who else it was, or nobody, it knows very well
        case Topic::HumanOw: case Topic::HumanStop: case Topic::HumanWhy: case Topic::HumanSorry: case Topic::HumanSwear: return a.agony.byHand > 0 && a.agony.by == -1;
        case Topic::Hate: case Topic::KnowCruel: return to >= 0 || a.agony.byHand > 0 || (m.dread() > 0.35f && m.trust < 0.1f);
        case Topic::KnowKind: case Topic::Trust: case Topic::GiftJoy: case Topic::Treated: return to >= 0 || (m.trust > -0.1f && a.agony.byHand <= 0);
        case Topic::Grabbed: return a.held || hand || a.grabT[0] > 0 || a.grabT[1] > 0;
        case Topic::WarnGun: return hand_.tool == 4 || near([&](const Actor& x) { return x.item >= 0 && std::any_of(things.begin(), things.end(), [&](const Thing& k) { return k.id == x.item && k.kind == Thing::Gun; }); });
        case Topic::Scissors: return hand && hand_.tool != 0;
        case Topic::Naked: case Topic::ShameLong: return a.e.naked() || m.shamed > 0;
        case Topic::SeeNaked: return near([](const Actor& x) { return x.e.naked(); });
        case Topic::Dressed: case Topic::Coat: return !a.e.naked();
        case Topic::BloodSee: return any([](const Actor& x) { return x.e.bleeding() > 0.02f || x.e.blood < 0.97f || x.e.dead; }) || remembers({S_SEE_BLOOD, S_SEE_CUT, S_SEE_TORN});
        case Topic::Death: case Topic::CheckAlive: return near([](const Actor& x) { return x.e.dead || x.dying > 0 || x.e.mind.out(); }, 1.2f) || remembers({S_SEE_DEATH, S_SEE_CORPSE, S_FRIEND_DEAD});
        case Topic::FriendHurt: case Topic::DontDie: return near([](const Actor& x) { return x.e.bleeding() > 0 || x.e.mind.painTotal() > 0.1f || x.dying > 0 || x.e.dead || x.e.blood < 0.95f; }, 1.2f);
        case Topic::Fly: case Topic::FlySwat: return !flies.empty();
        case Topic::Feeder: return site == HOME && feederAt(f).there;
        case Topic::Dark: return dark > 0.35f || a.place == AT_BOX || a.place == AT_POCKET;
        case Topic::Door: return site == HOME;
        case Topic::Blind: case Topic::EyeLost: return !a.e.sees() || a.e.sees() < 2;
        case Topic::NoArms: return a.e.hands() < 2;
        case Topic::PartLost: return a.e.volume < 0.99f || a.e.hands() < 2;
        case Topic::Sick: case Topic::Fever: case Topic::Virus: return a.e.sick() > 0.05f || m.phys[INFECTION] > 0.03f || m.phys[NAUSEA] > 0.1f;
        case Topic::Infected: return m.phys[INFECTION] > 0.03f || a.e.sick() > 0.05f;
        case Topic::VirusFear: return any([](const Actor& x) { return x.e.sick() > 0.1f; }) || !flies.empty();
        case Topic::Old: return a.e.old() || a.e.mind.phys[STIFFNESS] > 0.3f;
        case Topic::Pinned: return a.pinned || a.bind || a.place == AT_PRESS;
        case Topic::MikanWant: return have(Thing::Mikan) || hand;
        case Topic::PodJoy: return podThere && podUpright() && inPod(foot(a));
        case Topic::Hot: case Topic::HotBeg: return a.burnT > 0 || a.burn > 0 || a.bind == 2;
        case Topic::HotSee: case Topic::HotHelp: return any([](const Actor& x) { return x.burnT > 0 || x.burn > 0 || x.bind == 2; });
        case Topic::Mould: return any([](const Actor& x) { return x.e.mould > 0.05f; });
        case Topic::Armed: return a.item >= 0;
        case Topic::Disarm: return near([](const Actor& x) { return x.item >= 0; }) || hand;
        case Topic::Together: case Topic::Friend: return o ? m.tie(o->e.id) >= Tie::Mate || bond(a, to) > 0.2f : true;
        case Topic::Family: return o ? m.tie(o->e.id) >= Tie::Family : false;
        default: return true;
    }
}
// The same for one particular sentence: tools/voice/lines.py marks those that claim something (NEED).
bool Stage::holds(const Actor& a, Claim n, int to) const {
    const Mind& m = a.e.mind;
    const Actor* o = nullptr;
    for (auto& x : actors) if (x->e.id == to) o = x.get();
    if (!o) {                                                 // nobody was named: whoever it is looking at
        float best = 0.16f;
        for (auto& x : actors) if (x.get() != &a && !x->hidden) if (const float d = flat(foot(*x) - foot(a)); d < best) best = d, o = x.get();
    }
    auto lived = [&](std::initializer_list<Stim> s, int days = 30) { for (const Memory& k : m.memory) if (k.weight > 0 && day - k.day < days) for (Stim x : s) if (k.what == x) return true; return false; };
    auto wall = [&](float least) { for (const Patch& p : fluids.patches) if (p.dirty() + p.bloody() > least) return true; return age > least; };
    int alive = 0;
    for (auto& x : actors) alive += !x->e.dead && !x->hidden;
    switch (n) {
        case Claim::None: return true;
        case Claim::Hungry: return m.need[N_FOOD] > 0.4f;
        case Claim::Sleepless: return m.phys[SLEEPDEBT] > 0.35f;
        case Claim::Quiet: return voicesUp_ < 0.3f && alive < 9;
        case Claim::Crowded: return alive >= 5;
        case Claim::Light: return dark < 0.2f;
        case Claim::Cold: return a.e.naked() || dark > 0.3f;
        case Claim::DirtyWall: return wall(0.06f);
        case Claim::Struck: return lived({S_PUNCHED, S_PUSHED, S_IMPACT, S_FALL}, 2);
        case Claim::Water: return site == PIT;
        case Claim::Dreamt: return day > 0 && (m.mood[FEAR] > 0.12f || m.emo[FEAR] > 0.2f);
        case Claim::YouDressed: return o && !o->e.naked();
        case Claim::YouTilted: return o && o->upAxis.y < 0.985f;
        case Claim::MyCorners: return a.e.wear < 0.25f && a.e.volume > 0.97f;
        case Claim::Disliked: return std::any_of(m.relations.begin(), m.relations.end(), [](const Relation& r) { return r.like < -0.2f; });
        case Claim::SawCut: return lived({S_SEE_CUT, S_SEE_TORN});
        case Claim::SawGone: return lived({S_SEE_DEATH, S_FRIEND_DEAD, S_SEE_THROWN, S_SEE_CHOSEN}, 3);
        case Claim::PressNoise: return site == PIT || lived({S_PRESS_NEAR});
        case Claim::Hoard: return std::any_of(crumbs.begin(), crumbs.end(), [&](const Crumbs& k) { return k.owner >= 0 && k.owner != a.e.id; });
        case Claim::AtWork: return site == FACTORY;
        case Claim::Tired: return m.phys[FATIGUE] > 0.35f || m.phys[SLEEPDEBT] > 0.35f;
        case Claim::Bleeding: return a.e.bleeding() > 0.01f;
        case Claim::RobbedByHim: return o && std::any_of(m.memory.begin(), m.memory.end(), [&](const Memory& k) { return k.who == o->e.id && k.weight > 0 && newsOf(k.what) == N_::Thief; });
        case Claim::SawSteal: return o && knowing(a, N_::Thief, o->e.id) == 2;
        case Claim::HurtByHim: return o && std::any_of(m.memory.begin(), m.memory.end(), [&](const Memory& k) { return k.who == o->e.id && k.weight > 0 && (newsOf(k.what) == N_::Brute || newsOf(k.what) == N_::Cruel); });
        case Claim::SawHim: return o && std::any_of(a.ken.begin(), a.ken.end(), [&](const Ken& e) { return e.id == o->e.id && e.kind == Ken::Deed && e.saw; });
        case Claim::Ahead: return site == FACTORY && a.place == AT_BELT && a.slot >= 2;
        case Claim::YouShort: return o && o->e.volume < 0.8f;
        case Claim::YouFilthy: return o && o->e.dirt + o->e.mould > 0.3f;
        case Claim::YouCrying: return o && o->e.mind.phys[TEARS] > 0.25f;
        case Claim::YouChipped: return o && o->e.volume < 0.985f;
        case Claim::YouRotten: return o && (o->e.mould > 0.25f || o->e.rot > 0.2f);
        case Claim::YouWorn: return o && o->e.wear > 0.25f;
        case Claim::Scarred: return a.e.volume < 0.99f || a.e.wear > 0.3f;
        case Claim::AteWhite: return m.white > 0.02f;
        case Claim::AteBlack: return m.white <= 0.02f;
        case Claim::Solitary: return alive < 2 || !o;
        case Claim::Unwatched: return !hand_.there && !o;
        case Claim::TornByHand: return std::any_of(m.memory.begin(), m.memory.end(), [&](const Memory& k) { return k.who < 0 && (k.what == S_TEAR || k.what == S_CUT || k.what == S_KNIFE_CUT); });
        case Claim::Met: return o && m.knows(o->e.id) && m.knows(o->e.id)->known > 0.15f;
        case Claim::OtherBleeds: return o && o->e.bleeding() > 0.02f;
        case Claim::Night: return dark > 0.35f;
        case Claim::HasFlies: return !flies.empty();
        case Claim::Healthy: return m.painTotal() < 0.15f && m.emo[SADNESS] < 0.35f && a.e.sick() < 0.2f;
        default: return true;
    }
}
