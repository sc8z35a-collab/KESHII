#version 460
#include "common.glsl"
#include "eraser.glsl"
#include "shade.glsl"
#include "flesh.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; EraserRef E; uvec2 pad0; BoxRef B; uint first; };
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 N;
layout(location = 2) in vec3 X;
layout(location = 3) in vec3 Y;
layout(location = 4) in vec3 rest;
layout(location = 5) in vec3 carved;
layout(location = 6) in vec3 kF;
layout(location = 7) in vec3 fF;
layout(location = 8) in vec3 fC;
layout(location = 9) flat in vec3 restN;
layout(location = 10) flat in uint I;
layout(location = 0) out vec4 o;

void main() {
    Eraser e = E.e[I];
    int which;
    float mis = missing(e, rest, which);
    float raw = smoothstep(-0.05, 0.10, mis);
    vec3 n = normalize(N);
    vec3 v = normalize(F.cam - P);
    Surf s;
    s.p = P;
    s.v = v;
    s.metal = 0.0;
    s.f0 = 0.042;
    s.wet = 0.0;
    s.cav = 1.0;
    vec3 an = abs(restN);

    // ---- plain vinyl
    float fn = vnoise(rest * 2.6 + e.seed * 50.0), lo = vnoise(rest * 0.21 + e.seed * 9.0);
    vec3 alb = vec3(0.80, 0.785, 0.76) * e.tint.rgb * (0.935 + 0.09 * fn + 0.05 * lo);
    alb = mix(alb, alb * vec3(0.86, 0.93, 0.98), e.skinB.x);
    alb = mix(alb, alb * vec3(1.02, 0.62, 0.58), sat(e.skinB.y * smoothstep(20.0, 68.0, rest.y) * 0.55));
    float mot = smoothstep(0.50, 0.66, fbm(rest * 0.33 + e.seed * 70.0)) * e.skinB.w;
    alb = mix(alb, vec3(0.45, 0.50, 0.33), mot * 0.72);
    s.rough = 0.50 + 0.14 * lo;
    // moulding seam round the middle of the thin sides, tiny pits
    float seam = exp(-sq(rest.z / 0.16)) * step(0.5, an.x) + exp(-sq(rest.z / 0.16)) * step(0.5, an.y);
    vec3 bumpG = vec3(0);
    // fine surface grain
    vec2 duv = an.z > 0.5 ? rest.xy : an.x > 0.5 ? rest.zy : rest.xz;
    vec2 dn = texR(F.detailTex, duv / 17.0 + e.seed).rg * 2.0 - 1.0 + 0.55 * (texR(F.detailTex, duv / 5.3).rg * 2.0 - 1.0);
    float dnA = 0.085;

    // ---- the face tile
    vec3 fx = normalize(X), fy = normalize(Y);
    float eyeMask = 0.0;
    vec3 fn3 = n;
    if (restN.z > 0.5 && e.faceRect.z > 0.0 && rest.y > 42.0) {
        vec2 fuv = vec2((rest.x + 15.0) / 30.0, (70.0 - rest.y) / 28.0);
        vec2 a = e.faceRect.xy + clamp(fuv, 0.003, 0.997) * e.faceRect.zw;
        vec4 A = texCL(F.faceA, a, 0.0), Bt = texCL(F.faceB, a, 0.0);
        float tx = e.faceTexel;                                    // atlas uv per texel
        float mmx = 30.0 / (e.faceRect.z / tx), mmy = 28.0 / (e.faceRect.w / tx);
        // step matched to the screen so that distant faces do not shimmer
        float st = max(1.0, length(dFdx(fuv) * e.faceRect.zw / tx) * 0.75);
        float hx = texCL(F.faceB, a + vec2(tx * st, 0), 0.0).r - texCL(F.faceB, a - vec2(tx * st, 0), 0.0).r;
        float hy = texCL(F.faceB, a - vec2(0, tx * st), 0.0).r - texCL(F.faceB, a + vec2(0, tx * st), 0.0).r;
        vec2 g = clamp(vec2(hx / (2.0 * st * mmx), hy / (2.0 * st * mmy)), -2.6, 2.6);
        float w = smoothstep(0.0, 1.2, min(min(fuv.x, 1.0 - fuv.x) * 30.0, (1.0 - fuv.y) * 28.0));
        alb = mix(alb, A.rgb * A.rgb, w);
        s.cav = mix(1.0, A.a, w);
        s.rough = mix(s.rough, Bt.g, w);
        s.wet = Bt.b * w;
        eyeMask = Bt.a > 0.5 ? 1.0 : 0.0;
        dnA *= 1.0 - s.wet;
        // the vertex relief already bends the normal a little; the tile supplies the rest
        vec3 zdir = normalize(cross(fx, fy));
        fn3 = normalize(mix(n, zdir, w) - (fx * g.x + fy * g.y) * w);
    }
    n = fn3;
    n = normalize(n + (an.y > 0.5 ? fx * dn.x + normalize(cross(fx, fy)) * dn.y : an.x > 0.5 ? cross(fx, fy) * dn.x + fy * dn.y : fx * dn.x + fy * dn.y) * dnA);
    alb *= 1.0 - 0.10 * seam;
    s.wrap = vec3(0.40, 0.30, 0.26) * (1.0 - eyeMask * 0.7);
    s.trans = vec3(0.17, 0.085, 0.065) * (1.0 - eyeMask);
    s.eye = eyeMask;

    // ---- dirt, mould, wear, rot
    float dirt = smoothstep(0.62 - 0.35 * e.skinA.x, 0.92 - 0.3 * e.skinA.x, fbm(rest * 0.55 + e.seed * 21.0) + 0.18 * (1.0 - smoothstep(0.0, 3.0, min(15.0 - abs(rest.x), 70.0 - rest.y)))) * sat(e.skinA.x * 1.5) * (1.0 - eyeMask);
    alb = mix(alb, vec3(0.125, 0.098, 0.072), dirt * 0.75);
    float mold = smoothstep(0.60, 0.72, fbm(rest * 0.42 + e.seed * 60.0) + e.skinA.z * 0.28 - 0.05) * smoothstep(0.35, 0.6, vnoise(rest * 4.0)) * sat(e.skinA.z * 2.0) * (1.0 - eyeMask);
    alb = mix(alb, vec3(0.055, 0.085, 0.045), mold * 0.85);
    alb = mix(alb, alb * vec3(0.62, 0.52, 0.34), e.skinA.w * (0.6 + 0.4 * lo));
    s.rough = mix(s.rough, 0.85, max(dirt, mold) * 0.6);

    // ---- wounds
    float relief = 0.0;
    if (mis > -1.6 && which >= 0) {
        vec4 wi = which < 4 ? e.cutI[which] : e.biteI[which - 4].yyzw;
        float healed = which < 4 ? wi.y : e.biteI[which - 4].y, grey = wi.z, fresh = wi.w;
        float rawAmt = which < 4 ? 1.0 : e.biteI[which - 4].x;
        float fr;
        vec4 fl = flesh(carved, e.seed, e.beat, fresh, fr);
        // bruised, bleeding edge on the skin side
        float lip = smoothstep(-1.5, 0.0, mis) * (1.0 - raw) * (1.0 - healed);
        alb = mix(alb, alb * mix(vec3(0.80, 0.36, 0.32), vec3(0.55, 0.40, 0.33), 1.0 - fresh), lip * rawAmt * 0.8);
        vec3 scar = mix(vec3(0.80, 0.755, 0.735), vec3(0.135, 0.135, 0.145), grey) * (0.86 + 0.22 * vnoise(carved * 1.6)) * e.tint.rgb;
        float ridge = vnoise(vec3(carved.xz * 0.9, carved.y * 0.4) + e.seed);
        scar = mix(scar, scar * vec3(1.0, 0.72, 0.69), 0.35 * (1.0 - grey) * smoothstep(0.4, 0.7, ridge));
        vec3 chip = alb * 0.96;                                   // moulding chips and old bites show rubber, not flesh
        vec3 wc = mix(mix(chip, fl.rgb, rawAmt), scar, smoothstep(0.75, 1.0, healed));
        alb = mix(alb, wc, raw);
        float meat = raw * rawAmt * (1.0 - healed);
        s.rough = mix(s.rough, mix(fr, 0.55, healed), raw * rawAmt);
        s.wet = max(s.wet * (1.0 - raw), meat * fresh * 0.9);
        s.wrap = mix(s.wrap, vec3(0.5, 0.16, 0.12), meat);
        s.trans *= 1.0 - meat;
        relief = (fl.w * meat + ridge * 0.35 * raw * healed) * 1.0;
        s.cav *= 1.0 - 0.35 * smoothstep(-0.5, 0.0, mis) * smoothstep(0.7, 0.0, mis) * rawAmt * (1.0 - healed);
        vec3 dp1 = dFdx(P), dp2 = dFdy(P);
        float d1 = dFdx(relief), d2 = dFdy(relief);
        vec3 r1 = cross(dp2, n), r2 = cross(n, dp1);
        float det = dot(dp1, r1);
        vec3 gr = sign(det) * (d1 * r1 + d2 * r2) * 0.001;
        if (abs(det) > 1e-14) n = normalize(abs(det) * n - gr * 0.9);
    }

    // ---- liquid running over the skin
    vec2 fu = e.filmRect.xy + filmUv(carved, raw > 0.5 ? n : restN) * e.filmRect.zw;
    vec4 film = e.filmRect.z > 0.0 ? texCL(F.bodyFilm, fu, 0.0) : vec4(0);
    if (dot(film, vec4(1)) > 0.002) {
        vec2 tx = 1.0 / vec2(textureSize(sampler2D(T2[nonuniformEXT(F.bodyFilm)], SM[0]), 0));
        vec4 fxp = texCL(F.bodyFilm, fu + vec2(tx.x, 0), 0.0), fyp = texCL(F.bodyFilm, fu + vec2(0, tx.y), 0.0);
        vec2 g = vec2(fxp.r + fxp.g - film.r - film.g, film.r + film.g - fyp.r - fyp.g) / 0.5;    // 0.5 mm per texel
        float blot = 0.75 + 0.5 * vnoise(rest * 3.0);
        alb = driedOver(alb, film.b * 1.25 * blot);
        s.rough = mix(s.rough, 0.42, sat(film.b));
        float thick = film.r * blot;
        alb = bloodOver(alb, thick);
        alb = mix(alb, alb * 0.86, sat(film.g * 4.0));
        alb = mix(alb, vec3(0.115, 0.09, 0.065), sat(film.a) * 0.72);
        float w = sat(film.r * 14.0) + sat(film.g * 9.0);
        s.wet = max(s.wet, sat(w));
        s.wrap = mix(s.wrap, vec3(0.12, 0.03, 0.03), sat(thick * 4.0));
        s.trans *= 1.0 - sat(thick * 5.0);
        vec3 gx = an.x > 0.5 ? cross(fx, fy) * -sign(restN.x) : fx * sign(restN.z + 1e-3);
        n = normalize(n - (gx * g.x + fy * g.y) * 1.5 * sat(w));
    }

    // ---- occlusion: sleeve edge, neighbours
    s.ao = 1.0;
    if (e.sleeve.w >= 0.0) s.ao *= mix(0.42, 1.0, smoothstep(-0.2, 3.2, rest.y - (42.0 + e.sleeve.x)));
    float shadow = 1.0;
    vec3 L = normalize(kF + vec3(1e-6));
    for (uint i = 0; i < e.nBox; i++) {
        Box b = B.b[e.boxIdx[i]];
        shadow *= boxShadow(P + n * 0.0006, L, b, 0.26);
        s.ao *= 1.0 - boxOcc(P, n, b);
    }
    s.n = n;
    s.alb = alb;
    if (dot(s.n, v) < 0.0) s.n = normalize(s.n - v * dot(s.n, v) * 1.05);
    vec3 c = shade(F, s, kF, fF, fC, keyColor(F), shadow);
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * length(P - F.cam)));
    o = vec4(pack(c, F.exposure), 1.0);
}
