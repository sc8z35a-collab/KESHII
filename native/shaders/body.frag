#version 460
#include "common.glsl"
#include "eraser.glsl"
#include "shade.glsl"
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
layout(location = 11) in vec2 bruise;
layout(location = 0) out vec4 o;

// Mould grows in round colonies of different ages. x: density, y: age
vec2 colonies(vec2 p, float cell, float sd) {
    vec2 g = floor(p / cell), best = vec2(0);
    float fray = (vnoise(vec3(p * 1.7, sd * 9.0)) - 0.5) * 0.9 + (vnoise(vec3(p * 5.3, sd * 5.0)) - 0.5) * 0.35;
    [[dont_unroll]] for (int i = 0; i < 9; i++) {
        vec2 c = g + vec2(float(i) - floor(float(i) / 3.0 + 0.01) * 3.0 - 1.0, floor(float(i) / 3.0 + 0.01) - 1.0);
        vec2 h = textureLod(sampler2D(T2[0], SM[1]), (c + floor(sd * 97.0) + 0.5) / 256.0, 0.0).rg;      // two random numbers per cell
        float h3 = fract(h.x * 5.13 + h.y * 11.7);
        float k = 1.0 - smoothstep(0.25, 1.0, (length(p - (c + 0.15 + 0.7 * h) * cell) + fray) / (cell * (0.10 + 0.55 * h3 * h3 * h3 + 0.12 * h3)));
        if (k > best.x) best = vec2(k, h3);
    }
    return best;
}
void main() {
    vec4 skinA = E.e[I].skinA, skinB = E.e[I].skinB, tint = E.e[I].tint, faceRect = E.e[I].faceRect, filmRect = E.e[I].filmRect;
    float seed = E.e[I].seed;
    bool wounded = (E.e[I].flags & WOUNDED) != 0u;       // the same for a whole triangle, so differences stay valid inside
    int which = -1;
    float mis = -1e3;
    if (wounded) mis = missing(E, I, rest, which);
    vec3 an = abs(restN);
    vec2 duv = an.z > 0.5 ? rest.xy : an.x > 0.5 ? rest.zy : rest.xz;
#ifndef LITE
    // first, while there is little else to keep in mind
    vec2 c1 = vec2(0), c2 = vec2(0);
    if (skinA.z > 0.02) c1 = colonies(duv, 3.4, seed), c2 = colonies(duv + 11.0, 1.25, seed + 0.37);
#endif
    vec2 rash = vec2(0);
    if ((E.e[I].flags & 1024u) != 0u) {                    // raised red spots, some with a pale head
        uint fl = E.e[I].flags;
        float many = (((fl & 0x1000000u) != 0u ? 1.0 : 0.0) + ((fl & 0x2000000u) != 0u ? 2.0 : 0.0) + ((fl & 0x4000000u) != 0u ? 4.0 : 0.0) + ((fl & 0x8000000u) != 0u ? 8.0 : 0.0)) / 15.0;
        vec2 q = (duv + (an.z > 0.5 ? 0.0 : an.x > 0.5 ? 40.0 : 80.0)) * 0.40 + seed * 31.0, c = floor(q);
        [[dont_unroll]] for (int k = 0; k < 4; k++) {
            vec2 cc = c + vec2(k & 1, k >> 1) - vec2(step(fract(q.x), 0.5), step(fract(q.y), 0.5)), h = hash22(cc + 5.0);
            float on = step(1.0 - 0.85 * many, hash12(cc + 11.0)), rr = 0.16 + 0.20 * h.x, dd = length(q - cc - 0.2 - 0.6 * h);
            rash = max(rash, on * vec2(smoothstep(rr, rr * 0.45, dd), step(0.6, h.y) * smoothstep(rr * 0.36, rr * 0.2, dd)));
        }
    }
    vec4 film = vec4(0);
    vec2 filmG = vec2(0);
    if (filmRect.z > 0.0) {
        vec2 fu = filmRect.xy + filmUv(carved, restN) * filmRect.zw, tx = 1.0 / vec2(textureSize(sampler2D(T2[nonuniformEXT(F.bodyFilm)], SM[0]), 0));
        film = texCL(F.bodyFilm, fu, 0.0);
        filmG = (vec2(dot(texCL(F.bodyFilm, fu + vec2(tx.x, 0), 0.0).rg, vec2(1)), -dot(texCL(F.bodyFilm, fu + vec2(0, tx.y), 0.0).rg, vec2(1))) + (film.r + film.g) * vec2(-1, 1)) * 2.0;    // 0.5 mm per texel
    }
    vec3 n = normalize(N);
    vec3 v = normalize(F.cam - P);
    Surf s;
    s.p = P;
    s.v = v;
    s.metal = 0.0;
    s.f0 = 0.042;
    s.wet = 0.0;
    s.cav = 1.0;

    // ---- plain vinyl
    float fn = vnoise(rest * 2.6 + seed * 50.0), lo = vnoise(rest * 0.21 + seed * 9.0);
    vec3 alb = vec3(0.80, 0.785, 0.76) * tint.rgb * (0.935 + 0.09 * fn + 0.05 * lo);
#ifdef PLAIN
    if (restN.z > 0.5 && faceRect.z > 0.0 && rest.y > 42.0) {               // nobody is without a face, whatever the driver refuses
        vec2 fuv = vec2((rest.x + 15.0) / 30.0, (70.0 - rest.y) / 28.0);
        vec4 A = texCL(F.faceA, faceRect.xy + clamp(fuv, 0.003, 0.997) * faceRect.zw, 0.0);
        alb = mix(alb, A.rgb * A.rgb * (0.55 + 0.45 * A.a), smoothstep(0.0, 1.2, min(min(fuv.x, 1.0 - fuv.x) * 30.0, (1.0 - fuv.y) * 28.0)));
    }
    alb = bloodOver(driedOver(alb, film.b * 1.25), film.r);
    o = plain(F, P, normalize(N), alb, kF, fF, fC, 1.0);
    return;
#endif
    alb = mix(alb, alb * vec3(0.86, 0.93, 0.98), skinB.x);
    alb = mix(alb, alb * vec3(1.02, 0.62, 0.58), sat(skinB.y * smoothstep(20.0, 68.0, rest.y) * 0.55));
    if (skinB.w > 0.0) {                                   // ill: feverish red patches with sallow ones between them
        float sick = fbm(rest * 0.33 + seed * 70.0);
        alb = mix(alb, vec3(0.45, 0.50, 0.33), smoothstep(0.50, 0.66, sick) * skinB.w * 0.72);
        alb = mix(alb, alb * vec3(1.0, 0.46, 0.40), (1.0 - smoothstep(0.30, 0.46, sick)) * skinB.w * 0.80);
    }
    s.rough = 0.50 + 0.14 * lo;
    alb = mix(alb, vec3(0.62, 0.13, 0.11), 0.72 * rash.x);
    alb = mix(alb, vec3(0.80, 0.70, 0.48), 0.6 * rash.y);
    s.rough = mix(s.rough, 0.34, 0.6 * rash.x);
    // what makes it a body: blood close under the skin in patches, yellowed where it is old, corners rubbed grey
    alb *= mix(vec3(1.0), vec3(1.01, 0.95, 0.935), smoothstep(0.40, 0.72, lo) * fn);
    // moulding seam round the middle of the thin sides, tiny pits
    float seam = exp(-sq(rest.z / 0.16)) * step(0.5, an.x) + exp(-sq(rest.z / 0.16)) * step(0.5, an.y);
    vec3 bumpG = vec3(0);
    // fine surface grain
    vec2 dn = texR(F.detailTex, duv / 17.0 + seed).rg * 2.0 - 1.0 + 0.55 * (texR(F.detailTex, duv / 5.3).rg * 2.0 - 1.0);
    float dnA = 0.085;
#ifndef LITE
    vec4 mark = texR(F.wearTex, duv / 44.0 + fract(seed * vec2(7.31, 3.77) + (an.z > 0.5 ? 0.0 : 0.37)));
#endif

    // pores: the grain is dark at the bottom and dull; the skin between them has a faint polish from handling
    float pore = sat(0.5 + 0.9 * dn.x * dn.y + 0.5 * dn.y);
    s.cav = 0.90 + 0.10 * pore, s.rough += 0.10 * (0.5 - pore);

    // ---- the face tile
    vec3 fx = normalize(X), fy = normalize(Y);
    float eyeMask = 0.0;
    vec3 fn3 = n;
    if (restN.z > 0.5 && faceRect.z > 0.0 && rest.y > 42.0) {
        vec2 fuv = vec2((rest.x + 15.0) / 30.0, (70.0 - rest.y) / 28.0);
        vec2 a = faceRect.xy + clamp(fuv, 0.003, 0.997) * faceRect.zw;
        vec4 A = texCL(F.faceA, a, 0.0), Bt = texCL(F.faceB, a, 0.0);
        float tx = E.e[I].faceTexel;                                    // atlas uv per texel
        float mmx = 30.0 / (faceRect.z / tx), mmy = 28.0 / (faceRect.w / tx);
        // step matched to the screen so that distant faces do not shimmer
        float st = max(1.5, length(dFdx(fuv) * faceRect.zw / tx) * 0.75);
        float hx = texCL(F.faceB, a + vec2(tx * st, 0), 0.0).r - texCL(F.faceB, a - vec2(tx * st, 0), 0.0).r;
        float hy = texCL(F.faceB, a - vec2(0, tx * st), 0.0).r - texCL(F.faceB, a + vec2(0, tx * st), 0.0).r;
        vec2 g = clamp(vec2(hx / (2.0 * st * mmx), hy / (2.0 * st * mmy)), -1.7, 1.7);
        float w = smoothstep(0.0, 1.2, min(min(fuv.x, 1.0 - fuv.x) * 30.0, (1.0 - fuv.y) * 28.0));
        alb = mix(alb, A.rgb * A.rgb, w);
        s.cav = mix(s.cav, A.a, w);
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
    // grime: a greasy film, thicker along edges, near the floor and where hands go
    float dk = skinA.x, rimD = min(15.0 - abs(rest.x), min(70.0 - rest.y, 8.0 - abs(rest.z) + 6.0 * step(0.5, an.z)));
    // edges are thin: light gets through, and they are the first to be scuffed
    float thin = exp(-max(rimD, 0.0) * 0.42) * (1.0 - eyeMask);
    s.trans += vec3(0.085, 0.030, 0.018) * thin;
    thin *= 0.55 * smoothstep(0.42, 0.75, 0.6 * lo + 0.4 * fn);
    alb = mix(alb, alb * vec3(0.66, 0.655, 0.67), thin);
    s.rough = mix(s.rough, 0.78, thin);
    float smear = fbm(vec3(rest.x * 0.30, rest.y * 0.085, rest.z * 0.30) + seed * 21.0), grit = vnoise(rest * 1.9 + seed * 3.0);
    float dirt = sat(smear * 1.15 - 0.42 + 0.30 * (1.0 - smoothstep(0.0, 2.2, rimD)) + 0.32 * (1.0 - smoothstep(0.0, 16.0, rest.y)) + 0.16 * (grit - 0.5)) * sat(dk * 1.9) * (1.0 - eyeMask);
    alb = mix(alb, alb * mix(vec3(0.70, 0.62, 0.50), vec3(0.33, 0.27, 0.20), sat(dirt * 1.4)), sat(dirt * 1.8) * (0.35 + 0.65 * dk));
    alb = mix(alb, vec3(0.13, 0.105, 0.08), 0.34 * dk * smoothstep(0.62, 0.86, grit) * smoothstep(0.40, 0.72, smear) * sat(dirt * 2.0));
    float mold = 0.0;
#ifndef LITE
    float near = (1.0 - smoothstep(0.35, 1.1, length(P - F.cam))) * (1.0 - eyeMask);      // finer than a pixel further away
    if (near > 0.0) {
        // graphite rubbed in, fingertips, scratches, crumbs of itself and hairs that stick to it, see make_textures.py
        vec4 wr = vec4(mark.xyz, mark.w * 2.0 - 1.0);
        float used = skinA.y, lead = wr.x * sat(used * 1.3 + dk * 0.5) * near;
        alb *= 1.0 - lead * 0.26;
        s.rough = mix(s.rough, 0.36, lead * 0.5);
        float grease = wr.y * sat(0.22 + dk * 1.3 + used * 0.4) * near;
        s.rough = mix(s.rough, 0.27, grease * 0.42);
        alb *= 1.0 - grease * (0.03 + 0.15 * sat(dk * 1.6));
        // scuffs and hairlines, paler while they are new, dark once dirt has settled in them
        float sc = sat(wr.z * 1.5 + sat(used * 0.85 + dk * 0.2) - 0.98) * near;
        alb *= mix(1.0, mix(1.09, 0.45, sat(dk * 2.2)), sc);
        s.cav *= 1.0 - 0.35 * sc;
        s.rough = mix(s.rough, 0.80, sc * 0.6);
        float roll = step(rimD, 5.5) * sat(used * 2.4) * sat(wr.w * 3.0) * near;
        alb = mix(alb, vec3(0.36, 0.35, 0.36) * (0.45 + 0.75 * wr.w), roll * 0.85);
        alb = mix(alb, vec3(0.13, 0.13, 0.16), sat(-wr.w) * sat(dk * 2.0 + used * 0.4 - 0.1) * near * 0.8);
        // dust settles on what faces up
        float dust = smoothstep(0.35, 0.95, N.y) * sat(dk * 1.4 + 0.08) * (0.45 + 0.75 * smear) * (1.0 - s.wet) * near;
        alb = mix(alb, vec3(0.40, 0.375, 0.34) * (0.85 + 0.3 * grit), dust * 0.42);
        s.rough = mix(s.rough, 0.92, dust * 0.6);
    }
    if (skinA.z > 0.02) {
        float where = smoothstep(0.66 - 0.36 * skinA.z, 0.86 - 0.30 * skinA.z, fbm(rest * 0.115 + seed * 60.0));
        mold = max(c1.x, 0.75 * c2.x) * where * sat(skinA.z * 2.2) * (1.0 - eyeMask);
        vec3 col = mix(vec3(0.16, 0.19, 0.125), vec3(0.028, 0.034, 0.026), c1.y);
        // a pale halo of threads round the spots
        alb = mix(alb, alb * vec3(0.66, 0.72, 0.56), 0.6 * where * sat(skinA.z * 2.0) * (1.0 - eyeMask));
        alb = mix(alb, col, mold * 0.86);
    }
#endif
    alb = mix(alb, alb * vec3(0.62, 0.52, 0.34), skinA.w * (0.6 + 0.4 * lo));
    s.rough = mix(s.rough, 0.85, max(dirt, mold) * 0.8);

    if ((E.e[I].flags & 4096u) != 0u)                      // or poured out of two pots: a wavy border right through it
        alb *= mix(vec3(1.0), vec3(0.36, 0.56, 0.74), smoothstep(-0.5, 0.5, rest.x + 3.2 * sin(rest.y * 0.13 + seed * 40.0) + 5.0 * lo - 2.5) * (1.0 - s.eye));
    if ((E.e[I].flags & 2048u) != 0u && s.eye < 0.5) alb *= vec3(0.56, 0.66, 0.69), s.trans += vec3(0.34, 0.42, 0.44), s.rough *= 0.45;      // came off the line see-through
    // ---- the bruised, bleeding edge of a wound; what lies inside is drawn over this by wound.frag
    if (mis > -1.6 && which >= 0) {
        vec4 wi;                                              // how raw, healed, grey, fresh
        if (which < 4) wi = vec4(1.0, E.e[I].cutI[which].yzw);
        else if (which < 10) wi = E.e[I].biteI[which - 4];
        else wi = E.e[I].gashI[which - 10];
        alb = mix(alb, alb * mix(vec3(0.80, 0.36, 0.32), vec3(0.55, 0.40, 0.33), 1.0 - wi.w), smoothstep(-1.5, 0.0, mis) * (1.0 - wi.y) * wi.x * 0.8);
        s.cav *= 1.0 - 0.35 * smoothstep(-0.5, 0.0, mis) * wi.x * (1.0 - wi.y);
    }

    // ---- beaten: blue and red round the dent, darkest at its rim, yellow further out; see body.vert
    alb *= 1.0 - vec3(0.28, 0.58, 0.50) * sat(bruise.x) * (0.65 + 0.5 * fn);
    alb *= 1.0 - vec3(0.10, 0.16, 0.48) * sat(bruise.y);
    s.cav *= 1.0 - 0.22 * sat(bruise.x);

    // ---- liquid running over the skin
    if (dot(film, vec4(1)) > 0.002) {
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
        n = normalize(n - (gx * filmG.x + fy * filmG.y) * 1.5 * sat(w));
    }

    // ---- occlusion: sleeve edge, neighbours
    s.ao = 1.0;
    if (E.e[I].sleeve.w >= 0.0) s.ao *= mix(0.42, 1.0, smoothstep(-0.2, 3.2, rest.y - (42.0 + E.e[I].sleeve.x)));
    float shadow = 1.0;
    vec3 L = normalize(kF + vec3(1e-6));
    [[dont_unroll]] for (uint i = 0; i < E.e[I].nBox; i++) {
        Box b = B.b[E.e[I].boxIdx[i]];
        shadow *= boxShadow(P + n * 0.0006, L, b, F.keySoft);
        s.ao *= 1.0 - boxOcc(P, n, b);
    }
    s.n = n;
    s.alb = alb;
    if (dot(s.n, v) < 0.0) s.n = normalize(s.n - v * dot(s.n, v) * 1.05);
    vec3 c = shade(F, s, kF, fF, fC, keyColor(F), shadow);
    if ((E.e[I].flags & 64u) != 0u) {                       // the light of the lantern wanders over it
        float q = rest.x * 0.10 + rest.z * 0.13 + F.time * 0.9, w = sin(q * 2.1 + sin(rest.y * 0.11 + F.time * 0.7) * 1.3);
        c += vec3(0.85, 0.52, 0.20) * (0.05 + 0.28 * smoothstep(0.15, 0.95, w) + 0.45 * pow(1.0 - sat(dot(n, v)), 3.0));
    }
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * length(P - F.cam)));
    o = vec4(pack(c, F.exposure), 1.0);
}
