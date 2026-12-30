#include "sim/reason.h"

static uint32_t mix(uint32_t h) { h ^= h >> 16, h *= 0x7feb352du, h ^= h >> 15, h *= 0x846ca68bu; return h ^ (h >> 16); }

uint32_t Reason::key(const Where& w) {
    const char* p = w.file_name();
    uint32_t h = 2166136261u;
    for (const char* q = p; *q; q++) if (*q == '/') p = q + 1;
    for (; *p; p++) h = (h ^ uint8_t(*p)) * 16777619u;
    return mix(h ^ w.line() * 2654435761u ^ w.column() * 40503u);
}
void Reason::state(const float* v, int n, float now) {
    float q = 0;
    for (int i = 0; i < N; i++) s_[size_t(i)] = i < n ? v[i] : 0, q += s_[size_t(i)] * s_[size_t(i)];
    inv_ = q > 1e-4f ? 1 / std::sqrt(q) : 0, now_ = now;
}
// Every question looks at the whole of it from a side of its own: what counts for one inclination counts against another. A third of the
// answer is born with it and stays; the rest moves with what it feels.
float Reason::lean(uint32_t k) const {
    const uint32_t a = mix(k ^ seed_);
    uint64_t signs = uint64_t(mix(k)) << 32 | mix(k * 31u + 7u);
    float d = 0;
    for (int i = 0; i < N; i++) d += signs >> i & 1 ? s_[size_t(i)] : -s_[size_t(i)];
    const float born = float(a >> 8) * (1 / 16777216.f), z = 0.82f * d * inv_ + 0.57f * (born < 0.5f ? -std::sqrt(std::max(0.f, -1.2f * std::log(std::max(2 * born, 1e-3f)))) : std::sqrt(std::max(0.f, -1.2f * std::log(std::max(2 - 2 * born, 1e-3f)))));
    return 0.5f + 0.5f * std::erf(z * 0.7071f);
}
Reason::Cell& Reason::cell(uint32_t k) const {
    k |= 1;
    Cell* old = nullptr;
    for (uint32_t i = 0; i < 6; i++) {
        Cell& c = cells_[((k * 0x9E3779B1u >> 23) + i) & 511];
        if (c.k == k) return c;
        if (!c.k) { old = &c; break; }
        if (!old || c.at < old->at) old = &c;
    }
    *old = {k, 0.85f * lean(k), -1e9f, 0};                     // where it stands when it is asked for the first time: that differs from one to the other
    return *old;
}
bool Reason::builds(float x, Where w) const {
    const uint32_t k = key(w);
    Cell& c = cell(k);
    if (x <= 0) return false;
    c.v += x * (0.55f + 0.90f * lean(k)), c.at = now_;
    if (c.v < 1) return false;
    c.v = std::min(c.v - 1, 0.5f), c.n++;
    return true;
}
bool Reason::due(float p, Where w) const {
    const uint32_t k = key(w);
    Cell& c = cell(k);
    c.at = now_;
    if (p <= 0) return false;
    if (p >= 1) return true;
    c.v += p + 0.6f * std::min(p, 1 - p) * (lean(k ^ 0x55u) - 0.5f);
    if (c.v < 1) return false;
    c.v -= 1, c.n++;
    return true;
}
float Reason::fresh(uint32_t k) const {
    const Cell& c = cell(k);
    return c.n ? 1 - std::exp(-std::max(now_ - c.at, 0.f) / 25) * 1.f : 1.f;
}
void Reason::done(uint32_t k) const { Cell& c = cell(k); c.at = now_, c.n++; }
int Reason::turn(int n, Where w) const {
    const uint32_t k = key(w);
    int best = 0;
    float most = -1e9f;
    for (int i = 0; i < n; i++) {
        const uint32_t q = k ^ uint32_t(i + 1) * 0x9E3779B1u;
        if (const float x = lean(q) + 0.9f * fresh(q); x > most) most = x, best = i;
    }
    done(k ^ uint32_t(best + 1) * 0x9E3779B1u);
    return best;
}
float Reason::range(float a, float b, Where w) const {
    const uint32_t k = key(w);
    Cell& c = cell(k);
    const float x = lean(k) + 0.6180340f * float(c.n % 4096);
    c.at = now_, c.n++;
    return a + (b - a) * (x - std::floor(x));
}
float Reason::normal(Where w) const { const float x = clampf(range(0, 1, w), 0.004f, 0.996f), t = std::sqrt(-2 * std::log(std::min(x, 1 - x))); return (x < 0.5f ? -1.f : 1.f) * (t - (2.30753f + 0.27061f * t) / (1 + t * (0.99229f + 0.04481f * t))); }
vec3 Reason::dir(Where w) const {
    const uint32_t k = key(w);
    Cell& c = cell(k);
    const float n = float(c.n % 4096), u = lean(k) + 0.7548777f * n, v = lean(k ^ 0xA5A5u) + 0.5698403f * n, z = 2 * (u - std::floor(u)) - 1, t = 2 * PI * (v - std::floor(v)), r = std::sqrt(std::max(0.f, 1 - z * z));
    c.at = now_, c.n++;
    return {r * std::cos(t), z, r * std::sin(t)};
}
