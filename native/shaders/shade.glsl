// Forward lighting shared by every real-time object.
struct Surf {
    vec3 p, n, v;
    vec3 alb;
    float rough, f0, metal;
    float ao;          // large-scale occlusion
    float cav;         // small-scale cavity
    float wet;         // clear liquid film on top
    vec3 wrap;         // subsurface wrap per channel
    vec3 trans;        // light leaking through from behind
    float eye;         // eyeball: keeps a catchlight below the upper lid
};
vec3 wrapDiffuse(vec3 F, vec3 n, vec3 w, vec3 trans) {
    float m = length(F);
    if (m < 1e-6) return vec3(0);
    float c = dot(F, n) / m;
    vec3 a = max((vec3(c) + w) / (1.0 + w), vec3(0));
    return m * (a * a * (1.0 - w * 0.4) / (1.0 - w * 0.4 * a) + trans * sq(max(0.35 - c * 0.65, 0.0)));
}
// Vertex-rate vector irradiance: key lights (shadowed) and fill.
void vertexLight(FrameRef F, vec3 p, out vec3 key, out vec3 fill, out vec3 fillC) {
    key = fill = fillC = vec3(0);
    if (F.sunOn > 0.5) key += F.sunDir * (lum(F.sunCol) * sunSeen(F, p, F.sunDir));
    for (int i = 0; i < F.nRect; i++) {
        vec3 f = rectF(F.rect[i], p);
        float l = lum(F.rect[i].rad);
        if (F.rect[i].key > 0.5) key += f * l;
        else {
            fill += f * l;
            fillC += F.rect[i].rad * length(f);
        }
    }
    for (int i = 0; i < F.nPoint; i++) {
        vec3 d = F.ptPos[i].xyz - p;
        float r2 = dot(d, d) + sq(F.ptPos[i].w);
        vec3 f = d * inversesqrt(r2) / (r2 * PI);
        fill += f * lum(F.ptCol[i].rgb);
        fillC += F.ptCol[i].rgb * length(f);
    }
    float s = lum(fillC);
    fillC = s > 1e-6 ? fillC / s : vec3(0);
}
vec3 keySpecular(FrameRef F, vec3 p, vec3 r, float rough) {
    vec3 s = vec3(0);
    for (int i = 0; i < F.nRect; i++)
        if (F.rect[i].key > 0.5) s += F.rect[i].rad * rectSpec(F.rect[i], p, r, rough);
    return s;
}
// The mirror image of the sun, spread by the roughness (GGX); `lit`: strength of the key light here, tells whether the sun arrives.
vec3 sunSpecular(FrameRef F, vec3 n, vec3 v, float rough, float lit) {
    if (F.sunOn < 0.5) return vec3(0.0);
    vec3 h = normalize(v + F.sunDir);
    float a = max(rough * rough, 0.012), nh = max(dot(n, h), 0.0), d = nh * nh * (a * a - 1.0) + 1.0, nl = max(dot(n, F.sunDir), 0.0);
    return F.sunCol * min(a * a / (d * d * 4.0 * max(0.35, dot(v, h) * dot(v, h))), 60.0) * nl * sat(lit / max(lum(F.sunCol), 1e-4));
}
vec3 keyColor(FrameRef F) { return F.keyCol; }
vec3 shade(FrameRef F, Surf s, vec3 kF, vec3 fF, vec3 fC, vec3 kC, float shadow) {
    float nv = max(dot(s.n, s.v), 0.02);
    vec3 r = reflect(-s.v, s.n), q = inRoom(F, s.p, r);
    vec3 dif = kC * wrapDiffuse(kF, s.n, s.wrap, s.trans) * shadow;
    dif += fC * wrapDiffuse(fF, s.n, s.wrap, s.trans) * mix(1.0, s.ao, 0.5);
    dif += shIrradiance(F, s.n) * s.ao;
    // occluded white rubber keeps some warmth instead of going grey
    vec3 cav = mix(vec3(s.cav), pow(vec3(max(s.cav, 1e-3)), vec3(0.75, 1.0, 1.05)), 0.8);
    vec3 c = s.alb * (1.0 - s.metal) * dif * cav;
    vec3 f0 = mix(vec3(s.f0), s.alb, s.metal);
    float so = sat(pow(nv + s.ao * s.cav, 2.0) - 1.0 + s.ao * s.cav);
    vec2 ab = envBrdf(nv, s.rough);
    vec3 spec = envSpec(F, q, s.rough) * (f0 * ab.x + ab.y) * so;
    spec += keySpecular(F, s.p, r, s.rough) * fresnel(nv, f0) * shadow * s.cav;
    spec += sunSpecular(F, s.n, s.v, s.rough, length(kF)) * fresnel(nv, f0) * shadow * s.cav;
    if (s.wet > 0.001) {
        // a clear film: sharp reflections, slightly darker base
        vec3 fr = fresnel(nv, vec3(0.028));
        vec3 rk = s.eye > 0.5 ? normalize(r + vec3(0, 0.62, 0)) : r;
        vec3 co = envSpec(F, q, 0.045) * fr * so + keySpecular(F, s.p, rk, 0.09) * fr * mix(shadow, 0.35 + 0.65 * shadow, s.eye);
        c = mix(c, c * 0.90, s.wet);
        spec = mix(spec, spec * 0.35, s.wet);
        spec += co * s.wet;
    }
    return c + spec;
}
// Tone range is limited before the MSAA resolve so that highlights do not alias.
vec3 pack(vec3 c, float exposure) { c = max(c * exposure, vec3(0)); return c / (1.0 + max(c.r, max(c.g, c.b))); }
// The same for whatever only gives back the light that falls on it: rubber, skin, cloth, paper. However strong the lamp, it stays below what
// spreads as a glow (bloom.frag), and it bends into the light instead of being cut off: colour and relief remain visible.
vec3 lit(vec3 c, float exposure) {
    c = max(c * exposure, vec3(0));
    float m = max(c.r, max(c.g, c.b)), k = 1.0 + max(m - 0.8, 0.0) * 0.55;
    return pack(c / k, 1.0);
}
vec3 unpack(vec3 c) { return c / max(1.0 - max(c.r, max(c.g, c.b)), 1.0 / 512.0); }
// The plainest stand-in, for a driver that refuses everything finer: a colour, the lamps and the light of the room.
vec4 plain(FrameRef F, vec3 p, vec3 n, vec3 alb, vec3 kF, vec3 fF, vec3 fC, float a) {
    vec3 c = alb * 0.7 * (keyColor(F) * (max(dot(kF, n), 0.0) * 0.8 + length(kF) * 0.1) + shIrradiance(F, n) + fC * (length(fF) * 0.4));
    return vec4(lit(c, F.exposure), a);
}
