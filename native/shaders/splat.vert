#version 460
#include "common.glsl"
struct S { vec4 rect; vec4 q; vec4 amt; float rot; int kind; float seed; float asp; };   // rect: tile in atlas, q: centre and half size in the tile
layout(buffer_reference, scalar) readonly buffer SRef { S s[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; SRef A; };
layout(location = 0) out vec2 oL;
layout(location = 1) flat out uint oI;
layout(location = 2) out vec2 oT;
void main() {
    S s = A.s[gl_InstanceIndex];
    vec2 c = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1) * 2.0 - 1.0;
    float cs = cos(s.rot), sn = sin(s.rot);
    vec2 h = c * s.q.zw * 1.6;                       // asp: tile width / height in millimetres
    vec2 l = vec2(cs * h.x - sn * h.y, sn * h.x + cs * h.y);
    vec2 t = s.q.xy + vec2(l.x, l.y * s.asp);
    oL = c * 1.6;
    oT = t;
    oI = gl_InstanceIndex;
    gl_Position = vec4((s.rect.xy + t * s.rect.zw) * 2.0 - 1.0, 0.0, 1.0);
}
