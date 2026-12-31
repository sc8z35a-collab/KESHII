#include "voice/speaker.h"

#include <algorithm>

namespace voice {
static Lips lipsOf(uint8_t p) {
    switch (p) {
        case 8: return A;
        case 40: return I;
        case 82: return U;
        case 26: return E;
        case 65: return O;
        case 60: case 61: case 19: case 20: case 71: case 72: return PRESSED;         // m b p
        case 34: case 97: return U;                                                   // f w
        case NN: return HUM;
        default: return p >= BANG || p == PAUSE ? REST : TEETH;
    }
}
static float takes(uint8_t p) { return p == PAUSE ? 0.f : p == LITTLE ? 0.095f : p == NN ? 0.085f : vowel(p) ? 0.082f : p == COMMA ? 0.24f : p >= BANG ? 0.17f : 0.045f; }
float natural(const Spoken& s, float pace) {
    float t = 0.22f;
    for (uint8_t p : s.ph) t += takes(p);
    return t / pace;
}
void mime(Reader& r, std::string_view text, float at, float sec, Mime& m) {
    Spoken s;
    if (!r.ready() || !r.read(text, s)) return;
    size_t n = s.ph.size();
    while (n && mark(s.ph[n - 1])) n--;                                              // the last stop is no part of the recording
    float all = 0;
    for (size_t i = 0; i < n; i++) all += takes(s.ph[i]);
    if (all <= 0) return;
    const float k = sec / all;
    std::vector<float> from(n);
    float t = at;
    for (size_t i = 0; i < n; i++) {
        from[i] = t, t += k * takes(s.ph[i]);
        if (s.ph[i] == LITTLE && !m.lips.empty()) continue;                          // the mouth waits as it was
        if (const Lips l = lipsOf(s.ph[i]); m.lips.empty() || m.lips.back().lips != l) m.lips.push_back({from[i], l});
    }
    m.lips.push_back({t, REST});
    for (size_t i = 1; i + 1 < n; i++) if (vowel(s.ph[i]) && s.tone[i] && !mark(s.ph[i + 1])) {       // where the voice falls
        size_t j = i + 1;
        while (j < n && !mark(s.ph[j]) && !vowel(s.ph[j]) && s.ph[j] != NN) j++;
        if (j < n && !mark(s.ph[j]) && !s.tone[j]) m.beats.push_back(from[i]);
    }
}
}  // namespace voice
