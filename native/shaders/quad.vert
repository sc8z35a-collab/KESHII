#version 460
#include "common.glsl"
// A tile inside a render target: rect = offset, size in 0..1.
layout(push_constant, scalar) uniform PC { FrameRef F; uvec2 pad; vec4 rect; };
layout(location = 0) out vec2 uv;
void main() {
    vec2 c = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    uv = c;
    gl_Position = vec4((rect.xy + c * rect.zw) * 2.0 - 1.0, 0.0, 1.0);
}
