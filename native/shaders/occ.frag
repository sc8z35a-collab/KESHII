#version 460
#include "common.glsl"
layout(buffer_reference, scalar) readonly buffer BoxRef { Box b[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; BoxRef B; uint depthTex; uint normTex; };
layout(location = 0) flat in uint I;
layout(location = 0) out vec4 o;
void main() {
    ivec2 px = ivec2(gl_FragCoord.xy);
    float d = fetch(depthTex, px).r;
    if (d <= 0.0) discard;
    vec2 uv = gl_FragCoord.xy / vec2(textureSize(sampler2D(T2[nonuniformEXT(depthTex)], SM[2]), 0));
    vec3 p = worldFromDepth(F, uv, d), n = normalize(fetch(normTex, px).rgb * 2.0 - 1.0);
    Box b = B.b[I];
    vec3 kf = vec3(0);
    for (int i = 0; i < F.nRect; i++) if (F.rect[i].key > 0.5) kf += rectF(F.rect[i], p) * lum(F.rect[i].rad);
    float s = dot(kf, kf) > 1e-9 ? boxShadow(p + n * 0.0004, normalize(kf), b, max(F.keySoft, 0.12)) : 1.0;
    float a = 1.0 - boxOcc(p, n, b), u = F.sunOn > 0.5 && dot(n, F.sunDir) > 0.0 ? boxShadow(p + n * 0.0004, F.sunDir, b, 0.012) : 1.0;
    o = vec4(s, a, u, 1.0);
}
