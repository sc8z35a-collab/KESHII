#version 460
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
float faceH(Eraser e, vec3 p) {
    if (e.faceRect.z == 0.0) return 0.0;
    vec2 uv = vec2((p.x + 15.0) / 30.0, (70.0 - p.y) / 28.0);
    if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) return 0.0;
    float edge = min(min(uv.x, 1.0 - uv.x) * 30.0, (1.0 - uv.y) * 28.0);
    // relief only; openings stay in the shading so the silhouette does not tear
    return max(texCL(F.faceB, e.faceRect.xy + clamp(uv, 0.004, 0.996) * e.faceRect.zw, 0.0).r, -0.45) * smoothstep(0.0, 2.0, edge);
}
void main() {
    V v = M.v[gl_VertexIndex];
    Eraser e = E.e[first + gl_InstanceIndex];
    vec3 p = v.p;
    if (v.n.z > 0.5) p.z += faceH(e, p);
    // tangent frame by differences through the whole deformation
    vec3 up = abs(v.n.y) > 0.9 ? vec3(0, 0, 1) : vec3(0, 1, 0);
    vec3 tx = normalize(cross(up, v.n)), ty = cross(v.n, tx);
    const float EPS = 0.35;
    vec3 a = body(e, p), b = body(e, p + tx * EPS), c = body(e, p + ty * EPS);
    vec3 nq = cross(b - a, c - a);
    nq = dot(nq, nq) > 1e-10 ? normalize(nq) : v.n;
    vec3 w = toWorld(e, a);
    oP = w;
    oN = normalize(dirWorld(e, nq));
    oX = dirWorld(e, normalize(pose(e, p + vec3(1, 0, 0)) - pose(e, p)));
    oY = dirWorld(e, normalize(pose(e, p + vec3(0, 1, 0)) - pose(e, p)));
    oRest = v.p;
    oCarved = carve(e, p);
    oRestN = v.n;
    vertexLight(F, w, oKey, oFill, oFillC);
    oI = first + gl_InstanceIndex;
    gl_Position = F.vp * vec4(w, 1.0);
}
