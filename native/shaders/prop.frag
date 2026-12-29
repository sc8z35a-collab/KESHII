#version 460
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
//                      card edge steel stl2 red plas clth papr rust grn sheet crumb fly dark tape glow noodle
const int TEX[17] = int[](0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, -1, -1, 5, -1, -1, -1);
const float SCALE[17] = float[](3.6, 7.0, 6.0, 8.0, 9.0, 14.0, 13.0, 9.0, 6.0, 5.0, 1.0, 1.0, 1.0, 14.0, 1.0, 1.0, 1.0);
const vec4 MP[17] = vec4[](          // roughness scale, offset, metal, normal strength
    vec4(0.9, 0.15, 0, 0.8), vec4(0.9, 0.2, 0, 1.0), vec4(0.75, 0.05, 1, 0.5), vec4(0.9, 0.10, 1, 0.6), vec4(0.8, 0.12, 0, 0.7), vec4(0.7, 0.08, 0, 0.5),
    vec4(0.6, 0.5, 0, 1.4), vec4(0.9, 0.1, 0, 0.5), vec4(1, 0, 0.4, 1.0), vec4(0.9, 0.05, 0.1, 0.8), vec4(1, 0, 0, 0), vec4(0, 0.85, 0, 0), vec4(0, 0.26, 0, 0),
    vec4(0.6, 0.25, 0, 0.5), vec4(0, 0.20, 0, 0), vec4(0, 0.5, 0, 0), vec4(0, 0.30, 0, 0));
const vec3 BASE[17] = vec3[](vec3(0.80, 0.79, 0.80), vec3(0.72, 0.70, 0.68), vec3(1.05), vec3(1.0), vec3(1.35, 0.12, 0.085), vec3(1), vec3(1.5, 1.35, 1.2), vec3(0.95),
    vec3(1), vec3(1.5, 1.9, 1.6), vec3(1), vec3(0.80, 0.78, 0.735), vec3(1), vec3(0.028), vec3(0.40, 0.27, 0.13), vec3(1), vec3(0.86, 0.70, 0.40));
void main() {
    PropI q = A.i[I];
    uint m = K & 255u;
    vec3 v = normalize(F.cam - P), n = normalize(N);
    if (dot(n, v) < 0.0 && (m == 10u || m == 14u || m == 7u || m == 0u)) n = -n;
    vec2 uv = uv0 * SCALE[m];
    vec4 t = vec4(1);
    if (TEX[m] >= 0) t = texR(F.miscTex + uint(TEX[m]) * 2u, uv);
    vec3 alb = t.rgb * BASE[m] * C.rgb * q.tint.rgb;
    float rough = clamp(t.a * MP[m].x + MP[m].y, 0.05, 1.0), metal = MP[m].z;
    if (MP[m].w > 0.0) {
        vec2 b = (texR(F.miscTex + uint(TEX[m]) * 2u + 1u, uv).rg * 2.0 - 1.0) * MP[m].w;
        vec3 dp1 = dFdx(P), dp2 = dFdy(P);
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
    if (m == 6u) { S.wrap = vec3(0.45); alb = mix(alb, alb * vec3(0.55, 0.50, 0.46), q.par.y); rough = 0.95; }
    if (m == 7u || m == 10u) S.wrap = vec3(0.2);
    if (m == 11u) { alb = mix(alb, vec3(0.085, 0.086, 0.092), q.par.z); S.wrap = vec3(0.3); }
    if (m == 12u) { S.f0 = 0.07; float g = pow(1.0 - max(dot(n, v), 0.0), 2.0); metal = S.metal = lum(C.rgb) > 0.075 ? 0.75 : 0.15; alb *= 1.0 + vec3(0.2, 1.4, 0.9) * g * metal; }
    if (m == 14u) { S.wet = 0.6; alb *= 0.9 + 0.2 * vnoise(L * 900.0); }
    if (m == 16u) { S.wrap = vec3(0.6, 0.45, 0.3); S.wet = 0.5; }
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
        int fi = int(q.par.w) - 1;
        vec3 fr = P - F.film[fi].o, fn = cross(F.film[fi].u, F.film[fi].v);
        vec2 fq = vec2(dot(fr, F.film[fi].u) / F.film[fi].w, dot(fr, F.film[fi].v) / F.film[fi].h);
        if (abs(dot(fr, fn)) < 0.008 && abs(dot(normalize(N), fn)) > 0.7 && all(greaterThan(fq, vec2(0.0))) && all(lessThan(fq, vec2(1.0)))) {
            vec2 mm = fq * vec2(F.film[fi].w, F.film[fi].h) * 1000.0;
            float fine = vnoise(mm * vec2(7.0, 5.0)), fib = vnoise(mm * vec2(0.9, 3.3)) - 0.5;
            if (q.par.z > 0.5) {                          // the printed target, pinned to the cork
                vec2 c = mm - vec2(53.0, 60.0);
                float edge = max(abs(c.x) - 47.0, abs(c.y) - 54.0) + 0.5 * fib, r = length(c + 0.12 * fib);
                float sheet = smoothstep(0.25, -0.05, edge);
                vec3 pap = vec3(0.80, 0.775, 0.70) * (0.93 + 0.10 * fine);
                float black = smoothstep(18.2, 18.0, r), ring = smoothstep(0.30, 0.12, (0.5 - abs(fract(r / 6.0) - 0.5)) * 6.0);
                ring *= step(r, 45.4) * step(3.2, r);
                pap = mix(pap, vec3(0.030, 0.030, 0.032), black * (0.92 + 0.08 * fine));
                pap = mix(pap, mix(vec3(0.05), vec3(0.62), black), ring * 0.85);
                pap = mix(pap, vec3(0.62), smoothstep(0.3, 0.1, min(abs(c.x), abs(c.y))) * step(r, 1.6));
                alb = mix(alb, pap, sheet);
                rough = mix(rough, 0.80, sheet);
            }
            vec2 off = vec2(fib, vnoise(mm * vec2(3.1, 0.8)) - 0.5) * 1.6 / vec2(F.film[fi].w, F.film[fi].h) * 0.001, at = F.film[fi].rect.xy + (fq + off) * F.film[fi].rect.zw;
            vec2 sp = vec2(1.5e-3) / vec2(F.film[fi].w, F.film[fi].h) * F.film[fi].rect.zw * (0.6 + 0.8 * fine);
            vec4 c0 = texCL(F.filmTex, at, 0.0);
            vec4 hl = 0.25 * (texCL(F.filmTex, at + sp, 0.0) + texCL(F.filmTex, at - sp, 0.0) + texCL(F.filmTex, at + vec2(sp.x, -sp.y), 0.0) + texCL(F.filmTex, at + vec2(-sp.x, sp.y), 0.0));
            float wetB = max(c0.r, hl.r), dry = max(c0.b, hl.b * 0.9), rim = sat((hl.r - c0.r) * 6.0);
            alb = driedOver(alb, sat(dry * 1.3 + 0.5 * rim) * (0.75 + 0.4 * fine));
            alb = mix(alb, alb * vec3(0.62, 0.055, 0.045), sat(wetB * 7.0) * (0.80 + 0.2 * fine));             // soaked in, not lying on top
            alb = bloodOver(alb, max(c0.r - 0.10, 0.0));
            alb *= mix(1.0, 0.72, sat(hl.g * 5.0));
            float hole = smoothstep(F.age + 0.45, F.age + 0.80, c0.a);
            alb = mix(alb, vec3(0.012, 0.010, 0.009), hole);
            S.wet = max(S.wet, sat((c0.r - 0.06) * 9.0) * 0.8);
            rough = mix(rough, 0.5, sat(wetB * 6.0));
        }
    }
    S.n = n; S.alb = min(alb, vec3(0.95)); S.rough = rough; S.ao = ao; S.cav = mix(1.0, ao, 0.35);
    float shadow = 1.0;
    vec3 Ld = normalize(kF + vec3(1e-6));
    for (uint i = 0; i < q.nBox; i++) {
        Box b = B.b[q.boxIdx[i]];
        shadow *= boxShadow(P + n * 0.0008, Ld, b, 0.26);
        S.ao *= 1.0 - boxOcc(P, n, b);
    }
    // the prop shades itself: deep places see little of the lamp
    shadow *= smoothstep(0.02, 0.55, ao + 0.12);
    vec3 c = shade(F, S, kF, fF, fC, keyColor(F), shadow);
    float glow = float((K >> 16) & 255u) / 255.0;
    if (m == 15u || glow > 0.0) c = C.rgb * q.tint.rgb * q.tint.a * 6.0;
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * length(P - F.cam)));
    o = vec4(pack(c, F.exposure), 1.0);
}
