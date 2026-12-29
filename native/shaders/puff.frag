#version 460
#include "common.glsl"
#include "shade.glsl"
// Steam, gas, dust, smoke: a soft ball, denser in the middle, torn at the edges, lit through.
struct D { vec3 a; float ra; vec3 b; float rb; float kind; float seed; vec2 pad; };
layout(buffer_reference, scalar) readonly buffer DRef { D d[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; DRef A; };
layout(location = 0) in vec3 P;
layout(location = 1) flat in uint I;
layout(location = 2) flat in vec3 kF;
layout(location = 3) flat in vec3 fF;
layout(location = 4) flat in vec3 fC;
layout(location = 0) out vec4 o;
void main() {
    D d = A.d[I];
    vec3 rd = normalize(P - F.cam), m = d.a - F.cam;
    vec3 off = rd * dot(m, rd) - m;                               // from the centre to the nearest point of the ray
    float b = length(off) / d.ra;
    if (b > 1.0) discard;
    vec2 q = vec2(dot(off, F.camR), dot(off, F.camU)) / d.ra;
    float n = fbm(q * 1.6 + d.seed * 37.0 + vec2(0.0, -d.pad.y * 1.4)) * 0.7 + fbm(q * 4.1 - d.seed * 19.0) * 0.45;
    float th = (1.0 - b * b) * smoothstep(0.18, 0.78, n + 0.42 * (1.0 - b));
    vec3 tint = d.kind < 0.5 ? vec3(0.93, 0.95, 0.97) : d.kind < 1.5 ? vec3(0.62, 0.66, 0.22) : d.kind < 2.5 ? vec3(0.62, 0.57, 0.50) : d.kind < 3.5 ? vec3(0.55, 0.55, 0.57) : vec3(0.92, 0.94, 0.97);
    vec3 nrm = normalize(off / d.ra - rd * sqrt(max(1.0 - b * b, 0.0)));
    vec3 c = tint * (keyColor(F) * (0.35 * length(kF) + 0.65 * max(dot(kF, nrm), 0.0)) * 0.8 + shIrradiance(F, nrm) + fC * length(fF) * 0.4);
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * length(P - F.cam)));
    o = vec4(pack(c, F.exposure), clamp(1.0 - exp(-(d.kind > 0.5 && d.kind < 1.5 ? 1.25 : 2.2) * th * d.pad.x), 0.0, 1.0));
}
