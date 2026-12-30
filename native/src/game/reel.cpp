// How a life is told to itself at the end: which of its scenes, in what order, seen from where, and the words it finds for them.
#include <algorithm>

#include "game/stage.h"

using namespace mind;
using P = ReelPlan;
using M = Moment;

static float light(const M& m) { return m.kind == M::Glad ? m.weight : m.kind == M::First ? 0.5f : -m.weight; }
// What two scenes have in common.
static float near(const M& a, const M& b) {
    return (a.other >= 0 && a.other == b.other ? 1.f : 0.f) + (a.place == b.place ? 0.8f : a.site == b.site ? 0.25f : 0.f) + (a.kind == b.kind ? 0.5f : 0.f) + 0.4f / (1 + float(a.at > b.at ? a.at - b.at : b.at - a.at) / 2000);
}
ReelPlan planReel(const Actor& a, uint32_t now, Rng&) {
    ReelPlan p;
    const auto& past = a.past;
    if (past.empty()) return p;
    const Mind& m = a.e.mind;
    auto T = [&](Trait t) { return m.trait[t]; };
    const int n = int(past.size()), want = std::min(n, 5 + a.e.mind.why.turn(7));
    // ---- which kind of telling suits it
    std::array<float, P::ORDERS> v{};
    v[P::Chronicle] = 0.5f + 0.4f * T(DUTIFUL), v[P::Backwards] = 0.45f + 0.3f * T(CLEVER), v[P::Places] = 0.35f + 0.4f * T(CURIOUS), v[P::People] = 0.3f + 0.7f * T(SOCIAL);
    v[P::Valley] = 0.35f + 0.7f * T(OPTIMIST), v[P::Fall] = 0.8f - 0.7f * T(OPTIMIST), v[P::Bookends] = 0.45f, v[P::Waves] = 0.4f + 0.3f * T(DRAMA), v[P::Stream] = 0.5f + 0.4f * T(MEMORY);
    v[P::Spiral] = 0.4f, v[P::Heights] = 0.3f + 0.5f * T(DRAMA), v[P::One] = 0.2f + 0.7f * T(LOYAL), v[P::Wander] = 0.35f + 0.4f * m.phys[SHOCK];
    float top = -1;
    for (int k = 0; k < P::ORDERS; k++) if (const float q = v[size_t(k)] * (0.2f + a.e.mind.why.range(0, 1)); q > top) top = q, p.order = P::Order(k);
    // ---- the scenes
    std::vector<int> all(static_cast<size_t>(n)), pick;
    for (int i = 0; i < n; i++) all[size_t(i)] = i;
    std::vector<float> w(all.size());
    for (int i = 0; i < n; i++) w[size_t(i)] = (0.3f + std::min(past[size_t(i)].weight, 1.2f)) * (0.35f + a.e.mind.why.range(0, 1)) + (i == 0 && a.e.mind.why.due(0.7f) ? 2 : 0) + (i == n - 1 && a.e.mind.why.due(0.5f) ? 1 : 0);
    int dear = -1;
    if (p.order == P::One) {
        int best = 0;
        for (const M& s : past) if (s.other >= 0 && s.with != M::TheHand) { int c = 0; for (const M& q : past) c += q.other == s.other && q.with != M::TheHand; if (c > best) best = c, dear = s.other; }
        if (best < 3) p.order = P::Stream;
        else for (int i = 0; i < n; i++) if (past[size_t(i)].other == dear) w[size_t(i)] += 3;
    }
    std::sort(all.begin(), all.end(), [&](int x, int y) { return w[size_t(x)] > w[size_t(y)]; });
    pick.assign(all.begin(), all.begin() + want);
    auto S = [&](int i) -> const M& { return past[size_t(i)]; };
    auto by = [&](auto key) { std::stable_sort(pick.begin(), pick.end(), [&](int x, int y) { return key(S(x)) < key(S(y)); }); };
    auto time = [](const M& s) { return float(s.at); };
    by(time);
    switch (p.order) {
        case P::Chronicle: case P::One: break;
        case P::Backwards: std::reverse(pick.begin(), pick.end()); break;
        case P::Places: { const int turn = a.e.mind.why.turn(7); by([&](const M& s) { return int(s.place + turn * 37) % 256; }); break; }
        case P::People: { const int turn = 1 + a.e.mind.why.turn(13); by([&](const M& s) { return (s.other * turn) % 31; }); break; }
        case P::Valley: by(light); break;
        case P::Fall: by([&](const M& s) { return -light(s); }); break;
        case P::Heights: by([&](const M& s) { return s.weight; }); break;
        case P::Bookends: for (int i = 1; i + 2 < want; i++) std::swap(pick[size_t(i)], pick[size_t(i + a.e.mind.why.turn(want - 1 - i))]); break;
        case P::Wander: for (int i = 0; i + 1 < want; i++) std::swap(pick[size_t(i)], pick[size_t(i + a.e.mind.why.turn(want - i))]); break;
        case P::Waves: {
            by(light);
            std::vector<int> q;
            for (size_t i = 0, j = pick.size(); i < j;) { q.push_back(pick[i++]); if (i < j) q.push_back(pick[--j]); }
            pick = q;
            if (a.e.mind.why.due(0.5f)) std::reverse(pick.begin(), pick.end());
            break;
        }
        case P::Spiral: { std::vector<int> q; for (size_t i = 0, j = pick.size(); i < j;) { q.push_back(pick[--j]); if (i < j) q.push_back(pick[i++]); } pick = q; if (a.e.mind.why.due(0.4f)) std::reverse(pick.begin(), pick.end()); break; }
        case P::Stream: {
            std::swap(pick[0], pick[size_t(a.e.mind.why.turn(want))]);
            for (size_t i = 1; i + 1 < pick.size(); i++) {
                size_t best = i;
                float t = -1;
                for (size_t j = i; j < pick.size(); j++) if (const float q = near(S(pick[i - 1]), S(pick[j])) * (0.6f + 0.6f * a.e.mind.why.range(0, 1)); q > t) t = q, best = j;
                std::swap(pick[i], pick[best]);
            }
            break;
        }
        default: break;
    }
    // ---- how it looks
    p.pace = P::Pace(a.e.mind.why.turn(P::PACES)), p.door = P::Door(a.e.mind.why.turn(P::DOORS)), p.close = P::Door(a.e.mind.why.turn(P::DOORS));
    int dark = 0;
    for (int i : pick) dark += light(S(i)) < 0;
    p.tone = P::Tone(a.e.mind.why.due(0.55f) ? (dark * 2 > want ? (a.e.mind.why.due(0.5f) ? P::Silver : P::Faint) : a.e.mind.why.due(0.5f) ? P::Gold : P::Rose) : a.e.mind.why.turn(P::TONES));
    const bool lonely = [&] { float b = 0; for (const Relation& r : m.relations) b = std::max(b, r.bond); return b < 0.25f; }();
    using namespace says;
    auto say = [&](P::Shot& s, Move k, int arg) { if (s.says < 3) s.say[size_t(s.says++)] = {int16_t(k), int16_t(arg)}; };
    const float born = float(now) - a.e.age * 1000, span = std::max(float(now) - born, 1.f);
    int lens = -1, play = -1;
    for (int i = 0; i < want; i++) {
        P::Shot s;
        const M& q = S(pick[size_t(i)]);
        const M* was = i ? &S(pick[size_t(i) - 1]) : nullptr;
        const bool last = i == want - 1;
        s.scene = pick[size_t(i)], s.side = a.e.mind.why.due(0.5f) ? 1.f : -1.f;
        do s.lens = P::Lens(a.e.mind.why.turn(P::LENSES)); while (int(s.lens) == lens || (s.lens == P::Shoulder && q.cast.size() < 2));
        do s.play = P::Play(a.e.mind.why.turn(P::PLAYS)); while (int(s.play) == play && s.play != P::Once);
        lens = s.lens, play = s.play, s.cut = P::Cut(a.e.mind.why.turn(P::CUTS));
        const float u = want > 1 ? float(i) / float(want - 1) : 1;
        const float pace = p.pace == P::Steady ? 1 : p.pace == P::Faster ? 1.35f - 0.75f * u : p.pace == P::Slower ? 0.7f + 0.7f * u : p.pace == P::Beats ? (i & 1 ? 0.75f : 1.25f) : last ? 1.8f : 0.8f;
        s.sec = (2.4f + 1.1f * std::min(q.weight, 1.f)) * pace;
        // the words
        if (i == 0) {
            const float cruel = m.belief[B_HAND_KIND] - m.belief[B_HAND_CRUEL];
            const int o = a.e.old() && a.e.mind.why.due(0.6f) ? ReelOpen::Old : a.struckT > 0 && a.e.mind.why.due(0.6f) ? ReelOpen::Sudden : lonely && a.e.mind.why.due(0.5f) ? ReelOpen::Alone : cruel > 0.2f && a.e.mind.why.due(0.4f) ? ReelOpen::Hand
                        : a.e.mind.why.due(0.3f + 0.4f * a.guilt) ? ReelOpen::Regret : a.e.mind.why.due(0.4f * T(POLITE) + 0.2f) ? ReelOpen::Thanks : !lonely && a.e.mind.why.due(0.4f) ? ReelOpen::Friend : ReelOpen::First;
            say(s, Move::ReelOpen, o);
        } else if (a.e.mind.why.due(0.62f)) {
            const float l0 = light(*was), l1 = light(q);
            const int t = p.pace == P::Slower && a.e.mind.why.due(0.3f) ? ReelTurn::Slow : q.other >= 0 && q.other == was->other && q.with != M::TheHand && a.e.mind.why.due(0.7f) ? ReelTurn::Person : q.place == was->place && a.e.mind.why.due(0.6f) ? ReelTurn::Same
                        : l0 > 0 && l1 < 0 && a.e.mind.why.due(0.7f) ? ReelTurn::But : l0 < 0 && l1 > 0 && a.e.mind.why.due(0.7f) ? ReelTurn::Light : q.at + 800 < was->at && a.e.mind.why.due(0.7f) ? ReelTurn::Back : ReelTurn::Next;
            say(s, Move::ReelTurn, t);
        }
        if (i > 0 || a.e.mind.why.due(0.4f)) {
            const float when = (float(q.at) - born) / span;
            const bool place = a.e.mind.why.due(0.5f);
            if (a.e.mind.why.due(0.42f) && !place) say(s, Move::ReelWhen, q.kind == M::First || float(q.at) - born < 300 ? ReelWhen::Birth : when < 0.25f ? ReelWhen::Young : when < 0.7f ? ReelWhen::Middle : when < 0.96f ? ReelWhen::Late : ReelWhen::Last);
            else if (a.e.mind.why.due(0.5f)) {
                namespace W = says::PastAt;
                const int k = q.place & 31, t = q.site == FACTORY ? k == W::Belt ? int(ReelAt::Belt) : k == W::Table ? int(ReelAt::Table) : k == W::Box ? int(ReelAt::Box) : -1 : q.site == PIT ? int(ReelAt::Pit) : k == W::Desk ? int(ReelAt::Desk) : k == W::Turf && a.strawT > 0 ? int(ReelAt::Straw) : int(ReelAt::Cage);
                if (t >= 0) say(s, Move::ReelAt, t);
            }
            say(s, Move::Reel, q.kind * 4 + q.with);
        }
        if (!last && i && a.e.mind.why.due(0.22f) && s.says < 3) say(s, Move::ReelThink, light(q) < 0 ? (const int[]){ReelThink::Forgive, ReelThink::Regret, ReelThink::Bitter, ReelThink::Accept}[a.e.mind.why.turn(4)] : (const int[]){ReelThink::Thankful, ReelThink::Laugh, ReelThink::Longing, ReelThink::Love, ReelThink::Proud}[a.e.mind.why.turn(5)]);
        if (last) {
            s.says = std::min(s.says, 1);
            if (a.e.mind.why.due(0.7f)) say(s, Move::ReelThink, a.e.mind.why.turn(int(says::ARGS[int(Move::ReelThink)])));
            const float fear = std::max(m.emo[PANIC], m.emo[FEAR]);
            say(s, Move::ReelEnd, fear > 0.6f && a.e.mind.why.due(0.7f) ? ReelEnd::Fear : !a.pacts.empty() && a.e.mind.why.due(0.4f) ? ReelEnd::Promise : !lonely && a.e.mind.why.due(0.5f) ? ReelEnd::Friend : m.belief[B_HAND_KIND] > 0.5f && a.e.mind.why.due(0.5f) ? ReelEnd::Hand
                         : T(HUMOUR) > 0.6f && a.e.mind.why.due(0.5f) ? ReelEnd::Joke : lonely && a.e.mind.why.due(0.5f) ? ReelEnd::Alone : a.e.mind.why.due(0.4f) ? ReelEnd::Dream : ReelEnd::Peace);
        }
        p.shots.push_back(s);
    }
    return p;
}
