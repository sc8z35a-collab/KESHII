#version 460
#include "common.glsl"
struct P3 { vec3 p; };
layout(buffer_reference, scalar) readonly buffer PRef { P3 v[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; PRef M; };
layout(location = 0) out vec3 oP;
void main() {
    oP = M.v[gl_VertexIndex].p;
    gl_Position = F.vp * vec4(oP, 1.0);
}
