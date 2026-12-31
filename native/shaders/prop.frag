#version 460
#ifdef PLAIN
#define TABLES 1
#else
#define TABLES 2
#endif
#include "common.glsl"
#include "prop.glsl"
#include "shade.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; PVRef M; PIRef A; BoxRef B; };
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 N;
layout(location = 2) in vec3 L;
layout(location = 3) in vec3 kF;
layout(location = 4) in vec3 fF;
layout(location = 5) in vec3 fC;
layout(location = 6) flat in uint I;
layout(location = 7) flat in uint K;
layout(location = 8) in vec2 uv0;
layout(location = 9) in vec4 C;
layout(location = 10) in vec3 LN;
layout(location = 0) out vec4 o;
// The frame says what the materials are like (render/renderer.cpp): the driver of the Adreno 825 refuses tables in the program itself.
#define MP(m) vec4(F.mat[m].gloss, F.mat[m].bump)
#define BASE(m) F.mat[m].base
#define SCALE(m) F.mat[m].times
#define TEX(m) F.mat[m].tex
void main() {
#ifdef PLAIN
    // the printed target, also when everything else is left out
    vec3 ink = vec3(1.0);
    if (A.i[I].par.w > 0.5 && A.i[I].par.z > 0.5 && LN.z > 0.5) {
        vec2 mt = A.i[I].ext.xy * L.xy + A.i[I].ext.zw;
        float rt = length(mt), rings = abs(fract(rt * (1.0 / 6.0)) - 0.5), on = max(abs(mt.x) - 47.0, abs(mt.y) - 54.0) < 0.0 ? 1.0 : 0.0;
        float dark = rt < 18.0 ? 1.0 : 0.0, line = rings > 0.47 && rt < 45.4 ? 1.0 : 0.0;
        ink = mix(vec3(1.0), mix(mix(vec3(1.9, 1.95, 2.1), vec3(0.10), dark), mix(vec3(0.25), vec3(1.6), dark), line), on);
    }
#endif
#ifdef BARE
    vec3 w = C.rgb * A.i[I].tint.rgb * ink * (0.6 + 0.25 * normalize(N).y);
    o = vec4(w / (1.0 + max(w.r, max(w.g, w.b))), 1.0);
    return;
#else
    PropI q = A.i[I];
    uint m = K & 255u;
    vec3 v = normalize(F.cam - P), n = normalize(N);
    if (dot(n, v) < 0.0 && (m == 10u || m == 14u || m == 7u || m == 0u)) n = -n;
    vec2 uv = uv0 * SCALE(m);
    vec4 t = vec4(1);
    if (TEX(m) >= 0.0) t = texR(uint(TEX(m)), uv);
    vec3 alb = t.rgb * BASE(m) * C.rgb * q.tint.rgb;
#ifdef PLAIN
    o = plain(F, P, normalize(N), alb * ink, kF, fF, fC, 1.0);
    return;
#endif
    float rough = clamp(t.a * MP(m).x + MP(m).y, 0.05, 1.0), metal = MP(m).z;
    if (MP(m).w > 0.0) {
        vec2 b = (texR(uint(TEX(m) + 1.0), uv).rg * 2.0 - 1.0) * MP(m).w;
        vec3 dp1 = ddx3(P), dp2 = ddy3(P);
        vec2 d1 = dFdx(uv), d2 = dFdy(uv);
        vec3 a1 = cross(dp2, n), a2 = cross(n, dp1);
        vec3 T = a1 * d1.x + a2 * d2.x, Bt = a1 * d1.y + a2 * d2.y;
        float im = inversesqrt(max(max(dot(T, T), dot(Bt, Bt)), 1e-20));
        n = normalize(n + (T * b.x + Bt * b.y) * im);
    }
    Surf S;
    S.p = P; S.v = v; S.metal = metal; S.f0 = 0.04; S.wet = 0.0; S.eye = 0.0;
    S.wrap = vec3(0.05); S.trans = vec3(0.0);
    float ao = C.a;
    if (q.par.w > 0.5 && q.par.z > 0.5 && m == 7u) ao = max(ao, 0.86);        // only the corners of that sheet carry a value, and they are in the frame
    float k6 = m == 6u ? 1.0 : 0.0, k7 = m == 7u || m == 10u ? 1.0 : 0.0, k11 = m == 11u ? 1.0 : 0.0, k16 = m == 16u ? 1.0 : 0.0;
    S.wrap += vec3(0.40) * k6 + vec3(0.15) * k7 + vec3(0.25) * k11 + vec3(0.55, 0.40, 0.25) * k16;
    alb = mix(alb, alb * vec3(0.55, 0.50, 0.46), q.par.y * k6); rough = mix(rough, 0.95, k6);
    alb = mix(alb, vec3(0.085, 0.086, 0.092), q.par.z * k11);
    if (m == 12u) { S.f0 = 0.07; float g = pow(1.0 - max(dot(n, v), 0.0), 2.0); metal = S.metal = lum(C.rgb) > 0.075 ? 0.75 : 0.15; alb *= 1.0 + vec3(0.2, 1.4, 0.9) * g * metal; }
    if (m == 14u) { S.wet = 0.6; alb *= 0.9 + 0.2 * vnoise(L * 900.0); }
    if (m == 16u) S.wet = 0.5;
    // stains
    if (q.par.x > 0.001 || q.par.y > 0.001) {
        float nz = fbm(L * 170.0 + q.seed * 13.0);
        float bl = smoothstep(0.86 - 0.62 * q.par.x, 0.98 - 0.52 * q.par.x, nz + 0.12);
        float wet = bl * step(q.par.x, 0.98) * smoothstep(0.25, 0.7, vnoise(L * 90.0 + 3.0));
        if (m == 6u) { bl = sat(q.par.x * 1.5 * (0.45 + 0.9 * nz)); wet = q.par.z * 0.4; }
        alb = driedOver(alb, bl * 0.85);
        alb = bloodOver(alb, bl * 0.05 * (0.4 + nz));
        metal *= 1.0 - bl * 0.95;
        S.metal = metal;
        rough = mix(rough, 0.45, bl);
        S.wet = max(S.wet, wet * 0.8 * sat(q.par.x * 3.0));
        float dt = smoothstep(0.95 - 0.7 * q.par.y, 1.15 - 0.6 * q.par.y, fbm(L * 60.0 + 7.0 + q.seed) + 0.35 * (1.0 - ao) + 0.1);
        if (m != 6u) { alb = mix(alb, vec3(0.085, 0.066, 0.046), dt * 0.7); rough = mix(rough, 0.85, dt); S.metal *= 1.0 - 0.7 * dt; }
    }
    // paper and card that something has been spilt on: it creeps along the fibres and dries brown at the rim
    if (q.par.w > 0.5 && (m == 7u || m == 10u)) {
        vec2 mm = q.ext.xy * (abs(LN.y) > 0.7 ? L.xz : L.xy) + q.ext.zw;      // from the middle of the sheet
        float fine = vnoise(mm * vec2(7.0, 5.0)), fib = vnoise(mm * vec2(0.9, 3.3)) - 0.5;
        if (q.par.z > 0.5 && LN.z > 0.5) {                // the printed target, pinned to the cork
            float edge = max(abs(mm.x) - 47.0, abs(mm.y) - 54.0) + 0.5 * fib, r = length(mm + 0.12 * fib), sheet = smoothstep(0.25, -0.05, edge);
            vec3 pap = vec3(0.80, 0.775, 0.70) * (0.93 + 0.10 * fine);
            float black = smoothstep(18.2, 18.0, r), ring = smoothstep(0.30, 0.12, (0.5 - abs(fract(r / 6.0) - 0.5)) * 6.0);
            ring *= step(r, 45.4) * step(3.2, r);
            pap = mix(pap, vec3(0.030, 0.030, 0.032), black * (0.92 + 0.08 * fine));
            pap = mix(pap, mix(vec3(0.05), vec3(0.62), black), ring * 0.85);
            pap = mix(pap, vec3(0.62), smoothstep(0.3, 0.1, min(abs(mm.x), abs(mm.y))) * step(r, 1.6));
            alb = mix(alb, pap, sheet);
            rough = mix(rough, 0.80, sheet);
        }
        vec2 at; vec3 U, V;
        if (pageAt(F, P + F.origin, normalize(N), 0.0, at, U, V)) {
            const vec2 tx = 1.0 / vec2(2048.0, 3328.0);
            vec2 sp = tx * (1.4 + 1.8 * fine), of = vec2(fib, vnoise(mm * vec2(3.1, 0.8)) - 0.5) * 2.2 * tx;
            vec4 c0 = texCL(F.filmTex, at + of, 0.0);
            vec4 hl = 0.25 * (texCL(F.filmTex, at + of + sp, 0.0) + texCL(F.filmTex, at + of - sp, 0.0) + texCL(F.filmTex, at + of + vec2(sp.x, -sp.y), 0.0) + texCL(F.filmTex, at + of + vec2(-sp.x, sp.y), 0.0));
            float wetB = max(c0.r, hl.r), dry = max(c0.b, hl.b * 0.9), rim = sat((hl.r - c0.r) * 6.0);
            alb = driedOver(alb, sat(dry * 1.3 + 0.5 * rim) * (0.75 + 0.4 * fine));
            alb = mix(alb, alb * vec3(0.62, 0.055, 0.045), sat(wetB * 7.0) * (0.80 + 0.2 * fine));             // soaked in, not lying on top
            alb = bloodOver(alb, max(c0.r - 0.10, 0.0));
            alb *= mix(1.0, 0.72, sat(hl.g * 5.0));
            float hole = smoothstep(0.45, 0.80, c0.a);
            alb = mix(alb, vec3(0.012, 0.010, 0.009), hole);
            S.wet = max(S.wet, sat((c0.r - 0.06) * 9.0) * 0.8);
            rough = mix(rough, 0.5, sat(wetB * 6.0));
        }
    }
    S.n = n; S.alb = min(alb, vec3(0.95)); S.rough = rough; S.ao = ao; S.cav = mix(1.0, ao, 0.35);
    float shadow = 1.0;
    vec3 Ld = normalize(kF + vec3(1e-6));
    [[dont_unroll]] for (uint i = 0; i < q.nBox; i++) {
        Box b = B.b[A.i[I].boxIdx[i]];
        shadow *= boxShadow(P + n * 0.0008, Ld, b, F.keySoft);
        S.ao *= 1.0 - boxOcc(P, n, b);
    }
    // the prop shades itself: deep places see little of the lamp
    shadow *= smoothstep(0.02, 0.55, ao + 0.12);
    vec3 c = shade(F, S, kF, fF, fC, keyColor(F), shadow);
    float glow = vec4(uvec4(K >> 16, K >> 16, K, K) & 255u).x / 255.0;
    c = mix(c, C.rgb * q.tint.rgb * q.tint.a * 6.0, m == 15u || glow > 0.0 ? 1.0 : 0.0);
    o = vec4(m == 15u || glow > 0.0 ? pack(c, F.exposure) : lit(c, F.exposure), 1.0);
#endif
}
