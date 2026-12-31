#include "sim/eraser.h"

using namespace mind;

float seedFloat(uint64_t seed) { return Rng(seed ^ 0x51ed27).f(); }

void Eraser::birth(int id_, uint64_t seed_, int pattern, float quality) {
    *this = Eraser{};
    id = id_, seed = seed_;
    Rng r(seed);
    mind.birth(seed, r.chance(0.08f)), mind.self = id_;
    // ---- how well the machine worked that moment
    float luck = r.f();
    float base = luck < 0.10f ? r.range(0.05f, 0.30f) : luck < 0.36f ? r.range(0.30f, 0.55f) : luck < 0.80f ? r.range(0.52f, 0.80f) : r.range(0.78f, 0.97f);
    base = sat(base + (quality - 0.6f) * 0.5f);
    auto q = [&] { return sat(base + 0.13f * r.normal()); };
    shape = q(), tough = q(), pull = q(), pure = q();
    float bad = 1 - shape;
    mouldDef = {0.12f + 1.9f * bad * bad * bad * 1.6f, 0.02f * r.normal() + 0.16f * bad * bad * r.range(-1, 1), 0.02f * r.normal(), 0};
    if (bad > 0.35f && r.chance(0.55f)) mouldDef.w = r.range(-1, 1) * 8 * bad;
    int chips = bad > 0.55f ? 1 + r.below(3) : bad > 0.3f ? r.below(2) : 0;
    for (int i = 0; i < chips; i++) {
        Nick& n = nick[size_t(i)];
        n.c = {r.chance(0.5f) ? 15.f : -15.f, r.range(4, 68), r.chance(0.5f) ? 8.f : -8.f};
        if (std::fabs(n.c.y - 56) < 12) n.c.y = r.chance(0.5f) ? 70 : r.range(5, 40);
        n.r = r.range(2.5f, 4 + 5 * bad), n.raw = 0;
    }
    for (auto& a : arm) a.len = 1 + 0.05f * r.normal();
    if (bad > 0.72f && r.chance(0.35f)) {                       // born without a hand
        Limb& a = arm[size_t(r.below(2))];
        a.cut = a.stump = r.range(0.25f, 0.7f), a.healed = 1, a.fresh = 0, a.days = 1e9f;
    }
    grey = pure < 0.35f ? r.range(0, 0.12f) : 0;
    mould = 0, dirt = (1 - pure) * 0.12f;
    float warm = r.normal() * 0.012f;
    look.tint = {1 + warm, 1, 1 - warm * 1.6f - (1 - pure) * 0.12f};
    // ---- face
    static const vec3 IRIS[7] = {{.13f, .065f, .03f}, {.09f, .045f, .022f}, {.05f, .028f, .018f}, {.16f, .10f, .035f}, {.10f, .13f, .06f}, {.07f, .11f, .16f}, {.12f, .13f, .14f}};
    look.iris = IRIS[r.chance(0.62f) ? r.below(3) : r.below(7)];
    look.spacing = 6.2f + 0.35f * r.normal(), look.eye = clampf(1 + 0.085f * r.normal(), 0.82f, 1.2f), look.mouthY = -6.5f + 0.35f * r.normal(), look.faceY = 0.35f * r.normal();
    look.nose = clampf(0.75f + 0.25f * r.normal(), 0.25f, 1.3f), look.lips = r.trait(0.5f, 0.2f), look.lids = r.trait(0.32f, 0.2f), look.brow = r.trait(0.62f, 0.22f);
    look.voice = clampf(1 + 0.10f * r.normal(), 0.78f, 1.28f), look.throat = mind.manner() + 4 * r.below(2), look.rasp = r.trait(0.35f, 0.2f);
    // ---- sleeve
    sleeve.pattern = pattern;
    sleeve.loose = r.range(0.05f, 0.25f) + 0.4f * bad * bad;
    sleeve.crumple = bad > 0.6f && r.chance(0.3f) ? r.range(0.05f, 0.25f) : 0;
    fatalLoss = r.range(rules::LOSS_FATAL_MIN, rules::LOSS_FATAL_MAX);
    life = rules::LIFE_BASE * r.range(0.93f, 1.0f), healthy = rules::HEALTHY_BASE * r.range(0.8f, 1.1f);
    measure();
}

float Eraser::score() const {
    if (dead) return 0;
    float s = 0.30f * shape + 0.27f * tough + 0.30f * pull + 0.13f * pure;
    s -= 1.1f * std::max(0.f, damage() - rules::DAMAGE_OK * 0.5f);
    s -= 0.12f * float(2 - hands()) + 0.12f * ill + 0.15f * rot + 0.10f * crack;
    return sat(s);
}

// Rag noise is ignored here; it only roughens the edge.
bool Eraser::holds(vec3 p) const {
    if (std::fabs(p.x) > 15 || std::fabs(p.z) > 8 || p.y < 0 || p.y > 70) return false;
    for (const Wound& w : wound)
        if (w.on() && dot(w.n, p) > w.d) return false;
    for (const Nick& n : nick)
        if (n.r > 0 && len2(p - n.c) < n.r * n.r) return false;
    return true;
}
static float measureShape(const std::array<Wound, 4>& w, const std::array<Nick, 6>& nk, vec3& lo, vec3& hi) {
    const int X = 10, Y = 23, Z = 6;
    int n = 0;
    lo = {99, 99, 99}, hi = {-99, -99, -99};
    vec3 cell{30.f / X, 70.f / Y, 16.f / Z};
    for (int i = 0; i < X; i++)
        for (int j = 0; j < Y; j++)
            for (int k = 0; k < Z; k++) {
                vec3 p{-15 + (float(i) + 0.5f) * cell.x, (float(j) + 0.5f) * cell.y, -8 + (float(k) + 0.5f) * cell.z};
                bool in = true;
                for (const Wound& a : w)
                    if (a.on() && dot(a.n, p) > a.d) in = false;
                for (const Nick& a : nk)
                    if (a.r > 0 && len2(p - a.c) < a.r * a.r) in = false;
                if (!in) continue;
                n++;
                lo = vmin(lo, p - cell * 0.5f), hi = vmax(hi, p + cell * 0.5f);
            }
    if (!n) lo = {-1, 0, -1}, hi = {1, 2, 1};
    return float(n) / float(X * Y * Z);
}
void Eraser::measure() {
    std::erase_if(hole, [&](const Hole& h) { return !holds(h.at * 0.97f); });
    // what was cut away is not inside any more; faults of the mould were there before everything else
    cutInside_ += injure(organs.trim([&](vec3 p) {
        for (const Wound& w : wound) if (w.on() && dot(w.n, p) > w.d) return false;
        for (const Nick& n : nick) if (n.r > 0 && n.raw > 0.5f && len2(p - n.c) < n.r * n.r) return false;
        return true;
    }), false);
    volume = measureShape(wound, nick, lo, hi);
    // small chips do not change what it stands on
    if (volume > 0.93f && !wound[0].on() && !wound[1].on()) lo = {-15, 0, -8}, hi = {15, 70, 8};
}

// Distance of the farthest corner of the uncut block along n.
static float reach(vec3 n) { return std::fabs(n.x) * 15 + std::fabs(n.z) * 8 + std::max(n.y, 0.f) * 70; }

bool Eraser::cut(vec3 n, float d, float jag, Severed& out) {
    n = normalize(n);
    vec3 heart{0, 58, 5};                          // the living part is where the face is
    if (dot(n, heart) > d) n = -n, d = -d;
    float full = reach(n);
    if (d >= full - 0.6f) return false;
    out = Severed{};
    out.owner = id, out.seed = seed, out.seedF = seedFloat(seed), out.mouldDef = mouldDef, out.grey = grey, out.dirt = dirt, out.tint = look.tint;
    out.wound = wound, out.nick = nick, out.dent = dent, out.gash = gash;
    Wound other;
    other.n = -n, other.d = -d, other.jag = jag;
    size_t at = 4;
    for (size_t i = 0; i < 4; i++)
        if (!out.wound[i].on()) { at = i; break; }
    if (at == 4) at = 3;
    out.wound[at] = other;
    out.volume = measureShape(out.wound, out.nick, out.lo, out.hi);
    if (out.volume < 0.0015f) return false;
    if (sleeve.pattern >= 0 && out.lo.y < 38 && out.volume > 0.02f) out.pattern = sleeve.pattern, out.sleeve = sleeve;

    // a free slot, or the least of the old wounds
    size_t slot = 4;
    for (size_t i = 0; i < 4; i++)
        if (!wound[i].on()) { slot = i; break; }
    if (slot == 4) {
        float best = 1e9f;
        for (size_t i = 0; i < 4; i++) {
            float k = (reach(wound[i].n) - wound[i].d) * (1.2f - wound[i].healed);
            if (k < best) best = k, slot = i;
        }
    }
    float before = volume;
    Wound& w = wound[slot];
    w = Wound{};
    w.n = n, w.d = d, w.full = full, w.depth = full - d, w.jag = jag;
    cutInside_ = 0, measure();
    float lost = std::max(before - volume, 0.f);
    w.bleed = std::min(sat(0.35f + 4 * lost) + cutInside_, 2.6f), cutInside_ = 0;
    w.days = lerp(rules::HEAL_MIN_DAYS, rules::HEAL_MAX_DAYS, sat(lost * 3.6f));
    // arms whose shoulder is gone go with the piece
    for (int s = 0; s < 2; s++)
        if (arm[size_t(s)].cut > 0.02f && !holds({(s ? -1.f : 1.f) * 13.5f, body::SHOULDER_Y, 0})) arm[size_t(s)].cut = arm[size_t(s)].stump = 0, arm[size_t(s)].healed = 0, arm[size_t(s)].bleed = 0.2f, arm[size_t(s)].days = 240;
    return true;
}

bool Eraser::severArm(int side, float at, Severed& out) {
    Limb& a = arm[size_t(side)];
    if (a.cut <= at + 0.02f) return false;
    out = Severed{};
    out.kind = 1, out.owner = id, out.seed = seed, out.seedF = seedFloat(seed), out.side = side ? -1 : 1, out.from = at, out.armLen = a.len, out.grey = a.grey, out.tint = look.tint, out.dirt = a.dirt;
    out.volume = 0.015f * (a.cut - at);
    out.lo = {-2.5f, -2.5f, -2.5f}, out.hi = {2.5f, 2.5f + 25 * (1 - at), 2.5f};
    a.cut = a.stump = at, a.healed = 0, a.grey = 0, a.fresh = 1, a.bleed = 0.75f, a.days = lerp(rules::HEAL_MIN_DAYS * 2, rules::HEAL_MAX_DAYS, 1 - at);
    return true;
}

bool Eraser::pierce(vec3 at, vec3 n, float bleed, vec3 way, float depth, float radius) {
    if (!holds(at * 0.97f)) return false;
    if (depth > 0) bleed = std::min(bleed + 0.35f * injure(organs.bore(at, len2(way) > 0 ? way : -n, depth, radius), true), 2.4f);
    if (hole.size() >= 48) hole.erase(std::max_element(hole.begin(), hole.end(), [](const Hole& a, const Hole& b) { return a.healed - a.bleed < b.healed - b.bleed; }));
    hole.push_back({at, n, bleed, 0});
    return true;
}
bool Eraser::gouge(vec3 at, float r, bool raw) {
    // grow a neighbouring hole rather than starting a new one
    size_t slot = 6;
    for (size_t i = 0; i < 6; i++)
        if (nick[i].r > 0 && length(nick[i].c - at) < nick[i].r + r * 0.6f && (nick[i].raw > 0.5f) == raw && nick[i].healed < 0.8f) { slot = i; break; }
    if (slot < 6) {
        Nick& n = nick[slot];
        n.r = n.r0 = std::cbrt(n.r * n.r * n.r + r * r * r), n.c = lerp(n.c, at, 0.2f), n.fresh = 1;
        if (raw) n.bleed = std::max(n.bleed, sat(0.10f + r * 0.05f));
        cutInside_ = 0, measure(), n.bleed = std::min(n.bleed + cutInside_, 2.4f), cutInside_ = 0;
        return true;
    } else {
        for (size_t i = 0; i < 6; i++)
            if (nick[i].r <= 0) { slot = i; break; }
        if (slot == 6) {
            slot = 0;
            for (size_t i = 1; i < 6; i++)
                if (nick[i].r * (1.3f - nick[i].healed) < nick[slot].r * (1.3f - nick[slot].healed)) slot = i;
            if (nick[slot].r > r * 1.4f) return false;
        }
        Nick& n = nick[slot];
        n = Nick{};
        n.c = at, n.r = n.r0 = r, n.raw = raw ? 1.f : 0.f, n.bleed = raw ? sat(0.10f + r * 0.05f) : 0;
    }
    cutInside_ = 0, measure();
    if (raw) nick[slot].bleed = std::min(nick[slot].bleed + cutInside_, 2.4f);
    cutInside_ = 0;
    return true;
}

float Eraser::abrade(float mm) {
    if (mm <= 0) return 0;
    size_t slot = 4;
    for (size_t i = 0; i < 4; i++) if (wound[i].on() && wound[i].n.y < -0.985f) slot = i;
    if (slot == 4) {
        for (size_t i = 0; i < 4; i++) if (!wound[i].on()) { slot = i; break; }
        if (slot == 4) return 0;                     // nothing but scars down there
        Wound& w = wound[slot];
        w = Wound{};
        w.n = {0, -1, 0}, w.full = 0, w.d = -0.05f, w.depth = 0.05f, w.jag = 0.12f, w.days = 40, w.fresh = 0.25f, w.healed = 0.85f;
    }
    Wound& w = wound[slot];
    w.d -= mm, w.depth = std::max(w.depth, w.full - w.d);
    // skin is a millimetre thick; below it the rubbing draws blood
    w.healed = std::max(0.f, w.healed - mm * 0.55f), w.jag = std::max(w.jag * 0.98f, 0.12f);
    if (w.healed < 0.35f) w.bleed = std::min(0.45f, w.bleed + mm * 0.10f), w.fresh = std::min(1.f, w.fresh + mm * 0.4f);
    measure();
    return (hi.x - lo.x) * (hi.z - lo.z) * mm * 0.001f;
}
float Eraser::share(vec3 n, float d) const {
    if (dot(n, {0, 58, 5}) > d) n = -n, d = -d;
    int out = 0, all = 0;
    for (int x = 0; x < 15; x++) for (int y = 0; y < 35; y++) for (int z = 0; z < 8; z++) {
        vec3 p{float(x) * 2 - 14, float(y) * 2 + 1, float(z) * 2 - 7};
        all++, out += holds(p) && dot(n, p) > d;
    }
    return float(out) / float(all);
}
void Eraser::shave(vec3 n, float d) {
    Severed chip;
    if (!cut(n, d, 0.05f, chip)) return;
    for (Wound& w : wound) if (w.on() && w.fresh >= 1 && w.bleed > 0) w.bleed = 0.05f, w.fresh = 0.3f, w.healed = 0.6f, w.days = std::min(w.days, 45.f);
}

void Sleeve::pierce(vec3 at, float r) {
    if (pattern < 0) return;
    if (holes < int(hole.size())) hole[size_t(holes++)] = vec4{at, r};
    else {                                           // the threads between two holes give way
        size_t k = 0;
        for (size_t i = 1; i < hole.size(); i++) if (len2(hole[i].xyz() - at) < len2(hole[k].xyz() - at)) k = i;
        hole[k] = vec4{lerp(hole[k].xyz(), at, 0.35f), std::min(hole[k].w + 0.6f * r, 6.f)};
    }
    torn = sat(torn + 0.05f);
}
float Eraser::exposed() const {
    float s = 0;
    const vec3 c = centre();
    for (const Wound& w : wound) if (w.on() && w.healed < 0.75f && !dressed(c + w.n * (w.d - dot(w.n, c)))) s += (0.35f + 0.65f * sat(w.depth / 10)) * (1 - w.healed);
    for (const Nick& n : nick) if (n.r > 0 && n.raw > 0.5f && n.healed < 0.75f && !dressed(n.c)) s += 0.10f * n.r * (1 - n.healed);
    for (const Hole& h : hole) if (h.healed < 0.6f && !dressed(h.at)) s += 0.05f;
    for (const Gash& g : gash) if (g.half > 0 && g.healed < 0.7f && !dressed(g.c)) s += 0.012f * g.half * std::min(g.depth, 6.f) * (1 - g.healed);
    for (size_t i = 0; i < 2; i++) {
        if (arm[i].cut < 0.999f && arm[i].healed < 0.75f && arm[i].days < 1e8f && !dressed({i ? -15.f : 15.f, 45, 0})) s += 0.45f * (1 - arm[i].healed);
        if (eye[i].gone && eye[i].healed < 0.6f) s += 0.3f * (1 - eye[i].healed);
    }
    return s * (1 - sealed);
}
int Eraser::openWounds() const {
    int k = 0;
    const vec3 c = centre();
    for (const Wound& w : wound) k += w.on() && w.healed < 0.6f && !dressed(c + w.n * (w.d - dot(w.n, c)));
    for (const Nick& n : nick) k += n.r > 1 && n.raw > 0.5f && n.healed < 0.6f && !dressed(n.c);
    for (size_t i = 0; i < 2; i++) k += arm[i].cut < 0.999f && arm[i].healed < 0.6f && arm[i].days < 1e8f && !dressed({i ? -15.f : 15.f, 45, 0});
    for (const Gash& g : gash) k += g.half > 2 && g.depth > 1.2f && g.healed < 0.6f && !dressed(g.c);
    int small = 0;
    for (const Hole& h : hole) small += h.healed < 0.5f && !dressed(h.at);
    return k + (small + 2) / 4;
}
bool Eraser::bind(vec3 at, int pattern, float height) {
    size_t k = 0;
    for (size_t i = 0; i < band.size(); i++) {
        if (!band[i].on()) { k = i; break; }
        if (band[i].days + band[i].soak > band[k].days + band[k].soak) k = i;
    }
    Band& b = band[k];
    b = {};
    b.h = clampf(height, 5, 16), b.y = clampf(at.y, lo.y + b.h * 0.5f, hi.y - b.h * 0.5f), b.pattern = pattern;
    b.tilt = clampf(at.x * 0.018f, -0.3f, 0.3f) * (seedFloat(seed + uint64_t(k) * 7) > 0.5f ? 1.f : -1.f);
    b.y -= b.tilt * at.x * 0.6f;
    const vec3 c = centre();
    auto stop = [&](float& bleed) { bleed *= 0.2f; };
    for (Wound& w : wound) if (w.on() && b.over(c + w.n * (w.d - dot(w.n, c)), 4)) stop(w.bleed);
    for (Nick& n : nick) if (n.r > 0 && b.over(n.c, 2)) stop(n.bleed);
    for (Hole& h : hole) if (b.over(h.at)) stop(h.bleed);
    for (Gash& g : gash) if (g.half > 0 && b.over(g.c, 3)) stop(g.bleed);
    for (size_t i = 0; i < 2; i++) if (arm[i].cut < 0.999f && b.over({i ? -15.f : 15.f, 45, 0}, 5)) stop(arm[i].bleed);
    b.soak = sat(1.4f * bleeding());
    germs *= 0.75f;
    return true;
}
void Eraser::seal() {
    for (Wound& w : wound) if (w.on()) w.bleed = 0, w.healed = std::max(w.healed, 0.62f), w.fresh = std::min(w.fresh, 0.2f);
    for (Nick& n : nick) if (n.r > 0 && n.raw > 0.5f) n.bleed = 0, n.healed = std::max(n.healed, 0.62f), n.fresh = std::min(n.fresh, 0.2f);
    for (Hole& h : hole) h.bleed = 0, h.healed = std::max(h.healed, 0.7f);
    for (Gash& g : gash) if (g.half > 0) g.bleed = 0, g.healed = std::max(g.healed, 0.7f), g.fresh = std::min(g.fresh, 0.2f);
    for (Limb& a : arm) if (a.cut < 0.999f) a.bleed = 0, a.healed = std::max(a.healed, 0.62f), a.fresh = std::min(a.fresh, 0.2f);
    for (Eye& y : eye) if (y.gone) y.bleed = 0, y.healed = std::max(y.healed, 0.45f);
    leak *= 0.45f;
    sealed = 1, germs *= 0.4f;
}
float Eraser::strength() const {
    const auto& p = mind.phys;
    return clampf(p[IMMUNITY] * (0.62f + 0.38f * fedDays) * (0.75f + 0.25f * p[WARMTH] * 2) * (1.08f - 0.35f * p[CORTISOL] - 0.2f * p[FATIGUE]) * (1 - 0.35f * ill) * (old() ? 0.7f : 1.f) * (0.45f + 0.55f * blood) * (0.55f + 0.45f * organs.works(anat::O_SPLEEN)) * (1 - 0.15f * dirt) * 1.25f, 0.05f, 1.15f);
}
// Whatever stays open in a dirty place takes in germs by the minute; the body fights them, and does not always win.
void Eraser::fester(float dt, float filth) {
    if (dead) return;
    const float immune = mind.phys[IMMUNITY] * (1 - 0.5f * ill) * (old() ? 0.6f : 1.f) * (0.5f + 0.5f * blood);
    const float in = std::min(exposed(), 2.f) * (0.25f + filth) * (1.35f - immune) / 540.f;
    germs = clampf(germs + dt * (in + organs.spill / 420.f - (0.35f + 0.65f * immune) / 1500.f), 0, 1.5f);
    float& inf = mind.phys[INFECTION];
    const float s = health.sickness();
    inf = approach(inf, std::max({smooth(0.18f, 1.05f, germs), 0.8f * virus, 0.85f * s, 0.7f * ill}), 0.03f, dt);
    if (health.any()) health.live(dt / 300, strength());                  // five minutes of his are a day of theirs
    for (Band& b : band) if (b.on()) b.soak = sat(b.soak + dt * 0.004f * bleeding());
}
bool Eraser::blind(int side) {
    Eye& y = eye[size_t(side)];
    if (y.gone) return false;
    y.gone = true, y.bleed = 1, y.healed = 0, y.hurt = 1, organs.lost[size_t(side ? anat::O_EYE_R : anat::O_EYE_L)] = ~uint64_t(0);
    eyes = std::max(eyes, 0.6f);
    return true;
}
float Eraser::bleeding() const {
    float b = 0;
    for (const Eye& y : eye) b += y.bleed * 0.30f;
    for (const Wound& w : wound) if (w.on()) b += w.bleed;
    for (const Nick& n : nick) if (n.r > 0) b += n.bleed * 0.5f;
    for (const Hole& h : hole) b += h.bleed * 0.30f;
    for (const Gash& g : gash) if (g.half > 0) b += g.bleed * (0.25f + 0.055f * g.depth);
    for (const Limb& a : arm) b += a.bleed * 0.6f;
    return b + 0.10f * mouth + 0.06f * eyes;
}

float Eraser::drain(float ml) {
    const float all = volume * rules::BLOOD_ML, got = clampf(ml, 0, blood * all);
    blood = std::max(0.f, blood - got / std::max(all, 0.05f));
    return got;
}
float Eraser::bleed(float dt) {
    const float clot = (0.006f + 0.022f * mind.phys[CLOTTING]) * (0.3f + 0.7f * organs.works(anat::O_LIVER));
    const float pressure = (0.4f + 0.9f * mind.phys[PRESSURE] + 0.5f * mind.phys[HEART]) * (0.15f + 0.85f * organs.pump);
    // inside it runs just as it does outside, only that nobody sees it
    if (leak > 0) {
        const float in = std::min(blood, leak * pressure * 0.0052f * dt);
        blood -= in, pool += in * volume * rules::BLOOD_ML, leak = std::max(0.f, leak - dt * clot * 0.55f * (0.12f + leak));
    }
    const float out = std::min(blood, bleeding() * pressure * 0.0042f * dt) * volume * rules::BLOOD_ML;
    auto calm = [&](float& b, float& fresh, float healed) {
        b = std::max(0.f, b - dt * clot * (0.35f + b));
        fresh = std::max(healed >= 1 ? 0.f : 0.12f, fresh - dt * 0.004f * (1 - b));
    };
    for (Wound& w : wound) if (w.on()) calm(w.bleed, w.fresh, w.healed);
    for (Nick& n : nick) if (n.r > 0) calm(n.bleed, n.fresh, n.healed);
    for (Hole& h : hole) h.bleed = std::max(0.f, h.bleed - dt * clot * (0.30f + h.bleed));
    for (Limb& a : arm) if (a.cut < 0.999f) calm(a.bleed, a.fresh, a.healed);
    for (Gash& g : gash) if (g.half > 0) calm(g.bleed, g.fresh, g.healed);
    for (Dent& d : dent) if (d.r > 0) d.depth = d.set + (d.depth - d.set) * std::exp(-dt / 14);      // what springs back does so within half a minute
    for (Eye& y : eye) y.bleed = std::max(0.f, y.bleed - dt * clot * (0.3f + y.bleed)), y.hurt = std::max(0.f, y.hurt - dt * 0.004f);
    inner = std::max(0.f, inner - 0.0035f * dt), mouth = std::max(0.f, mouth - (0.018f + 0.02f * mouth) * dt), eyes = std::max(0.f, eyes - (0.012f + 0.015f * eyes) * dt);
    if (bleeding() < 0.02f && !dead) blood = std::min(1.f, blood + dt * 0.00005f);      // new blood takes days, see night()
    if (dead) return out;
    if (damage() > fatalLoss + 0.12f) dead = true;                                                      // at once
    else if (damage() > fatalLoss) blood = std::max(0.f, blood - dt * 0.012f);                            // slowly
    return out;
}

void Eraser::restore() {
    for (Wound& w : wound) w = {};
    for (Nick& n : nick) if (n.raw > 0 || n.healed > 0) n = {};          // moulding faults stay, they are its shape
    hole.clear(), hits = 0;
    for (Limb& a : arm) {
        bool never = a.days > 1e8f;                                      // born without it
        a.dirt = a.blood = a.dried = a.sore = a.bleed = a.grey = a.fresh = 0;
        if (!never) a.cut = a.stump = 1, a.healed = 0, a.days = 90;
    }
    eye = {}, band = {}, germs = virus = sealed = 0, health = {}, toll = {}, dent = {}, gash = {};
    int coat = sleeve.pattern;
    float fit = sleeve.loose;
    sleeve = {}, sleeve.pattern = coat, sleeve.loose = std::min(fit, 0.25f);
    dirt = (1 - pure) * 0.12f, wear = mould = rot = bruise = crack = inner = mouth = eyes = 0, blood = 1, ill = 0;
    organs = {}, leak = pool = 0, struck = 0;
    if (pure >= 0.35f) grey = 0;
    measure();
}
void Eraser::night(Place place, float filth, float white, float blackMl, int company) {
    if (dead) {
        deadDays += 1;
        rot = sat(rot + 0.05f), mould = sat(mould + 0.02f + 0.04f * filth);
        return;
    }
    Rng r(seed ^ (uint64_t(age * 7 + 13) * 0x9e3779b97f4a7c15ull));
    age += 1;
    white *= organs.digests(), blackMl *= organs.digests();          // what the belly cannot use does nobody any good
    float meal = sat((white + blackMl) / rules::MEAL_ML);
    fedDays = lerp(fedDays, meal, 0.12f);
    if (white + blackMl > 0) black = lerp(black, blackMl / (white + blackMl), 0.25f * meal);
    // Good meals buy healthy years and a longer life, up to the limits of the species.
    if (meal > 0) {
        float good = meal * (1 - 0.35f * black) * (1 - ill) * (1 - 0.4f * filth) * (0.55f + 0.6f * mind.phys[IMMUNITY]);
        life = std::min(rules::LIFE_MAX, life + good * 0.375f), healthy = std::min(rules::HEALTHY_MAX, healthy + good * 0.31f);
        mind.belief[B_FED] = std::min(1.f, mind.belief[B_FED] + 0.3f * meal);
        mind.mood[JOY] = sat(mind.mood[JOY] + 0.015f * good), mind.mood[DESPAIR] *= 1 - 0.03f * good;
    }
    // Healing needs crumbs; without them wounds only close, nothing grows back.
    auto grow = [&](float& healed, float& g, float& fresh, float& bleedR, float days) {
        bleedR = 0, fresh = std::max(0.f, fresh - 0.25f);
        // with kneaded eraser rubbed in, the cells build on that instead of waiting for a scab
        const float quick = 1 + 7 * sealed;
        float close = quick / std::max(days * 0.22f, 6.f);
        if (healed < 1) healed = std::min(1.f, healed + close * (0.25f + 0.75f * std::max(meal, 0.5f * sealed)));
        if (meal > 0) g = lerp(g, black, 0.05f * meal);
        return healed >= 1 ? std::max(meal, 0.45f * sealed) * quick / (days * 0.78f) : 0.f;
    };
    bool changed = false;
    for (Wound& w : wound) {
        if (!w.on()) continue;
        float k = grow(w.healed, w.grey, w.fresh, w.bleed, w.days);
        float end = w.full - 0.7f;                         // a scar stays for good
        if (k > 0 && w.d < end) w.d = std::min(end, w.d + k * w.depth), changed = true;
    }
    for (Hole& h : hole) h.bleed = 0, h.healed += 0.02f + 0.12f * meal;
    std::erase_if(hole, [](const Hole& h) { return h.healed >= 1; });
    for (Gash& g : gash) if (g.half > 0) {
        g.bleed = 0, g.fresh *= 0.5f, g.healed += (0.03f + 0.10f * meal + 0.25f * sealed) * 6 / (4 + g.depth);
        if (g.healed >= 1) g = {};
    }
    for (Dent& d : dent) if (d.r > 0) {
        d.set *= 0.90f - 0.12f * meal, d.depth = std::min(d.depth, d.set);
        if (d.set < 0.12f) d = {};
    }
    for (Nick& n : nick) {
        if (n.r <= 0 || n.raw < 0.5f) continue;
        float k = grow(n.healed, n.grey, n.fresh, n.bleed, 30 + 14 * n.r0);
        if (k > 0 && n.r > 0.9f) n.r = std::max(0.9f, n.r - k * n.r0), changed = true;
    }
    for (Limb& a : arm) {
        if (a.cut >= 0.999f) { a.sore *= 0.8f; continue; }
        if (a.days > 1e8f) continue;                        // born that way
        float k = grow(a.healed, a.grey, a.fresh, a.bleed, a.days);
        if (k > 0) {
            a.cut += k * (1 - a.stump);
            if (a.cut > 0.999f) a.cut = 1;
        }
    }
    // an eye comes back like a hand does: slowly, and only out of crumbs
    for (Eye& y : eye) {
        y.bleed = 0, y.hurt *= 0.7f;
        if (!y.gone) continue;
        y.healed += (meal > 0 || sealed > 0 ? std::max(meal, 0.45f * sealed) * (1 + 7 * sealed) / 75 : 0.f) + (y.healed < 0.3f ? 0.02f : 0.f);
        if (y.healed >= 1) y = {}, organs.lost[size_t(&y == &eye[0] ? anat::O_EYE_L : anat::O_EYE_R)] = 0;
    }
    organs.mend(0.012f + 0.045f * meal + 0.10f * sealed, [&](vec3 p) { return holds(p); });
    leak *= sealed > 0 ? 0.05f : 0.3f, pool *= 0.55f;
    for (Limb& a : arm) a.harm = std::max(0.f, a.harm - 0.05f - 0.10f * meal - 0.2f * sealed);
    for (Band& b : band) if (b.on()) { b.days += 1, b.soak = std::max(0.f, b.soak - 0.02f); if (b.days > 24) b = {}; }      // it falls off by itself
    if (std::none_of(wound.begin(), wound.end(), [](const Wound& w) { return w.on() && w.healed < 1; }) && std::none_of(arm.begin(), arm.end(), [](const Limb& a) { return a.cut < 0.999f && a.days < 1e8f; })) sealed = 0;
    blood = std::min(1.f, blood + 0.08f + 0.10f * meal);
    bruise *= 0.86f, inner *= 0.4f, mouth = eyes = 0;
    // Surroundings.
    float damp = place == AT_PIT ? 1.f : place == AT_HOME ? filth * 0.5f : 0.3f * filth;
    dirt = sat(dirt + 0.05f * filth);
    wear = sat(wear + 0.002f);
    float immune = mind.phys[IMMUNITY] * (1 - 0.5f * ill) * (old() ? 0.6f : 1.f);
    if (r.f() < 0.16f * damp * filth * (1.2f - immune)) mould = sat(mould + 0.05f);
    else if (mould > 0.35f) mould = sat(mould + 0.02f * (1.3f - immune) * (0.4f + damp));      // once it has taken root it goes on by itself
    else if (filth < 0.25f && dirt < 0.35f) mould = std::max(0.f, mould - 0.03f * immune);
    // Wounds left open: the germs multiply overnight, or the body gets the better of them.
    float& inf = mind.phys[INFECTION];
    const float raw = std::min(exposed(), 2.f);
    if (raw > 0.04f) germs += raw * (0.05f + 0.30f * filth) * (1.35f - immune) * r.range(0.5f, 1.2f);
    germs = clampf(germs - (germs < 0.75f ? 0.16f : 0.05f) * immune - 0.05f * meal, 0, 1.5f);
    if (virus > 0) {
        // most get over it. some do not
        virus = sat(virus + r.range(-0.13f, 0.20f) * (1.15f - immune) - 0.10f * immune - 0.03f * meal);
        blood = std::max(0.f, blood - 0.03f * virus);
    }
    health.live(0.45f, sat(strength() + 0.12f * meal)), blood = std::max(0.f, blood - 0.03f * health.peril());
    for (float& g : sleeve.germs) g *= 0.75f;
    inf = std::max({ill * 0.7f, smooth(0.18f, 1.05f, germs), 0.8f * virus, 0.85f * health.sickness(), inf - 0.12f * immune});
    if (germs > 0.9f) {                                          // blood poisoning
        blood = std::max(0.f, blood - 0.06f), rot = sat(rot + 0.01f);
    }
    if (dead) return;
    if (place == AT_PIT) rot = sat(rot + 0.0035f * (0.4f + filth) * (1.3f - immune));       // rotting alive, slowly
    rot = sat(rot + 0.006f * ill);
    if (sleeve.pattern >= 0) sleeve.wear = sat(sleeve.wear + 0.0022f + 0.004f * filth), sleeve.dirt = sat(sleeve.dirt + 0.012f * filth), sleeve.wet *= 0.4f;
    // Age.
    float late = smooth(healthy * 0.86f, healthy * 1.25f, age);
    mind.phys[STIFFNESS] = std::max(mind.phys[STIFFNESS], sat(late * 0.85f + ill * 0.45f));
    if (!demented && late > 0.05f && r.f() < 0.0011f * late * (1.25f - fedDays)) demented = true;
    if (demented) mind.phys[DEMENTIA] = sat(mind.phys[DEMENTIA] + 0.004f + 0.004f * (1 - fedDays));
    if (company > 0 && (place == AT_PIT || place == AT_HOME)) months += 1.f / 30.4f;
    if (changed) measure();
    Context c = context(place);
    c.months = months, c.dirt = filth, c.company = float(company);
    mind.night(c);
    bool nursed = sealed > 0;
    for (const Band& b : band) nursed |= b.on();
    toilNight(sat(0.55f + 0.5f * mind.mood[JOY] - 0.8f * mind.mood[FEAR] - 0.6f * mind.mood[SADNESS]), nursed);
    // who passes away in the night has done so quietly; the rest see their end coming by day
    uint16_t why = 0;
    if (expired() || doom(&why) > 1.25f) toll.cause = why | (expired() ? C_AGE : 0), dead = true, mind.phys[HEART] = 0;
}

Context Eraser::context(Place place) const {
    Context c;
    c.place = place, c.naked = naked(), c.armless = hands() == 0, c.blood = blood, c.volume = volume, c.dirtOnMe = std::max(dirt, mould);
    c.ageYears = age / rules::YEAR, c.lifeYears = life / rules::YEAR, c.healthyYears = healthy / rules::YEAR, c.months = months;
    c.openWounds = sat(bleeding());
    return c;
}

// Organs that have just been hurt: what opens inside bleeds there, what lies in the way of the air is coughed up.
float Eraser::injure(const anat::Hit& h, bool inside) {
    using namespace anat;
    if (!h.organs) return 0;
    struck |= h.organs;
    float gush = 0;
    for (int o = 0; o < ORGANS; o++) if (h.any(Organ(o))) {
        const float part = float(h.n[size_t(o)]) / float(GRAINS), left = organs.left(Organ(o));
        // once an organ is gone altogether there is nothing of it left to bleed but the stumps of its vessels
        gush += INFO[o].gush * std::min(1.f, 0.22f + 3 * part) * (left > 0.05f ? 1.f : 0.4f);
        if (o == O_LUNG_L || o == O_LUNG_R || o == O_WINDPIPE || o == O_LARYNX || o == O_GULLET || o == O_VESSEL_LUNG) mouth = std::max(mouth, sat(0.45f + 2 * part));
        if (o == O_STOMACH || o == O_LIVER || o == O_SPLEEN || o == O_BOWEL) inner = sat(inner + 0.15f + part);
    }
    if (inside) leak = std::min(leak + gush, 3.5f);
    else leak = std::min(leak + 0.15f * gush, 3.5f);
    return gush;
}
void Eraser::innards(float dt) {
    using namespace anat;
    auto& p = mind.phys;
    const Body& b = organs;
    if (dead) { for (Limb& l : arm) l.nerve = 0; return; }
    organs.live(dt, blood, p[ADRENALINE]);
    // the brain lives on what heart and lungs send up
    p[AWAKE] = std::min(p[AWAKE], smooth(0.16f, 0.62f, b.oxygen));
    if (b.oxygen < 0.20f || b.works(O_STEM) < 0.3f) mind.swoon = std::max(mind.swoon, 1.2f);
    p[HEART] = std::min(p[HEART], b.pump * 1.2f);
    p[BREATH] = b.air < 0.04f ? 0.f : std::max(p[BREATH], sat(1.1f - 1.4f * b.air));
    p[FATIGUE] = std::max({p[FATIGUE], 0.7f * sat(1 - 1.5f * b.air), 0.4f * (1 - b.works(O_PANCREAS)), 0.6f * sat(b.poison)});
    p[TREMOR] = std::max(p[TREMOR], 0.6f * (1 - b.works(O_BALANCE)));
    p[NAUSEA] = std::max(p[NAUSEA], 0.6f * sat(b.poison + b.spill));
    if (const float d = std::max(0.85f * (1 - b.works(O_MEMORY)), 0.7f * (1 - b.works(O_THOUGHT))); d > 0.02f || !demented) p[DEMENTIA] = demented ? std::max(p[DEMENTIA], d) : d;
    if (const float d = b.works(O_DREAD); d < 0.98f) for (Emo e : {FEAR, PANIC}) mind.emo[e] = std::min(mind.emo[e], d);
    for (size_t s = 0; s < 2; s++) {
        arm[s].nerve = b.arm(int(s)) * (1 - sat(arm[s].harm));
        if (!eye[s].gone && b.works(s ? O_EYE_R : O_EYE_L) < 0.15f) blind(int(s));
    }
    // a belly full of what does not belong there
    if (b.spill > 0.1f && b.feelsBelow() > 0.3f) mind.pain[P_BELLY] = std::max(mind.pain[P_BELLY], 0.75f * sat(b.spill));
    if (b.works(O_RIBS) < 0.6f || 1 - b.left(O_LUNG_L) + 1 - b.left(O_LUNG_R) > 0.1f) mind.pain[P_CHEST] = std::max(mind.pain[P_CHEST], 0.28f);
}

void Eraser::slash(vec3 at, vec3 n, vec3 along, float half, float depth) {
    injure(organs.slice(at, n, normalize(along - n * dot(along, n) + vec3{1e-5f, 0, 0}), half, std::min(depth, 13.f)), depth > 4);
    size_t k = 0;
    for (size_t i = 0; i < gash.size(); i++) {
        if (gash[i].half <= 0) { k = i; break; }
        if (gash[i].half > 0 && gash[i].healed < 0.5f && length(gash[i].c - at) < 2.5f && std::fabs(dot(gash[i].t, along)) > 0.8f) {      // into the same wound again
            gash[i].depth = std::min(gash[i].depth + 0.7f * depth, 13.f), gash[i].half = std::max(gash[i].half, half), gash[i].bleed = 1, gash[i].fresh = 1;
            return;
        }
        if (gash[i].depth * (1.2f - gash[i].healed) < gash[k].depth * (1.2f - gash[k].healed)) k = i;
    }
    along = normalize(along - n * dot(along, n) + vec3{1e-5f, 0, 0});
    gash[k] = {at, along, n, half, std::min(depth, 13.f), 0, 1, sat(0.12f + 0.09f * depth + 0.02f * half)};
}
// Hertz: how far a sphere of that radius sinks into a soft solid before its energy is used up. E* of vinyl rubber is about 2 MPa.
float Eraser::batter(vec3 at, vec3 in, float joule, float radius) {
    const float d = 1000 * std::pow(15 * joule / (8 * 2.0e6f * (1.35f - 0.7f * tough) * std::sqrt(radius * 0.001f)), 0.4f);
    if (d < 0.25f || !holds(at + in * 0.8f)) return d;
    const float spread = std::sqrt(2 * radius * d) + 1.2f, set = d * (0.30f + 0.25f * (1 - tough) + 0.15f * wear);
    size_t k = 0;
    for (size_t i = 0; i < dent.size(); i++) {
        if (dent[i].r <= 0) { k = i; break; }
        if (length(dent[i].c - at) < 0.6f * (dent[i].r + spread) && dot(dent[i].n, in) > 0.6f) {      // deeper into the old one
            Dent& o = dent[i];
            o.c = lerp(o.c, at, 0.3f), o.set = std::min(o.set + 0.6f * set, 5.5f), o.depth = std::min(o.set + d, 7.5f), o.r = std::min(std::max(o.r, spread) + 0.4f, 11.f);
            return d;
        }
        if (dent[i].set < dent[k].set) k = i;
    }
    if (dent[k].r > 0 && dent[k].set > set) return d;
    dent[k] = {at, in, std::min(spread, 10.f), std::min(d, 7.f), std::min(set, 5.f)};
    return d;
}
static void shapeToGpu(EraserGpu& g, const std::array<Wound, 4>& wound, const std::array<Nick, 6>& nick, const std::array<Dent, 6>& dent, const std::array<Gash, 6>& gash) {
    for (size_t i = 0; i < 4; i++) {
        const Wound& w = wound[i];
        g.cut[i] = {w.n, w.on() ? w.d : 1000.f};
        g.cutI[i] = {w.jag * (1 - 0.7f * w.healed), w.healed, w.grey, w.fresh};
    }
    for (size_t i = 0; i < 6; i++) {
        const Nick& n = nick[i];
        g.bite[i] = {n.c, n.r};
        g.biteI[i] = {n.raw, n.healed, n.grey, n.fresh};
        g.dent[i] = {dent[i].c, dent[i].r}, g.dentN[i] = {dent[i].n, dent[i].depth};
        g.gash[i] = {gash[i].c, gash[i].half}, g.gashT[i] = {gash[i].t, gash[i].depth}, g.gashN[i] = {gash[i].n, gash[i].half > 0 ? gash[i].gape() : 0.f}, g.gashI[i] = {1, gash[i].healed, 0, gash[i].fresh};
    }
}
void Eraser::toGpu(EraserGpu& g) const {
    g.def0 = mouldDef;
    shapeToGpu(g, wound, nick, dent, gash);
    g.skinA = {dirt, wear, mould, rot};
    float pale = sat((1 - blood) * 1.5f + (dead ? 0.5f : 0.f) + 0.4f * ill);
    g.skinB = {pale, 0, 0, std::max({ill * 0.8f, mind.phys[INFECTION] * 0.6f, health.sickness() * 0.75f})};
    g.tint = {look.tint, grey};
    g.seed = seedFloat(seed);
    g.flags = 1u | (dead ? 4u : 0u);
    if (breed == 2) g.flags |= 2048u;
    if (breed == 3) g.flags |= 4096u;
    if (const float s = health.sign(&plague::Kind::itch); s > 0.08f) g.flags |= 1024u | uint32_t(s * 15) << 24;           // spots, and how many
    bool s = sleeve.pattern >= 0;
    g.sleeve = {sleeve.shift, sleeve.loose, sleeve.crumple, s ? float(sleeve.pattern) : -1.f};
    g.sleeveB = {sleeve.wear, sleeve.dirt, sleeve.wet, sleeve.torn};
    g.rim = {sleeve.lost, float(std::min(sleeve.holes, 6)), 0, 0};
    for (size_t i = 0; i < 6; i++) g.hole[i] = sleeve.hole[i];
}
void severedToGpu(const Severed& p, EraserGpu& g) {
    g.def0 = p.mouldDef;
    shapeToGpu(g, p.wound, p.nick, p.dent, p.gash);
    g.skinA = {p.dirt, 0, 0, p.rot};
    g.skinB = {0.35f + 0.4f * p.rot, 0, 0, 0};
    g.tint = {p.tint, p.grey};
    g.seed = p.seedF;
    g.flags = 2u | 4u;
    g.sleeve = {p.sleeve.shift, p.sleeve.loose, p.sleeve.crumple, float(p.pattern)};
    g.sleeveB = {p.sleeve.wear, p.sleeve.dirt, p.sleeve.wet, p.sleeve.torn};
    g.rim = {p.sleeve.lost, float(std::min(p.sleeve.holes, 6)), 0, 0};
    for (size_t i = 0; i < 6; i++) g.hole[i] = p.sleeve.hole[i];
}
