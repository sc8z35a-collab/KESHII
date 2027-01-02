#include "voice/throat.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#if defined(__ANDROID__)
#include <sys/resource.h>
#endif

#pragma clang fp contract(fast)
namespace voice {
namespace {
constexpr int L = 16;                                                        // numbers in one go
#if defined(__aarch64__) && defined(__ARM_FEATURE_FP16_VECTOR_ARITHMETIC)
constexpr int ROWS = 12;                                                     // moments in one go: as many as there are registers for
#else
constexpr int ROWS = 6;
#endif
typedef Num V __attribute__((vector_size(L * sizeof(Num))));
inline V load(const Num* p) { V v; memcpy(&v, p, sizeof v); return v; }
inline void store(Num* p, V v) { memcpy(p, &v, sizeof v); }
// R moments at once, sixteen numbers of the result; x: for every tap the row that each of the moments looks at
template <int R>
void kernel(const Num* const* x, int taps, const Num* w, int in, const Num* b, Num* const* y) {
    V s[R];
    const V b0 = load(b);
    for (int r = 0; r < R; r++) s[r] = b0;
    for (int k = 0; k < taps; k++) {
        const Num* const* q = x + k * R;
        const Num* p[R];
        for (int r = 0; r < R; r++) p[r] = q[r];
        for (int c = 0; c < in; c++, w += L) {
            const V v = load(w);
#pragma clang loop unroll(full)
            for (int r = 0; r < R; r++) s[r] += v * p[r][c];
        }
    }
    for (int r = 0; r < R; r++) store(y[r], s[r]);
}
using Kernel = void (*)(const Num* const*, int, const Num*, int, const Num*, Num* const*);
constexpr Kernel KERNEL[] = {nullptr, kernel<1>, kernel<2>, kernel<3>, kernel<4>, kernel<5>, kernel<6>,
#if defined(__aarch64__) && defined(__ARM_FEATURE_FP16_VECTOR_ARITHMETIC)
                             kernel<7>, kernel<8>, kernel<9>, kernel<10>, kernel<11>, kernel<12>,
#endif
};
const Num* nothing() { alignas(64) static const Num none[1024] = {}; return none; }
void leak(Crew& c, const Mat& x, Mat& y, float by) {
    y.size(x.n, x.d);
    c.each(x.n, 4096 / std::max(1, x.stride / 16), [&](int a, int e) { for (int t = a; t < e; t++) { const Num* p = x[t]; Num* q = y[t]; for (int i = 0; i < x.stride; i++) q[i] = p[i] < 0 ? Num(p[i] * Num(by)) : p[i]; } });
}
float gelu(float x) { return 0.5f * x * (1 + std::tanh(0.79788456080286536f * (x + 0.044715f * x * x * x))); }
}  // namespace

Crew::Crew(int hands) { for (int i = 1; i < hands; i++) t_.emplace_back([this] { work(); }); }
Crew::~Crew() {
    { std::lock_guard<std::mutex> g(m_); stop_ = true; }
    go_.notify_all();
    for (auto& t : t_) t.join();
}
void Crew::each(int n, int grain, const std::function<void(int, int)>& f) {
    grain = std::max(grain, (n + 23) / 24);
    if (t_.empty() || n <= grain) { f(0, n); return; }
    std::unique_lock<std::mutex> g(m_);
    f_ = &f, n_ = n, grain_ = grain, next_ = 0, turn_++;
    go_.notify_all();
    while (next_ < n_) { const int a = next_, e = std::min(a + grain_, n_); next_ = e, busy_++, g.unlock(), f(a, e), g.lock(), busy_--; }
    done_.wait(g, [&] { return busy_ == 0; });
    f_ = nullptr;
}
void Crew::work() {
#if defined(__ANDROID__)
    setpriority(PRIO_PROCESS, 0, 4);                                         // the picture comes first
#endif
    std::unique_lock<std::mutex> g(m_);
    uint64_t seen = 0;
    for (;;) {
        go_.wait(g, [&] { return stop_ || (turn_ != seen && f_); });
        if (stop_) return;
        seen = turn_;
        while (f_ && next_ < n_) {
            const int a = next_, e = std::min(a + grain_, n_);
            const auto* f = f_;
            next_ = e, busy_++, g.unlock(), (*f)(a, e), g.lock();
            if (!--busy_ && next_ >= n_) done_.notify_one();
        }
    }
}
void Tape::grow(int rows) {
    const size_t need = size_t(off_ + end - from + rows) * size_t(stride);
    if (need > v.size()) {
        if (off_) std::copy(v.begin() + long(off_) * stride, v.begin() + long(off_ + end - from) * stride, v.begin()), off_ = 0;
        if (const size_t n = size_t(end - from + rows) * size_t(stride); n > v.size()) v.resize(n * 3 / 2);
    }
    end += rows;
}
// The moments a..e of x (with `up`: what each of them becomes); x(t): that row, or nothing but noughts; y: where the first one goes
template <class R_>
void Conv::rows(Crew& c, const R_& x, Num* y, int stride, int from_, int to_) const {
    const int panels = (out + L - 1) / L;
    if (!up) {
        const int half = k / 2;
        c.each(to_ - from_, 24, [&](int a, int e) {
            const Num* rows[64 * ROWS];
            Num* to[ROWS];
            for (int t = a; t < e; t += ROWS) {
                const int R = std::min(ROWS, e - t);
                for (int i = 0; i < k; i++) for (int r = 0; r < R; r++) rows[i * R + r] = x(from_ + t + r + (i - half) * dil);
                for (int p = 0; p < panels; p++) {
                    for (int r = 0; r < R; r++) to[r] = y + size_t(t + r) * size_t(stride) + p * L;
                    KERNEL[R](rows, k, w.data() + size_t(p) * size_t(k * in) * L, in, b.data() + p * L, to);
                }
            }
        });
        return;
    }
    // what a moment gives is spread over `k` of the new ones: seen from the new ones, each looks at k / up old ones, which ones depends on its phase
    const int taps = k / up, pad = (k - up) / 2;
    c.each(to_ - from_, 8, [&](int a, int e) {
        const Num* rows[16 * ROWS];
        Num* to[ROWS];
        for (int ph = 0; ph < up; ph++) for (int t = a; t < e; t += ROWS) {
            const int R = std::min(ROWS, e - t), from = (ph + pad) / up, j = (ph + pad) % up;      // the new moment t * up + ph
            for (int m = 0; m < taps; m++) for (int r = 0; r < R; r++) rows[m * R + r] = x(from_ + t + r + from - m);
            for (int p = 0; p < panels; p++) {
                for (int r = 0; r < R; r++) to[r] = y + size_t((t + r) * up + ph) * size_t(stride) + p * L;
                KERNEL[R](rows, taps, w.data() + (size_t(p) * size_t(up) + size_t(j)) * size_t(taps * in) * L, in, b.data() + p * L, to);
            }
        }
    });
}
void Conv::run(Crew& c, const Mat& x, Mat& y) const {
    const Num* none = nothing();
    y.size(x.n * std::max(up, 1), out);
    rows(c, [&](int t) { return t >= 0 && t < x.n ? x[t] : none; }, y[0], y.stride, 0, x.n);
}
void Conv::more(Crew& c, const Tape& x, Tape& y, bool last) const {
    const Num* none = nothing();
    const int m = std::max(up, 1), a = y.end / m, e = last ? x.end : x.end - ahead();
    if (e <= a) return;
    y.grow((e - a) * m);
    rows(c, [&](int t) { return t >= 0 && t < x.end ? x.row(t) : none; }, y.row(a * m), y.stride, a, e);
}

// "KVOC", number of tensors, then for each: length of the name, name, number of sides, sides, place; then half precision numbers. name#8: bytes, name#s the scale of every row.
static float half(uint16_t h) {
    const uint32_t s = uint32_t(h & 0x8000) << 16, e = h >> 10 & 31, m = h & 1023;
    float f;
    if (e == 0) { f = float(m) * 5.9604644775390625e-8f; return s ? -f : f; }
    const uint32_t b = s | (e == 31 ? 0x7F800000u : (e + 112) << 23) | m << 13;
    memcpy(&f, &b, 4);
    return f;
}
std::vector<float> Throat::get(const std::string& name) const {
    auto i = bits_.find(name);
    const bool small = i == bits_.end();
    if (small && (i = bits_.find(name + "#8")) == bits_.end()) return {};
    size_t n = 1;
    for (int s : i->second.shape) n *= size_t(s);
    std::vector<float> r(n);
    if (!small) { for (size_t k = 0; k < n; k++) { uint16_t h; memcpy(&h, i->second.at + 2 * k, 2); r[k] = half(h); } return r; }
    const uint8_t* s = bits_.at(name + "#s").at;
    const size_t rows = size_t(i->second.shape[0]), one = n / rows;
    for (size_t a = 0; a < rows; a++) { float g; memcpy(&g, s + 4 * a, 4); for (size_t k = 0; k < one; k++) r[a * one + k] = g * float(int8_t(i->second.at[a * one + k])); }
    return r;
}
bool Throat::conv(const std::string& name, Conv& c, int dil, int up) {
    auto i = bits_.find(name + ".weight");
    if (i == bits_.end() && (i = bits_.find(name + ".weight#8")) == bits_.end()) return false;
    const std::vector<int>& s = i->second.shape;
    const std::vector<float> w = get(name + ".weight"), b = get(name + ".bias");
    c.k = s.size() > 2 ? s[2] : 1, c.dil = dil, c.up = up, c.out = up ? s[1] : s[0], c.in = up ? s[0] : s[1];
    const int panels = (c.out + L - 1) / L;
    c.b.assign(size_t(panels) * L, Num(0)), c.w.assign(size_t(panels) * L * size_t(c.in * c.k), Num(0));
    for (size_t k = 0; k < b.size(); k++) c.b[k] = Num(b[k]);
    for (int o = 0; o < c.out; o++) for (int q = 0; q < c.in; q++) for (int k = 0; k < c.k; k++) {
        const size_t row = up ? size_t(k % up * (c.k / up) + k / up) : size_t(k);
        const float v = up ? w[(size_t(q) * size_t(c.out) + size_t(o)) * size_t(c.k) + size_t(k)] : w[(size_t(o) * size_t(c.in) + size_t(q)) * size_t(c.k) + size_t(k)];
        c.w[((size_t(o / L) * size_t(c.k) + row) * size_t(c.in) + size_t(q)) * L + size_t(o % L)] = Num(v);
    }
    return true;
}
bool Throat::norm(const std::string& name, Norm& n) { n.g = get(name + ".gamma"), n.b = get(name + ".beta"); return !n.g.empty(); }
bool Throat::open(const uint8_t* p, size_t n, int hands) {
    ready_ = false, bits_.clear();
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
        if (q > end || at + count > n) return false;
        b.at = p + at, bits_[name] = b;
    }
    crew_ = std::make_unique<Crew>(hands);
    const std::vector<float> who = get("emb_g.weight");
    bool ok = !who.empty();
    for (int f = 0; f < 4 && ok; f++) {
        Turn& t = turn_[f];
        const std::string a = "flow.flows." + std::to_string(f * 2) + ".", e = a + "enc.";
        ok = conv(a + "pre", t.pre) && conv(a + "post", t.post);
        const std::vector<float> w = get(e + "spk_emb_linear.weight"), b = get(e + "spk_emb_linear.bias");
        t.who.assign(D, 0);
        for (size_t o = 0; ok && o < D; o++) { t.who[o] = b[o]; for (size_t k = 0; k < who.size(); k++) t.who[o] += w[o * who.size() + k] * who[k]; }
        t.look.clear();
        for (int i = 0; ok; i++) {
            const std::string j = std::to_string(i);
            Look l;
            if (!conv(e + "attn_layers." + j + ".conv_q", l.q)) break;
            ok = conv(e + "attn_layers." + j + ".conv_k", l.k) && conv(e + "attn_layers." + j + ".conv_v", l.v) && conv(e + "attn_layers." + j + ".conv_o", l.o) && conv(e + "ffn_layers." + j + ".conv_1", l.f1) && conv(e + "ffn_layers." + j + ".conv_2", l.f2) &&
                 norm(e + "norm_layers_1." + j, l.n1) && norm(e + "norm_layers_2." + j, l.n2);
            l.rk = get(e + "attn_layers." + j + ".emb_rel_k"), l.rv = get(e + "attn_layers." + j + ".emb_rel_v"), t.look.push_back(std::move(l));
        }
    }
    static constexpr int UP[5] = {8, 8, 2, 2, 2};
    ok = ok && conv("dec.conv_pre", pre_) && conv("dec.conv_post", post_);
    for (int i = 0; i < 5 && ok; i++) ok = conv("dec.ups." + std::to_string(i), ups_[i], 1, UP[i]);
    for (int i = 0; i < 15 && ok; i++) for (int k = 0; k < 3 && ok; k++) ok = conv("dec.resblocks." + std::to_string(i) + ".convs1." + std::to_string(k), res_[i][2 * k], 2 * k + 1) && conv("dec.resblocks." + std::to_string(i) + ".convs2." + std::to_string(k), res_[i][2 * k + 1]);
    if (ok) {                                                                // whose voice it is goes into the first step of the decoder once and for all
        const std::vector<float> w = get("dec.cond.weight"), b = get("dec.cond.bias");
        for (size_t o = 0; o < b.size(); o++) { float s = b[o]; for (size_t k = 0; k < who.size(); k++) s += w[o * who.size() + k] * who[k]; pre_.b[o] = Num(float(pre_.b[o]) + s); }
    }
    // ---- what reads the words
    read_.clear();
    for (int i = 0; ok; i++) {
        const std::string a = "txt.blocks." + std::to_string(i) + ".";
        auto s = bits_.find(a + "dw.weight");
        if (s == bits_.end()) { ok = i > 0; break; }
        Layer l;
        l.d = s->second.shape[0], l.k = s->second.shape[2], l.dw = get(a + "dw.weight"), l.db = get(a + "dw.bias"), l.gain = get(a + "g");
        const std::vector<float> ada = get(a + "ada.weight");                // two voices were taught: this is the first
        for (size_t c = 0; c < size_t(l.d); c++) l.n.g.push_back(1 + ada[c]), l.n.b.push_back(ada[size_t(l.d) + c]);
        ok = conv(a + "a", l.up) && conv(a + "b", l.down), read_.push_back(std::move(l));
    }
    ph_ = get("txt.ph.weight"), tone_ = get("txt.tn.weight"), readN_.g = get("txt.norm.weight"), readN_.b = get("txt.norm.bias");
    ok = ok && conv("txt.mood", mood_) && conv("txt.mood2", mood2_) && conv("txt.m.0", place_) && conv("txt.w.0", length_);
    bits_.clear();
    return ready_ = ok;
}

void Throat::even(Crew& c, Mat& x, const Norm& n) {
    c.each(x.n, 64, [&](int a, int e) {
        for (int t = a; t < e; t++) {
            Num* p = x[t];
            float m = 0, v = 0;
            for (int i = 0; i < x.d; i++) m += float(p[i]);
            m /= float(x.d);
            for (int i = 0; i < x.d; i++) v += (float(p[i]) - m) * (float(p[i]) - m);
            const float g = 1 / std::sqrt(v / float(x.d) + 1e-5f);
            for (int i = 0; i < x.d; i++) p[i] = Num((float(p[i]) - m) * g * n.g[size_t(i)] + n.b[size_t(i)]);
        }
    });
}
// Every moment looks at all the others, in two ways; how far apart they are counts when it is four steps or less.
void Throat::look(const Look& l, Mat& x) {
    Crew& c = *crew_;
    constexpr int H = 2, K = D / H, W = 4;
    Mat q, k, v, o, y;
    l.q.run(c, x, q), l.k.run(c, x, k), l.v.run(c, x, v);
    o.size(x.n, D);
    c.each(x.n, 8, [&](int a, int e) {
        std::vector<float> s(size_t(x.n));
        float sum[K];
        for (int t = a; t < e; t++) for (int h = 0; h < H; h++) {
            const Num* qt = q[t] + h * K;
            float most = -1e9f;
            for (int u = 0; u < x.n; u++) {
                const Num* ku = k[u] + h * K;
                V z{};
                for (int i = 0; i < K; i += L) z += load(qt + i) * load(ku + i);
                float d = 0;
                for (int i = 0; i < L; i++) d += float(z[i]);
                if (const int r = u - t + W; r >= 0 && r <= 2 * W) for (int i = 0; i < K; i++) d += float(qt[i]) * l.rk[size_t(r * K + i)];
                s[size_t(u)] = d / 9.797958971132712f, most = std::max(most, s[size_t(u)]);
            }
            float all = 0;
            for (float& f : s) f = std::exp(f - most), all += f;
            std::fill(sum, sum + K, 0.f);
            for (int u = 0; u < x.n; u++) {
                const float w = s[size_t(u)] / all;
                const int r = u - t + W;
                if (r >= 0 && r <= 2 * W) for (int i = 0; i < K; i++) sum[i] += w * l.rv[size_t(r * K + i)];
                if (w < 1e-6f) continue;
                const Num* p = v[u] + h * K;
                for (int i = 0; i < K; i++) sum[i] += w * float(p[i]);
            }
            for (int i = 0; i < K; i++) o[t][h * K + i] = Num(sum[i]);
        }
    });
    l.o.run(c, o, y);
    for (int t = 0; t < x.n; t++) for (int i = 0; i < D; i++) x[t][i] += y[t][i];
    even(c, x, l.n1), l.f1.run(c, x, o);
    for (int t = 0; t < o.n; t++) { Num* p = o[t]; for (int i = 0; i < o.stride; i++) p[i] = p[i] < 0 ? Num(0) : p[i]; }
    l.f2.run(c, o, y);
    for (int t = 0; t < x.n; t++) for (int i = 0; i < D; i++) x[t][i] += y[t][i];
    even(c, x, l.n2);
}
void Throat::flow(std::vector<float>& z, int F) {
    Mat a, h, m;
    for (int f = 3; f >= 0; f--) {
        for (int t = 0; t < F; t++) std::reverse(z.begin() + t * D, z.begin() + (t + 1) * D);
        const Turn& q = turn_[f];
        a.size(F, D / 2);
        for (int t = 0; t < F; t++) for (int i = 0; i < D / 2; i++) a[t][i] = Num(z[size_t(t * D + i)]);
        q.pre.run(*crew_, a, h);
        for (size_t i = 0; i < q.look.size(); i++) {
            if (i == 2) for (int t = 0; t < F; t++) for (int c = 0; c < D; c++) h[t][c] += Num(q.who[size_t(c)]);
            look(q.look[i], h);
        }
        q.post.run(*crew_, h, m);
        for (int t = 0; t < F; t++) for (int i = 0; i < D / 2; i++) z[size_t(t * D + D / 2 + i)] -= float(m[t][i]);
    }
}
// The decoder, a piece of the sentence at a time: every step goes as far as what it has been given lets it, and the rest waits for the next piece.
void Throat::sound(std::vector<float>& z, int F, const Got& got) {
    Crew& c = *crew_;
    flow(z, F);
    in_.clear(D);
    for (int u = 0; u < 5; u++) {
        Stage& s = st_[u];
        s.a.clear(ups_[u].in), s.x.clear(ups_[u].out), s.xa.clear(ups_[u].out);
        for (auto& r : s.r) { for (Tape& t : r.y) t.clear(ups_[u].out); for (Tape& t : r.ya) t.clear(ups_[u].out); for (Tape& t : r.b) t.clear(ups_[u].out); }
    }
    last_.clear(post_.in), out_.clear(1);
    std::vector<float> w;
    const auto bent = [&](Tape& t, int a, float by) {                         // what is new of it, the negative half made small
        c.each(t.end - a, 2048 / std::max(1, t.stride / 16), [&](int f, int e) { Num* p = t.row(a + f); for (size_t i = 0, n = size_t(e - f) * size_t(t.stride); i < n; i++) p[i] = p[i] < 0 ? Num(p[i] * Num(by)) : p[i]; });
    };
    for (int f = 0, n = 26; f < F; n = 40) {
        const int e = F - f - n < 16 ? F : f + n;                               // the first piece is short: it is what one waits for
        const bool last = e == F;
        in_.grow(e - f);
        for (int t = f; t < e; t++) { Num* p = in_.row(t); for (int i = 0; i < D; i++) p[i] = Num(z[size_t(t * D + i)]); }
        f = e;
        int was = st_[0].a.end;
        pre_.more(c, in_, st_[0].a, last), bent(st_[0].a, was, 0.1f), in_.drop(st_[0].a.end - pre_.back());
        for (int u = 0; u < 5; u++) {
            Stage& s = st_[u];
            const int x0 = s.x.end;
            ups_[u].more(c, s.a, s.x, last), s.a.drop(s.x.end / ups_[u].up - ups_[u].back());
            s.xa.grow(s.x.end - x0);
            if (s.x.end > x0) std::copy(s.x.row(x0), s.x.row(x0) + size_t(s.x.end - x0) * size_t(s.x.stride), s.xa.row(x0));
            bent(s.xa, x0, 0.1f);
            int done = 1 << 30, need = 1 << 30;
            for (int r = 0; r < 3; r++) {
                Stage::Branch& g = s.r[r];
                for (int k = 0; k < 3; k++) {
                    const Conv &c1 = res_[u * 3 + r][2 * k], &c2 = res_[u * 3 + r][2 * k + 1];
                    Tape &in = k ? g.ya[k - 1] : s.xa, &raw = k ? g.y[k - 1] : s.x, &b = g.b[k], &y = g.y[k];
                    const int b0 = b.end, y0 = y.end;
                    c1.more(c, in, b, last), bent(b, b0, 0.1f);
                    c2.more(c, b, y, last), b.drop(y.end - c2.back());
                    c.each(y.end - y0, 2048 / std::max(1, y.stride / 16), [&](int q, int o) { Num* p = y.row(y0 + q); const Num* w_ = raw.row(y0 + q); for (size_t i = 0, m = size_t(o - q) * size_t(y.stride); i < m; i++) p[i] += w_[i]; });
                    if (k) in.drop(b.end - c1.back()), raw.drop(y.end);
                    else need = std::min(need, std::min(b.end - c1.back(), y.end));
                    if (k < 2) {
                        Tape& ya = g.ya[k];
                        ya.grow(y.end - y0);
                        if (y.end > y0) std::copy(y.row(y0), y.row(y0) + size_t(y.end - y0) * size_t(y.stride), ya.row(y0));
                        bent(ya, y0, 0.1f);
                    }
                }
                done = std::min(done, g.y[2].end);
            }
            s.xa.drop(need), s.x.drop(need);
            Tape& to = u < 4 ? st_[u + 1].a : last_;
            const int t0 = to.end;
            if (done > t0) {
                to.grow(done - t0);
                c.each(done - t0, 2048 / std::max(1, to.stride / 16), [&](int q, int o) {
                    Num* p = to.row(t0 + q);
                    const Num *a = s.r[0].y[2].row(t0 + q), *b = s.r[1].y[2].row(t0 + q), *d = s.r[2].y[2].row(t0 + q);
                    for (size_t i = 0, m = size_t(o - q) * size_t(to.stride); i < m; i++) p[i] = (a[i] + b[i] + d[i]) * Num(1.f / 3);
                });
                bent(to, t0, u < 4 ? 0.1f : 0.01f);
            }
            for (auto& g : s.r) g.y[2].drop(done);
        }
        was = out_.end, post_.more(c, last_, out_, last), last_.drop(out_.end - post_.back());
        w.resize(size_t(out_.end - was));
        for (int t = was; t < out_.end; t++) w[size_t(t - was)] = std::tanh(float(out_.row(t)[0]));
        const int m = out_.end - was;
        out_.drop(out_.end);
        if (m > 0 && !got(w.data(), was, m)) return;
    }
}
void Throat::text(const std::vector<uint8_t>& ph, const std::vector<uint8_t>& tone, const float mood[6], Text& out) {
    Crew& c = *crew_;
    const int d = read_[0].d, n = int(ph.size()) * 2 + 1;                    // 0 p 0 p 0
    Mat m, q, s, x, a, b;
    m.size(1, 6);
    for (int i = 0; i < 6; i++) m[0][i] = Num(mood[i]);
    mood_.run(c, m, q), s.size(1, d);
    for (int i = 0; i < d; i++) s[0][i] = Num(gelu(float(q[0][i])));
    mood2_.run(c, s, m), x.size(n, d);
    for (int t = 0; t < n; t++) {
        const int p = t & 1 ? ph[size_t(t / 2)] : 0, o = t & 1 ? tone[size_t(t / 2)] + 6 : 0;
        for (int i = 0; i < d; i++) x[t][i] = Num((ph_[size_t(p * d + i)] + tone_[size_t(o * d + i)] + float(q[0][i])) * (1 + float(m[0][i])) + float(m[0][d + i]));
    }
    for (const Layer& l : read_) {
        a.size(n, d);
        for (int t = 0; t < n; t++) for (int i = 0; i < d; i++) {
            float v = l.db[size_t(i)];
            for (int k = std::max(0, l.k / 2 - t); k < l.k && t + k - l.k / 2 < n; k++) v += l.dw[size_t(i * l.k + k)] * float(x[t + k - l.k / 2][i]);
            a[t][i] = Num(v);
        }
        even(c, a, l.n), l.up.run(c, a, b);
        for (int t = 0; t < n; t++) for (int i = 0; i < b.d; i++) b[t][i] = Num(gelu(float(b[t][i])));
        l.down.run(c, b, a);
        for (int t = 0; t < n; t++) for (int i = 0; i < d; i++) x[t][i] += Num(l.gain[size_t(i)]) * a[t][i];
    }
    even(c, x, readN_), place_.run(c, x, a), length_.run(c, x, b);
    out.n = n, out.place.resize(size_t(n * D)), out.spread.resize(size_t(n * D)), out.length.resize(size_t(n)), out.waver.resize(size_t(n));
    for (int t = 0; t < n; t++) {
        for (int i = 0; i < D; i++) out.place[size_t(t * D + i)] = float(a[t][i]), out.spread[size_t(t * D + i)] = float(a[t][D + i]);
        out.length[size_t(t)] = float(b[t][0]), out.waver[size_t(t)] = float(b[t][1]);
    }
}
}  // namespace voice
