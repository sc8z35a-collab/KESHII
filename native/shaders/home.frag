#version 460
#include "common.glsl"
#include "shade.glsl"
// The room at home: a panorama taken from inside the tank, and the desk top from straight above.
layout(push_constant, scalar) uniform PC { FrameRef F; };
layout(location = 0) in vec3 P;
layout(location = 0) out vec4 o;
void main() {
    vec3 at = vec3(F.plateVP[0][0].xyz), desk = vec3(F.plateVP[0][1].xyz);      // desk: width, depth, height
    vec3 n = normalize(cross(dFdx(P), dFdy(P))), v = normalize(F.cam - P);
    if (dot(n, v) < 0.0) n = -n;
    bool below = F.cam.y < desk.z + 0.001;
    // seen from underneath, the desk steps aside
    if (below && P.y < desk.z + 0.0012 && all(lessThan(abs(P.xz), desk.xy * 0.5 + 0.004))) discard;
    vec3 T;
    vec2 L;
    vec2 dq = P.xz / desk.xy + 0.5;
    vec3 d = P - at;
    float lon = atan(d.x, -d.z), lat = asin(clamp(d.y / max(length(d), 1e-6), -1.0, 1.0));
    vec2 uv = vec2(lon / (2.0 * PI) + 0.5, 0.5 - lat / PI);
    vec2 gx = dFdx(uv), gy = dFdy(uv);
    gx.x -= round(gx.x); gy.x -= round(gy.x);
    T = textureGrad(sampler2D(T2[nonuniformEXT(F.plateTex[0].x)], SM[1]), uv, gx, gy).rgb;
    L = textureGrad(sampler2D(T2[nonuniformEXT(F.plateTex[0].y)], SM[1]), uv, gx, gy).rg;
    // what the desk hid from the camera under it is only dimly lit floor
    if (P.y < desk.z - 0.001) {
        vec3 hit = at + d * ((desk.z - at.y) / min(d.y, -1e-4));
        vec2 e = desk.xy * 0.5 - abs(hit.xz);
        float under = smoothstep(-0.01, 0.03, min(e.x, e.y));
        T = mix(T, vec3(0.020, 0.016, 0.013), under);
        L = mix(L, vec2(0.05, 0.85), under);
    }
    vec4 film = vec4(0);
    vec2 fg = vec2(0);
    vec3 fu = vec3(1, 0, 0), fv = vec3(0, 0, 1);
    if (abs(P.y - desk.z) < 0.002 && all(greaterThan(dq, vec2(0.0))) && all(lessThan(dq, vec2(1.0))) && n.y > 0.7) {
        vec2 ex = dFdx(dq), ey = dFdy(dq);
        T = textureGrad(sampler2D(T2[nonuniformEXT(F.plateTex[0].z)], SM[0]), dq, ex, ey).rgb;
        L = textureGrad(sampler2D(T2[nonuniformEXT(F.plateTex[0].w)], SM[0]), dq, ex, ey).rg;
        if (F.nFilm > 4) {
            vec3 r = P - F.film[4].o;
            vec2 q = vec2(dot(r, F.film[4].u) / F.film[4].w, dot(r, F.film[4].v) / F.film[4].h);
            if (all(greaterThan(q, vec2(0.0))) && all(lessThan(q, vec2(1.0)))) {
                vec2 a = F.film[4].rect.xy + q * F.film[4].rect.zw;
                vec2 tx = 1.0 / vec2(textureSize(sampler2D(T2[nonuniformEXT(F.filmTex)], SM[0]), 0));
                vec4 c = texCL(F.filmTex, a, 0.0), cx = texCL(F.filmTex, a + vec2(tx.x, 0), 0.0), cy = texCL(F.filmTex, a + vec2(0, tx.y), 0.0);
                float mmpt = F.film[4].w * 1000.0 / (F.film[4].rect.z / tx.x);
                fg = vec2(cx.r + cx.g - c.r - c.g, cy.r + cy.g - c.r - c.g) / mmpt;
                film = c;
            }
        }
    }
    vec2 oc = texC(F.occTex, gl_FragCoord.xy * F.res.zw).rg;
    float k = L.x, e = L.y, r = max(1.0 - k - e, 0.0);
    vec3 light = vec3(k * F.gain.x * oc.x * mix(1.0, oc.y, 0.35) + e * F.gain.y * oc.y + r * F.gain.z * mix(1.0, oc.y, 0.6));
    vec3 c = T * light;
    if (film.r + film.g + film.b + film.a > 0.0008) {
        vec2 q = P.xz * 1000.0;
        float br = 0.72 + 0.56 * vnoise(q * 0.85) + 0.18 * (vnoise(q * 3.1) - 0.5);
        vec3 E = texCL(F.plateTex[0].z, dq, 6.0).rgb / 0.30 * light;
        c = mix(c, vec3(0.062, 0.0115, 0.0065) * E, sat(film.b * 1.2 * br));
        c = mix(c, vec3(0.10, 0.09, 0.08) * E, sat(film.a * br) * 0.55);
        float th = max(film.r * br - 0.0015, 0.0);
        c = c * exp(-BLOOD_SIGMA * th * 2.0) + vec3(0.058, 0.0016, 0.0015) * (1.0 - exp(-th * 5.0)) * E;
        c *= mix(1.0, 0.66, sat(film.g * 3.5));
        float wet = sat(sat(film.r * 26.0) + sat(film.g * 12.0));
        if (wet > 0.01) {
            vec3 wn = normalize(n - (fu * fg.x + fv * fg.y) * 1.3);
            vec3 rd = reflect(-v, wn);
            vec3 fr = fresnel(max(dot(wn, v), 0.02), vec3(0.03));
            c += (envSpec(F, rd, 0.06) * oc.y + keySpecular(F, P, rd, 0.10) * oc.x) * fr * wet;
        }
    }
    c = mix(c, F.haze.rgb, 1.0 - exp(-F.haze.a * min(length(P - F.cam), 6.0)));
    o = vec4(pack(c, F.exposure), 1.0);
}
