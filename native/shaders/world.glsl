// The world one walks through; written by tools/world/pack_world.py, mirrored in render/world.h.
struct WV { vec3 p; uint n; float s, t; uint lm; uint m; };
struct WM {
    vec3 tint; float rm;
    vec3 emit; float group;
    float rust, grime, dust, mold;
    float stain, seed, base, reach;
    float ra, metal, nstr, sat;
    uint texA, texB, texE, flags;     //      // 1 cut 2 two-sided 4 glass 8 metal map 16 relief 32 roughness map
    vec3 blink; float scroll;
    float mean, coat, tile, scar;          // mean brightness of the colour picture, varnish, metres per repeat, how battered (tools/world/scars.py): stone > 0 > metal
};
struct WC { uint probe, part; };
struct WP { vec4 sh[4]; vec3 at; float gl; vec3 lo; float gs; vec3 hi; uint boxed; uint cubeL, cubeS; float mean, pad; vec3 colL; float p1; vec3 colS; float p2; };
struct WT { vec4 r0, r1, r2; };
layout(buffer_reference, scalar) readonly buffer WVRef { WV v[]; };
layout(buffer_reference, scalar) readonly buffer WMRef { WM m[]; };
layout(buffer_reference, scalar) readonly buffer WCRef { WC c[]; };
layout(buffer_reference, scalar) readonly buffer WPRef { WP p[]; };
layout(buffer_reference, scalar) readonly buffer WTRef { WT t[]; };
layout(buffer_reference, scalar) readonly buffer WSRef {
    vec4 gain[3];                          // colour and scale of the three shares of the light map; w: brightness of what glows
    vec3 shift; float age;                 // world minus stage
    uint lma, lmb, pad0, pad1;
};
layout(buffer_reference, scalar) readonly buffer WLRef { mat4 m; };      // how it is seen: from the eye or from the sun
// Every address is handed over here, none is read from memory, and nothing is copied whole.
layout(push_constant, scalar) uniform PC { FrameRef F; WVRef V; WMRef M; WSRef S; WCRef C; WPRef P_; WTRef T; WLRef L; };
vec3 octW(uint n) {
    vec2 e = vec2(ivec2(int(n << 16) >> 16, int(n) >> 16)) / 32767.0;
    vec3 v = vec3(e, 1.0 - abs(e.x) - abs(e.y));
    if (v.z < 0.0) v.xy = (1.0 - abs(v.yx)) * vec2(v.x >= 0.0 ? 1.0 : -1.0, v.y >= 0.0 ? 1.0 : -1.0);
    return normalize(v);
}
