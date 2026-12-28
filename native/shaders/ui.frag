#version 460
#include "common.glsl"
struct Q { vec4 rect; vec4 uv; vec4 col; vec4 par; uint tex; uint mode; float rot; float pad; };
layout(buffer_reference, scalar) readonly buffer QRef { Q q[]; };
layout(push_constant, scalar) uniform PC { QRef U; vec2 size; vec4 rot; };
layout(location = 0) in vec2 uv;
layout(location = 1) in vec2 L;
layout(location = 2) flat in uint I;
layout(location = 0) out vec4 o;
// mode 0: distance-field glyph or icon, 1: rounded rectangle (par: radius, border), 2: ring gauge (par: value, thickness),
// 3: picture, 4: soft shadow
void main() {
    Q q = U.q[I];
    if (q.mode == 0u) {
        float d = texC(q.tex, uv).r - 0.5;
        float w = max(fwidth(d), 1e-4) * 0.75;
        float a = smoothstep(-w, w, d + q.par.y);
        float g = smoothstep(-0.42, 0.05, d) * q.par.x;          // dark halo keeps symbols readable on any background
        o = vec4(mix(vec3(0), q.col.rgb, a), max(a, g * 0.6) * q.col.a);
    } else if (q.mode == 1u) {
        vec2 h = q.rect.zw * 0.5, k = abs(L) - h + q.par.x;
        float d = length(max(k, 0.0)) + min(max(k.x, k.y), 0.0) - q.par.x;
        float a = smoothstep(0.8, -0.8, d);
        if (q.par.y > 0.0) a *= smoothstep(-q.par.y - 0.8, -q.par.y + 0.8, d);
        o = vec4(q.col.rgb, q.col.a * a);
    } else if (q.mode == 2u) {
        float R = q.rect.z * 0.5 - 1.5, r = length(L);
        float d = abs(r - R + q.par.y * 0.5) - q.par.y * 0.5;
        float a = smoothstep(0.8, -0.8, d);
        float an = atan(L.x, -L.y) / (2.0 * PI);
        an = an < 0.0 ? an + 1.0 : an;
        float on = 1.0 - smoothstep(q.par.x - 0.004, q.par.x + 0.004, an);
        o = vec4(mix(vec3(0.0), q.col.rgb, on), a * mix(0.38, q.col.a, on));
    } else if (q.mode == 3u) {
        vec4 t = texC(q.tex, uv);
        vec2 h = q.rect.zw * 0.5, k = abs(L) - h + q.par.x;
        float d = length(max(k, 0.0)) + min(max(k.x, k.y), 0.0) - q.par.x;
        o = vec4(t.rgb * q.col.rgb, t.a * q.col.a * smoothstep(0.8, -0.8, d));
    } else {
        vec2 h = q.rect.zw * 0.5 - q.par.x, k = abs(L) - h;
        float d = length(max(k, 0.0)) + min(max(k.x, k.y), 0.0);
        o = vec4(q.col.rgb, q.col.a * sq(1.0 - sat(d / q.par.x)));
    }
}
