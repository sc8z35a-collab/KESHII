#version 460
#include "common.glsl"
#include "world.glsl"
// Leaves, fences and nets let the sun through where they have holes.
layout(location = 2) in vec2 uv;
layout(location = 4) flat in uint mi;
void main() {
    uint t = M.m[mi].texA;
    if (t != NOTEX) if (texR(t, uv).a < 0.42) discard;
}
