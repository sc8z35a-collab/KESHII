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
// Smooth between the texels, with no corners in the outline of what lies there (cubic B-spline out of four samples), and how it rises, per texel.
vec4 texSoft(uint id, vec2 uv, vec2 size, out vec4 dx, out vec4 dy) {
#ifdef PLAIN
    dx = vec4(0.0), dy = vec4(0.0);
    return texCL(id, uv, 0.0);
#else
    vec2 p = uv * size - 0.5, f = fract(p), i = p - f + 0.5, g = 1.0 - f;
    vec2 w0 = g * g * g / 6.0, w1 = 2.0 / 3.0 - 0.5 * f * f * (2.0 - f), w3 = f * f * f / 6.0, w2 = 1.0 - w0 - w1 - w3;
    vec2 a = w0 + w1, b = w2 + w3, lo = (i - 1.0 + w1 / a) / size, hi = (i + 1.0 + w3 / b) / size, d = (hi - lo) * size;
    vec4 c00 = texCL(id, lo, 0.0), c10 = texCL(id, vec2(hi.x, lo.y), 0.0), c01 = texCL(id, vec2(lo.x, hi.y), 0.0), c11 = texCL(id, hi, 0.0);
    dx = ((c10 - c00) * a.y + (c11 - c01) * b.y) * (1.0 / d.x);        // written out: the phone has never been seen to take the short forms with four numbers
    dy = ((c01 - c00) * a.x + (c11 - c10) * b.x) * (1.0 / d.y);
    return (c00 * a.x + c10 * b.x) * a.y + (c01 * a.x + c11 * b.x) * b.y;
#endif
}
vec4 texP(uint id, vec2 uv) { return textureLod(sampler2D(T2[nonuniformEXT(id)], SM[2]), uv, 0); }
vec4 fetch(uint id, ivec2 p) { return texelFetch(sampler2D(T2[nonuniformEXT(id)], SM[2]), p, 0); }

struct RectLight { vec3 p; float key; vec3 ux; float hx; vec3 uy; float hy; vec3 n; float pad; vec3 rad; float pad2; };
struct Box { vec3 c; float pad; vec3 ax; float hx; vec3 ay; float hy; vec3 az; float hz; };

// No address is ever read from memory: the driver of the Adreno 825 refuses programs that follow one. Everything a program needs either hangs
// on an address that is handed over with the draw call or stands in the frame itself.
#ifdef TABLES
// Threes and ones instead of fours: four numbers at once out of a table inside the frame is a way of reading the phone has never been seen to take.
struct AnatPart { vec3 a; float ra; vec3 b; float rb; float tissue, shape, pad0, pad1; };
struct AnatId { float id; };
struct PropMat { vec3 gloss; float bump; vec3 base; float times; float tex, pad0, pad1, pad2; };   // roughness scale, offset, metal; normal strength; colour; repeats; picture or -1
struct Stain { vec3 at; float page; };
#endif
layout(buffer_reference, scalar) readonly buffer FrameRef {
    mat4 vp, ivp, view;
    vec3 cam; float time;
    vec4 res;
    vec3 camR; float tanX;
    vec3 camU; float aspect;
    vec3 camF; float dt;
    float exposure; int nRect, nPoint; uint nStain;
    RectLight rect[6];
    vec4 ptPos[4];
    vec4 ptCol[4];
    vec4 sh[9];
    vec4 envL, envS;       // what the two reflection cubes (lamps, sky) are multiplied by
    uint cubeL, cubeS, occTex, filmTex;
    uint faceA, faceB, bodyFilm, detailTex;
    uint sleeveTex, wearTex, miscTex, pad0;
    float age, fear, keySoft, seed;
    vec4 focus;            // x: focus distance, y: aperture, z: vignette, w: grain
    vec4 ring;             // where a drop has just fallen into standing water, and how many seconds ago
    vec3 sunDir; float sunOn;
    vec3 sunCol; float skyMix;
    vec3 keyCol; float indoors;
    vec3 origin; float pad1;
    vec3 roomAt; float pad2;
    vec3 roomLo; float pad3;
    vec3 roomHi; float pad4;
    vec3 shove; float beside;        // how far the two glass houses have been pushed
    mat4 sunVP0, sunVP1, sunVP2;
    vec3 sunTex; float pad5;       // the numbers of the three maps
    uvec4 skyTex;          // now, next, clouds, clouds that follow
    vec4 skyA, skyB, cloud, cloud2;
#ifdef TABLES
    // Only the programs that read them know of these tables; all others keep the frame as the phone has always taken it.
    PropMat mat[17];       // what the materials of the props are like (render/renderer.cpp)
#if TABLES > 1
    Stain stain[2048];     // the liquids on the world: a table from places to pages of the film atlas (render/stains.cpp)
    // What lies where inside an eraser: which parts reach into which cell, and the parts (sim/anatomy.h, TableGpu).
    AnatId anatCell[5376];     // 336 cells of 16
    AnatPart anatPart[240];
#endif
#endif
};

// how something changes from pixel to pixel, two numbers at a time
#define ddx3(p) vec3(dFdx((p).xy), dFdx((p).zz).x)
#define ddy3(p) vec3(dFdy((p).xy), dFdy((p).zz).x)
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
// Reflections: the walls of the room are where they are, not at infinity.
vec3 inRoom(FrameRef F, vec3 p, vec3 r) {
    vec3 w = p + F.origin, i = 1.0 / (r + step(abs(r), vec3(1e-5)) * 1e-5), t = max((F.roomLo - w) * i, (F.roomHi - w) * i);
    float d = min(t.x, min(t.y, t.z));
    return d > 0.0 && F.indoors > 0.5 ? w + r * d - F.roomAt : r;
}
vec3 envSpec(FrameRef F, vec3 r, float rough) {
    float l = sqrt(rough) * 6.0;
    return textureLod(samplerCube(TC[nonuniformEXT(F.cubeL)], SM[0]), r, l).rgb * F.envL.rgb + textureLod(samplerCube(TC[nonuniformEXT(F.cubeS)], SM[0]), r, l).rgb * F.envS.rgb;
}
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
    float a = min(r.x * r.x, exp(-6.4324058 * nv)) * r.x + r.y;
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

// ------------------------------------------------------------------ the sun
// How much of the sun's disc is seen from here: three nested maps, nine neighbouring texels, smooth weights.
// Written out step by step, without a loop, without choosing a matrix by its number and without gathering texels: the driver of the Adreno 825
// refuses every program that does one of these (0.6-dev2 to dev4: sky, and hardly anything else).
const float SUN_MAP = 2048.0;          // as in render/renderer.cpp
#ifdef VERT
#define WHOLE(x) uint(int(x))         // each kind of program turns numbers into whole ones in the way it has been seen to do on the phone
#else
#define WHOLE(x) uint(x)
#endif
float sunAt(uint id, vec2 uv) { return textureLod(sampler2D(T2[nonuniformEXT(id)], SM[2]), uv, 0).r; }
float sunRow(uint id, vec2 b, float y, float z, vec3 wx) {
    float a = sunAt(id, (b + vec2(-0.5, y)) / SUN_MAP), c = sunAt(id, (b + vec2(0.5, y)) / SUN_MAP), d = sunAt(id, (b + vec2(1.5, y)) / SUN_MAP);
    return (a <= z ? wx.x : 0.0) + (c <= z ? wx.y : 0.0) + (d <= z ? wx.z : 0.0);
}
float sunSeen(FrameRef F, vec3 p, vec3 n) {
    float nl = dot(n, F.sunDir), seen = 0.0;
#ifdef PLAIN
    if (F.sunOn > 0.5 && nl > 0.0 && F.indoors < 0.5) seen = 1.0;
#else
    if (F.sunOn > 0.5 && nl > 0.0) {
        float up = 1.0 + 2.0 * (1.0 - nl);
        vec3 a = (F.sunVP0 * vec4(p + n * (0.0055 * up), 1.0)).xyz, b = (F.sunVP1 * vec4(p + n * (0.028 * up), 1.0)).xyz, c = (F.sunVP2 * vec4(p + n * (0.115 * up), 1.0)).xyz;
        // the finest map that holds the place, as ones and noughts
        float ka = max(abs(a.x), abs(a.y)) < 0.985 ? 1.0 : 0.0, kb = max(abs(b.x), abs(b.y)) < 0.985 ? 1.0 - ka : 0.0, kc = max(abs(c.x), abs(c.y)) < 0.985 ? 1.0 - ka - kb : 0.0;
        vec3 q = a * ka + b * kb + c * kc;
        seen = 1.0;
        if (ka + kb + kc > 0.5) {
            uint id = WHOLE(dot(vec3(ka, kb, kc), F.sunTex) + 0.5);       // never F.sunTex[k]: that one thing was in every program the phone refused
            vec2 t = (q.xy * 0.5 + 0.5) * SUN_MAP, e = floor(t), f = t - e - 0.5;
            vec3 wx = vec3(0.5 * sq(0.5 - f.x), 0.75 - f.x * f.x, 0.5 * sq(0.5 + f.x)), wy = vec3(0.5 * sq(0.5 - f.y), 0.75 - f.y * f.y, 0.5 * sq(0.5 + f.y));
            seen = sunRow(id, e, -0.5, q.z, wx) * wy.x + sunRow(id, e, 0.5, q.z, wx) * wy.y + sunRow(id, e, 1.5, q.z, wx) * wy.z;
        }
    }
#endif
    return seen;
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

// ------------------------------------------------------------------ liquids on the world
// Every surface is seen along the axis it faces most and cut into squares of 8 cm. A page: 128 texels, the outer ones belong to the neighbours.
const float PAGE = 0.08;
bool pageAt(FrameRef F, vec3 w, vec3 n, float anchor, out vec2 at, out vec3 U, out vec3 V) {
    at = vec2(0.0);
#if defined(PLAIN) || !defined(TABLES) || TABLES < 2
    return false;
#else
    if (F.nStain == 0u) return false;
    vec3 a = abs(n);
    // which axis it faces, as ones and noughts
    float ay = a.y >= max(a.x, a.z) * 0.98 ? 1.0 : 0.0, ax = a.x > a.z ? 1.0 - ay : 0.0, az = 1.0 - ax - ay;
    vec2 q = w.xz * ay + w.zy * ax + w.xy * az;
    float d = dot(w, vec3(ax, ay, az)), side = 2.0 * ay + 4.0 * az + (dot(n, vec3(ax, ay, az)) > 0.0 ? 0.0 : 1.0);
    U = vec3(1.0 - ax, 0.0, ax); V = vec3(0.0, 1.0 - ay, ay);
    q /= PAGE;
    vec2 c = floor(q);
    // the same numbers as in render/stains.cpp: row = square across, square up, depth and side and thing in one, page
    float z = floor(d / 0.02) * 64.0 + side + anchor * 8.0;
    int h = int(float(int(c.x) & 2047) * 421.0 + float(int(c.y) & 2047) * 1033.0 + float(int(z) & 2047) * 1597.0);
    bool found = false;
    [[dont_unroll]] for (int i = 0; i < 12; i++) {
        int j = (h + i) & 2047;
        float page = F.stain[j].page;
        if (page < 0.0) break;
        vec3 e = F.stain[j].at;
        if (abs(e.x - c.x) + abs(e.y - c.y) + abs(e.z - z) < 0.5) {
            float row = floor(page / 16.0);
            at = (vec2(page - row * 16.0, row) * 128.0 + 1.0 + (q - c) * 126.0) / vec2(2048.0, 3328.0);
            found = true;
            break;
        }
    }
    return found;
#endif
}
// What lies there: blood mm, water mm, dried blood, dirt; and how its surface slopes, along U and V.
vec4 stainAt(FrameRef F, vec3 w, vec3 n, float anchor, out vec3 slope) {
    vec2 at; vec3 U, V;
    slope = vec3(0.0);
    if (!pageAt(F, w, n, anchor, at, U, V)) return vec4(0.0);
    vec4 x, y, c = texSoft(F.filmTex, at, vec2(2048.0, 3328.0), x, y);
    slope = (U * (x.r + x.g) + V * (y.r + y.g)) / 0.635;      // mm per texel
    return c;
}
