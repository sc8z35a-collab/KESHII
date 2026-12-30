#version 460
#include "common.glsl"
#include "shade.glsl"
#include "world.glsl"
// Window panes, shop fronts, lamp covers: what lies behind, tinted, and the surroundings on top.
layout(push_constant, scalar) uniform PC { FrameRef F; WVRef V; WMRef M; WSRef S; };
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 N;
layout(location = 2) in vec2 uv;
layout(location = 4) flat in uint mi;
layout(location = 5) flat in uint ci;
layout(location = 0) out vec4 o;
void main() {
    WM m = M.m[mi];
    WP pr = S.P.p[S.C.c[ci].probe];
    vec3 v = normalize(F.cam - P), n = normalize(N), w = P + S.shift;
    if (dot(n, v) < 0.0) n = -n;
    // float glass is never quite flat
    vec3 k = vec3(vnoise(w * 1.7), vnoise(w * 1.7 + 9.1), vnoise(w * 1.7 + 4.7)) - 0.5;
    n = normalize(n + k * 0.012);
    float nv = max(dot(n, v), 0.02);
    vec3 r = reflect(-v, n), q = r;
    bool in_ = pr.boxed != 0u && all(greaterThan(F.cam + S.shift, pr.lo - 0.3)) && all(lessThan(F.cam + S.shift, pr.hi + 0.3));
    if (in_) {
        vec3 i = 1.0 / (r + step(abs(r), vec3(1e-5)) * 1e-5), t = max((pr.lo - w) * i, (pr.hi - w) * i);
        float d = min(t.x, min(t.y, t.z));
        if (d > 0.0) q = w + r * d - pr.at;
    }
    vec3 f = fresnel(nv, vec3(0.045)) * 1.8;                      // both faces of the pane
    vec3 c = (textureLod(samplerCube(TC[nonuniformEXT(pr.cubeL)], SM[0]), q, 0.4).rgb * pr.colL + textureLod(samplerCube(TC[nonuniformEXT(pr.cubeS)], SM[0]), q, 0.4).rgb * pr.colS) * f;
    c += sunSpecular(F, n, v, 0.05, lum(F.sunCol)) * f * sunSeen(F, P, n);
    // dust shows where light falls on it
    float du = 0.012 + 0.035 * smoothstep(0.45, 0.8, fbm(w * 5.0));
    c += (pr.sh[0].rgb + F.sunCol * 0.25 * sunSeen(F, P, F.sunDir)) * du;
    float a = sat(1.0 - lum(m.tint) * (1.0 - lum(f)) + du);
    vec3 e = max(c * exp(-F.haze.a * length(P - F.cam)) * F.exposure, vec3(0));
    o = vec4(e / (1.0 + max(e.r, max(e.g, e.b))), a);
}
