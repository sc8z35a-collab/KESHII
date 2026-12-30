#version 460
#include "common.glsl"
#include "shade.glsl"
// The sky behind everything: two photographed skies that pass into each other, layers of clouds, the sun's disc.
layout(push_constant, scalar) uniform PC { FrameRef F; };
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
vec3 round_(uint t, vec3 d) {
    vec2 q = vec2(atan(d.x, -d.z) / (2.0 * PI) + 0.5, 0.5 - asin(clamp(d.y, -1.0, 1.0)) / PI);
    vec2 gx = dFdx(q), gy = dFdy(q);
    gx.x -= round(gx.x); gy.x -= round(gy.x);
    return textureGrad(sampler2D(T2[nonuniformEXT(t)], SM[1]), q, gx, gy).rgb;
}
void main() {
    vec2 p = uv * 2.0 - 1.0;
    vec3 d = normalize(F.camF + F.camR * (p.x * F.tanX) - F.camU * (p.y * F.tanX / F.aspect));
    vec3 up = d.y < 0.004 ? normalize(vec3(d.x, 0.004, d.z)) : d;
    vec3 c = round_(F.skyTex.x, up) * F.skyA.rgb;
    if (F.skyMix > 0.001) c = mix(c, round_(F.skyTex.y, up) * F.skyB.rgb, F.skyMix);
    // clouds lie on a sheet high above; toward the horizon they crowd together and pale
    if (F.cloud.w > 0.001) {
        vec2 q = d.xz / max(d.y + 0.10, 0.02) * 0.42;
        vec3 k = texR(F.skyTex.z, q * 0.61 + F.cloud.xy).rgb;
        float m = smoothstep(0.06, 0.42, lum(k) - k.b * 0.42 + 0.10) * F.cloud.w * smoothstep(0.0, 0.10, d.y);
        c = mix(c, k * F.cloud2.rgb, m);
    }
    float s = dot(d, F.sunDir);
    if (F.sunOn > 0.5) c += F.sunCol * (smoothstep(0.99994, 0.99998, s) * 400.0 + pow(max(s, 0.0), 900.0) * 0.8 + pow(max(s, 0.0), 40.0) * 0.05) * (1.0 - 0.8 * F.cloud.w);
    c = mix(c, F.haze.rgb, exp(-max(d.y, 0.0) * 26.0) * sat(F.haze.a * 900.0));
    o = vec4(pack(c, F.exposure), 1.0);
}
