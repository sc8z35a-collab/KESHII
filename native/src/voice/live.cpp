#include "voice/live.h"

#include <algorithm>
#include <cmath>

namespace voice {
namespace {
struct Dice {
    uint64_t s;
    explicit Dice(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567) { u(); }
    uint64_t u() { uint64_t z = (s += 0x9E3779B97F4A7C15ull); z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull, z = (z ^ z >> 27) * 0x94D049BB133111EBull; return z ^ z >> 31; }
    float f() { return float(u() >> 40) * 0x1p-24f; }
    float n() { const float a = std::sqrt(-2 * std::log(f() + 1e-7f)), b = 6.2831853f * f(); return a * std::cos(b); }      // bell curve
};
float sat(float x) { return std::clamp(x, 0.f, 1.f); }
float mix(float a, float b, float t) { return a + (b - a) * t; }
struct Piece { uint8_t ph, tone; float longer = 1; bool breath = false, caught = false; };
// What the body does to the words before they are said.
std::vector<Piece> shaken(const Spoken& sp, const State& b, Dice& dice) {
    std::vector<Piece> ps;
    for (size_t i = 0; i < sp.ph.size(); i++) ps.push_back({sp.ph[i], sp.tone[i]});
    if (b.stammer > 0.05f || b.sob > 0.35f) {                                        // "w-why": the beginning of a word comes twice
        std::vector<Piece> to;
        bool start = true;
        for (size_t i = 0; i < ps.size(); i++) {
            const Piece p = ps[i];
            if (start && !mark(p.ph) && dice.f() < 0.55f * b.stammer + 0.18f * b.sob) {
                size_t e = i;
                while (e < ps.size() && !vowel(ps[e].ph) && !mark(ps[e].ph) && ps[e].ph != NN && e < i + 2) e++;
                if (e < ps.size() && vowel(ps[e].ph))
                    for (int n = b.stammer > 0.6f && dice.f() < 0.4f ? 2 : 1; n > 0; n--) {
                        for (size_t k = i; k <= e; k++) to.push_back({ps[k].ph, ps[k].tone, 0.8f});
                        to.push_back({LITTLE, 0, 0.9f});
                    }
            }
            to.push_back(p), start = mark(p.ph);
        }
        ps = std::move(to);
    }
    if (const float air = std::max(b.gasp, 0.7f * b.sob); air > 0.15f) {             // no breath for a whole sentence: it stops for air where it should not
        std::vector<Piece> to;
        const auto lungs = [&] { return mix(26, 7, air) * mix(0.7f, 1.3f, dice.f()); };
        float left = lungs();
        for (size_t i = 0; i < ps.size(); i++) {
            to.push_back(ps[i]);
            if (mark(ps[i].ph)) { if (i > 0 && i + 1 < ps.size() && left < 14) to.back().breath = true, to.back().longer = 1.5f; left = lungs(); continue; }
            left -= 0.5f;
            if (left < 0 && (vowel(ps[i].ph) || ps[i].ph == NN) && i + 3 < ps.size() && !mark(ps[i + 1].ph) && ps[i + 1].ph != NN && ps[i + 1].ph != LITTLE && !vowel(ps[i + 1].ph)) to.push_back({COMMA, 0, 1.2f, true}), left = lungs();
        }
        ps = std::move(to);
    }
    if (b.sob > 0.2f) for (Piece& p : ps) if (vowel(p.ph) && dice.f() < 0.22f * b.sob) p.caught = true, p.longer = 1.25f;
    for (size_t i = ps.size(); i-- > 0;) if (vowel(ps[i].ph) || ps[i].ph == NN) { ps[i].longer *= 1 + 0.5f * b.drowsy; break; }
    return ps;
}
}  // namespace

bool Live::speak(Reader& reader, const Line& l, std::vector<int16_t>& out, Mime& mime) {
    Spoken sp;
    if (!ready() || !reader.ready() || !reader.read(l.text, sp)) return false;
    const State& b = l.state;
    Dice dice(l.seed);
    const std::vector<Piece> ps = shaken(sp, b, dice);
    std::vector<uint8_t> ph, tone;
    for (const Piece& p : ps) ph.push_back(p.ph), tone.push_back(p.tone);
    Throat::Text tx;
    throat_.text(ph, tone, b.mood, tx);

    // ---- how long every symbol lasts
    const int n = tx.n;
    const auto piece = [&](int i) { return ps[size_t(std::min(i / 2, int(ps.size()) - 1))]; };
    std::vector<int> from(size_t(n) + 1);
    const float pace = (1 - 0.22f * b.drowsy) * (1 + 0.10f * b.gasp);
    float at = 0;
    for (int i = 0; i < n; i++) {
        float x = std::exp(std::min(tx.length[size_t(i)] + 0.8f * dice.n() * std::exp(std::clamp(tx.waver[size_t(i)], -4.f, 0.5f)), 4.f)) / pace;
        if (i & 1) x *= piece(i).longer;
        from[size_t(i)] = std::max(int(at + 0.5f), i ? from[size_t(i) - 1] : 0), at += std::max(x + 0.5f, 1.f), from[size_t(i) + 1] = std::max(int(at + 0.5f), from[size_t(i)] + (i & 1));
    }
    const int F = from[size_t(n)];
    if (F < 4 || F > 1400) return false;
    std::vector<float> z(size_t(F) * Throat::D), y;
    for (int i = 0; i < n; i++) for (int f = from[size_t(i)]; f < from[size_t(i) + 1]; f++) for (int c = 0; c < Throat::D; c++)
        z[size_t(f * Throat::D + c)] = tx.place[size_t(i * Throat::D + c)] + dice.n() * std::exp(std::clamp(tx.spread[size_t(i * Throat::D + c)], -8.f, 3.f)) * 0.6f;
    throat_.sound(z, F, y);
    const int N = int(y.size());

    // ---- what the chest does to it
    const auto loudness = [&] { double e = 0; int k = 0; for (float v : y) if (std::fabs(v) > 0.01f) e += double(v) * double(v), k++; return k ? float(std::sqrt(e / k)) : 0.05f; };
    const float level = loudness(), air = std::max(b.gasp, 0.7f * b.sob);
    for (int i = 0; i < int(ps.size()); i++) {
        const int i0 = from[size_t(std::min(2 * i + 1, n))] * Throat::HOP, i1 = std::min(from[size_t(std::min(2 * i + 2, n))] * Throat::HOP, N);
        const Piece& p = ps[size_t(i)];
        if (p.caught) for (int k = i0; k < i1; k++) {                                // a sob closes the throat for a moment in the middle of a vowel
            const float t = float(k - i0) / float(std::max(i1 - i0, 1));
            y[size_t(k)] *= 1 - 0.85f * std::exp(-std::pow((t - 0.45f) / 0.13f, 2.f));
        }
        if (p.breath && i1 - i0 > 3000) {                                            // the breath itself: air through an open mouth, inwards
            float l1 = 0, l2 = 0, h1 = 0;
            for (int k = i0; k < i1; k++) {
                const float t = float(k - i0) / float(i1 - i0), env = std::pow(std::sin(3.14159f * std::pow(t, 0.75f)), 2.f), noise = dice.f() * 2 - 1;
                l1 += (noise - l1) * 0.42f, h1 += (l1 - h1) * 0.13f, l2 += (l1 - h1 - l2) * mix(0.35f, 0.6f, t);
                y[size_t(k)] += l2 * env * level * (0.8f + 0.7f * air);
            }
        }
    }
    if (const float shake = sat(b.tremble + 0.5f * b.sob); shake > 0.03f) {          // a shaking throat: pitch and loudness waver together, never quite evenly
        std::vector<float> o(y.size());
        double src = 0, turn = dice.f(), rate = 6;
        size_t k = 0;
        for (; k < o.size() && src + 2 < double(N); k++) {
            if (k % 1024 == 0) rate = 5.2 + 2.6 * dice.f() + 2 * b.gasp;
            turn += rate / Throat::RATE;
            const float v = float(std::sin(6.2831853 * turn));
            const int i0 = int(src);
            o[k] = mix(y[size_t(i0)], y[size_t(i0 + 1)], float(src - i0)) * (1 - 0.26f * shake * (0.5f + 0.5f * v)), src += 1 + 0.024 * double(shake * v);
        }
        o.resize(k), y = std::move(o);
    }
    // ---- as loud as the recordings; how loud it is meant is the game's business
    const float gain = 0.085f / std::max(loudness(), 0.01f) * (1 - 0.45f * b.whisper);
    const int fade = std::min(int(y.size()) / 4, 260);
    const size_t was = out.size();
    out.resize(was + y.size());
    for (size_t k = 0; k < y.size(); k++) out[was + k] = int16_t(std::clamp(std::tanh(y[k] * gain * 1.1f) / 1.1f * std::min({1.f, float(k) / float(fade), float(y.size() - 1 - k) / float(3 * fade)}), -0.99f, 0.99f) * 32767);
    const float t0 = float(was) / Throat::RATE, hop = float(Throat::HOP) / Throat::RATE;
    for (int i = 0; i < int(ps.size()); i++) {
        if (ps[size_t(i)].ph == LITTLE && !mime.lips.empty()) continue;              // the mouth waits as it was
        if (const Lips lp = ps[size_t(i)].breath ? E : lipsOf(ps[size_t(i)].ph); mime.lips.empty() || mime.lips.back().lips != lp) mime.lips.push_back({t0 + float(from[size_t(std::min(2 * i, n))]) * hop, lp});
    }
    mime.lips.push_back({t0 + float(F) * hop, REST});
    for (int i = 1; i + 1 < int(ps.size()); i++) if (vowel(ps[size_t(i)].ph) && ps[size_t(i)].tone && !mark(ps[size_t(i) + 1].ph)) {       // where the voice falls
        int j = i + 1;
        while (j < int(ps.size()) && !mark(ps[size_t(j)].ph) && !vowel(ps[size_t(j)].ph) && ps[size_t(j)].ph != NN) j++;
        if (j < int(ps.size()) && !mark(ps[size_t(j)].ph) && !ps[size_t(j)].tone) mime.beats.push_back(t0 + float(from[size_t(std::min(2 * i, n))]) * hop);
    }
    return true;
}
}  // namespace voice
