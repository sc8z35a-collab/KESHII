// What a cut lays open: rubber all the way through, soaked with blood. No organs, no bones (REQUIREMENTS 694): an eraser with a will of its own, and red
// blood in it. p: rest space mm. Returns colour, w: relief mm; rough out.
vec4 flesh(FrameRef F, vec3 p, float seed, float beat, float fresh, out float rough) {
    float rim = min(min(15.0 - abs(p.x), 8.0 - abs(p.z)), min(p.y, 70.0 - p.y));
    // the crumb of torn rubber: coarse lumps, and a fine grain between them
    float n1 = vnoise(p * 0.55 + seed * 9.0), n2 = vnoise(p * 2.3 + seed * 5.0);
#ifdef LITE
    float n3 = 0.5;
#else
    float n3 = vnoise(p * 7.0);
#endif
    float pool = smoothstep(0.30, 0.72, n1 + 0.25 * (n2 - 0.5));           // it stands in the hollows
    vec3 c = mix(vec3(0.40, 0.030, 0.026), vec3(0.20, 0.008, 0.009), pool) * (0.86 + 0.28 * n2);
    rough = mix(0.34, 0.10, pool);
    float relief = 0.55 * n2 * (1.0 - 0.7 * pool) + 0.22 * n3;
    // toward the outside the blood gets less: pink, then the pale rubber of the skin
    float sk = 1.15 + 0.35 * (n1 - 0.5);
    c = mix(c, vec3(0.60, 0.20, 0.175) * (0.85 + 0.3 * n3), smoothstep(sk + 1.3, sk + 0.20, rim));
    float k = smoothstep(sk + 0.12, sk - 0.12, rim);
    c = mix(c, vec3(0.76, 0.70, 0.66) * mix(vec3(1), vec3(0.92, 0.55, 0.50), 0.55 * fresh * n2), k);
    rough = mix(rough, 0.42, k);
    // drying: darker, browner, matt
    c = mix(c * vec3(0.42, 0.40, 0.42) + vec3(0.012, 0.006, 0.003), c, 0.30 + 0.70 * fresh);
    rough = mix(0.62, rough, fresh);
    return vec4(c, mix(relief, 0.55, k));
}
