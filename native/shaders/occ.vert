#version 460
#include "common.glsl"
layout(buffer_reference, scalar) readonly buffer BoxRef { Box b[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; BoxRef B; uint depthTex; uint normTex; };
layout(location = 0) flat out uint oI;
void main() {
    Box b = B.b[gl_InstanceIndex];
    // radius of influence grows with height above whatever is below
    float r = length(vec3(b.hx, b.hy, b.hz)) * 2.1 + 0.03 + b.pad;
    vec4 c = F.vp * vec4(b.c - vec3(0, b.pad * 0.6, 0), 1.0);
    vec2 q = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1) * 2.0 - 1.0;
    float w = max(c.w - r * 0.7, 0.03);
    oI = gl_InstanceIndex;
    gl_Position = c.w < 0.02 ? vec4(2, 2, 2, 1) : vec4(c.xy / c.w + q * r * vec2(1.0, F.aspect) / (F.tanX * w), 0.0, 1.0);
}
