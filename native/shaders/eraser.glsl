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
    float seed; float faceTexel; uint flags; uint nBox;        // flags: 1 has face, 2 piece (no organs glow), 4 dead, 16 has cuts or bites, 32 a strip of sleeve tied round it (def0: lower edge, height, climb)
    vec4 sleeve;      // y offset mm, looseness mm, crumple, pattern
    vec4 sleeveB;     // wear, dirt, wet, torn
    vec4 rim;         // mm lost from the upper edge, holes in use, a strip: how soaked
    vec4 hole[6];     // through the sleeve: centre mm, radius
    uint boxIdx[4];
    vec3 heart; float beat;
    vec4 dent[6], dentN[6];                       // pushed in: middle mm, radius; direction, depth mm
    vec4 gash[6], gashT[6], gashN[6], gashI[6];   // slits: middle, half length; along, depth; outward, half width; rawness, healed, grey, freshness
};
layout(buffer_reference, scalar) readonly buffer EraserRef { Eraser e[]; };
#ifndef BOXREF
#define BOXREF
layout(buffer_reference, scalar) readonly buffer BoxRef { Box b[]; };
#endif

const vec3 HALF = vec3(15.0, 35.0, 8.0);

#ifdef LITE
float rag(vec3 p, float seed) { return vnoise(p * 0.45 + seed * 37.0) - 0.5; }
#else
float rag(vec3 p, float seed) { return vnoise(p * 0.45 + seed * 37.0) * 0.6 + vnoise(p * 1.35 + seed * 11.0) * 0.3 + vnoise(p * 3.7) * 0.14 - 0.52; }
#endif

// Every function below takes the buffer and an index and loads only what it needs: a copy of the whole structure, indexed by
// loops, needs more registers than the graphics chip has, and its driver then refuses the program.
#define WOUNDED 16u
#define DENTED 128u
#define SLASHED 256u

// How far inside the slit i that point of the skin lies, mm; it tapers to its ends and is never quite straight.
float slit(EraserRef R, uint k, int i, vec3 p, float r2, float r1) {
    vec4 g = R.e[k].gash[i];
    if (g.w <= 0.0) return -1e3;
    vec4 t = R.e[k].gashT[i], n = R.e[k].gashN[i];
    vec3 d = p - g.xyz;
    float a = dot(d, t.xyz) / g.w, h = dot(d, n.xyz);
    if (abs(a) > 1.2 || h < -t.w || h > 6.0) return -1e3;
    float c = dot(d, cross(n.xyz, t.xyz)) + r1 * 0.9 + 0.35 * sin(a * 5.0 + g.x);
    return n.w * sqrt(max(1.0 - a * a, 0.0)) * (1.0 + 0.5 * r2) - abs(c) - 0.25 * max(abs(a) - 0.9, 0.0);
}
// Signed amount (mm) by which a rest-space point lies beyond the cuts and bites; >0 is missing.
float missing(EraserRef R, uint k, vec3 p, out int which) {
    float m = -1e3, sd = R.e[k].seed, r1 = rag(p, sd), r2 = rag(p * 1.7, sd + 5.0) * 0.5;
    which = -1;
    [[dont_unroll]] for (int i = 0; i < 4; i++) {
        vec4 c = R.e[k].cut[i];
        float d = c.w > 900.0 ? -1e3 : dot(c.xyz, p) - c.w + r1 * R.e[k].cutI[i].x;
        if (d > m) { m = d; which = i; }
    }
    [[dont_unroll]] for (int i = 0; i < 6; i++) {
        vec4 b = R.e[k].bite[i];
        float d = b.w <= 0.0 ? -1e3 : b.w - length(p - b.xyz) + r2;
        if (d > m) { m = d; which = 4 + i; }
    }
    if ((R.e[k].flags & SLASHED) != 0u)
        [[dont_unroll]] for (int i = 0; i < 6; i++) {
            float w = slit(R, k, i, p, r2, r1);
            if (w > m) { m = w; which = 10 + i; }
        }
    return m;
}

// Rest space -> posed space. Mirrored in sim/body.cpp for attachment points.
vec3 pose(EraserRef R, uint k, vec3 p) {
    vec4 a0 = R.e[k].pose0, a1 = R.e[k].pose1;
    float st = 1.0 + a0.x;
    float xz = inversesqrt(max(st, 0.2));
    xz *= 1.0 - a1.y * exp(-sq((p.y - a1.x) / 7.5) * 0.5);
    xz *= 1.0 + a1.z * exp(-sq((p.y - 26.0) / 13.0) * 0.5) + a1.w * exp(-sq((p.y - 20.0) / 18.0) * 0.5);
    vec3 q = vec3(p.x * xz, p.y * st, p.z * xz);
    [[dont_unroll]] for (int i = 0; i < 2; i++) {
        vec4 c = R.e[k].press[i], n = R.e[k].pressN[i];
        if (c.w == 0.0) continue;
        vec3 d = q - c.xyz;
        float h = dot(d, d) / (n.w * n.w);
        q += n.xyz * c.w * (exp(-h * 1.6) - 0.32 * exp(-h * 0.45));
    }
    float a = a0.w * p.y / 70.0, c = cos(a), s = sin(a);
    q.xz = vec2(c * q.x + s * q.z, -s * q.x + c * q.z);
    // constant-curvature bend from the base
    float th = length(a0.yz);
    if (th > 1e-3) {
        vec2 dir = a0.zy / th;                    // bends toward this x/z direction
        float L = 70.0 * st, g = th / L, phi = q.y * g;
        float lat = dot(q.xz, dir);
        float r = 1.0 / g - lat, o = 1.0 / g - r * cos(phi);
        vec2 rest = q.xz - dir * lat;
        q = vec3(rest.x + dir.x * o, r * sin(phi), rest.y + dir.y * o);
    }
    return q;
}

vec3 mould(EraserRef R, uint k, vec3 p) {
    if ((R.e[k].flags & DENTED) != 0u)
        [[dont_unroll]] for (int i = 0; i < 6; i++) {
            vec4 c = R.e[k].dent[i], n = R.e[k].dentN[i];
            if (c.w <= 0.0) continue;
            vec3 d = p - c.xyz;
            float h = dot(d, d) / (c.w * c.w);
            p += n.xyz * n.w * (exp(-h * 1.6) - 0.16 * exp(-h * 0.5));       // what is pushed in here comes up round about
        }
    vec4 d = R.e[k].def0;
    float s = R.e[k].seed * 40.0;
    p += d.x * vec3(sin(p.y * 0.075 + s) + 0.5 * sin(p.y * 0.19 + s * 1.7), 0.8 * sin(p.x * 0.16 + s * 2.1) * p.y / 70.0, sin(p.y * 0.085 + s * 1.3 + 2.0) * 0.7);
    float t = p.y / 70.0 - 0.5;
    p.x *= 1.0 + d.y * t;
    p.z *= 1.0 + d.z * t;
    p.y += d.w * p.x / 15.0 * smoothstep(38.0, 70.0, p.y);
    // use rounds off what stands out: the corners first, then the edges, one more than the other
    float used = R.e[k].skinA.y;
    if (used > 0.02) {
        vec3 m = vec3(p.x, p.y - 35.0, p.z), e = clamp((abs(m) - HALF + 3.2) / 3.2, 0.0, 1.0);
        float two = max(e.x * e.y, max(e.y * e.z, e.z * e.x)), three = e.x * e.y * e.z;
        p -= sign(m) * e * used * (0.55 * two + 1.5 * three) * (0.45 + 1.1 * vnoise(sign(m) * 3.1 + m * 0.10 + s));
    }
    return p;
}

// Onto the face of a cut, but never out of the block: first along the axis that meets it most directly, as far as the block goes, then along
// the next ones. Whatever lies beyond the end of the cut so runs together in its last edge.
vec3 slide(vec3 p, vec3 n, float d) {
    vec3 a = abs(n), lo = min(p, vec3(-HALF.x, 0.0, -HALF.z)), hi = max(p, vec3(HALF.x, 70.0, HALF.z));
    [[dont_unroll]] for (int i = 0; i < 3 && d > 0.0; i++) {
        int k = a.x >= a.y && a.x >= a.z ? 0 : a.y >= a.z ? 1 : 2;
        if (a[k] < 1e-3) break;
        float q = p[k] - d / n[k], c = clamp(q, lo[k], hi[k]);
        p[k] = c, d = (c - q) * n[k], a[k] = -1.0;
    }
    return p;
}
// Slides removed vertices onto the cut faces so that the mesh closes itself with a cross-section: first to where the
// rough surface can reach at most, then onto it.
vec3 carve(EraserRef R, uint k, vec3 p) {
    float sd = R.e[k].seed, r = -0.52;
    [[dont_unroll]] for (int i = 0; i < 12; i++) {
        if (i == 8) r = rag(p, sd);
        vec4 c = R.e[k].cut[i & 3];
        float d = c.w > 900.0 ? 0.0 : dot(c.xyz, p) - c.w + r * R.e[k].cutI[i & 3].x;
        if (d > 0.0) p = slide(p, c.xyz, d);
    }
    r = rag(p * 1.7, sd + 5.0) * 0.5;
    [[dont_unroll]] for (int i = 0; i < 6; i++) {
        vec4 b = R.e[k].bite[i];
        vec3 d = p - b.xyz;
        float l = length(d), q = b.w > 0.0 ? b.w + r : 0.0;
        if (l < q) p = b.xyz + d / max(l, 1e-3) * q;
    }
    if ((R.e[k].flags & SLASHED) != 0u) {
        float r1 = rag(p, sd);
        vec3 s = p;
        [[dont_unroll]] for (int i = 0; i < 6; i++) {
            float w = slit(R, k, i, s, r, r1);                         // both walls run together at the bottom
            if (w > 0.0) p -= R.e[k].gashN[i].xyz * R.e[k].gashT[i].w * sat(w / max(R.e[k].gashN[i].w, 0.05)) * (1.0 - R.e[k].gashI[i].y);
            else if (w > -1.1) p += R.e[k].gashN[i].xyz * 0.16 * (1.0 + w / 1.1);      // the lips stand up a little
        }
    }
    return p;
}
vec3 toWorld(EraserRef R, uint k, vec3 q) { return (R.e[k].r0 * q.x + R.e[k].r1 * q.y + R.e[k].r2 * q.z) * 0.001 + vec3(R.e[k].tx, R.e[k].ty, R.e[k].tz); }
vec3 dirWorld(EraserRef R, uint k, vec3 d) { return R.e[k].r0 * d.x + R.e[k].r1 * d.y + R.e[k].r2 * d.z; }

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
