// What a cut lays open: whatever lies there (anatomy.glsl), under a rubber skin. p: rest space mm. Returns colour, w: relief mm; rough out.
#define AN_ARG FrameRef F,
#define AN_VAL F,
#define AN_ID(c, i) int(F.anatCell[int(float(c) * 16.0) + (i)].id)
#define AN_A(i) vec4(F.anatPart[i].a, F.anatPart[i].ra)
#define AN_B(i) vec4(F.anatPart[i].b, F.anatPart[i].rb)
#define AN_TISSUE(i) int(F.anatPart[i].tissue)
#define AN_SHAPE(i) int(F.anatPart[i].shape)
#include "anatomy.glsl"
vec4 flesh(FrameRef F, vec3 p, float seed, float beat, float fresh, out float rough) {
    float rim = min(min(15.0 - abs(p.x), 8.0 - abs(p.z)), min(p.y, 70.0 - p.y));
    Site s = siteAt(F, p);
#ifdef LITE
    vec4 r = vec4(tissuePlain(s.tissue) * (0.75 + 0.5 * vnoise(p * vec3(4.5, 1.1, 4.5))), 0.0);
    rough = 0.2;
#else
    vec4 r = tissueAt(s, p, seed, beat, rough);
    r = vec4(mix(r.rgb, tissuePlain(s.tissue), 0.55 * smoothstep(0.08, 0.40, max(length(ddx3(p)), length(ddy3(p))))), r.w);      // fibres finer than a pixel
#endif
    float n1 = vnoise(p * 1.3 + seed * 9.0);
    vec3 c = r.rgb * (0.80 + 0.32 * smoothstep(0.25, 0.7, n1));                    // it is never dry in there
    // rubber skin, then a pink quick under it
    float sk = 1.15 + 0.35 * (n1 - 0.5), inner = s.tissue == T_EYE || s.tissue == T_MOUTH ? 0.0 : 1.0;
    c = mix(c, vec3(0.62, 0.23, 0.20) * (0.85 + 0.3 * vnoise(p * 7.0)), smoothstep(sk + 0.75, sk + 0.20, rim) * inner);
    float k = smoothstep(sk + 0.12, sk - 0.12, rim) * inner;
    c = mix(c, vec3(0.76, 0.70, 0.66) * mix(vec3(1), vec3(0.92, 0.55, 0.50), 0.55 * fresh * vnoise(p * 2.2)), k);
    rough = mix(rough, 0.42, k);
    // drying: darker, browner, matt
    c = mix(c * vec3(0.42, 0.40, 0.42) + vec3(0.012, 0.006, 0.003), c, 0.30 + 0.70 * fresh);
    rough = mix(0.62, rough, fresh);
    return vec4(c, mix(r.w, 0.55, k));
}
