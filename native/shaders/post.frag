#version 460
#include "common.glsl"
#include "shade.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; uint src; uint bloom; uint dof; uint pad; vec4 fade; float bloomAmt; float useDof; vec2 pad2; vec4 rot; };
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
vec3 agx(vec3 v) {
    const mat3 M = mat3(0.842479062253094, 0.0423282422610123, 0.0423756549057051, 0.0784335999999992, 0.878468636469772, 0.0784336, 0.0792237451477643, 0.0791661274605434, 0.879142973793104);
    const mat3 I = mat3(1.19687900512017, -0.0528968517574562, -0.0529716355144438, -0.0980208811401368, 1.15190312990417, -0.0980434501171241, -0.0990297440797205, -0.0989611768448433, 1.15107367264116);
    v = M * max(v, vec3(1e-10));
    v = clamp((log2(v) + 12.47393) / 16.5, 0.0, 1.0);
    vec3 x2 = v * v, x4 = x2 * x2;
    v = 15.5 * x4 * x2 - 40.14 * x4 * v + 31.96 * x4 - 6.868 * x2 * v + 0.4298 * x2 + 0.1191 * v - 0.00232;
    return sat(I * v);
}
vec3 scene(vec2 p) { return texCL(src, p, 0.0).rgb; }
void main() {
    vec2 c = uv - 0.5;
    float r2 = dot(c * vec2(1.0, 0.62), c * vec2(1.0, 0.62));
    // slight lateral colour error toward the corners, stronger when frightened
    vec2 ca = c * r2 * (0.0035 + 0.010 * F.fear);
    vec3 e = vec3(scene(uv + ca).r, scene(uv).g, scene(uv - ca).b);
    // contrast-adaptive sharpening, on packed values so it cannot ring on highlights
    vec2 t = F.res.zw;
    vec3 a = scene(uv + vec2(t.x, 0)), b = scene(uv - vec2(t.x, 0)), d = scene(uv + vec2(0, t.y)), f = scene(uv - vec2(0, t.y));
    vec3 mn = min(e, min(min(a, b), min(d, f))), mx = max(e, max(max(a, b), max(d, f)));
    vec3 w = -0.13 * sqrt(sat(min(mn, 1.0 - mx) / max(mx, vec3(1e-3))));
    e = sat((e + (a + b + d + f) * w) / (1.0 + 4.0 * w));
    vec3 h = unpack(min(e, vec3(0.998)));
    if (useDof > 0.5) {
        vec4 q = 0.25 * (texC(dof, uv + t * vec2(2, 2)) + texC(dof, uv + t * vec2(-2, 2)) + texC(dof, uv + t * vec2(-2, -2)) + texC(dof, uv + t * vec2(2, -2)));
        h = mix(h, q.rgb, q.a);
    }
    h = mix(h, texC(bloom, uv).rgb, bloomAmt);
    h *= mix(1.0, smoothstep(0.42, 0.06, r2), F.focus.z);
    h = mix(h, fade.rgb, fade.a);
    vec3 s = agx(h);
    s = pow(s, vec3(1.16));
    s = sat(mix(vec3(lum(s)), s, 1.14));
    float g = hash12(gl_FragCoord.xy + fract(F.time * 7.13) * 311.0) + hash12(gl_FragCoord.yx + fract(F.time * 3.7) * 173.0) - 1.0;
    s += g * F.focus.w * (0.35 + 0.65 * (1.0 - lum(s)));
    o = vec4(s, 1.0);
}
