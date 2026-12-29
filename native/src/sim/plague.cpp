#include "sim/plague.h"

namespace plague {
static const Kind KINDS[GERMS] = {
    //  air  touch blood thing food  fly   grow  kill learn lasts harm  cough sneez vomit itch  heat  limp
    {1.00f, .35f, .00f, .25f, .05f, .00f, 3.2f, 7.5f, 1.9f, 25.f, .45f, .55f, 1.0f, .00f, .00f, .20f, .20f},
    {.70f, .45f, .05f, .20f, .05f, .02f, 2.7f, 5.2f, 1.5f, 60.f, .95f, .80f, .30f, .20f, .00f, 1.0f, .85f},
    {.10f, 1.00f, .10f, .70f, .00f, .05f, 1.7f, 4.4f, 1.1f, 200.f, .60f, .00f, .00f, .00f, 1.0f, .50f, .30f},
    {.03f, .35f, .02f, .80f, 1.0f, .30f, 3.6f, 7.0f, 1.8f, 20.f, .75f, .00f, .00f, 1.0f, .00f, .45f, .70f},
    {.00f, .04f, 1.0f, .10f, .02f, .10f, 0.9f, 1.8f, 0.45f, 90.f, .90f, .10f, .00f, .10f, .15f, .35f, .60f},
    {.00f, .05f, .40f, .03f, .05f, 1.0f, 2.2f, 3.9f, 1.1f, 80.f, 1.0f, .35f, .10f, .45f, .20f, .90f, 1.0f},
};
const Kind& kind(int g) { return KINDS[g < 0 || g >= GERMS ? 0 : g]; }

bool Health::expose(int g, float dose, float strength, Rng& rng) {
    const size_t i = size_t(g);
    if (load[i] > 0.012f || dose <= 0) return false;
    const float open = sat(1 - 1.05f * guard[i]) * (1.45f - 0.9f * strength);
    if (rng.f() >= catches(dose * open)) return false;
    load[i] = 0.016f + 0.05f * std::min(dose, 1.f), high[i] = 0;
    return true;
}
void Health::live(float days, float strength) {
    for (float left = days; left > 0; left -= 0.05f) {
        const float h = std::min(left, 0.05f), s = clampf(strength * (1 - 0.45f * sickness()), 0.03f, 1.2f);       // being ill makes it weaker still
        for (size_t i = 0; i < GERMS; i++) {
            const Kind& k = KINDS[i];
            float &L = load[i], &G = guard[i];
            skin[i] *= std::exp(-h * 9);
            if (L > 0) {
                // the germs multiply until there is no room left; the defences learn from what they meet and hit back
                L += h * (k.grow * L * (1 - L) - k.kill * G * (0.35f + 0.65f * s) * L);
                G += h * k.learn * std::sqrt(std::max(L, 0.f)) * (0.10f + s) * (1 - G);
                G -= h * 0.62f * (1.1f - s) * smooth(0.5f, 0.95f, L) * G;           // worn out by too many of them
                high[i] = felt(int(i)) > 0.55f ? high[i] + h : std::max(0.f, high[i] - 2 * h);
                if (felt(int(i)) > 0.2f) had |= uint8_t(1u << i);
                if (L < 0.010f && G > 0.15f) L = 0, high[i] = 0, G = std::max(G, 0.92f);
                L = clampf(L, 0, 1), G = sat(G);
            } else G = std::max(0.f, G - h * G / k.lasts);
        }
    }
}
float Health::felt(int g) const { return smooth(0.20f, 0.85f, load[size_t(g)]) * KINDS[g].harm; }
float Health::shed(int g) const { return smooth(0.06f, 0.55f, load[size_t(g)]); }
float Health::sickness() const {
    float s = 0;
    for (int g = 0; g < GERMS; g++) s = 1 - (1 - s) * (1 - felt(g));
    return s;
}
float Health::peril() const {
    float s = 0;
    for (int g = 0; g < GERMS; g++) s += felt(g) * (0.16f + 0.17f * std::min(high[size_t(g)], 6.f));
    return std::min(s, 1.4f);
}
int Health::worst() const {
    int w = -1;
    float top = 0.06f;
    for (int g = 0; g < GERMS; g++) if (felt(g) > top) top = felt(g), w = g;
    return w;
}
bool Health::any() const { for (float l : load) if (l > 0) return true; return false; }
float Health::sign(float Kind::*k) const {
    float s = 0;
    for (int g = 0; g < GERMS; g++) s = std::max(s, KINDS[g].*k * smooth(0.20f, 0.85f, load[size_t(g)]));
    return s;
}
}  // namespace plague
