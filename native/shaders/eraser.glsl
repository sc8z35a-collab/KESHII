// The body of one eraser: rest space is millimetres, origin at the centre of the bottom face,
// x to its left hand side seen from the front, y up, face toward +z.
struct Eraser {
    vec3 r0; float tx; vec3 r1; float ty; vec3 r2; float tz;   // world = R * mm * 0.001 + t
    vec4 def0;        // moulding: warp mm, taper x, taper z, slanted top mm
    vec4 cut[4];      // removed where dot(n, p) > d
    vec4 cutI[4];     // jaggedness mm, healed 0..1, grey 0..1, wetness
    vec4 bite[6];     // sphere centre mm, radius
    vec4 biteI[6];    // rawness, healed, grey, wetness
    vec4 pose0;       // stretch, bend x, bend z, twist
    vec4 pose1;       // neck y, neck amount, breathing, swelling
    vec4 press[2];    // fingertip dents: centre mm, depth mm
    vec4 pressN[2];   // direction, radius mm
    vec4 skinA;       // dirt, wear, mould, rot
    vec4 skinB;       // pallor, blush, sweat, illness
    vec4 tint;        // skin colour multiplier, greyness
    vec4 faceRect;    // atlas uv offset, scale (scale 0: no face tile this frame)
    vec4 filmRect;    // body film atlas uv offset, scale
    float seed; float faceTexel; uint flags; uint nBox;        // flags: 1 has face, 2 piece (no organs glow), 4 dead
    vec4 sleeve;      // y offset mm, looseness mm, crumple, pattern
    vec4 sleeveB;     // wear, dirt, wet, torn
    uint boxIdx[4];
    vec3 heart; float beat;
};
layout(buffer_reference, scalar) readonly buffer EraserRef { Eraser e[]; };
#ifndef BOXREF
#define BOXREF
layout(buffer_reference, scalar) readonly buffer BoxRef { Box b[]; };
#endif

const vec3 HALF = vec3(15.0, 35.0, 8.0);

float rag(vec3 p, float seed) { return vnoise(p * 0.45 + seed * 37.0) * 0.6 + vnoise(p * 1.35 + seed * 11.0) * 0.3 + vnoise(p * 3.7) * 0.14 - 0.52; }

// Signed amount (mm) by which a rest-space point lies beyond the cuts and bites; >0 is missing.
float missing(Eraser e, vec3 p, out int which) {
    float m = -1e3;
    which = -1;
    for (int i = 0; i < 4; i++) {
        if (e.cut[i].w > 900.0) continue;
        float d = dot(e.cut[i].xyz, p) - e.cut[i].w + rag(p, e.seed + float(i)) * e.cutI[i].x;
        if (d > m) m = d, which = i;
    }
    for (int i = 0; i < 6; i++) {
        if (e.bite[i].w <= 0.0) continue;
        float d = e.bite[i].w - length(p - e.bite[i].xyz) + rag(p * 1.7, e.seed + float(i) * 3.0) * 0.5;
        if (d > m) m = d, which = 4 + i;
    }
    return m;
}

// Rest space -> posed space. Mirrored in sim/body.cpp for attachment points.
vec3 pose(Eraser e, vec3 p) {
    float st = 1.0 + e.pose0.x;
    float xz = inversesqrt(max(st, 0.2));
    xz *= 1.0 - e.pose1.y * exp(-sq((p.y - e.pose1.x) / 7.5) * 0.5);
    xz *= 1.0 + e.pose1.z * exp(-sq((p.y - 26.0) / 13.0) * 0.5) + e.pose1.w * exp(-sq((p.y - 20.0) / 18.0) * 0.5);
    vec3 q = vec3(p.x * xz, p.y * st, p.z * xz);
    for (int i = 0; i < 2; i++) {
        if (e.press[i].w == 0.0) continue;
        vec3 d = q - e.press[i].xyz;
        float r = e.pressN[i].w, k = dot(d, d) / (r * r);
        q += e.pressN[i].xyz * e.press[i].w * (exp(-k * 1.6) - 0.32 * exp(-k * 0.45));
    }
    float a = e.pose0.w * p.y / 70.0, c = cos(a), s = sin(a);
    q.xz = vec2(c * q.x + s * q.z, -s * q.x + c * q.z);
    // constant-curvature bend from the base
    float bx = e.pose0.y, bz = e.pose0.z, th = length(vec2(bx, bz));
    if (th > 1e-3) {
        vec2 dir = vec2(bz, bx) / th;             // bends toward this x/z direction
        float L = 70.0 * st, k = th / L, phi = q.y * k;
        float lat = dot(q.xz, dir);
        float R = 1.0 / k - lat;
        vec2 rest = q.xz - dir * lat;
        q = vec3(rest.x + dir.x * (1.0 / k - R * cos(phi)), R * sin(phi), rest.y + dir.y * (1.0 / k - R * cos(phi)));
    }
    return q;
}

vec3 mould(Eraser e, vec3 p) {
    float s = e.seed * 40.0, w = e.def0.x;
    p += w * vec3(sin(p.y * 0.075 + s) + 0.5 * sin(p.y * 0.19 + s * 1.7), 0.8 * sin(p.x * 0.16 + s * 2.1) * p.y / 70.0, sin(p.y * 0.085 + s * 1.3 + 2.0) * 0.7);
    float t = p.y / 70.0 - 0.5;
    p.x *= 1.0 + e.def0.y * t;
    p.z *= 1.0 + e.def0.z * t;
    p.y += e.def0.w * p.x / 15.0 * smoothstep(38.0, 70.0, p.y);
    return p;
}

// Slides removed vertices onto the cut faces so that the mesh closes itself with a cross-section.
vec3 carve(Eraser e, vec3 p) {
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 4; i++) {
            if (e.cut[i].w > 900.0) continue;
            vec3 n = e.cut[i].xyz, a = abs(n);
            float d = dot(n, p) - e.cut[i].w + rag(p, e.seed + float(i)) * e.cutI[i].x;
            if (d <= 0.0) continue;
            if (a.y >= a.x && a.y >= a.z) p.y -= d / n.y;
            else if (a.x >= a.z) p.x -= d / n.x;
            else p.z -= d / n.z;
        }
    for (int i = 0; i < 6; i++) {
        if (e.bite[i].w <= 0.0) continue;
        vec3 d = p - e.bite[i].xyz;
        float l = length(d), R = e.bite[i].w + rag(p * 1.7, e.seed + float(i) * 3.0) * 0.5;
        if (l < R) p = e.bite[i].xyz + d / max(l, 1e-3) * R;
    }
    return p;
}
vec3 body(Eraser e, vec3 p) { return pose(e, mould(e, carve(e, p))); }
vec3 toWorld(Eraser e, vec3 q) { return (e.r0 * q.x + e.r1 * q.y + e.r2 * q.z) * 0.001 + vec3(e.tx, e.ty, e.tz); }
vec3 dirWorld(Eraser e, vec3 d) { return e.r0 * d.x + e.r1 * d.y + e.r2 * d.z; }

// Body film tile: four sides unrolled (92 x 70 mm), caps below, cut face last.
vec2 filmUv(vec3 p, vec3 n) {
    vec3 a = abs(n);
    float y = clamp(p.y, 0.0, 70.0);
    if (a.y > max(a.x, a.z)) {
        vec2 q = n.y > 0.0 ? vec2(p.x + 15.0, p.z + 8.0) : vec2(p.x + 46.0, p.z + 8.0);
        return vec2((q.x + 0.5) / 96.0, (71.0 + q.y) / 88.0);
    }
    float s;
    if (a.z >= a.x) s = n.z > 0.0 ? p.x + 15.0 : 46.0 + (15.0 - p.x);
    else s = n.x > 0.0 ? 30.0 + (8.0 - p.z) : 76.0 + (p.z + 8.0);
    return vec2((s + 2.0) / 96.0, (70.0 - y) / 88.0);
}
