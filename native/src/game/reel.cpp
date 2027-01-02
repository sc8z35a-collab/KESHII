// How a life is told to itself at the end. Always from the day it was made to the last thing it saw, in the order in which it happened; which of
// its scenes, from where they are seen and what it says to them follows from the life itself and from what is in the picture. Nothing is drawn by lot:
// two lives are told differently because they were different.
#include <algorithm>

#include "game/stage.h"

using namespace mind;
using P = ReelPlan;
using M = Moment;
namespace X = says::Past;

float M::light() const { return kind == Glad ? weight : kind == First ? 0.4f : -weight; }
static bool of(int e, int base) { return e >= base && e < base + 3; }                       // one of the three ways of saying who did it
static bool his(int e, int base) { return e == base + 1; }
static bool theirs(int e, int base) { return e == base || e == base + 2; }
// Is what the words say of such a scene true of this one?
bool Stage::rings(const M& m) {
    const int e = m.tells;
    const bool two = m.cast.size() > 1;
    switch (m.kind) {
        case M::First: return m.with != M::Friend || two;
        case M::Glad: return m.with == M::TheHand ? e < 0 ? m.with == M::TheHand : his(e, X::StrokedThem) : m.with == M::Alone || two;
        case M::Afraid: return m.with != M::Friend && m.with != M::Foe ? true : two;
        case M::Sad:                                                 // "the day he went away" needs somebody who has
            return m.with == M::Friend ? e == X::LostFriend || e == X::SawDeath : m.with == M::TheHand ? e == X::Rejected : m.with == M::Foe ? two && (theirs(e, X::MockedThem) || theirs(e, X::HitThem) || theirs(e, X::BetrayedThem)) : !two;
        case M::Furious: return m.with == M::Friend || m.with == M::Foe ? two && (theirs(e, X::HitThem) || theirs(e, X::PushedThem) || theirs(e, X::MockedThem) || e == X::Won) : m.with == M::TheHand ? m.bites : !two;
        case M::Ashamed: return m.with == M::Friend ? theirs(e, X::ClothedThem) : m.with == M::Foe ? theirs(e, X::StrippedThem) || theirs(e, X::MockedThem) : m.with == M::TheHand ? his(e, X::StrippedThem) : true;
        default: return m.with == M::Friend ? theirs(e, X::TreatedThem) || theirs(e, X::SavedThem) : m.with == M::Foe ? theirs(e, X::HitThem) || theirs(e, X::StabbedThem) || theirs(e, X::PushedThem) : m.with == M::TheHand ? his(e, X::TornThem) || his(e, X::CutThem) : e < 0 || e == X::Fell;
    }
}
// What it says to one scene: the words for exactly that, or what happened in it, or at least how it felt.
Line Stage::captionOf(const Actor& a, const M& m) const {
    if (rings(m)) if (const Line l{Move::Reel, m.kind * 4 + m.with}; sayable(a, l)) return l;
    if (m.tells >= 0) if (const Line l{Move::Past, m.tells}; sayable(a, l)) return l;
    namespace F = says::PastFelt;
    const Line l{Move::PastFelt, m.kind == M::Glad ? int(m.with == M::Alone ? F::Happy : F::Warm) : m.kind == M::Afraid ? int(F::Scared) : m.kind == M::Sad ? int(F::Sad) : m.kind == M::Furious ? int(F::Angry) : m.kind == M::Ashamed ? int(F::Ashamed) : int(F::Hurt)};
    return m.kind != M::First && sayable(a, l) ? l : Line{Move::Count, 0};
}
ReelPlan Stage::planReel(const Actor& a) const {
    ReelPlan p;
    const auto& past = a.past;
    if (past.empty()) return p;
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    const int n = int(past.size());
    auto deep = [&](const M& s) { return std::min(s.weight, 1.3f); };
    // ---- what this life was about: whatever took most of it, as much as this one makes of such things
    std::array<float, P::THEMES> v{};
    std::vector<std::pair<int, float>> known;
    for (const M& s : past) {
        const float w = deep(s);
        if (s.kind == M::First) continue;
        if (s.with == M::TheHand) v[P::Hand] += w;
        if (s.kind == M::Glad) v[P::Joys] += w;
        if (s.kind == M::Sad) v[P::Losses] += w;
        if (s.kind == M::Hurt) v[P::Wounds] += w;
        if (s.kind == M::Afraid) v[P::Flight] += w;
        if (s.kind == M::Ashamed) v[P::Shame] += w;
        if (s.with == M::Foe) v[P::Quarrels] += w;
        if (s.other >= 0 && s.with == M::Friend) {
            auto it = std::find_if(known.begin(), known.end(), [&](auto& k) { return k.first == s.other; });
            if (it == known.end()) known.push_back({s.other, w}); else it->second += w;
        }
    }
    int dear = -1;
    for (auto& [id, w] : known) { const Relation* r = m.knows(id); if (const float q = w * (1 + (r ? r->bond : 0)); q > v[P::Dear]) v[P::Dear] = q, dear = id; }
    const float lean[P::THEMES] = {0.9f + 0.4f * T(DUTIFUL), 1.0f + 0.9f * T(LOYAL), 0.8f + 0.6f * T(DOMINANT), 0.9f, 0.8f + 0.7f * T(OPTIMIST), 1.2f - 0.6f * T(OPTIMIST), 0.8f + 0.4f * T(BRAVADO), 0.8f + 0.5f * T(COWARD), 0.7f + 0.6f * T(TOUCHY)};
    float all = 0, top = 0;
    for (int k = 1; k < P::THEMES; k++) all += v[size_t(k)];
    v[P::Whole] = 0.30f * all;                                        // nothing stands out: a bit of everything
    for (int k = 0; k < P::THEMES; k++) if (const float q = v[size_t(k)] * lean[k]; q > top) top = q, p.theme = P::Theme(k);
    auto fits = [&](const M& s) {
        switch (p.theme) {
            case P::Dear: return s.other == dear;
            case P::Quarrels: return s.with == M::Foe;
            case P::Hand: return s.with == M::TheHand;
            case P::Joys: return s.kind == M::Glad;
            case P::Losses: return s.kind == M::Sad;
            case P::Wounds: return s.kind == M::Hurt;
            case P::Flight: return s.kind == M::Afraid;
            case P::Shame: return s.kind == M::Ashamed;
            default: return true;
        }
    };
    // ---- the scenes: the first and the last of all, and from every stretch of the way between the one that counts most
    const int want = std::min(n, 5 + std::min(7, int(std::sqrt(float(n)) * 0.8f + 0.02f * a.e.age)));
    std::vector<int> pick{0};
    const uint32_t from = past[0].at, to = std::max(past.back().at, from + 1);
    std::vector<uint8_t> used(size_t(n), 0);
    used[0] = 1;
    if (n > 1) used[size_t(n - 1)] = 1;
    std::array<int, 64> shown{};                                     // nothing of the same sort again and again
    auto sort = [&](const M& s) { return size_t(s.kind * 4 + s.with); };
    for (int k = 0; k < want - 2; k++) {
        int best = -1;
        float w = -1e9f;
        for (int i = 1; i + 1 < n; i++) {
            if (used[size_t(i)]) continue;
            const M& s = past[size_t(i)];
            const float when = float(s.at - from) / float(to - from), here = (float(k) + 0.5f) / float(std::max(want - 2, 1));
            const float q = deep(s) * (fits(s) ? 1.7f : 1.f) * (rings(s) || s.tells >= 0 ? 1.25f : 0.8f) - 0.45f * float(shown[sort(s)]) - 1.6f * std::fabs(when - here) + 0.15f * float(s.cast.size() > 1);
            if (q > w) w = q, best = i;
        }
        if (best < 0) break;
        used[size_t(best)] = 1, shown[sort(past[size_t(best)])]++, pick.push_back(best);
    }
    if (n > 1) pick.push_back(n - 1);
    std::sort(pick.begin(), pick.end());                             // as it happened: `past` grows at the end
    const int count = int(pick.size());
    auto S = [&](int i) -> const M& { return past[size_t(pick[size_t(i)])]; };
    // ---- the colour of the whole, from what is in it
    float good = 0, bad = 0;
    for (int i = 0; i < count; i++) (S(i).light() > 0 ? good : bad) += std::fabs(S(i).light());
    const float mood = (good - bad) / (good + bad + 0.3f), pain = m.painTotal(), fear = std::max(m.emo[PANIC], m.emo[FEAR]);
    p.tone = p.theme == P::Dear && mood > -0.2f ? P::Rose : mood > 0.35f ? P::Gold : mood < -0.55f ? (p.theme == P::Losses ? P::Faint : P::Silver) : a.e.age < 8 ? P::Vivid : P::Sepia;
    p.pace = fear > 0.6f ? P::Faster : a.e.old() || mood > 0.35f ? P::Slower : P::Steady;
    p.door = a.struckT > 0 || pain > 0.6f ? P::Pulse : a.e.old() ? P::Hush : m.phys[SHOCK] > 0.4f ? P::Eye : P::White;
    p.close = fear > 0.6f ? P::Pulse : mood > 0.1f ? P::White : a.e.old() ? P::Hush : P::Eye;
    // ---- who is with it at the end
    float bond = 0;
    int beside = -1, love = -1;
    const vec3 f = a.body >= 0 ? foot(a) : vec3{};
    for (const Relation& r : m.relations) if (r.bond > bond) bond = r.bond, love = r.id;
    if (a.body >= 0) for (auto& o : actors) if (o.get() != &a && !o->hidden && !o->e.dead && o->body >= 0 && length(foot(*o) - f) < 0.12f) if (const Relation* r = m.knows(o->e.id); r && r->like + r->bond > 0.4f) beside = o->e.id;
    const float kind = m.belief[B_HAND_KIND] - m.belief[B_HAND_CRUEL];
    const bool his_ = a.held || hand_.there, lonely = beside < 0 && bond < 0.3f;
    using namespace says;
    auto say = [&](P::Shot& s, Line l) { if (l.move != Move::Count && s.says < 3 && sayable(a, l)) return s.say[size_t(s.says++)] = {int16_t(l.move), int16_t(l.arg)}, true; return false; };
    const float born = float(now()) - a.e.age * 1000, span = std::max(float(now()) - born, 1.f);
    auto stage = [&](const M& s) { const float k = (float(s.at) - born) / span; return s.kind == M::First || float(s.at) - born < 300 ? int(ReelWhen::Birth) : k < 0.30f ? int(ReelWhen::Young) : k < 0.75f ? int(ReelWhen::Middle) : int(ReelWhen::Late); };
    auto where = [&](const M& s) {
        namespace W = says::PastAt;
        const int k = s.place & 31;
        return s.site == FACTORY ? k == W::Belt ? int(ReelAt::Belt) : k == W::Table ? int(ReelAt::Table) : k == W::Box ? int(ReelAt::Box) : -1 : s.site == PIT ? int(ReelAt::Pit) : k == W::Desk ? int(ReelAt::Desk) : k == W::Room || k == W::Glass || k == W::Ladder ? int(ReelAt::Cage) : -1;
    };
    int thought = -9, turned = -9, last = -1;
    std::array<uint8_t, 128> told{};
    for (int i = 0; i < count; i++) {
        P::Shot s;
        const M& q = S(i);
        const M* was = i ? &S(i - 1) : nullptr;
        const bool end = i == count - 1, two = q.cast.size() > 1;
        s.scene = pick[size_t(i)];
        // ---- the picture: first from where the whole can be taken in, then to what it is about
        switch (q.kind) {
            case M::First: s.lens = P::Crane, s.turn = P::Close; break;
            case M::Glad: s.lens = two ? P::Pair : P::Orbit, s.turn = two ? P::Close : P::Low; break;
            case M::Afraid: s.lens = q.with == M::TheHand ? P::Above : two ? P::Shoulder : P::Push, s.turn = q.with == M::TheHand ? P::Low : P::Hand; break;
            case M::Sad: s.lens = two ? P::Pair : P::Close, s.turn = P::Pull; break;
            case M::Furious: s.lens = two ? P::Track : P::Low, s.turn = two ? P::Shoulder : P::Close; break;
            case M::Ashamed: s.lens = P::Above, s.turn = P::Close; break;
            default: s.lens = two || q.with == M::TheHand ? P::Track : P::Tilt, s.turn = P::Close;
        }
        if (end) s.lens = two ? P::Pair : P::Orbit, s.turn = P::Push;
        if (int(s.lens) == last) std::swap(s.lens, s.turn);
        last = s.turn;
        s.side = was && i % 2 ? -1.f : 1.f;                          // it is looked at from the other side in turn
        s.cut = !was ? P::Light : q.light() < 0 && was->light() > 0 ? P::Dark : q.light() > 0 && was->light() < 0 ? P::Light : q.kind == M::Hurt || q.kind == M::Furious ? P::Burn : q.other >= 0 && q.other == was->other ? P::Melt : P::Blink;
        const float u = count > 1 ? float(i) / float(count - 1) : 1;
        s.sec = (3.2f + 0.9f * deep(q)) * (p.pace == P::Faster ? 1.15f - 0.35f * u : p.pace == P::Slower ? 1.f + 0.25f * u : 1.f);
        // ---- the words: when or where it was if that has changed, how it hangs together with the one before, and what is to be seen
        if (!i) {
            const int o = a.e.old() ? ReelOpen::Old : a.struckT > 0 || pain > 0.5f ? ReelOpen::Sudden : beside >= 0 ? ReelOpen::Friend : p.theme == P::Hand ? ReelOpen::Hand : a.guilt > 0.4f || (m.emo[DESPAIR] > 0.3f && a.e.age < 10) ? ReelOpen::Regret : lonely ? ReelOpen::Alone : mood > 0.1f ? ReelOpen::Thanks : ReelOpen::First;
            if (!say(s, {Move::ReelOpen, o})) say(s, {Move::ReelOpen, ReelOpen::First});
        } else if (end && count > 2) say(s, {Move::ReelWhen, ReelWhen::Last});
        else if (const int k = stage(q); k != stage(*was)) say(s, {Move::ReelWhen, k});
        else if (q.light() < 0 && was->light() > 0 && turned < i - 1) say(s, {Move::ReelTurn, ReelTurn::But}), turned = i;
        else if (q.light() > 0 && was->light() < 0 && turned < i - 1) say(s, {Move::ReelTurn, ReelTurn::Light}), turned = i;
        else if (q.other >= 0 && q.other == was->other && q.with == M::Friend && was->with == M::Friend) say(s, {Move::ReelTurn, ReelTurn::Person});
        else if (const int w = where(q); w >= 0 && w != where(*was)) say(s, {Move::ReelAt, w});
        else if (q.place == was->place && q.place != 255) say(s, {Move::ReelTurn, ReelTurn::Same});
        else if (turned < i - 1) say(s, {Move::ReelTurn, ReelTurn::Next}), turned = i;
        const Line c = captionOf(a, q);
        const size_t key = c.move == Move::Reel ? size_t(c.arg) : c.move == Move::Past ? size_t(28 + c.arg % 80) : 120;
        if (c.move != Move::Count && !(told[key] && s.says)) say(s, c), told[key] = 1;
        // ---- what it makes of it today
        const Relation* r = q.other >= 0 ? m.knows(q.other) : nullptr;
        if (!end && i && deep(q) > 0.55f && thought < i - 2 && s.says < 3) {
            const int t = q.with == M::Foe && r && r->like > -0.1f ? ReelThink::Forgive : q.with == M::Foe && q.tells == X::Won ? ReelThink::Proud : q.with == M::Foe ? ReelThink::Bitter
                        : q.kind == M::Sad && q.with == M::Friend ? ReelThink::Longing : q.kind == M::Glad && q.with == M::Friend ? (r && r->bond > 0.6f ? ReelThink::Love : ReelThink::Thankful) : q.kind == M::Ashamed && T(HUMOUR) > 0.5f ? ReelThink::Laugh
                        : q.kind == M::Glad ? ReelThink::Longing : q.with == M::TheHand && q.light() < 0 ? (kind > 0.2f ? ReelThink::Forgive : ReelThink::Bitter) : q.kind == M::Sad ? ReelThink::Regret : -1;
            if (t >= 0 && say(s, {Move::ReelThink, t})) thought = i;
        }
        if (end) {
            const Pact* vow = nullptr;
            for (const Pact& k : a.pacts) if (k.to >= 0) vow = &k;
            const int e = fear > 0.6f && T(OPTIMIST) < 0.7f ? ReelEnd::Fear : beside >= 0 ? ReelEnd::Friend : his_ && kind > 0.15f ? ReelEnd::Hand : vow ? ReelEnd::Promise : T(HUMOUR) > 0.65f && pain < 0.6f ? ReelEnd::Joke : lonely ? ReelEnd::Alone : T(OPTIMIST) > 0.55f || love >= 0 ? ReelEnd::Dream : ReelEnd::Peace;
            s.says = std::min(s.says, 2);
            if (!say(s, {Move::ReelEnd, e})) say(s, {Move::ReelEnd, ReelEnd::Peace});
        }
        p.shots.push_back(s);
    }
    return p;
}
