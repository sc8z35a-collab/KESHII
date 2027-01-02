// What lies at any place inside an eraser, read from the one table there is of it (sim/anatomy.cpp), and what that looks like when it has
// just been cut through. The chart in docs/anatomy is drawn with this very file. The file that includes it says how to read the table:
// AN_ID(c, i) the i-th part in cell c or 255, AN_A(i) and AN_B(i) vec4, AN_TISSUE(i), AN_SHAPE(i); AN_ARG and AN_VAL hand the table on, or are empty.
#define T_EYE 0
#define T_NERVE 1
#define T_CORD 2
#define T_STEM 3
#define T_BONE 4
#define T_AIRWAY 5
#define T_ARTERY 6
#define T_VEIN 7
#define T_HEART 8
#define T_GULLET 9
#define T_BRAIN 10
#define T_CEREBELLUM 11
#define T_MOUTH 12
#define T_TONGUE 13
#define T_GLAND 14
#define T_EAR 15
#define T_DIAPHRAGM 16
#define T_BLADDER 17
#define T_URETER 18
#define T_KIDNEY 19
#define T_GALL 20
#define T_PANCREAS 21
#define T_SPLEEN 22
#define T_STOMACH 23
#define T_LIVER 24
#define T_COLON 25
#define T_BOWEL 26
#define T_LUNG 27
#define T_MUSCLE 28
#define T_NONE 29

struct Site {
    int tissue;       // T_NONE: nothing in particular
    float deep;        // mm inside it
    float next;        // mm to the nearest of the others
    vec3 l;            // a tube: across, across, along (mm); a ball: where in it, its surface at 1
    float R;           // a tube: how thick it is there; a ball: its smallest radius
    int id;
};
float anDist(AN_ARG int i, vec3 q, out vec3 l, out float R) {
    vec4 a = AN_A(i), b = AN_B(i);
    int s = AN_SHAPE(i);
    if (s == 1) {
        vec3 ba = b.xyz - a.xyz, pa = q - a.xyz;
        float n = length(ba), h = clamp(dot(pa, ba) / max(n * n, 1e-6), 0.0, 1.0);
        vec3 w = pa - ba * h, t = ba / max(n, 1e-3), e = normalize(cross(t, abs(t.z) < 0.8 ? vec3(0, 0, 1) : vec3(1, 0, 0)));
        R = mix(a.w, b.w, h), l = vec3(dot(w, e), dot(w, cross(t, e)), h * n);
        return length(w) - R;
    }
    if (s == 2) {
        vec3 p = q - a.xyz;
        float i2 = clamp(floor(-p.y / b.y + 0.5), 0.0, b.w - 1.0), y = p.y + i2 * b.y + 0.10 * p.z;
        vec2 e = p.xz / b.xz;
        float n = max(length(e), 1e-3), ring = (n - 1.0) * b.z / max(length(vec2(e.x * b.z / b.x, e.y)) / n, 0.3);
        R = a.w, l = vec3(ring, y, atan(p.z, p.x) * 10.0);
        return length(vec2(ring, y)) - a.w;
    }
    vec3 p = q - a.xyz;
    if (s == 0) { float c = sin(a.w + 1.5707963), k = sin(a.w); p = vec3(c * p.x + k * p.y, -k * p.x + c * p.y, p.z); }
    vec3 e = p / b.xyz, g = e / b.xyz;
    float k0 = length(e), d = k0 < 1e-3 ? -min(b.x, min(b.y, b.z)) : k0 * (k0 - 1.0) / max(length(g), 1e-5);
    l = e, R = min(b.x, min(b.y, b.z));
    return s == 3 ? max(abs(d) - a.w * 0.5, b.w - q.y) : d;
}
Site siteAt(AN_ARG vec3 q) {
    Site s;
    s.tissue = T_NONE, s.deep = 0.0, s.next = 9.0, s.l = vec3(0), s.R = 1.0, s.id = 255;
    int c = int(dot(clamp(floor((q + vec3(15, 0, 8)) / vec3(5, 5, 4)), vec3(0), vec3(5, 13, 3)), vec3(1.0, 6.0, 84.0)) + 0.5);
    float skull = 9.0;
    for (int i = 0; i < 16; i++) {
        int id = AN_ID(c, i);
        if (id == 255) break;
        vec3 l;
        float R, d = anDist(AN_VAL id, q, l, R);
        int t = AN_TISSUE(id);
        if (t == T_BRAIN && s.tissue == T_NONE) skull = d;
        float in_ = d < 0.0 && s.tissue == T_NONE ? 1.0 : 0.0;
        s.l += (l - s.l) * in_, s.R += (R - s.R) * in_, s.next = min(s.next, abs(d) + 100.0 * in_);
        if (in_ > 0.5) s.tissue = t, s.deep = -d, s.id = id;
    }
    if (s.tissue == T_NONE && skull < 1.15 && q.y > 54.7) s.tissue = T_BONE, s.deep = min(skull, 1.15 - skull) , s.l = vec3(q.xz, 0.0), s.R = 0.575, s.id = 254;
    return s;
}
const vec3 BLOOD_A = vec3(0.30, 0.006, 0.008), BLOOD_V = vec3(0.070, 0.003, 0.010);
float anRidge(float n, float w) { float k = (n - 0.5) / w; return exp(-k * k); }
vec3 anMuscle(vec3 p, float seed, out float h) {
    float n2 = vnoise(p * vec3(4.5, 1.1, 4.5) + seed * 5.0), n3 = vnoise(p * 7.0), n4 = vnoise(p * vec3(2.1, 0.7, 2.1) + seed * 3.0);
    vec3 c = mix(vec3(0.19, 0.012, 0.011), vec3(0.45, 0.058, 0.046), n2 * 0.7 + n3 * 0.3);
    float sinew = anRidge(n4, 0.045);
    h = (n2 - 0.5) * 0.75 + (n3 - 0.5) * 0.25 + (n4 - 0.5) * 0.5 - sinew * 0.35;
    return mix(c, vec3(0.56, 0.26, 0.22), sinew * 0.42);
}
// Colour of what has been cut through; w: relief, mm. beat: 0..1 with every pulse.
vec4 tissueAt(Site s, vec3 p, float seed, float beat, out float rough) {
    float n1 = vnoise(p * 1.3 + seed * 9.0), n3 = vnoise(p * 7.0 + seed * 2.0), h = 0.0, a = length(s.l.xy), turn = atan(s.l.y, s.l.x);
    vec3 c = vec3(0.4, 0.06, 0.05);
    int t = s.tissue;
    rough = 0.17 + 0.08 * n3;
    if (t == T_NONE || t == T_MUSCLE) {
        c = anMuscle(p, seed, h);
        // between the organs there is no flesh but fat and thin wet skins
        vec2 e = p.xz / vec2(13.0, 6.2);
        float hollow = t == T_NONE ? smoothstep(1.02, 0.94, length(e)) * smoothstep(2.0, 4.0, p.y) * smoothstep(44.5, 42.5, p.y) : 0.0;
        float lob = vnoise(p * 1.9 + seed * 4.0), web = anRidge(vnoise(p * 1.1 + 7.0), 0.05);
        vec3 fat = mix(vec3(0.62, 0.36, 0.10), vec3(0.72, 0.50, 0.20), lob) * (0.75 + 0.4 * n3);
        fat = mix(fat, vec3(0.42, 0.07, 0.05), web * 0.8);
        c = mix(c, fat, hollow), h = mix(h, (lob - 0.5) * 0.9 - web * 0.3, hollow);
    } else if (t == T_BONE) {
        // hard outside, a red sponge inside; the spine in blocks with a cushion between each two
        float solid = smoothstep(0.42, 0.24, s.deep), pores = vnoise(p * 5.2 + 3.0);
        c = mix(mix(vec3(0.74, 0.60, 0.42), vec3(0.24, 0.022, 0.020), smoothstep(0.52, 0.42, pores)), vec3(0.80, 0.72, 0.56) * (0.9 + 0.2 * n3), solid);
        h = 0.45 * solid + (1.0 - solid) * (0.5 * smoothstep(0.42, 0.55, pores) - 0.25);
        rough = mix(0.30, 0.46, solid);
        if (s.R > 1.0) {
            float k = abs(fract(p.y / 3.4) - 0.5) * 3.4, disc = smoothstep(0.42, 0.34, k);
            c = mix(c, mix(vec3(0.62, 0.62, 0.60), vec3(0.42, 0.36, 0.34), smoothstep(0.3, 0.9, s.deep)), disc), h = mix(h, 0.35, disc);
        }
    } else if (t == T_ARTERY || t == T_VEIN) {
        float w = t == T_ARTERY ? 0.30 : 0.15, k = a / max(s.R, 0.1), full = smoothstep(1.0 - w + 0.05, 1.0 - w - 0.05, k - 0.06 * beat);
        c = mix(t == T_ARTERY ? vec3(0.66, 0.30, 0.25) : vec3(0.40, 0.17, 0.20), t == T_ARTERY ? BLOOD_A : BLOOD_V, full);
        h = mix(0.4, -0.5, full), rough = mix(0.28, 0.06, full);
    } else if (t == T_NERVE) {
        vec2 g = s.l.xy / 0.19;
        g.x += 0.5 * mod(floor(g.y), 2.0);
        float k = length(fract(g) - 0.5);
        c = mix(vec3(0.42, 0.30, 0.16), vec3(0.80, 0.70, 0.42), smoothstep(0.46, 0.34, k)), h = 0.35 * smoothstep(0.5, 0.2, k), rough = 0.32;
    } else if (t == T_CORD || t == T_STEM) {
        vec2 q = s.l.xy / max(s.R, 0.1);
        float grey = max(smoothstep(0.16, 0.10, abs(abs(q.x) - 0.30)) * smoothstep(0.62, 0.52, abs(q.y)), smoothstep(0.13, 0.08, abs(q.y)) * smoothstep(0.34, 0.28, abs(q.x)));
        c = mix(vec3(0.80, 0.70, 0.56), vec3(0.50, 0.32, 0.27), t == T_CORD ? grey : 0.6 * smoothstep(0.35, 0.65, vnoise(p * vec3(3.0, 0.9, 3.0))));
        c = mix(c, vec3(0.62, 0.30, 0.26), smoothstep(0.12, 0.03, s.deep)), h = 0.2 - 0.15 * grey, rough = 0.24;
    } else if (t == T_BRAIN) {
        float n = abs(vnoise(p * 0.62 + seed * 2.0) - 0.5) * 2.6 + 0.12 * (n3 - 0.5), in1 = s.deep;
        float fold = max(n, (in1 - 2.5) * 0.7), q = min(in1, fold);                 // the folds go two and a half millimetres in
        q = min(q, mix(9.0, abs(p.x), smoothstep(60.4, 61.2, p.y)));                // and between the halves lies a cleft
        c = mix(vec3(0.52, 0.27, 0.22), vec3(0.80, 0.66, 0.54), smoothstep(0.50, 0.72, q));
        c = mix(vec3(0.17, 0.02, 0.02), c, smoothstep(0.03, 0.13, q));
        c = mix(c, vec3(0.42, 0.02, 0.02), smoothstep(0.80, 0.86, vnoise(p * 4.2 + 11.0)) * 0.7);                                              // pinpoints of blood
        vec3 v = (vec3(abs(p.x), p.yz) - vec3(1.9, 60.3, -0.9)) / vec3(1.35, 0.75, 3.0);
        float room = smoothstep(1.06, 0.92, length(v));
        vec3 g = (vec3(abs(p.x), p.yz) - vec3(3.0, 58.6, -0.6)) / vec3(1.7, 0.9, 1.7);
        c = mix(c, vec3(0.50, 0.29, 0.24), 0.75 * smoothstep(1.05, 0.9, length(g)));
        c = mix(c, vec3(0.10, 0.035, 0.030), room), h = 0.3 * smoothstep(0.0, 0.3, q) - 0.9 * room, rough = mix(0.26, 0.10, room);
    } else if (t == T_CEREBELLUM) {
        // a tree of white in grey leaves
        float r = length(s.l), leaf = abs(fract(turn * 3.4 + 0.5 * vnoise(p * 1.4)) - 0.5) * 2.0, twig = smoothstep(0.30, 0.12, leaf * r + 0.12 * (n3 - 0.5)) * step(r, 0.86);
        c = mix(vec3(0.46, 0.21, 0.18), vec3(0.80, 0.66, 0.54), max(twig, smoothstep(0.42, 0.30, r)));
        c *= 0.75 + 0.25 * smoothstep(0.02, 0.12, abs(fract(r * 7.0) - 0.5)), h = 0.25 * twig, rough = 0.25;
    } else if (t == T_EYE) {
        float r = 1.0 - s.deep / 2.5;
        vec3 q = s.l;
        c = vec3(0.10, 0.085, 0.075), rough = 0.05, h = -0.2;                        // clear jelly, dark behind it
        c = mix(c, vec3(0.30, 0.055, 0.020), smoothstep(0.80, 0.84, r));
        c = mix(c, vec3(0.80, 0.78, 0.74), smoothstep(0.88, 0.91, r));
        h += 0.5 * smoothstep(0.86, 0.92, r), rough = mix(rough, 0.30, smoothstep(0.86, 0.92, r));
        float lens = length((q - vec3(0, 0, 0.60)) / vec3(0.46, 0.46, 0.24));
        c = mix(c, vec3(0.62, 0.55, 0.36) * (0.8 + 0.2 * sin(lens * 30.0)), smoothstep(1.04, 0.96, lens)), h += 0.45 * smoothstep(1.04, 0.9, lens);
        c = mix(c, vec3(0.10, 0.05, 0.02), smoothstep(0.05, 0.02, abs(q.z - 0.74)) * step(0.22, length(q.xy)) * step(r, 0.9));
    } else if (t == T_EAR) {
        float r = length(s.l.xy + s.l.z * 0.4), coil = abs(fract(turn / 6.2832 + r * 2.4) - 0.5) * 2.0;
        c = mix(vec3(0.16, 0.05, 0.045), vec3(0.78, 0.70, 0.56), smoothstep(0.30, 0.45, coil)), h = 0.5 * smoothstep(0.3, 0.5, coil), rough = 0.3;
    } else if (t == T_AIRWAY) {
        float k = a / max(s.R, 0.1), gap = smoothstep(0.62, 0.55, k);
        c = mix(vec3(0.74, 0.73, 0.68), vec3(0.62, 0.24, 0.21), smoothstep(0.76, 0.70, k));                  // gristle, a pink lining, air
        c = mix(c, vec3(0.045, 0.008, 0.007), gap), h = mix(0.45, -1.2, gap), rough = 0.22;
    } else if (t == T_GULLET || t == T_URETER) {
        float k = a / max(s.R, 0.1) + 0.10 * sin(turn * 6.0), gap = smoothstep(0.34, 0.24, k);
        c = mix(vec3(0.46, 0.12, 0.10), vec3(0.72, 0.40, 0.34), smoothstep(0.62, 0.5, k));
        c = mix(c, t == T_URETER ? vec3(0.50, 0.36, 0.05) : vec3(0.09, 0.012, 0.010), gap), h = mix(0.25, -0.6, gap);
    } else if (t == T_HEART) {
        // four rooms, and round them the strongest muscle there is
        float sq_ = 1.0 - 0.16 * beat, room = 9.0;
        vec3 q = s.l;
        room = min(room, (length((q - vec3(0.30, -0.22, -0.10)) / (vec3(0.30, 0.50, 0.36) * sq_)) - 1.0) * 1.2);
        float right = (length((q - vec3(-0.44, -0.12, 0.30)) / (vec3(0.27, 0.50, 0.34) * sq_)) - 1.0) * 1.1;
        right = min(right, (length((q - vec3(-0.46, 0.56, -0.04)) / vec3(0.27, 0.24, 0.40)) - 1.0) * 1.0);
        room = min(room, (length((q - vec3(0.22, 0.62, -0.26)) / vec3(0.34, 0.20, 0.40)) - 1.0) * 0.9);
        float d = min(room, right) + 0.10 * (vnoise(p * 3.0) - 0.5), fib = vnoise(vec3(dot(p, vec3(0.7, 0.7, 0.0)) * 5.0, dot(p, vec3(-0.7, 0.7, 0.2)) * 1.2, p.z * 4.0));
        c = mix(vec3(0.17, 0.010, 0.010), vec3(0.34, 0.030, 0.026), fib), h = (fib - 0.5) * 0.7;
        c = mix(c, vec3(0.62, 0.36, 0.30), smoothstep(0.13, 0.04, abs(d)) * 0.8);
        c = mix(c, right < room ? BLOOD_V : BLOOD_A * 0.8, smoothstep(0.02, -0.06, d));
        h = mix(h, -0.9, smoothstep(0.02, -0.06, d)), rough = mix(0.20, 0.06, smoothstep(0.02, -0.06, d));
        float fat = smoothstep(0.34, 0.20, s.deep + 0.25 * (n1 - 0.4));
        c = mix(c, vec3(0.72, 0.50, 0.18), fat * 0.9);
    } else if (t == T_LUNG) {
        // froth of the finest bubbles, walls thinner than anything
        float b1 = vnoise(p * 6.5 + seed), b2 = vnoise(p * 13.0), wall = anRidge(vnoise(p * 0.8 + 5.0), 0.035);
        c = mix(vec3(0.62, 0.22, 0.20), vec3(0.24, 0.030, 0.030), smoothstep(0.50, 0.30, b1 * 0.6 + b2 * 0.4));
        c = mix(c, vec3(0.70, 0.40, 0.36), wall * 0.6), c = mix(vec3(0.66, 0.34, 0.31), c, smoothstep(0.04, 0.22, s.deep));
        h = (b1 - 0.5) * 0.9 + (b2 - 0.5) * 0.7, rough = 0.30;
    } else if (t == T_LIVER) {
        float lob = vnoise(p * 2.3 + seed), v = vnoise(p * 0.75 + 21.0);
        c = mix(vec3(0.115, 0.014, 0.010), vec3(0.24, 0.042, 0.024), lob * 0.6 + n3 * 0.4);
        c = mix(c, vec3(0.30, 0.10, 0.06), anRidge(lob, 0.05) * 0.5);
        float hole = smoothstep(0.80, 0.84, v);
        c = mix(c, vec3(0.42, 0.18, 0.13), smoothstep(0.76, 0.80, v)), c = mix(c, BLOOD_V, hole);
        c = mix(vec3(0.30, 0.09, 0.07), c, smoothstep(0.03, 0.14, s.deep)), h = (lob - 0.5) * 0.3 - 0.7 * hole, rough = 0.14;
    } else if (t == T_SPLEEN) {
        float dot_ = smoothstep(0.66, 0.74, vnoise(p * 4.6 + 2.0));
        c = mix(vec3(0.12, 0.007, 0.022), vec3(0.40, 0.20, 0.19), dot_ * 0.75), c = mix(vec3(0.34, 0.14, 0.16), c, smoothstep(0.05, 0.18, s.deep)), h = 0.2 * dot_ + 0.3 * (n3 - 0.5), rough = 0.15;
    } else if (t == T_KIDNEY) {
        float r = length(s.l.xy * vec2(1.0, 0.92)), fan = abs(fract(turn * 1.273 + 0.5) - 0.5) * 2.0, ray = vnoise(vec2(turn * 26.0, r * 3.0));
        vec3 bark = mix(vec3(0.24, 0.030, 0.022), vec3(0.36, 0.070, 0.045), n3), cone = mix(vec3(0.17, 0.014, 0.018), vec3(0.42, 0.10, 0.085), ray);
        float inCone = smoothstep(0.74, 0.68, r) * smoothstep(0.90, 0.78, fan + 0.5 * (0.7 - r));
        c = mix(bark, cone, inCone), h = (n3 - 0.5) * 0.3;
        float pool = smoothstep(0.36, 0.28, r + 0.10 * (fan - 0.5));
        c = mix(c, vec3(0.70, 0.52, 0.30), smoothstep(0.44, 0.36, r + 0.10 * (fan - 0.5))), c = mix(c, vec3(0.46, 0.30, 0.04), pool * 0.8), h -= 0.8 * pool;
        c = mix(vec3(0.58, 0.32, 0.22), c, smoothstep(0.04, 0.16, s.deep));
    } else if (t == T_STOMACH || t == T_BOWEL || t == T_COLON || t == T_BLADDER || t == T_GALL) {
        float w = t == T_STOMACH ? 0.62 : t == T_BOWEL ? 0.42 : t == T_COLON ? 0.42 : t == T_BLADDER ? 0.46 : 0.24, rug = vnoise(p * (t == T_BOWEL ? 4.6 : 2.4) + 9.0);
        float d = s.deep - w - (t == T_BLADDER || t == T_GALL ? 0.08 : 0.42) * (rug - 0.35), open = smoothstep(-0.04, 0.05, d);
        // a thin skin, muscle in two layers, and the folds of the lining
        c = mix(vec3(0.60, 0.30, 0.26), vec3(0.42, 0.080, 0.065), smoothstep(0.06, 0.14, s.deep));
        c = mix(c, t == T_COLON ? vec3(0.64, 0.31, 0.24) : t == T_BLADDER ? vec3(0.66, 0.40, 0.30) : vec3(0.70, 0.27, 0.23), smoothstep(w * 0.55, w * 0.75, s.deep));
        vec3 fill = t == T_STOMACH ? mix(vec3(0.30, 0.17, 0.05), vec3(0.50, 0.36, 0.14), n1) : t == T_BOWEL ? mix(vec3(0.34, 0.20, 0.05), vec3(0.20, 0.10, 0.02), n1) : t == T_COLON ? mix(vec3(0.085, 0.040, 0.012), vec3(0.15, 0.08, 0.025), n3) : t == T_BLADDER ? vec3(0.62, 0.42, 0.045) : vec3(0.045, 0.075, 0.006);
        c = mix(c, fill, open), h = mix(0.3 + 0.3 * rug, -0.6 + 0.25 * n1, open), rough = mix(0.18, t == T_COLON ? 0.42 : t == T_BLADDER || t == T_GALL ? 0.04 : 0.20, open);
    } else if (t == T_PANCREAS || t == T_GLAND) {
        float lob = vnoise(p * 3.1 + 4.0), seam = anRidge(lob, 0.06);
        c = mix(vec3(0.66, 0.36, 0.20), vec3(0.74, 0.50, 0.32), n3), c = mix(c, vec3(0.44, 0.13, 0.09), seam * 0.8), h = 0.4 - 0.6 * seam;
    } else if (t == T_DIAPHRAGM) {
        float tendon = smoothstep(7.0, 4.5, length(p.xz * vec2(0.8, 1.2)));
        c = mix(mix(vec3(0.26, 0.020, 0.018), vec3(0.45, 0.060, 0.048), vnoise(vec2(atan(p.z, p.x) * 30.0, a))), vec3(0.72, 0.56, 0.50), tendon), h = 0.3;
    } else if (t == T_MOUTH) {
        c = mix(vec3(0.58, 0.16, 0.14), vec3(0.040, 0.006, 0.006), smoothstep(0.10, 0.45, s.deep)), h = -1.2 * smoothstep(0.1, 0.45, s.deep);
    } else if (t == T_TONGUE) {
        c = mix(vec3(0.62, 0.22, 0.20), anMuscle(p.yzx, seed, h), smoothstep(0.08, 0.25, s.deep));
    }
    // each of them lies in a skin of its own
    c *= 0.62 + 0.38 * smoothstep(0.0, 0.10, s.deep + (t == T_NONE ? 1.0 : 0.0));
    return vec4(c, h);
}
vec3 tissuePlain(int t) {
    return t == T_BONE || t == T_AIRWAY || t == T_CORD || t == T_NERVE || t == T_EYE || t == T_EAR ? vec3(0.62, 0.52, 0.38) : t == T_BRAIN || t == T_CEREBELLUM || t == T_STEM ? vec3(0.62, 0.40, 0.33)
         : t == T_LUNG ? vec3(0.46, 0.13, 0.12) : t == T_LIVER || t == T_KIDNEY || t == T_SPLEEN || t == T_HEART || t == T_VEIN ? vec3(0.17, 0.022, 0.018) : t == T_BOWEL || t == T_COLON || t == T_STOMACH || t == T_PANCREAS || t == T_GULLET ? vec3(0.48, 0.17, 0.12)
         : t == T_BLADDER || t == T_URETER ? vec3(0.55, 0.36, 0.08) : t == T_MOUTH ? vec3(0.05, 0.008, 0.007) : vec3(0.33, 0.040, 0.033);
}
