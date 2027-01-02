#version 460
#define VERT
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

// One of five values, without an array.
float five(vec4 a, float b, int i) { return i > 3 ? b : i > 2 ? a.w : i > 1 ? a.z : i > 0 ? a.y : a.x; }

// A point of a finger in palm space (mm) and the middle of the finger there. ca: cosine and sine round the finger.
vec3 finger(uint k, int f, float u, vec2 ca, out vec3 mid) {
    float bx = five(vec4(-1.95, -0.66, 0.64, 1.86), 2.35, f), L = five(vec4(4.0, 5.1, 5.4, 4.8), 3.9, f), rad = five(vec4(0.62, 0.70, 0.73, 0.70), 0.80, f);
    float c = A.a[k].curl[f], sp = A.a[k].spread;
    bool th = f == 4;
    vec3 p = th ? vec3(2.2, 1.35, -0.25) : vec3(bx, 5.1 - 0.13 * sq(bx), 0.0);
    float yaw = th ? 0.92 - 0.35 * c + 0.2 * sp : bx * (0.055 + 0.16 * sp);
    vec3 fwd = vec3(sin(yaw), cos(yaw), 0.0), sidev = vec3(cos(yaw), -sin(yaw), 0.0), up = vec3(0, 0, 1);
    if (th) { float h = 0.5 + 0.5 * c; up = normalize(vec3(-0.55 * h, 0.1, 1.0)); sidev = normalize(cross(fwd, up)); }
    // three joints, each a soft bend; walk along the bone
    vec3 bend = c * vec3(1.35, 1.55, 0.95);
    float phi = 0.0, du = u / 8.0;
    [[dont_unroll]] for (int i = 0; i < 8; i++) {
        vec3 x = (float(i) + 0.5) * du + vec3(0.04, 0.0, 0.0);
        phi = dot(bend, smoothstep(vec3(-0.07, 0.35, 0.65), vec3(0.07, 0.49, 0.79), x));
        p += (fwd * cos(phi) - up * sin(phi)) * (L * du);
    }
    mid = p;
    vec3 nz = up * cos(phi) + fwd * sin(phi);
    float knob = 1.0 + 0.10 * exp(-sq((u - 0.42) / 0.07)) + 0.07 * exp(-sq((u - 0.72) / 0.06));
    float tipR = sqrt(max(0.0, 1.0 - sq(max(0.0, (u - 0.86) / 0.14))));
    return p + (sidev * ca.x + nz * ca.y * 0.92) * (rad * mix(1.08, 0.80, u) * knob * tipR);
}
vec3 palm(float u, float v) {
    float th = u * PI, ph = v * 2.0 * PI;
    vec3 d = vec3(sin(th) * cos(ph), -cos(th), sin(th) * sin(ph));
    // superellipsoid: flat back, padded at the thumb
    vec3 s = sign(d) * pow(abs(d) + 1e-6, vec3(0.72, 0.80, 0.86));
    vec3 p = s * vec3(2.75, 3.0, 1.15) + vec3(0.0, 2.75, 0.0);
    p.x *= mix(0.62, 1.0, smoothstep(-0.4, 2.6, p.y));
    vec3 o = p - vec3(1.7, 1.6, -0.9);
    p.z -= 0.45 * exp(-dot(o, o) / 2.2);
    p.z += 0.16 * exp(-sq((p.y - 4.7) / 0.7)) * (0.5 + 0.5 * cos(p.x * 4.9)) * step(0.0, p.z);
    return p;
}
// A point on the arm; mid: the bone there, d: its direction.
vec3 armPoint(uint k, float t, vec2 ca, out vec3 mid, out vec3 d) {
    vec3 s = A.a[k].s, e = A.a[k].e, w = A.a[k].w, hx = A.a[k].hx;
    vec3 C = e * 2.0 - (s + w) * 0.5;
    mid = mix(mix(s, C, t), mix(C, w, t), t);
    d = normalize(mix(C - s, w - C, t) + 1e-7);
    vec3 bn = cross(e - s, w - e);
    bn = dot(bn, bn) > 1e-12 ? normalize(bn) : normalize(cross(d, vec3(0.3, 0.2, 1.0)));
    bn = normalize(bn - d * dot(bn, d));
    // hand frame takes over near the wrist
    vec3 bx = normalize(mix(bn, hx - d * dot(hx, d), smoothstep(0.55, 1.0, t)) + 1e-6), by = cross(d, bx);
    float r = mix(2.45, 1.45, smoothstep(0.0, 1.0, t)) + 0.32 * exp(-sq((t - 0.24) / 0.13)) - 0.22 * exp(-sq((t - 0.50) / 0.07)) + 0.34 * exp(-sq((t - 0.67) / 0.12));
    float e1 = 1.0 + 0.16 * smoothstep(0.75, 1.0, t);
    return mid + (bx * ca.x * e1 + by * ca.y / e1) * r * A.a[k].r * MM;
}
void main() {
    AV v = M.v[gl_VertexIndex];
    uint k = first + gl_InstanceIndex;
    float cut = A.a[k].cut, from = A.a[k].from;
    bool arm = v.part < 0.5, pal = !arm && v.part < 1.5, fin = v.part > 1.5 && v.part < 2.5, cap = v.part > 2.5;
    bool gone = ((pal || fin) && cut < 0.999) || (cap && (v.finger < 0.5 ? cut >= 0.999 : from <= 0.001)) || cut <= from;
    oI = k;
    oU = vec4(v.part, v.u, v.v, v.finger);
    oT = clamp(v.u, from, cut);
    if (gone) { gl_Position = vec4(2, 2, 2, 1); oP = oN = oKey = oFill = oFillC = vec3(0); return; }
    // the point itself and four neighbours, for the normal; one loop keeps the program short
    float e1 = pal ? 0.02 : 0.015;
    vec3 P = vec3(0), cen = vec3(0), du = vec3(0), dv = vec3(0), back = vec3(0);
    vec3 W = A.a[k].w, hx = A.a[k].hx * A.a[k].side, hy = A.a[k].hy, hz = A.a[k].hz;
    float scale = A.a[k].r * MM;
    [[dont_unroll]] for (int j = 0; j < 5; j++) {
        float u = v.u, x = v.v;
        if (j == 1) u += e1;
        else if (j == 2) u -= e1;
        else if (j == 3) x += 0.02;
        else if (j == 4) x -= 0.02;
        vec2 ca = vec2(cos(x * 2.0 * PI), sin(x * 2.0 * PI));
        vec3 q, m, d;
        if (arm) q = armPoint(k, clamp(u, max(from, 0.0), min(cut, 1.0)), ca, m, d);
        else if (cap) {
            // caps over a severed end: u 0 centre .. 1 rim
            q = armPoint(k, v.finger < 0.5 ? min(cut, 1.0) : max(from, 0.0), ca, m, d);
            if (v.finger > 0.5) d = -d;
            q = mix(m, q, u) + d * MM * (0.55 * (1.0 - u * u) + 0.35 * (vnoise(vec2(u * 3.0, x * 9.0) + A.a[k].seed * 9.0) - 0.5));
            m -= d * 0.004;
        } else {
            if (pal) { q = palm(u, x); m = vec3(0.0, 2.7, 0.0); }
            else q = finger(k, int(v.finger), clamp(u, 0.0, 1.0), ca, m);
            q = W + (hx * q.x + hy * (q.y - 0.9) + hz * q.z) * scale;
            m = W + (hx * m.x + hy * (m.y - 0.9) + hz * m.z) * scale;
        }
        if (j == 0) { P = q; cen = m; }
        else if (j == 1) du = q;
        else if (j == 2) { back = q; du -= q; }
        else if (j == 3) dv = q;
        else dv -= q;
    }
    vec3 n = cross(du, dv);
    if (dot(n, n) < 1e-18) n = fin ? P - back : pal ? P - cen : hy;
    // make it point outward
    if (dot(n, P - cen) < 0.0) n = -n;
    oP = P;
    oN = normalize(n);
    vertexLight(F, P, oKey, oFill, oFillC);
    gl_Position = F.vp * vec4(P, 1.0);
}
