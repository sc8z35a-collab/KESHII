// Going on where it was cut off (REQUIREMENTS 492). Everything there is, every number of every one of them: what it is thinking, what it
// has decided, the sentence it is in, how it stands, how fast it falls. state.gen.h lists it, straight from the compiler.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <zlib.h>
#undef far          // zconf.h on Android still speaks of memory models
#define private public
#include "game/game.h"
#undef private
#include "game/state.gen.h"
#include "game/state.h"

namespace state {
template <class T> struct Kind { static constexpr int k = 0; };
template <class T> struct Kind<std::vector<T>> { static constexpr int k = 1; };
template <> struct Kind<std::vector<bool>> { static constexpr int k = 2; };
template <class T> struct Kind<std::deque<T>> { static constexpr int k = 1; };
template <class T> struct Kind<std::unique_ptr<T>> { static constexpr int k = 3; };
template <class T, size_t N> struct Kind<std::array<T, N>> { static constexpr int k = 4; };
template <class K, class V> struct Kind<std::map<K, V>> { static constexpr int k = 5; };
template <class K, class V> struct Kind<std::unordered_map<K, V>> { static constexpr int k = 5; };
template <class T> struct Kind<std::set<T>> { static constexpr int k = 6; };
template <class T> struct Kind<std::unordered_set<T>> { static constexpr int k = 6; };
template <> struct Kind<std::string> { static constexpr int k = 7; };
template <class A, class B> struct Kind<std::pair<A, B>> { static constexpr int k = 8; };
template <class T> constexpr bool FLAT = std::is_trivially_copyable_v<T> && !PARTLY<T> && !std::is_pointer_v<T>;
template <class T> constexpr bool FLAT<std::vector<T>> = false;
template <class T, size_t N> constexpr bool FLAT<std::array<T, N>> = FLAT<T>;
template <class T, size_t N> constexpr bool FLAT<T[N]> = FLAT<T>;

template <class A, class T> void item(A& a, T& v);
struct Out {
    static constexpr bool reading = false, named = false;
    Bytes& b;
    bool ok = true;
    void raw(void* p, size_t n) { const size_t at = b.size(); b.resize(at + n), memcpy(b.data() + at, p, n); }
    template <class T> Out& operator()(T& v) { item(*this, v); return *this; }
};
struct In {
    static constexpr bool reading = true, named = false;
    const uint8_t *p, *end;
    bool ok = true;
    void raw(void* d, size_t n) { if (!ok || size_t(end - p) < n) { ok = false; return; } memcpy(d, p, n), p += n; }
    template <class T> In& operator()(T& v) { item(*this, v); return *this; }
};
// The same as a list of names and numbers, without the gaps between them: for comparing two of them.
struct List {
    static constexpr bool reading = false, named = true;
    std::vector<Entry>& l;
    const char* at = "";
    bool ok = true;
    void name(const char* n) { at = n; }
    void raw(void* p, size_t n) { uint32_t h = 2166136261u; for (size_t i = 0; i < n; i++) h = (h ^ static_cast<uint8_t*>(p)[i]) * 16777619u; uint32_t first = 0; memcpy(&first, p, std::min<size_t>(n, 4)); l.push_back({at, h, first}); }
    template <class T> List& operator()(T& v) { item(*this, v); return *this; }
};
template <class T, class A> concept Listed = requires(A& a, T& v) { io(a, v); };
template <class A> uint32_t count(A& a, size_t have) { uint32_t n = uint32_t(have); a.raw(&n, 4); if (A::reading && (!a.ok || n > 1u << 24)) a.ok = false, n = 0; return n; }
template <class A, class T>
void item(A& a, T& v) {
    if constexpr (A::named && std::is_class_v<T> && Kind<T>::k == 0 && Listed<T, A>) io(a, v);
    else if constexpr (std::is_array_v<T>) {
        if constexpr (FLAT<T> && !A::named) a.raw(&v, sizeof v);
        else for (auto& e : v) item(a, e);
    } else if constexpr (constexpr int k = Kind<T>::k; k == 1) {
        const uint32_t n = count(a, v.size());
        if constexpr (A::reading) v.clear(), v.resize(n);
        if constexpr (FLAT<typename T::value_type> && std::is_same_v<T, std::vector<typename T::value_type>> && !A::named) { if (n) a.raw(v.data(), sizeof v[0] * n); }
        else for (auto& e : v) { if (!a.ok) return; item(a, e); }
    } else if constexpr (k == 2) {
        const uint32_t n = count(a, v.size());
        if constexpr (A::reading) v.resize(n);
        for (uint32_t i = 0; i < n && a.ok; i++) { uint8_t q = v[i]; a.raw(&q, 1); v[i] = q; }
    } else if constexpr (k == 3) {
        uint8_t there = v != nullptr;
        a.raw(&there, 1);
        if constexpr (A::reading) v = there ? std::make_unique<typename T::element_type>() : nullptr;
        if (v) item(a, *v);
    } else if constexpr (k == 4) {
        if constexpr (FLAT<T> && !A::named) a.raw(v.data(), sizeof v);
        else for (auto& e : v) item(a, e);
    } else if constexpr (k == 5) {
        const uint32_t n = count(a, v.size());
        if constexpr (A::reading) {
            v.clear();
            for (uint32_t i = 0; i < n && a.ok; i++) { typename T::key_type q{}; typename T::mapped_type x{}; item(a, q), item(a, x), v.emplace(std::move(q), std::move(x)); }
        } else for (auto& [q, x] : v) { auto c = q; item(a, c), item(a, x); }
    } else if constexpr (k == 6) {
        const uint32_t n = count(a, v.size());
        if constexpr (A::reading) { v.clear(); for (uint32_t i = 0; i < n && a.ok; i++) { typename T::value_type q{}; item(a, q), v.insert(std::move(q)); } }
        else for (auto q : v) item(a, q);
    } else if constexpr (k == 7) {
        const uint32_t n = count(a, v.size());
        if constexpr (A::reading) v.resize(n);
        if (n) a.raw(v.data(), n);
    } else if constexpr (k == 8) item(a, v.first), item(a, v.second);
    else if constexpr (FLAT<T>) a.raw(&v, sizeof v);
    else io(a, v);
}
void keep(Stage& s, Bytes& b) { Out o{b}; o(s); }
bool back(Stage& s, const uint8_t* p, size_t n) { In i{p, p + n}; i(s), s.phys.ix_ = {}; return i.ok && i.p == i.end; }
void keep(Game& g, Bytes& b) { Out o{b}; o(g); }
bool back(Game& g, const uint8_t* p, size_t n) { In i{p, p + n}; i(g); for (Stage* s : {&g.factory, &g.pit, &g.home}) s->phys.ix_ = {}; return i.ok && i.p == i.end; }
void keep(TilePool& t, Bytes& b) { Out o{b}; o(t); }
bool back(TilePool& t, const uint8_t* p, size_t n) { In i{p, p + n}; i(t); return i.ok; }
void list(Stage& s, std::vector<Entry>& l) { List o{l}; o(s); }
void list(Game& g, std::vector<Entry>& l) { List o{l}; o(g); }
uint32_t key() { return STATE_KEY; }

Bytes squeeze(const Bytes& b) {
    uLongf n = compressBound(uLong(b.size()));
    Bytes o(8 + n);
    const uint64_t was = b.size();
    memcpy(o.data(), &was, 8);
    if (compress2(o.data() + 8, &n, b.data(), uLong(b.size()), 1) != Z_OK) return {};
    o.resize(8 + n);
    return o;
}
bool swell(const uint8_t* p, size_t n, Bytes& b) {
    uint64_t was = 0;
    if (n < 8) return false;
    memcpy(&was, p, 8);
    if (was > 1u << 30) return false;
    b.resize(size_t(was));
    uLongf m = uLongf(was);
    return uncompress(b.data(), &m, p + 8, uLong(n - 8)) == Z_OK && m == was;
}

// ---- somebody else writes it to the disk while the game goes on
struct Writer {
    std::mutex m;
    std::condition_variable cv;
    std::thread t;
    std::string path;
    Bytes next, spare;
    std::function<Bytes(const Bytes&)> pack;
    bool full = false, busy = false, stop = false;
    void loop() {
        std::unique_lock l(m);
        for (;;) {
            cv.wait(l, [&] { return full || stop; });
            if (!full) return;
            Bytes b = std::move(next);
            const std::string to = path;
            full = false, busy = true;
            l.unlock();
            const Bytes z = pack(b);
            writeFileAtomic(to, z.data(), z.size());
            l.lock();
            busy = false, spare = std::move(b), cv.notify_all();
        }
    }
    ~Writer() {
        { std::lock_guard l(m); stop = true; }
        cv.notify_all();
        if (t.joinable()) t.join();
    }
};
static Writer& writer() { static Writer w; return w; }
Bytes buffer() { Writer& w = writer(); std::lock_guard l(w.m); Bytes b = std::move(w.spare); b.clear(); return b; }
void later(const std::string& path, Bytes b, std::function<Bytes(const Bytes&)> pack) {
    Writer& w = writer();
    { std::lock_guard l(w.m); w.path = path, w.next = std::move(b), w.pack = std::move(pack), w.full = true; if (!w.t.joinable()) w.t = std::thread([&w] { w.loop(); }); }
    w.cv.notify_all();
}
bool idle() { Writer& w = writer(); std::lock_guard l(w.m); return !w.full && !w.busy; }
void wait() { Writer& w = writer(); std::unique_lock l(w.m); w.cv.wait(l, [&] { return !w.full && !w.busy; }); }
}  // namespace state
