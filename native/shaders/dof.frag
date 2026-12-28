#version 460
#include "common.glsl"
#include "shade.glsl"
// Half-resolution gather. Alpha: how much of the blurred image to use.
layout(push_constant, scalar) uniform PC { FrameRef F; uint src; uint depth; vec2 texel; float maxR; };
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
float coc(vec2 p) {
    float d = texCL(depth, p, 0.0).r;
    float z = d > 0.0 ? 0.01 / d : 60.0;
    return clamp(F.focus.y * (1.0 / F.focus.x - 1.0 / z), -1.0, 1.0);     // <0 in front of the focus
}
void main() {
    float c0 = coc(uv);
    vec3 a = unpack(texCL(src, uv, 0.0).rgb);
    float w = 1.0;
    float amt = abs(c0);
    // a 4x4 ordered turn of the pattern: the average over each block removes it completely
    ivec2 q4 = ivec2(gl_FragCoord.xy) & 3;
    int by = ((q4.x ^ q4.y) & 1) * 8 + (q4.y & 1) * 4 + (((q4.x ^ q4.y) >> 1) & 1) * 2 + ((q4.y >> 1) & 1);
    float ang = 2.39996 * float(by) / 16.0;
    for (int i = 1; i < 26; i++) {
        float r = sqrt(float(i) / 25.0);
        float t = float(i) * 2.39996 + ang;
        vec2 d = vec2(cos(t), sin(t)) * r;
        vec2 p = uv + d * texel * maxR;
        float c = coc(p);
        // a sample contributes when its own disc (or ours, if behind) reaches this far
        float reach = c < 0.0 ? abs(c) : min(abs(c), max(abs(c0), 0.0));
        float k = smoothstep(r - 0.12, r + 0.05, reach);
        a += unpack(texCL(src, p, 0.0).rgb) * k;
        w += k;
        if (c < 0.0) amt = max(amt, k * abs(c));
    }
    o = vec4(a / w, smoothstep(0.03, 0.16, amt));
}
