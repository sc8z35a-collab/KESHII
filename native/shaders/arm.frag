#version 460
#include "common.glsl"
#include "eraser.glsl"
#include "arm.glsl"
#include "shade.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; ArmRef A; uvec2 pad0; BoxRef B; uint first; };
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 N;
layout(location = 2) in vec4 U;
layout(location = 3) in vec3 kF;
layout(location = 4) in vec3 fF;
layout(location = 5) in vec3 fC;
layout(location = 6) flat in uint I;
layout(location = 7) in float T;
layout(location = 0) out vec4 o;
void main() {
    Arm a = A.a[I];
    vec3 n = normalize(N), v = normalize(F.cam - P);
    vec2 q = vec2(U.y * 24.0, U.z * 9.0) + a.seed * 30.0 + U.w * 5.0;
    float fn = vnoise(q * 2.2), lo = vnoise(q * 0.5);
    vec3 alb = vec3(0.80, 0.782, 0.755) * a.tint.rgb * (0.93 + 0.12 * fn);
#ifdef PLAIN
    o = plain(F, P, normalize(N), alb, kF, fF, fC, 1.0);
    return;
#endif
    float rough = 0.48 + 0.12 * lo, cav = 1.0, h = 0.0, wet = 0.0;
    if (U.x > 0.5 && U.x < 1.5) {
        // palm creases
        float s = abs(fract(U.y * 3.1 + 0.12 * sin(U.z * 12.0)) - 0.5);
        cav *= 1.0 - 0.22 * exp(-sq(s / 0.045)) * step(0.5, U.z);
        alb = mix(alb, alb * vec3(1.0, 0.78, 0.75), 0.30 * step(0.5, U.z));
    } else if (U.x > 1.5 && U.x < 2.5) {
        for (int j = 0; j < 2; j++) {
            float d = (U.y - (j == 0 ? 0.42 : 0.72)) * 5.0;
            cav *= 1.0 - 0.30 * exp(-sq(d / 0.10)) - 0.12 * exp(-sq((abs(d) - 0.22) / 0.07));
        }
        alb = mix(alb, alb * vec3(1.0, 0.70, 0.66), 0.50 * smoothstep(0.55, 1.0, U.y) + 0.25 * exp(-sq((U.y - 0.42) / 0.08)));
        // nail on the back of the last joint
        vec2 k = vec2((U.y - 0.885) / 0.085, (abs(fract(U.z) - 0.25)) / 0.135);
        float nail = smoothstep(1.05, 0.9, length(k));
        cav *= 1.0 - 0.45 * smoothstep(0.16, 0.0, abs(length(k) - 1.0));
        alb = mix(alb, vec3(0.80, 0.64, 0.60), nail * 0.8);
        rough = mix(rough, 0.22, nail);
    } else if (U.x < 0.5) {
        float d = abs(T - 0.5) * 30.0;
        cav *= 1.0 - 0.18 * exp(-sq((d - 0.6) / 0.35)) * (0.5 + 0.5 * sin(U.z * 6.28));
    }
    alb = mix(alb, alb * vec3(1.0, 0.55, 0.52), a.mark.w * 0.7);
    float dirt = smoothstep(0.45, 0.8, fbm(q * 0.9)) * a.mark.x;
    alb = mix(alb, vec3(0.125, 0.098, 0.072), dirt * 0.8);
    alb = mix(alb, alb * vec3(0.55, 0.47, 0.30), a.rot * (0.6 + 0.4 * lo));
    alb = mix(alb, vec3(0.16, 0.16, 0.17), a.tint.w * (U.x > 0.5 ? 1.0 : smoothstep(0.2, 0.7, T)));
    // severed end
    float end = U.x > 2.5 ? 1.0 : 0.0;
    float nearCut = a.cut < 0.999 && U.x < 0.5 ? smoothstep(0.10, 0.0, a.cut - T) : 0.0;
    nearCut = max(nearCut, a.from > 0.001 && U.x < 0.5 ? smoothstep(0.10, 0.0, T - a.from) : 0.0);
    alb = mix(alb, alb * vec3(0.80, 0.42, 0.38), nearCut * (1.0 - a.healed) * 0.8);
    if (end > 0.5) {
        float r = U.y;
        vec2 k = r * vec2(sin(U.z * 6.2832 + 1.5707963), sin(U.z * 6.2832));
        vec3 c = mix(vec3(0.19, 0.012, 0.011), vec3(0.45, 0.062, 0.050), 0.6 * vnoise(k * 34.0 + a.seed * 9.0) + 0.4 * vnoise(k * 90.0));
        c = mix(c, vec3(0.60, 0.33, 0.27), 0.6 * smoothstep(0.035, 0.01, min(abs(k.x + 0.12 * k.y), abs(k.y - 0.05))) * smoothstep(0.24, 0.30, r));       // sheaths between the muscles
        c = mix(vec3(0.80, 0.72, 0.56), c, smoothstep(0.22, 0.26, r));                                           // bone, and marrow in it
        c = mix(c, mix(vec3(0.24, 0.022, 0.020), vec3(0.74, 0.60, 0.42), smoothstep(0.45, 0.55, vnoise(k * 60.0))), smoothstep(0.15, 0.11, r));
        float ar = length(k - vec2(0.42, 0.13)), ve = length(k - vec2(0.44, -0.12)), ne = length(k - vec2(0.31, 0.32));
        c = mix(c, vec3(0.66, 0.30, 0.25), smoothstep(0.085, 0.075, ar)), c = mix(c, vec3(0.30, 0.006, 0.008), smoothstep(0.055, 0.045, ar));
        c = mix(c, vec3(0.40, 0.17, 0.20), smoothstep(0.100, 0.090, ve)), c = mix(c, vec3(0.070, 0.003, 0.010), smoothstep(0.085, 0.075, ve));
        c = mix(c, vec3(0.80, 0.70, 0.42), smoothstep(0.065, 0.055, ne));
        c = mix(c, vec3(0.66, 0.34, 0.22), smoothstep(0.70, 0.76, r));
        c = mix(c, alb, smoothstep(0.80, 0.87, r));
        c = mix(c * vec3(0.42, 0.40, 0.42), c, 0.3 + 0.7 * a.fresh);
        vec3 scar = mix(vec3(0.80, 0.74, 0.72), vec3(0.135, 0.135, 0.145), a.tint.w);
        alb = mix(c, scar, smoothstep(0.7, 1.0, a.healed));
        rough = mix(0.5, 0.16, a.fresh * (1.0 - a.healed));
        wet = a.fresh * (1.0 - a.healed);
    }
    float bl = smoothstep(0.62, 0.40, vnoise(q * 0.8 + 3.0) - a.mark.y * 0.9 + 0.35) * sat(a.mark.y * 3.0);
    float dr = smoothstep(0.60, 0.42, vnoise(q * 0.9 + 13.0) - a.mark.z * 0.9 + 0.35) * sat(a.mark.z * 3.0);
    alb = driedOver(alb, dr);
    alb = bloodOver(alb, bl * (0.05 + 0.16 * a.mark.y));
    wet = max(wet, bl);
    Surf s;
    s.eye = 0.0;
    s.p = P; s.v = v; s.alb = alb; s.rough = rough; s.f0 = 0.042; s.metal = 0.0; s.cav = cav; s.wet = wet;
    s.wrap = mix(vec3(0.48, 0.30, 0.23), vec3(0.15, 0.04, 0.03), bl);
    s.trans = vec3(0.30, 0.115, 0.085) * (1.0 - bl);
    vec2 dn = texR(F.detailTex, q / 9.0).rg * 2.0 - 1.0;
    vec3 t = normalize(cross(n, vec3(0.31, 0.9, 0.2)));
    n = normalize(n + (t * dn.x + cross(n, t) * dn.y) * 0.10 * (1.0 - wet));
    s.n = n;
    s.ao = 1.0;
    float shadow = 1.0;
    vec3 L = normalize(kF + vec3(1e-6));
    [[dont_unroll]] for (uint i = 0; i < a.nBox; i++) {
        Box b = B.b[a.boxIdx + i];
        shadow *= boxShadow(P + n * 0.0016, L, b, F.keySoft);
        s.ao *= 1.0 - 0.8 * boxOcc(P, n, b);
    }
    vec3 c = shade(F, s, kF, fF, fC, keyColor(F), mix(0.12, 1.0, shadow));
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * length(P - F.cam)));
    o = vec4(pack(c, F.exposure), 1.0);
}
