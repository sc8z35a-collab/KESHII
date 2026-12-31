// What it is after in the long run, the places that stay with it, and what it means to be free.
// Hearsay grows old and is gone one day; what happens before its eyes changes what it does itself.
#include "game/poi.h"
#include "game/stage.h"

using namespace mind;
using namespace will;
using life::Atlas;
using life::Goal;
using life::Known;
using life::Spot;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static bool outdoors(Spot s) { return s >= Spot::Road && s <= Spot::Drain; }

// ------------------------------------------------------------------------------------------------- places
Known* Atlas::find(Spot s, int site, vec3 p, float r) {
    Known* best = nullptr;
    for (Known& k : all) if (k.spot == s && k.site == site && len2(k.p - p) < r * r && (!best || len2(k.p - p) < len2(best->p - p))) best = &k;
    return best;
}
const Known* Atlas::best(int site, bool out) const {
    const Known* b = nullptr;
    auto worth = [](const Known& k) { return k.joy - 0.8f * k.dread + 0.04f * std::log1p(float(k.times)); };
    for (const Known& k : all) if (k.site == site && outdoors(k.spot) == out && worth(k) > 0.05f && (!b || worth(k) > worth(*b))) b = &k;
    return b;
}
int Atlas::kinds() const {
    uint64_t m = 0;
    for (const Known& k : all) m |= uint64_t(1) << int(k.spot);
    return __builtin_popcountll(m);
}
// It is here now, and this is how it feels about it. True: it has never been at such a place before.
bool Stage::visit(Actor& a, Spot s, int poi, vec3 p, float weight) {
    Atlas& t = a.atlas;
    bool first = true;
    for (const Known& k : t.all) first &= k.spot != s;
    const float r = poi >= 0 && outdoors(s) ? 3.f : 0.07f;
    Known* k = t.find(s, site, p, r);
    if (!k) {
        if (t.all.size() >= Atlas::MOST) {                         // what never meant anything to it goes first
            auto pale = [](const Known& x) { return x.joy + x.dread + 0.03f * float(x.times); };
            t.all.erase(std::min_element(t.all.begin(), t.all.end(), [&](const Known& x, const Known& y) { return pale(x) < pale(y); }));
        }
        t.all.push_back({s, uint8_t(site), int16_t(poi), 0, p, 0, 0, 0});
        k = &t.all.back();
        if (const int ev = sightEvent(s); ev >= 0 && (first || t.all.size() % 3 == 0)) tide(a, ev, says::EVENTS[ev].own ? a.e.id : -1, p, first ? 0.55f : 0.35f);
    }
    if (!k->times || now() > k->at + 60) k->times++;
    k->at = now();
    const Mind& m = a.e.mind;
    const float v = m.valence();
    k->joy = lerp(k->joy, std::max(v, 0.f), 0.10f * weight), k->dread = lerp(k->dread, sat(std::max(-v, 0.f) + 0.4f * m.emo[FEAR]), 0.10f * weight);
    return first;
}
static Topic sight(Spot s) {
    switch (s) {
        case Spot::Sky: return Topic::SkySee;
        case Spot::Sun: return Topic::SunSee;
        case Spot::Road: case Spot::Roadside: case Spot::Asphalt: return Topic::RoadSee;
        case Spot::Cars: return Topic::CarScare;
        case Spot::Exhaust: case Spot::CityAir: return Topic::CitySmell;
        case Spot::FirstRoof: return Topic::RoofSee;
        case Spot::Glass: return Topic::GlassSee;
        case Spot::People: return Topic::PeopleSee;
        case Spot::Endless: return Topic::EndlessSee;
        default: return Topic::Count;
    }
}
// It takes in what there is to be seen here. Whoever has been about in the world understands others better: that goes fast out there.
void Stage::takeIn(Actor& a, int which, Fx& fx) {
    const poi::Poi& q = poi::ALL[which];
    const Spot s = Spot(q.spot);
    Mind& m = a.e.mind;
    const bool first = visit(a, s, which, q.p, 2.5f);
    const Known* k = a.atlas.find(s, site, q.p, outdoors(s) ? 3.f : 0.07f);
    const bool fresh = k && k->times <= 1;
    if (outdoors(s) || a.tour.away()) m.social = std::min(0.97f, m.social + (first ? 0.06f : fresh ? 0.022f : 0.004f) * (1.05f - m.social)), a.tour.seen += fresh;
    if (fresh) m.add(INTEREST, first ? 0.5f : 0.2f), m.add(JOY, first ? 0.35f : 0.12f), m.need[N_NOVELTY] *= first ? 0.4f : 0.75f, m.ease(first ? 3.f : 1.f), m.add(BOREDOM, 0), m.emo[BOREDOM] *= 0.5f;
    if (s == Spot::Cars && first) m.add(FEAR, 0.3f * (0.5f + m.trait[COWARD]));
    a.regard = q.look, a.regardT = 4, m.trait[CURIOUS] = std::min(1.f, m.trait[CURIOUS] + (first ? 0.006f : 0.f));
    if (const Topic t = sight(s); t != Topic::Count && (first || (fresh && m.why.due(0.25f)))) talk(a, t, first ? 0.6f : 0.35f, fx);
}
// Twice a second at most: where am I, and is that one of the places I shall remember?
void Stage::remarks(Actor& a, float dt, Fx& fx) {
    if (a.e.dead || a.hidden || (a.atlas.wait -= dt) > 0) return;
    a.atlas.wait = 1.6f + 0.05f * float(a.e.id % 9);
    const vec3 f = foot(a);
    Mind& m = a.e.mind;
    if (a.held || m.out() || m.phys[AWAKE] < 0.3f) return;
    if (a.turf.on && owns(a, f)) visit(a, Spot::Territory, -1, a.turf.at, 1);
    if (a.dear.ofPlace[size_t(site)] > 0.3f && flat(a.dear.place[size_t(site)] - f) < 0.06f) visit(a, Spot::Favourite, -1, a.dear.place[size_t(site)], 1);
    if (site == FACTORY) {
        const Spot s = a.place == AT_BOX ? Spot::BoxInside : a.place == AT_BELT ? Spot::Belt : a.place == AT_TABLE ? Spot::Inspection : a.pinned ? Spot::Board : penned(f) ? Spot::Server : f.y < -0.3f ? Spot::HallFloor : Spot::Count;
        if (s != Spot::Count) visit(a, s, -1, f, 1);
    } else if (site == PIT) visit(a, std::min({f.x - lo.x, hi.x - f.x, f.z - lo.z}) < 0.05f ? Spot::PitWall : Spot::PitFloor, -1, f, 1);
    else if (storeyOf(f) < 0 && !inPod(f)) {
        int best = -1;
        const float r = f.y > -2 ? 0.30f : 1.1f;
        for (int i = 0; i < poi::COUNT; i++) if (poi::ALL[i].site == HOME && std::fabs(poi::ALL[i].p.y - f.y) < 0.3f && flat(poi::ALL[i].p - f) < r && (best < 0 || flat(poi::ALL[i].p - f) < flat(poi::ALL[best].p - f))) best = i;
        if (best >= 0) takeIn(a, best, fx);
    }
    // something that shook it: that spot stays, whatever it is called
    if (m.valence() > 0.65f || m.valence() < -0.65f || a.keep.how != life::Keep::None) visit(a, Spot::Memorable, -1, f, 1);
}
// ------------------------------------------------------------------------------------------------- freedom
// Shut in, or in somebody's hand; and the moment that is over.
void Stage::freedom(Actor& a, float dt, Fx& fx) {
    if (a.e.dead) return;
    const vec3 f = foot(a);
    const bool shut = a.held || a.hidden || a.pinned || (site == HOME && (storeyOf(f) >= 0 ? !cageAt(f).door : inPod(f) && podDoorA < 0.5f)) || (site == FACTORY && a.place != AT_LOOSE);
    Mind& m = a.e.mind;
    if (shut) { a.penT = std::min(a.penT + dt, 3600.f), a.freeT = 0; return; }
    const float was = a.freeT;
    a.freeT += dt;
    if (site == PIT || was >= 0.8f || a.freeT < 0.8f || a.air) { if (a.freeT > 5) a.penT = 0; return; }
    if (a.penT < 4 || m.out()) { a.penT = 0; return; }
    // it lets go of it all: the longer it was shut in, and the wider the world it stands in, the more
    const bool wide = site == HOME && f.y < -0.95f;
    const float x = sat(0.45f + 0.15f * std::log1p(a.penT / 30) + (wide ? 0.3f : 0.f));
    m.stress *= 1 - 0.65f * x, m.emo[FEAR] *= 1 - 0.7f * x, m.emo[PANIC] *= 1 - 0.8f * x, m.emo[DISTRESS] *= 1 - 0.6f * x, m.emo[DESPAIR] *= 1 - 0.6f * x, m.phys[CORTISOL] *= 1 - 0.6f * x;
    m.add(JOY, 0.9f * x), m.add(RELIEF, 0.7f * x), m.add(HOPE, 0.4f * x), m.need[N_FREEDOM] *= 1 - x;
    a.penT = 0, freed_++;
    if (a.e.hands()) act(a, m.why.turn(2) ? Act::ArmsWide : Act::Cheer, shoulder(a) + vec3{0, 0.1f, 0}, 1.4f, 1.8f);
    a.wear = Mien::Beam, a.wearT = 3;
    if (!talk(a, Topic::FreeAir, 0.6f, fx)) cry(a, Voice::Laugh, 0.4f, fx);
}
// ------------------------------------------------------------------------------------------------- aims
// How much of each of them it still lacks, in the order that counts where it lives.
void Stage::aiming(Actor& a, float dt) {
    if ((a.aims.wait -= dt) > 0) return;
    a.aims.wait = 2.5f + 0.1f * float(a.e.id % 8);
    const Mind& m = a.e.mind;
    auto& p = a.aims.pull;
    p = {};
    float friends = 0;
    for (const Relation& r : m.relations) if (r.like > 0.25f) friends += 0.22f * r.like + 0.45f * r.bond;
    const float alone = 1 - sat(friends), ill = sat(0.6f * a.e.sick() + 0.5f * (1 - a.e.blood) + a.e.bleeding() + 0.3f * sat(m.starved())), tense = sat(0.55f * m.strain());
    const float seen = sat(float(a.atlas.outside()) / 14), role = a.crewRank ? sat(0.35f * float(a.crewRank) + 0.3f * a.merit) : 0;
    const float order[4] = {1, 0.72f, 0.52f, 0.38f};
    auto put = [&](int k, Goal g, float lacks) { p[size_t(g)] = order[k] * sat(lacks); };
    if (site == FACTORY) put(0, Goal::Box, a.place == AT_BOX || m.contrary ? 0 : a.passed ? 0.5f : 1), put(1, Goal::Friends, alone), put(2, Goal::Ease, tense), put(3, Goal::Role, 1 - role);
    else if (site == PIT) put(0, Goal::Survive, 0.25f + ill + 0.6f * m.emo[FEAR]), put(1, Goal::Lifted, 1), put(2, Goal::Friends, alone);
    else put(0, Goal::Friends, alone), put(1, Goal::Travel, 1.05f - seen), put(2, Goal::Health, ill + 0.3f * sat(m.squalor / 90)), put(3, Goal::Human, 0.4f + 0.6f * std::fabs(m.trust - 0.2f));
    dreamAims(a);
    size_t top = 0;
    for (size_t i = 1; i < p.size(); i++) if (p[i] > p[top]) top = i;
    a.aims.now = Goal(top);
    if (a.passed || a.place == AT_BOX) a.aims.reached |= 1u << int(Goal::Box);
    if (alone < 0.2f) a.aims.reached |= 1u << int(Goal::Friends);
    if (seen >= 1) a.aims.reached |= 1u << int(Goal::Travel);
}
// What counts where it lives makes it care more about some things (A-43); what it cares about decides what it does.
void Stage::station(const Actor& a, will::Wants& w) const {
    const Mind& m = a.e.mind;
    auto g = [&](Goal k) { return a.aims.pull[size_t(k)]; };
    auto add = [&](Want k, float x) { float& y = w.much[size_t(k)]; y = std::min(1.5f, y + x * a.will.bent[size_t(k)]); };
    add(Want::Box, 0.30f * g(Goal::Box) + 0.20f * g(Goal::Lifted));
    add(Want::Company, 0.26f * g(Goal::Friends)), add(Want::Rest, 0.12f * std::max(g(Goal::Ease), g(Goal::Health)));
    add(Want::Standing, 0.24f * g(Goal::Role)), add(Want::Know, 0.26f * g(Goal::Travel)), add(Want::Fun, 0.10f * g(Goal::Travel));
    add(Want::Whole, 0.20f * std::max(g(Goal::Health), g(Goal::Survive))), add(Want::Clean, 0.18f * g(Goal::Health)), add(Want::Fed, 0.18f * std::max(g(Goal::Health), 0.8f * g(Goal::Survive)));
    if (m.trust > -0.2f) add(Want::Human, 0.28f * std::max(g(Goal::Human), g(Goal::Lifted)));
    // robbed of its sleeve before everybody's eyes: first it cries, and hits nobody; then it wants to be seen by nobody
    if (a.e.naked() && a.bare.deep > 0) {
        auto least = [&](Want k, float x) { w.much[size_t(k)] = std::max(w.much[size_t(k)], x); };
        if (a.bare.fit > 0) least(Want::Weep, 0.85f * a.bare.deep), w.much[size_t(Want::Power)] *= 0.25f, w.ease = std::min(w.ease, 1 - 0.7f * a.bare.deep);
        if (a.bare.hide > 0) least(Want::Cover, (a.bare.fit > 0 ? 0.6f : 1.1f) * a.bare.deep), least(Want::Quiet, 0.9f * a.bare.deep), w.much[size_t(Want::Company)] *= 0.3f;
    }
    // what it feels just now stands before all that: with a heart full of pain, fear, grief, rage or shame there is little left for what is merely pleasant or useful
    using heart::Feel;
    const bool heavy = heart::one(a.heart.feel) & heart::of(Feel::Pain, Feel::Afraid, Feel::Grief, Feel::Angry, Feel::Ashamed);
    if (heavy || a.heart.feel == Feel::Sorry || a.heart.feel == Feel::Worried) {
        const float full = (0.45f + 0.55f * sat(a.heart.power)) * (heavy ? 1.f : 0.6f), rest = 1 - 0.75f * full;
        w.ease = std::min(w.ease, 1 - 0.8f * full);
        for (Want k : {Want::Know, Want::Fun, Want::Cheer, Want::Make, Want::Own, Want::Standing, Want::Clean, Want::Place}) w.much[size_t(k)] = std::min(w.much[size_t(k)], (0.10f + 0.45f * rest) * a.will.bent[size_t(k)]);
        if (a.heart.feel != Feel::Grief) for (Want k : {Want::Company, Want::Tell}) w.much[size_t(k)] *= 0.45f + 0.55f * rest;
    }
}
// What it is like and what it has been through: what it cares about more than others, and which ways it has. Anew after every night.
void Stage::character(Actor& a) {
    will::bents(a.e.mind, a.will.grown, a.will.bent), will::marks(a.e.mind, a.will.mark), a.will.made = true;
}
bool Stage::menacedOrSeen(const Actor& a) const { return hand_.there && length(hand_.p - shoulder(a)) < 0.30f; }
// Which of the things one says about one's life fits what it lives for (says::Intro). Not to the one it has something against. -1: nothing it would say.
int Stage::dreamt(const Actor& a, const Actor* to) const {
    namespace I = says::Intro;
    using will::Dream;
    if (const will::Yearning* y = a.will.wishing()) switch (y->what) {
        case Dream::Box: return I::DreamBox;
        case Dream::See: case Dream::Out: return I::DreamTravel;
        case Dream::Even: return to && y->who == to->e.id ? -1 : int(I::DreamFight);
        case Dream::Peace: return I::DreamPeace;
        case Dream::Place: case Dream::Store: case Dream::Strong: case Dream::Healthy: case Dream::Clean: case Dream::Have: return I::DreamHome;
        default: return I::DreamFriends;
    }
    const Mind& m = a.e.mind;
    switch (a.aims.now) {
        case Goal::Box: return I::DreamBox;
        case Goal::Travel: return I::DreamTravel;
        case Goal::Friends: return I::DreamFriends;
        case Goal::Human: return m.trust < -0.4f ? int(I::DreamFight) : int(I::DreamFriends);
        case Goal::Ease: return I::DreamHome;
        default: return I::DreamPeace;
    }
}
// Once in a while it says so by itself: what the night has made clear to it, or what it lives for. To a friend beside it, else to itself.
void Stage::aimTalk(Actor& a, float dt, Fx& fx) {
    static constexpr Topic SAY[] = {Topic::GoalBox, Topic::GoalFriends, Topic::GoalEase, Topic::GoalRole, Topic::GoalTravel, Topic::GoalLong, Topic::GoalOwner, Topic::GoalSurvive, Topic::GoalLifted};
    Mind& m = a.e.mind;
    will::Insight* fresh = nullptr;
    for (will::Insight& k : a.will.insights) if (!k.told) fresh = &k;
    will::Yearning* y = nullptr;
    for (will::Yearning& w : a.will.wishes) if (w.alive() && !w.told && w.power > 0.35f && w.plans > 0 && (!y || w.power > y->power)) y = &w;
    const float often = fresh ? 0.020f : y ? 0.012f : 0.0035f;
    if (a.e.dead || a.held || a.speaking > 0 || a.talking >= 0 || a.will.nap > 0 || m.emo[FEAR] > 0.5f || !m.why.builds(dt * often * (0.35f + m.trait[TALKATIVE]))) return;
    if (fresh || y) {
        const Actor* to = nullptr;
        for (const Glimpse& g : a.regard_) if (g.who >= 0 && !g.dead && g.fresh(lived_) && g.doing != Glimpse::Sleeps && len2(g.where - shoulder(a)) < sq(0.25f) && g.who != (fresh ? fresh->who : y->who)) if (const float b = bond(a, g.who); b > 0.15f && (!to || b > bond(a, to->e.id))) to = find(g.who);
        if (to && (to->talking >= 0 || to->speaking > 0)) to = nullptr;
        const int d = dreamt(a, to), arg = fresh ? int(says::Intro::Years) : d;
        if (arg < 0) return;
        const int way = manner(a, says::BASE[int(Move::Intro)] + arg);
        own_ = fresh ? resolveWords(a, *fresh, to, way, uint32_t(m.why.turn(1 << 16))) : yearnWords(a, *y, to, way, uint32_t(m.why.turn(1 << 16)));
        (fresh ? fresh->told : y->told) = true;
        if (own_.empty()) return;                                              // it is clear to it, but there is nothing to say
        if (speaks(a, {Move::Intro, arg}, to ? to->e.id : -1, 0.4f, fx)) dreams_.said++;
        else (fresh ? fresh->told : y->told) = false;                          // it did not get a word in
        own_.clear();
        return;
    }
    if (a.aims.pull[size_t(a.aims.now)] < 0.25f) return;
    talk(a, a.aims.now == Goal::Human && m.trust < -0.35f ? Topic::GoalRevenge : SAY[int(a.aims.now)], 0.35f, fx);
}
// ------------------------------------------------------------------------------------------------- learning from the others
// What went well for one of them before its eyes looks better to it from now on, and what went wrong does not.
void Stage::imitate(Actor& a, Deed d, float outcome) {
    if (d == D_REST || d == D_LOOK || d == D_WANDER || d == D_GO) return;
    const vec3 s = shoulder(a);
    for (auto& o : actors) {
        if (o.get() == &a || o->e.dead || o->hidden || o->will.nap > 0 || length(shoulder(*o) - s) > 0.45f || !seen(*o, s)) continue;
        Mind& m = o->e.mind;
        const Relation* r = m.knows(a.e.id);
        const float heed = 0.05f * (0.4f + m.trait[LEARNING]) * (1 + (r ? 0.8f * r->respect + 0.5f * r->like : 0.f)) * (1 - 0.5f * m.trait[STUBBORN]);
        if (heed > 0.01f) o->will.skill.note(d, -1, Trace::DARK, 0, outcome, heed, m.now()), copied_++;
    }
}
// What it was told fades: a day or two for small things, longer when many have said it. What it saw stays.
void Stage::hearsayNight() {
    for (auto& a : actors) {
        const float keeps = 1.5f + 2.5f * a->e.mind.trait[MEMORY];
        std::erase_if(a->ken, [&](const Ken& k) { return !k.saw && float(day - k.day) > keeps + 0.8f * float(std::min<int>(k.n, 5)); });
        a->tale.charge *= 0.55f;
        if (std::fabs(a->tale.charge) < 0.1f) a->tale = {};
        for (Known& k : a->atlas.all) k.joy *= 0.992f, k.dread *= 0.975f;
    }
}
