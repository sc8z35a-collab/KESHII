#version 460
#extension GL_EXT_scalar_block_layout : require
// Final pass; rot turns landscape into the panel's own orientation.
layout(push_constant, scalar) uniform PC { layout(offset = 56) vec4 rot; };
layout(location = 0) out vec2 uv;
void main() {
    vec2 q = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    uv = q;
    vec2 p = q * 2.0 - 1.0;
    gl_Position = vec4(rot.x * p.x + rot.y * p.y, rot.z * p.x + rot.w * p.y, 0.0, 1.0);
}
