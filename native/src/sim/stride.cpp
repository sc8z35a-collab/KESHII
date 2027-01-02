#include "sim/stride.h"

#include <algorithm>
#include <cmath>

namespace stride {
namespace {
constexpr float STAND = 0.62f;                                  // the share of a double step that a foot spends on the ground
constexpr float D2R = PI / 180;
vec3 ahead(float yaw) { return {std::sin(yaw), 0, std::cos(yaw)}; }
vec3 left(float yaw) { return {std::cos(yaw), 0, -std::sin(yaw)}; }
float wrapPi(float a) { return std::remainder(a, 2 * PI); }
float frac(float x) { return x - std::floor(x); }
float ease(float t) { t = sat(t); return t * t * (3 - 2 * t); }
// A double step gets longer with the speed: at a stroll 1.1 m, in a hurry 1.6 m for someone of 1.70 m.
float reach(float v, float tall) { return tall * (0.36f + 0.36f * std::sqrt(std::max(0.f, v) * 1.7f / tall)); }
// The turn that takes one direction and what lies across it to another pair.
mat3 basis(vec3 d, vec3 f) { d = normalize(d); f = normalize(f - d * dot(f, d)); return {{d, f, cross(d, f)}}; }
mat3 turned(vec3 d0, vec3 f0, vec3 d1, vec3 f1) {
    const mat3 a = basis(d0, f0), b = basis(d1, f1);
    mat3 r;
    for (int i = 0; i < 3; i++) { vec3 e{}; (&e.x)[i] = 1; r.c[i] = b * a.tmul(e); }
    return r;
}
mat4 carry(const mat3& r, vec3 from, vec3 to) {
    mat4 m = trs({}, {});
    const vec3 t = to - r * from;
    for (int k = 0; k < 3; k++) m.at(k, 0) = r.c[0][k], m.at(k, 1) = r.c[1][k], m.at(k, 2) = r.c[2][k], m.at(k, 3) = t[k];
    return m;
}
mat3 about(vec3 axis, float a) { return toMat(axisAngle(normalize(axis), a)); }
// Heel first, then flat, then over the ball of the foot; in the air the toes come up again. Degrees, up is positive.
float tilt(float f, float k) {
    if (f < STAND) {
        const float u = f / STAND;
        return u < 0.14f ? 19 * k * (1 - ease(u / 0.14f)) : u > 0.56f ? -46 * k * sq((u - 0.56f) / 0.44f) : 0;
    }
    const float t = (f - STAND) / (1 - STAND);
    return t < 0.45f ? lerp(-46.f, 4.f, ease(t / 0.45f)) * k : lerp(4.f, 19.f, ease((t - 0.45f) / 0.55f)) * k;
}
// An arm that reaches for something: the elbow falls where elbows fall, down, back and a little outwards.
void reachFor(std::vector<vec3>& at, std::vector<mat3>& rot, const std::vector<vec3>& R, int i, const mat3& top, vec3 to, float curl) {
    const float s = i ? -1.f : 1.f;
    const size_t S = size_t(i ? CLAV_R : CLAV_L), U = S + 1, F = S + 2, H = S + 3;
    at[S] = at[SPINE3] + rot[SPINE3] * (R[S] - R[SPINE3]), rot[S] = top, at[U] = at[S] + rot[S] * (R[U] - R[S]);
    const vec3 r0 = R[F] - R[U], r1 = R[H] - R[F];
    const float a = length(r0), b = length(r1);
    vec3 d = to - at[U];
    const float D = std::clamp(length(d), std::fabs(a - b) + 0.03f, (a + b) * 0.995f);
    d = length(d) > 1e-4f ? normalize(d) : top * vec3{0, -1, 0};
    vec3 n = top * vec3{s * 0.45f, -0.75f, -0.50f};
    n = n - d * dot(n, d), n = length(n) > 1e-3f ? normalize(n) : top * vec3{s, 0, 0};
    const float x = (a * a - b * b + D * D) / (2 * D), y = std::sqrt(std::max(0.f, a * a - x * x));
    const vec3 du = d * x + n * y, df = d * D - du, h0 = cross(r0, r1), h1 = cross(n, d);
    rot[U] = turned(r0, h0, du, h1), at[F] = at[U] + du, rot[F] = turned(r1, h0, df, h1), at[H] = at[F] + df, rot[H] = rot[F];
    const vec3 across_ = normalize(R[H + 1] - R[H + 7]);
    for (size_t q = H + 1; q <= H + 15; q++) {
        const size_t finger = (q - H - 1) / 3, up = (q - H - 1) % 3 ? q - 1 : H;
        at[q] = at[up] + rot[up] * (R[q] - R[up]), rot[q] = rot[up] * about(across_, s * (finger == 4 ? 0.5f * curl : curl));
    }
}
}  // namespace

void shrink(std::vector<mat4>& bones, float k) { for (mat4& m : bones) for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) m.at(r, c) *= k; }

void shape(const Shape& s, const std::vector<vec3>& R, std::vector<mat4>& out) {
    out.assign(BONES, trs({}, {}));
    if (R.size() < size_t(BONES)) return;
    std::vector<vec3> at(BONES);
    std::vector<mat3> rot(BONES);
    const mat3 Y = about({0, 1, 0}, s.yaw), pel = Y * about({1, 0, 0}, s.lean) * about({0, 0, 1}, s.roll), top = pel * about({1, 0, 0}, s.bend);
    auto hang = [&](int b, int up) { at[size_t(b)] = at[size_t(up)] + rot[size_t(up)] * (R[size_t(b)] - R[size_t(up)]); };
    at[PELVIS] = s.at, rot[PELVIS] = pel;
    hang(SPINE1, PELVIS), rot[SPINE1] = pel * about({1, 0, 0}, s.bend * 0.33f), hang(SPINE2, SPINE1), rot[SPINE2] = pel * about({1, 0, 0}, s.bend * 0.66f), hang(SPINE3, SPINE2), rot[SPINE3] = top;
    hang(NECK, SPINE3);
    const vec3 l = normalize(top.tmul(s.look));
    const float ly = std::clamp(std::atan2(l.x, l.z), -1.1f, 1.1f) * s.seen, lp = std::clamp(std::asin(std::clamp(l.y, -1.f, 1.f)), -0.8f, 0.7f) * s.seen;
    rot[NECK] = top * about({0, 1, 0}, ly * 0.45f) * about({1, 0, 0}, -lp * 0.45f), hang(HEAD, NECK), rot[HEAD] = top * about({0, 1, 0}, ly) * about({1, 0, 0}, -lp);
    for (int i = 0; i < 2; i++) {
        const int T = i ? THIGH_R : THIGH_L, C = T + 1, A = T + 2, B = T + 3;
        hang(T, PELVIS);
        const vec3 H = at[size_t(T)];
        const float a = length(R[size_t(C)] - R[size_t(T)]), b = length(R[size_t(A)] - R[size_t(C)]);
        vec3 d = s.foot[i] - H;
        const float D = std::clamp(length(d), std::fabs(a - b) + 0.05f, (a + b) * 0.998f);
        d = normalize(d);
        vec3 n = pel * (s.knee + vec3{i ? -0.12f : 0.12f, 0, 0});
        n = n - d * dot(n, d), n = length(n) > 1e-3f ? normalize(n) : pel * vec3{0, 0, 1};
        const float x = (a * a - b * b + D * D) / (2 * D), y = std::sqrt(std::max(0.f, a * a - x * x));
        const vec3 knee = H + d * x + n * y, foot = H + d * D;
        rot[size_t(T)] = turned(R[size_t(C)] - R[size_t(T)], {0, 0, 1}, knee - H, n), at[size_t(C)] = knee;
        rot[size_t(C)] = turned(R[size_t(A)] - R[size_t(C)], {0, 0, 1}, foot - knee, n), at[size_t(A)] = foot;
        rot[size_t(A)] = Y * about({0, 1, 0}, (i ? -1.f : 1.f) * 6 * D2R) * about({1, 0, 0}, s.toe[i]), hang(B, A), rot[size_t(B)] = rot[size_t(A)];
    }
    for (int i = 0; i < 2; i++) reachFor(at, rot, R, i, top, s.hands.on[i] ? s.hands.at[i] : at[SPINE3] + top * vec3{(i ? -1.f : 1.f) * 0.17f * R[HEAD].y, -0.34f * R[HEAD].y, 0.05f * R[HEAD].y}, s.hands.on[i] ? s.hands.curl : 0.25f);
    for (int b = 0; b < BONES; b++) out[size_t(b)] = carry(rot[size_t(b)], R[size_t(b)], at[size_t(b)]);
}

void put(Walk& w, vec3 p, float yaw, float tall, const Ground& ground) {
    w.p = p, w.yaw = yaw, w.v = 0, w.ph = 0, w.hip = 0;
    for (int i = 0; i < 2; i++) {
        Foot& f = w.foot[i];
        f.at = p + left(yaw) * ((i ? -1.f : 1.f) * 0.062f * tall), f.at.y = ground(f.at), f.from = f.at, f.yaw = f.yaw0 = yaw, f.air = false;
    }
}

void step(Walk& w, float want, float to, float tall, float dt, const Ground& ground, const vec3* by) {
    if (by) w.v = std::hypot(by->x, by->z);
    else
    // nobody starts or stops at once: up to 1.1 m/s in a second, stopping somewhat faster
    w.v += std::clamp(want - w.v, -1.9f * dt, 1.1f * dt);
    const float off = wrapPi(to - w.yaw), most = 2.6f - 0.7f * std::min(w.v, 2.f);
    w.turn += (std::clamp(off * 3.2f, -most, most) - w.turn) * (1 - std::exp(-dt * 7));
    w.yaw = wrapPi(w.yaw + w.turn * dt);
    const vec3 go = by && w.v > 0.02f ? vec3{by->x, 0, by->z} * (1 / w.v) : ahead(w.yaw);
    if (!by) w.p += go * (w.v * dt);
    w.breath += dt * (0.25f + 0.10f * w.v);
    w.landed = -1;
    const float L = reach(w.v, tall);
    float rate = w.v / L;
    if (w.v < 0.25f) {
        // standing: one more step, until both feet are where they belong
        bool tidy = true;
        for (int i = 0; i < 2; i++) {
            const vec3 home = w.p + left(w.yaw) * ((i ? -1.f : 1.f) * 0.062f * tall), d = w.foot[i].at - home;
            tidy &= !w.foot[i].air && std::hypot(d.x, d.z) < 0.055f && std::fabs(wrapPi(w.foot[i].yaw - w.yaw)) < 0.5f;
        }
        rate = tidy ? 0 : std::max(rate, 0.62f);
    }
    w.ph = frac(w.ph + rate * dt);
    for (int i = 0; i < 2; i++) {
        Foot& f = w.foot[i];
        const float s = i ? -1.f : 1.f, q = frac(w.ph + 0.5f * float(i));
        if (q < STAND || rate <= 0) { if (f.air) f.air = false, w.landed = i; continue; }
        const float t = (q - STAND) / (1 - STAND);
        if (!f.air) f.air = true, f.from = f.at, f.yaw0 = f.yaw;
        // where it will be needed: under the hip as it will be, and half a stand further on
        const float rest_ = (1 - t) * (1 - STAND) / std::max(rate, 0.05f), yaw = w.yaw + w.turn * (rest_ + 0.12f);
        vec3 goal = w.p + (by ? go : ahead(w.yaw + w.turn * rest_ * 0.5f)) * (w.v * rest_ + 0.5f * STAND * L * sat(w.v / 0.25f) * 0.92f) + left(yaw) * (s * lerp(0.062f, 0.040f, sat(w.v)) * tall);
        goal.y = ground(goal + vec3{0, 0.35f, 0});
        const float e = ease(t);
        f.at = lerp(f.from, goal, e);
        f.at.y = lerp(f.from.y, goal.y, ease(t * 1.5f)) + tall * (0.014f + 0.018f * sat(w.v)) * std::sin(PI * t) + std::fabs(goal.y - f.from.y) * 0.35f * std::sin(PI * t);
        f.yaw = f.yaw0 + wrapPi(yaw - f.yaw0) * e;
    }
    w.p.y += (0.5f * (std::min(w.foot[0].at.y, w.foot[1].at.y) + 0.5f * (w.foot[0].at.y + w.foot[1].at.y)) - w.p.y) * (1 - std::exp(-dt * 9));
    w.sway += dt;
}

void pose(const Walk& w, const std::vector<vec3>& R, float tall, std::vector<mat4>& out, const Grasp* grasp) {
    out.assign(BONES, trs({}, {}));
    if (R.size() < size_t(BONES)) return;
    const float k = sat(w.v / 1.25f), idle = 1 - sat(w.v / 0.4f), th = w.ph * 2 * PI;
    const float cy = std::cos(th), sy = std::sin(th);
    const mat3 Y = about({0, 1, 0}, w.yaw);
    const vec3 go = ahead(w.yaw), lf = left(w.yaw);
    // ---- the feet: the ankle turns about the heel or the ball, whichever is down
    vec3 ankle[2], fwd[2];
    mat3 footR[2];
    float pitch[2];
    for (int i = 0; i < 2; i++) {
        const int A = i ? FOOT_R : FOOT_L, B = i ? BALL_R : BALL_L;
        const Foot& f = w.foot[i];
        const float out_ = (i ? -1.f : 1.f) * 6 * D2R;
        const mat3 y = about({0, 1, 0}, f.yaw + out_);
        pitch[i] = tilt(frac(w.ph + 0.5f * float(i)), w.v < 0.02f && !f.air ? 0.f : 0.35f + 0.65f * k);
        if (!f.air && w.v < 0.25f) pitch[i] *= w.v / 0.25f;
        const vec3 a = R[A], ball{0, 0, R[B].z - a.z}, heel{0, 0, -0.034f * tall}, up{0, a.y, 0};
        const mat3 p = about({1, 0, 0}, -pitch[i] * D2R);
        const vec3 piv = pitch[i] < 0 ? ball : heel;
        footR[i] = y * p;
        ankle[i] = f.at + y * (piv + p * (up - piv));
        fwd[i] = y * vec3{0, 0, 1};
    }
    // ---- the trunk: as high as the legs allow, over the foot that carries
    const float lean = 0.030f * w.v;
    const float side = 0.012f * tall * (sy * k) + idle * 0.007f * std::sin(w.sway * 0.31f);      // towards the left foot while that one stands
    const float roll = 0.055f * k * sy, twist = 0.10f * k * cy;
    vec3 P = w.p + lf * side + go * (0.012f * k * std::sin(2 * th));
    const mat3 pel = Y * about({0, 1, 0}, -twist) * about({0, 0, 1}, -roll);
    float h = 1e9f;
    for (int i = 0; i < 2; i++) {
        const int T = i ? THIGH_R : THIGH_L, C = T + 1, A = T + 2;
        const float leg = length(R[C] - R[T]) + length(R[A] - R[C]);
        const vec3 o = pel * (R[T] - R[PELVIS]);
        const float dx = P.x + o.x - ankle[i].x, dz = P.z + o.z - ankle[i].z, r = leg * (w.foot[i].air ? 0.9985f : 0.9945f);
        h = std::min(h, ankle[i].y + std::sqrt(std::max(0.05f, r * r - dx * dx - dz * dz)) - o.y);
    }
    P.y = std::min(h, w.p.y + R[PELVIS].y) + w.hip;
    std::vector<vec3> at(BONES);
    std::vector<mat3> rot(BONES);
    at[PELVIS] = P, rot[PELVIS] = pel;
    auto hang = [&](int b, int up) { at[size_t(b)] = at[size_t(up)] + rot[size_t(up)] * (R[size_t(b)] - R[size_t(up)]); };
    const float air = 0.010f * std::sin(w.breath * 2 * PI);
    const mat3 top = Y * about({0, 1, 0}, twist * 0.8f) * about({1, 0, 0}, lean + air * 0.5f) * about({0, 0, 1}, 0.35f * roll);
    // three turns between the pelvis and the shoulders
    const quat q0 = fromMat(pel), q1 = fromMat(top);
    auto between = [&](float t) { quat b = q1; if (q0.x * b.x + q0.y * b.y + q0.z * b.z + q0.w * b.w < 0) b = {-b.x, -b.y, -b.z, -b.w}; return toMat(normalize(quat{lerp(q0.x, b.x, t), lerp(q0.y, b.y, t), lerp(q0.z, b.z, t), lerp(q0.w, b.w, t)})); };
    hang(SPINE1, PELVIS), rot[SPINE1] = between(0.33f), hang(SPINE2, SPINE1), rot[SPINE2] = between(0.66f), hang(SPINE3, SPINE2), rot[SPINE3] = top;
    // ---- the head keeps still in the world and turns to what it looks at
    const vec3 l = normalize(w.look);
    const float ly = std::clamp(wrapPi(std::atan2(l.x, l.z) - w.yaw), -1.15f, 1.15f) * w.seen, lp = std::clamp(std::asin(std::clamp(l.y, -1.f, 1.f)), -0.9f, 0.5f) * w.seen + (w.busy == 1 ? -0.42f * (1 - w.seen) : 0.f);
    hang(NECK, SPINE3), rot[NECK] = Y * about({0, 1, 0}, ly * 0.45f) * about({1, 0, 0}, lean * 0.6f - lp * 0.45f);
    hang(HEAD, NECK), rot[HEAD] = Y * about({0, 1, 0}, ly) * about({1, 0, 0}, -lp);
    // ---- the legs
    for (int i = 0; i < 2; i++) {
        const int T = i ? THIGH_R : THIGH_L, C = T + 1, A = T + 2, B = T + 3;
        hang(T, PELVIS);
        const vec3 H = at[size_t(T)];
        const float a = length(R[size_t(C)] - R[size_t(T)]), b = length(R[size_t(A)] - R[size_t(C)]);
        vec3 d = ankle[i] - H;
        const float D = std::clamp(length(d), std::fabs(a - b) + 0.02f, (a + b) * 0.9995f);
        d = normalize(d);
        const vec3 f = normalize(fwd[i] * 0.55f + pel * vec3{0, 0, 0.45f}), n = normalize(f - d * dot(f, d));
        const float x = (a * a - b * b + D * D) / (2 * D), y = std::sqrt(std::max(0.f, a * a - x * x));
        const vec3 knee = H + d * x + n * y, foot = H + d * D;
        rot[size_t(T)] = turned(R[size_t(C)] - R[size_t(T)], {0, 0, 1}, knee - H, n), at[size_t(C)] = knee;
        rot[size_t(C)] = turned(R[size_t(A)] - R[size_t(C)], {0, 0, 1}, foot - knee, n), at[size_t(A)] = foot;
        rot[size_t(A)] = footR[i], hang(B, A);
        // the toes stay on the ground while the heel rises
        rot[size_t(B)] = pitch[i] < 0 && !w.foot[i].air ? about({0, 1, 0}, w.foot[i].yaw + (i ? -1.f : 1.f) * 6 * D2R) : footR[i];
    }
    // ---- the arms hang and swing against the legs
    for (int i = 0; i < 2; i++) {
        const float s = i ? -1.f : 1.f;
        if (grasp && grasp->on[i]) { reachFor(at, rot, R, i, top, grasp->at[i], grasp->curl); continue; }
        const int S = i ? CLAV_R : CLAV_L, U = S + 1, F = S + 2, H = S + 3;
        hang(S, SPINE3), rot[size_t(S)] = top * about({0, 0, 1}, s * -0.02f), hang(U, S);
        float swing = -s * cy * 0.42f * k - 0.05f, bend = 0.20f + 0.16f * k + 0.26f * k * std::max(0.f, -s * cy), wide = 0.13f, across = 0.04f;
        if (w.busy == 1 && i == 1) swing = 0.42f, bend = 1.75f, wide = 0.10f, across = 0.45f;
        if (w.busy == 2 && i == 0) swing = swing * 0.35f + 0.05f, bend = 0.12f, wide = 0.19f, across = 0;
        if (w.busy == 3) swing = -0.42f, bend = 0.62f, wide = 0.14f, across = 0.75f;
        const mat3 B = top * about({0, 1, 0}, -twist * 0.6f);
        auto dir = [&](float a, float in) { return normalize(B * vec3{s * wide - s * in * std::fabs(std::sin(a)), -std::cos(a), std::sin(a)}); };
        const vec3 du = dir(swing, 0), df = w.busy == 3 ? normalize(B * vec3{-s * 0.75f, -0.72f, -0.18f}) : dir(swing + bend, across);
        const vec3 r0 = R[size_t(F)] - R[size_t(U)], r1 = R[size_t(H)] - R[size_t(F)], h0 = cross(r0, r1), h1 = cross(du, df);
        rot[size_t(U)] = turned(r0, h0, du, h1), hang(F, U), rot[size_t(F)] = turned(r1, h0, df, h1), hang(H, F), rot[size_t(H)] = rot[size_t(F)];
        for (int b = H + 1; b <= H + 15; b++) {
            const int finger = (b - H - 1) / 3, joint = (b - H - 1) % 3;
            const int up = joint ? b - 1 : H;
            hang(b, up);
            // half closed, as a hand hangs; bent about the line across the knuckles
            const vec3 across_ = normalize(R[size_t(H + 1)] - R[size_t(H + 7)]);
            const float curl = finger == 4 ? 0.10f : (w.busy == 2 && i == 0 ? 0.75f : 0.24f) + 0.03f * float(finger);
            rot[size_t(b)] = rot[size_t(up)] * about(across_, s * curl);
        }
    }
    for (int b = 0; b < BONES; b++) out[size_t(b)] = carry(rot[size_t(b)], R[size_t(b)], at[size_t(b)]);
}
}  // namespace stride
