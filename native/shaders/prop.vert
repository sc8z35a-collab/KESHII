#version 460
#define VERT
#include "common.glsl"
#include "prop.glsl"
#include "shade.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; PVRef M; PIRef A; BoxRef B; };
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec3 oL;
layout(location = 3) out vec3 oKey;
layout(location = 4) out vec3 oFill;
layout(location = 5) out vec3 oFillC;
layout(location = 6) flat out uint oI;
layout(location = 7) flat out uint oK;
layout(location = 8) out vec2 oUv;
layout(location = 9) out vec4 oC;      // vertex tint, occlusion
layout(location = 10) out vec3 oLN;
void main() {
    PV v = M.v[gl_VertexIndex];
    PropI q = A.i[gl_InstanceIndex];
    vec3 p = v.p, n = octN(v.n);
    if (q.kind == 1u) {
        float e = dot(p.xz, p.xz) / 0.0020;
        float fl = length(q.ext.xyz);
        p += q.ext.xyz * min(e, 1.6) * 0.55;
        p.y += fl * 0.35 * e * sin(p.x * 90.0 + F.time * 9.0) * cos(p.z * 80.0 - F.time * 7.0);
    } else if (q.kind == 2u && abs(q.ext.w) > 1e-6) {
        vec2 d = (p.xz - q.ext.xz) / 0.026;
        float g = exp(-dot(d, d) * 0.5);
        p.y += q.ext.w * g;
        n = normalize(n + vec3(d.x, 0, d.y) * g * q.ext.w / 0.026 * sign(n.y + 1e-3));
    } else if (q.kind == 3u) {
        float a = q.ext.x, c = cos(a), s = sin(a);
        p = vec3(p.x * c - p.y * s, p.x * s + p.y * c, p.z);
        n = vec3(n.x * c - n.y * s, n.x * s + n.y * c, n.z);
    } else if (q.kind == 4u) p.x *= q.par.z;
    vec3 c0 = vec3(q.r0.x, q.r1.x, q.r2.x), c1 = vec3(q.r0.y, q.r1.y, q.r2.y), c2 = vec3(q.r0.z, q.r1.z, q.r2.z);
    vec3 w = c0 * p.x + c1 * p.y + c2 * p.z + vec3(q.r0.w, q.r1.w, q.r2.w);
    oP = w;
    oN = cross(c1, c2) * n.x + cross(c2, c0) * n.y + cross(c0, c1) * n.z;
    if (dot(cross(c0, c1), c2) < 0.0) oN = -oN;
    oN = normalize(oN);
    oL = v.p;
    oLN = n;
    oI = gl_InstanceIndex;
    oK = v.k;
    oUv = v.uv;
    oC = vec4(unpackUnorm4x8(v.c).rgb, float((v.k >> 8) & 255u) / 255.0);
    vertexLight(F, w, oKey, oFill, oFillC);
    gl_Position = F.vp * vec4(w, 1.0);
}
