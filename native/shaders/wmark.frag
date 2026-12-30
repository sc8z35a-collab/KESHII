#version 460
#include "common.glsl"
#include "world.glsl"
// Marks: streaks, footprints, cracks. They darken what is already there.
layout(push_constant, scalar) uniform PC { FrameRef F; WVRef V; WMRef M; WSRef S; };
layout(location = 0) in vec3 P;
layout(location = 2) in vec2 uv;
layout(location = 4) flat in uint mi;
layout(location = 0) out vec4 o;
void main() {
    WM m = M.m[mi];
    vec3 c = m.tint;
    if (m.texA >= 0) c *= texR(uint(m.texA), uv).rgb;
    o = vec4(mix(c, vec3(1.0), 1.0 - exp(-F.haze.a * length(P - F.cam))), 1.0);
}
