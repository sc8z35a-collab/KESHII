// Moments that stay with an eraser for as long as it lives, and the film they are kept on.
#include <algorithm>
#include <cstddef>

#include "game/stage.h"

using namespace mind;
constexpr size_t SCENES = 256, ROLL = 640 * 1024;          // so much of a life fits; the least is let go first
constexpr float STEP = Moment::STEP;

// ------------------------------------------------------------------------------------------------- the film
namespace film {
static uint16_t half(float f) {
    uint32_t x;
    memcpy(&x, &f, 4);
    const uint32_t s = x >> 16 & 0x8000, e = x >> 23 & 255;
    uint32_t m = x & 0x7fffff;
    if (e == 255) return uint16_t(s | 0x7bff);                              // nothing here is ever infinite
    if (e < 103) return 0;
    if (e < 113) { m |= 0x800000; const uint32_t k = 126 - e; return uint16_t(s | ((m + (1u << (k - 1))) >> k)); }
    const uint32_t v = ((e - 112) << 10 | m >> 13) + (m >> 12 & 1);
    return uint16_t(s | std::min(v, 0x7bffu));
}
static float whole(uint16_t h) {
    const uint32_t s = uint32_t(h & 0x8000) << 16, e = h >> 10 & 31, m = h & 1023;
    if (!e) return (s ? -1.f : 1.f) * float(m) * 0x1p-24f;
    const uint32_t x = s | (e + 112) << 23 | m << 13;
    float f;
    memcpy(&f, &x, 4);
    return f;
}
// What a pose consists of. Exact numbers are seeds and switches: rounding them would make another one of it.
enum Kind : uint8_t { Num, X, Y, Z, Fine, Look, Exact, Skip };
struct Slot { uint32_t at; Kind kind; };
static const std::vector<Slot>& layout() {
    static const std::vector<Slot> L = [] {
        std::vector<Slot> v;
        auto run = [&](size_t from, size_t bytes, auto kind) { for (size_t k = 0; k < bytes; k += 4) if (const Kind q = kind(k); q != Skip) v.push_back({uint32_t(from + k), q}); };
        auto is = [](size_t k, size_t at, size_t n = 4) { return k >= at && k < at + n; };
        run(offsetof(Moment::Pose, g), sizeof(EraserGpu), [&](size_t k) {
            if (k == offsetof(EraserGpu, tx)) return X;
            if (k == offsetof(EraserGpu, ty)) return Y;
            if (k == offsetof(EraserGpu, tz)) return Z;
            if (k == offsetof(EraserGpu, seed) || k == offsetof(EraserGpu, flags)) return Exact;
            if (k == offsetof(EraserGpu, beat) || k == offsetof(EraserGpu, faceTexel) || k == offsetof(EraserGpu, nBox) || is(k, offsetof(EraserGpu, faceRect), 32) || is(k, offsetof(EraserGpu, boxIdx), 16)) return Skip;
            return Num;
        });
        run(offsetof(Moment::Pose, face), sizeof(FaceGpu), [&](size_t k) { return k == offsetof(FaceGpu, seed) ? Exact : is(k, offsetof(FaceGpu, view), 16) ? Skip : Look; });
        for (size_t s = 0; s < 2; s++) run(offsetof(Moment::Pose, arm) + s * sizeof(ArmGpu), sizeof(ArmGpu), [&](size_t k) {
            for (const size_t p : {offsetof(ArmGpu, s), offsetof(ArmGpu, e), offsetof(ArmGpu, w)}) if (is(k, p, 12)) return Fine;
            if (k == offsetof(ArmGpu, seed)) return Exact;
            return is(k, offsetof(ArmGpu, boxIdx), 8) ? Skip : Num;
        });
        run(offsetof(Moment::Pose, box), sizeof(BoxGpu), [&](size_t k) { return k < 12 ? Fine : k == 12 ? Skip : Num; });
        return v;
    }();
    return L;
}
// Everything on a body is measured from that body, and of three directions at right angles the third need not be told: what keeps still
// on something that moves costs nothing that way.
static void inward(Moment::Pose& p) {
    const EraserGpu& g = p.g;
    const vec3 t{g.tx, g.ty, g.tz};
    auto dir = [&](vec3& v) { v = {dot(v, g.r0), dot(v, g.r1), dot(v, g.r2)}; };
    auto at = [&](vec3& v) { v = v - t, dir(v); };
    for (ArmGpu& a : p.arm) at(a.s), at(a.e), at(a.w), a.hz = {dot(a.hz, cross(a.hx, a.hy)) < 0 ? -1.f : 1.f, 0, 0}, dir(a.hx), dir(a.hy);
    at(p.box.c), dir(p.box.ax), dir(p.box.ay), dir(p.box.az);
    p.g.r2 = {dot(g.r2, cross(g.r0, g.r1)) < 0 ? -1.f : 1.f, 0, 0};
}
static void outward(Moment::Pose& p) {
    EraserGpu& g = p.g;
    const vec3 t{g.tx, g.ty, g.tz};
    g.r0 = normalize(g.r0), g.r1 = normalize(g.r1 - g.r0 * dot(g.r0, g.r1)), g.r2 = cross(g.r0, g.r1) * (g.r2.x < 0 ? -1.f : 1.f);
    auto dir = [&](vec3& v) { v = g.r0 * v.x + g.r1 * v.y + g.r2 * v.z; };
    auto at = [&](vec3& v) { dir(v), v = v + t; };
    for (ArmGpu& a : p.arm) {
        const float hand = a.hz.x < 0 ? -1.f : 1.f;
        dir(a.hx), dir(a.hy), at(a.s), at(a.e), at(a.w);
        if (len2(a.hx) > 0 && len2(a.hy) > 0) a.hx = normalize(a.hx), a.hy = normalize(a.hy - a.hx * dot(a.hx, a.hy)), a.hz = cross(a.hx, a.hy) * hand;
    }
    at(p.box.c), dir(p.box.ax), dir(p.box.ay), dir(p.box.az);
}
static float along(vec3 o, Kind k) { return k == X ? o.x : k == Y ? o.y : k == Z ? o.z : 0; }
// The same picture measured from somewhere else.
void rebase(Slots& s, vec3 by) {
    size_t at = 1;
    for (const Slot& k : layout()) {
        if (k.kind == Exact) { at += 2; continue; }
        if (k.kind == X || k.kind == Y || k.kind == Z) s[at] = half(whole(s[at]) + along(by, k.kind));
        at++;
    }
}
Slots slots(const Moment::Pose& pose, vec3 org) {
    Moment::Pose p = pose;
    inward(p);
    Slots out;
    out.reserve(layout().size() + 12);
    out.push_back(uint16_t(p.naked | p.has[0] << 1 | p.has[1] << 2));
    const char* b = reinterpret_cast<const char*>(&p);
    for (const Slot& s : layout()) {
        uint32_t x;
        float f;
        memcpy(&x, b + s.at, 4), memcpy(&f, &x, 4);
        if (s.kind == Exact) out.push_back(uint16_t(x)), out.push_back(uint16_t(x >> 16));
        else out.push_back(half(f - along(org, s.kind)));
    }
    return out;
}
static void unpack(const Slots& in, vec3 org, Moment::Pose& p) {
    size_t k = 0;
    const uint16_t bits = in[k++];
    p.naked = bits & 1, p.has[0] = bits & 2, p.has[1] = bits & 4;
    char* b = reinterpret_cast<char*>(&p);
    for (const Slot& s : layout()) {
        if (s.kind == Exact) { const uint32_t x = uint32_t(in[k]) | uint32_t(in[k + 1]) << 16; memcpy(b + s.at, &x, 4), k += 2; continue; }
        const float f = whole(in[k++]) + along(org, s.kind);
        memcpy(b + s.at, &f, 4);
    }
}
// Halves in order of size, so that a small change is a small number.
static int rank(uint16_t h) { return h & 0x8000 ? -int(h & 0x7fff) : int(h); }
static uint16_t unrank(int r) { return r < 0 ? uint16_t(0x8000 | -r) : uint16_t(r); }
// t < 128: t + 1 numbers as before; otherwise t - 127 changes. A change is one byte, m * 2^s, or, if that will not do, 0x80 and seven bits at a time.
static const int SHIFT[8] = {0, 1, 2, 3, 5, 7, 9, 11};
static int brief(int d) { for (int s = 0; s < 8; s++) if (const int m = d >> SHIFT[s]; m * (1 << SHIFT[s]) == d && std::abs(m) < 16) return (m & 31) << 3 | s; return -1; }
static void pack(Bytes& out, const Slots& now, const Slots& was) {
    size_t i = 0;
    const size_t n = now.size();
    auto same = [&](size_t k) { return now[k] == was[k]; };
    while (i < n) {
        size_t j = i;
        while (j < n && j - i < 128 && same(j)) j++;
        if (j > i) { out.push_back(uint8_t(j - i - 1)), i = j; continue; }
        while (j < n && j - i < 128 && !(same(j) && (j + 1 >= n || same(j + 1)))) j++;
        out.push_back(uint8_t(127 + (j - i)));
        for (; i < j; i++) {
            const int d = rank(now[i]) - rank(was[i]);
            if (const int c = brief(d); c >= 0) { out.push_back(uint8_t(c)); continue; }
            out.push_back(0x80);                                            // m = -16 is never used otherwise
            uint32_t z = uint32_t(d) << 1 ^ uint32_t(d >> 31);
            for (; z > 127; z >>= 7) out.push_back(uint8_t(z | 128));
            out.push_back(uint8_t(z));
        }
    }
}
void write(Bytes& out, const Slots& now, const Slots& was) { pack(out, now, was); }
// What nobody could see is not written down: a tenth of a millimetre, a third of a degree. `now` becomes what will be read back, so
// that small steps add up instead of being lost; and a step is made one that fits into a byte if it can be.
void change(Bytes& out, Slots& now, const Slots& was) {
    size_t at = 1;
    for (const Slot& s : layout()) {
        if (s.kind == Exact) { at += 2; continue; }
        uint16_t& h = now[at];
        const uint16_t w = was[at++];
        if (h == w) continue;
        const float v = whole(h), step = std::fabs(v - whole(w)), least = s.kind == Num ? std::max(0.010f, std::fabs(v) * 0.008f) : s.kind == Look ? std::max(0.035f, std::fabs(v) * 0.03f) : 0.00016f;
        if (step < least) { h = w; continue; }
        const int d = rank(h) - rank(w);
        if (brief(d) >= 0) continue;
        for (int k = 0; k < 8; k++) {
            const int u = 1 << SHIFT[k], m = d >= 0 ? (d + u / 2) / u : -((-d + u / 2) / u), r = rank(w) + m * u;
            if (std::abs(m) > 15 || std::abs(r) >= 0x7c00) continue;
            if (std::fabs(whole(unrank(r)) - v) < std::max(0.7f * least, 0.04f * step)) h = unrank(r);
            break;
        }
    }
    pack(out, now, was);
}
bool read(const uint8_t*& p, const uint8_t* end, Slots& io) {
    size_t i = 0;
    while (i < io.size()) {
        if (p >= end) return false;
        const int t = *p++;
        if (t < 128) { i += size_t(t) + 1; continue; }
        for (int k = 0; k < t - 127; k++, i++) {
            if (p >= end || i >= io.size()) return false;
            const int c = *p++;
            int d = 0;
            if (c == 0x80) {
                uint32_t z = 0;
                for (int s = 0;; s += 7) { if (p >= end || s > 21) return false; z |= uint32_t(*p & 127) << s; if (!(*p++ & 128)) break; }
                d = int(z >> 1) ^ -int(z & 1);
            } else d = ((c >> 3) >= 16 ? (c >> 3) - 32 : c >> 3) * (1 << SHIFT[c & 7]);
            io[i] = unrank(rank(io[i]) + d);
        }
    }
    return i == io.size();
}
// The finished roll is wound up tighter: a coder that learns, as it goes along, which byte tends to follow which kind of byte.
struct Odds {                      // for one bit after another; two speeds of learning
    uint16_t quick = 1 << 15, slow = 1 << 15;
    uint32_t zero() const { return (uint32_t(quick) + slow) >> 5; }                 // of 4096
    void learn(int bit) { bit ? (quick = uint16_t(quick - (quick >> 4)), slow = uint16_t(slow - (slow >> 6))) : (quick = uint16_t(quick + ((65535 - quick) >> 4)), slow = uint16_t(slow + ((65535 - slow) >> 6))); }
};
struct Grammar {                   // where in the notation of `pack` we are
    int left = 0, more = 0;
    int last = 0;
    std::vector<Odds> odds = std::vector<Odds>(4 * 256 * 1);
    int state() const { return more ? 3 : left ? 1 + (last > 0) : 0; }
    void step(int c) {
        if (more) { if (!(c & 128)) more = 0, left--; return; }
        if (left) { if (c == 0x80) { more = 1; return; } left--, last = (c >> 3) & 16; return; }
        if (c >= 128) left = c - 127, last = 0;
    }
};
Bytes wind(const Bytes& in) {
    Bytes out{uint8_t(in.size()), uint8_t(in.size() >> 8), uint8_t(in.size() >> 16)};
    Grammar g;
    uint64_t low = 0;
    uint32_t range = ~0u;
    auto carry = [&] { for (size_t i = out.size(); i-- > 3;) if (++out[i]) break; };
    for (const uint8_t c : in) {
        const int s = g.state() * 256;
        for (int node = 1, b = 7; b >= 0; b--) {
            const int bit = c >> b & 1;
            Odds& o = g.odds[size_t(s + node)];
            const uint32_t p = std::clamp(o.zero(), 32u, 4064u), cut = (range >> 12) * p;
            if (bit) { low += cut, range -= cut; if (low >> 32) carry(), low &= 0xffffffffu; } else range = cut;
            o.learn(bit), node = node * 2 + bit;
            while (range < 1u << 24) out.push_back(uint8_t(low >> 24)), low = low << 8 & 0xffffffffu, range <<= 8;
        }
        g.step(c);
    }
    for (int i = 0; i < 4; i++) out.push_back(uint8_t(low >> 24)), low = low << 8 & 0xffffffffu;
    return out;
}
Bytes unwind(const Bytes& in) {
    if (in.size() < 7) return {};
    const size_t n = in[0] | size_t(in[1]) << 8 | size_t(in[2]) << 16;
    Bytes out;
    out.reserve(n);
    Grammar g;
    size_t at = 3;
    uint32_t code = 0, range = ~0u;
    auto next = [&] { return at < in.size() ? in[at++] : (at++, uint8_t(0)); };
    for (int i = 0; i < 4; i++) code = code << 8 | next();
    while (out.size() < n && at < in.size() + 8) {
        const int s = g.state() * 256;
        int node = 1;
        for (int b = 0; b < 8; b++) {
            Odds& o = g.odds[size_t(s + node)];
            const uint32_t p = std::clamp(o.zero(), 32u, 4064u), cut = (range >> 12) * p;
            const int bit = code >= cut;
            if (bit) code -= cut, range -= cut; else range = cut;
            o.learn(bit), node = node * 2 + bit;
            while (range < 1u << 24) code = code << 8 | next(), range <<= 8;
        }
        out.push_back(uint8_t(node)), g.step(node & 255);
    }
    return out;
}
static Slots blank() { return slots({}, {}); }
bool open(const Moment& m, const std::vector<Portrait>& album, std::vector<std::vector<Slots>>& out) {
    out.clear();
    std::vector<Slots> now;
    for (const Moment::Cast& c : m.cast) {
        if (c.portrait >= album.size()) return false;
        now.push_back(blank());
        const Bytes b = unwind(album[c.portrait].film);
        const uint8_t* p = b.data();
        if (!read(p, b.data() + b.size(), now.back())) return false;
    }
    const Bytes roll = m.wound ? unwind(m.film) : m.film;
    const uint8_t *p = roll.data(), *end = p + roll.size();
    for (int f = 0; f < m.frames; f++) {
        for (Slots& s : now) if (!read(p, end, s)) return false;
        out.push_back(now);
    }
    return !out.empty() && !now.empty();
}
// Between the pictures it moves in a curve through four of them, not in straight lines.
Moment::Pose between(const std::vector<std::vector<Slots>>& f, size_t who, float t, vec3 org) {
    const int n = int(f.size()), i = std::clamp(int(t), 0, n - 1);
    const float k = clampf(t - float(i), 0, 1);
    const Slots *q[4];
    for (int j = 0; j < 4; j++) q[j] = &f[size_t(std::clamp(i - 1 + j, 0, n - 1))][who];
    Moment::Pose p;
    unpack(k < 0.5f ? *q[1] : *q[2], org, p);
    const float w[4] = {0.5f * (-k + 2 * k * k - k * k * k), 0.5f * (2 - 5 * k * k + 3 * k * k * k), 0.5f * (k + 4 * k * k - 3 * k * k * k), 0.5f * (-k * k + k * k * k)};
    char* b = reinterpret_cast<char*>(&p);
    size_t at = 1;
    for (const Slot& s : layout()) {
        if (s.kind == Exact) { at += 2; continue; }
        const uint16_t h = (*q[1])[at];
        if (h != (*q[2])[at] || h != (*q[0])[at] || h != (*q[3])[at]) {
            float x = along(org, s.kind), lo = 1e9f, hi = -1e9f;
            float v = 0;
            for (int j = 0; j < 4; j++) { const float y = whole((*q[j])[at]); v += w[j] * y; if (j == 1 || j == 2) lo = std::min(lo, y), hi = std::max(hi, y); }
            const float over = 0.25f * (hi - lo);
            x += clampf(v, lo - over, hi + over);
            memcpy(b + s.at, &x, 4);
        }
        at++;
    }
    outward(p);
    return p;
}
}  // namespace film

// ------------------------------------------------------------------------------------------------- taking the pictures
static BoxGpu boxGpu(const phys::Box& b) {
    BoxGpu g;
    g.c = b.c, g.ax = b.r.c[0], g.ay = b.r.c[1], g.az = b.r.c[2], g.hx = b.h.x, g.hy = b.h.y, g.hz = b.h.z;
    return g;
}
Moment::Pose Stage::likeness(Actor& a) const {
    Moment::Pose p;
    p.id = a.e.id, p.naked = a.e.naked(), p.g = a.g, p.face = a.a.face, p.box = boxGpu(boxOf(a));
    for (int s = 0; s < 2; s++) p.arm[s] = a.arms[s], p.has[s] = a.e.arm[size_t(s)].cut > 0.02f;
    return p;
}
// The portrait this one is told apart from; a new one when it has changed too much since.
static uint16_t portrait(Actor& a, int id, const Slots& now, Slots& base) {
    for (size_t k = a.album.size(); k-- > 0;) {
        if (a.album[k].id != id) continue;
        base = film::blank();
        const Bytes b = film::unwind(a.album[k].film);
        const uint8_t* p = b.data();
        if (!film::read(p, p + b.size(), base)) break;
        Bytes d;
        Slots like = now;
        film::change(d, like, base);
        if (d.size() < 260 || a.album.size() >= 4000) return uint16_t(k);
        break;
    }
    Portrait q;
    Bytes b;
    q.id = id, film::write(b, now, film::blank()), q.film = film::wind(b), a.album.push_back(std::move(q)), base = now;
    return uint16_t(a.album.size() - 1);
}
// Portraits nobody appears with any more are thrown away.
static void tidy(Actor& a) {
    std::vector<int> to(a.album.size(), -1);
    for (const Moment& m : a.past) for (const auto& c : m.cast) if (c.portrait < to.size()) to[c.portrait] = 0;
    size_t k = 0;
    for (size_t i = 0; i < a.album.size(); i++) if (to[i] == 0) { to[i] = int(k); if (k != i) a.album[k] = std::move(a.album[i]); k++; }
    a.album.resize(k);
    for (Moment& m : a.past) for (auto& c : m.cast) c.portrait = uint16_t(c.portrait < to.size() ? to[c.portrait] : 0);
}
size_t Stage::reelBytes(const Actor& a) {
    size_t n = 0;
    for (const Moment& m : a.past) n += m.film.size() + m.cast.size() * sizeof(Moment::Cast) + 48;
    for (const Portrait& p : a.album) n += p.film.size() + 8;
    return n;
}
// What it will not forget: the first thing it ever saw, and whatever has gone deep since then.
void Stage::remember(Actor& a, float dt) {
    a.memT -= dt;
    if (a.e.dead) return;
    if (int(dayT_ / STEP) != int((dayT_ - dt) / STEP)) {     // one clock for all of them
        const vec3 f = foot(a), o{std::round(f.x * 50) / 50, std::round(f.y * 50) / 50, std::round(f.z * 50) / 50};
        a.strip_.push_back({film::slots(likeness(a), o), o});
        if (a.strip_.size() > size_t(Moment::BEFORE)) a.strip_.erase(a.strip_.begin());
    }
    if (a.hidden || a.dying > 0 || (a.air && a.shoot < 0)) return;
    auto expose = [&](Moment& m, int ago) {                  // ago: so many pictures back
        for (size_t i = 0; i < m.cast.size(); i++) {
            Actor* o = i ? find(m.cast[i].id) : &a;
            Slots now = a.last_[i];
            if (o && !o->hidden) {
                if (!ago) now = film::slots(likeness(*o), m.org);
                else if (const auto& k = o->strip_; !k.empty()) { const auto& s = k[size_t(std::max(int(k.size()) - ago, 0))]; now = s.s, film::rebase(now, s.org - m.org); }
            }
            film::change(m.film, now, a.last_[i]), a.last_[i] = std::move(now);
        }
        m.frames++;
        if (a.speaking > 0.3f && m.clip < 0) m.clip = a.clip, m.pitch = 1.05f + 0.5f * (a.e.look.voice - 1) + 0.06f * float(a.e.look.throat >> 1);
    };
    auto shoot = [&](Moment& m) {
        if (m.frames == 0) {
            const vec3 f = foot(a);
            m.org = {std::round(f.x * 50) / 50, std::round(f.y * 50) / 50, std::round(f.z * 50) / 50};
            std::vector<std::pair<float, Actor*>> near;
            for (auto& o : actors) if (o.get() != &a && !o->hidden) if (const float d = length(foot(*o) - f) - (o->e.id == m.other ? 0.1f : 0.f); d < 0.15f) near.push_back({d, o.get()});
            std::sort(near.begin(), near.end(), [](auto& x, auto& y) { return x.first < y.first; });
            near.insert(near.begin(), {0.f, &a}), a.last_.clear();
            for (size_t i = 0; i < std::min<size_t>(near.size(), 4); i++) {
                Slots now = film::slots(likeness(*near[i].second), m.org), base;
                m.cast.push_back({near[i].second->e.id, portrait(a, near[i].second->e.id, now, base), 0});
                a.last_.push_back(std::move(base));
            }
            for (int k = Moment::BEFORE; k > 0; k--) expose(m, k);
        }
        expose(m, 0);
    };
    if (a.shoot >= 0 && a.shoot < int(a.past.size())) {    // the rest of the moment
        Moment& m = a.past[size_t(a.shoot)];
        if (a.memT > 0) return;
        if (site != m.site || m.frames >= Moment::FRAMES || a.last_.size() != m.cast.size()) { m.film = film::wind(m.film), m.film.shrink_to_fit(), m.wound = true, a.shoot = -1, a.memT = 4, a.last_.clear(); return; }
        shoot(m), a.memT = STEP;
        return;
    }
    if (a.memT > 0) return;
    a.memT = 0.4f, a.since += 0.4f;
    const auto& e = a.e.mind.emo;
    const float feel[Moment::KINDS] = {0, std::max(e[JOY], std::max(e[RELIEF], 0.9f * e[HOPE])) + 0.15f, std::max(e[FEAR], e[PANIC]), std::max(e[GRIEF], 0.9f * e[SADNESS]) + 0.05f, e[RAGE], e[SHAME], sat(a.e.mind.painTotal())};
    Moment m;
    if (a.past.empty()) m.kind = Moment::First, m.weight = 9;
    else for (int k = 1; k < Moment::KINDS; k++) if (feel[k] > m.weight) m.kind = uint8_t(k), m.weight = feel[k];
    if (m.weight < std::max(0.45f - 0.006f * a.since, 0.22f)) return;      // in a quiet life small things are remembered
    // who it is about
    Actor* who = victimOf(a);
    for (auto& o : actors) if (!who && o.get() != &a && !o->hidden && victimOf(*o) == &a) who = o.get();
    float d0 = 0.12f;
    if (!who) for (auto& o : actors) if (o.get() != &a && !o->hidden) if (const float d = length(foot(*o) - foot(a)); d < d0) d0 = d, who = o.get();
    const Relation* r = who ? a.e.mind.knows(who->e.id) : nullptr;
    float like = r ? r->like + 0.6f * r->bond : 0;
    // what happened: the strongest of what has just been done to it, if such a thing can be felt like that
    int by = -9;
    float force = 0;
    for (const Actor::Stir& k : a.stirs_) {
        const float ago = dayT_ - k.at;
        if (ago < 0 || ago > 5 || k.force * (1 - 0.1f * ago) <= force) continue;
        const int id = pastOf({Stim(k.what), 0, 0, int16_t(k.by), 0});
        namespace X = says::Past;
        const bool good = (id >= X::FedThem && id <= X::SavedUnknown) || id == X::Won || id == X::Fled;
        if (id < 0 || good != (m.kind == Moment::Glad) || (m.kind == Moment::Sad && id < X::RobbedThem)) continue;
        if (m.kind == Moment::Ashamed && !(id >= X::StrippedThem && id < X::CutThem) && !(id >= X::MockedThem && id < X::FedThem)) continue;
        force = k.force * (1 - 0.1f * ago), m.tells = id, by = k.by;
    }
    if (by >= 0) who = find(by), r = a.e.mind.knows(by), like = r ? r->like + 0.6f * r->bond : 0;
    m.bites = a.will.busy && a.will.now.who < 0 && handSeen_ && (a.will.now.deed == will::D_STAB || a.will.now.deed == will::D_SHOOT || a.will.now.deed == will::D_RAID || a.will.now.deed == will::D_DEFEND);
    if (by == -1 || (by < 0 && (a.held || (handSeen_ && length(handAt_ - shoulder(a)) < 0.07f)))) m.with = Moment::TheHand;
    else if (by >= 0 && !(m.tells >= says::Past::FedThem && m.tells <= says::Past::SavedUnknown) && m.kind != Moment::Glad && like < 0.15f) m.with = Moment::Foe;
    else if (who && (like < -0.2f || victimOf(*who) == &a)) m.with = Moment::Foe;
    else if ((who || by >= 0) && like > 0.15f) m.with = Moment::Friend;
    m.other = by >= 0 ? by : who ? who->e.id : -1, m.at = now(), m.site = uint8_t(site), m.place = a.spotNow;
    // the same again: only if it went deeper, and then instead of the other one
    int like1 = -1, weak = -1;
    for (size_t i = 1; i < a.past.size(); i++) {
        const Moment& p = a.past[i];
        if (p.kind == m.kind && p.with == m.with && p.other == m.other && p.place == m.place && m.at - p.at < 700) like1 = int(i);
        if (weak < 0 || p.weight < a.past[size_t(weak)].weight) weak = int(i);
    }
    if (like1 >= 0) { if (a.past[size_t(like1)].weight + 0.10f > m.weight) return; a.past.erase(a.past.begin() + like1); }
    else if (weak > 0 && (a.past.size() >= SCENES || reelBytes(a) > ROLL)) { if (a.past[size_t(weak)].weight > m.weight) return; a.past.erase(a.past.begin() + weak), tidy(a); }
    shoot(m), a.past.push_back(std::move(m)), a.shoot = int(a.past.size()) - 1, a.memT = STEP, a.since = 0;
}
