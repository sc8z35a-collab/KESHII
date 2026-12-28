#version 460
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
vec3 place(Eraser e, vec3 p) {
    float crush = e.sleeve.z;
    // creases: a few folded facets instead of smooth noise
    vec3 f = floor(p * vec3(0.10, 0.13, 0.0) + e.seed * 9.0);
    float a = hash13(f + 1.7) - 0.5, b = vnoise(p * 0.22 + e.seed * 31.0) - 0.5;
    vec3 q = p;
    q.xz *= 1.0 + e.sleeve.y * 0.045;
    q.z *= 1.0 - 0.62 * crush * (0.6 + 0.4 * sin(p.y * 0.12 + e.seed * 20.0));
    q.x *= 1.0 + 0.14 * crush;
    q += vec3(a * 1.6, 0.0, (a + b) * 3.2) * crush;
    float flare = e.sleeveB.w * smoothstep(30.0, 42.0, p.y);
    q.xz *= 1.0 + 0.10 * flare * (0.5 + 0.5 * sin(p.x * 0.6 + e.seed * 12.0));
    q.y += e.sleeve.x;
    return pose(e, q);
}
void main() {
    V v = M.v[gl_VertexIndex];
    Eraser e = E.e[first + gl_InstanceIndex];
    vec3 p = v.p;
    // torn upper edge
    if (e.sleeveB.w > 0.0 && p.y > 20.0) p.y -= e.sleeveB.w * 13.0 * max(0.0, vnoise(vec2(atan(p.x, p.z) * 3.1, e.seed * 40.0)) - 0.35) * smoothstep(20.0, 42.0, p.y);
    vec3 up = abs(v.n.y) > 0.9 ? vec3(0, 0, 1) : vec3(0, 1, 0);
    vec3 tx = normalize(cross(up, v.n)), ty = cross(v.n, tx);
    vec3 a = place(e, p), b = place(e, p + tx * 0.5), c = place(e, p + ty * 0.5);
    vec3 n = normalize(cross(b - a, c - a));
    vec3 w = toWorld(e, a);
    oP = w;
    oN = dirWorld(e, n);
    oRest = v.p;
    oRestN = v.n;
    oPart = v.part;
    oI = first + gl_InstanceIndex;
    vertexLight(F, w, oKey, oFill, oFillC);
    gl_Position = F.vp * vec4(w, 1.0);
}
