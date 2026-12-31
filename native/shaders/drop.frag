#version 460
#include "common.glsl"
#include "shade.glsl"
struct D { vec3 a; float ra; vec3 b; float rb; float kind; float seed; float facing; float deep; };
layout(buffer_reference, scalar) readonly buffer DRef { D d[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; DRef A; };
layout(location = 0) in vec3 P;
layout(location = 1) flat in uint I;
layout(location = 2) flat in vec3 kF;
layout(location = 3) flat in vec3 fF;
layout(location = 4) flat in vec3 fC;
layout(location = 0) out vec4 o;
layout(depth_less) out float gl_FragDepth;
// Ray against a cone with rounded ends.
float hit(vec3 ro, vec3 rd, vec3 pa, vec3 pb, float ra, float rb, out vec3 n) {
    vec3 ba = pb - pa, oa = ro - pa, ob = ro - pb;
    float rr = ra - rb, m0 = dot(ba, ba), m1 = dot(ba, oa), m2 = dot(ba, rd), m3 = dot(rd, oa), m5 = dot(oa, oa), m6 = dot(ob, rd), m7 = dot(ob, ob);
    float d2 = m0 - rr * rr;
    if (d2 > 1e-14) {
        float k2 = d2 - m2 * m2, k1 = d2 * m3 - m1 * m2 + m2 * rr * ra, k0 = d2 * m5 - m1 * m1 + m1 * rr * ra * 2.0 - m0 * ra * ra;
        float h = k1 * k1 - k0 * k2;
        if (h < 0.0) return -1.0;
        float t = (-sqrt(h) - k1) / k2, y = m1 - ra * rr + t * m2;
        if (y > 0.0 && y < d2) { n = normalize(d2 * (oa + t * rd) - ba * y); return t; }
    }
    float h1 = m3 * m3 - m5 + ra * ra, h2 = m6 * m6 - m7 + rb * rb;
    if (max(h1, h2) < 0.0) return -1.0;
    float t = 1e20;
    if (h1 > 0.0) { t = -m3 - sqrt(h1); n = (oa + t * rd) / ra; }
    if (h2 > 0.0) { float q = -m6 - sqrt(h2); if (q < t) { t = q; n = (ob + t * rd) / rb; } }
    return t;
}
void main() {
    D d;
    d.a = A.d[I].a; d.ra = A.d[I].ra; d.b = A.d[I].b; d.rb = A.d[I].rb; d.kind = A.d[I].kind;
    vec2 lie = vec2(A.d[I].facing, A.d[I].deep);
    vec3 rd = normalize(P - F.cam), n = vec3(0);
    float t0 = length(d.a - F.cam) - 4.0 * max(d.ra, d.rb) - length(d.b - d.a);
    vec3 ro = F.cam + rd * max(t0, 0.0);
    float t = hit(ro, rd, d.a, d.b, d.ra, d.rb, n);
    if (t < 0.0 || !(dot(n, n) > 0.5)) discard;
    vec3 p = ro + rd * t;
    // What lies on something is the part above it only, thin at its rim, with an outline that is never quite round.
    bool lies = lie.y > 0.0 && d.kind < 1.5;
    float high = 1.0;
    if (lies) {
        vec2 e = vec2(mod(lie.x, 4096.0), floor(lie.x / 4096.0)) / 4095.0 * 2.0 - 1.0;
        vec3 up = vec3(e, 1.0 - abs(e.x) - abs(e.y));
        if (up.z < 0.0) up = vec3((1.0 - abs(e.y)) * (e.x < 0.0 ? -1.0 : 1.0), (1.0 - abs(e.x)) * (e.y < 0.0 ? -1.0 : 1.0), up.z);
        up = normalize(up);
        high = (dot(p - d.a, up) - lie.y) * 1000.0;
        high -= (d.ra - lie.y) * 1000.0 * 0.45 * (1.0 - vnoise((p - d.a) * 900.0 + A.d[I].seed * 37.0));
        if (high < 0.0) discard;
        high /= max(dot(-rd, up), 0.3);
    }
    vec4 c4 = F.vp * vec4(p, 1.0);
    gl_FragDepth = c4.z / c4.w;
    float nv = max(dot(n, -rd), 0.0);
    float mm = 2000.0 * max(d.ra, d.rb) * nv;                    // chord through the drop
    if (lies) mm = min(mm, high);
    vec3 r = reflect(rd, n), T = refract(rd, n, 0.74);
    vec3 kc = keyColor(F);
    float ir = max(dot(kF, n), 0.0) * 0.6 + length(kF) * 0.25;
    vec3 amb = shIrradiance(F, n);
    vec3 c;
    vec3 bg = envSpec(F, T, 0.12);
    if (d.kind < 0.5) c = bg * exp(-BLOOD_SIGMA * mm * 0.9) + vec3(0.066, 0.0020, 0.0018) * (kc * ir + amb) * (1.0 - exp(-mm * 5.0));
    else if (d.kind < 1.5) c = bg * (d.kind > 1.1 ? exp(-vec3(0.05, 0.32, 1.5) * mm) : vec3(0.93, 0.95, 0.96));
    else { // solid crumb of rubber or graphite
        vec3 al = d.kind < 2.5 ? vec3(0.72, 0.70, 0.67) : vec3(0.10, 0.10, 0.11);
        c = al * (kc * max(dot(kF, n), 0.0) + amb + fC * length(fF) * 0.4);
    }
    vec3 fr = fresnel(nv, vec3(0.032)) * (d.kind < 1.5 ? 1.0 : 0.12);
    c += (envSpec(F, r, 0.06) + keySpecular(F, p, r, 0.10)) * fr;
    if (d.kind > 3.5) c = vec3(7.0, 4.6, 1.9) * (0.35 + 0.65 * nv);               // a spark of light
    // water is seen by its edges and its glints, what lies behind it shines through
    bool water = d.kind > 0.5 && d.kind < 1.05;
    if (water) c = (envSpec(F, r, 0.06) + keySpecular(F, p, r, 0.10)) * 0.9 + (amb + kc * ir) * 0.80;      // what it gathers from all around is as bright as the room
    o = vec4(lit(c, F.exposure), water ? 0.10 + 0.34 * pow(1.0 - nv, 3.0) : lies ? 1.0 - exp(-mm * 14.0) : 1.0);
}
