#version 460
#include "common.glsl"
#include "world.glsl"
// Marks: streaks, footprints, cracks. They darken what is already there.
layout(location = 0) in vec3 P;
layout(location = 2) in vec2 uv;
layout(location = 4) flat in uint mi;
layout(location = 0) out vec4 o;
#define m M.m[mi]
void main() {
    vec3 c = m.tint;
    if (m.texA != NOTEX) c *= texR(m.texA, uv).rgb;
    o = vec4(mix(c, vec3(1.0), 1.0 - exp(-F.haze.a * length(P - F.cam))), 1.0);
}
