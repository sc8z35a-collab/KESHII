#version 460
#include "common.glsl"
#include "world.glsl"
layout(location = 0) out vec3 oP;
layout(location = 1) out vec3 oN;
layout(location = 2) out vec2 oUv;
layout(location = 3) out vec2 oLm;
layout(location = 4) flat out uint oM;
layout(location = 5) flat out uint oC;
layout(location = 6) flat out vec3 oDye;                // five bits each, squared
void main() {
    vec3 p = V.v[gl_VertexIndex].p, n = octW(V.v[gl_VertexIndex].n);
#ifndef BARE
    uint part = C.c[gl_InstanceIndex].part;
    int k = int(part & 0xffffu);
    if (k > 0) {
        vec3 a = T.t[k].r0.xyz, b = T.t[k].r1.xyz, c = T.t[k].r2.xyz, d = vec3(T.t[k].r0.w, T.t[k].r1.w, T.t[k].r2.w);
        if (((part >> 16) & 1u) == 1u) {                        // a body: up to three bones carry this point, their numbers and shares stand where the light map would
            uint l = V.v[gl_VertexIndex].lm;
            int x = k + int(l & 63u), y = k + int((l >> 6) & 63u), z = k + int((l >> 12) & 63u);
            float wx = float((l >> 18) & 127u) / 127.0, wy = float(l >> 25) / 127.0, wz = 1.0 - wx - wy;
            a = T.t[x].r0.xyz * wx + T.t[y].r0.xyz * wy + T.t[z].r0.xyz * wz;
            b = T.t[x].r1.xyz * wx + T.t[y].r1.xyz * wy + T.t[z].r1.xyz * wz;
            c = T.t[x].r2.xyz * wx + T.t[y].r2.xyz * wy + T.t[z].r2.xyz * wz;
            d = vec3(T.t[x].r0.w, T.t[x].r1.w, T.t[x].r2.w) * wx + vec3(T.t[y].r0.w, T.t[y].r1.w, T.t[y].r2.w) * wy + vec3(T.t[z].r0.w, T.t[z].r1.w, T.t[z].r2.w) * wz;
        }
        p = vec3(dot(a, p), dot(b, p), dot(c, p)) + d;
        n = vec3(dot(a, n), dot(b, n), dot(c, n));
    }
#else
    if (((C.c[gl_InstanceIndex].part >> 16) & 1u) == 1u) p = vec3(0.0, -4000.0, 0.0);      // without its bones a body would lie about where the world begins: then rather not at all
#endif
    oP = p - S.shift;
    oN = n;
    oUv = vec2(V.v[gl_VertexIndex].s, V.v[gl_VertexIndex].t);
    uint l = V.v[gl_VertexIndex].lm;                   // no place on the light map: beyond its edge
    oLm = l == NOTEX || ((C.c[gl_InstanceIndex].part >> 16) & 1u) == 1u ? vec2(-1.0) : vec2(float(l & 0xffffu), float(l >> 16)) / 65535.0;
    oM = V.v[gl_VertexIndex].m;
    oC = uint(gl_InstanceIndex);
    uint q = C.c[gl_InstanceIndex].part >> 17;
    vec3 dye = vec3(float(q & 31u), float((q >> 5) & 31u), float((q >> 10) & 31u)) / 31.0;
    oDye = dye * dye;
    gl_Position = L.m * vec4(oP, 1.0);
}
