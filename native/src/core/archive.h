// Binary save data. Every stored type either has `template <class A> void io(A&)` or is plain memory.
#pragma once
#include <array>
#include <cstring>
#include <memory>
#include <type_traits>
#include <deque>
#include <vector>

#include "core/util.h"

namespace arc {
template <class T, class A>
concept HasIo = requires(T& v, A& a) { v.io(a); };
template <class T> struct IsVec : std::false_type {};
template <class T> struct IsVec<std::vector<T>> : std::true_type {};
template <class T> struct IsVec<std::deque<T>> : std::true_type {};
template <class T> struct IsPtr : std::false_type {};
template <class T> struct IsPtr<std::unique_ptr<T>> : std::true_type {};
template <class T> struct IsArr : std::false_type {};
template <class T, size_t N> struct IsArr<std::array<T, N>> : std::true_type {};

struct Writer {
    static constexpr bool reading = false;
    Bytes out;
    bool ok = true;
    void raw(void* p, size_t n) { out.insert(out.end(), static_cast<uint8_t*>(p), static_cast<uint8_t*>(p) + n); }
    template <class T> Writer& operator()(T& v);
};
struct Reader {
    static constexpr bool reading = true;
    const uint8_t *p, *end;
    bool ok = true;
    explicit Reader(const Bytes& b) : p(b.data()), end(b.data() + b.size()) {}
    void raw(void* d, size_t n) {
        if (!ok || size_t(end - p) < n) { ok = false, memset(d, 0, n); return; }
        memcpy(d, p, n), p += n;
    }
    template <class T> Reader& operator()(T& v);
};
template <class A, class T>
void item(A& a, T& v) {
    if constexpr (IsVec<T>::value) {
        uint32_t n = uint32_t(v.size());
        a.raw(&n, 4);
        if constexpr (A::reading) {
            if (n > 1u << 20) a.ok = false;
            if (!a.ok) n = 0;
            v.resize(n);
        }
        using E = typename T::value_type;
        if constexpr (std::is_trivially_copyable_v<E> && !HasIo<E, A> && std::is_same_v<T, std::vector<E>> && !std::is_same_v<E, bool>) { if (n) a.raw(v.data(), sizeof(E) * n); }      // in one go
        else for (auto& e : v) {
            if (!a.ok) break;
            item(a, e);
        }
    } else if constexpr (IsPtr<T>::value) {
        if constexpr (A::reading) v = std::make_unique<typename T::element_type>();
        item(a, *v);
    } else if constexpr (HasIo<T, A>) {
        v.io(a);
    } else if constexpr (IsArr<T>::value) {
        if constexpr (std::is_trivially_copyable_v<typename T::value_type>) a.raw(v.data(), sizeof(typename T::value_type) * v.size());
        else for (auto& e : v) item(a, e);
    } else {
        static_assert(std::is_trivially_copyable_v<T>, "needs an io() member");
        a.raw(&v, sizeof v);
    }
}
template <class T> Writer& Writer::operator()(T& v) { item(*this, v); return *this; }
template <class T> Reader& Reader::operator()(T& v) { item(*this, v); return *this; }
}  // namespace arc
