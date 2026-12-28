// Real-time props. Vertex data comes from tools/blender/props.py.
struct PV { vec3 p; uint n; vec2 uv; uint k; uint c; };      // k: material | occlusion << 8 | glow << 16
struct PropI { vec4 r0, r1, r2; vec4 tint; vec4 par; vec4 ext; uint boxIdx[4]; uint nBox; uint kind; float seed; uint pad; };
layout(buffer_reference, scalar) readonly buffer PVRef { PV v[]; };
layout(buffer_reference, scalar) readonly buffer PIRef { PropI i[]; };
#ifndef BOXREF
#define BOXREF
layout(buffer_reference, scalar) readonly buffer BoxRef { Box b[]; };
#endif
// par: x blood, y dirt, z variant (graphite share, soaking, tape length), w glass type
// kind: 0 rigid, 1 cloth (ext: lag), 2 bulging card (ext: local centre, height), 3 wing (ext.x: angle, ext.y: beating), 4 tape (par.z: length)
vec3 octN(uint n) {
    vec2 e = vec2(ivec2(int(n << 16) >> 16, int(n) >> 16)) / 32767.0;
    vec3 v = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (v.z < 0.0) v.xy = (1.0 - abs(v.yx)) * vec2(v.x >= 0.0 ? 1.0 : -1.0, v.y >= 0.0 ? 1.0 : -1.0);
    return normalize(v);
}
