#include "voice/speaker.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace voice {
namespace {
struct Dice {
    uint64_t s;
    explicit Dice(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x1234567) { u(); }
    uint64_t u() { uint64_t z = (s += 0x9E3779B97F4A7C15ull); z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull, z = (z ^ z >> 27) * 0x94D049BB133111EBull; return z ^ z >> 31; }
    float f() { return float(u() >> 40) * 0x1p-24f; }
    float n() {                                                                // bell curve
        const float a = std::sqrt(-2 * std::log(f() + 1e-7f)), b = 6.2831853f * f();
        return a * std::cos(b);
    }
};
float sat(float x) { return std::clamp(x, 0.f, 1.f); }
float mix(float a, float b, float t) { return a + (b - a) * t; }
Lips lipsOf(uint8_t p) {
    switch (p) {
        case 8: return A;
        case 40: return I;
        case 82: return U;
        case 26: return E;
        case 65: return O;
        case 60: case 61: case 19: case 20: case 71: case 72: return PRESSED;         // m b p
        case 34: case 97: return U;                                                   // f w
        case NN: return HUM;
        case 76: case 77: case 78: case 80: case 81: case 100: case 55: case 22: case 23: case 25: case 62: case 64: case 74: case 75: return TEETH;
        default: return p >= BANG || p == PAUSE ? REST : TEETH;
    }
}
bool sharp(uint8_t p) { return p == 76 || p == 77 || p == 80 || p == 22 || p == 100 || p == 55; }                   // s sh ts ch z j
struct Piece { uint8_t ph, tone; float longer = 1; bool breath = false, caught = false; };
}  // namespace

bool Speaker::open(const uint8_t* w, size_t nw, const uint8_t* n, size_t nn) { return reader_.open(w, nw) && net_.open(n, nn); }

float natural(const Spoken& s, float pace) {
    float t = 0.22f;
    for (uint8_t p : s.ph) t += p == PAUSE ? 0.f : p == LITTLE ? 0.095f : p == NN ? 0.085f : vowel(p) ? 0.082f : p == COMMA ? 0.24f : p >= BANG ? 0.17f : 0.045f;
    return t / pace;
}

std::shared_ptr<Voiced> Speaker::speak(const Line& l) {
    const auto began = std::chrono::steady_clock::now();
    Spoken sp;
    if (!ready() || !reader_.read(l.text, sp)) return nullptr;
    const State& b = l.state;
    const Manner& m = l.manner;
    Dice dice(l.seed);

    // ---- what the body does to the words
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
    const float air = std::max(b.gasp, 0.7f * b.sob);
    if (air > 0.15f) {                                                               // no breath for a whole sentence: it stops for air where it should not
        std::vector<Piece> to;
        float left = mix(26, 7, air) * mix(0.7f, 1.3f, dice.f());
        for (size_t i = 0; i < ps.size(); i++) {
            to.push_back(ps[i]);
            if (mark(ps[i].ph)) { if (i > 0 && i + 1 < ps.size() && left < 14) to.back().breath = true, to.back().longer = 1.5f; left = mix(26, 7, air) * mix(0.7f, 1.3f, dice.f()); continue; }
            left -= 0.5f;
            const bool ends = vowel(ps[i].ph) || ps[i].ph == NN;
            if (left < 0 && ends && i + 3 < ps.size() && !mark(ps[i + 1].ph) && ps[i + 1].ph != NN && ps[i + 1].ph != LITTLE && !vowel(ps[i + 1].ph))
                to.push_back({COMMA, 0, 1.2f, true}), left = mix(26, 7, air) * mix(0.7f, 1.3f, dice.f());
        }
        ps = std::move(to);
    }
    if (b.sob > 0.2f) for (Piece& p : ps) if (vowel(p.ph) && dice.f() < 0.22f * b.sob) p.caught = true, p.longer = 1.25f;
    // the last sound: drawn out, or bitten off
    for (size_t i = ps.size(); i-- > 0;) if (vowel(ps[i].ph) || ps[i].ph == NN) { ps[i].longer *= (1 + 0.9f * m.drawl + 0.5f * b.drowsy) * (1 - 0.3f * m.clip); break; }

    std::vector<uint8_t> ph, tone;
    for (const Piece& p : ps) ph.push_back(p.ph), tone.push_back(p.tone);
    Net::Text tx;
    net_.text(ph, tone, b.mood, m.voice & 1, tx);

    // ---- how long every symbol lasts
    const int n = int(tx.length.size());
    std::vector<float> w(static_cast<size_t>(n));
    const float pace = m.pace * (1 - 0.22f * b.drowsy) * (1 + 0.10f * b.gasp);
    float all = 0, loose = 0;
    for (int i = 0; i < n; i++) {
        const Piece& p = ps[size_t(std::min(i / 2, int(ps.size()) - 1))];
        const bool own = i & 1;
        float x = std::exp(std::min(tx.length[size_t(i)] + 0.8f * dice.n() * std::exp(std::clamp(tx.waver[size_t(i)], -4.f, 0.5f)), 4.f)) / pace;
        if (own) x *= p.longer * (p.ph == COMMA || p.ph == STOP ? m.pauses : 1);
        w[size_t(i)] = std::max(x + 0.5f, 1.f), all += w[size_t(i)];                 // the teacher rounds up
        if (own && !mark(p.ph)) loose += w[size_t(i)];
    }
    const float frames = l.sec > 0 ? l.sec * Net::RATE / Net::HOP : 0;
    const float fit = frames > 0 ? std::clamp(frames / all, 0.78f, 1.3f) : 1;
    std::vector<int> from(size_t(n) + 1);
    float at = 0;
    for (int i = 0; i < n; i++) from[size_t(i)] = int(at + 0.5f), at += w[size_t(i)] * fit, from[size_t(i) + 1] = std::max(int(at + 0.5f), from[size_t(i)] + (i & 1));
    for (int i = 1; i <= n; i++) from[size_t(i)] = std::max(from[size_t(i)], from[size_t(i) - 1]);
    const int F = from[size_t(n)];
    if (F < 4 || F > 3000) return nullptr;

    // ---- the frames of the sound
    Grid prior, z, loud, turn;
    prior.size(F, 192);
    const float vary = 0.62f - 0.18f * m.even;
    for (int i = 0; i < n; i++)
        for (int f = from[size_t(i)]; f < from[size_t(i) + 1]; f++)
            for (int c = 0; c < 192; c++) prior[f][c] = tx.place[i][c] + dice.n() * std::exp(std::clamp(tx.spread[i][c], -8.f, 3.f)) * vary;
    net_.frames(prior, m.voice & 1, z), net_.spectrum(z, m.voice & 1, loud, turn);

    // ---- what the throat does to the spectrum
    constexpr int B = Net::BINS;
    const auto bin = [](float hz) { return int(hz * Net::FFT / Net::RATE + 0.5f); };
    std::vector<uint8_t> who(static_cast<size_t>(F));
    for (int i = 0; i < n; i++) for (int f = from[size_t(i)]; f < from[size_t(i) + 1]; f++) who[size_t(f)] = ps[size_t(std::min(i / 2, int(ps.size()) - 1))].ph;
    const float whisper = sat(b.whisper), breathy = sat(m.breathy + 0.45f * b.gasp + 0.25f * b.sob + 0.25f * b.drowsy);
    std::vector<float> tilt(B);
    for (int k = 0; k < B; k++) {
        const float hz = float(k) * Net::RATE / Net::FFT, oct = std::log2(std::max(hz, 60.f) / 1000);
        tilt[size_t(k)] = -0.14f * oct * (m.dark + 1.5f * b.muffled) - 1.5f * b.muffled * sat((hz - 1500) / 2500) - 0.9f * m.nasal * std::exp(-std::pow((hz - 850) / 260, 2.f)) + 0.6f * m.nasal * std::exp(-std::pow((hz - 280) / 120, 2.f)) + 0.12f * b.strain * std::exp(-std::pow((hz - 3000) / 900, 2.f)) * 5;
    }
    std::vector<float> wave(size_t(F - 1) * Net::HOP + Net::FFT, 0.f), window(Net::FFT), sum(wave.size(), 0.f);
    for (int i = 0; i < Net::FFT; i++) window[size_t(i)] = 0.5f - 0.5f * std::cos(6.2831853f * float(i) / Net::FFT);
    float re[B], im[B], soft[B], s[Net::FFT];
    for (int f = 0; f < F; f++) {
        float *a = loud[f], *q = turn[f];
        const float hiss = sharp(who[size_t(f)]) ? 0.8f * m.hiss : 0;
        for (int k = 0; k < B; k++) a[k] = std::min(a[k], 5.5f) + tilt[size_t(k)] + (k > 190 ? hiss : 0);
        if (whisper > 0 || breathy > 0.02f) {
            // the shape of the mouth without the string in it: loudness averaged over a stretch wider than the distance of two overtones
            const int r = bin(170);
            float acc = 0;
            for (int k = 0; k < r; k++) acc += std::exp(a[k]);
            for (int k = 0; k < B; k++) {
                if (k + r < B) acc += std::exp(a[k + r]);
                if (k - r - 1 >= 0) acc -= std::exp(a[k - r - 1]);
                soft[k] = std::max(acc, 0.f) / float(std::min(k + r, B - 1) - std::max(k - r, 0) + 1);
            }
        }
        for (int k = 0; k < B; k++) {
            float g = std::exp(a[k]), x = g * std::cos(q[k]), y = g * std::sin(q[k]);
            if (whisper > 0 || breathy > 0.02f) {
                const float hz = float(k) * Net::RATE / Net::FFT, high = sat((hz - 300) / 1700), air_ = soft[k] * (whisper * high * 0.85f + breathy * 0.42f * high * high), t = 6.2831853f * dice.f(), keep = 1 - whisper * mix(1, 0.75f, sat((hz - 4500) / 3000));
                x = x * keep + air_ * std::cos(t), y = y * keep + air_ * std::sin(t);
            }
            re[k] = x, im[k] = y;
        }
        im[0] = im[B - 1] = 0;
        inverse(re, im, s);
        float *o = wave.data() + size_t(f) * Net::HOP, *e = sum.data() + size_t(f) * Net::HOP;
        for (int i = 0; i < Net::FFT; i++) o[i] += s[i] * window[size_t(i)], e[i] += window[size_t(i)] * window[size_t(i)];
    }
    constexpr int PAD = (Net::FFT - Net::HOP) / 2;
    const int N = int(wave.size()) - 2 * PAD;
    std::vector<float> y(static_cast<size_t>(N));
    for (int i = 0; i < N; i++) y[size_t(i)] = wave[size_t(i + PAD)] / std::max(sum[size_t(i + PAD)], 1e-3f);

    // ---- what the chest does to it
    double e2 = 0;
    int heard = 0;
    for (float v : y) if (std::fabs(v) > 0.01f) e2 += double(v) * double(v), heard++;
    const float level = heard ? float(std::sqrt(e2 / heard)) : 0.05f;
    for (int i = 0; i < int(ps.size()); i++) {
        const int f0 = from[size_t(std::min(2 * i + 1, n))], f1 = from[size_t(std::min(2 * i + 2, n))], i0 = f0 * Net::HOP, i1 = std::min(f1 * Net::HOP, N);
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
                y[size_t(k)] += l2 * env * level * (1.1f + 0.9f * air);
            }
        }
    }
    if (m.creak > 0.05f || b.drowsy > 0.2f) {                                        // the end of a sentence rattles
        const float c = sat(m.creak + 0.6f * b.drowsy);
        const int from_ = N - int(0.35f * Net::RATE);
        float phase = 0;
        for (int k = std::max(from_, 0); k < N; k++) { const float t = sat(float(k - from_) / (0.2f * Net::RATE)); phase += mix(62, 38, t) / Net::RATE; phase -= std::floor(phase); y[size_t(k)] *= 1 - 0.75f * c * t * (1 - std::exp(-5 * phase)) ; }
    }
    // a shaking throat: pitch and loudness waver together, never quite evenly
    const float shake = sat(b.tremble + 0.5f * b.sob), rough = sat(b.hoarse + 0.35f * b.strain);
    if (shake > 0.03f) {
        std::vector<float> o(y.size());
        double src = 0, turn_ = dice.f(), rate = 6;
        size_t k = 0;
        for (; k < o.size() && src + 2 < double(N); k++) {
            if (k % 1024 == 0) rate = 5.2 + 2.6 * dice.f() + 2 * b.gasp;
            turn_ += rate / Net::RATE;
            const float v = float(std::sin(6.2831853 * turn_));
            const int i0 = int(src);
            const float t = float(src - i0);
            o[k] = mix(y[size_t(i0)], y[size_t(i0 + 1)], t) * (1 - 0.30f * shake * (0.5f + 0.5f * v));
            src += 1 + 0.030 * double(shake * v);
        }
        o.resize(k), y = std::move(o);
    }
    if (rough > 0.03f) {                                                             // a raw throat: the wave breaks at its tips and every other beat is weaker
        float env = 0, low = 0;
        for (float& v : y) {
            env = std::max(std::fabs(v), env * 0.9993f), low += (std::fabs(v) - low) * 0.02f;
            const float d = v / std::max(env, 1e-3f), broken = std::tanh(d * (1 + 3 * rough)) * env * 0.8f + (dice.f() * 2 - 1) * low * 0.55f * rough;
            v = mix(v, broken, 0.75f * rough);
        }
    }

    // ---- as loud as all the others; how loud it is meant is the game's business
    auto r = std::make_shared<Voiced>();
    float peak = 1e-4f;
    e2 = 0, heard = 0;
    for (float v : y) if (std::fabs(v) > 0.012f) e2 += double(v) * double(v), heard++;
    const float gain = 0.10f / std::max(heard ? float(std::sqrt(e2 / heard)) : 0.1f, 0.01f);
    r->s.resize(y.size());
    const int fade = std::min(int(y.size()) / 4, 260);
    for (size_t k = 0; k < y.size(); k++) {
        float v = std::tanh(y[k] * gain * 1.1f) / 1.1f;
        v *= std::min({1.f, float(k) / float(fade), float(y.size() - 1 - k) / float(3 * fade)});
        r->s[k] = int16_t(std::clamp(v, -0.99f, 0.99f) * 32767), peak = std::max(peak, std::fabs(v));
    }
    for (int i = 0; i < int(ps.size()); i++) {
        const Lips lp = ps[size_t(i)].breath ? E : lipsOf(ps[size_t(i)].ph);
        const float t = float(from[size_t(std::min(2 * i, n))]) * Net::HOP / Net::RATE;
        if (ps[size_t(i)].ph == LITTLE && !r->lips.empty()) continue;                // the mouth waits as it was
        if (r->lips.empty() || r->lips.back().lips != lp) r->lips.push_back({t, lp});
    }
    for (int i = 1; i + 1 < int(ps.size()); i++) if (vowel(ps[size_t(i)].ph) && ps[size_t(i)].tone && !mark(ps[size_t(i) + 1].ph)) {       // where the voice falls
        int j = i + 1;
        while (j < int(ps.size()) && !mark(ps[size_t(j)].ph) && !vowel(ps[size_t(j)].ph) && ps[size_t(j)].ph != NN) j++;
        if (j < int(ps.size()) && !mark(ps[size_t(j)].ph) && !ps[size_t(j)].tone) r->beats.push_back(float(from[size_t(std::min(2 * i, n))]) * Net::HOP / Net::RATE);
    }
    r->sec = float(y.size()) / Net::RATE;
    r->spent = std::chrono::duration<float>(std::chrono::steady_clock::now() - began).count();
    return r;
}
}  // namespace voice
