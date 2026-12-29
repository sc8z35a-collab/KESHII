#version 460
#include "common.glsl"
// One step of thin-film flow on a tile. R blood mm, G clear liquid mm, B dried blood, A dirt (bodies) or local age (scenes).
layout(push_constant, scalar) uniform PC { FrameRef F; uint src; int mode; vec4 rect; vec2 g; vec2 sink; float dt; float dry; float seed; float pad; vec3 lg; };
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
// flow direction in texels (x right, y down) for a body tile, from gravity in the eraser's own axes
vec2 dirAt(vec2 p) {
    if (mode == 0) {
        vec2 mm = p * vec2(96.0, 88.0);
        if (mm.y > 70.0) return vec2(lg.x, lg.z);
        float s = mm.x - 2.0;
        if (s < 30.0) return vec2(lg.x, -lg.y);
        if (s < 46.0) return vec2(-lg.z, -lg.y);
        if (s < 76.0) return vec2(-lg.x, -lg.y);
        return vec2(lg.z, -lg.y);
    }
    vec2 d = g;
    if (sink.x > -1.0) { vec2 q = sink - p; d += q * 1.6 * smoothstep(0.02, 0.10, length(q)); }
    // the floor is never quite flat: what runs over it wanders
    vec2 k = p * vec2(rect.z / rect.w, 1.0) * 19.0 + seed * 7.0;
    float a = (vnoise(k) - 0.5) * 3.4 + (vnoise(k * 3.3 + 11.0) - 0.5) * 2.2;
    float c = cos(a), n = sin(a);
    return vec2(c * d.x - n * d.y, n * d.x + c * d.y);
}
vec4 at(vec2 p) {
    if (mode == 0 && p.y < 70.0 / 88.0) { if (p.x < 2.0 / 96.0) p.x += 92.0 / 96.0; else if (p.x > 94.0 / 96.0) p.x -= 92.0 / 96.0; }     // once round the body
    return texCL(src, rect.xy + clamp(p, 0.5 / (rect.zw * vec2(textureSize(sampler2D(T2[nonuniformEXT(src)], SM[0]), 0))), vec2(1.0)) * rect.zw, 0.0); }
float hold(vec2 p, vec4 c) {
    // how much a spot retains before liquid lets go: patchy, less where already wet
    float n = vnoise(p * (mode == 0 ? vec2(48.0, 44.0) : rect.zw * vec2(textureSize(sampler2D(T2[nonuniformEXT(src)], SM[0]), 0)) * 0.22) + seed * 17.0);
    float w = sat((c.r + c.g) * 26.0);
    return mix(0.105, 0.030, w) * (0.45 + 1.1 * n);
}
// Thickness leaving a cell per step. A film of thickness h slides down a slope with rho g h^2 / (3 mu) sin(a) on the average:
// 770 h^2 mm/s for blood, h in mm, four times that for water. `pad` is the size of a cell in mm.
float leave(vec2 p, vec4 c, float slope) {
    float h = c.r + c.g;
    float m = max(h - hold(p, c), 0.0);
    float k = mix(3270.0, 770.0, c.r / max(h, 1e-4));
    return min(m * min(k * h * h * slope * dt / pad, 1.0), h * 0.46);
}
void main() {
    vec2 tx = 1.0 / (rect.zw * vec2(textureSize(sampler2D(T2[nonuniformEXT(src)], SM[0]), 0)));
    vec4 c = at(uv);
    vec2 d = dirAt(uv);
    float h = c.r + c.g;
    vec4 L = at(uv - vec2(tx.x, 0)), R = at(uv + vec2(tx.x, 0)), U = at(uv - vec2(0, tx.y)), D = at(uv + vec2(0, tx.y));
    vec2 ad = abs(d);
    float out_ = 0.0;
    vec2 in_ = vec2(0);
    if (h + L.r + L.g + R.r + R.g + U.r + U.g + D.r + D.g > 1e-5) {
        out_ = leave(uv, c, ad.x + ad.y);
        vec2 dl = dirAt(uv - vec2(tx.x, 0)), dr = dirAt(uv + vec2(tx.x, 0)), du = dirAt(uv - vec2(0, tx.y)), dd = dirAt(uv + vec2(0, tx.y));
        #define TAKE(N, dn, comp, pos) { float s = abs(dn.x) + abs(dn.y); float q = leave(pos, N, s) * max(comp, 0.0) / max(s, 1e-4); float t = max(N.r + N.g, 1e-5); in_ += N.rg / t * q; }
        TAKE(L, dl, dl.x, uv - vec2(tx.x, 0))
        TAKE(R, dr, -dr.x, uv + vec2(tx.x, 0))
        TAKE(U, du, du.y, uv - vec2(0, tx.y))
        TAKE(D, dd, -dd.y, uv + vec2(0, tx.y))
    }
    if (mode == 0) {
        float y = uv.y * 88.0;
        if (y > 70.0 && y < 71.0) { o = vec4(0); return; }                    // between the sides and the top there is nothing
        if (y <= 70.0 && y > 69.4 && d.y > 0.0) out_ *= 0.15;                 // it gathers along the lower edge
    }
    vec2 w = c.rg - (h > 1e-5 ? c.rg / h * out_ : vec2(0)) + in_;
    // surface tension and spreading: thick spots push outward, films keep their edges
    float av = 0.25 * (L.r + L.g + R.r + R.g + U.r + U.g + D.r + D.g);
    float hn = w.r + w.g;
    if (mode == 0) w = mix(w, 0.25 * (L.rg + R.rg + U.rg + D.rg), 0.05 * smoothstep(0.05, 0.22, max(hn, av)));
    else {
        // On level ground its own weight drives a pool outward for as long as more is added: from the higher cell to the lower
        // one, the faster the deeper it is there. What leaves here arrives there, so nothing is lost.
        // The rim holds a puddle of a tenth of a millimetre where it is; above that it creeps with rho g h^3 / (3 mu).
        #define PUSH(N) { float b = N.r + N.g, e = max(0.5 * (h + b) - 0.09, 0.0), m = min(mix(3270.0, 770.0, (c.r + N.r) / max(h + b, 1e-4)) * e * e * e * dt / (pad * pad), 0.19), q = m * (b - h); w += q > 0.0 ? N.rg * (q / max(b, 1e-5)) : c.rg * (q / max(h, 1e-5)); }
        PUSH(L) PUSH(R) PUSH(U) PUSH(D)
        w = max(w, vec2(0.0));
        hn = w.r + w.g;
    }
    // blood dries from the rim inward, water just goes
    float rim = smoothstep(0.0, 0.05, abs(hn - av)) * 1.8 + 1.0;
    float dq = min(w.r, dry * dt * rim * (0.0016 + 0.010 * w.r));
    w.r -= dq;
    c.b = min(c.b + dq * 11.0, 1.35);
    w.g = max(w.g - dry * dt * (0.0035 + 0.02 * w.g), 0.0);
    // fresh liquid softens what had dried
    float re = min(c.b, w.g * dt * 0.10);
    c.b -= re; w.r += re * 0.05;
    o = vec4(max(w, vec2(0.0)), c.b, c.a);
    if (o.r + o.g < 0.0004) o.rg = vec2(0);
}
