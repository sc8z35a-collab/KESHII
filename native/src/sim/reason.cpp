#include "sim/reason.h"

void Reason::state(const Mood& m, float well, float now) {
    mood_ = m, well_ = well, now_ = now;
    for (Tried& t : tried_) if (t.k && now - t.at > 3) {       // how it feels now, against how it felt when it did that
        if (now - t.at < 12) learn(t.k, clampf(4 * (well - t.well), -1, 1));
        t.k = 0;
    }
}
const Reason::Cell* Reason::known(uint32_t k) const {
    k |= 1;
    for (uint32_t i = 0; i < 6; i++) if (const Cell& c = cells_[((k * 0x9E3779B1u >> 23) + i) & 511]; c.k == k) return &c;
    return nullptr;
}
Reason::Cell& Reason::cell(uint32_t k) const {
    k |= 1;
    Cell* old = nullptr;
    for (uint32_t i = 0; i < 6; i++) {
        Cell& c = cells_[((k * 0x9E3779B1u >> 23) + i) & 511];
        if (c.k == k) return c;
        if (!c.k) { old = &c; break; }
        if (!old || c.at + 200 * std::fabs(c.good) < old->at + 200 * std::fabs(old->good)) old = &c;      // what has taught it something is forgotten last
    }
    *old = {k, 0.85f * (float(mix(k * 31u ^ seed_) >> 8) * (1 / 16777216.f)), -1e9f, 0, 0};      // where it stands when it is asked for the first time: that differs from one to the other
    return *old;
}
// Born with it, evenly spread over all there are; what it has lived through moves it.
float Reason::lean(uint32_t k) const {
    const float x = float(mix(k ^ seed_) >> 8) * (1 / 16777216.f);
    const Cell* c = known(k);
    return c ? clampf(x + 0.5f * c->good, 0, 1) : x;
}
void Reason::learn(uint32_t k, float good) const { Cell& c = cell(k); c.good += 0.22f * (good - c.good); }
// Character and mood first; a habit of its own beside it; and never twice quite the same.
float Reason::bent(uint32_t k, float x) const {
    Cell& c = cell(k);
    const float s = lean(k) + 0.6180340f * float(c.n % 4096);
    c.at = now_, c.n++;
    return clampf(0.5f + 1.1f * (x - 0.5f) + 0.30f * (lean(k ^ 0x71u) - 0.5f) + 0.34f * (s - std::floor(s) - 0.5f), 0, 1);
}
float Reason::pause(float a, float b, Place w) const { return a + (b - a) * bent(w.k, 1 - mood_.pace); }
float Reason::size(float a, float b, Place w) const { return a + (b - a) * bent(w.k, mood_.force); }
bool Reason::builds(float x, Place w) const {
    Cell& c = cell(w.k);
    if (x <= 0) return false;
    c.v += x * std::max(0.25f, 1 + 0.9f * (mood_.restless - 0.5f) + 0.4f * (lean(w.k) - 0.5f)), c.at = now_;
    if (c.v < 1) return false;
    c.v = std::min(c.v - 1, 0.5f), c.n++;
    return true;
}
bool Reason::due(float p, Place w) const {
    Cell& c = cell(w.k);
    c.at = now_;
    if (p <= 0) return false;
    if (p >= 1) return true;
    c.v += p + std::min(p, 1 - p) * (0.5f * (mood_.restless - 0.5f) + 0.5f * (lean(w.k ^ 0x55u) - 0.5f));
    if (c.v < 1) return false;
    c.v -= 1, c.n++;
    return true;
}
float Reason::fresh(uint32_t k) const {
    const Cell* c = known(k);
    return c && c->n ? 1 - std::exp(-std::max(now_ - c->at, 0.f) / 25) : 1.f;
}
void Reason::done(uint32_t k) const {
    Cell& c = cell(k);
    c.at = now_, c.n++;
    Tried* t = &tried_[0];
    for (Tried& q : tried_) { if (!q.k || q.k == k) { t = &q; break; } if (q.at < t->at) t = &q; }
    *t = {k, now_, well_};
}
int Reason::turn(int n, Place w) const {
    int best = 0;
    float most = -1e9f;
    for (int i = 0; i < n; i++) {
        const uint32_t q = w.k ^ uint32_t(i + 1) * 0x9E3779B1u;
        if (const float x = lean(q) + 0.9f * fresh(q); x > most) most = x, best = i;
    }
    done(w.k ^ uint32_t(best + 1) * 0x9E3779B1u);
    return best;
}
float Reason::range(float a, float b, Place w) const {
    Cell& c = cell(w.k);
    const float x = lean(w.k) + 0.6180340f * float(c.n % 4096);
    c.at = now_, c.n++;
    return a + (b - a) * (x - std::floor(x));
}
float Reason::normal(Place w) const { const float x = clampf(range(0, 1, w), 0.004f, 0.996f), t = std::sqrt(-2 * std::log(std::min(x, 1 - x))); return (x < 0.5f ? -1.f : 1.f) * (t - (2.30753f + 0.27061f * t) / (1 + t * (0.99229f + 0.04481f * t))); }
vec3 Reason::dir(Place w) const {
    const uint32_t k = w.k;
    Cell& c = cell(k);
    const float n = float(c.n % 4096), u = lean(k) + 0.7548777f * n, v = lean(k ^ 0xA5A5u) + 0.5698403f * n, z = 2 * (u - std::floor(u)) - 1, t = 2 * PI * (v - std::floor(v)), r = std::sqrt(std::max(0.f, 1 - z * z));
    c.at = now_, c.n++;
    return {r * std::cos(t), z, r * std::sin(t)};
}
