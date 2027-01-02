#version 460
#include "common.glsl"
// One step of a thin film of liquid, on a page of the world (mode 1) or on the skin of an eraser (mode 0).
// R blood mm, G clear liquid mm, B dried blood, A dirt.
//
//   dh/dt = div( rho g / (3 mu)  h^3  ( gn grad(h + bed) - gt ) )          lubrication theory
//
// worked out as what passes through the faces between the cells. Both sides of a face come to the same number, so what leaves one
// cell arrives in the next. A film moves on over dry ground only when it stands higher than the rim can hold (contact angle), and the
// sooner the more of the neighbourhood is wet already (surface tension).
layout(push_constant, scalar) uniform PC { FrameRef F; uint src; int mode; vec4 rect; ivec4 nb; vec3 g; float dt; vec4 dom; vec2 off; float cell; float dry; float seed; };
layout(location = 0) out vec4 o;
ivec2 size, base;
const vec4 SHUT = vec4(-1.0);
// a cell by its place in this tile, also beyond its border
vec4 at(ivec2 p) {
    if (mode == 0) {
        if (p.y < 140) { if (p.x < 4) p.x += 184; else if (p.x >= 188) p.x -= 184; if (p.y < 0) return SHUT; }     // once round the body
        else if (p.y < 142 || p.y >= 176 || p.x < 1 || p.x > 122 || p.x == 61 || p.x == 62) return SHUT;           // the two ends
        return fetch(src, base + p);
    }
    if (float(p.x) < dom.x || float(p.y) < dom.y || float(p.x) > dom.z || float(p.y) > dom.w) return SHUT;
    bvec2 lo = lessThan(p, ivec2(1)), hi = greaterThan(p, ivec2(126));
    if (!any(lo) && !any(hi)) return fetch(src, base + p);
    if ((lo.x || hi.x) && (lo.y || hi.y)) return SHUT;
    int k = lo.x ? nb.x : hi.x ? nb.y : lo.y ? nb.z : nb.w;
    if (k < 0) return SHUT;
    p += ivec2(lo.x ? 126 : hi.x ? -126 : 0, lo.y ? 126 : hi.y ? -126 : 0);
    return fetch(src, ivec2(k & 0xffff, k >> 16) + p);
}
// gravity at a place: along the two axes of the tile, and into the surface; parts of g
vec3 pull(vec2 p) {
    if (mode == 1) return g;
    vec2 mm = p * 0.5;
    if (mm.y > 70.0) return mm.x < 31.0 ? vec3(g.x, g.z, -g.y) : vec3(g.x, g.z, g.y);
    float s = mm.x - 2.0;
    return s < 30.0 ? vec3(g.x, -g.y, -g.z) : s < 46.0 ? vec3(-g.z, -g.y, -g.x) : s < 76.0 ? vec3(-g.x, -g.y, g.z) : vec3(g.z, -g.y, g.x);
}
float rough(vec2 p) { return vnoise((p + off) * (mode == 0 ? 0.25 : 0.19) + seed * 17.0); }
float bed(vec2 p) { return mode == 0 ? 0.0 : 0.16 * vnoise((p + off) * 0.021 + 3.1) + 0.05 * vnoise((p + off) * 0.083 + 9.7); }      // no floor is quite flat; mm
// What passes from a to b in this step, in mm of a cell; negative: the other way. wa, wb: how many cells round each are wet.
float flux(vec4 a, vec4 b, vec2 pa, vec2 pb, float wa, float wb, bool across) {
    if (b.x < 0.0) return 0.0;
    float ha = a.r + a.g, hb = b.r + b.g;
    if (ha + hb < 0.002) return 0.0;
    vec3 G = pull((pa + pb) * 0.5);
    float s = across ? G.x * sign(pb.x - pa.x) : G.y * sign(pb.y - pa.y);
    if (abs(pb.x - pa.x) > 1.5) s = G.x * -sign(pb.x - pa.x);                       // over the seam at the back
    float d = G.z * (ha + bed(pa) - hb - bed(pb)) / cell + s;
    vec4 u = d > 0.0 ? a : b;
    float hu = d > 0.0 ? ha : hb, hd = d > 0.0 ? hb : ha, wd = d > 0.0 ? wb : wa;
    // what the surface keeps for itself, and what a dry rim holds back
    float n = 0.55 + 0.9 * rough(d > 0.0 ? pb : pa), level = sat(G.z);
    float keep = mix(0.030, 0.040, level) * n, rim = mix(0.105, 0.62, level * level) * n * (1.0 + 2.5 * min(u.b, 1.0)) * mix(1.45, 0.62, sat((wd - 1.0) / 2.0));
    float e = max(hu - mix(rim, keep, smoothstep(0.004, 0.030, hd)), 0.0);
    if (e <= 0.0) return 0.0;
    float mob = mix(3270.0, 770.0, u.r / max(hu, 1e-4)) * e * e * e;                // mm^2/s: rho g / 3 mu
    float q = min(mob * abs(d) * dt / cell, 0.21 * e);
    q = min(q, 0.20 * abs(ha - hb) * abs(G.z) + 0.21 * e * sat(abs(s) * 8.0));      // two cells do not trade places
    return d > 0.0 ? q : -q;
}
float wet(vec4 c) { return c.r + c.g > 0.02 ? 1.0 : 0.0; }
void main() {
    vec2 N = vec2(textureSize(sampler2D(T2[nonuniformEXT(src)], SM[2]), 0));
    base = ivec2(rect.xy * N + 0.5);
    ivec2 p = ivec2(gl_FragCoord.xy) - base;
    if (mode == 1 && (p.x == 0 || p.y == 0 || p.x == 127 || p.y == 127)) {          // the outer cells repeat what is next door, for smooth pictures
        vec4 c = at(p);
        o = c.x < 0.0 ? fetch(src, base + clamp(p, ivec2(1), ivec2(126))) : c;
        return;
    }
    if (mode == 0 && ((p.y == 140 || p.y == 141) || (p.y < 140 && (p.x < 4 || p.x >= 188)))) { vec4 c = at(p); o = max(c, vec4(0.0)); return; }
    vec4 c = at(p);
    if (c.x < 0.0) { o = fetch(src, base + p); return; }
    vec4 L = at(p + ivec2(-1, 0)), R = at(p + ivec2(1, 0)), U = at(p + ivec2(0, -1)), D = at(p + ivec2(0, 1));
    vec2 w = c.rg;
    float h = c.r + c.g, av = 0.25 * (max(L.r + L.g, 0.0) + max(R.r + R.g, 0.0) + max(U.r + U.g, 0.0) + max(D.r + D.g, 0.0));
    if (h + av > 1e-5) {
        vec2 P = vec2(p);
        float a = wet(at(p + ivec2(-1, -1))), b = wet(at(p + ivec2(1, -1))), d = wet(at(p + ivec2(-1, 1))), e = wet(at(p + ivec2(1, 1)));
        float l = wet(L), r = wet(R), u = wet(U), v = wet(D), m = wet(c), self = l + r + u + v;
        float q[4];
        q[0] = flux(c, L, P, P + vec2(-1, 0), self, m + a + d + wet(at(p + ivec2(-2, 0))), true);
        q[1] = flux(c, R, P, P + vec2(1, 0), self, m + b + e + wet(at(p + ivec2(2, 0))), true);
        q[2] = flux(c, U, P, P + vec2(0, -1), self, m + a + b + wet(at(p + ivec2(0, -2))), false);
        q[3] = flux(c, D, P, P + vec2(0, 1), self, m + d + e + wet(at(p + ivec2(0, 2))), false);
        #define PASS(k, X) w += q[k] > 0.0 ? -c.rg * (q[k] / max(h, 1e-5)) : X.rg * (-q[k] / max(X.r + X.g, 1e-5));
        PASS(0, L) PASS(1, R) PASS(2, U) PASS(3, D)
        // blood and water that touch run into each other: as much blood goes over as clear liquid comes back
        float x = c.r / max(h, 1e-5), mixed = 0.0;
        #define MIX(X) if (X.r + X.g > 0.004) mixed += min(h, X.r + X.g) * (X.r / (X.r + X.g) - x);
        MIX(L) MIX(R) MIX(U) MIX(D)
        mixed = clamp(mixed * min(dt * 4.5, 0.2), -w.r, w.g);
        w += vec2(mixed, -mixed);
        w = max(w, vec2(0.0));
    }
    // it dries from the rim inward and leaves a darker line there; water just goes
    float rm = smoothstep(0.0, 0.05, abs(w.r + w.g - av)) * 1.8 + 1.0, dq = min(w.r, dry * dt * rm * (0.0016 + 0.010 * w.r));
    w.r -= dq;
    c.b = min(c.b + dq * 11.0, 1.35);
    w.g = max(w.g - dry * dt * (0.0035 + 0.02 * w.g), 0.0);
    float re = min(c.b, w.g * dt * 0.45);                                           // fresh liquid softens what had dried
    c.b -= re; w.r += re * 0.05;
    o = vec4(w, c.b, c.a);
    if (o.r + o.g < 0.0004) o.rg = vec2(0.0);
}
