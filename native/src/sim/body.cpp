#include "sim/body.h"

namespace body {
HandPose mix(const HandPose& a, const HandPose& b, float t) {
    HandPose r;
    r.wrist = lerp(a.wrist, b.wrist, t);
    r.fwd = normalize(lerp(a.fwd, b.fwd, t));
    r.back = normalize(lerp(a.back, b.back, t));
    for (int i = 0; i < 5; i++) r.curl[i] = lerp(a.curl[i], b.curl[i], t);
    r.spread = lerp(a.spread, b.spread, t);
    r.elbow = lerp(a.elbow, b.elbow, t);
    return r;
}
vec3 mould(const EraserGpu& e, vec3 p) {
    for (int i = 0; i < 6; i++) if (e.dent[i].w > 0) {
        const vec3 d = p - e.dent[i].xyz();
        const float k = dot(d, d) / (e.dent[i].w * e.dent[i].w);
        p += e.dentN[i].xyz() * (e.dentN[i].w * (std::exp(-k * 1.6f) - 0.16f * std::exp(-k * 0.5f)));
    }
    float s = e.seed * 40, w = e.def0.x;
    p += vec3{std::sin(p.y * 0.075f + s) + 0.5f * std::sin(p.y * 0.19f + s * 1.7f), 0.8f * std::sin(p.x * 0.16f + s * 2.1f) * p.y / 70,
              std::sin(p.y * 0.085f + s * 1.3f + 2) * 0.7f} * w;
    float t = p.y / 70 - 0.5f;
    p.x *= 1 + e.def0.y * t;
    p.z *= 1 + e.def0.z * t;
    p.y += e.def0.w * p.x / 15 * smooth(38, 70, p.y);
    return p;
}
vec3 pose(const EraserGpu& e, vec3 p) {
    float st = 1 + e.pose0.x;
    float xz = 1 / std::sqrt(std::max(st, 0.2f));
    auto g = [](float d) { return std::exp(-d * d * 0.5f); };
    xz *= 1 - e.pose1.y * g((p.y - e.pose1.x) / 7.5f);
    xz *= 1 + e.pose1.z * g((p.y - 26) / 13) + e.pose1.w * g((p.y - 20) / 18);
    vec3 q{p.x * xz, p.y * st, p.z * xz};
    for (int i = 0; i < 2; i++) {
        if (e.press[i].w == 0) continue;
        vec3 d = q - e.press[i].xyz();
        float r = e.pressN[i].w, k = dot(d, d) / (r * r);
        q += e.pressN[i].xyz() * (e.press[i].w * (std::exp(-k * 1.6f) - 0.32f * std::exp(-k * 0.45f)));
    }
    float a = e.pose0.w * p.y / 70, c = std::cos(a), s = std::sin(a);
    q = {c * q.x + s * q.z, q.y, -s * q.x + c * q.z};
    float bx = e.pose0.y, bz = e.pose0.z, th = std::sqrt(bx * bx + bz * bz);
    if (th > 1e-3f) {
        float dx = bz / th, dz = bx / th, L = 70 * st, k = th / L, phi = q.y * k, lat = q.x * dx + q.z * dz, R = 1 / k - lat;
        float rx = q.x - dx * lat, rz = q.z - dz * lat, o = 1 / k - R * std::cos(phi);
        q = {rx + dx * o, R * std::sin(phi), rz + dz * o};
    }
    return q;
}
void solveArm(const EraserGpu& e, float side, const HandPose& h, ArmGpu& a) {
    vec3 S = pose(e, mould(e, {side * (HX - 0.6f), SHOULDER_Y, 0.4f}));
    vec3 W = h.wrist, d = W - S;
    float l = std::max(length(d), 1e-3f), L1 = UPPER * a.len, L2 = FORE * a.len, mx = (L1 + L2) * 0.985f;
    if (l > mx) {                                   // rubber gives when it reaches for something
        const float give = std::min(1 + 0.85f * (l / mx - 1), 1.60f);
        L1 *= give, L2 *= give, mx *= give, d = d * (mx / l), l = mx, W = S + d;
    }
    float mn = std::fabs(L1 - L2) + 2.5f;
    if (l < mn) d = d * (mn / l), l = mn, W = S + d;
    vec3 u = d * (1 / l);
    float x = (l * l + L1 * L1 - L2 * L2) / (2 * l), y = std::sqrt(std::max(L1 * L1 - x * x, 0.f));
    vec3 pole = h.elbow - u * dot(h.elbow, u);
    pole = len2(pole) > 1e-6f ? normalize(pole) : normalize(cross(u, vec3{0, 0, 1}));
    vec3 E = S + u * x + pole * y;
    // elbows stay outside the body
    if (std::fabs(E.x) < HX + 1.5f && std::fabs(E.z) < HZ + 1.5f && E.y < 70) E.x = side * (HX + 1.5f);
    a.s = toWorld(e, S), a.e = toWorld(e, E), a.w = toWorld(e, W);
    vec3 fy = normalize(h.fwd), bk = h.back - fy * dot(h.back, fy);
    bk = len2(bk) > 1e-6f ? normalize(bk) : normalize(cross(fy, vec3{side, 0, 0.1f}));
    a.hy = dirWorld(e, fy), a.hz = dirWorld(e, bk), a.hx = cross(a.hy, a.hz);
    a.side = side;
    for (int i = 0; i < 5; i++) a.curl[i] = h.curl[i];
    a.spread = h.spread;
}
}  // namespace body
