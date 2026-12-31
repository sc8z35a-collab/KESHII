#version 460
#include "common.glsl"
#include "world.glsl"
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec2 oUv;
layout(location = 3) out vec2 oLm;
layout(location = 4) flat out uint oM;
layout(location = 5) flat out uint oC;
void main() {
    vec3 p = V.v[gl_VertexIndex].p, n = octW(V.v[gl_VertexIndex].n);
#ifndef BARE
    int k = int(C.c[gl_InstanceIndex].part);
    if (k > 0) {
        vec4 a = T.t[k].r0, b = T.t[k].r1, c = T.t[k].r2;
        p = vec3(dot(a.xyz, p) + a.w, dot(b.xyz, p) + b.w, dot(c.xyz, p) + c.w);
        n = vec3(dot(a.xyz, n), dot(b.xyz, n), dot(c.xyz, n));
    }
#endif
    oP = p - S.shift;
    oN = n;
    oUv = vec2(V.v[gl_VertexIndex].s, V.v[gl_VertexIndex].t);
    uint l = V.v[gl_VertexIndex].lm;                   // no place on the light map: beyond its edge
    oLm = l == NOTEX ? vec2(-1.0) : vec2(float(l & 0xffffu), float(l >> 16)) / 65535.0;
    oM = V.v[gl_VertexIndex].m;
    oC = uint(gl_InstanceIndex);
    gl_Position = L.m * vec4(oP, 1.0);
}
