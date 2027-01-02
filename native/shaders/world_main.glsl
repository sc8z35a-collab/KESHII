// Surfaces of the world. Included by world.frag and, with CUT, by worldcut.frag.
#ifndef PLAIN
#define TABLES 2
#endif
#include "common.glsl"
#include "shade.glsl"
#include "world.glsl"
#define m M.m[mi]
#define pr P_.p[pi]
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 N;
layout(location = 2) in vec2 uv0;
layout(location = 3) in vec2 lm;
layout(location = 4) flat in uint mi;
layout(location = 5) flat in uint ci;
layout(location = 6) flat in vec3 dye;               // the colour that this one of them has been painted in
layout(location = 0) out vec4 o;
void main() {
#ifdef BARE
    vec4 A = m.texA != NOTEX ? texR(m.texA, uv0) : vec4(1.0);
#ifdef CUT
    if (A.a < 0.42) discard;
#endif
    vec3 w = max(A.rgb * m.tint, vec3(0.0)) * ((m.flags & 64u) != 0u ? dye : vec3(1.0)) * (0.55 + 0.45 * normalize(N).y * 0.5) * (lm.x >= 0.0 ? 0.4 + 1.6 * texCL(S.lma, lm, 0.0).r : 1.0);
    o = vec4(w / (1.0 + max(w.r, max(w.g, w.b))), 1.0);
    return;
#else
    uint pi = C.c[ci].probe;
    vec3 v = F.cam - P;
    float dist = length(v);
    v /= dist;
    vec3 dp1 = ddx3(P), dp2 = ddy3(P), g = cross(dp1, dp2);
    if (dot(g, v) < 0.0) g = -g;
    vec3 ng = normalize(N);
    if (dot(ng, g) < 0.0) ng = -ng;
    vec2 uv = uv0 + vec2(m.scroll * F.time, 0.0);
    vec4 A = m.texA != NOTEX ? texR(m.texA, uv) : vec4(1.0);
    float cover = 1.0;
#ifdef CUT
    cover = sat((A.a - 0.42) / max(fwidth(A.a), 1e-3) + 0.5);          // edges of leaves and wire in quarters of a pixel
    if (cover <= 0.0) discard;
#endif
    float near = sat(1.2 - dist * 0.95), close = sat(1.15 - dist * 2.9), pores = 1.0;      // from a metre on, and from a hand's breadth
    vec3 alb = A.rgb;
    if (near > 0.0 && m.texA != NOTEX) {                     // close by, the pores of the material repeat at a finer scale, and at a finer one again
        pores = clamp(lum(texR(m.texA, uv * 5.3 + 0.31).rgb) / max(m.mean, 0.02), 0.45, 1.8);
        pores = mix(1.0, pores, near * 0.6);
        if (close > 0.0) pores *= mix(1.0, clamp(lum(texR(m.texA, vec2(uv.x - uv.y, uv.x + uv.y) * 16.0 + 0.17).rgb) / max(m.mean, 0.02), 0.45, 1.8), close * 0.55);
        alb *= pores;
    }
    alb = max(mix(vec3(lum(alb)), alb, m.sat) * m.tint, vec3(0.0));
    if ((m.flags & 64u) != 0u) alb *= dye;
#ifdef PLAIN
    vec3 El = lm.x >= 0.0 ? (exp(texCL(S.lma, lm, 0.0).r * 5.9939615) - 1.0) * S.gain[0].rgb + (exp(texCL(S.lma, lm, 0.0).g * 5.9939615) - 1.0) * S.gain[1].rgb + (exp(texCL(S.lmb, lm, 0.0).r * 5.9939615) - 1.0) * S.gain[2].rgb : max(pr.sh[0].rgb, vec3(0.0));
    vec3 cl = alb * El + (m.group >= 0.0 ? m.emit * S.gain[int(m.group)].w : vec3(0.0));
    o = vec4(pack(cl, F.exposure), cover);
    return;
#endif
    vec3 n = ng;
    float rough = m.ra, metal = m.metal;
    if (m.texB != NOTEX) {
        vec4 B = texR(m.texB, uv);
        if ((m.flags & 32u) != 0u) rough = B.b * m.rm + m.ra;
        if ((m.flags & 8u) != 0u) metal = B.a;
        if ((m.flags & 16u) != 0u) {
            vec2 b = (B.rg * 2.0 - 1.0) * m.nstr;
            if (near > 0.0) b += (texR(m.texB, uv * 5.3 + 0.31).rg * 2.0 - 1.0) * (m.nstr * near * 0.65);
            if (close > 0.0) b += (texR(m.texB, vec2(uv.x - uv.y, uv.x + uv.y) * 16.0 + 0.17).rg * 2.0 - 1.0) * (m.nstr * close * 0.55);
            vec2 d1 = dFdx(uv), d2 = dFdy(uv);
            vec3 a1 = cross(dp2, ng), a2 = cross(ng, dp1), T = a1 * d1.x + a2 * d2.x, Bt = a1 * d1.y + a2 * d2.y;
            float s = sign(dot(cross(dp1, dp2), ng)), im = inversesqrt(max(max(dot(T, T), dot(Bt, Bt)), 1e-20)) * s;
            n = normalize(ng + (T * b.x - Bt * b.y) * im);
        }
    }
    rough = clamp(rough * (1.3 - 0.3 * pores), 0.03, 1.0);                    // what lies deeper is duller
    vec3 w = P + S.shift;
    vec3 slope;
    vec4 film = stainAt(F, w, ng, 0.0, slope);
    if (film.g > 0.12 && F.ring.w < 1.4) {                                          // rings run out from where the last drop fell in: waves of 8 mm, 0.23 m/s
        vec3 off = P - F.ring.xyz;
        float far = length(off), front = far - 0.23 * F.ring.w;
        slope += off * (1.0 / max(far, 1e-4)) * (0.40 * sin(front * 785.0 + 1.5708) * exp(-front * front * 8200.0) * exp(-F.ring.w * 2.4) * sat((film.g - 0.12) * 3.0) * smoothstep(0.0, 0.004, far));
    }
    // ---- what has been broken out of it, cracked, dented; paint that has come off
    if (m.scar != 0.0 && dist < 9.0) {
        vec3 an = abs(ng);
        bool lies = an.y > max(an.x, an.z), ew = an.x > an.z;
        vec2 sp = (lies ? w.xz : ew ? w.zy : w.xy) * 0.5;
        float hit = sat((vnoise(sp * 2.3 + m.seed) - 1.0 + abs(m.scar)) * 5.0) * sat(1.8 - dist * 0.2);
        if (hit > 0.0) {
            vec4 sc = m.scar > 0.0 ? texR(F.scarTex, sp) : texture(sampler2D(T2[nonuniformEXT(F.scarTex)], SM[1]), sp * 1.7, 2.0);
            vec2 lean = (sc.rg * 2.0 - 1.0) * (hit * (m.scar > 0.0 ? 1.1 : 1.9));
            n = normalize(n + (lies ? vec3(lean.x, 0.0, lean.y) : ew ? vec3(0.0, lean.y, lean.x) : vec3(lean, 0.0)));
            float out_ = smoothstep(0.30, 0.55, sc.b * hit);
            alb = mix(alb, (m.scar > 0.0 ? vec3(0.27, 0.26, 0.245) : mix(vec3(0.17, 0.085, 0.055), vec3(0.30, 0.30, 0.30), sat(sc.b * 2.0 - 1.0))) * (0.55 + 0.45 * pores), out_ * 0.85);
            rough = mix(rough, m.scar > 0.0 ? 0.95 : 0.6, out_), metal *= 1.0 - out_;
            if (m.scar > 0.0) alb *= 1.0 - 0.80 * sc.a * hit;
        }
    }
    // ---- what the years have done
    float old = sat(m.base + S.age + film.a * 0.9);
    if (m.rust + m.grime + m.dust + m.mold + m.stain > 0.0 || film.a > 0.01) {
        vec3 wa = w * 7.0 + m.seed, wb = w * 31.0 + m.seed * 1.7;
        float fine = sat(3.0 - dist * 0.4), a = vnoise(wa) * 0.58 + vnoise(wa * 2.03 + 17.1) * 0.295, b = fine > 0.0 ? mix(0.4375, vnoise(wb) * 0.58 + vnoise(wb * 2.03 + 17.1) * 0.295, fine) : 0.4375, up = sat(ng.y);
        float gr = sat((m.grime + max(film.a, 0.0)) * old) * smoothstep(0.62 - 0.45 * old, 0.95 - 0.35 * old, a * 0.75 + b * 0.5 + 0.12 * (1.0 - up));
        alb = mix(alb, vec3(0.055, 0.044, 0.032), gr * 0.82);
        rough = mix(rough, 0.72, gr * 0.7);
        float ru = m.rust * old, rr = smoothstep(0.80 - 0.55 * ru, 0.92 - 0.50 * ru, a * 0.9 + b * 0.35);
        alb = mix(alb, mix(vec3(0.20, 0.075, 0.028), vec3(0.075, 0.030, 0.016), b), rr * step(0.001, ru));
        metal *= 1.0 - rr; rough = mix(rough, 0.88, rr);
        float mo = m.mold * old * smoothstep(0.55, 0.80, a * 0.8 + 0.3 * b);
        alb = mix(alb, vec3(0.030, 0.038, 0.022), mo * 0.8);
        float du = m.dust * old * up * smoothstep(0.30, 0.60, b);
        alb = mix(alb, vec3(0.30, 0.275, 0.24), du * 0.75);
        rough = mix(rough, 0.95, du); metal *= 1.0 - du;
    }
    // ---- light
    vec3 D = vec3(lum(pr.sh[1].rgb), lum(pr.sh[2].rgb), lum(pr.sh[3].rgb)) / max(lum(pr.sh[0].rgb), 1e-5), E;
    float mg = length(D);
    if (mg > 0.95) D *= 0.95 / mg;
    if (lm.x >= 0.0) {
        vec3 k = exp(vec3(texCL(S.lma, lm, 0.0).rg, texCL(S.lmb, lm, 0.0).r) * 5.9939615) - 1.0;
        E = k.x * S.gain[0].rgb + k.y * S.gain[1].rgb + k.z * S.gain[2].rgb;
        E *= clamp((1.0 + dot(D, n)) / (1.0 + dot(D, ng)), 0.55, 1.55);
    } else E = max(pr.sh[0].rgb + pr.sh[1].rgb * n.x + pr.sh[2].rgb * n.y + pr.sh[3].rgb * n.z, pr.sh[0].rgb * 0.06);
    vec4 oc = texC(F.occTex, gl_FragCoord.xy * F.res.zw);
    int one = F.nRect > 0 ? 0 : -1;
    if (oc.x < 0.995 && one > -1) {
        RectLight first;                                  // number by number: nothing is copied whole
        first.p = F.rect[one].p; first.ux = F.rect[one].ux; first.uy = F.rect[one].uy;
        // the lamp's share of the light is taken away behind whatever stands there
        float ks = sat(max(dot(rectF(first, P), ng), 0.0) * lum(F.rect[one].rad) / max(lum(E), 1e-4));
        E *= 1.0 - ks * (1.0 - oc.x);
    }
    E *= oc.y;
    float sv = sunSeen(F, P, ng) * oc.z, nl = max(dot(n, F.sunDir), 0.0);
    E += F.sunCol * (nl * sv);
    float cav = 1.0;
    vec3 c = alb * (1.0 - metal) * E;
    // ---- gloss
    float nv = max(dot(n, v), 0.02);
    vec3 r = reflect(-v, n), q = r;
    if (pr.boxed != 0u) {
        vec3 i = 1.0 / (r + step(abs(r), vec3(1e-5)) * 1e-5), t = max((pr.lo - w) * i, (pr.hi - w) * i);
        float d = min(t.x, min(t.y, t.z));
        q += (w + r * d - pr.at - q) * (d > 0.0 ? 1.0 : 0.0);
    }
    vec3 f0 = mix(vec3(0.04), min(alb, vec3(1.0)), metal);
    float mean = max(pr.mean, 1e-5), local = clamp(lum(E) / mean, 0.12, 1.6);
    #define MIRROR(R) (textureLod(samplerCube(TC[nonuniformEXT(pr.cubeL)], SM[0]), q, sqrt(R) * 6.0).rgb * pr.colL + textureLod(samplerCube(TC[nonuniformEXT(pr.cubeS)], SM[0]), q, sqrt(R) * 6.0).rgb * pr.colS)
    vec2 ab = envBrdf(nv, rough);
    c += MIRROR(rough) * (f0 * ab.x + ab.y) * mix(1.0, local, sat(rough * 1.6)) * oc.y;
    if (sv > 0.0) c += sunSpecular(F, n, v, rough, lum(F.sunCol)) * fresnel(nv, f0) * sv;
    if (m.coat > 0.0) c += MIRROR(0.02) * fresnel(nv, vec3(0.04)) * m.coat * oc.y;
    // ---- blood and water, as they lie
    if (film.r + film.g + film.b > 0.0008) {
        vec2 mm = (abs(ng.y) > 0.7 ? w.xz : abs(ng.x) > abs(ng.z) ? w.zy : w.xy) * 1000.0;
        float br = 0.76 + 0.48 * vnoise(mm * 0.85) + 0.16 * (vnoise(mm * 3.1) - 0.5);
        c = mix(c, vec3(0.062, 0.0115, 0.0065) * (0.7 + 0.6 * sat(lum(alb))) * E, sat(film.b * 1.2 * br));
        float th = max(film.r * br - 0.0015, 0.0);
        c = c * exp(-BLOOD_SIGMA * th * 2.0) + BLOOD_BODY * (1.0 - exp(-th * 5.0)) * E;
        c *= mix(1.0, 0.66, sat(film.g * 3.5) * sat(rough * 2.0));
        c *= exp(-vec3(0.02, 0.10, 0.55) * film.g);                                    // faintly yellow where it stands deep
        float wet = sat(film.r * 26.0) + sat(film.g * 12.0);
        if (wet > 0.01) {
            vec3 wn = normalize(ng - slope * 0.45 + (n - ng) * 0.25 * sat(1.0 - (film.r + film.g) * 6.0));
            float wv = max(dot(wn, v), 0.02);
            q = pr.boxed != 0u ? q + (reflect(-v, wn) - r) * length(q) : reflect(-v, wn);
            c += (MIRROR(0.02) * oc.y + sunSpecular(F, wn, v, 0.10, lum(F.sunCol)) * sv) * fresnel(wv, vec3(0.03)) * sat(wet);
        }
    }
    // ---- what glows by itself
    if (m.group >= 0.0) {
        vec3 e = m.emit * S.gain[int(m.group)].w;
        if (m.texE != NOTEX) e *= texR(m.texE, uv).rgb;
        if (m.blink.x > 0.0) e *= step(fract((F.time + m.blink.y) / m.blink.x) * m.blink.x, m.blink.z);
        c += e;
    }
    o = vec4(pack(c, F.exposure), cover);
#endif
}
