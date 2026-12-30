#version 460
#include "common.glsl"
#include "world.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; WVRef V; WMRef M; WSRef S; mat4 L; uint sun; };
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec2 oUv;
layout(location = 3) out vec2 oLm;
layout(location = 4) flat out uint oM;
layout(location = 5) flat out uint oC;
void main() {
    WV v = V.v[gl_VertexIndex];
    WC c = S.C.c[gl_InstanceIndex];
    vec3 p = v.p, n = octW(v.n);
    if (c.part != 0u) {
        WT t = S.T.t[c.part];
        p = vec3(dot(t.r0, vec4(p, 1.0)), dot(t.r1, vec4(p, 1.0)), dot(t.r2, vec4(p, 1.0)));
        n = vec3(dot(t.r0.xyz, n), dot(t.r1.xyz, n), dot(t.r2.xyz, n));
    }
    oP = p - S.shift;
    oN = n;
    oUv = v.uv;
    oLm = v.lm == 0xffffffffu ? vec2(-1.0) : unpackUnorm2x16(v.lm);
    oM = v.m;
    oC = gl_InstanceIndex;
    gl_Position = (sun != 0u ? L : F.vp) * vec4(oP, 1.0);
}
