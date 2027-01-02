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
#define private public
#include "game/game.h"
#undef private
#include "game/state.gen.h"
#include "game/save.gen.h"
#include "game/save16.gen.h"
#include "game/carry.h"

namespace carry {
const char* today() { return SAVE_NAMES; }
const char* v16() { return SAVE_NAMES_16; }
Names::Names(std::string_view text) {
    auto word = [&](std::string_view& s) { size_t i = s.find(' '); std::string_view w = s.substr(0, i); s.remove_prefix(i == s.npos ? s.size() : i + 1); return w; };
    auto num = [](std::string_view s) { uint32_t n = 0; for (char c : s) if (c >= '0' && c <= '9') n = n * 10 + uint32_t(c - '0'); return n; };
    while (!text.empty()) {
        const size_t e = std::min(text.find('\n'), text.size());
        std::string_view l = text.substr(0, e);
        text.remove_prefix(std::min(e + 1, text.size()));
        if (word(l) != "S") continue;
        const std::string name(word(l));
        Kind k;
        k.lump = word(l) == "raw", k.size = num(word(l));
        while (!l.empty()) {
            std::string_view w = word(l), n = w;
            size_t c = w.find(':');                            // a name has no colon in it but a type may
            if (c == w.npos) { kinds_.clear(); return; }
            n = w.substr(0, c);
            Field f;
            f.type = std::string(w.substr(c + 1));
            if (const size_t a = n.find('@'); a != n.npos) f.at = num(n.substr(a + 1)), n = n.substr(0, a);
            f.name = std::string(n), k.f.push_back(std::move(f));
        }
        kinds_[(k.lump ? "#" : "@") + name] = std::move(k);
    }
}
const Kind* Names::of(std::string_view name, bool lump) const {
    const auto i = kinds_.find(std::string(lump ? "#" : "@") + std::string(name));
    return i == kinds_.end() ? nullptr : &i->second;
}

namespace {
template <class T> struct Many : std::false_type {};
template <class T> struct Many<std::vector<T>> : std::true_type {};
template <class T> struct Many<std::deque<T>> : std::true_type {};
template <class T> struct Fixed : std::false_type {};
template <class T, size_t N> struct Fixed<std::array<T, N>> : std::true_type {};
template <class T> struct Owned : std::false_type {};
template <class T> struct Owned<std::unique_ptr<T>> : std::true_type {};

struct File {
    const Names& names;
    const uint8_t *p, *end;
    bool ok = true;
    int deep = 0;
    bool has(size_t n) { if (!ok || size_t(end - p) < n) ok = false; return ok; }
    static size_t width(std::string_view t) { return size_t(t[1] - '0'); }
    static std::pair<uint32_t, std::string_view> row(std::string_view t) {
        uint32_t n = 0;
        size_t i = 1;
        while (i < t.size() && t[i] != ',') n = n * 10 + uint32_t(t[i++] - '0');
        return {n, t.substr(std::min(i + 1, t.size()))};
    }
    uint32_t count() { uint32_t n = 0; if (has(4)) memcpy(&n, p, 4), p += 4; if (n > 1u << 20) ok = false; return ok ? n : 0; }
    void skip(std::string_view t) {
        if (!ok || t.empty() || deep > 24) { ok = false; return; }
        deep++;
        switch (t[0]) {
            case 'f': case 'i': case 'u': case 'b': if (has(width(t))) p += width(t); break;
            case 'A': { auto [n, e] = row(t); for (uint32_t i = 0; i < n && ok; i++) skip(e); break; }
            case 'V': { const uint32_t n = count(); for (uint32_t i = 0; i < n && ok; i++) skip(t.substr(1)); break; }
            case 'P': skip(t.substr(1)); break;
            case '#': if (const Kind* k = names.of(t.substr(1), true); k && has(k->size)) p += k->size; else ok = false; break;
            case '@': if (const Kind* k = names.of(t.substr(1), false)) for (const Field& f : k->f) skip(f.type); else ok = false; break;
            default: ok = false;
        }
        deep--;
    }
    template <class T> void number(T& v, std::string_view t) {
        if (!has(width(t))) return;
        const size_t w = width(t);
        double x = 0;
        int64_t n = 0;
        uint64_t u = 0;
        if (t[0] == 'f') { if (w == 4) { float f; memcpy(&f, p, 4), x = double(f); } else memcpy(&x, p, 8); }
        else memcpy(&u, p, w), n = int64_t(u);
        if (t[0] == 'i') { const int sh = int(64 - 8 * w); n = int64_t(u << sh) >> sh; }
        p += w;
        if constexpr (std::is_same_v<T, bool>) v = t[0] == 'f' ? x != 0 : u != 0;
        else if constexpr (std::is_enum_v<T>) { if (t[0] != 'f') v = T(std::underlying_type_t<T>(n)); }
        else if constexpr (std::is_floating_point_v<T>) v = t[0] == 'f' ? T(x) : t[0] == 'i' ? T(n) : T(u);
        else v = t[0] == 'f' ? T(x) : T(n);
    }
    template <class T> void take(T& v, std::string_view t);
};
// Goes through the fields of a thing as they are today and looks up each of them in the file.
struct Fields {
    static constexpr bool named = true;
    File& f;
    const std::vector<Field>& list;
    const std::vector<const uint8_t*>& at;
    std::string prefix;
    const char* cur = "";
    void name(const char* s) { const char* d = strrchr(s, '.'); cur = d ? d + 1 : s; }
    int find(const std::string& n) const { for (size_t i = 0; i < list.size(); i++) if (at[i] && list[i].name == n) return int(i); return -1; }
    template <class T> void read(T& v, int i) { File q{f.names, at[size_t(i)], f.end, true, f.deep}; q.take(v, list[size_t(i)].type); f.ok = f.ok && q.ok; }
    template <class T> void operator()(T& v) {
        const std::string n = prefix + cur;
        if (const int i = find(n); i >= 0) { read(v, i); return; }
        if constexpr (std::is_array_v<T>) {
            for (size_t j = 0; j < std::extent_v<T>; j++) if (const int i = find(n + '[' + std::to_string(j) + ']'); i >= 0) read(v[j], i);
        } else if constexpr (requires(Fields& a) { state::io(a, v); }) {
            const std::string q = n + '.';
            for (const Field& k : list) if (k.name.compare(0, q.size(), q) == 0) { Fields sub{f, list, at, q}; state::io(sub, v); return; }
        }
    }
};
template <class T> void File::take(T& v, std::string_view t) {
    if (!ok || t.empty() || deep > 24) { ok = false; return; }
    deep++;
    const char c = t[0];
    if (c == 'f' || c == 'i' || c == 'u' || c == 'b') {
        if constexpr (std::is_arithmetic_v<T> || std::is_enum_v<T>) number(v, t); else skip(t);
    } else if (c == 'A') {
        auto [n, e] = row(t);
        if constexpr (std::is_array_v<T>) { for (uint32_t i = 0; i < n && ok; i++) if (i < std::extent_v<T>) take(v[i], e); else skip(e); }
        else if constexpr (Fixed<T>::value) { for (uint32_t i = 0; i < n && ok; i++) if (i < v.size()) take(v[i], e); else skip(e); }
        else skip(t);
    } else if (c == 'V') {
        if constexpr (Many<T>::value) {
            const uint32_t n = count();
            v.clear();
            for (uint32_t i = 0; i < n && ok; i++) {
                if constexpr (std::is_same_v<typename T::value_type, bool>) { bool b = false; take(b, t.substr(1)), v.push_back(b); }
                else v.emplace_back(), take(v.back(), t.substr(1));
            }
        } else skip(t);
    } else if (c == 'P') {
        if constexpr (Owned<T>::value) v = std::make_unique<typename T::element_type>(), take(*v, t.substr(1)); else skip(t.substr(1));
    } else if (c == '#' || c == '@') {
        if constexpr (requires(Fields& a) { state::io(a, v); }) {
            const Kind* k = names.of(t.substr(1), c == '#');
            if (!k) { ok = false; deep--; return; }
            std::vector<const uint8_t*> at;
            at.reserve(k->f.size());
            const uint8_t* from = p;
            if (c == '#') { if (has(k->size)) for (const Field& f : k->f) at.push_back(from + f.at); p += ok ? k->size : 0; }
            else for (const Field& f : k->f) { at.push_back(p), skip(f.type); if (!ok) break; }
            at.resize(k->f.size(), nullptr);
            if (ok) { Fields a{*this, k->f, at, {}}; state::io(a, v); }
        } else skip(t);
    } else ok = false;
    deep--;
}
struct Root {                      // the fields of the game itself, and any of them by its way: "home.actors"
    File f;
    const std::vector<Field>* list = nullptr;
    std::vector<const uint8_t*> at;
    Root(const Names& n, const uint8_t* p, size_t size) : f{n, p, p + size} {
        const Kind* k = n.of("Game", false);
        if (!k) { f.ok = false; return; }
        list = &k->f;
        for (const Field& x : k->f) { at.push_back(f.p), f.skip(x.type); if (!f.ok) break; }
    }
    template <class T> bool get(std::string_view way, T& v) {
        if (!f.ok) return false;
        const std::vector<Field>* l = list;
        std::vector<const uint8_t*> a = at;
        while (true) {
            const size_t dot = way.find('.');
            const std::string_view n = way.substr(0, dot);
            size_t i = 0;
            while (i < l->size() && (*l)[i].name != n) i++;
            if (i == l->size()) return false;
            File q{f.names, a[i], f.end};
            const std::string& t = (*l)[i].type;
            if (dot == way.npos) { q.take(v, t); return q.ok; }
            if (t[0] != '@') return false;
            const Kind* k = f.names.of(std::string_view(t).substr(1), false);
            if (!k) return false;
            std::vector<const uint8_t*> b;
            for (const Field& x : k->f) { b.push_back(q.p), q.skip(x.type); if (!q.ok) return false; }
            l = &k->f, a = std::move(b), way.remove_prefix(dot + 1);
        }
    }
};
}  // namespace

People::People() = default;
People::~People() = default;
bool people(const Names& n, const uint8_t* p, size_t size, People& o) {
    Root r(n, p, size);
    if (!r.f.ok) return false;
    r.get("home.actors", o.home), r.get("pit.actors", o.pit), r.get("pocket", o.pocket), r.get("returning", o.returning), r.get("lodgers", o.lodgers);
    std::vector<Abroad> ab;
    r.get("abroad", ab);
    for (Abroad& a : ab) if (a.a) o.away.push_back(std::move(a.a)), o.awayLeft.push_back(a.left), o.awayBack.push_back(a.back), o.awayJoy.push_back(a.joy);
    r.get("home.things", o.things), r.get("home.loose", o.loose), r.get("nextId", o.nextId);
    return true;
}
bool all(const Names& n, const uint8_t* p, size_t size, Game& g) {
    Root r(n, p, size);
    if (!r.f.ok) return false;
    r.at.resize(r.list->size(), nullptr);
    Fields a{r.f, *r.list, r.at, {}};
    state::io(a, g);
    return r.f.ok;
}
}  // namespace carry
