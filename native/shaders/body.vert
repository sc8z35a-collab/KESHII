#version 460
#define VERT
#include "common.glsl"
#include "eraser.glsl"
#include "shade.glsl"
struct V { vec3 p; float part; vec3 n; float pad; };
layout(buffer_reference, scalar) readonly buffer VRef { V v[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; EraserRef E; VRef M; BoxRef B; uint first; };
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec3 oX;
layout(location = 3) out vec3 oY;
layout(location = 4) out vec3 oRest;
layout(location = 5) out vec3 oCarved;
layout(location = 6) out vec3 oKey;
layout(location = 7) out vec3 oFill;
layout(location = 8) out vec3 oFillC;
layout(location = 9) flat out vec3 oRestN;
layout(location = 10) flat out uint oI;
layout(location = 11) out vec2 oBruise;       // blue and red; yellow
invariant gl_Position;                    // skin and wounds are drawn one over the other
float faceH(vec4 rect, vec3 p) {
    if (rect.z == 0.0) return 0.0;
    vec2 uv = vec2((p.x + 15.0) / 30.0, (70.0 - p.y) / 28.0);
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) return 0.0;
    float edge = min(min(uv.x, 1.0 - uv.x) * 30.0, (1.0 - uv.y) * 28.0);
    // Relief only, and the large forms alone: the steep rims of lids and lips stay in the shading, or the coarser mesh tears along them.
    float h = 0.0;
    [[dont_unroll]] for (int i = 0; i < 5; i++) {
        vec2 o = i == 4 ? vec2(0.0) : vec2(i & 1, i >> 1) * 2.0 - 1.0;
        h += clamp(texCL(F.faceB, rect.xy + clamp(uv + o * vec2(0.030, 0.032), 0.004, 0.996) * rect.zw, 0.0).r, -0.35, 2.4);
    }
    return h * 0.2 * smoothstep(0.0, 2.0, edge);
}
void main() {
    uint k = first + gl_InstanceIndex;
    vec3 p = M.v[gl_VertexIndex].p, rn = M.v[gl_VertexIndex].n;
    oRest = p;
    oRestN = rn;
    oI = k;
    if (rn.z > 0.5) p.z += faceH(E.e[k].faceRect, p);
    // tangent frame by differences through the whole deformation; one loop keeps the program short
    vec3 up = abs(rn.y) > 0.9 ? vec3(0, 0, 1) : vec3(0, 1, 0);
    vec3 tx = normalize(cross(up, rn)), ty = cross(rn, tx);
    const float EPS = 0.35;
    bool wounded = (E.e[k].flags & WOUNDED) != 0u;
    vec3 a = vec3(0), b = vec3(0), c = vec3(0), base = vec3(0);
#ifdef LITE
    const int N = 3;
    oX = vec3(1, 0, 0), oY = vec3(0, 1, 0);
#else
    const int N = 6;
#endif
    [[dont_unroll]] for (int j = 0; j < N; j++) {
        vec3 q = p;
        if (j == 1) q += tx * EPS;
        else if (j == 2) q += ty * EPS;
        else if (j == 4) q.x += 1.0;
        else if (j == 5) q.y += 1.0;
        if (j < 3) {
            if (wounded) q = carve(E, k, q);
            if (j == 0) oCarved = q;
            q = mould(E, k, q);
        }
        q = pose(E, k, q);
        if (j == 0) a = q;
        else if (j == 1) b = q;
        else if (j == 2) c = q;
        else if (j == 3) base = q;
        else if (j == 4) oX = normalize(q - base);
        else oY = normalize(q - base);
    }
    oBruise = vec2(0);
    if ((E.e[k].flags & DENTED) != 0u)
        [[dont_unroll]] for (int i = 0; i < 6; i++) {
            vec4 g = E.e[k].dent[i];
            if (g.w <= 0.0) continue;
            float d = length(oRest - g.xyz) / g.w, h = sat(E.e[k].dentN[i].w * 0.42);
            oBruise += h * vec2(0.75 * exp(-sq((d - 0.75) / 0.30)) + 0.45 * (1.0 - smoothstep(0.0, 1.25, d)), 0.35 * smoothstep(1.7, 1.1, d) * smoothstep(0.8, 1.2, d));
        }
    vec3 n = cross(b - a, c - a);
    n = dot(n, n) > 1e-10 ? normalize(n) : rn;
    vec3 w = toWorld(E, k, a);
    oP = w;
    oN = normalize(dirWorld(E, k, n));
    oX = dirWorld(E, k, oX);
    oY = dirWorld(E, k, oY);
    vertexLight(F, w, oKey, oFill, oFillC);
    gl_Position = F.vp * vec4(w, 1.0);
}
