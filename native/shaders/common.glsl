// Shared declarations. Every shader starts with this file.
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_EXT_control_flow_attributes : require

layout(set = 0, binding = 0) uniform texture2D T2[];
layout(set = 0, binding = 1) uniform textureCube TC[];
layout(set = 0, binding = 2) uniform sampler SM[4];

const float PI = 3.14159265;
#define NOTEX 0xffffffffu

vec4 texC(uint id, vec2 uv) { return texture(sampler2D(T2[nonuniformEXT(id)], SM[0]), uv); }
vec4 texR(uint id, vec2 uv) { return texture(sampler2D(T2[nonuniformEXT(id)], SM[1]), uv); }
vec4 texCL(uint id, vec2 uv, float l) { return textureLod(sampler2D(T2[nonuniformEXT(id)], SM[0]), uv, l); }
vec4 texP(uint id, vec2 uv) { return textureLod(sampler2D(T2[nonuniformEXT(id)], SM[2]), uv, 0); }
vec4 fetch(uint id, ivec2 p) { return texelFetch(sampler2D(T2[nonuniformEXT(id)], SM[2]), p, 0); }

struct RectLight { vec3 p; float key; vec3 ux; float hx; vec3 uy; float hy; vec3 n; float pad; vec3 rad; float pad2; };
struct FilmPatch { vec3 o; float w; vec3 u; float h; vec3 v; float thick; vec4 rect; };  // rect: atlas uv offset, scale
struct Box { vec3 c; float pad; vec3 ax; float hx; vec3 ay; float hy; vec3 az; float hz; };

layout(buffer_reference, scalar) readonly buffer FrameRef {
    mat4 vp, ivp, view;
    vec3 cam; float time;
    vec4 res;
    vec3 camR; float tanX;
    vec3 camU; float aspect;
    vec3 camF; float dt;
    mat4 plateVP[2];
    uvec4 plateTex[2];     // clean, clean light shares, aged, aged light shares
    vec3 gain; float exposure;   // key, env, prac brightness relative to the bake
    int nRect, nPoint, nFilm, nPlate;
    RectLight rect[6];
    vec4 ptPos[4];
    vec4 ptCol[4];
    vec4 sh[9];
    uint envCube; float envGain; uint occTex; uint filmTex;
    uint faceA; uint faceB; uint bodyFilm; uint detailTex;
    uint sleeveTex; uint fleshTex; uint crackTex; uint panoTex;
    float age; float fear; float homeDesk; float seed;
    FilmPatch film[8];
    vec4 focus;            // x: focus distance, y: aperture, z: vignette, w: grain
    vec4 haze;             // rgb, density
    uint deskTex; uint deskLg; uint miscTex; uint wearTex;
    uvec4 wideTex;         // what lies around the plates: clean, its light shares, aged, its light shares; 0: nothing
    vec3 wideAt; float pad1;
};

float sat(float x) { return clamp(x, 0.0, 1.0); }
vec3 sat(vec3 x) { return clamp(x, 0.0, 1.0); }
float sq(float x) { return x * x; }
float lum(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
float hash1(uint n) { n = (n << 13U) ^ n; n = n * (n * n * 15731U + 789221U) + 1376312589U; return float(n & 0x7fffffffU) / float(0x7fffffff); }
float hash12(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
vec2 hash22(vec2 p) { vec3 q = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973)); q += dot(q, q.yzx + 33.33); return fract((q.xx + q.yz) * q.zy); }
float hash13(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
// Smooth value noise with a single fetch. The table is always the first texture: red holds a random number for every
// lattice point, green the one 37 to the right and 239 below, which stands for the next layer of a 3D lattice.
float vnoise(vec2 p) {
    vec2 i = floor(p), f = p - i;
    f = f * f * (3.0 - 2.0 * f);
    return textureLod(sampler2D(T2[0], SM[1]), (mod(i, 256.0) + f + 0.5) / 256.0, 0.0).r;
}
float vnoise(vec3 p) {
    vec3 i = floor(p), f = p - i;
    f = f * f * (3.0 - 2.0 * f);
    vec2 r = textureLod(sampler2D(T2[0], SM[1]), (mod(i.xy + vec2(37.0, 239.0) * i.z, 256.0) + f.xy + 0.5) / 256.0, 0.0).rg;
    return mix(r.x, r.y, f.z);
}
float fbm(vec2 p) { return vnoise(p) * 0.5 + vnoise(p * 2.03 + 17.1) * 0.25 + vnoise(p * 4.1 + 5.3) * 0.125 + vnoise(p * 8.2 + 9.7) * 0.0625; }
float fbm(vec3 p) { return vnoise(p) * 0.5 + vnoise(p * 2.03 + 17.1) * 0.25 + vnoise(p * 4.1 + 5.3) * 0.125; }
vec3 toLinear(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), greaterThan(c, vec3(0.04045))); }
vec3 toSrgb(vec3 c) { return mix(c * 12.92, 1.055 * pow(max(c, vec3(0.0031308)), vec3(1.0 / 2.4)) - 0.055, greaterThan(c, vec3(0.0031308))); }

// ------------------------------------------------------------------ lights
vec3 shIrradiance(FrameRef F, vec3 n) {
    vec3 r = F.sh[0].rgb * 0.282095 + (F.sh[1].rgb * n.y + F.sh[2].rgb * n.z + F.sh[3].rgb * n.x) * 0.488603 +
             (F.sh[4].rgb * n.x * n.y + F.sh[5].rgb * n.y * n.z + F.sh[7].rgb * n.x * n.z) * 1.092548 + F.sh[6].rgb * 0.315392 * (3.0 * n.z * n.z - 1.0) +
             F.sh[8].rgb * 0.546274 * (n.x * n.x - n.y * n.y);
    return max(r, vec3(0));
}
vec3 envSpec(FrameRef F, vec3 r, float rough) { return textureLod(samplerCube(TC[nonuniformEXT(F.envCube)], SM[0]), r, sqrt(rough) * 5.0).rgb * F.envGain; }
// Vector irradiance of a rectangle (divided by pi), so that irradiance/pi = dot(F, n) with the horizon ignored.
vec3 edgeF(vec3 a, vec3 b) {
    float c = clamp(dot(a, b), -0.9999, 0.9999);
    float y = abs(c), t = (0.8543985 + (0.4965155 + 0.0145206 * y) * y) / (3.4175940 + (4.1616724 + y) * y);
    float th = c > 0.0 ? t : 0.5 * inversesqrt(max(1.0 - c * c, 1e-7)) - t;
    return cross(a, b) * th;
}
vec3 rectF(RectLight l, vec3 p) {
    vec3 a = normalize(l.p - l.ux - l.uy - p), b = normalize(l.p + l.ux - l.uy - p), c = normalize(l.p + l.ux + l.uy - p), d = normalize(l.p - l.ux + l.uy - p);
    vec3 f = edgeF(a, b) + edgeF(b, c) + edgeF(c, d) + edgeF(d, a);
    return dot(l.p - p, f) < 0.0 ? -f : f;
}
// Glossy reflection of a rectangle: ray against its plane, edges blurred by the lobe.
float rectSpec(RectLight l, vec3 p, vec3 r, float rough) {
    float dn = dot(r, l.n);
    if (dn > -1e-3) return 0.0;
    float t = dot(l.p - p, l.n) / dn;
    if (t < 0.0) return 0.0;
    vec3 q = p + r * t - l.p;
    vec2 d = vec2(abs(dot(q, l.ux)) / l.hx - l.hx, abs(dot(q, l.uy)) / l.hy - l.hy);
    float a = rough * rough;
    float w = t * (a * 1.6 + 0.004) / max(-dn, 0.2);
    vec2 k = 1.0 - smoothstep(vec2(-w), vec2(w), d);
    // energy: a wide lobe only partly filled by the light
    vec2 fill = min(vec2(1.0), vec2(l.hx, l.hy) / w);
    return k.x * k.y * fill.x * fill.y;
}
vec3 fresnel(float c, vec3 f0) { return f0 + (1.0 - f0) * pow(1.0 - c, 5.0); }
// Split-sum environment term without a lookup table.
vec2 envBrdf(float nv, float rough) {
    vec4 r = rough * vec4(-1, -0.0275, -0.572, 0.022) + vec4(1, 0.0425, 1.04, -0.04);
    float a = min(r.x * r.x, exp2(-9.28 * nv)) * r.x + r.y;
    return vec2(-1.04, 1.04) * a + r.zw;
}
// Soft shadow of a box from a large light (after Inigo Quilez).
float boxShadow(vec3 ro, vec3 rd, Box b, float sk) {
    vec3 o = ro - b.c;
    vec3 lo = vec3(dot(o, b.ax), dot(o, b.ay), dot(o, b.az)), ld = vec3(dot(rd, b.ax), dot(rd, b.ay), dot(rd, b.az));
    vec3 h = vec3(b.hx, b.hy, b.hz);
    vec3 m = 1.0 / (ld + step(abs(ld), vec3(1e-5)) * 1e-5), n = m * lo, k = abs(m) * h;
    vec3 t1 = -n - k, t2 = -n + k;
    float tN = max(max(t1.x, t1.y), t1.z), tF = min(min(t2.x, t2.y), t2.z);
    if (tF < 0.0) return 1.0;
    float sh = tN - tF;                       // <0 when the ray crosses the box
    float tm = max(0.5 * (tN + tF), 0.002);
    vec3 c = lo + ld * tm;
    vec3 q = abs(c) - h;                      // distance of the closest approach to the box, in metres
    float d = sh < 0.0 ? max(max(q.x, q.y), q.z) : length(max(q, vec3(0)));
    float w = tm * sk + 0.0004;
    return smoothstep(-w, w, d);
}
// Ambient occlusion of a box, by its solid angle and the angle to the normal.
float boxOcc(vec3 p, vec3 n, Box b) {
    vec3 o = b.c - p;
    vec3 lo = vec3(dot(o, b.ax), dot(o, b.ay), dot(o, b.az));
    vec3 h = vec3(b.hx, b.hy, b.hz);
    vec3 q = clamp(-lo, -h, h);
    vec3 cl = o + b.ax * q.x + b.ay * q.y + b.az * q.z;   // vector to the closest point
    float d2 = dot(cl, cl), r2 = dot(o, o);
    float R = (h.x + h.y + h.z) * 0.36;
    vec3 dir = normalize(mix(o, cl, 0.5) + n * 1e-5);
    float form = sq(R) / (sq(R) + r2 * 0.55 + d2 * 3.0);
    return sat(form * sat(dot(n, dir) * 0.8 + 0.45) * 1.25);
}
vec3 worldFromDepth(FrameRef F, vec2 uv, float d) {
    vec4 h = F.ivp * vec4(uv * 2.0 - 1.0, d, 1.0);
    return h.xyz / h.w;
}

// ------------------------------------------------------------------ blood
// Absorption per millimetre of fresh blood: thin films are bright, pools nearly black.
const vec3 BLOOD_SIGMA = vec3(3.6, 30.0, 32.0);
// What a deep pool gives back of the light that enters it: red, next to nothing else.
const vec3 BLOOD_BODY = vec3(0.150, 0.0030, 0.0026);
vec3 bloodOver(vec3 base, float mm) {
    vec3 tr = exp(-BLOOD_SIGMA * mm * 2.0);
    vec3 scatter = vec3(0.058, 0.0016, 0.0015) * (1.0 - exp(-mm * 5.0));
    return base * tr + scatter * (1.0 - tr);
}
vec3 driedOver(vec3 base, float a) { return mix(base, vec3(0.062, 0.0115, 0.0065) * (0.7 + 0.6 * lum(base)), sat(a)); }
