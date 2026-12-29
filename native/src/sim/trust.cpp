// The seven steps of trust. Points alone carry nobody further than best friend: a family is made by what two have done for
// each other, and by all of that lasting.
#include "game/rules.h"
#include "sim/mind.h"

namespace mind {
void Trust::gain(float p) {
    if (p <= 0) return;
    float k = 1 / (1 + 0.35f * pts / rules::TRUST_AT[3]);
    if (pts > rules::TRUST_AT[3]) k *= 0.30f + 0.20f * float(std::min(count(), 5));      // from here on only deeds count
    pts = std::min(pts + p * k, rules::TRUST_MAX);
}
void Trust::lose(float p) {
    if (p <= 0) return;
    pts = std::max(0.f, pts - p * (1 + pts / 700));                                        // it hurts most from those nearest
    if (p > 25) held = 0;
}
bool Trust::settle(float days, bool whole) {
    using namespace rules;
    int t = 0;
    while (t < 4 && pts >= TRUST_AT[t + 1]) t++;                                           // up to best friend: points
    if (t == 4 && !proofs) t = 3;                                                          // somebody who never had to prove it is a friend
    const Tie was = tie;
    const bool kin = tie >= Tie::Family;
    if (kin && (!whole || pts < 0.75f * TRUST_AT[5])) held = 0, tie = Tie(std::min(t, 4));    // broken apart
    else if (kin) {
        if (tie == Tie::Family) {
            held = pts >= TRUST_AT[6] ? held + days : std::max(0.f, held - 0.25f * days);
            if (held >= LIFELONG_DAYS) tie = Tie::Lifelong, held = 0;
        }
    } else {
        tie = Tie(t);
        const bool ready = t == 4 && pts >= TRUST_AT[5] && count() >= FAMILY_PROOFS && whole;
        held = ready ? held + days : std::max(0.f, held - 3 * days);
        if (held >= FAMILY_DAYS) tie = Tie::Family, held = 0;
    }
    return tie > was;
}
float Trust::next() const {
    using namespace rules;
    const int t = int(tie);
    if (t >= 6) return 1;
    const float p = std::clamp((pts - TRUST_AT[t]) / (TRUST_AT[t + 1] - TRUST_AT[t]), 0.f, 1.f);
    return t < 4 ? p : 0.5f * p + 0.5f * std::clamp(held / (t == 4 ? FAMILY_DAYS : LIFELONG_DAYS), 0.f, 1.f);
}
}  // namespace mind
