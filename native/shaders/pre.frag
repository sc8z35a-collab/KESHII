#version 460
#include "common.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; };
layout(location = 0) in vec3 P;
layout(location = 0) out vec4 o;
void main() {
    vec3 n = normalize(cross(dFdx(P), dFdy(P)));
    if (dot(n, F.cam - P) < 0.0) n = -n;
    o = vec4(n * 0.5 + 0.5, 1.0);
}
