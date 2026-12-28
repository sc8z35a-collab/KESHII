// What is inside an eraser. p: rest space mm. Returns colour, w: relief mm; rough out.
float ell(vec3 p, vec3 c, vec3 r) { vec3 q = (p - c) / r; float l = length(q); return (l - 1.0) * min(r.x, min(r.y, r.z)); }
vec4 flesh(vec3 p, float seed, float beat, float fresh, out float rough) {
    float rim = min(min(15.0 - abs(p.x), 8.0 - abs(p.z)), min(p.y + 0.0, 70.0 - p.y));
    float n1 = vnoise(p * 1.3 + seed * 9.0), n2 = vnoise(p * vec3(4.5, 1.1, 4.5) + seed * 5.0), n3 = vnoise(p * 7.0);
    // muscle with fibres running along the body
    vec3 c = mix(vec3(0.23, 0.018, 0.016), vec3(0.43, 0.062, 0.05), n2 * 0.75 + n3 * 0.25);
    float h = (n2 - 0.5) * 0.55 + (n3 - 0.5) * 0.2;
    rough = 0.22;
    float edge = 9.0;
    vec3 q = p + (vec3(n1, vnoise(p * 1.1 + 4.0), vnoise(p * 1.2 + 8.0)) - 0.5) * 1.6;
    // spine: pale cartilage rod with a dark core
    float d = length(q.xz - vec2(0.0, -4.7)) - 1.45;
    if (d < 0.0) { c = mix(vec3(0.62, 0.52, 0.42), vec3(0.30, 0.05, 0.04), smoothstep(-0.8, -1.2, d)); h = 0.55; rough = 0.25; }
    edge = min(edge, abs(d));
    // brain
    d = ell(q, vec3(0, 58.5, -1.6), vec3(9.4, 6.6, 4.3));
    if (d < 0.0) {
        float g = abs(sin(q.x * 1.25 + 2.4 * vnoise(q * 0.55)) * sin(q.y * 1.1 + 2.6 * vnoise(q * 0.5 + 9.0)));
        c = mix(vec3(0.34, 0.10, 0.09), vec3(0.62, 0.34, 0.30), smoothstep(0.03, 0.35, g));
        h = 0.5 * smoothstep(0.0, 0.4, g) + 0.2; rough = 0.16;
    }
    edge = min(edge, abs(d));
    // lungs
    d = min(ell(q, vec3(-7.6, 39.5, -0.4), vec3(4.4, 8.2, 4.4)), ell(q, vec3(7.8, 39.5, -0.4), vec3(4.2, 8.2, 4.4)));
    if (d < 0.0) { float s = vnoise(q * 3.4); c = mix(vec3(0.42, 0.115, 0.115), vec3(0.66, 0.31, 0.29), s); h = 0.35 + 0.3 * s; rough = 0.3; }
    edge = min(edge, abs(d));
    // heart
    float k = 1.0 + 0.10 * beat;
    d = ell(q, vec3(1.6, 37.6, 1.2), vec3(3.9, 4.6, 3.5) * k);
    if (d < 0.0) {
        c = mix(vec3(0.30, 0.010, 0.012), vec3(0.50, 0.035, 0.03), n2);
        if (d < -1.5) c = vec3(0.075, 0.002, 0.003);           // chambers
        h = d < -1.5 ? -0.7 : 0.75; rough = 0.12;
    }
    edge = min(edge, abs(d));
    // liver and stomach
    d = ell(q, vec3(5.6, 26.8, -0.2), vec3(7.2, 4.4, 4.9));
    if (d < 0.0) { c = mix(vec3(0.150, 0.026, 0.020), vec3(0.235, 0.05, 0.035), n1); h = 0.5; rough = 0.12; }
    edge = min(edge, abs(d));
    d = ell(q, vec3(-5.6, 24.6, 0.6), vec3(6.2, 4.8, 4.2));
    if (d < 0.0) { c = mix(vec3(0.60, 0.27, 0.235), vec3(0.20, 0.075, 0.035), smoothstep(-0.9, -1.25, d)); h = d < -1.2 ? -0.5 : 0.5; rough = 0.15; }
    edge = min(edge, abs(d));
    // coiled gut
    if (q.y < 19.5 && q.y > 2.0) {
        vec2 g = vec2(q.x + 1.7 * sin(q.z * 0.8 + seed * 7.0), q.z * 1.05 + 0.5 * q.y + 1.0 * sin(q.x * 0.62));
        vec2 ce = vec2(floor(g.x / 3.7), floor(g.y / 3.5)), f = vec2(g.x - (ce.x + 0.5) * 3.7, g.y - (ce.y + 0.5) * 3.5);
        d = length(f) - 1.62;
        if (d < 0.0 && rim > 1.4) {
            c = mix(vec3(0.68, 0.33, 0.28), vec3(0.50, 0.17, 0.14), vnoise(q * 1.7));
            if (d < -1.02) c = vec3(0.16, 0.055, 0.025);
            h = sqrt(max(0.0, 1.0 - sq((d + 1.62) / 1.62))) * 1.1 - (d < -1.02 ? 0.8 : 0.0);
            rough = 0.10;
        }
        edge = min(edge, abs(d));
    }
    c *= 1.0 - 0.55 * exp(-sq(edge / 0.22));
    h -= 0.35 * exp(-sq(edge / 0.25));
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
