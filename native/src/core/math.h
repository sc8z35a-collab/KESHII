// Small vector/quaternion maths. Metres, seconds, radians. Right-handed, +Y up, +Z toward the player.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

constexpr float PI = 3.14159265358979f;
struct vec2 { float x = 0, y = 0; };
struct vec3 {
    float x = 0, y = 0, z = 0;
    float& operator[](int i) { return (&x)[i]; }
    float operator[](int i) const { return (&x)[i]; }
};
struct vec4 {
    float x = 0, y = 0, z = 0, w = 0;
    vec4() = default;
    vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
    vec4(vec3 v, float d) : x(v.x), y(v.y), z(v.z), w(d) {}
    float& operator[](int i) { return (&x)[i]; }
    float operator[](int i) const { return (&x)[i]; }
    vec3 xyz() const { return {x, y, z}; }
};
inline vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline vec2 operator*(vec2 a, float s) { return {a.x * s, a.y * s}; }
inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
inline vec4 operator*(vec4 a, float s) { return {a.x * s, a.y * s, a.z * s, a.w * s}; }
inline vec4 operator+(vec4 a, vec4 b) { return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w}; }
inline vec4 operator-(vec4 a, vec4 b) { return {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w}; }
inline float length(vec2 a) { return std::sqrt(dot(a, a)); }
inline vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
inline vec3 operator*(vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline vec3 operator*(float s, vec3 a) { return a * s; }
inline vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline vec3 operator/(vec3 a, float s) { return a * (1.f / s); }
inline vec3& operator+=(vec3& a, vec3 b) { return a = a + b; }
inline vec3& operator-=(vec3& a, vec3 b) { return a = a - b; }
inline vec3& operator*=(vec3& a, float s) { return a = a * s; }
inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(vec3 a) { return std::sqrt(dot(a, a)); }
inline float len2(vec3 a) { return dot(a, a); }
inline float lum(vec3 c) { return 0.2126f * c.x + 0.7152f * c.y + 0.0722f * c.z; }
inline vec3 normalize(vec3 a) {
    float l = length(a);
    return l > 1e-12f ? a * (1.f / l) : vec3{0, 1, 0};
}
inline vec3 clampLen(vec3 v, float most) { const float l = length(v); return l > most ? v * (most / l) : v; }
inline vec3 vabs(vec3 a) { return {std::fabs(a.x), std::fabs(a.y), std::fabs(a.z)}; }
inline vec3 vmin(vec3 a, vec3 b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
inline vec3 vmax(vec3 a, vec3 b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sq(float x) { return x * x; }
inline float sat(float x) { return clampf(x, 0.f, 1.f); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline vec3 lerp(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
inline vec2 lerp(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
inline vec4 lerp(vec4 a, vec4 b, float t) { return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t), lerp(a.w, b.w, t)}; }
inline float smooth(float a, float b, float x) {
    float t = sat((x - a) / (b - a));
    return t * t * (3 - 2 * t);
}
// Frame-rate independent exponential approach.
inline float approach(float x, float target, float rate, float dt) { return target + (x - target) * std::exp(-rate * dt); }
inline vec3 approach(vec3 x, vec3 t, float rate, float dt) { return t + (x - t) * std::exp(-rate * dt); }
// A damped spring (stiffness K, damping D). It always goes in short steps: however long one picture takes, it stays calm.
template <class T> inline void spring(T& x, T& v, const T& goal, float K, float D, float dt) {
    const int n = std::max(1, int(std::ceil(dt * 240)));
    const float h = dt / float(n);
    for (int i = 0; i < n; i++) v += ((goal - x) * K - v * D) * h, x += v * h;
}
inline float sgn(float x) { return x < 0 ? -1.f : 1.f; }
// A fixed random direction from a number in 0..1.
inline vec3 rng_dir(float s) {
    float z = 2 * (s * 7.13f - std::floor(s * 7.13f)) - 1, a = s * 39.7f, r = std::sqrt(std::max(0.f, 1 - z * z));
    return {r * std::cos(a), z, r * std::sin(a)};
}
inline float gauss(float x, float s) { return std::exp(-x * x / (2 * s * s)); }

struct quat {
    float x = 0, y = 0, z = 0, w = 1;
};
inline quat operator*(quat a, quat b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline quat conj(quat q) { return {-q.x, -q.y, -q.z, q.w}; }
inline quat normalize(quat q) {
    float l = 1.f / std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w + 1e-20f);
    return {q.x * l, q.y * l, q.z * l, q.w * l};
}
inline vec3 rotate(quat q, vec3 v) {
    vec3 u{q.x, q.y, q.z};
    vec3 t = cross(u, v) * 2.f;
    return v + t * q.w + cross(u, t);
}
inline quat axisAngle(vec3 a, float r) {
    float s = std::sin(r * .5f);
    return {a.x * s, a.y * s, a.z * s, std::cos(r * .5f)};
}
inline quat fromRotVec(vec3 r) {
    float a = length(r);
    return a < 1e-7f ? normalize(quat{r.x * .5f, r.y * .5f, r.z * .5f, 1.f}) : axisAngle(r * (1.f / a), a);
}
inline vec3 toRotVec(quat q) {
    if (q.w < 0) q = {-q.x, -q.y, -q.z, -q.w};
    vec3 v{q.x, q.y, q.z};
    float s = length(v);
    return s < 1e-7f ? v * 2.f : v * (2.f * std::atan2(s, q.w) / s);
}
inline quat slerp(quat a, quat b, float t) { return normalize(a * fromRotVec(toRotVec(conj(a) * b) * t)); }
inline quat fromTo(vec3 a, vec3 b) {
    a = normalize(a), b = normalize(b);
    float d = dot(a, b);
    if (d < -0.9999f) {
        vec3 o = std::fabs(a.x) < .9f ? vec3{1, 0, 0} : vec3{0, 1, 0};
        return axisAngle(normalize(cross(a, o)), PI);
    }
    vec3 c = cross(a, b);
    return normalize(quat{c.x, c.y, c.z, 1 + d});
}
struct mat3 {
    vec3 c[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    vec3 operator*(vec3 v) const { return c[0] * v.x + c[1] * v.y + c[2] * v.z; }
    vec3 tmul(vec3 v) const { return {dot(c[0], v), dot(c[1], v), dot(c[2], v)}; }
    mat3 operator*(const mat3& m) const { return {{*this * m.c[0], *this * m.c[1], *this * m.c[2]}}; }
};
inline mat3 toMat(quat q) { return {{rotate(q, {1, 0, 0}), rotate(q, {0, 1, 0}), rotate(q, {0, 0, 1})}}; }
inline quat fromMat(const mat3& m) {
    float t = m.c[0].x + m.c[1].y + m.c[2].z;
    quat q;
    if (t > 0) {
        float s = std::sqrt(t + 1) * 2;
        q = {(m.c[1].z - m.c[2].y) / s, (m.c[2].x - m.c[0].z) / s, (m.c[0].y - m.c[1].x) / s, .25f * s};
    } else if (m.c[0].x > m.c[1].y && m.c[0].x > m.c[2].z) {
        float s = std::sqrt(1 + m.c[0].x - m.c[1].y - m.c[2].z) * 2;
        q = {.25f * s, (m.c[1].x + m.c[0].y) / s, (m.c[2].x + m.c[0].z) / s, (m.c[1].z - m.c[2].y) / s};
    } else if (m.c[1].y > m.c[2].z) {
        float s = std::sqrt(1 + m.c[1].y - m.c[0].x - m.c[2].z) * 2;
        q = {(m.c[1].x + m.c[0].y) / s, .25f * s, (m.c[2].y + m.c[1].z) / s, (m.c[2].x - m.c[0].z) / s};
    } else {
        float s = std::sqrt(1 + m.c[2].z - m.c[0].x - m.c[1].y) * 2;
        q = {(m.c[2].x + m.c[0].z) / s, (m.c[2].y + m.c[1].z) / s, .25f * s, (m.c[0].y - m.c[1].x) / s};
    }
    return normalize(q);
}
struct mat4 {  // column-major, as GLSL
    float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    float& at(int r, int c) { return m[c * 4 + r]; }
    float at(int r, int c) const { return m[c * 4 + r]; }
};
inline mat4 operator*(const mat4& a, const mat4& b) {
    mat4 r;
    for (int c = 0; c < 4; c++)
        for (int i = 0; i < 4; i++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a.at(i, k) * b.at(k, c);
            r.at(i, c) = s;
        }
    return r;
}
inline vec4 operator*(const mat4& a, vec4 v) {
    vec4 r;
    for (int i = 0; i < 4; i++) r[i] = a.at(i, 0) * v.x + a.at(i, 1) * v.y + a.at(i, 2) * v.z + a.at(i, 3) * v.w;
    return r;
}
mat4 inverse(const mat4& a);
// Reversed-Z infinite projection, Vulkan clip space (y down).
inline mat4 projection(float tanHalfX, float aspect, float zn) {
    mat4 p;
    memset(p.m, 0, sizeof p.m);
    p.at(0, 0) = 1.f / tanHalfX;
    p.at(1, 1) = -aspect / tanHalfX;
    p.at(2, 3) = zn;
    p.at(3, 2) = -1;
    return p;
}
inline mat4 viewMatrix(vec3 pos, vec3 right, vec3 up, vec3 fwd) {
    mat4 v;
    for (int c = 0; c < 3; c++) v.at(0, c) = right[c], v.at(1, c) = up[c], v.at(2, c) = -fwd[c];
    v.at(0, 3) = -dot(right, pos), v.at(1, 3) = -dot(up, pos), v.at(2, 3) = dot(fwd, pos);
    return v;
}
inline mat4 trs(vec3 p, quat q, vec3 s = {1, 1, 1}) {
    mat3 r = toMat(q);
    mat4 m;
    for (int c = 0; c < 3; c++)
        for (int i = 0; i < 3; i++) m.at(i, c) = r.c[c][i] * s[c];
    m.at(0, 3) = p.x, m.at(1, 3) = p.y, m.at(2, 3) = p.z;
    return m;
}

// Deterministic random numbers (PCG32).
struct Rng {
    uint64_t s = 0x853c49e6748fea9bull;
    Rng() = default;
    explicit Rng(uint64_t seed) : s(seed * 6364136223846793005ull + 1442695040888963407ull) { u32(); }
    uint32_t u32() {
        uint64_t o = s;
        s = o * 6364136223846793005ull + 1442695040888963407ull;
        uint32_t x = uint32_t(((o >> 18) ^ o) >> 27), r = uint32_t(o >> 59);
        return (x >> r) | (x << ((-r) & 31));
    }
    float f() { return float(u32() >> 8) * (1.f / 16777216.f); }
    float range(float a, float b) { return a + (b - a) * f(); }
    int below(int n) { return n <= 0 ? 0 : int(uint64_t(u32()) * uint64_t(n) >> 32); }
    bool chance(float p) { return f() < p; }
    float normal() {
        float u = std::max(f(), 1e-7f), v = f();
        return std::sqrt(-2 * std::log(u)) * std::cos(2 * PI * v);
    }
    // Normal, clamped to [0,1].
    float trait(float mean, float sd) { return sat(mean + sd * normal()); }
    vec3 dir() {
        float z = range(-1, 1), a = range(0, 2 * PI), r = std::sqrt(std::max(0.f, 1 - z * z));
        return {r * std::cos(a), z, r * std::sin(a)};
    }
};
// Smooth 1D value noise in [-1,1]; used for tremor and drift.
inline float noise1(float x, uint32_t seed) {
    auto h = [&](int i) {
        uint32_t n = uint32_t(i) * 374761393u + seed * 668265263u;
        n = (n ^ (n >> 13)) * 1274126177u;
        return float((n ^ (n >> 16)) & 0xffff) / 32767.5f - 1.f;
    };
    float f = std::floor(x), t = x - f;
    t = t * t * t * (t * (t * 6 - 15) + 10);
    return lerp(h(int(f)), h(int(f) + 1), t);
}
