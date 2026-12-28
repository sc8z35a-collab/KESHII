#version 460
#include "common.glsl"
struct Q { vec4 rect; vec4 uv; vec4 col; vec4 par; uint tex; uint mode; float rot; float pad; };
layout(buffer_reference, scalar) readonly buffer QRef { Q q[]; };
layout(push_constant, scalar) uniform PC { QRef U; vec2 size; vec4 rot; };
layout(location = 0) out vec2 oUv;
layout(location = 1) out vec2 oL;
layout(location = 2) flat out uint oI;
void main() {
    Q q = U.q[gl_InstanceIndex];
    vec2 c = vec2(gl_VertexIndex & 1, gl_VertexIndex >> 1);
    vec2 l = (c - 0.5) * q.rect.zw;
    float cs = cos(q.rot), sn = sin(q.rot);
    vec2 p = q.rect.xy + q.rect.zw * 0.5 + vec2(cs * l.x - sn * l.y, sn * l.x + cs * l.y);
    p = p / size * 2.0 - 1.0;
    oUv = mix(q.uv.xy, q.uv.zw, c);
    oL = l;
    oI = gl_InstanceIndex;
    gl_Position = vec4(rot.x * p.x + rot.y * p.y, rot.z * p.x + rot.w * p.y, 0.0, 1.0);
}
