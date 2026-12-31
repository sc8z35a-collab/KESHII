#version 460
#include "common.glsl"
// How much of the surroundings stands close around a place: folds, corners, whatever rests on something. Taken from the depth of the finished picture,
// so that everything counts, erasers, dust and chairs alike. mode 0: look around in half the size; 1, 2: smooth along the surface, across and down.
layout(push_constant, scalar) uniform PC { FrameRef F; uint src; uint depthTex; int mode; };
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
float dep(vec2 p) { return texCL(depthTex, p, 0.0).r; }
float hides(vec2 q, vec3 p, vec3 n, float R, float z) {
    vec3 v = worldFromDepth(F, q, max(dep(q), 1e-6)) - F.cam - p;
    float vv = dot(v, v);
    return max(dot(v, n) - 0.012 * R - 0.0006 * z, 0.0) / sqrt(vv + 1e-9) * max(1.0 - vv / (R * R), 0.0);
}
void main() {
    float d = dep(uv);
    vec3 p = worldFromDepth(F, uv, max(d, 1e-6)) - F.cam;
    float z = dot(p, F.camF);
    if (mode > 0) {
        vec2 s = mode == 1 ? vec2(2.0 * F.res.z, 0.0) : vec2(0.0, 2.0 * F.res.w);
        float a = 0.0, w = 0.0;
        for (int i = -3; i < 4; i++) {
            float at = float(i);
            vec2 q = uv + s * at;
            float e = dot(worldFromDepth(F, q, max(dep(q), 1e-6)) - F.cam, F.camF);
            float k = exp(-at * at * 0.18) * max(1.0 - abs(e - z) / (0.04 * z + 0.002), 0.0);
            a += texCL(src, q, 0.0).r * k;
            w += k;
        }
        o = vec4(w > 0.01 ? a / w : 1.0);
        return;
    }
    if (d <= 1e-6) { o = vec4(1.0); return; }
    // the surface itself, from the nearer of the two neighbours on either side
    vec2 t = 2.0 * F.res.zw;
    vec3 r = worldFromDepth(F, uv + vec2(t.x, 0.0), max(dep(uv + vec2(t.x, 0.0)), 1e-6)) - F.cam - p, l = p - (worldFromDepth(F, uv - vec2(t.x, 0.0), max(dep(uv - vec2(t.x, 0.0)), 1e-6)) - F.cam);
    vec3 u = worldFromDepth(F, uv + vec2(0.0, t.y), max(dep(uv + vec2(0.0, t.y)), 1e-6)) - F.cam - p, b = p - (worldFromDepth(F, uv - vec2(0.0, t.y), max(dep(uv - vec2(0.0, t.y)), 1e-6)) - F.cam);
    vec3 n = normalize(cross(dot(r, r) < dot(l, l) ? r : l, dot(u, u) < dot(b, b) ? u : b));
    if (dot(n, p) > 0.0) n = -n;
    // Two reaches: a hand's breadth of the erasers, and a step of ours. Whatever is farther off belongs to the baked light.
    float spin = fract(52.9829189 * fract(dot(floor(gl_FragCoord.xy), vec2(0.06711056, 0.00583715)))) * 6.2831853;
    float near = 0.0, wide = 0.0, R0 = 0.022 + 0.004 * z, R1 = 0.10 + 0.05 * z;
    for (int i = 0; i < 8; i++) {
        float k = (float(i) + 0.5) / 8.0, a = spin + float(i) * 2.3999632;
        vec2 way = vec2(sin(a + 1.5707963), sin(a) * F.aspect) * (k / (2.0 * F.tanX * z));
        near += hides(uv + way * R0, p, n, R0, z);
        wide += hides(uv - way * R1, p, n, R1, z);
    }
    float shade = max(1.0 - near * 0.42, 0.0) * max(1.0 - wide * 0.30, 0.0);
    o = vec4(shade);
}
