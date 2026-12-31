#version 460
#include "common.glsl"
#include "eraser.glsl"
#include "shade.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; EraserRef E; uvec2 pad0; BoxRef B; uint first; };
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 N;
layout(location = 2) in vec3 rest;
layout(location = 3) in vec3 kF;
layout(location = 4) in vec3 fF;
layout(location = 5) in vec3 fC;
layout(location = 6) flat in uint I;
layout(location = 7) in float part;
layout(location = 8) flat in vec3 restN;
layout(location = 0) out vec4 o;
void main() {
    vec4 slv = E.e[I].sleeve, slvB = E.e[I].sleeveB, filmRect = E.e[I].filmRect;
    float seed = E.e[I].seed;
    uint flags = E.e[I].flags;
    // cut away together with the body
    if ((flags & 8u) == 0u && (flags & WOUNDED) != 0u) {
        float jag = rag(rest * 0.8, seed) * 0.8;
        bool gone = false;
        [[dont_unroll]] for (int i = 0; i < 4; i++) {
            vec4 c = E.e[I].cut[i];
            if (c.w < 900.0 && dot(c.xyz, rest) - c.w + jag * E.e[I].cutI[i].x > 0.0) gone = true;
        }
        if (gone) discard;
    }
    vec4 film = vec4(0);
    vec2 filmG = vec2(0);
    if (part <= 0.5 && filmRect.z > 0.0 && (flags & 8u) == 0u) {
        vec2 fu = filmRect.xy + filmUv(rest, restN) * filmRect.zw, tx = 1.0 / vec2(textureSize(sampler2D(T2[nonuniformEXT(F.bodyFilm)], SM[0]), 0));
        film = texCL(F.bodyFilm, fu, 0.0);
        filmG = vec2(texCL(F.bodyFilm, fu + vec2(tx.x, 0), 0.0).r - film.r, film.r - texCL(F.bodyFilm, fu + vec2(0, tx.y), 0.0).r) * 2.0;
    }
    bool strip = (flags & 32u) != 0u;
    vec4 rm = E.e[I].rim;
    float top = 42.0, bottom = 1.0, fray = 0.0;
    if (strip) { vec4 d = E.e[I].def0; bottom = d.x + rest.x * d.z; top = bottom + d.y; }
    else {
        // the part torn away for bandages, or by somebody else
        if (rm.x > 0.0) {
            float edge = 42.0 - rm.x * (0.72 + 0.56 * vnoise(vec2(rest.x * 0.23 + rest.z * 0.31, seed * 30.0))) - 0.5 * vnoise(rest.xy * 2.7);
            if (rest.y > edge) discard;
            fray = smoothstep(1.3, 0.0, edge - rest.y);
        }
        // where something went through: the board bursts outward and stays frayed
        int nh = int(rm.y);
        [[dont_unroll]] for (int i = 0; i < 6; i++) {
            vec4 h = E.e[I].hole[i];
            if (i >= nh || h.w <= 0.0) continue;
            vec3 dh = rest - h.xyz;
            float r = length(dh) - h.w * (0.85 + 0.5 * vnoise(vec2(atan(dh.y, dh.x + dh.z) * 2.6, float(i) * 7.0)));
            if (r < 0.0) discard;
            fray = max(fray, smoothstep(0.75, 0.05, r));
        }
    }
    vec3 n = normalize(N), v = normalize(F.cam - P);
    bool inner = part > 0.5;
    float wear = slvB.x, dirt = slvB.y, wetp = slvB.z;
    vec3 an = abs(restN);
    float s;
    if (an.z >= an.x) s = restN.z > 0.0 ? rest.x + 15.6 : 47.8 + (15.6 - rest.x);
    else s = restN.x > 0.0 ? 31.2 + (8.3 - rest.z) : 79.0 + (rest.z + 8.3);
    float pt = slv.w;
    vec2 cell = vec2(mod(pt, 5.0), floor(pt / 5.0));
    vec2 uv = vec2(fract(s / 95.6), clamp((42.0 - (strip ? rest.y - bottom + 6.0 : rest.y)) / 41.0, 0.0, 1.0));
    vec2 auv = (cell + clamp(uv, vec2(0.004, 0.010), vec2(0.996, 0.990))) / vec2(5.0, 4.0);
    vec2 gx = dFdx(vec2(s, rest.y)) / vec2(95.6 * 5.0, 41.0 * 4.0), gy = dFdy(vec2(s, rest.y)) / vec2(95.6 * 5.0, 41.0 * 4.0);
    vec3 print = textureGrad(sampler2D(T2[nonuniformEXT(F.sleeveTex)], SM[1]), auv, gx, gy).rgb;
    float fib = fbm(vec2(s, rest.y) * 1.7 + seed * 40.0), fine = vnoise(vec2(s * 9.0, rest.y * 2.6));
    vec3 paper = vec3(0.72, 0.70, 0.655) * (0.90 + 0.14 * fine);
    vec3 alb = print * (0.96 + 0.06 * fine);
#ifdef PLAIN
    o = plain(F, P, normalize(N), alb, kF, fF, fC, 1.0);
    return;
#endif
    float rough = 0.30, cav = 1.0;
    // worn edges and corners show the board underneath
    float edgeD = min(rest.y - bottom, top - rest.y);
    float corner = smoothstep(2.0, 0.2, min(abs(15.0 - abs(rest.x)) + (an.z > 0.5 ? 0.0 : 0.0), 9.0) * step(an.x, an.z) + min(abs(7.8 - abs(rest.z)), 9.0) * step(an.z, an.x));
    float w = smoothstep(1.22 - 0.95 * wear, 1.32 - 0.88 * wear, fib + 0.30 * corner + 0.34 * smoothstep(3.0, 0.0, edgeD));
    w = max(w, fray);
    alb = mix(alb, paper, w);
    rough = mix(rough, 0.75, w);
    if (inner) { alb = paper * vec3(0.90, 0.86, 0.78); rough = 0.85; cav = mix(0.35, 1.0, smoothstep(6.0, 0.0, edgeD)); }
    // glued overlap down the back
    float lap = s - 63.0;
    cav *= inner ? 1.0 : 1.0 - 0.35 * smoothstep(0.35, 0.0, abs(lap));
    float cr = slv.z;
    float crease = smoothstep(0.10, 0.0, abs(vnoise(vec2(s, rest.y) * 0.17 + seed * 17.0) - 0.5)) * cr;
    alb = mix(alb, paper, crease * 0.6);
    vec2 fold = vec2(0);                                             // how the card is bent, for the light
#ifndef LITE
    float near = 1.0 - smoothstep(0.35, 1.1, length(P - F.cam));
    if (near > 0.0) {
        // the card itself: fibres lying about in all directions, seen wherever the print is gone, felt everywhere
        float f1 = vnoise(vec2(s * 1.1 + rest.y * 0.5, rest.y * 9.0 - s * 2.0) + seed * 9.0), f2 = vnoise(vec2(s * 8.0 + rest.y * 2.2, rest.y * 0.9 - s * 0.3) + seed * 4.0);
        float fibre = 0.5 * f1 + 0.5 * f2, bare = inner ? 1.0 : max(w, crease);
        alb *= mix(1.0, 0.84 + 0.30 * fibre, near * bare);
        // printed in four colours: a hair out of register, a fine rosette, ink thinner on the high fibres
        float dots = sin((s * 0.966 + rest.y * 0.259) * 14.0) * sin((rest.y * 0.966 - s * 0.259) * 14.0);
        float px = length(vec2(dFdx(vec2(s)).x, dFdy(vec2(s)).x));
        alb *= 1.0 + (1.0 - bare) * near * (0.035 * dots * smoothstep(0.20, 0.05, px) - 0.05 * smoothstep(0.62, 0.85, fibre));
        // folds: the ink cracks along them, the card stands up on either side
        float cv = vnoise(vec2(s, rest.y) * 0.17 + seed * 17.0) - 0.5, cw = vnoise(vec2(s * 0.09 - rest.y * 0.13, rest.y * 0.10 + s * 0.05) + seed * 29.0) - 0.5;
        float c2 = smoothstep(0.035, 0.0, abs(cw)) * sat(cr * 1.3 - 0.15) * near;
        float crack = smoothstep(0.022, 0.0, abs(cv)) * cr * near * smoothstep(0.30, 0.55, vnoise(vec2(s, rest.y) * 3.1));
        if (!inner) alb = mix(alb, paper * 1.06, max(crack, 0.7 * c2 * smoothstep(0.35, 0.6, fibre)) * 0.85);
        alb = mix(alb, alb * vec3(0.55, 0.49, 0.42), max(crack, c2) * sat(dirt * 1.5) * 0.6);                        // dirt gathers in them
        fold += vec2(cv, cw) * vec2(exp(-cv * cv / 0.0049), exp(-cw * cw / 0.0049)) * vec2(9.0, 7.0) * cr * near;
        // rubbed: fine scratches in the varnish, all roughly along the way it slides in and out of a pocket
        float hair = smoothstep(0.80, 0.97, vnoise(vec2(s * 5.0 + 0.6 * rest.y, rest.y * 0.33) + seed * 51.0)) * sat(wear * 1.6) * near * (1.0 - bare);
        alb = mix(alb, alb * 0.75 + paper * 0.25, hair * 0.7), rough = mix(rough, 0.6, hair);
        // the cut edge frays into fuzz
        float lip = smoothstep(0.9, 0.0, edgeD) * sat(0.25 + wear);
        alb = mix(alb, paper * (0.85 + 0.35 * fibre), lip * near * 0.8);
        // thumb marks: the same places are always held
        float held = smoothstep(9.0, 3.0, length(vec2(abs(rest.x) - 9.0, (rest.y - 22.0) * 0.8)) + 4.0 * (fib - 0.5)) * step(an.x, an.z);
        alb = mix(alb, alb * vec3(0.66, 0.62, 0.57), held * sat(dirt * 1.3 + wear * 0.25) * 0.55), rough = mix(rough, 0.45, held * 0.4);
    }
    // soaked card swells into waves, turns dark, and keeps a brown line where the wet has stopped
    float tide = vnoise(vec2(s * 0.075, rest.y * 0.10) + seed * 61.0) + 0.25 * fib, reach = tide - 1.05 + 0.95 * max(wetp, 0.55 * dirt);
    float ring = exp(-sq(reach / 0.022)) * sat(max(wetp, dirt) * 2.0);
    alb = mix(alb, alb * vec3(0.62, 0.52, 0.38), ring * 0.55);
    fold += vec2(sin(s * 0.55 + 3.0 * tide + 1.5707963), sin(rest.y * 0.62 + 4.0 * tide)) * 0.16 * sat(wetp * 1.4 + 0.25 * cr);
#endif
    alb = mix(alb, alb * vec3(0.42, 0.36, 0.29), smoothstep(0.35, 0.85, fib + dirt * 0.4 - 0.1) * sat(dirt * 1.4));
    alb *= mix(1.0, 0.60, wetp);
    if (strip) {                                                    // blood coming through from below, darkest in the middle
        float mid = 1.0 - abs(2.0 * (rest.y - bottom) / max(top - bottom, 1.0) - 1.0), so = sat(rm.z * 1.7 * (0.35 + mid) * (0.6 + 0.8 * fib) - 0.12);
        alb = driedOver(alb, so * 0.7);
        alb = bloodOver(alb, so * so * 0.20);
    }
    Surf S;
    S.eye = 0.0;
    S.p = P; S.v = v; S.metal = 0.0; S.f0 = 0.045; S.wet = wetp * 0.5; S.cav = cav;
    S.wrap = vec3(0.08); S.trans = vec3(0.02);
    // liquid on the outside
    if (dot(film, vec4(1)) > 0.002) {
        float blot = 0.75 + 0.5 * vnoise(rest * 3.0);
        alb = driedOver(alb, film.b * 1.25 * blot);
        alb = bloodOver(alb, film.r * blot);
        alb = mix(alb, alb * 0.72, sat(film.g * 5.0));
        alb = mix(alb, vec3(0.115, 0.09, 0.065), sat(film.a) * 0.72);
        S.wet = max(S.wet, sat(film.r * 14.0 + film.g * 7.0));
        vec3 uy = normalize(dirWorld(E, I, vec3(0, 1, 0))), ux = normalize(cross(uy, n));
        n = normalize(n - (ux * filmG.x + uy * filmG.y) * 1.4 * S.wet);
    }
    vec2 dn = texR(F.detailTex, vec2(s, rest.y) / 9.0).rg * 2.0 - 1.0;
    vec3 t = normalize(cross(n, vec3(0.31, 0.9, 0.2)));
    n = normalize(n + (t * dn.x + cross(n, t) * dn.y) * mix(0.03, 0.16, w));
    {   vec3 uy = normalize(dirWorld(E, I, vec3(0, 1, 0))), ux = normalize(cross(uy, n) + vec3(1e-5));
        n = normalize(n + ux * fold.x * 0.20 + uy * fold.y * 0.20);
    }
    if (dot(n, v) < 0.0) n = inner ? -n : normalize(n - v * dot(n, v) * 1.05);
    S.n = n; S.alb = alb; S.rough = rough;
    S.ao = 1.0;
    float shadow = 1.0;
    vec3 L = normalize(kF + vec3(1e-6));
    [[dont_unroll]] for (uint i = 0; i < E.e[I].nBox; i++) {
        Box b = B.b[E.e[I].boxIdx[i]];
        shadow *= boxShadow(P + n * 0.0006, L, b, F.keySoft);
        S.ao *= 1.0 - boxOcc(P, n, b);
    }
    if (inner) shadow *= 0.35;
    vec3 c = shade(F, S, kF, fF, fC, keyColor(F), shadow);
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * length(P - F.cam)));
    o = vec4(pack(c, F.exposure), 1.0);
}
