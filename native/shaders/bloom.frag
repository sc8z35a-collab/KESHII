#version 460
#include "common.glsl"
#include "shade.glsl"
// Only what really shines spreads (lamps, flames, the image of the sun): a lit surface, an eraser above all, gets none of it.
// mode 0: first downsample from the packed scene, 1: downsample, 2: tent upsample (additive)
layout(push_constant, scalar) uniform PC { FrameRef F; uint src; int mode; vec2 texel; };
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
vec3 S(vec2 d) { vec3 c = texCL(src, uv + d * texel, 0.0).rgb; return mode == 0 ? min(unpack(c), vec3(24.0)) : c; }
void main() {
    vec3 c;
    if (mode < 2) {
        c = S(vec2(0)) * 4.0 + S(vec2(-1, -1)) + S(vec2(1, -1)) + S(vec2(-1, 1)) + S(vec2(1, 1));
        c /= 8.0;
        if (mode == 0) c *= smoothstep(6.0, 14.0, max(c.r, max(c.g, c.b)));
    } else {
        c = S(vec2(-2, 0)) + S(vec2(2, 0)) + S(vec2(0, -2)) + S(vec2(0, 2)) + 2.0 * (S(vec2(-1, -1)) + S(vec2(1, -1)) + S(vec2(-1, 1)) + S(vec2(1, 1)));
        c /= 12.0;
    }
    o = vec4(c, 1.0);
}
