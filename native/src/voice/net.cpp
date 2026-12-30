#include "voice/net.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace voice {
namespace {
typedef float V __attribute__((vector_size(64)));                             // four registers of the phone, one or two of the workshop
typedef int32_t I __attribute__((vector_size(64)));
inline V all(float x) { return V{} + x; }
inline V load(const float* p) { V v; memcpy(&v, p, 64); return v; }
inline void store(float* p, V v) { memcpy(p, &v, 64); }
inline V pick(I c, V a, V b) { return V((I(a) & c) | (I(b) & ~c)); }
inline V low(V a, V b) { return pick(a < b, a, b); }
inline V high(V a, V b) { return pick(a > b, a, b); }
// e^x within a few parts in ten million
inline V vexp(V x) {
    x = low(high(x, all(-87.f)), all(87.f));
    const V k = x * 1.44269504088896341f;
    const I n = __builtin_convertvector(k + pick(k < 0.f, all(-0.5f), all(0.5f)), I);
    const V f = __builtin_convertvector(n, V);
    const V r = (x - f * 0.693359375f) + f * 2.12194440e-4f;
    V p = r * 1.9875691500e-4f + 1.3981999507e-3f;
    p = p * r + 8.3334519073e-3f, p = p * r + 4.1665795894e-2f, p = p * r + 1.6666665459e-1f, p = p * r + 5.0000001201e-1f;
    p = p * r * r + r + 1.f;
    return p * V((n + 127) << 23);
}
inline V vgelu(V x) {                                                         // x/2 (1 + tanh(sqrt(2/pi) (x + 0.044715 x^3)))
    const V t = 0.79788456080286536f * (x + 0.044715f * x * x * x);
    return x / (1.f + vexp(-2.f * t));
}
// Six moments at once, sixteen numbers of the result at once.
template <int R>
inline void kernel(const float* const* x, const float* w, int in, const float* b, float* const* y) {
    V s[R];
    const V b0 = load(b);
    for (int r = 0; r < R; r++) s[r] = b0;
    for (int k = 0; k < in; k++) {
        const V q = load(w + 16 * k);
        for (int r = 0; r < R; r++) s[r] += q * x[r][k];
    }
    for (int r = 0; r < R; r++) store(y[r], s[r]);
}
}  // namespace

void Dense::set(const float* weight, const float* bias, int i, int o) {
    in = i, out = o;
    const int panels = (o + 15) / 16;
    w.assign(size_t(panels) * 16 * size_t(in), 0.f), b.assign(size_t(panels) * 16, 0.f);
    for (int c = 0; c < o; c++) {
        for (int k = 0; k < i; k++) w[size_t(c / 16 * 16 * i + k * 16 + c % 16)] = weight[size_t(c) * size_t(i) + size_t(k)];
        if (bias) b[size_t(c)] = bias[c];
    }
}
void Dense::run(const Grid& x, Grid& y) const {
    y.size(x.n, out);
    const int panels = (out + 15) / 16, block = 4;                            // a few panels at a time stay near the arithmetic
    for (int p0 = 0; p0 < panels; p0 += block)
        for (int r0 = 0; r0 < x.n; r0 += 6) {
            const int R = std::min(6, x.n - r0);
            const float* xs[6];
            float* ys[6];
            for (int p = p0; p < std::min(p0 + block, panels); p++) {
                for (int r = 0; r < R; r++) xs[r] = x[r0 + r], ys[r] = y[r0 + r] + 16 * p;
                const float *ww = w.data() + size_t(p) * 16 * size_t(in), *bb = b.data() + 16 * p;
                switch (R) {
                    case 6: kernel<6>(xs, ww, in, bb, ys); break;
                    case 5: kernel<5>(xs, ww, in, bb, ys); break;
                    case 4: kernel<4>(xs, ww, in, bb, ys); break;
                    case 3: kernel<3>(xs, ww, in, bb, ys); break;
                    case 2: kernel<2>(xs, ww, in, bb, ys); break;
                    default: kernel<1>(xs, ww, in, bb, ys);
                }
            }
        }
}

void Net::norm(Grid& x, const std::vector<float>& w, const std::vector<float>& b) {
    for (int r = 0; r < x.n; r++) {
        float *p = x[r], m = 0, v = 0;
        for (int c = 0; c < x.d; c++) m += p[c];
        m /= float(x.d);
        for (int c = 0; c < x.d; c++) v += (p[c] - m) * (p[c] - m);
        const float g = 1 / std::sqrt(v / float(x.d) + 1e-5f);
        for (int c = 0; c < x.d; c++) p[c] = (p[c] - m) * g * w[size_t(c)] + b[size_t(c)];
    }
}
void Net::pass(const std::vector<Layer>& ls, int voice, Grid& x) {
    for (const Layer& l : ls) {
        const int h = l.k / 2;
        a_.size(x.n, l.d);
        for (int t = 0; t < x.n; t++) {
            float* o = a_[t];
            for (int c = 0; c < l.d; c += 16) store(o + c, load(l.db.data() + c));
            for (int k = std::max(0, h - t); k < l.k && t + k - h < x.n; k++) {
                const float *w = l.dw.data() + size_t(k) * size_t(x.stride), *in = x[t + k - h];
                for (int c = 0; c < l.d; c += 16) store(o + c, load(o + c) + load(w + c) * load(in + c));
            }
        }
        norm(a_, l.scale[voice], l.shift[voice]);
        l.up.run(a_, b_);
        for (int t = 0; t < b_.n; t++) for (int c = 0; c < b_.stride; c += 16) store(b_[t] + c, vgelu(load(b_[t] + c)));
        l.down.run(b_, a_);
        for (int t = 0; t < x.n; t++) for (int c = 0; c < l.d; c += 16) store(x[t] + c, load(x[t] + c) + load(l.gain.data() + c) * load(a_[t] + c));
    }
}

// "KVOC", number of tensors, then for each: length of the name, name, number of sides, sides, place; then half precision numbers.
static float half(uint16_t h) {
    const uint32_t s = uint32_t(h & 0x8000) << 16, e = h >> 10 & 31, m = h & 1023;
    float f;
    if (e == 0) { f = float(m) * 5.9604644775390625e-8f; return s ? -f : f; }
    const uint32_t b = s | (e == 31 ? 0x7F800000u : (e + 112) << 23) | m << 13;
    memcpy(&f, &b, 4);
    return f;
}
std::vector<float> Net::get(const std::string& name) const {
    auto i = bits_.find(name);
    if (i == bits_.end()) return {};
    size_t n = 1;
    for (int s : i->second.shape) n *= size_t(s);
    std::vector<float> r((n + 15) & ~size_t(15), 0.f);
    for (size_t k = 0; k < n; k++) { uint16_t h; memcpy(&h, i->second.at + 2 * k, 2); r[k] = half(h); }
    return r;
}
bool Net::layers(const std::string& pre, std::vector<Layer>& to) {
    to.clear();
    for (int i = 0;; i++) {
        const std::string p = pre + std::to_string(i) + ".";
        auto s = bits_.find(p + "dw.weight");
        if (s == bits_.end()) return i > 0;
        Layer l;
        l.d = s->second.shape[0], l.k = s->second.shape[2];
        const size_t d = size_t(l.d), stride = (d + 15) & ~size_t(15);
        const std::vector<float> w = get(p + "dw.weight"), ada = get(p + "ada.weight");
        l.dw.assign(size_t(l.k) * stride, 0.f);
        for (size_t c = 0; c < d; c++) for (int k = 0; k < l.k; k++) l.dw[size_t(k) * stride + c] = w[c * size_t(l.k) + size_t(k)];
        l.db = get(p + "dw.bias"), l.gain = get(p + "g");
        for (size_t v = 0; v < 2; v++) {
            l.scale[v].assign(stride, 0.f), l.shift[v].assign(stride, 0.f);
            for (size_t c = 0; c < d; c++) l.scale[v][c] = 1 + ada[v * 2 * d + c], l.shift[v][c] = ada[v * 2 * d + d + c];
        }
        const int r = bits_.at(p + "a.weight").shape[0];
        l.up.set(get(p + "a.weight").data(), get(p + "a.bias").data(), l.d, r), l.down.set(get(p + "b.weight").data(), get(p + "b.bias").data(), r, l.d);
        to.push_back(std::move(l));
    }
}
bool Net::open(const uint8_t* p, size_t n) {
    vocal_.clear(), bits_.clear();
    uint32_t h[2];
    if (n < 8 || (memcpy(h, p, 8), h[0] != 0x434F564B)) return false;
    const uint8_t *q = p + 8, *end = p + n;
    auto u32 = [&] { uint32_t v = 0; if (q + 4 <= end) memcpy(&v, q, 4); q += 4; return v; };
    for (uint32_t i = 0; i < h[1]; i++) {
        const uint32_t len = u32();
        if (q + len > end) return false;
        std::string name(reinterpret_cast<const char*>(q), len);
        q += len;
        Bit b;
        size_t count = 1;
        for (uint32_t s = u32(); s > 0; s--) b.shape.push_back(int(u32())), count *= size_t(b.shape.back());
        const uint32_t at = u32();
        if (q > end || at + 2 * count > n) return false;
        b.at = p + at, bits_[name] = b;
    }
    auto dense = [&](const std::string& s, Dense& d) { auto k = bits_.find(s + ".weight"); if (k == bits_.end()) return false; const std::vector<float> b = get(s + ".bias"); d.set(get(s + ".weight").data(), b.empty() ? nullptr : b.data(), k->second.shape[1], k->second.shape[0]); return true; };
    bool ok = layers("txt.blocks.", read_) && layers("mid.blocks.", middle_);
    ph_ = get("txt.ph.weight"), tone_ = get("txt.tn.weight");
    ok = ok && dense("txt.mood", mood_) && dense("txt.mood2", mood2_);
    readN_[0] = get("txt.norm.weight"), readN_[1] = get("txt.norm.bias"), midN_[0] = get("mid.norm.weight"), midN_[1] = get("mid.norm.bias"), vocN_[0] = get("voc.norm.weight"), vocN_[1] = get("voc.norm.bias");
    const std::vector<float> skip = get("mid.skip");
    for (int v = 0; v < 2 && ok; v++) {
        const std::string s = "." + std::to_string(v);
        ok = dense("txt.m" + s, place_[v]) && dense("txt.w" + s, length_[v]) && dense("mid.ins" + s, midIn_[v]) && dense("mid.outs" + s, midOut_[v]) && dense("voc.ins" + s, vocAhead_[v]);
        if (!skip.empty()) midSkip_[v].assign(skip.begin() + v * 192, skip.begin() + (v + 1) * 192);
    }
    ok = ok && dense("voc.out", out_) && layers("voc.blocks.", vocal_);
    bits_.clear();
    if (!ok) vocal_.clear();
    return ok;
}

void Net::text(const std::vector<uint8_t>& ph, const std::vector<uint8_t>& tone, const float mood[6], int voice, Text& out) {
    const int d = read_[0].d, n = int(ph.size()) * 2 + 1;                     // 0 p 0 p 0
    Grid m, q, s, x;
    m.size(1, 6), std::copy(mood, mood + 6, m[0]);
    mood_.run(m, q);
    s.size(1, d);
    for (int c = 0; c < s.stride; c += 16) store(s[0] + c, vgelu(load(q[0] + c)));
    mood2_.run(s, m);
    x.size(n, d);
    for (int t = 0; t < n; t++) {
        const int p = t & 1 ? ph[size_t(t / 2)] : 0, o = t & 1 ? tone[size_t(t / 2)] + 6 : 0;
        for (int c = 0; c < d; c++) x[t][c] = (ph_[size_t(p * d + c)] + tone_[size_t(o * d + c)] + q[0][c]) * (1 + m[0][c]) + m[0][d + c];
        for (int c = d; c < x.stride; c++) x[t][c] = 0;
    }
    pass(read_, voice, x), norm(x, readN_[0], readN_[1]);
    place_[voice].run(x, a_), length_[voice].run(x, b_);
    out.place.size(n, 192), out.spread.size(n, 192), out.length.resize(size_t(n)), out.waver.resize(size_t(n));
    for (int t = 0; t < n; t++) std::copy(a_[t], a_[t] + 192, out.place[t]), std::copy(a_[t] + 192, a_[t] + 384, out.spread[t]), out.length[size_t(t)] = b_[t][0], out.waver[size_t(t)] = b_[t][1];
}
void Net::frames(const Grid& prior, int voice, Grid& z) {
    Grid x;
    midIn_[voice].run(prior, x);
    pass(middle_, voice, x), norm(x, midN_[0], midN_[1]);
    midOut_[voice].run(x, z);
    for (int t = 0; t < z.n; t++) for (int c = 0; c < 192; c++) z[t][c] += prior[t][c] * midSkip_[voice][size_t(c)];
}
void Net::spectrum(const Grid& z, int voice, Grid& loud, Grid& turn) {
    Grid x;
    c_.size(z.n, 192 * 7);
    for (int t = 0; t < z.n; t++) for (int k = 0; k < 7; k++) {
        const int s = t + k - 3;
        if (s >= 0 && s < z.n) std::copy(z[s], z[s] + 192, c_[t] + 192 * k);
        else std::fill(c_[t] + 192 * k, c_[t] + 192 * k + 192, 0.f);
    }
    vocAhead_[voice].run(c_, x);
    pass(vocal_, voice, x), norm(x, vocN_[0], vocN_[1]);
    out_.run(x, a_);
    loud.size(z.n, BINS), turn.size(z.n, BINS);
    for (int t = 0; t < z.n; t++) std::copy(a_[t], a_[t] + BINS, loud[t]), std::copy(a_[t] + BINS, a_[t] + 2 * BINS, turn[t]);
}

void inverse(const float* re, const float* im, float* out) {
    constexpr int N = Net::FFT / 2;                                           // a complex transform of half the length
    static const auto T = [] { struct { float c[N], s[N], C[N], S[N]; int rev[N]; } t; for (int i = 0; i < N; i++) { const double a = 2 * M_PI * i / N, b = M_PI * i / N; t.c[i] = float(std::cos(a)), t.s[i] = float(std::sin(a)), t.C[i] = float(std::cos(b)), t.S[i] = float(std::sin(b)); int r = 0; for (int k = 0; k < 10; k++) r |= (i >> k & 1) << (9 - k); t.rev[i] = r; } return t; }();
    static_assert(N == 1024);
    float x[N], y[N];
    for (int k = 0; k < N; k++) {                                             // even and odd samples folded into one complex row
        const float ar = re[k], ai = k ? im[k] : 0, br = re[N - k], bi = k ? -im[N - k] : 0;
        const float er = ar + br, ei = ai + bi, dr = ar - br, di = ai - bi, or_ = dr * T.C[k] - di * T.S[k], oi = dr * T.S[k] + di * T.C[k];
        x[T.rev[k]] = er - oi, y[T.rev[k]] = ei + or_;
    }
    for (int len = 2; len <= N; len *= 2) {
        const int h = len / 2, step = N / len;
        for (int i = 0; i < N; i += len)
            for (int k = 0; k < h; k++) {
                const float wr = T.c[k * step], wi = T.s[k * step], &br = x[i + k + h], &bi = y[i + k + h];
                const float tr = br * wr - bi * wi, ti = br * wi + bi * wr, ar = x[i + k], ai = y[i + k];
                x[i + k] = ar + tr, y[i + k] = ai + ti, x[i + k + h] = ar - tr, y[i + k + h] = ai - ti;
            }
    }
    for (int i = 0; i < N; i++) out[2 * i] = x[i] * (0.5f / N), out[2 * i + 1] = y[i] * (0.5f / N);
}
}  // namespace voice
