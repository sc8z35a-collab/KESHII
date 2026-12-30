#version 460
#include "common.glsl"
#include "world.glsl"
// Leaves, fences and nets let the sun through where they have holes.
layout(push_constant, scalar) uniform PC { FrameRef F; WVRef V; WMRef M; WSRef S; };
layout(location = 2) in vec2 uv;
layout(location = 4) flat in uint mi;
void main() {
    int t = M.m[mi].texA;
    if (t >= 0 && texR(uint(t), uv).a < 0.42) discard;
}
