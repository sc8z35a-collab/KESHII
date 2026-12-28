#version 460
#include "common.glsl"
#include "eraser.glsl"
#include "arm.glsl"
#include "shade.glsl"
struct AV { float part, u, v, finger; };
layout(buffer_reference, scalar) readonly buffer AVRef { AV v[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; ArmRef A; AVRef M; BoxRef B; uint first; };
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec4 oU;       // part, u, v, finger
layout(location = 3) out vec3 oKey;
layout(location = 4) out vec3 oFill;
layout(location = 5) out vec3 oFillC;
layout(location = 6) flat out uint oI;
layout(location = 7) out float oT;
const float MM = 0.001;

vec3 finger(Arm a, int f, float u, float ang) {      // palm space, mm
    const float bx[5] = float[](-1.95, -0.66, 0.64, 1.86, 2.35), len[5] = float[](4.0, 5.1, 5.4, 4.8, 3.9), rad[5] = float[](0.62, 0.70, 0.73, 0.70, 0.80);
    float c = a.curl[f], sp = a.spread;
    bool th = f == 4;
    vec3 base = th ? vec3(2.2, 1.35, -0.25) : vec3(bx[f], 5.1 - 0.13 * sq(bx[f]), 0.0);
    float yaw = th ? 0.92 - 0.35 * c + 0.2 * sp : bx[f] * (0.055 + 0.16 * sp);
    vec3 fwd = vec3(sin(yaw), cos(yaw), 0.0), sidev = vec3(cos(yaw), -sin(yaw), 0.0), up = vec3(0, 0, 1);
    if (th) { float k = 0.5 + 0.5 * c; up = normalize(vec3(-0.55 * k, 0.1, 1.0)); sidev = normalize(cross(fwd, up)); }
    float L = len[f], phi = 0.0;
    vec3 p = base, dir = fwd;
    float bend[3] = float[](c * 1.35, c * 1.55, c * 0.95);
    const float J[3] = float[](0.0, 0.42, 0.72);
    int N = 8;
    float du = u / float(N);
    for (int i = 0; i < N; i++) {
        float x = (float(i) + 0.5) * du;
        phi = 0.0;
        for (int j = 0; j < 3; j++) phi += bend[j] * smoothstep(J[j] - 0.07, J[j] + 0.07, x + (j == 0 ? 0.04 : 0.0));
        dir = fwd * cos(phi) - up * sin(phi);
        p += dir * (L * du);
    }
    vec3 nz = up * cos(phi) + fwd * sin(phi);
    float knob = 1.0 + 0.10 * exp(-sq((u - 0.42) / 0.07)) + 0.07 * exp(-sq((u - 0.72) / 0.06));
    float tipR = sqrt(max(0.0, 1.0 - sq(max(0.0, (u - 0.86) / 0.14))));
    float r = rad[f] * mix(1.08, 0.80, u) * knob * tipR;
    vec3 rd = sidev * cos(ang) + nz * sin(ang) * 0.92;
    return p + rd * r;
}
vec3 palm(float u, float v) {
    float th = u * PI, ph = v * 2.0 * PI;
    vec3 d = vec3(sin(th) * cos(ph), -cos(th), sin(th) * sin(ph));
    // superellipsoid: flat back, padded at the thumb
    vec3 s = sign(d) * pow(abs(d), vec3(0.72, 0.80, 0.86));
    vec3 p = s * vec3(2.75, 3.0, 1.15) + vec3(0.0, 2.75, 0.0);
    p.x *= mix(0.62, 1.0, smoothstep(-0.4, 2.6, p.y));
    p.z -= 0.45 * exp(-dot(p - vec3(1.7, 1.6, -0.9), p - vec3(1.7, 1.6, -0.9)) / 2.2);
    p.z += 0.16 * exp(-sq((p.y - 4.7) / 0.7)) * (0.5 + 0.5 * cos(p.x * 4.9)) * step(0.0, p.z);
    return p;
}
vec3 armPoint(Arm a, float t, float ang) {
    vec3 C = a.e * 2.0 - (a.s + a.w) * 0.5;
    vec3 p = mix(mix(a.s, C, t), mix(C, a.w, t), t), d = normalize(mix(C - a.s, a.w - C, t) + 1e-7);
    vec3 bn = cross(a.e - a.s, a.w - a.e);
    bn = dot(bn, bn) > 1e-12 ? normalize(bn) : normalize(cross(d, vec3(0.3, 0.2, 1.0)));
    bn = normalize(bn - d * dot(bn, d));
    // hand frame takes over near the wrist
    vec3 bx = normalize(mix(bn, a.hx - d * dot(a.hx, d), smoothstep(0.55, 1.0, t)) + 1e-6), by = cross(d, bx);
    float r = mix(2.45, 1.45, smoothstep(0.0, 1.0, t)) + 0.32 * exp(-sq((t - 0.24) / 0.13)) - 0.22 * exp(-sq((t - 0.50) / 0.07)) + 0.34 * exp(-sq((t - 0.67) / 0.12));
    r *= a.r;
    float e1 = 1.0 + 0.16 * smoothstep(0.75, 1.0, t);
    return p + (bx * cos(ang) * e1 + by * sin(ang) / e1) * r * MM;
}
vec3 hand(Arm a, vec3 p) { return a.w + (a.hx * a.side * p.x + a.hy * (p.y - 0.9) + a.hz * p.z) * a.r * MM; }
vec3 eval(Arm a, AV v, float du, float dv) {
    float u = v.u + du, w = v.v + dv;
    if (v.part < 0.5) return armPoint(a, clamp(u, max(a.from, 0.0), min(a.cut, 1.0)), w * 2.0 * PI);
    if (v.part < 1.5) return hand(a, palm(u, w));
    if (v.part < 2.5) return hand(a, finger(a, int(v.finger), u, w * 2.0 * PI));
    // caps over a severed end: u 0 centre .. 1 rim
    float t = v.finger < 0.5 ? min(a.cut, 1.0) : max(a.from, 0.0);
    vec3 r = armPoint(a, t, w * 2.0 * PI), c = (armPoint(a, t, 0.0) + armPoint(a, t, PI)) * 0.5;
    vec3 ax = normalize(armPoint(a, t + 0.02, 0.0) + armPoint(a, t + 0.02, PI) - armPoint(a, t, 0.0) - armPoint(a, t, PI) + 1e-9) * (v.finger < 0.5 ? 1.0 : -1.0);
    return mix(c, r, u) + ax * MM * (0.55 * (1.0 - u * u) + 0.35 * (vnoise(vec2(u * 3.0, w * 9.0) + a.seed * 9.0) - 0.5));
}
void main() {
    AV v = M.v[gl_VertexIndex];
    Arm a = A.a[first + gl_InstanceIndex];
    bool gone = (v.part > 0.5 && v.part < 2.5 && a.cut < 0.999) || (v.part > 2.5 && (v.finger < 0.5 ? a.cut >= 0.999 : a.from <= 0.001)) || a.cut <= a.from;
    oI = first + gl_InstanceIndex;
    oU = vec4(v.part, v.u, v.v, v.finger);
    oT = clamp(v.u, a.from, a.cut);
    if (gone) { gl_Position = vec4(2, 2, 2, 1); oP = oN = oKey = oFill = oFillC = vec3(0); return; }
    vec3 p = eval(a, v, 0.0, 0.0);
    float e1 = v.part > 0.5 && v.part < 1.5 ? 0.02 : 0.015;
    vec3 du = eval(a, v, e1, 0.0) - eval(a, v, -e1, 0.0), dv = eval(a, v, 0.0, 0.02) - eval(a, v, 0.0, -0.02);
    vec3 n = cross(du, dv);
    if (dot(n, n) < 1e-18) n = v.part < 2.5 && v.part > 1.5 ? eval(a, v, 0.0, 0.0) - eval(a, v, -0.08, 0.0) : a.hy;
    // make it point outward
    vec3 cen = v.part < 0.5 ? (armPoint(a, oT, 0.0) + armPoint(a, oT, PI)) * 0.5 : v.part < 1.5 ? hand(a, vec3(0, 2.7, 0)) : v.part < 2.5 ? (hand(a, finger(a, int(v.finger), v.u, 0.0)) + hand(a, finger(a, int(v.finger), v.u, PI))) * 0.5 : (a.s + a.w) * 0.5;
    if (dot(n, p - cen) < 0.0) n = -n;
    oP = p;
    oN = normalize(n);
    vertexLight(F, p, oKey, oFill, oFillC);
    gl_Position = F.vp * vec4(p, 1.0);
}
