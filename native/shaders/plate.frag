#version 460
#include "common.glsl"
#include "shade.glsl"
layout(push_constant, scalar) uniform PC { FrameRef F; };
layout(location = 0) in vec3 P;
layout(location = 0) out vec4 o;
void main() {
    vec3 n = normalize(cross(dFdx(P), dFdy(P)));
    vec3 v = normalize(F.cam - P);
    if (dot(n, v) < 0.0) n = -n;

    // ---- liquids and local dirt live in world-locked patches
    vec4 film = vec4(0, 0, 0, F.age);
    vec2 fg = vec2(0);
    vec3 fu = vec3(1, 0, 0), fv = vec3(0, 0, 1);
    for (int i = 0; i < F.nFilm; i++) {
        vec3 r = P - F.film[i].o;
        vec3 pn = cross(F.film[i].u, F.film[i].v);
        if (abs(dot(r, pn)) > F.film[i].thick || abs(dot(n, pn)) < 0.6) continue;
        vec2 q = vec2(dot(r, F.film[i].u) / F.film[i].w, dot(r, F.film[i].v) / F.film[i].h);
        if (any(lessThan(q, vec2(0.0))) || any(greaterThan(q, vec2(1.0)))) continue;
        vec2 e = smoothstep(vec2(0.0), vec2(0.02), min(q, 1.0 - q));
        vec2 a = F.film[i].rect.xy + q * F.film[i].rect.zw;
        vec2 tx = 1.0 / vec2(textureSize(sampler2D(T2[nonuniformEXT(F.filmTex)], SM[0]), 0));
        vec4 c = texCL(F.filmTex, a, 0.0), cx = texCL(F.filmTex, a + vec2(tx.x, 0), 0.0), cy = texCL(F.filmTex, a + vec2(0, tx.y), 0.0);
        float mmpt = F.film[i].w * 1000.0 / (F.film[i].rect.z / tx.x);
        fg = vec2(cx.r + cx.g - c.r - c.g, cy.r + cy.g - c.r - c.g) / mmpt;
        film = vec4(c.rgb, mix(F.age, c.a, e.x * e.y));
        fu = F.film[i].u; fv = F.film[i].v;
        break;
    }
    float nz = fbm(P * 23.0) * 1.15;
    float age = smoothstep(nz - 0.16, nz + 0.20, film.a * 1.25 - 0.06);

    // ---- path-traced plates, projected from where they were rendered
    vec3 T = vec3(0);
    vec2 L = vec2(0);
    float W = 0.0;
    vec2 nearest = vec2(0);
    float nb = -1e3;
    int ni = 0;
    for (int i = 0; i < F.nPlate; i++) {
        vec4 q = F.plateVP[i] * vec4(P, 1.0);
        if (q.w <= 0.0) continue;
        vec2 uv = q.xy / q.w * 0.5 + 0.5;
        float b = min(min(uv.x, 1.0 - uv.x), min(uv.y, 1.0 - uv.y) * 3.0);
        if (b > nb) nb = b, nearest = uv, ni = i;
        float w = smoothstep(0.0, 0.07, b);
        if (w <= 0.0) continue;
        vec3 c = texC(F.plateTex[i].x, uv).rgb;
        vec2 l = texC(F.plateTex[i].y, uv).rg;
        if (age > 0.003) {
            c = mix(c, texC(F.plateTex[i].z, uv).rgb, age);
            l = mix(l, texC(F.plateTex[i].w, uv).rg, age);
        }
        T += c * w; L += l * w; W += w;
    }
    if (W < 1.0) {
        // beyond them: the window around the same eye, 95 degrees left to 125 right, 50 up to straight down
        vec3 d = normalize(P - F.wideAt);
        vec2 uv = clamp(vec2((atan(d.x, -d.z) * 57.29578 + 95.0) / 220.0, (50.0 - asin(clamp(d.y, -1.0, 1.0)) * 57.29578) / 140.0), 0.001, 0.999);
        float w = 1.0 - W;
        T += w * mix(texCL(F.wideTex.x, uv, 0.0).rgb, texCL(F.wideTex.z, uv, 0.0).rgb, age);
        L += w * mix(texCL(F.wideTex.y, uv, 0.0).rg, texCL(F.wideTex.w, uv, 0.0).rg, age);
        W = 1.0;
        nearest = clamp(nearest, vec2(0.001), vec2(0.999));
    }
    T /= W; L /= W;
    vec2 oc = texC(F.occTex, gl_FragCoord.xy * F.res.zw).rg;
    float k = L.x, e = L.y, r = max(1.0 - k - e, 0.0);
    vec3 light = vec3(k * F.gain.x * oc.x * mix(1.0, oc.y, 0.35) + e * F.gain.y * oc.y + r * F.gain.z * mix(1.0, oc.y, 0.6));
    vec3 c = T * light;

    // ---- blood, water, stains on top
    float any_ = film.r + film.g + film.b;
    if (any_ > 0.0008) {
        vec2 q = vec2(dot(P, fu), dot(P, fv)) * 1000.0;
        float br = 0.72 + 0.56 * vnoise(q * 0.85) + 0.18 * (vnoise(q * 3.1) - 0.5);
        // light falling on this spot, guessed from the blurred plate
        vec3 E = mix(texCL(F.plateTex[ni].x, nearest, 6.0).rgb, texCL(F.plateTex[ni].z, nearest, 6.0).rgb, age) / 0.30;
        c = mix(c, vec3(0.062, 0.0115, 0.0065) * (0.7 + 0.6 * sat(lum(T) / max(lum(E), 1e-4))) * E * light, sat(film.b * 1.2 * br));
        float th = max(film.r * br - 0.0015, 0.0);
        vec3 il = light * E;
        c = c * exp(-BLOOD_SIGMA * th * 2.0) + BLOOD_BODY * (1.0 - exp(-th * 5.0)) * il;
        c *= mix(1.0, 0.66, sat(film.g * 3.5));
        float wet = sat(film.r * 26.0) + sat(film.g * 12.0);
        wet = sat(wet);
        if (wet > 0.01) {
            vec3 wn = normalize(n - (fu * fg.x + fv * fg.y) * 1.3);
            vec3 rd = reflect(-v, wn);
            float nv = max(dot(wn, v), 0.02);
            vec3 fr = fresnel(nv, vec3(0.03));
            float kl = F.gain.x * oc.x;
            c += (envSpec(F, rd, 0.03) * vec3(0.62, 0.52, 0.50) * oc.y + keySpecular(F, P, rd, 0.07) * kl / max(F.gain.x, 0.001)) * fr * wet;
        }
    }
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * min(length(P - F.cam), 6.0)));
    o = vec4(pack(c, F.exposure), 1.0);
}
