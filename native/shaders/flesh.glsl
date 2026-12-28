// What a cut lays open: raw, wet muscle under a rubber skin, with the mouths of a few vessels. p: rest space mm. Returns colour, w: relief mm; rough out.
vec4 flesh(vec3 p, float seed, float beat, float fresh, out float rough) {
    float rim = min(min(15.0 - abs(p.x), 8.0 - abs(p.z)), min(p.y + 0.0, 70.0 - p.y));
    float n1 = vnoise(p * 1.3 + seed * 9.0), n2 = vnoise(p * vec3(4.5, 1.1, 4.5) + seed * 5.0), n3 = vnoise(p * 7.0), n4 = vnoise(p * vec3(2.1, 0.7, 2.1) + seed * 3.0);
    // fibres in bundles, running along the body, pale sinew between them
    vec3 c = mix(vec3(0.19, 0.012, 0.011), vec3(0.45, 0.058, 0.046), n2 * 0.7 + n3 * 0.3);
    float h = (n2 - 0.5) * 0.75 + (n3 - 0.5) * 0.25 + (n4 - 0.5) * 0.5;
    float sinew = exp(-sq((n4 - 0.5) / 0.045)) * smoothstep(1.6, 3.2, rim);
    c = mix(c, vec3(0.56, 0.26, 0.22), sinew * 0.42);
    h -= sinew * 0.35;
    // vessels, brimming with every beat
    vec2 g = p.xz * vec2(0.17, 0.22) + vec2(seed * 7.0, 0.35 * sin(p.y * 0.21 + seed * 11.0)), ci = floor(g);
    vec2 o = 0.28 + 0.44 * hash22(ci + 5.0);
    float d = length((g - ci - o) / vec2(0.17, 0.22)) - (0.42 + 0.28 * hash12(ci + 2.0)) * (1.0 + 0.18 * beat);
    float ves = step(0.45, hash12(ci + 9.0)) * smoothstep(1.8, 2.6, rim);
    c = mix(c, vec3(0.50, 0.15, 0.13), ves * smoothstep(0.42, 0.14, abs(d)) * 0.8);
    c = mix(c, vec3(0.085, 0.002, 0.003), ves * smoothstep(0.05, -0.12, d));
    h += ves * (0.35 * smoothstep(0.45, 0.1, abs(d)) - 0.8 * smoothstep(0.05, -0.15, d));
    rough = 0.17 + 0.08 * n3;
    // it is never dry in there
    c *= 0.72 + 0.42 * smoothstep(0.25, 0.7, n1);
    // rubber skin, then a pink quick under it
    float sk = 1.15 + 0.35 * (n1 - 0.5);
    c = mix(c, vec3(0.62, 0.23, 0.20) * (0.85 + 0.3 * n3), smoothstep(sk + 0.85, sk + 0.25, rim));
    float r = smoothstep(sk + 0.12, sk - 0.12, rim);
    c = mix(c, vec3(0.76, 0.70, 0.66) * mix(vec3(1), vec3(0.92, 0.55, 0.50), 0.55 * fresh * vnoise(p * 2.2)), r);
    h = mix(h, 0.55, r);
    rough = mix(rough, 0.42, r);
    // drying: darker, browner, matt
    c = mix(c * vec3(0.42, 0.40, 0.42) + vec3(0.012, 0.006, 0.003), c, 0.30 + 0.70 * fresh);
    rough = mix(0.62, rough, fresh);
    return vec4(c, h);
}
