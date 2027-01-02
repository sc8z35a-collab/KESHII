#version 460
#define VERT
#include "common.glsl"
#include "eraser.glsl"
#include "shade.glsl"
struct V { vec3 p; float part; vec3 n; float pad; };      // part: 0 outside, 1 inside, 2 rim
layout(buffer_reference, scalar) readonly buffer VRef { V v[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; EraserRef E; VRef M; BoxRef B; uint first; };
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec3 oRest;
layout(location = 3) out vec3 oKey;
layout(location = 4) out vec3 oFill;
layout(location = 5) out vec3 oFillC;
layout(location = 6) flat out uint oI;
layout(location = 7) out float oPart;
layout(location = 8) flat out vec3 oRestN;
vec3 place(uint k, vec3 p) {
    vec4 sl = E.e[k].sleeve;
    float crush = sl.z, seed = E.e[k].seed;
    // creases: a few folded facets instead of smooth noise
    vec3 f = floor(p * vec3(0.10, 0.13, 0.0) + seed * 9.0);
    float a = hash13(f + 1.7) - 0.5, b = vnoise(p * 0.22 + seed * 31.0) - 0.5;
    vec3 q = p;
    q.xz *= 1.0 + sl.y * 0.045;
    q.z *= 1.0 - 0.62 * crush * (0.6 + 0.4 * sin(p.y * 0.12 + seed * 20.0));
    q.x *= 1.0 + 0.14 * crush;
    q += vec3(a * 1.6, 0.0, (a + b) * 3.2) * crush;
    float flare = E.e[k].sleeveB.w * smoothstep(30.0, 42.0, p.y);
    q.xz *= 1.0 + 0.10 * flare * (0.5 + 0.5 * sin(p.x * 0.6 + seed * 12.0));
    q.y += sl.x;
    return pose(E, k, q);
}
void main() {
    uint k = first + gl_InstanceIndex;
    V v = M.v[gl_VertexIndex];
    vec3 p = v.p;
    bool strip = (E.e[k].flags & 32u) != 0u;
    if (strip) { vec4 d = E.e[k].def0; p.y = d.x + p.y / 42.0 * d.y + p.x * d.z + 0.35 * sin(p.x * 0.7 + p.z + d.x); }
    // torn upper edge
    float torn = E.e[k].sleeveB.w;
    if (!strip && torn > 0.0 && p.y > 20.0) p.y -= torn * 13.0 * max(0.0, vnoise(vec2(atan(p.x, p.z) * 3.1, E.e[k].seed * 40.0)) - 0.35) * smoothstep(20.0, 42.0, p.y);
    vec3 up = abs(v.n.y) > 0.9 ? vec3(0, 0, 1) : vec3(0, 1, 0);
    vec3 tx = normalize(cross(up, v.n)), ty = cross(v.n, tx);
    vec3 a = vec3(0), b = vec3(0), c = vec3(0);
    [[dont_unroll]] for (int j = 0; j < 3; j++) {
        vec3 q = p;
        if (j == 1) q += tx * 0.5;
        else if (j == 2) q += ty * 0.5;
        q = place(k, q);
        if (j == 0) a = q;
        else if (j == 1) b = q;
        else c = q;
    }
    vec3 n = normalize(cross(b - a, c - a));
    vec3 w = toWorld(E, k, a);
    oP = w;
    oN = dirWorld(E, k, n);
    oRest = strip ? p : v.p;
    oRestN = v.n;
    oPart = v.part;
    oI = k;
    vertexLight(F, w, oKey, oFill, oFillC);
    gl_Position = F.vp * vec4(w, 1.0);
}
