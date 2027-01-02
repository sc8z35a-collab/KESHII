#version 460
#define VERT
#include "common.glsl"
#include "shade.glsl"
// Airborne liquid: one stretched billboard per drop or thread segment.
struct D { vec3 a; float ra; vec3 b; float rb; float kind; float seed; vec2 pad; };
layout(buffer_reference, scalar) readonly buffer DRef { D d[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; DRef A; };
layout(location = 0) out vec3 oP;
layout(location = 1) flat out uint oI;
layout(location = 2) flat out vec3 oKey;
layout(location = 3) flat out vec3 oFill;
layout(location = 4) flat out vec3 oFillC;
void main() {
    D d = A.d[gl_InstanceIndex];
    vec3 m = (d.a + d.b) * 0.5, v = normalize(F.cam - m), ax = d.b - d.a;
    float r = max(d.ra, d.rb) * 1.08, l = length(ax);
    vec3 x = l > 1e-6 ? ax / l : F.camR;
    vec3 y = cross(v, x);
    y = dot(y, y) > 1e-4 ? normalize(y) : F.camU;
    x = normalize(cross(y, v));
    float half_ = abs(dot(ax, x)) * 0.5 + r;
    vec2 q = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1) * 2.0 - 1.0;
    oP = m + x * q.x * half_ + y * q.y * r + v * r;
    oI = gl_InstanceIndex;
    vertexLight(F, m, oKey, oFill, oFillC);
    gl_Position = F.vp * vec4(oP, 1.0);
}
