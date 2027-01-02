#version 460
#include "common.glsl"
// Renders one face into its atlas tile: albedo + cavity, and height / roughness / wetness / kind.
struct Face {
    vec2 gaze[2];
    vec4 lid[2];      // open, lower raise, tilt (+ angry), squint
    vec4 brow[2];     // lift, inner lift (+ sad, - angry), furrow, arch
    vec4 eye[2];      // pupil, redness, tears, swelling
    vec4 mouth0;      // open, width, smile, pucker
    vec4 mouth1;      // sneer left, sneer right, clench, tongue
    vec4 mouth2;      // lower lip push, corner asymmetry, jaw shift, tremble
    vec4 skin0;       // blush, pallor, sweat, redness round the eyes
    vec4 skin1;       // age, mottling, bruise, vein
    vec4 iris;        // rgb, fibre seed
    vec4 geo;         // eye spacing, eye size, mouth y, face y
    vec4 geo2;        // nose, lips, lid heaviness, brow hair
    vec3 view; float time;
    vec3 tint; float seed;
    vec4 mark;        // dirt, graphite smudge, wear, dead
    vec4 gore;        // blood in the mouth, in either eye, from the nose
};
layout(buffer_reference, scalar) readonly buffer FaceRef { Face f[]; };
layout(push_constant, scalar) uniform PC { FrameRef F; FaceRef R; vec4 rect; uint idx; };
layout(location = 0) in vec2 uv;     // 0..1 across the tile, y down
layout(location = 0) out vec4 oA;
layout(location = 1) out vec4 oB;

float smax(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return max(a, b) + h * h * k * 0.25; }
float smin(float a, float b, float k) { return -smax(-a, -b, k); }
float groove(float d, float w) { return exp(-sq(d / w)); }
float bump2(vec2 p, vec2 r) { return exp(-dot(p / r, p / r)); }

void main() {
    Face f = R.f[idx];
    vec2 P = vec2(uv.x * 30.0 - 15.0, 14.0 - uv.y * 28.0);          // mm, +y up
    float t = f.time, sd = f.seed;
    vec2 p = P - vec2(0.0, f.geo.w);
    vec3 V = normalize(f.view);
    vec2 par = V.xy / max(V.z, 0.35);

    // ---- base rubber
    vec3 skin = vec3(0.80, 0.785, 0.76) * f.tint;
    float fine = fbm(P * 3.1 + sd * 50.0);
    skin *= 0.955 + 0.09 * fine;
    float h = 0.0, rough = 0.50 + 0.12 * vnoise(P * 0.8 + sd * 9.0), cav = 1.0, wet = 0.0, kind = 0.0;

    float eyeW = 4.15 * f.geo.y, eyeH = 3.55 * f.geo.y;
    float my = f.geo.z;
    vec2 m = p - vec2(f.mouth2.z, my);
    float W = 4.7 * (0.72 + 0.45 * f.mouth0.y) * (1.0 - 0.42 * f.mouth0.w);
    float O = f.mouth0.x * 6.2;

    // ---- large forms: cheeks, muzzle, chin, brow bone
    float ck = R.f[idx].lid[0].y * 0.5 + max(f.mouth0.z, 0.0) * 0.7;
    float cx = abs(p.x);
    int sidx = p.x < 0.0 ? 0 : 1;
    h += bump2(vec2(cx - 8.6, p.y + 3.4 - ck * 0.8), vec2(3.6, 3.0)) * (0.42 + 0.5 * ck);
    h += bump2(p - vec2(f.mouth2.z * 0.7, my), vec2(W + 2.6, 4.4 + O * 0.5)) * 0.42;
    h += bump2(m + vec2(0.0, 5.0 + O * 0.75), vec2(3.4, 2.0)) * (0.34 + 0.35 * f.mouth2.x);
    float lineAge = f.skin1.x;

    // ---- nose
    float ny = -1.0 - 0.18 * (f.mouth1.x + f.mouth1.y);
    float bridge = groove(p.x, 1.15) * smoothstep(-2.4, 0.4, p.y - ny + 1.5) * smoothstep(6.5, 1.0, p.y - ny);
    float tip = bump2(p - vec2(0.0, ny - 0.6), vec2(1.75, 1.35));
    float wing = bump2(vec2(cx - 1.55, p.y - ny + 0.9), vec2(0.85, 0.8));
    h += f.geo2.x * (0.45 * bridge + 0.95 * tip + 0.40 * wing);
    float nost = bump2(vec2(cx - 0.82, p.y - ny + 1.45 - 0.12 * cx), vec2(0.42, 0.26) * (1.0 + 0.35 * (f.mouth1.x + f.mouth1.y)));
    h -= nost * 0.75 * f.geo2.x;
    cav *= 1.0 - 0.72 * nost * min(1.0, f.geo2.x * 1.4);

    // ---- expression lines
    float smile = f.mouth0.z;
    [[dont_unroll]] for (int s = 0; s < 2; s++) {
        float sg = s == 0 ? -1.0 : 1.0;
        float sn = s == 0 ? f.mouth1.x : f.mouth1.y;
        // nasolabial fold
        vec2 a = vec2(sg * 2.3, ny - 0.4), b = vec2(sg * (W + 1.25), my + smile * 1.4 - 0.2);
        vec2 q = p - a, d = b - a;
        float u = clamp(dot(q, d) / dot(d, d), 0.0, 1.0);
        float dist = length(q - d * u - vec2(sg * 0.75, 0.55) * sin(u * PI));
        float amt = clamp(0.10 + 0.62 * max(smile, 0.0) + 0.7 * sn + 0.28 * lineAge + 0.35 * f.mouth1.z, 0.0, 1.0) * smoothstep(0.0, 0.2, u) * smoothstep(1.0, 0.75, u);
        h -= groove(dist, 0.34) * 0.42 * amt;
        cav *= 1.0 - 0.36 * groove(dist, 0.42) * amt;
        // brow furrow
        float fur = R.f[idx].brow[s].z;
        float gx = p.x - sg * (0.95 + 0.10 * (p.y - 6.0)) ;
        float gy = smoothstep(2.6, 4.6, p.y) * smoothstep(9.6, 7.6, p.y);
        h -= groove(gx, 0.27) * gy * 0.5 * fur;
        cav *= 1.0 - 0.45 * groove(gx, 0.34) * gy * fur;
    }
    float lift = 0.5 * (R.f[idx].brow[0].x + R.f[idx].brow[1].x) + 0.4 * max(0.0, 0.5 * (R.f[idx].brow[0].y + R.f[idx].brow[1].y));
    for (int i = 0; i < 3; i++) {
        float y0 = 9.4 + float(i) * 1.35 + 0.35 * sin(p.x * 0.35 + float(i) + sd * 20.0) + lift * 0.6;
        float k = clamp(lift * 1.1 + lineAge * 0.55, 0.0, 1.0) * smoothstep(11.5, 6.0, cx);
        h -= groove(p.y - y0, 0.26) * 0.30 * k;
        cav *= 1.0 - 0.27 * groove(p.y - y0, 0.32) * k;
    }
    // age: fine crazing
    if (lineAge > 0.02) {
        float cr = abs(fbm(P * 1.15 + sd * 30.0) - 0.47);
        float c = groove(cr, 0.016) * smoothstep(0.1, 1.0, lineAge);
        h -= c * 0.035;
        cav *= 1.0 - 0.14 * c;
        skin *= mix(vec3(1), vec3(0.90, 0.86, 0.78), lineAge * 0.8);
    }

    // ---- skin colour states
    float pal = f.skin0.y;
    skin = mix(skin, skin * vec3(0.86, 0.93, 0.98), pal);
    float bl = f.skin0.x;
    float blushMap = bump2(vec2(cx - 8.4, p.y + 2.7), vec2(4.2, 2.7)) + 0.65 * bump2(p - vec2(0.0, ny), vec2(2.6, 1.7)) + 0.25 * smoothstep(-6.0, 10.0, p.y) * bl;
    skin = mix(skin, skin * vec3(1.02, 0.50, 0.47), sat(blushMap * bl * (0.8 + 0.35 * fine)));
    float veinN = abs(fbm(vec2(p.x * 0.42 + 3.0, p.y * 0.30) + sd * 13.0) - 0.47);
    float vn = groove(veinN, 0.018) * smoothstep(3.0, 7.5, p.y) * smoothstep(2.0, 5.0, cx) * f.skin1.w;
    h += vn * 0.30;
    skin = mix(skin, vec3(0.50, 0.44, 0.62), vn * 0.5);
    float mot = smoothstep(0.50, 0.64, fbm(P * 0.55 + sd * 70.0)) * f.skin1.y;
    skin = mix(skin, vec3(0.45, 0.50, 0.33), mot * 0.72);
    skin = mix(skin, vec3(0.33, 0.24, 0.40), sat(bump2(vec2(p.x - 5.8 * sign(sd - 0.5), p.y + 1.5), vec2(4.6, 3.6)) * f.skin1.z * (0.7 + 0.5 * fine)) * 0.75);

    // ---- brows: a ridge with short dark strokes
    [[dont_unroll]] for (int s = 0; s < 2; s++) {
        float sg = s == 0 ? -1.0 : 1.0;
        vec2 q = vec2(p.x * sg - f.geo.x, p.y);
        float u = q.x / (eyeW * 1.12);                     // -1 inner .. 1 outer
        vec4 b = R.f[idx].brow[s];
        float yb = 2.6 + eyeH + 1.35 + b.x * 1.9 + b.y * 1.7 * smoothstep(0.5, -1.0, u) - b.y * 0.35 * smoothstep(-0.3, 1.0, u) + (0.55 + b.w * 0.9) * (1.0 - u * u) - 0.65 * smoothstep(0.3, 1.1, u);
        float inU = smoothstep(-1.18, -0.92, u) * smoothstep(1.18, 0.85, u);
        float dy = q.y - yb;
        h += groove(dy, 1.15) * inU * (0.50 + 0.42 * b.z);
        float strokes = vnoise(vec2(q.x * 4.6 + dy * 2.6 * (1.0 + u), dy * 1.1) + sd * 31.0);
        float hair = smoothstep(0.92, 0.25, abs(dy + 0.10) + 0.25 * abs(u) * abs(u)) * inU * smoothstep(0.26, 0.62, strokes);
        skin = mix(skin, vec3(0.075, 0.066, 0.062), hair * f.geo2.w * 0.92);
        rough = mix(rough, 0.7, hair * f.geo2.w * 0.5);
    }

    // ---- eyes
    [[dont_unroll]] for (int s = 0; s < 2; s++) {
        float sg = s == 0 ? -1.0 : 1.0;
        vec2 q = vec2(p.x * sg - f.geo.x, p.y - 2.6);      // +x toward the temple
        vec4 L = R.f[idx].lid[s];
        float swell = R.f[idx].eye[s].w;
        float R_ = eyeW * 1.10, zc = R_ * 0.60;
        float r2 = dot(q, q);
        float ball = r2 < R_ * R_ ? sqrt(R_ * R_ - r2) - zc : -3.0;
        float tt = clamp(q.x / eyeW, -1.25, 1.25), at = abs(tt);
        float shp = pow(max(0.0, 1.0 - pow(at, 2.3)), 0.72);
        float open = L.x * (1.0 - 0.62 * L.w), low = L.y + 0.75 * L.w;
        float yU = mix(-0.34, 0.86 * (1.0 - 0.22 * f.geo2.z), open) * eyeH * shp + L.z * tt * 0.95 * smoothstep(0.0, 0.5, open) - 0.10 * tt * eyeH * 0.25;
        float yL = mix(-0.34, -0.74 + 0.52 * low, smoothstep(0.0, 0.7, open)) * eyeH * shp - 0.10 * tt * eyeH * 0.25;
        yU = max(yU, yL);
        float slope = 1.0 / (1.0 + 0.55 * at);
        float d = max(q.y - yU, yL - q.y) * slope;          // <0 inside the opening
        d = max(d, (at - 1.0) * eyeW);
        float rimW = 0.40;
        // skin wrapped over the ball
        float cover = sqrt(max(sq(R_ + 0.62) - r2, 0.0)) - zc;
        float socket = -0.62 * exp(-r2 / sq(R_ * 1.45)) + swell * 0.9 * exp(-r2 / sq(R_ * 1.3));
        float hs = h + socket;
        if (r2 < sq(R_ + 0.62)) hs = smax(hs, cover + swell * 0.5, 1.1);
        float near = exp(-r2 / sq(R_ * 1.55));
        // lid creases
        float crY = yU + 1.05 + 0.35 * open + 0.2 * f.geo2.z;
        float cr = groove(q.y - crY, 0.24) * smoothstep(1.15, 0.7, at) * (0.35 + 0.65 * open);
        hs -= cr * 0.34;
        float bag = groove(q.y - (yL - 1.25 - 0.3 * low), 0.30) * smoothstep(1.05, 0.55, at) * clamp(0.25 + 0.6 * low + 0.5 * lineAge + 0.5 * f.skin0.w, 0.0, 1.0);
        hs -= bag * 0.26;
        for (int k = 0; k < 3; k++) {                        // crow's feet
            vec2 c = q - vec2(eyeW * 1.05, -0.3 + float(k - 1) * 1.05);
            float l = groove(c.y - c.x * float(k - 1) * 0.36, 0.2) * smoothstep(0.0, 0.5, c.x) * smoothstep(3.0, 1.0, c.x);
            hs -= l * 0.22 * clamp(L.w + 0.6 * lineAge, 0.0, 1.0);
            cav *= 1.0 - 0.22 * l * clamp(L.w + 0.6 * lineAge, 0.0, 1.0);
        }
        float cv = (1.0 - 0.42 * cr) * (1.0 - 0.34 * bag);
        vec3 sk = skin * mix(vec3(1.0), vec3(1.0, 0.70, 0.67), sat(near * (0.10 + 0.85 * f.skin0.w)));
        sk = mix(sk, sk * vec3(0.62, 0.52, 0.66), sat(near * swell * 0.9));
        // wet pink rim
        float rim = smoothstep(rimW, rimW * 0.35, d) * step(0.0, d);
        sk = mix(sk, vec3(0.64, 0.30, 0.275), rim * 0.82);
        float inside = smoothstep(0.045, -0.045, d);

        // the eyeball itself
        vec3 n = vec3(q.x * sg, q.y, sqrt(max(R_ * R_ - r2, 0.01))) / R_;
        vec2 gz = R.f[idx].gaze[s] * vec2(0.62, 0.50);
        vec3 G = normalize(vec3(gz, 1.0));
        vec3 gx = normalize(vec3(1.0, 0.0, -G.x / G.z)), gy = cross(G, gx);
        vec2 loc = vec2(dot(n, gx), dot(n, gy));             // sine of the angle from the pupil axis
        float ir = 0.565;
        vec2 ip = loc + par * 0.075 * smoothstep(ir * 1.05, ir * 0.6, length(loc));   // iris sits below the cornea
        float r = length(ip) / ir, an = atan(ip.y, ip.x);
        float pu = clamp(R.f[idx].eye[s].x, 0.12, 0.92);
        float fib = vnoise(vec2(an * 9.5, r * 2.2) + f.iris.w * 40.0) * 0.6 + vnoise(vec2(an * 24.0, r * 3.5) + 7.0) * 0.4;
        vec3 ic = f.iris.rgb * (0.42 + 1.15 * fib) * mix(0.62, 1.30, smoothstep(pu, 1.0, r) * smoothstep(1.02, 0.72, r) + 0.35 * smoothstep(pu + 0.16, pu, r));
        ic *= smoothstep(1.02, 0.84, r);
        ic = mix(ic, vec3(0.004), smoothstep(pu + 0.045, pu - 0.03, r + 0.02 * (fib - 0.5)));
        ic *= 1.0 + 0.55 * smoothstep(0.2, 1.0, dot(normalize(ip + 1e-4), normalize(vec2(-0.3, -1.0)))) * smoothstep(pu, 1.0, r);   // light focused across the iris
        ic = mix(ic, vec3(0.55, 0.57, 0.60), 0.62 * f.mark.w);
        float red = R.f[idx].eye[s].y;
        vec3 sc = mix(vec3(0.76, 0.735, 0.70), vec3(0.74, 0.62, 0.42), 0.45 * lineAge + 0.4 * f.skin1.y);
        float edge = length(q / vec2(eyeW, eyeH));
        float vr = abs(vnoise(vec2(an * 3.2 + 2.0 * vnoise(loc * 7.0), length(loc) * 5.5) + sd * 20.0 + float(s) * 9.0) - 0.5);
        float veins = groove(vr, 0.045) * smoothstep(0.42, 0.95, length(loc)) * (0.28 + 1.1 * red);
        sc = mix(sc, vec3(0.62, 0.07, 0.05), sat(veins * 0.85));
        sc = mix(sc, vec3(0.70, 0.30, 0.26), sat(red * 0.55 * smoothstep(0.35, 1.0, edge)) + 0.12 * smoothstep(0.7, 1.05, edge));
        vec3 ec = mix(sc, ic, smoothstep(1.03, 0.93, r));
        // nothing left but the socket: x = -1 raw .. -2 closed over
        float hollow = step(R.f[idx].eye[s].x, -0.5), knit = sat(-1.0 - R.f[idx].eye[s].x);
        ec = mix(ec, vec3(0.66, 0.27, 0.25), smoothstep(-eyeW * 0.80, -eyeW * 0.95, q.x));      // caruncle
        // blood gathers along the lower lid and films the white
        float eb = s == 0 ? f.gore.y : f.gore.z;
        ec = mix(ec, vec3(0.27, 0.007, 0.008), sat(eb * (smoothstep(1.5, -0.2, q.y - yL) + 0.75 * smoothstep(0.45, 1.0, edge) * vnoise(q * 1.9 + sd * 5.0))));
        float pulp = vnoise(q * 1.7 + sd * 23.0);
        ec = mix(ec, mix(mix(vec3(0.030, 0.0012, 0.0012), vec3(0.20, 0.010, 0.009), pulp * smoothstep(0.1, 1.0, edge) + 0.25 * pulp), vec3(0.42, 0.24, 0.22) * (0.7 + 0.5 * pulp), knit), hollow);
        // the upper lid shades the ball
        float ao = mix(0.52, 1.0, smoothstep(0.0, 1.10, yU - q.y)) * mix(0.86, 1.0, smoothstep(0.0, 0.5, q.y - yL)) * mix(0.78, 1.0, smoothstep(0.0, 0.9, (1.0 - at) * eyeW));
        float cornea = 0.34 * smoothstep(1.12, 0.35, length(loc) / ir);
        float men = groove(q.y - yL - 0.12, 0.20) * (0.35 + 1.1 * R.f[idx].eye[s].z);
        float eh = mix(ball + cornea + men * 0.32, -2.9 * smoothstep(1.05, 0.25, edge) * (1.0 - 0.75 * knit) + 0.6 * pulp, hollow);

        h = mix(hs, eh, inside);
        skin = mix(sk, ec, inside);
        cav = mix(cav * cv, ao, inside);
        rough = mix(mix(rough, 0.28, rim), mix(0.035, 0.12 + 0.4 * knit, hollow), inside);
        wet = max(wet, max(inside, rim * 0.7));
        kind = mix(kind, 1.0, inside);
        if (inside < 0.5 && open < 0.4) h += groove(d - 0.1, 0.25) * 0.10;
        // tears welling over
        float tr = R.f[idx].eye[s].z;
        float fall = groove(q.x + 0.5 + 0.35 * sin(q.y * 0.9 + sd * 9.0), 0.50 + 0.12 * sin(q.y * 2.3 - t * 2.0)) * smoothstep(yL + 0.3, yL - 0.4, q.y) * smoothstep(0.45, 1.0, tr);
        float bl = groove(q.x - 0.4 + 0.5 * sin(q.y * 0.7 + sd * 11.0), 0.62 + 0.2 * sin(q.y * 1.9)) * smoothstep(yL + 0.4, yL - 0.3, q.y) * smoothstep(0.15, 0.7, eb);
        skin = mix(skin, vec3(0.26, 0.007, 0.008), bl);
        fall = max(fall, bl);
        h += fall * 0.24;
        rough = mix(rough, 0.05, fall);
        wet = max(wet, fall);
    }

    // ---- mouth
    {
        float tm = clamp(m.x / W, -1.3, 1.3), at = abs(tm);
        float shp = pow(max(0.0, 1.0 - pow(at, 2.4)), 0.68);
        float asym = f.mouth2.y * tm;
        float mid = (smile + asym) * 1.9 * (at * at - 0.28) - 0.10;
        float trem = f.mouth2.w * 0.42 * sin(m.x * 3.1 + t * 43.0) * shp;
        float sn = mix(f.mouth1.x, f.mouth1.y, smoothstep(-0.6, 0.6, tm));
        float cl = f.mouth1.z;
        float yT = mid + (O * 0.36 + sn * 1.35 * smoothstep(1.0, 0.4, abs(at - 0.45)) + cl * 0.95) * shp;
        float yB = mid - (O * 0.64 + cl * 0.95) * shp + trem - f.mouth2.x * 0.15 * shp;
        float pout = f.mouth0.w;
        float gap = max(yT - yB, 0.0);
        float d = max(m.y - yT, yB - m.y);
        d = max(d * (1.0 / (1.0 + 0.4 * at)), (at - 1.0) * W);
        float lipW = (1.10 + 0.55 * pout) * (0.6 + 0.6 * f.geo2.y);
        float side = smoothstep(1.16, 0.80, at);
        float up = groove(m.y - yT - lipW * 0.45, lipW * 0.62) * side, lo = groove(yB - m.y - lipW * 0.52, lipW * 0.72) * side;
        float lips = max(up, lo);
        h += (up * (0.40 + 0.55 * pout) + lo * (0.52 + 0.55 * pout + 0.75 * f.mouth2.x)) * (0.45 + 0.7 * f.geo2.y);
        float lipCol = sat(lips * 1.2) * (0.30 + 0.45 * f.geo2.y);
        vec3 lc = mix(skin * vec3(0.93, 0.60, 0.57), skin * vec3(0.74, 0.62, 0.70), pal * 0.8);
        skin = mix(skin, lc, lipCol);
        float lipLines = groove(fract(m.x * 1.45 + 0.35 * vnoise(m * 1.7)) - 0.5, 0.17);
        h -= lipLines * lips * 0.06;
        rough = mix(rough, 0.40, lips * 0.6);
        // closed line, corners
        float seam = groove(m.y - mid - trem * 0.5, 0.20) * smoothstep(1.05, 0.9, at) * smoothstep(0.35, 0.0, gap);
        h -= seam * 0.75;
        cav *= 1.0 - 0.78 * seam;
        float corner = exp(-(sq((at - 1.03) * W) + sq(m.y - mid)) / 0.42);
        h -= corner * 0.45;
        cav *= 1.0 - 0.45 * corner;

        float inside = smoothstep(0.05, -0.05, d) * smoothstep(0.05, 0.22, gap);
        if (inside > 0.0) {
            vec2 mb = m + par * 3.6, mt = m + par * 0.95, mg = m + par * 1.7;
            // throat
            vec3 c = mix(vec3(0.16, 0.018, 0.016), vec3(0.012, 0.001, 0.001), smoothstep(0.0, 2.6, min(yT - mb.y, mb.y - yB) + 0.6));
            c += vec3(0.05, 0.004, 0.004) * vnoise(mb * 1.2);
            float zh = -2.4, ro = 0.16;
            // tongue
            float ty = yB + 0.4 + 0.75 * O * 0.34 + min(f.mouth1.w, 1.0) * 1.3;
            float tg = length((mg - vec2(0.0, mix(yB, ty, 0.35))) / vec2(W * 0.66, max(0.4, ty - yB + 0.3)));
            if (tg < 1.0) {
                float th = sqrt(1.0 - tg * tg);
                vec3 tc = mix(vec3(0.30, 0.055, 0.055), vec3(0.52, 0.155, 0.145), th) * (0.82 + 0.32 * vnoise(mg * 6.5));
                tc *= 1.0 - 0.35 * groove(mg.x + 0.15 * sin(mg.y * 2.0), 0.24);
                float a = smoothstep(1.0, 0.86, tg);
                c = mix(c, tc, a);
                zh = mix(zh, -1.9 + th * 1.1 + 0.07 * vnoise(mg * 7.0), a);
                ro = 0.15;
            }
            // teeth, a little crooked and not all the same size
            float show = max(cl, sat(O * 0.35));
            for (int k = 0; k < 2; k++) {
                bool upr = k == 0;
                float tw = upr ? 1.55 : 1.22;
                float id = floor(mt.x / tw + (upr ? 0.0 : 0.5));
                float fx = (fract(mt.x / tw + (upr ? 0.0 : 0.5)) - 0.5) * tw;
                float rn = hash12(vec2(id + 40.0, float(k) + floor(sd * 97.0)));
                float len = (upr ? 2.15 : 1.55) * (0.82 + 0.34 * rn) * (1.0 - 0.10 * abs(id + 0.5 * (upr ? 1.0 : 0.0))) * (1.0 - 0.45 * lineAge * step(0.55, rn));
                float base_ = upr ? yT + 0.55 - 0.25 * sn : yB - 0.55 + 0.35 * f.mouth2.x;
                float hy = upr ? base_ - mt.y : mt.y - base_;
                float hw = tw * (0.485 - 0.03 * rn) * mix(0.86, 1.0, smoothstep(0.0, len * 0.6, hy));
                vec2 bq = abs(vec2(fx + 0.10 * (rn - 0.5), hy - len * 0.5)) - vec2(hw, len * 0.5) + 0.34;
                float bd = length(max(bq, 0.0)) + min(max(bq.x, bq.y), 0.0) - 0.34;
                float gum = smoothstep(0.62, 0.28, hy + 0.2 * abs(fx));
                float a = smoothstep(0.06, -0.05, bd) * step(abs(id), 4.0);
                vec3 tc = mix(vec3(0.70, 0.655, 0.555), vec3(0.50, 0.42, 0.27), 0.5 * lineAge + 0.35 * rn * lineAge) * (0.93 + 0.10 * rn);
                tc *= mix(0.55, 1.0, smoothstep(0.0, 0.30, -bd));
                tc = mix(tc, vec3(0.46, 0.135, 0.125), gum);
                float dz = -1.05 + 0.42 * (1.0 - sq(fx / hw)) + (upr ? 0.12 : 0.0);
                c = mix(c, tc * mix(0.42, 1.0, smoothstep(0.0, 1.1, upr ? yT - m.y : m.y - yB)), a * step(0.02, show));
                zh = mix(zh, dz, a * step(0.02, show));
                ro = mix(ro, 0.13, a);
            }
            // strings of saliva
            float sv = groove(m.x - W * 0.34 * sin(sd * 60.0) - 0.12 * sin(m.y * 1.5), 0.075) * smoothstep(1.2, 3.2, gap) * R.f[idx].eye[0].z;
            c = mix(c, vec3(0.62, 0.58, 0.56), sv * 0.55);
            zh = mix(zh, -0.3, sv);
            // full of blood: it coats the teeth and stands behind the lower lip
            float gb = f.gore.x, film_ = sat(gb * (0.35 + 1.3 * smoothstep(0.30, 0.72, vnoise(mt * vec2(1.5, 2.3) + sd * 13.0) + 0.35 * gb) + smoothstep(1.6, 0.2, m.y - yB)));
            c = mix(c, vec3(0.25, 0.006, 0.007) * (0.75 + 0.5 * vnoise(mb * 3.0)), film_);
            ro = mix(ro, 0.06, film_);
            float ao = smoothstep(0.0, 0.9, -d) * 0.45 + 0.55;
            h = mix(h, zh, inside);
            skin = mix(skin, c, inside);
            cav = mix(cav, ao * mix(0.45, 1.0, smoothstep(-0.2, 1.4, yT - m.y)), inside);
            rough = mix(rough, ro, inside);
            wet = max(wet, inside * 0.85);
            kind = mix(kind, 2.0, inside);
        }
        // put out at somebody
        if (f.mouth1.w > 1.02) {
            float len = 5.4 * (f.mouth1.w - 1.0), tw = min(W * 0.44, 2.3);
            vec2 q = vec2(m.x - 0.25 * f.mouth2.y * m.y, m.y - yB);
            float r = tw * (1.0 - 0.10 * smoothstep(0.0, -len, q.y));
            float e = length(vec2(q.x, q.y - clamp(q.y, r - len, 0.9))) - r, a = smoothstep(0.10, -0.12, e);
            float th = sqrt(clamp(1.0 - sq(1.0 + e / r), 0.0, 1.0));
            vec3 tc = mix(vec3(0.36, 0.075, 0.075), vec3(0.56, 0.175, 0.165), th) * (0.84 + 0.30 * vnoise(m * 6.5)) * (1.0 - 0.38 * groove(q.x + 0.12 * sin(q.y * 1.7), 0.22) * smoothstep(-len, -len * 0.55, q.y));
            skin = mix(skin, tc, a);
            h = mix(h, 0.9 + 1.5 * th + 0.06 * vnoise(m * 7.0), a);
            cav = mix(cav, mix(0.62, 1.0, smoothstep(0.35, -0.9, q.y)), a);
            rough = mix(rough, 0.13, a);
            wet = max(wet, a * 0.9);
            kind = mix(kind, 2.0, a);
            inside = max(inside, a);
        }
        // blood on the lips, running from the corners
        float ls = sat(f.gore.x * (lips * (0.35 + 0.9 * vnoise(m * 2.4 + 3.0)) + 0.9 * groove(at * W - W * 0.86 + 0.4 * sin(m.y * 1.3 + tm * 4.0), 0.5) * smoothstep(mid + 0.4, mid - 0.5, m.y)));
        skin = mix(skin, vec3(0.27, 0.008, 0.009), ls);
        rough = mix(rough, 0.07, ls);
        wet = max(wet, ls * 0.9);
        // moist inner lip
        float il = smoothstep(0.55, 0.05, abs(d)) * lips * smoothstep(0.02, 0.2, gap);
        rough = mix(rough, 0.12, il * 0.8);
        wet = max(wet, il * 0.6);
    }

    // ---- sweat: a film that lies in patches where the skin is warm, and with much of it a thread or two running down at the temples; no beads
    if (f.skin0.z > 0.01) {
        float sw = f.skin0.z, bare = step(kind, 0.5);
        float film = smoothstep(0.66 - 0.46 * sw, 0.90 - 0.30 * sw, fbm(P * 0.16 + sd * 41.0) + 0.16 * smoothstep(0.50, 0.95, uv.y)) * bare;
        rough = mix(rough, 0.24, film * (0.35 + 0.45 * sw));
        wet = max(wet, film * 0.30 * sw);
        for (int k = 0; k < 2; k++) {
            float at_ = (k == 0 ? 0.10 : 0.90) + 0.07 * (hash12(vec2(sd * 57.0, float(k))) - 0.5), y1 = 0.92 - 0.62 * sw * hash12(vec2(sd * 31.0, float(k) + 5.0));
            float run = groove((uv.x - at_) * 24.0 + 0.55 * vnoise(vec2(P.y * 0.23, sd * 9.0 + float(k))) + 0.16 * vnoise(vec2(P.y * 0.9, sd * 5.0)), 0.42) * smoothstep(y1 - 0.02, y1 + 0.05, uv.y) * smoothstep(0.50, 0.75, sw) * bare;
            h += run * 0.07;
            rough = mix(rough, 0.07, run);
            wet = max(wet, run * 0.7);
        }
    }
    float dirt = smoothstep(0.40, 0.75, fbm(P * 0.75 + sd * 90.0)) * f.mark.x;
    skin = mix(skin, vec3(0.145, 0.115, 0.085), dirt * 0.72 * step(kind, 0.5));
    float gr = smoothstep(0.45, 0.80, fbm(vec2(P.x * 0.35 + P.y * 0.2, P.y * 1.9) + sd * 33.0)) * f.mark.y;
    skin = mix(skin, vec3(0.13, 0.13, 0.14), gr * 0.7 * step(kind, 0.5));

    // fade to the plain body at the tile border
    float bd = min(min(uv.x, 1.0 - uv.x) * 30.0, min(uv.y * 28.0, (1.0 - uv.y) * 28.0));
    h *= smoothstep(0.0, 1.6, bd);
    oA = vec4(sqrt(sat(skin)), sat(cav));
    oB = vec4(h, rough, wet, kind);
}
