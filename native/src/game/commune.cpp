// Together. Those who are present put their heads together: everybody says what he wishes and what he fears, they talk one another round, and
// what comes nearest to everybody's yes is done. And beyond the day: communities in the glass house, in the works, in the town and among those
// who have no home. One gets in by asking, is looked over, is told by word of mouth when and where; whoever is not told stands there alone.
#include "game/place.h"
#include "game/poi.h"
#include "game/stage.h"

using namespace mind;
using namespace will;
using life::Board;
using life::Commune;
using life::Goal;
using life::Spot;
using life::Tour;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

// ================================================================================================= the meeting
static bool goesOut(Board::Plan p) { return p == Board::OutIn || p == Board::Park_ || p == Board::Shop_ || p == Board::FirstRoof_ || p == Board::ByRoad || p == Board::Works_ || p == Board::FarTown || p == Board::KitchenRaid || p == Board::SunBath; }
// How much this one would like that just now, -1 no in any case .. 1 with all its heart.
float Stage::wants(const Actor& a, Board::Plan p) const {
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    auto E = [&](Emo e) { return m.emo[e]; };
    auto spot = [&](Spot s) {                                      // what it thinks of such places: from its own feet, or a guess
        float x = 0;
        bool been = false;
        for (const life::Known& k : a.atlas.all) if (k.spot == s) been = true, x = std::max(x, k.joy) - 1.1f * k.dread;
        return been ? 0.9f * x - 0.05f : 0.22f * T(CURIOUS);
    };
    const float out = 0.55f * T(CURIOUS) + 0.45f * a.aims.pull[size_t(Goal::Travel)] + 0.25f * m.need[N_NOVELTY] + 0.30f * E(BOREDOM) + 0.2f * T(BRAVADO) - 0.60f * T(COWARD) - 0.45f * E(FEAR) - 0.25f * T(LAZY) - 0.45f * m.phys[FATIGUE] - 0.8f * a.e.bleeding() - 0.12f;
    float x = 0;
    switch (p) {
        case Board::StayIn: x = 0.45f * T(LAZY) + 0.40f * T(COWARD) + 0.5f * m.phys[FATIGUE] + 0.4f * E(FEAR) + 0.5f * a.e.bleeding() - 0.45f * E(BOREDOM) - 0.40f * T(CURIOUS); break;
        case Board::OutIn: x = out + 0.20f + 0.1f * T(COWARD); break;
        case Board::Park_: x = out + spot(Spot::Park); break;
        case Board::Shop_: x = out + spot(Spot::Shop) + 0.35f * sat(m.starved()) + 0.15f * T(GREED); break;
        case Board::FirstRoof_: x = out - 0.05f + spot(Spot::FirstRoof) + 0.25f * (T(AGILE) - 0.5f); break;
        case Board::ByRoad: x = out - 0.10f + spot(Spot::Cars) + 0.25f * T(BRAVADO) - 0.25f * T(COWARD); break;
        case Board::Works_: x = out - 0.25f + 0.35f * T(LOYAL) + 0.2f * m.belief[B_HAND_CRUEL]; break;
        case Board::FarTown: x = out - 0.30f + 0.5f * sat(float(a.atlas.outside()) / 10) + spot(Spot::Endless); break;
        case Board::KitchenRaid: x = 0.65f * sat(m.starved()) + 0.35f * T(GREED) + 0.15f * T(BRAVADO) - 0.35f * T(COWARD) - 0.15f; break;
        case Board::SunBath: x = 0.30f * T(OPTIMIST) + 0.30f * T(LAZY) + 0.35f * sat(0.5f - m.phys[WARMTH]) + 0.2f * sat(m.strain()) - 0.12f - 0.3f * dark; break;
        case Board::Clean: x = 0.60f * T(CLEAN) + sat(m.squalor / 70) - 0.35f * T(LAZY) - 0.15f; break;
        case Board::Feast: x = 0.35f * T(SOCIAL) + 0.45f * sat(m.starved()) + 0.15f * T(HUMOUR) - 0.10f; break;
        case Board::Build: x = 0.35f * T(DUTIFUL) + 0.25f * T(CLEVER) + 0.2f * T(PATIENT) - 0.35f * T(LAZY) - 0.05f; break;
        case Board::Watch: x = 0.55f * E(FEAR) + 0.35f * T(DUTIFUL) + 0.25f * T(JUMPY) - 0.25f * T(TRUSTING) - 0.1f; break;
        case Board::Visit: x = 0.55f * E(LONELY) + 0.35f * T(SOCIAL) + 0.2f * T(EMPATHY) - 0.15f; break;
        default: break;
    }
    return clampf(x + 0.16f * (m.why.lean(uint32_t(p) * 7717u + uint32_t(day) * 131u) - 0.5f), -1, 1);
}
bool Stage::able(const Actor& a, Board::Plan p) const {
    if (goesOut(p)) return site == HOME && (a.tour.away() || mayLeave(a));
    return p != Board::StayIn || !a.tour.away();
}
// The place that has most to offer to all of them together.
int Stage::placeFor(Board::Plan p, const std::vector<Actor*>& who) {
    static constexpr Spot IS[Board::PLANS] = {Spot::Count, Spot::Living, Spot::Park, Spot::Shop, Spot::FirstRoof, Spot::Roadside, Spot::Grounds, Spot::Endless, Spot::Kitchen, Spot::Balcony, Spot::Count, Spot::Count, Spot::Count, Spot::Count, Spot::Count};
    const Spot s = IS[p];
    if (s == Spot::Count || who.empty()) return -1;
    const vec3 f = who[0]->body >= 0 ? foot(*who[0]) : who[0]->tour.at;
    int best = -1;
    float top = -1e9f;
    for (int i = 0; i < poi::OUTSIDE + poi::INSIDE; i++) {
        const poi::Poi& q = poi::ALL[i];
        const Spot k = Spot(q.spot);
        const bool fits = p == Board::Works_ ? flat(q.p - vec3{-79.1f, 0, -24}) < 14 : p == Board::OutIn ? i >= poi::OUTSIDE : p == Board::FarTown ? i < poi::OUTSIDE && k != Spot::Drain && flat(q.p - f) > 30 : k == s;
        if (!fits) continue;
        float x = -0.012f * flat(q.p - f);
        for (Actor* a : who) { const life::Known* n = a->atlas.find(k, HOME, q.p, i < poi::OUTSIDE ? 3.f : 0.3f); x += (n ? 0.4f * n->joy - 0.8f * n->dread - 0.05f : 0.35f * a->e.mind.trait[CURIOUS]) / float(who.size()); }
        x += 0.1f * who[0]->e.mind.why.lean(uint32_t(i) * 97u);
        if (x > top) top = x, best = i;
    }
    return best;
}
bool Stage::maySit(const Actor& a) const {
    return !a.e.dead && !(a.e.naked() && (a.bare.fit > 0 || a.bare.hide > 0)) && !a.held && !a.hidden && !a.pinned && !rooted(a) && a.outcast <= 0 && !a.e.mind.out() && a.e.mind.phys[AWAKE] > 0.4f && a.will.nap <= 0 && a.e.bleeding() < 0.3f && a.e.mind.emo[FEAR] < 0.6f && a.keep.how == life::Keep::None && a.guide.kind == Guide::None && a.dying <= 0;
}
void Stage::councilOffers(Actor& a, std::vector<Offer>& out) {
    if (council.step >= 0) return;                                 // those who sit there have been called, see councilOpen
    if (council.wait > 0 || court.step >= 0 || !maySit(a) || a.talking >= 0 || a.speaking > 0) return;
    int near = 0;
    for (auto& o : actors) near += o.get() != &a && maySit(*o) && way(foot(a), foot(*o)) < 0.45f;
    if (!near) return;
    const Mind& m = a.e.mind;
    const float x = 0.30f * m.trait[SOCIAL] + 0.25f * m.trait[DOMINANT] + 0.20f * m.trait[CLEVER] + 0.35f * a.aims.pull[size_t(Goal::Travel)] + 0.15f * float(a.crewRank >= 3) + 0.25f * m.emo[BOREDOM] + 0.3f * m.social - 0.3f * m.trait[LAZY] + 0.05f * float(std::min(near, 4));
    if (x > 0.45f) propose(a, out, D_COUNCIL, foot(a), 1, x);
}
void Stage::councilOpen(Actor& lead, const std::vector<int>* only, Fx& fx) {
    std::vector<Actor*> ring{&lead};
    for (auto& o : actors) if (o.get() != &lead && maySit(*o) && way(foot(lead), foot(*o)) < 0.55f && (!only || std::count(only->begin(), only->end(), o->e.id))) ring.push_back(o.get());
    council.wait = why.range(180, 320);
    if (ring.size() < 2) return;
    if (ring.size() > 9) ring.resize(9);
    council.step = 0, council.lead = lead.e.id, council.at = onFloor(foot(lead), foot(lead)), council.t = 0, council.turn = 0, council.said = false, council.ring.clear();
    council.board = {}, council.board.open = true;
    councils_++;
    const int n = int(ring.size());
    const float r = std::max(0.052f, 0.030f * float(n) / PI);
    for (int i = 0; i < n; i++) {
        Actor& k = *ring[size_t(i)];
        council.ring.push_back(k.e.id);
        Board::Voice v;
        v.id = k.e.id;
        for (int p = 0; p < Board::PLANS; p++) v.want[size_t(p)] = wants(k, Board::Plan(p)) - (able(k, Board::Plan(p)) ? 0.f : 0.45f);
        council.board.voices.push_back(v);
        const float phi = 6.2832f * float(i) / float(n);
        if (!excused(k)) k.will.interrupt();                       // what it was at is taken up again afterwards; and nobody runs off in the middle of a sentence
        queue(k, D_COUNCIL, -1, -1, true, onFloor(council.at + vec3{std::sin(phi), 0, std::cos(phi)} * r, council.at), 0.022f), k.think = 0;
    }
    talk(lead, Topic::MeetOpen, 0.9f, fx), act(lead, Act::Beckon, council.at, 1.2f, 1.6f);
}
// Each of them, for itself: goes to its place in the ring and pays attention.
bool Stage::sits(Actor& a, float dt, Fx& fx) {
    Will& w = a.will;
    if (council.step < 0) {
        if (w.step == 0 && council.wait <= 0) { councilOpen(a, nullptr, fx); if (council.step >= 0) return true; }
        w.finish(a.e.mind, council.settled ? 0.7f : 0.f);
        return true;
    }
    w.t = std::min(w.t, 5.f);
    const vec3 f = foot(a);
    if (flat(w.now.at - f) > 0.05f) { w.step = 1, travel(a, w.now.at, 0.022f, dt, fx, 0.5f); return true; }
    w.step = 2;
    const Actor* s = find(council.speaker);
    a.regard = s && s != &a ? eyesOf(*s) : council.at + vec3{0, 0.055f, 0}, a.regardT = 0.6f;
    return true;
}
static float unanimity(const Board& b, int p) {                    // nearness to everybody's yes: the mean counts, and the one who minds most
    float sum = 0, low = 1;
    int yes = 0;
    for (const Board::Voice& v : b.voices) sum += v.want[size_t(p)], low = std::min(low, v.want[size_t(p)]), yes += v.want[size_t(p)] > 0.05f;
    const float n = float(std::max<size_t>(b.voices.size(), 1));
    return float(yes) / n + 0.6f * sum / n + 0.45f * std::min(low, 0.f);
}
void Stage::counselling(float dt, Fx& fx) {
    Council& c = council;
    for (auto& a : actors) if (a->agreedT > 0) a->agreedT -= dt;
    if (c.step < 0) { c.wait -= dt; return; }
    Board& b = c.board;
    // whoever has been taken away or has other worries now has no voice any more
    // whoever has only been called away for a moment comes back to his place, and it goes on where it was
    std::erase_if(b.voices, [&](Board::Voice& v) {
        const Actor* a = find(v.id);
        if (!a || a->e.dead || a->hidden || a->tour.away()) return true;
        const bool here = !a->held && a->e.mind.emo[PANIC] < 0.5f && (c.step == 0 || (a->will.busy && a->will.now.deed == D_COUNCIL));
        v.off = here ? 0 : v.off + dt;
        return v.off > 9;
    });
    Actor* lead = find(c.lead);
    if (b.voices.size() < 2) { c.step = -1, c.settled = false, c.speaker = -1, broken_++; return; }
    if (!lead || std::none_of(b.voices.begin(), b.voices.end(), [&](const Board::Voice& v) { return v.id == c.lead; })) lead = find(b.voices[0].id), c.lead = lead->e.id;
    c.t += dt;
    if (c.speaker >= 0) { const Actor* s = find(c.speaker); if (s && s->speaking > 0.05f) return; c.speaker = -1, c.t = 0; }
    if (c.step == 0) {
        bool all = true;
        for (const Board::Voice& v : b.voices) if (const Actor* a = find(v.id)) all &= a->will.step == 2;
        if ((all && c.t > 0.8f) || c.t > 12) c.step = 1, c.turn = 0, c.t = 0;
        return;
    }
    if (c.t < 0.35f) return;                                       // a breath between two speakers
    auto best = [&](int but) { int t = -1; for (int p = 0; p < Board::PLANS; p++) if (p != but && (t < 0 || unanimity(b, p) > unanimity(b, t))) t = p; return t; };
    auto next = [&] { c.turn++, c.t = 0; };
    const auto away = [&](const Board::Voice& v) { return v.off > 0; };
    if (c.step == 1) {                                             // what everybody wishes, one after the other
        if (size_t(c.turn) >= b.voices.size()) { c.step = 2, c.turn = 0, c.top = best(-1), b.rounds = 0, c.t = 0; return; }
        Board::Voice& v = b.voices[size_t(c.turn)];
        if (away(v)) return;                                       // they wait for him
        Actor& a = *find(v.id);
        int mine = 0;
        for (int p = 1; p < Board::PLANS; p++) if (v.want[size_t(p)] > v.want[size_t(mine)]) mine = p;
        if (!talk(a, Topic(int(Topic::WishStayIn) + mine), 0.9f, fx) && c.t < 2.5f) return;
        v.said = int8_t(mine), c.speaker = v.id, wishes_++;
        act(a, a.e.mind.trait[LOUD] > 0.55f ? Act::ArmsWide : Act::HandOnChest, council.at, 1, 1.6f);
        // those who think much of the speaker let themselves be moved a little
        for (Board::Voice& o : b.voices) if (o.id != v.id) if (Actor* k = find(o.id)) if (const Relation* r = k->e.mind.knows(v.id)) {
            const float pull = clampf(0.12f + 0.25f * r->respect + 0.20f * r->like + 0.15f * r->bond + 0.10f * a.e.mind.social - 0.2f * k->e.mind.trait[STUBBORN], 0, 0.5f);
            o.want[size_t(mine)] += pull * (v.want[size_t(mine)] - o.want[size_t(mine)]);
        }
        next();
        return;
    }
    if (c.step == 2) {                                             // for and against the one that has most behind it
        if (size_t(c.turn) >= b.voices.size()) {
            const int t = best(-1);
            b.rounds++;
            if (t != c.top && b.rounds < 3) { c.top = t, c.turn = 0, c.t = 0; return; }
            c.top = t, c.step = 3, c.t = 0;
            return;
        }
        Board::Voice& v = b.voices[size_t(c.turn)];
        if (away(v)) return;
        Actor& a = *find(v.id);
        float& x = v.want[size_t(c.top)];
        const bool worry = x < 0.05f && a.e.mind.trait[COWARD] + a.e.mind.emo[FEAR] > 0.6f;
        if (!talk(a, x >= 0.05f ? Topic::PlanYes : worry ? Topic::PlanWorry : Topic::PlanNo, 0.9f, fx) && c.t < 2.5f) return;
        act(a, x >= 0.05f ? Act::Cheer : worry ? Act::HugSelf : Act::Crossed, council.at, 0.9f, 1.4f);
        c.speaker = v.id, ayes_[x >= 0.05f ? 0 : worry ? 1 : 2]++;
        // a good reason against it is heard: the others care for the one who is afraid, and he for the many who want it
        float mean = 0;
        for (Board::Voice& o : b.voices) mean += o.want[size_t(c.top)] / float(b.voices.size());
        if (x < 0.05f) { for (Board::Voice& o : b.voices) if (o.id != v.id) if (const Actor* k = find(o.id)) o.want[size_t(c.top)] -= 0.18f * k->e.mind.trait[EMPATHY] * (0.4f + bond(*k, v.id)) * (worry ? 1.f : 0.6f); }
        x += (mean - x) * 0.35f * (1 - a.e.mind.trait[STUBBORN]) * (0.5f + 0.5f * a.e.mind.trait[SOCIAL]);
        next();
        return;
    }
    if (c.step == 3) {
        if (!talk(*lead, Topic::PlanSettled, 0.95f, fx) && c.t < 2.5f) return;
        act(*lead, Act::SlowClap, council.at, 1.2f, 1.2f);
        Board::Task t;
        t.plan = Board::Plan(c.top);
        int yes = 0;
        for (const Board::Voice& v : b.voices) yes += v.want[size_t(c.top)] > 0.05f;
        t.yes = float(yes) / float(b.voices.size()), agreed_ += t.yes, settled_++;
        b.now = t, c.speaker = lead->e.id, c.step = 4, c.t = 0;
        return;
    }
    // ---- and now they do it
    carryOut(b, *lead, fx);
    b.open = false, c.step = -1, c.settled = true, c.speaker = -1, c.t = 0;
}
void Stage::carryOut(Board& b, Actor& lead, Fx& fx) {
    const Board::Plan p = b.now.plan;
    std::vector<Actor*> go;
    for (const Board::Voice& v : b.voices) if (Actor* a = find(v.id); a && !a->e.dead) {
        const float with = v.want[size_t(p)] + 0.35f * bond(*a, lead.e.id) + 0.25f * a->e.mind.trait[LOYAL] + 0.15f * a->e.mind.social;
        a->e.mind.social = std::min(0.97f, a->e.mind.social + 0.015f), a->e.mind.add(SWAGGER, 0.1f);
        for (const Board::Voice& o : b.voices) if (o.id > v.id) if (Actor* k = find(o.id)) closer(*a, *k, 0.03f);
        if (a == &lead || with > 0.10f) go.push_back(a);           // whoever is dead against it stays, and nobody holds it against him
    }
    if (!goesOut(p)) {
        for (Actor* a : go) a->agreed = uint8_t(p), a->agreedT = 90;
        return;
    }
    const bool can = able(lead, p);
    if (!can) { plans.push_back({p, -1, b.now.yes, 0, {}}); if (plans.size() > 6) plans.erase(plans.begin()); talk(lead, Topic::PlanMeet, 0.6f, fx); return; }      // as soon as the door is open
    std::erase_if(go, [&](Actor* a) { return !able(*a, p); });
    std::stable_partition(go.begin(), go.end(), [&](Actor* a) { return a == &lead; });
    const int where = placeFor(p, go);
    if (where < 0 || go.empty()) return;
    int n = 0;
    for (Actor* a : go) if (setOut(*a, where, uint8_t(p), lead.e.id)) a->will.drop(), queue(*a, D_JOURNEY, -1, -1, true, foot(*a), 1), n++;
    if (n) parties_++, together_ += n, talk(lead, Topic::PlanGo, 0.8f, fx);
}
// They have given their word on it: such deeds come first for a while.
// How much of its word is in it, 0..1: what they have settled on, and what only goes with it.
float Stage::promised(const Actor& a, Deed d) const {
    auto is = [&](std::initializer_list<Deed> first, std::initializer_list<Deed> also) { for (Deed k : first) if (k == d) return 0.6f; for (Deed k : also) if (k == d) return 0.22f; return 0.f; };
    if (a.agreedT <= 0) return 0;
    switch (Board::Plan(a.agreed)) {
        case Board::Clean: return is({D_SCRUB, D_HAUL}, {D_GROOM, D_LICK});
        case Board::Feast: return is({D_FEAST, D_SEEK, D_SHARE}, {D_EAT, D_CHAT});
        case Board::Build: return is({D_CRAFT, D_BALE, D_DIG}, {D_NEST, D_INVENT});
        case Board::Watch: return is({D_PATROL, D_WARN}, {D_WATCH, D_LOOK});
        case Board::Visit: return is({D_CHECK, D_COMFORT, D_CONSOLE, D_GREET}, {D_CHAT, D_HUG});
        case Board::StayIn: return is({D_PLAY, D_CHAT}, {D_REST, D_HUM, D_NEST});
        default: return 0;
    }
}
// Something they had settled while the door was shut.
void Stage::plansWait(Fx& fx) {
    if (plans.empty() || council.step >= 0) return;
    for (auto& a : actors) {
        if (!maySit(*a) || !able(*a, plans.front().plan) || a->tour.away()) continue;
        std::vector<Actor*> go{a.get()};
        const Board::Plan p = plans.front().plan;
        for (auto& o : actors) if (o != a && maySit(*o) && able(*o, p) && !o->tour.away() && way(foot(*a), foot(*o)) < 0.7f && wants(*o, p) + 0.3f * bond(*o, a->e.id) > 0.05f) go.push_back(o.get());
        const int where = placeFor(p, go);
        plans.erase(plans.begin());
        if (where < 0) return;
        for (Actor* o : go) if (setOut(*o, where, uint8_t(p), a->e.id)) queue(*o, D_JOURNEY, -1, -1, true, foot(*o), 1);
        parties_++, together_ += int(go.size()), talk(*a, Topic::PlanGo, 0.8f, fx);
        return;
    }
}
// ================================================================================================= communities
Commune* Stage::communeOf(int id, int scale) {
    for (Commune& c : communes) if ((scale < 0 || c.scale == scale) && c.mate(id)) return &c;
    return nullptr;
}
static float leads(const Actor& a) { const Mind& m = a.e.mind; return 0.30f * m.trait[DOMINANT] + 0.25f * m.trait[SOCIAL] + 0.15f * m.trait[CLEVER] + 0.15f * m.trait[DUTIFUL] + 0.35f * m.social - 0.25f * m.trait[LAZY] - 0.3f * m.scum(); }
static vec3 spotOf(const Stage& s, const Actor& a) { return a.body >= 0 ? s.foot(a) : a.tour.at; }
Commune::Scale Stage::scaleFor(const Actor& a) const {
    if (site == FACTORY) return Commune::Works;
    if (a.tour.leg == Tour::Vagrant || a.tour.den >= 0) return Commune::Homeless;
    return a.tour.away() ? Commune::Town : Commune::House;
}
// Nobody has one yet: somebody who can bring people together makes one.
void Stage::founds(Commune::Scale s, Fx& fx) {
    for (const Commune& c : communes) if (c.scale == s) return;
    Actor* best = nullptr;
    float top = 0.42f;
    std::vector<Actor*> all;
    for (auto* list : {&actors, &rovers}) for (auto& a : *list) if (!a->e.dead && !a->held && !rooted(*a) && !a->e.mind.out() && (scaleFor(*a) == s || (s == Commune::Town && a->atlas.outside() >= 5))) all.push_back(a.get());
    for (Actor* a : all) if (const float x = leads(*a) + (s == Commune::Homeless ? 0.15f : 0.f); x > top) top = x, best = a;
    if (!best) return;
    std::vector<int> with;
    for (Actor* o : all) if (o != best) if (const Relation* r = o->e.mind.knows(best->e.id); (r && r->like > 0.12f && r->fear < 0.5f) || (s >= Commune::Town && length(spotOf(*this, *o) - spotOf(*this, *best)) < 14 && o->e.mind.trait[SOCIAL] + o->e.mind.emo[LONELY] > 0.45f)) with.push_back(o->e.id);
    if (with.empty()) return;
    Commune c;
    c.scale = s, c.id = ++communeId_, c.lead = best->e.id, c.born = day, c.hour = why.range(50, 90);
    c.all.push_back({best->e.id, 0, true, false});
    for (int id : with) if (c.all.size() < 9) c.all.push_back({id, 0, true, false});
    c.place = int16_t(meetsAt(c)), c.second = deputy(c);
    communes.push_back(c), begun_++;
    best->e.mind.add(SWAGGER, 0.5f), best->tale = {S_RALLIED, best->e.id, 0.7f, 0};
    if (best->body >= 0) talk(*best, Topic::CommFound, 0.7f, fx);
}
int Stage::deputy(const Commune& c) {
    int best = -1;
    float top = -1e9f;
    const Actor* l = someone(c.lead);
    for (const Commune::Mate& m : c.all) if (m.id != c.lead) if (Actor* a = someone(m.id); a && !a->e.dead) if (const float x = leads(*a) + (l ? 0.5f * bond(*l, m.id) : 0.f) - 0.1f * float(m.missed); x > top) top = x, best = m.id;
    return best;
}
// The next place: on neutral ground, not the last one, not too far for any of them.
int Stage::meetsAt(const Commune& c) {
    if (c.scale == Commune::Works) return -1;
    const Actor* l = someone(c.lead);
    if (c.scale == Commune::House) {
        if (!l || l->body < 0 || !mayLeave(*l)) return -1;         // shut in: where the leader is
        int n = 0, k = -1;
        for (int i = poi::OUTSIDE; i < poi::OUTSIDE + poi::INSIDE; i++) if (i != c.place && std::fabs(poi::ALL[i].p.y - lo.y) < 0.3f && flat(poi::ALL[i].p) < 0.8f) if (int(uint32_t(c.id * 31 + c.met) % uint32_t(++n)) == 0) k = i;
        return k;
    }
    const vec3 f = l ? spotOf(*this, *l) : vec3{-30, -3.8f, -14};
    int best = -1;
    float top = -1e9f;
    for (int i = 0; i < poi::OUTSIDE; i++) {
        const Spot s = Spot(poi::ALL[i].spot);
        if (i == c.place || s == Spot::Drain || s == Spot::Road || s == Spot::Cars || poi::ALL[i].p.y > -2.5f) continue;
        const float x = why.lean(uint32_t(i * 53 + c.met * 977 + c.id)) + (s == Spot::Park || s == Spot::Grounds ? 0.5f : 0.f) - 0.02f * flat(poi::ALL[i].p - f);
        if (x > top) top = x, best = i;
    }
    return best;
}
// Is it one for us? What the others know of it, what it can do, where it has been.
float Stage::examined(const Commune& c, const Actor& a) {
    const Mind& m = a.e.mind;
    float like = 0;
    int n = 0;
    for (const Commune::Mate& k : c.all) if (const Actor* o = someone(k.id)) if (const Relation* r = o->e.mind.knows(a.e.id)) like += r->like + 0.5f * r->respect - 0.6f * r->fear, n++;
    if (n) like /= float(n);
    return 0.10f + 0.35f * like + 0.30f * m.social + 0.15f * m.trait[POLITE] + 0.12f * m.trait[CLEVER] + 0.12f * m.trait[AGILE] + 0.012f * float(std::min(a.atlas.outside(), 20)) + 0.10f * a.merit - 0.45f * m.scum() - 0.25f * m.trait[CRUEL] - 0.003f * std::min(m.squalor, 80.f) + (c.scale == Commune::Homeless ? 0.25f : 0.f);
}
void Stage::admit(Commune& c, Actor& a, Actor& by, Fx& fx) {
    // a great family takes in as many as there are, but only those who will stand by it
    const float true_ = 0.45f * a.e.mind.trait[LOYAL] + 0.30f * a.e.mind.social + 0.35f * std::max(bond(a, c.lead), bond(a, by.e.id));
    const bool in = c.people ? a.e.mind.scum() < 0.5f && (true_ > 0.50f || (true_ > 0.33f && examined(c, a) > 0.18f)) : examined(c, a) > 0.30f && c.all.size() < 14;
    if (c.people) applied_++;
    a.seeks = -1;
    if (a.body >= 0 && by.body >= 0 && !(c.people && in && speaks(by, {Move::Army, says::Army::Family}, a.e.id, 0.7f, fx))) say(by, in ? Topic::CommIn : Topic::CommOut, 0.7f, fx, a.e.id);
    if (!in) { refused_++, a.turnedDown++, a.e.mind.add(SHAME, 0.35f), a.e.mind.add(LONELY, 0.3f), a.seekT = 400; if (a.turnedDown >= 3) homeless(a, fx); return; }
    c.all.push_back({a.e.id, 0, true, false}), admitted_++, a.turnedDown = 0, c.joined++, befalls(a, says::Tide::Joined, 0.7f), befalls(a, says::Tide::Exam, 0.4f, 0);
    a.e.mind.add(JOY, 0.6f), a.e.mind.add(RELIEF, 0.4f), a.e.mind.emo[LONELY] *= 0.3f, a.e.mind.social = std::min(0.97f, a.e.mind.social + 0.05f);
    for (const Commune::Mate& k : c.all) if (Actor* o = someone(k.id); o && o != &a) closer(a, *o, 0.06f);
}
// Everything goes by word of mouth: who asks, who is asked, what he answers. One conversation of the kind at a time before our eyes.
void Stage::approaches(float dt, Fx& fx) {
    Parley& p = parley;
    if (p.step >= 0) {
        Actor *a = find(p.a), *b = find(p.b);
        Commune* c = nullptr;
        for (Commune& k : communes) if (k.id == p.commune) c = &k;
        if (!a || !b || !c || a->e.dead || b->e.dead || a->held || b->held || (p.t += dt) > 30) { p = {}; return; }
        a->regard = eyesOf(*b), b->regard = eyesOf(*a), a->regardT = b->regardT = 0.6f;
        if (a->speaking > 0.05f || b->speaking > 0.05f || (p.wait -= dt) > 0) return;
        p.wait = 0.4f;
        const bool judge = b->e.id == c->lead || b->e.id == c->second;
        auto ask = [&](Actor& s, Topic t, Act g, int to) { if (!talk(s, t, 0.85f, fx, to) && p.t < 26) return false; act(s, g, eyesOf(*find(to)), 1, 1.6f), p.step++; return true; };
        switch (p.step) {
            case 0:
                if (c->people && judge) { if (speaks(*a, {Move::Army, says::Army::Apply}, b->e.id, 0.8f, fx) || p.t > 26) act(*a, Act::Beg, eyesOf(*b), 1, 1.6f), asked_++, p.step = 2, p.wait = 3; break; }
                ask(*a, judge ? Topic::CommAsk : Topic::CommSearch, judge ? Act::Beg : Act::PalmsOut, b->e.id), asked_ += p.step == 1; break;
            case 1:
                if (judge) { ask(*b, Topic::CommTest, Act::Crossed, a->e.id); break; }
                // an ordinary member only says when and where, and only to somebody he does not dislike
                if (const Relation* r = b->e.mind.knows(a->e.id); r && r->like < -0.15f) { say(*b, Topic::CommOut, 0.6f, fx, a->e.id), a->seekT = 200, p = {}; break; }
                if (ask(*b, Topic::CommWhen, Act::Point, a->e.id)) a->seeks = c->id, toldOf_++, p = {};
                break;
            case 2:
                if (c->people) {                                   // somebody has to answer for it
                    Actor* v = nullptr;
                    for (const Commune::Mate& k : c->all) if (Actor* o = find(k.id); o && o != b && o != a && !o->e.dead && bond(*o, a->e.id) > 0.25f && flat(foot(*o) - foot(*a)) < 0.4f) v = o;
                    if (v && speaks(*v, {Move::Army, says::Army::Vouch}, b->e.id, 0.6f, fx)) closer(*v, *a, 0.05f);
                }
                ask(*a, Topic::CommAnswer, Act::HandOnChest, b->e.id); break;
            default: admit(*c, *a, *b, fx), p = {}; break;
        }
        return;
    }
    // ---- passing it on: a member who has not been told meets one who has
    for (Commune& c : communes) for (Commune::Mate& k : c.all) {
        if (k.told) continue;
        Actor* a = someone(k.id);
        if (!a || a->e.dead) continue;
        for (const Commune::Mate& o : c.all) {
            Actor* b = o.told ? someone(o.id) : nullptr;
            if (!b || b->e.dead || length(spotOf(*this, *a) - spotOf(*this, *b)) > (a->body >= 0 ? 0.20f : 2.f) || bond(*b, k.id) + b->e.mind.trait[DUTIFUL] < 0.30f) continue;
            if (a->body >= 0 && b->body >= 0 && !talk(*b, Topic::CommWhen, 0.6f, fx, k.id)) continue;
            k.told = true, toldOf_++;
            break;
        }
    }
    // ---- somebody who belongs nowhere yet stands beside somebody who does
    for (auto* list : {&actors, &rovers}) for (auto& up : *list) {
        Actor& a = *up;
        const Mind& m = a.e.mind;
        if (a.e.dead || a.held || a.hidden || rooted(a) || m.out() || a.seekT > 0 || a.seeks >= 0 || a.talking >= 0 || a.speaking > 0 || m.emo[FEAR] > 0.5f) continue;
        const Commune::Scale s = scaleFor(a);
        if (communeOf(a.e.id, s) || 0.55f * a.aims.pull[size_t(Goal::Friends)] + 0.35f * m.trait[SOCIAL] + 0.35f * m.emo[LONELY] + 0.2f * m.social < 0.38f) continue;
        for (Commune& c : communes) {
            if (c.scale != s && !(c.scale == Commune::Town && a.atlas.outside() >= 3)) continue;
            if (c.mate(a.e.id) || std::count(c.barred.begin(), c.barred.end(), a.e.id)) continue;      // never again
            for (const Commune::Mate& k : c.all) {
                Actor* b = someone(k.id);
                if (!b || b->e.dead || b->held || (b->body >= 0) != (a.body >= 0) || length(spotOf(*this, a) - spotOf(*this, *b)) > (a.body >= 0 ? 0.16f : 2.f)) continue;
                a.seekT = 45;
                if (a.body >= 0) { if (b->talking < 0 && b->speaking <= 0 && maySit(*b)) p = {0, c.id, a.e.id, b->e.id, 0, 0}; }
                else if (asked_++, b->e.id == c.lead || b->e.id == c.second) admit(c, a, *b, fx);
                else a.seeks = c.id, toldOf_++;
                return;
            }
        }
    }
}
// Put out, or never let in: who is fond of the human goes home and begs; who is too proud for that, or was never anybody's, looks for others like it.
void Stage::homeless(Actor& a, Fx& fx) {
    const Mind& m = a.e.mind;
    a.turnedDown = 0;
    const bool begs = a.homeOwned && m.trust + 0.4f * m.trait[LOYAL] + 0.3f * m.emo[LONELY] - 0.4f * m.trait[PRIDE] > 0.05f;
    if (begs) { a.tour.begs = true, a.think = 0; if (a.tour.away()) turnBack(a); else if (a.will.busy && Will::idle(a.will.now.deed)) a.will.drop(); return; }      // nothing else matters now
    if (site != HOME || (a.body >= 0 && !a.tour.away() && !mayLeave(a))) return;
    a.tour.den = int16_t(int(a.e.id * 7919u % uint32_t(poi::OUTSIDE)));
    if (!a.tour.away()) setOut(a, a.tour.den, 0, -1);
    a.tour.leg = Tour::Vagrant, outcasts_++;
    if (a.body >= 0) talk(a, Topic::Homeless, 0.5f, fx);
}
void Stage::expel(Commune& c, int id, Fx& fx) {
    std::erase_if(c.all, [&](const Commune::Mate& k) { return k.id == id; });
    c.barred.push_back(id), thrownOut_++, c.left++;
    Actor *a = someone(id), *l = someone(c.lead);
    if (l && l->body >= 0) talk(*l, Topic::CommExpel, 0.8f, fx, id);
    if (!a || a->e.dead) return;
    befalls(*a, says::Tide::Kicked, 0.8f), a->e.mind.add(SHAME, 0.5f), a->e.mind.add(GRIEF, 0.35f), a->e.mind.add(LONELY, 0.5f), a->e.mind.stress += 6;
    if (l) a->e.mind.relation(c.lead).like -= 0.3f;
    homeless(*a, fx);
}
void Stage::community(float dt, Fx& fx) {
    for (auto* list : {&actors, &rovers}) for (auto& a : *list) a->seekT = std::max(0.f, a->seekT - dt);
    approaches(dt, fx);
    if ((communeT_ += dt) < 1) return;
    const float h = communeT_;
    communeT_ = 0;
    plansWait(fx);
    if ((foundT_ -= h) <= 0) { foundT_ = 15; if (site == HOME) founds(Commune::House, fx), founds(Commune::Town, fx), founds(Commune::Homeless, fx); else if (site == FACTORY) founds(Commune::Works, fx); }
    for (size_t i = 0; i < communes.size(); i++) {
        Commune& c = communes[i];
        // while they are in the works or in the pit nobody else takes their places
        if (c.war.step == life::War::Strike || c.war.step == life::War::Back) { campaign(c, h, fx); continue; }
        c.dead += int(std::erase_if(c.all, [&](const Commune::Mate& k) { const Actor* a = someone(k.id); return a && a->e.dead; }));
        // the leader is gone: the deputy steps in, and says so
        if (const Actor* l = someone(c.lead); !l || l->e.dead) {
            Actor* s = someone(c.second);
            if (!s || s->e.dead || !c.mate(c.second)) { c.second = deputy(c); s = someone(c.second); }
            if (!s) { communes.erase(communes.begin() + long(i--)), dissolved_++; continue; }
            c.lead = c.second, c.second = -1, c.second = deputy(c), successions_++;
            for (const Commune::Mate& k : c.all) if (Actor* q = someone(k.id)) tide(*q, says::Tide::NewLead, -1, spotOf(*this, *q), 0.6f);
            if (s->body >= 0) talk(*s, Topic::CommLead, 0.7f, fx);
        }
        if (c.all.size() < 2) { communes.erase(communes.begin() + long(i--)), dissolved_++; continue; }
        campaign(c, h, fx);
        c.grudge = std::max(0.f, c.grudge - (c.wary ? 0.f : 0.0006f * h));
        if (c.war.step != life::War::Rest) { c.stage = 0; continue; }          // first things first
        c.hour -= h, c.t += h;
        Actor& l = *someone(c.lead);
        const vec3 at = c.place >= 0 ? poi::ALL[c.place].p : spotOf(*this, l);
        const float near = c.scale >= Commune::Town ? 2.2f : 0.45f;
        auto present = [&](int id) { const Actor* a = someone(id); return a && !a->e.dead && !a->held && length(spotOf(*this, *a) - at) < near; };
        if (c.stage == 0 && c.hour <= 0) {                         // it is time. Who has been told sets out; who has not, looks for them in vain
            c.stage = 1, c.t = 0;
            auto calls = [&](Actor& a, bool told) {
                if (a.e.dead || a.held || a.tour.leg == Tour::Prey || a.tour.leg == Tour::Down || a.tour.leg == Tour::Lost) return;
                if (!told) {
                    a.e.mind.add(LONELY, 0.3f), missedIt_++;
                    if (a.body >= 0) talk(a, Topic::CommMissed, 0.6f, fx);
                    if (c.scale >= Commune::Town && a.tour.away() && a.e.mind.trait[LOYAL] > 0.3f) a.tour.leg = Tour::Lost, a.tour.path.clear(), a.tour.step = a.tour.hops = 0, strayed_++;
                    return;
                }
                if (c.place < 0 || present(a.e.id)) return;
                if (a.body >= 0 && !a.tour.away() && !mayLeave(a)) return;
                const bool den = a.tour.den >= 0;
                if (setOut(a, c.place, 0, a.e.id) && a.body >= 0) queue(a, D_JOURNEY, -1, -1, true, foot(a), 1);
                a.tour.meets = true;
                (void)den;
            };
            for (Commune::Mate& k : c.all) if (Actor* a = someone(k.id)) calls(*a, k.told);
            for (auto* list : {&actors, &rovers}) for (auto& a : *list) if (a->seeks == c.id) calls(*a, true);
        } else if (c.stage == 1) {
            bool all = true;
            for (const Commune::Mate& k : c.all) all &= !k.told || present(k.id);
            if (all || c.t > (c.scale >= Commune::Town ? 260.f : 60.f)) c.stage = 2, c.t = 0;
        } else if (c.stage == 2) {
            int here = 0;
            for (Commune::Mate& k : c.all) here += k.here = present(k.id);
            if (c.t < 24 && here > 1) {                            // they sit together, before our eyes with words and gestures
                if (c.place < 0 && council.step < 0 && l.body >= 0 && c.t < 2 && maySit(l) && court.step < 0) { std::vector<int> only; for (const Commune::Mate& k : c.all) if (k.here) only.push_back(k.id); councilOpen(l, &only, fx); }
                if (council.step < 0) for (Commune::Mate& k : c.all) if (Actor* a = someone(k.id); a && k.here && a->body >= 0 && a->speaking <= 0 && a->e.mind.why.due(0.12f)) { talk(*a, a->e.id == c.lead ? Topic::CommLead : a->atlas.outside() > 3 && !beasts.empty() && a->e.mind.why.due(0.4f) ? Topic::BeastTold : Topic::PlanYes, 0.5f, fx); break; }
                continue;
            }
            met(c, fx);
        }
    }
}
// Everybody says what he knows that the others do not. What has been said stands in the book: when, where, how many, who said what, and what came of it.
void Stage::minutes(Commune& c, const std::vector<Actor*>& in, Fx& fx) {
    life::Minutes q;
    q.day = day, q.hour = dayT_, q.place = c.place, q.people = uint8_t(std::min<size_t>(in.size(), 255)), q.lead = c.lead, q.joined = c.joined, q.left = c.left, q.dead = c.dead, q.plan = int8_t(council.settled ? council.top : -1);
    for (Actor* a : in) {
        const life::Tiding* best = nullptr;
        for (const life::Tiding& t : a->tidings) {
            bool known = false;
            for (const life::Tiding& k : q.told) known |= k.what == t.what && k.about == t.about;
            if (!known && t.weight * t.belief > 0.30f && now() - std::min(t.at, now()) < 3000 && (!best || t.weight * t.belief > best->weight * best->belief)) best = &t;
        }
        if (!best) continue;
        const life::Tiding t = *best;
        q.told.push_back(t), q.by.push_back(a->e.id);
        for (Actor* o : in) if (o != a) { Convo k; informed(k, *a, *o, telling(*a, *o, t)); }
        if (a->body >= 0 && a->speaking <= 0) speaks(*a, telling(*a, *in[in[0] == a && in.size() > 1 ? 1 : 0], t), -1, 0.5f, fx);
    }
    for (Actor* a : in) tide(*a, says::Tide::Gathering, -1, spotOf(*this, *a), 0.35f);
    c.book.push_back(std::move(q));
    if (c.book.size() > 60) c.book.erase(c.book.begin());
}
// What a meeting leaves behind: they are closer, they know what the others know, the new ones are in or out, and the next one is fixed.
void Stage::met(Commune& c, Fx& fx) {
    std::vector<Actor*> in;
    for (Commune::Mate& k : c.all) if (k.here) if (Actor* a = someone(k.id)) in.push_back(a);
    c.stage = 0, c.t = 0, c.met++, meetings_++;
    if (Actor* judge = in.empty() ? nullptr : in[0]) {
        for (Actor* a : in) if (a->e.id == c.lead) judge = a;
        for (auto* list : {&actors, &rovers}) for (auto& a : *list) if (a->seeks == c.id && !a->e.dead) { if (length(spotOf(*this, *a) - spotOf(*this, *judge)) < 3) admit(c, *a, *judge, fx); else a->seeks = -1; }
    }
    minutes(c, in, fx);
    for (Actor* a : in) {
        Mind& m = a->e.mind;
        m.social = std::min(0.97f, m.social + 0.02f), m.emo[LONELY] *= 0.4f, m.ease(5), m.add(JOY, 0.25f), a->merit = std::min(1.f, a->merit + 0.04f);
        for (Actor* o : in) if (o->e.id > a->e.id) {
            closer(*a, *o, 0.05f);
            // the places one has seen, the others know of now
            for (auto [x, y] : {std::pair{a, o}, std::pair{o, a}}) { int n = 0; for (const life::Known& k : x->atlas.all) if (k.site == HOME && n < 4 && !y->atlas.find(k.spot, k.site, k.p, 3) && y->atlas.all.size() < life::Atlas::MOST) { life::Known t = k; t.times = 0, t.joy *= 0.5f, t.dread *= 0.8f, y->atlas.all.push_back(t), n++, spread_++; } }
        }
    }
    regime(c, in, fx), warCouncil(c, in, fx);
    c.spirit = sat(c.spirit + 0.12f * float(in.size()) / float(std::max<size_t>(c.all.size(), 1)) - 0.04f);
    c.place = int16_t(meetsAt(c)), c.hour = why.range(150, 320), c.second = deputy(c);
    // only those who are there hear when the next one is; the leader sees to it that his deputy knows
    std::vector<int> out;
    for (Commune::Mate& k : c.all) {
        k.told = k.here || k.id == c.lead || (k.id == c.second && k.told);
        k.missed = k.here ? 0 : uint8_t(k.missed + 1), k.here = false;
        if (k.missed >= 3 && k.id != c.lead) out.push_back(k.id);
    }
    if (!in.empty() && in[0]->body >= 0) talk(*in[0], Topic::CommWhen, 0.7f, fx);
    for (int id : out) expel(c, id, fx);
    for (auto* list : {&actors, &rovers}) for (auto& a : *list) if (a->tour.meets && a->tour.leg != Tour::Prey) { a->tour.meets = false; if (a->tour.den >= 0) a->tour.leg = Tour::Vagrant, a->tour.path.clear(), a->tour.step = 0; else if (a->tour.away()) turnBack(*a); }
}
// ------------------------------------------------------------------------------------------------- back on the doorstep
// Has nobody any more, and comes to the one who once had it. True as long as it is at it.
bool Stage::begsHome(Actor& a, float dt, Fx& fx) {
    Will& w = a.will;
    Mind& m = a.e.mind;
    const vec3 f = foot(a), him = hand_.there ? hand_.p : watcher - ORIGIN[site];
    if (!a.tour.begs) { w.finish(m, 1); return true; }
    w.t = std::min(w.t, 5.f);
    if (w.step == 0) {                                             // to the edge of the table, as near to him as it can
        const vec3 to = onTable(f) && storeyOf(f) < 0 ? onFloor(vec3{clampf(him.x, -0.4f, 0.4f), f.y, 0.33f}, f) : f;
        if (flat(to - f) < 0.03f || travel(a, to, 0.02f, dt, fx, 0.6f)) w.step = 1, a.begW_ = 0.4f;
        return true;
    }
    a.regard = him, a.regardT = 1, a.wear = Mien::Begging, a.wearT = 0.6f;
    if ((a.begW_ -= dt) > 0 || a.speaking > 0) return true;
    act(a, w.step % 3 == 1 ? Act::Supplicate : w.step % 3 == 2 ? Act::Beg : Act::WipeTears, him, 1.3f, 3);
    if (w.step % 3 == 0) cry(a, Voice::Sob, 0.6f, fx); else if (talk(a, Topic::BegBack, 0.95f, fx)) pleads_++;
    w.step++, a.begW_ = 2.2f + 1.5f * m.trait[PRIDE];
    return true;
}
// He has taken it up, or has been kind to it: it has a home again.
void Stage::takenBack(Actor& a, float dt, Fx& fx) {
    // the thing in its back: it never gets used to it
    if (a.tour.gps && !a.e.dead && !a.held && a.speaking <= 0 && a.order.left <= 0 && a.e.mind.why.builds(dt / 140)) {
        if (a.e.hands()) act(a, Act::Scratch, restToWorld(a, {2, 26, -8}), 1.2f, 2.2f);
        talk(a, Topic::GpsHate, 0.4f, fx), a.e.mind.stress += 0.5f, a.e.mind.add(ANGER, 0.15f);
    }
    if (!a.tour.begs || a.tour.away()) return;
    a.begT_ += dt;
    if (!(a.held || a.caredT > 0) || a.begT_ < 2) return;
    a.tour.begs = false, a.begT_ = 0, takenBack_++;
    Mind& m = a.e.mind;
    m.add(JOY, 0.9f), m.add(RELIEF, 1), m.ease(20), m.trust = std::min(1.f, m.trust + 0.15f), m.emo[LONELY] *= 0.2f, m.emo[GRIEF] *= 0.5f, m.trait[LOYAL] = std::min(1.f, m.trait[LOYAL] + 0.03f);
    talk(a, Topic::HomeAgain, 0.9f, fx);
}
// One who has lived out there for as long as it can remember.
void Stage::settle(std::unique_ptr<Actor> up, int den) {
    Actor& a = *up;
    a.place = AT_HOME, a.homeOwned = false, a.slot = -1;
    a.tour.leg = Tour::Vagrant, a.tour.den = int16_t(den), a.tour.at = poi::NODE[crossing(poi::ALL[den].p)], a.tour.days = 9;
    a.e.mind.social = std::min(0.97f, a.e.mind.social + 0.25f);
    for (int i = 0; i < poi::OUTSIDE; i++) if (flat(poi::ALL[i].p - poi::ALL[den].p) < 16 && a.atlas.all.size() < 24) a.atlas.all.push_back({Spot(poi::ALL[i].spot), HOME, int16_t(i), 3, poi::ALL[i].p, 0.25f, 0.05f, 0});
    rovers.push_back(std::move(up));
}
