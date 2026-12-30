// What a kind hand is worth. It is the same hand on the belt, down in the pit and at home, so it counts the same everywhere:
// being stroked, fed, dressed, wiped clean, bandaged, freed, or simply set down with care.
#include "game/stage.h"

using namespace mind;

void Stage::tended(Actor& a, Care c, float k, Fx& fx) {
    Eraser& e = a.e;
    if (e.dead || k <= 0) return;
    Mind& m = e.mind;
    static const float WORTH[size_t(Care::Count)] = {0.008f, 0.050f, 0.070f, 0.012f, 0.016f, 0.090f, 0.120f};
    // the same thing over and over soon means less; what it needs right now means most
    float& dull = a.sated[size_t(c)];
    dull *= std::exp(-float(lived_ - a.satedAt[size_t(c)]) / 60), a.satedAt[size_t(c)] = lived_;
    float need = 1;
    switch (c) {
        case Care::Feed: need = 0.35f + 1.3f * m.need[N_FOOD]; break;
        case Care::Dress: need = 0.8f + 0.7f * m.trait[SHAMEFUL]; break;
        case Care::Wipe: need = 0.4f + 1.2f * std::max({e.dirt, e.sleeve.dirt, m.phys[TEARS]}) + 0.6f * m.trait[CLEAN]; break;
        case Care::Stroke: need = 0.5f + 0.6f * m.emo[LONELY] + 0.6f * m.emo[FEAR] + 0.4f * m.trait[SOCIAL]; break;
        case Care::Bandage: case Care::Free: need = 0.8f + 0.8f * sat(m.painTotal()); break;
        case Care::Gentle: need = 0.6f + 0.8f * m.belief[B_HAND_CRUEL]; break;               // it had expected something else
        case Care::Count: return;
    }
    const float past = (0.35f + 0.65f * sat(0.5f + 0.5f * m.trust)) * (1 - 0.5f * m.belief[B_HAND_CRUEL]) * (0.6f + 0.8f * m.trait[TRUSTING]);
    const float by = WORTH[size_t(c)] * k * need * past / (1 + 1.6f * dull);
    const Tie was = m.hand.tie;
    dull += 0.35f * k;
    m.trust = clampf(m.trust + by * (1 - std::max(m.trust, 0.f)), -1, 1), m.handWhy = uint8_t(128 + int(c));
    m.belief[B_HAND_KIND] = sat(m.belief[B_HAND_KIND] + 1.4f * by * (1 - m.belief[B_HAND_KIND])), m.belief[B_HAND_CRUEL] *= 1 - std::min(1.2f * by, 0.5f);
    if (c == Care::Bandage) m.hand.prove(Trust::Nursed, 15);
    if (c == Care::Free) m.hand.prove(Trust::Saved, 30);
    if (c == Care::Feed && m.need[N_FOOD] > 0.6f) m.hand.prove(Trust::Shared, 10);
    m.add(JOY, 1.5f * by), m.emo[FEAR] *= 1 - std::min(2 * by, 0.4f);
    cares_[size_t(c)]++, heardBy(a, c, fx);
    // and those who stand by draw their own conclusions
    for (auto& o : actors)
        if (o.get() != &a && !o->e.dead && !o->hidden && length(shoulder(*o) - shoulder(a)) < 0.30f && seen(*o, shoulder(a))) {
            Mind& w = o->e.mind;
            w.belief[B_HAND_KIND] = sat(w.belief[B_HAND_KIND] + 0.25f * by), w.trust = std::min(1.f, w.trust + 0.10f * by);
            w.add(ENVY, by * w.trait[JEALOUS]);
        }
    // it shows; how, depends on how far they have come with each other
    if ((a.caredT > 0 && was == m.hand.tie) || a.agony.stage >= 3 || m.painTotal() > 0.7f) return;
    a.caredT = a.e.mind.why.range(4, 9);
    using enum Mien;
    const vec3 at = hand_.there ? hand_.p : eye;
    a.regard = at, a.regardT = 2;
    const int t = int(m.hand.tie);
    if (m.trust < -0.2f) a.wear = a.e.mind.why.due(0.5f) ? Wary : Shocked, a.wearT = 2;                         // that must be a trick
    else {
        a.wear = t >= 4 ? (a.e.mind.why.due(0.5f) ? Beam : Tender) : t >= 2 ? (a.e.mind.why.due(0.5f) ? Smile : Relieved) : (a.e.mind.why.due(0.5f) ? Bashful : Hopeful), a.wearT = 2.6f;
        if (e.hands() && !a.held && a.order.left <= 0.3f && c != Care::Feed)
            act(a, t >= 4 ? fitting(a, {Act::HeartArms, Act::ArmsWide, Act::Reach}) : t >= 2 ? fitting(a, {Act::Wave, Act::ThumbUp, Act::WaveBoth}) : fitting(a, {Act::Bow, Act::Clasp, Act::HandOnChest}), at, 1.1f, 2);
        if (a.speaking <= 0) talk(a, c == Care::Feed ? Topic::GiftJoy : c == Care::Bandage || c == Care::Free ? Topic::Treated : t >= 4 ? Topic::Trust : Topic::KnowKind, 0.35f, fx);
    }
}
// Something to eat straight from the fingers: also for those who stand in a tray or on the belt.
bool Stage::feedBy(Actor& a, float ml, bool black, int food, Fx& fx) {
    if (a.e.dead || !a.e.holds({0, a.e.look.faceY + 50 + a.e.look.mouthY, 6})) return false;
    const vec3 at = restToWorld(a, {0, 47, 10});
    // someone who thinks the worst of this hand does not open its mouth, unless it is starving
    Mind& m = a.e.mind;
    if (m.dread() * (1 - 0.6f * m.need[N_FOOD]) > 0.62f) { a.wear = Mien::Scornful, a.wearT = 2; if (a.e.hands()) act(a, Act::PushAway, at, 1, 1.4f); a.regard = shoulder(a) * 2 - eye, a.regardT = 1.6f; return false; }
    Crumbs k{at, std::min(ml, 0.35f), black, food};
    const float left = ml - k.ml;
    bite(a, k, fx);
    (black ? a.purse.y : a.purse.x) += food ? 0.f : left;                  // the rest is for later
    fluids.spray(at, body::dirWorld(a.g, {0, -1, 0.4f}), 0.05f, 0.6f, 10, 0.0006f, black ? 3 : 2);
    if (!black) tended(a, Care::Feed, 1, fx);
    return true;
}
