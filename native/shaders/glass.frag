#version 460
#ifndef PLAIN
#define TABLES 2
#endif
#include "common.glsl"
#include "prop.glsl"
#include "shade.glsl"
// Clear things: acrylic panels (0; ext.x: sides that run on into another panel, bits -x +x -z +z), fly wings (1), jars (2),
// frosted panels (3). Premultiplied output over what lies behind.
layout(push_constant, scalar) uniform PC { FrameRef F; PVRef M; PIRef A; BoxRef B; };
layout(location = 0) in vec3 P;
layout(location = 1) in vec3 N;
layout(location = 2) in vec3 L;
layout(location = 3) in vec3 kF;
layout(location = 4) in vec3 fF;
layout(location = 5) in vec3 fC;
layout(location = 6) flat in uint I;
layout(location = 7) flat in uint K;
layout(location = 8) in vec2 uv;
layout(location = 9) in vec4 C;
layout(location = 10) in vec3 LN;
layout(location = 0) out vec4 o;
void main() {
    PropI q = A.i[I];
    vec3 v = normalize(F.cam - P), n = normalize(N);
    float face = dot(n, v) < 0.0 ? -1.0 : 1.0;
    n *= face;
    float nv = max(dot(n, v), 0.02);
    vec3 r = reflect(-v, n);
    vec3 light = keyColor(F) * (length(kF) * 0.35 + max(dot(kF, n), 0.0) * 0.4) + fC * length(fF) * 0.4 + shIrradiance(F, n);
    vec3 c = vec3(0);
    float a = 0.0;
    int type = int(q.par.w + 0.5);
    if (type == 1) {
        // wing: clear membrane, dark veins, a hint of interference colour
        float w = uv.x, l = uv.y;
        float vein = 0.0;
        for (int i = 0; i < 5; i++) { float x0 = 0.06 + 0.20 * float(i); vein = max(vein, smoothstep(0.022, 0.006, abs(w - x0 - 0.10 * sin(l * 3.0 + float(i))))); }
        vein = max(vein, smoothstep(0.02, 0.008, abs(l - 0.62 - 0.15 * (w - 0.5))) * step(0.3, w));
        float edge = smoothstep(0.93, 1.0, max(l, abs(w - 0.5) * 2.0));
        vec3 irid = 0.5 + 0.5 * cos(vec3(0.0, 2.1, 4.2) + nv * 9.0 + l * 5.0);
        a = mix(0.16, 0.75, max(vein, edge * 0.7));
        c = light * mix(vec3(0.32, 0.31, 0.29), vec3(0.03, 0.025, 0.02), max(vein, edge)) * a + envSpec(F, inRoom(F, P, r), 0.12) * (0.05 + 0.10 * irid);
        float blur = q.ext.y;
        a *= mix(1.0, 0.30, blur); c *= mix(1.0, 0.30, blur);
    } else {
        vec3 fr = fresnel(nv, vec3(0.042));
        vec3 sp = envSpec(F, inRoom(F, P, r), 0.03) * fr + keySpecular(F, P, r, 0.07) * fr;
        // handling marks catch the light
        float sm = smoothstep(0.52, 0.80, fbm(P * vec3(60.0, 45.0, 60.0))) * 0.6 + smoothstep(0.55, 0.9, vnoise(P * 420.0)) * 0.15;
        float haze = (0.010 + 0.040 * sm * (1.0 + 3.0 * q.par.y)) / max(nv, 0.25);
        c = sp + light * haze;
        a = min(haze * 1.4 + fr.g * 0.8, 1.0);
        if (type == 0 || type == 3) {
            // sawn edges pipe light and glow faintly green
            vec3 sz = vec3(length(vec3(q.r0.x, q.r1.x, q.r2.x)), length(vec3(q.r0.y, q.r1.y, q.r2.y)), length(vec3(q.r0.z, q.r1.z, q.r2.z)));
            float th = min(sz.x, min(sz.y, sz.z));
            float an = dot(abs(LN), vec3(equal(sz, vec3(th))));
            uint on = uint(q.ext.x + 0.5);
            vec4 side = vec4(uvec4(on, on >> 1, on >> 2, on >> 3) & 1u);
            if (an < 0.5) {
                if (dot(side, max(vec4(-LN.x, LN.x, -LN.z, LN.z), 0.0)) > 0.5) discard;
                c = light * vec3(0.42, 0.60, 0.56) * 0.9 + sp; a = 0.72;
            } else {
                vec3 e = (0.5 - abs(L)) * sz;                      // distance to the panel's border
                e.x += L.x < 0.0 ? side.x : side.y; e.z += L.z < 0.0 ? side.z : side.w;
                float b = min(sz.x == th ? 1.0 : e.x, min(sz.y == th ? 1.0 : e.y, sz.z == th ? 1.0 : e.z));
                float rim = smoothstep(0.0016, 0.0, b);
                c += light * vec3(0.40, 0.58, 0.54) * rim * 0.5; a = max(a, rim * 0.5);
            }
            if (type == 3) { c = c * 0.6 + light * vec3(0.50, 0.56, 0.55) * (0.34 + 0.06 * vnoise(P * 900.0)); a = max(a, 0.60); }
            // whatever lies on its floors and runs down its walls
            else {
                int an_ = int(q.ext.z + 0.5);
                vec3 sl, on_ = normalize(N), w = P + F.origin - (an_ == 1 ? F.shove : an_ == 2 ? vec3(F.beside, 0.0, 0.0) : vec3(0.0));
                if (an_ == 3) w = L * sz + q.tint.xyz, on_ = normalize(LN);          // the little room goes where it is carried, and what sticks to it too
                vec4 f = stainAt(F, w, on_, float(an_), sl);
                if (f.r + f.g + f.b + f.a > 0.001) {
                    float br = 0.72 + 0.56 * vnoise(P * 850.0);
                    vec3 body = bloodOver(driedOver(vec3(0.30), f.b * 1.2 * br), f.r * br * 2.4 + 0.02 * sat(f.r * 30.0));
                    body = mix(body, vec3(0.13, 0.105, 0.075), sat(f.a) * 0.6);
                    float cov = max(max(sat(f.r * 30.0) * 0.96, sat(f.b * 1.3 * br) * 0.9), sat(f.a) * 0.45 * br);
                    vec3 wn = normalize(n - face * sl * 0.9), wr = reflect(-v, wn), ws = envSpec(F, inRoom(F, P, wr), 0.03) * fresnel(max(dot(wn, v), 0.02), vec3(0.03));
                    c = mix(c, light * body + ws * sat(f.r * 20.0 + f.g * 10.0) * (face > 0.0 ? 1.0 : 0.25), cov); a = max(a, cov);
                    c += ws * sat(f.g * 10.0);
                }
            }
        } else {
            float rim = pow(1.0 - nv, 2.5);
            c += light * vec3(0.55, 0.62, 0.62) * rim * 0.35; a = max(a, rim * 0.45);
            c *= q.tint.rgb;
        }
    }
    float hz = exp(-F.haze.a * length(P - F.cam));
    vec3 k = max(c * hz * F.exposure, vec3(0));
    o = vec4(k / (1.0 + max(k.r, max(k.g, k.b))), sat(a));
}
