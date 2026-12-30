#version 460
#include "common.glsl"
struct S { vec4 rect; vec4 ax; vec4 amt; vec2 at; int kind; float seed; };      // rect: tile in the atlas; at, ax: centre and half axes of the mark in the tile
layout(buffer_reference, scalar) readonly buffer SRef { S s[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; SRef A; };
layout(location = 0) out vec2 oL;
layout(location = 1) flat out uint oI;
layout(location = 2) out vec2 oT;
void main() {
    S s = A.s[gl_InstanceIndex];
    vec2 c = (vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1) * 2.0 - 1.0) * 1.6, t = s.at + s.ax.xy * c.x + s.ax.zw * c.y;
    oL = c;
    oT = t;
    oI = gl_InstanceIndex;
    gl_Position = vec4((s.rect.xy + t * s.rect.zw) * 2.0 - 1.0, 0.0, 1.0);
}
