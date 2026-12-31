#version 460
#define TABLES 2
#include "common.glsl"
#include "eraser.glsl"
#include "shade.glsl"
#include "flesh.glsl"
// Cross-sections: flesh, scars and what runs over them, laid over the skin that body.frag has drawn.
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
    int which;
    float mis = missing(E, I, rest, which);
    if (mis > -0.05 && which < 10) {                          // of several cuts, the one on whose face this lies
        int on;
        if (missing(E, I, carved, on) > -0.6) which = on;
    }
    vec4 wi;                                                  // how raw, healed, grey, fresh
    if (which < 0) wi = vec4(0);
    else if (which < 4) wi = vec4(1.0, E.e[I].cutI[which].yzw);
    else if (which < 10) wi = E.e[I].biteI[which - 4];
    else wi = E.e[I].gashI[which - 10];
#ifdef PLAIN
    if (mis < -0.05) discard;
    // what is inside, in a few strokes: rind, fat, muscle in strands, the spine with its marrow, two lungs and a heart above, gut below
    vec2 at = carved.xz, q2 = abs(at) / vec2(15.0, 8.0);
    float edge_ = max(q2.x, q2.y) + 0.05 * vnoise(at * 0.9), up = smoothstep(27.0, 30.0, carved.y) * (1.0 - smoothstep(43.0, 46.0, carved.y));
    vec3 in_ = mix(vec3(0.30, 0.030, 0.026), vec3(0.46, 0.085, 0.070), vnoise(at * vec2(2.6, 1.1)));
    float coil = 0.5 + 0.5 * sin(length(at - vec2(3.0, 1.0)) * 2.6 + 2.0 * vnoise(at * 0.5));
    in_ = mix(in_, mix(vec3(0.24, 0.05, 0.05), vec3(0.66, 0.34, 0.29), coil), (1.0 - up) * smoothstep(0.66, 0.60, edge_) * (1.0 - smoothstep(26.0, 28.0, carved.y)));
    in_ = mix(in_, vec3(0.55, 0.20, 0.19), up * smoothstep(1.0, 0.85, length((abs(at) - vec2(6.2, 0.4)) / vec2(4.0, 4.4))));
    in_ = mix(in_, vec3(0.20, 0.012, 0.014), up * smoothstep(1.0, 0.8, length((at - vec2(1.0, 1.6)) / vec2(2.4, 2.6))));
    float sp = length(at - vec2(0.0, -4.6));
    in_ = mix(in_, vec3(0.70, 0.62, 0.50), smoothstep(1.9, 1.6, sp)), in_ = mix(in_, vec3(0.34, 0.05, 0.04), smoothstep(0.8, 0.6, sp));
    in_ = mix(in_, vec3(0.68, 0.50, 0.24), smoothstep(0.80, 0.84, edge_)), in_ = mix(in_, vec3(0.70, 0.62, 0.56), smoothstep(0.92, 0.95, edge_));
    o = plain(F, P, normalize(N), mix(in_, vec3(0.60, 0.50, 0.47), wi.y), kF, fF, fC, max(wi.x, wi.y));
    return;
#endif
    float skinned = smoothstep(0.75, 1.0, wi.y);
    // moulding chips and old bites show rubber, not flesh
    float a = smoothstep(-0.05, 0.10, mis) * max(wi.x, skinned);
    float seed = E.e[I].seed;
    float ridge = vnoise(vec3(carved.xz * 0.9, carved.y * 0.4) + seed);
    vec3 n = normalize(N), dp1 = ddx3(P), dp2 = ddy3(P);
    vec3 r1 = cross(dp2, n), r2 = cross(n, dp1);
    float det = dot(dp1, r1);
    float fr = 0.2;
    vec4 fl = flesh(F, carved, seed, E.e[I].beat, wi.w, fr);
    float relief = mix(fl.w, ridge * 0.35, wi.y);
    // what is finer than a pixel is not seen as relief but evens out: no grain of light and dark points
    float px = max(length(ddx3(carved)), length(ddy3(carved)));
    vec3 gr = sign(det) * (dFdx(vec2(relief)).x * r1 + dFdy(vec2(relief)).x * r2) * (0.001 / (1.0 + sq(px * 11.0)));
    if (a < 0.004) discard;
    if (abs(det) > 1e-14) n = normalize(abs(det) * n - gr * 0.9);

    vec3 scar = mix(vec3(0.80, 0.755, 0.735), vec3(0.135, 0.135, 0.145), wi.z) * (0.86 + 0.22 * vnoise(carved * 1.6)) * E.e[I].tint.rgb;
    scar = mix(scar, scar * vec3(1.0, 0.72, 0.69), 0.35 * (1.0 - wi.z) * smoothstep(0.4, 0.7, ridge));
    Surf s;
    s.p = P;
    s.v = normalize(F.cam - P);
    s.alb = mix(fl.rgb, scar, skinned);
    s.metal = 0.0;
    s.f0 = 0.042;
    s.rough = mix(fr, 0.55, wi.y);
    s.wet = (1.0 - wi.y) * wi.w * 0.9;
    s.wrap = mix(vec3(0.5, 0.16, 0.12), vec3(0.40, 0.30, 0.26), wi.y);
    s.trans = vec3(0.17, 0.085, 0.065) * wi.y;
    s.eye = 0.0;
    s.cav = 1.0 - 0.35 * smoothstep(0.7, 0.0, mis) * (1.0 - wi.y);
    if (which >= 10) s.cav *= mix(1.0, 0.28, smoothstep(0.05, 0.9, mis) * sat(E.e[I].gashT[which - 10].w * 0.25));      // it is dark down there

    // liquid on the cut face
    vec4 rect = E.e[I].filmRect;
    vec3 side = which < 0 ? restN : which < 4 ? E.e[I].cut[which].xyz : which < 10 ? normalize(E.e[I].bite[which - 4].xyz - carved + vec3(1e-4)) : E.e[I].gashN[which - 10].xyz;
    vec4 film = rect.z > 0.0 ? texCL(F.bodyFilm, rect.xy + filmUv(carved, side) * rect.zw, 0.0) : vec4(0);
    s.alb = driedOver(s.alb, film.b * 1.25);
    s.alb = bloodOver(s.alb, film.r);
    s.alb = mix(s.alb, vec3(0.115, 0.09, 0.065), sat(film.a) * 0.72);
    s.wet = max(s.wet, sat(film.r * 14.0 + film.g * 9.0));

    s.ao = E.e[I].sleeve.w >= 0.0 ? mix(0.42, 1.0, smoothstep(-0.2, 3.2, rest.y - (42.0 + E.e[I].sleeve.x))) : 1.0;
    float shadow = 1.0;
#ifndef LITE
    vec3 L = normalize(kF + vec3(1e-6));
    [[dont_unroll]] for (uint i = 0; i < E.e[I].nBox; i++) {
        Box b = B.b[E.e[I].boxIdx[i]];
        shadow *= boxShadow(P + n * 0.0006, L, b, F.keySoft);
        s.ao *= 1.0 - boxOcc(P, n, b);
    }
#endif
    if (dot(n, s.v) < 0.0) n = normalize(n - s.v * dot(n, s.v) * 1.05);
    s.n = n;
    vec3 c = shade(F, s, kF, fF, fC, keyColor(F), shadow);
    o = vec4(lit(c, F.exposure), a);
}
