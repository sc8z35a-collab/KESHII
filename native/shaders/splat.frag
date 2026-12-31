#version 460
#include "common.glsl"
struct S { vec4 rect; vec4 ax; vec4 amt; vec2 at; int kind; float seed; };
layout(buffer_reference, scalar) readonly buffer SRef { S s[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; SRef A; };
layout(location = 0) in vec2 L;
layout(location = 1) flat in uint I;
layout(location = 2) in vec2 T;
layout(location = 0) out vec4 o;
float cap(vec2 p, vec2 a, vec2 b, float r) { vec2 d = b - a; float t = clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0); return length(p - a - d * t) - r; }
void main() {
    if (any(lessThan(T, vec2(0.0))) || any(greaterThan(T, vec2(1.0)))) discard;
    S s = A.s[I];
    float r = length(L), a = atan(L.y, L.x), sd = s.seed * 91.0;
    float n = vnoise(vec2(a * 2.4 + sd, r * 1.5)), m = 0.0;
    if (s.kind == 0) {                              // falling drop: round, scalloped rim, a few satellites
        // the rim is never regular: a few long tongues, many short ones
        vec2 ci = L / max(r, 1e-3);
        float e = 0.60 + 0.24 * vnoise(ci * 1.3 + sd) + 0.42 * pow(vnoise(ci * 3.4 + sd * 1.7), 3.0) + 0.16 * pow(vnoise(ci * 8.5 + sd * 2.3), 2.0);
        m = smoothstep(e, e - 0.22, r) * (0.75 + 0.6 * smoothstep(e - 0.5, e - 0.12, r));
        vec2 g = L * 3.4 + sd;
        vec2 c = floor(g);
        float k = step(0.86, hash12(c));
        m += k * smoothstep(0.32, 0.18, length(g - c - 0.25 - 0.5 * hash22(c + 3.0))) * smoothstep(1.55, 0.8, r) * step(e, r) * 0.7;
    } else if (s.kind == 1) {                       // smear along x
        float y = L.y + 0.10 * sin(L.x * 2.0 + sd);
        float st = vnoise(vec2(L.x * 1.1 + sd, y * 9.0)) * 0.7 + vnoise(vec2(L.x * 2.2, y * 23.0 + sd)) * 0.4;
        m = smoothstep(1.0, 0.7, abs(y)) * smoothstep(1.25, 0.2, abs(L.x) + 0.45 * (st - 0.5)) * smoothstep(0.28, 0.75, st + 0.35 * (1.0 - r));
    } else if (s.kind == 2) {                       // spray of fine drops, denser and larger near the origin (left)
        for (int k = 0; k < 3; k++) {
            float f = 3.0 + float(k) * 3.6;
            vec2 g = L * f + sd * (float(k) + 1.0), c = floor(g), h = hash22(c);
            float x = (c.x + h.x - sd * (float(k) + 1.0)) / f, y = (c.y + h.y - sd * (float(k) + 1.0)) / f;
            float in_ = smoothstep(0.62, 0.15, abs(y) / (0.35 + 0.55 * (x + 1.3))) * smoothstep(1.4, -0.9, x) * step(-1.35, x);
            float on = step(1.0 - 0.75 * in_, hash12(c + 7.0));
            vec2 q = (g - c - 0.2 - 0.6 * h) * vec2(0.62, 1.0);
            m += on * smoothstep(0.30, 0.14, length(q)) * (0.45 + 0.8 * hash12(c + 2.0));
        }
    } else if (s.kind == 3) {                       // knuckles
        for (int k = 0; k < 4; k++) m = max(m, smoothstep(0.30, 0.12, length((L - vec2(-0.66 + 0.44 * float(k), 0.10 * float((k == 1 || k == 2) ? -1 : 1))) * vec2(1.0, 0.8))) * (0.6 + 0.6 * n));
    } else if (s.kind == 4) {                       // open hand, fingers toward -y
        float d = length((L - vec2(0.0, 0.45)) * vec2(1.0, 1.05)) - 0.40;
        for (int k = 0; k < 4; k++) { float x = -0.33 + 0.22 * float(k); d = min(d, cap(L, vec2(x, 0.02), vec2(x * 1.55, -0.70 - 0.12 * (1.5 - abs(float(k) - 1.6))), 0.088)); }
        d = min(d, cap(L, vec2(0.30, 0.40), vec2(0.80, 0.02), 0.10));
        float sk = vnoise(L * 5.0 + sd);
        m = smoothstep(0.03, -0.05, d) * smoothstep(0.20, 0.55, sk + 0.25) * (0.7 + 0.5 * vnoise(L * 14.0 + sd));
    } else if (s.kind == 5) {                       // welling out of a wound
        m = smoothstep(1.0, 0.25, r * (0.8 + 0.5 * n));
    } else if (s.kind == 6) {                       // dust, grime
        m = smoothstep(1.15, 0.1, r) * smoothstep(0.25, 0.8, fbm(L * 2.6 + sd) + 0.25 * (1.0 - r));
    } else if (s.kind == 7) {                       // even veil
        m = 1.0;
    } else if (s.kind == 9) {                       // a drop that came in at an angle: a tear with its tail in the direction of flight (+x)
        float x = L.x + 0.05 * (n - 0.5), wd = x < -0.05 ? sqrt(max(0.0, 1.0 - sq((x + 0.05) / 0.92))) : pow(max(0.0, 1.0 - (x + 0.05) / 1.0), 1.7);
        wd *= 0.80 + 0.30 * vnoise(vec2(x * 5.0 + sd, sign(L.y) * 3.0));
        m = smoothstep(wd, wd * 0.72 - 0.02, abs(L.y)) * step(0.01, wd) * (0.8 + 0.5 * smoothstep(0.2, -0.8, x));
        vec2 sat_ = vec2(1.02 + 0.10 * hash12(vec2(sd, 1.0)), 0.22 * (hash12(vec2(sd, 2.0)) - 0.5));
        m = max(m, 0.8 * smoothstep(0.17, 0.08, length((L - sat_) * vec2(0.75, 0.55))));
    } else if (s.kind == 10) {                      // where a thread of blood came down: a wavering line
        float y = L.y + 0.45 * (vnoise(vec2(L.x * 2.6 + sd, 1.0)) - 0.5), k = 1.15 * vnoise(vec2(L.x * 6.5 + sd, 7.0)) - 0.12;
        // it does not come down whole: thick where a drop hung in it, and torn between them
        float bead = vnoise(vec2(L.x * 13.0 + sd * 3.0, 2.0));
        k = max(0.0, k * (0.45 + 0.9 * bead)) * smoothstep(1.12, 0.80, abs(L.x));
        m = smoothstep(k, k * 0.5, abs(y)) * step(0.06, k);
    } else {                                        // wipe: a cloth pad that misses the hollows
        float st = vnoise(vec2(L.x * 1.2, L.y * 8.0) + sd);
        m = smoothstep(1.0, 0.65, r) * (0.72 + 0.4 * st);
        o = 1.0 - clamp(s.amt * m, vec4(0.0), vec4(1.0));
        return;
    }
    o = s.amt * m;
}
