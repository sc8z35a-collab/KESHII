// Pictures of the organs for the chart, traced from the very table the game uses (native/src/sim/anatomy.cpp).
//   organs3d <view> <out.rgba> <pixels per mm>      views: see VIEWS below
//   organs3d table <out.json>                       the table itself, for the sections and the labels
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "sim/anatomy.h"
using namespace anat;

static float hsh(int x, int y, int z) { uint32_t n = uint32_t(x) * 73856093u ^ uint32_t(y) * 19349663u ^ uint32_t(z) * 83492791u; n = (n ^ (n >> 13)) * 1274126177u; return float((n ^ (n >> 16)) & 0xffffff) / 16777216.f; }
static float noise(vec3 p) {
    const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
    const int x = int(fx), y = int(fy), z = int(fz);
    float u = p.x - fx, v = p.y - fy, w = p.z - fz;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v), w = w * w * (3 - 2 * w);
    auto l = [](float a, float b, float t) { return a + (b - a) * t; };
    return l(l(l(hsh(x, y, z), hsh(x + 1, y, z), u), l(hsh(x, y + 1, z), hsh(x + 1, y + 1, z), u), v), l(l(hsh(x, y, z + 1), hsh(x + 1, y, z + 1), u), l(hsh(x, y + 1, z + 1), hsh(x + 1, y + 1, z + 1), u), v), w);
}
static float fbm(vec3 p) { return 0.5f * noise(p) + 0.25f * noise(p * 2.03f) + 0.125f * noise(p * 4.1f) + 0.0625f * noise(p * 8.3f); }
static float ridge(float n, float w) { const float k = (n - 0.5f) / w; return std::exp(-k * k); }
static vec3 mul(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static vec3 mixv(vec3 a, vec3 b, float t) { return a + (b - a) * clampf(t, 0, 1); }

constexpr int SHELL = TISSUES, REGION = TISSUES + 1;        // the opened body; a part of the brain in its own colour
struct View {
    const char* name;
    float yaw, pitch;                                      // how the body is turned, degrees
    uint32_t show;                                         // tissues
    float shell;                                           // the body is opened down to that z; under -8: not drawn
    vec3 lo, hi;                                           // what of it is in the picture, mm (x, y)
    int trick = 0;                                         // 1 left half only of the muscles, 2 regions of the brain, 3 no large bowel, 4 only organs of digestion and water
};
constexpr uint32_t bit(int t) { return 1u << t; }
constexpr uint32_t ALL = bit(T_MUSCLE) - 1, VESSELS = bit(T_ARTERY) | bit(T_VEIN) | bit(T_HEART), NERVES = bit(T_EYE) | bit(T_NERVE) | bit(T_CORD) | bit(T_STEM) | bit(T_BRAIN) | bit(T_CEREBELLUM) | bit(T_EAR);
static const View VIEWS[] = {
    {"front", 0, 0, ALL & ~bit(T_BONE) & ~bit(T_DIAPHRAGM), 0.6f, {-16.5f, -1.5f, 0}, {16.5f, 71.5f, 0}},
    {"deep", 0, 0, (ALL & ~bit(T_BOWEL) & ~bit(T_COLON) & ~bit(T_STOMACH) & ~bit(T_LUNG) & ~bit(T_LIVER) & ~bit(T_GALL)), -2.2f, {-16.5f, -1.5f, 0}, {16.5f, 71.5f, 0}, 5},
    {"side", -90, 0, ALL & ~bit(T_BONE) & ~bit(T_DIAPHRAGM), -99, {-10, -1.5f, 0}, {10, 71.5f, 0}},
    {"blood", -24, 4, VESSELS | bit(T_KIDNEY), -99, {-18, -1.5f, 0}, {18, 72, 0}},
    {"nerves", -24, 4, NERVES, -99, {-18, -1.5f, 0}, {18, 72, 0}, 2},
    {"bones", -24, 4, bit(T_BONE), -99, {-18, -1.5f, 0}, {18, 72, 0}},
    {"muscles", 0, 0, bit(T_BONE) | bit(T_MUSCLE) | bit(T_TONGUE) | bit(T_EYE), -99, {-16.5f, -1.5f, 0}, {16.5f, 71.5f, 0}, 1},
    {"back", 180, 0, bit(T_BONE) | bit(T_MUSCLE), -99, {-16.5f, -1.5f, 0}, {16.5f, 71.5f, 0}, 1},
    {"food", -18, 4, bit(T_MOUTH) | bit(T_TONGUE) | bit(T_GLAND) | bit(T_GULLET) | bit(T_STOMACH) | bit(T_LIVER) | bit(T_GALL) | bit(T_PANCREAS) | bit(T_BOWEL) | bit(T_COLON), -99, {-17, -1.5f, 0}, {17, 54, 0}, 4},
    {"water", -18, 4, bit(T_KIDNEY) | bit(T_URETER) | bit(T_BLADDER) | bit(T_ARTERY) | bit(T_VEIN) | bit(T_GLAND), -99, {-14, -1.5f, 0}, {14, 32, 0}, 6},
    {"breath", -18, 4, bit(T_AIRWAY) | bit(T_LUNG) | bit(T_DIAPHRAGM) | bit(T_HEART) | bit(T_MOUTH) | bit(T_TONGUE), -99, {-17, 22, 0}, {17, 54, 0}, 7},
    {"brain", -38, 8, bit(T_BRAIN) | bit(T_CEREBELLUM) | bit(T_STEM) | bit(T_CORD) | bit(T_EYE) | bit(T_NERVE), -99, {-15, 44, 0}, {15, 71, 0}, 2},
    {"heart", -16, 6, bit(T_HEART) | bit(T_ARTERY) | bit(T_VEIN), -99, {-8, 27.5f, 0}, {11, 46.5f, 0}, 8},
};
static bool keep(const View& v, const Part& p) {
    if (p.unseen) return v.trick == 2 && p.organ != O_THOUGHT;
    if (!(v.show >> p.tissue & 1)) return false;
    const bool arm = p.organ == O_VESSEL_ARM_L || p.organ == O_VESSEL_ARM_R;
    if (v.trick == 6) return p.tissue == T_GLAND ? p.organ == O_KIDNEY_L || p.organ == O_KIDNEY_R : p.organ == O_AORTA || p.organ == O_CAVA || (p.tissue != T_ARTERY && p.tissue != T_VEIN) || p.organ == O_KIDNEY_L || p.organ == O_KIDNEY_R;
    if (v.trick == 4 && p.tissue == T_GLAND) return p.organ == O_TONGUE;
    if (v.trick == 1 && p.tissue == T_BONE) return true;
    if (v.trick == 1 && p.tissue == T_MUSCLE) return (p.shape == TUBE ? p.a.x : p.a.x) > 0;
    if (v.trick == 8) return p.tissue == T_HEART || p.organ == O_AORTA || p.organ == O_CAVA || p.organ == O_VESSEL_LUNG || p.organ == O_CAROTID_L || p.organ == O_CAROTID_R || arm;
    return true;
}
struct Kid { const Part* p; int kind; vec3 c; float r; };
struct Hit3 { float d = 1e9f; int kind = -1; const Part* p = nullptr; };

static float alongTube(const Part& p, vec3 q) { const vec3 ba = p.b - p.a; return sat(dot(q - p.a, ba) / std::max(len2(ba), 1e-6f)) * length(ba); }
// What the plain shapes leave out: folds, rings, pouches, blocks.
static float shapeOf(const Kid& k, vec3 q) {
    const Part& p = *k.p;
    if (k.kind == REGION) return 1e9f;
    float d = distance(p, q);
    if (d > 1.6f) return d;
    switch (p.tissue) {
        case T_BRAIN: { const float n = std::fabs(noise(q * 0.62f + vec3{3, 7, 1}) - 0.5f) * 2; d += 0.42f * std::exp(-sq(n / 0.17f)) + (q.y > 55.5f ? 0.9f * std::exp(-sq(q.x / 0.35f)) : 0.f) - 0.12f; break; }
        case T_CEREBELLUM: d += 0.22f * std::exp(-sq((std::fabs(std::fmod(q.y * 2.6f + 0.6f * noise(q * 0.8f) + 100, 1.f) - 0.5f)) / 0.12f)); break;
        case T_COLON: if (p.ra > 1) d += 0.34f * sq(sq(std::fabs(std::sin(alongTube(p, q) * 1.15f + p.a.x)))) * -1 + 0.20f; break;
        case T_BOWEL: d += 0.07f * std::sin(alongTube(p, q) * 5.5f); break;
        case T_AIRWAY: if (p.ra > 0.7f) d += 0.13f * std::sin(q.y * 6.2f) + 0.05f; break;
        case T_BONE:
            if (p.organ == O_SPINE) { const float u = std::fabs(std::fmod(q.y + 100, 3.4f) / 3.4f - 0.5f) * 2; d += 0.55f * std::exp(-sq((1 - u) / 0.18f)) - 0.10f; if (q.z < p.a.z) d = std::min(d, distance(p, q + vec3{0, 0, 1.2f}) + 0.75f + 0.8f * u); }
            break;
        case T_LIVER: d += 0.10f * (noise(q * 0.5f) - 0.5f); break;
        case T_STOMACH: d += 0.10f * std::sin(alongTube(p, q) * 1.0f) * (p.shape == TUBE); break;
        case T_KIDNEY: { const float s = sgn(p.a.x); d = std::max(d, 1.5f - length((q - p.a - vec3{-2.6f * s, 0, 0.4f}))); break; }
        case T_LUNG: { const float cut = p.a.x > 0 ? std::fabs(q.y - 36.5f - 0.55f * (q.z)) : std::min(std::fabs(q.y - 35.5f - 0.5f * q.z), q.z > 0 ? std::fabs(q.y - 40.5f) : 9.f); d += 0.45f * std::exp(-sq(cut / 0.16f)); break; }
        case T_PANCREAS: case T_GLAND: d += 0.30f * (noise(q * 2.1f) - 0.5f); break;
        case T_MUSCLE: if (p.organ == O_MUSCLE_BELLY && p.a.z > 3) d += 0.35f * std::exp(-sq((std::fabs(std::fmod(q.y + 0.6f, 5.2f) / 5.2f - 0.5f) - 0.5f) / 0.07f)); break;
        default: break;
    }
    return d;
}
static float smin(float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * 0.25f; }
static float body(vec3 q) { const vec3 d{std::fabs(q.x) - 14.2f, std::fabs(q.y - 35) - 34.2f, std::fabs(q.z) - 7.2f}; return length(vmax(d, vec3{0, 0, 0})) + std::min(std::max({d.x, d.y, d.z}), 0.f) - 0.8f; }
static float hollow(vec3 q) {                               // belly and chest, the mouth and what is behind the eyes, the skull
    auto pill = [&](vec3 c, vec3 r, float round) { const vec3 d{std::fabs(q.x - c.x) - r.x + round, std::fabs(q.y - c.y) - r.y + round, std::fabs(q.z - c.z) - r.z + round}; return length(vmax(d, vec3{0, 0, 0})) + std::min(std::max({d.x, d.y, d.z}), 0.f) - round; };
    const vec3 e{q.x / 12.7f, (q.y - 61.4f) / 7.5f, (q.z + 0.6f) / 6.6f};
    return std::min({pill({0, 23.5f, 0}, {12.9f, 21.0f, 6.5f}, 3.5f), (length(e) - 1) * 6.6f, pill({0, 49.5f, 0}, {10.5f, 6.0f, 6.0f}, 3)});
}
static Hit3 scene(const View& v, const std::vector<Kid>& kids, vec3 q) {
    Hit3 h;
    float group[TISSUES + 2];
    const Part* who[TISSUES + 2] = {};
    std::fill(std::begin(group), std::end(group), 1e9f);
    for (const Kid& k : kids) {
        const float far = length(q - k.c) - k.r;
        const int g = k.p->tissue < TISSUES ? int(k.p->tissue) : 0;
        if (far > group[g] + 1 || far > h.d + 2) continue;
        const float d = shapeOf(k, q), was = group[g];
        const float soft = k.p->tissue == T_BOWEL ? 0.25f : k.p->tissue == T_COLON || k.p->tissue == T_STOMACH || k.p->tissue == T_LIVER ? 0.9f : k.p->shape == TUBE ? 0.35f : 0.3f;
        if (d < was) who[g] = k.p;
        group[g] = smin(was, d, soft);
        if (group[g] < h.d) h.d = group[g], h.kind = g, h.p = who[g];
    }
    if (h.kind >= 0) h.p = who[h.kind];
    if (v.shell > -9) if (const float s = std::max({body(q), -hollow(q), q.z - v.shell}); s < h.d) h.d = s, h.kind = SHELL, h.p = nullptr;
    return h;
}
struct Mat { vec3 c; float gloss, rough; };
static Mat matter(const View& v, const Hit3& h, vec3 q, vec3 n) {
    const float a = fbm(q * 0.9f), b = noise(q * 3.1f), c = noise(q * 9.f);
    auto veins = [&](vec3 base, vec3 vein, float s, float k) { return mixv(base, vein, k * ridge(noise(q * s + vec3{5, 9, 2}), 0.035f) + 0.6f * k * ridge(noise(q * s * 2.1f), 0.03f)); };
    switch (h.kind) {
        case SHELL: {
            const float rim = -body(q);
            const vec3 skin{0.86f, 0.78f, 0.72f}, quick{0.80f, 0.42f, 0.36f}, meat = mixv({0.42f, 0.05f, 0.045f}, {0.62f, 0.13f, 0.11f}, noise(mul(q, {4, 0.9f, 4})));
            if (n.z < 0.7f || q.z < v.shell - 0.05f) return {mixv(hollow(q) < 0.2f ? mixv({0.55f, 0.16f, 0.13f}, {0.66f, 0.28f, 0.22f}, a) : skin, meat, hollow(q) < 0.2f ? 0.35f * b : 0.f), 0.35f, 0.35f};
            vec3 k = mixv(skin, quick, smooth(0.95f, 1.15f, rim));
            k = mixv(k, mixv({0.86f, 0.66f, 0.34f}, {0.92f, 0.76f, 0.48f}, b), smooth(1.35f, 1.5f, rim));                 // a thin layer of fat
            k = mixv(k, meat, smooth(1.75f, 1.9f, rim));
            if (q.y > 54.5f && hollow(q) < 1.15f) k = mixv({0.88f, 0.82f, 0.68f}, {0.72f, 0.40f, 0.32f}, smooth(0.62f, 0.45f, noise(q * 5.f)) * smooth(0.3f, 0.45f, hollow(q)) * smooth(1.f, 0.85f, hollow(q)));      // the core round the brain
            return {k, 0.25f, 0.4f};
        }
        case T_BRAIN: {
            const float s = std::fabs(noise(q * 0.62f + vec3{3, 7, 1}) - 0.5f) * 2;
            vec3 k = mixv({0.50f, 0.17f, 0.15f}, {0.88f, 0.64f, 0.58f}, smooth(0.02f, 0.24f, s));
            if (v.trick == 2) for (const Part& p : parts()) if (p.unseen) {
                const vec3 e{(q.x - p.a.x) / (p.b.x * 1.25f), (q.y - p.a.y) / (p.b.y * 1.35f), (q.z - p.a.z) / (p.b.z * 1.5f)};
                static const vec3 C[8] = {{0.36f, 0.56f, 0.86f}, {0.90f, 0.50f, 0.24f}, {0.90f, 0.50f, 0.24f}, {0.42f, 0.70f, 0.40f}, {0.78f, 0.42f, 0.70f}, {0.88f, 0.25f, 0.25f}, {0.6f, 0.6f, 0.3f}, {0.5f, 0.5f, 0.5f}};
                if (p.organ <= O_DREAD) k = mixv(k, mul(k, C[p.organ]) * 1.35f, 0.85f * smooth(1.02f, 0.92f, length(e)));
            }
            return {veins(k, {0.55f, 0.08f, 0.08f}, 0.8f, 0.5f), 0.55f, 0.28f};
        }
        case T_CEREBELLUM: return {mixv({0.62f, 0.32f, 0.28f}, {0.80f, 0.54f, 0.48f}, b), 0.45f, 0.3f};
        case T_STEM: case T_CORD: return {mixv({0.86f, 0.76f, 0.56f}, {0.92f, 0.86f, 0.70f}, b), 0.4f, 0.32f};
        case T_NERVE: return {mixv({0.90f, 0.74f, 0.26f}, {0.95f, 0.84f, 0.46f}, noise(mul(q, {9, 2, 9}))), 0.4f, 0.32f};
        case T_EYE: {
            const vec3 d = q - h.p->a;
            const float r = length(vec2{d.x, d.y});
            vec3 k = veins({0.92f, 0.90f, 0.86f}, {0.75f, 0.12f, 0.10f}, 1.5f, 0.35f);
            if (d.z > 0) k = mixv(k, mixv({0.20f, 0.10f, 0.04f}, {0.45f, 0.26f, 0.10f}, noise(vec3{std::atan2(d.y, d.x) * 9, r * 2, 0})), smooth(1.42f, 1.34f, r)), k = mixv(k, {0.015f, 0.01f, 0.01f}, smooth(0.66f, 0.60f, r));
            return {k, 1.0f, 0.06f};
        }
        case T_EAR: return {{0.80f, 0.72f, 0.80f}, 0.4f, 0.3f};
        case T_BONE: return {mixv({0.80f, 0.71f, 0.53f}, {0.93f, 0.87f, 0.74f}, a + 0.3f * b), 0.18f, 0.5f};
        case T_AIRWAY: return {mixv({0.70f, 0.78f, 0.80f}, {0.90f, 0.93f, 0.92f}, h.p->ra > 0.7f ? 0.5f + 0.5f * std::sin(q.y * 6.2f + PI) : 0.5f), 0.5f, 0.25f};
        case T_ARTERY: return {mixv({0.70f, 0.055f, 0.05f}, {0.85f, 0.13f, 0.10f}, b), 0.6f, 0.22f};
        case T_VEIN: return {mixv({0.13f, 0.16f, 0.42f}, {0.22f, 0.27f, 0.58f}, b), 0.6f, 0.22f};
        case T_HEART: {
            vec3 k = mixv({0.36f, 0.025f, 0.03f}, {0.60f, 0.09f, 0.08f}, noise(vec3{(q.x + q.y) * 3, (q.y - q.x) * 0.9f, q.z * 2}));
            const float groove = std::fabs(q.x - 1.2f - 0.42f * (q.y - 36)), top = std::fabs(q.y - 38.3f + 0.35f * (q.x - 1.9f));
            k = mixv(k, {0.90f, 0.70f, 0.32f}, 0.85f * std::max(smooth(0.75f, 0.35f, groove + 0.5f * (b - 0.5f)) * smooth(39, 37.6f, q.y), smooth(0.85f, 0.45f, top + 0.5f * (b - 0.5f))));       // fat in the furrows
            k = mixv(k, {0.80f, 0.08f, 0.06f}, smooth(0.16f, 0.10f, std::fabs(groove - 0.12f)) * smooth(39, 37.6f, q.y));
            return {veins(k, {0.75f, 0.10f, 0.08f}, 0.55f, 0.55f), 0.65f, 0.22f};
        }
        case T_LUNG: { const float cells = ridge(noise(q * 1.6f), 0.05f); return {mixv(mixv({0.84f, 0.46f, 0.44f}, {0.93f, 0.63f, 0.60f}, a), {0.62f, 0.28f, 0.28f}, 0.45f * cells), 0.45f, 0.32f}; }
        case T_LIVER: return {mixv({0.32f, 0.07f, 0.045f}, {0.50f, 0.15f, 0.10f}, a + 0.15f * c), 0.8f, 0.16f};
        case T_GALL: return {mixv({0.20f, 0.30f, 0.05f}, {0.38f, 0.48f, 0.12f}, a), 0.8f, 0.14f};
        case T_SPLEEN: return {mixv({0.30f, 0.05f, 0.14f}, {0.44f, 0.11f, 0.22f}, a), 0.75f, 0.18f};
        case T_KIDNEY: return {mixv({0.46f, 0.10f, 0.07f}, {0.62f, 0.19f, 0.13f}, a), 0.75f, 0.18f};
        case T_STOMACH: return {veins(mixv({0.80f, 0.45f, 0.40f}, {0.90f, 0.60f, 0.52f}, a), {0.65f, 0.12f, 0.10f}, 0.6f, 0.55f), 0.6f, 0.22f};
        case T_BOWEL: return {veins(mixv({0.83f, 0.47f, 0.41f}, {0.93f, 0.64f, 0.55f}, a + 0.12f * std::sin(alongTube(*h.p, q) * 5.5f)), {0.68f, 0.14f, 0.12f}, 1.1f, 0.5f), 0.7f, 0.18f};
        case T_COLON: return {veins(mixv({0.72f, 0.40f, 0.30f}, {0.84f, 0.54f, 0.42f}, a), {0.58f, 0.14f, 0.10f}, 0.9f, 0.4f), 0.6f, 0.22f};
        case T_GULLET: return {mixv({0.70f, 0.32f, 0.27f}, {0.84f, 0.46f, 0.40f}, noise(mul(q, {5, 1, 5}))), 0.5f, 0.28f};
        case T_BLADDER: return {veins(mixv({0.88f, 0.72f, 0.40f}, {0.95f, 0.83f, 0.56f}, a), {0.75f, 0.30f, 0.20f}, 0.8f, 0.4f), 0.75f, 0.15f};
        case T_URETER: return {{0.90f, 0.74f, 0.38f}, 0.5f, 0.25f};
        case T_PANCREAS: case T_GLAND: return {mixv({0.86f, 0.58f, 0.34f}, {0.93f, 0.74f, 0.50f}, b), 0.45f, 0.3f};
        case T_DIAPHRAGM: return {mixv({0.60f, 0.16f, 0.13f}, {0.86f, 0.70f, 0.62f}, smooth(8, 4.5f, length(vec2{q.x * 0.8f, q.z * 1.2f}))), 0.4f, 0.3f};
        case T_MOUTH: return {{0.66f, 0.22f, 0.20f}, 0.5f, 0.25f};
        case T_TONGUE: return {mixv({0.78f, 0.36f, 0.34f}, {0.86f, 0.48f, 0.45f}, c), 0.6f, 0.25f};
        case T_MUSCLE: {
            const bool wide = h.p->organ == O_MUSCLE_CHEST, back = h.p->organ == O_MUSCLE_BACK;
            const float f = noise(wide ? vec3{q.x * 0.5f, q.y * 5 + q.x * 1.2f, 0} : back ? vec3{q.x * 5 - q.y * 0.8f, q.y * 0.5f, 3} : vec3{q.x * 5.5f, q.y * 0.6f, q.z * 5});
            vec3 k = mixv({0.44f, 0.05f, 0.045f}, {0.72f, 0.19f, 0.15f}, f);
            const vec3 e{(q.x - h.p->a.x) / h.p->b.x, (q.y - h.p->a.y) / h.p->b.y, 0};
            if (h.p->shape == BALL) k = mixv(k, {0.88f, 0.76f, 0.68f}, smooth(0.86f, 0.99f, length(e)));                      // sinew at the ends
            return {k, 0.45f, 0.3f};
        }
        default: return {{0.6f, 0.3f, 0.3f}, 0.4f, 0.3f};
    }
}
int main(int argc, char** argv) {
    if (argc < 3) return 1;
    if (!strcmp(argv[1], "table")) {
        FILE* f = fopen(argv[2], "w");
        const TableGpu& t = table();
        fprintf(f, "{\"cell\":[");
        for (int i = 0; i < CX * CY * CZ; i++) for (int k = 0; k < 4; k++) fprintf(f, "%s%u", i + k ? "," : "", t.cell[i][k]);
        fprintf(f, "],\"part\":[");
        for (size_t i = 0; i < std::size(t.part); i++) { const PartGpu& p = t.part[i]; fprintf(f, "%s[%g,%g,%g,%g,%g,%g,%g,%g,%u,%u]", i ? "," : "", p.a.x, p.a.y, p.a.z, p.ra, p.b.x, p.b.y, p.b.z, p.rb, p.tissue, p.shape); }
        fprintf(f, "],\"organ\":[");
        for (int o = 0; o < ORGANS; o++) {
            vec3 c;
            for (vec3 g : grains(Organ(o))) c += g * (1.f / GRAINS);
            const Info& i = INFO[o];
            fprintf(f, "%s{\"key\":\"%s\",\"name\":\"%s\",\"job\":\"%s\",\"lost\":\"%s\",\"spare\":%g,\"ends\":%g,\"gush\":%g,\"at\":[%.2f,%.2f,%.2f]}", o ? "," : "", i.key, i.name, i.job, i.lost, i.spare, i.ends, i.gush, c.x, c.y, c.z);
        }
        fprintf(f, "],\"view\":{");
        bool first = true;
        for (const View& v : VIEWS) fprintf(f, "%s\"%s\":[%g,%g,%g,%g,%g,%g]", first ? "" : ",", v.name, v.yaw, v.pitch, v.lo.x, v.lo.y, v.hi.x, v.hi.y), first = false;
        fprintf(f, "}}\n"), fclose(f);
        return 0;
    }
    const View* v = nullptr;
    for (const View& k : VIEWS) if (!strcmp(k.name, argv[1])) v = &k;
    if (!v || argc < 4) return 2;
    const float S = float(atof(argv[3]));
    const int W = int((v->hi.x - v->lo.x) * S), H = int((v->hi.y - v->lo.y) * S), AA = 2;
    std::vector<uint8_t> out(size_t(W * H * 4));
    const float cy = std::cos(v->yaw * PI / 180), sy = std::sin(v->yaw * PI / 180), cp = std::cos(v->pitch * PI / 180), sp = std::sin(v->pitch * PI / 180);
    const vec3 mid{0, 35, 0};
    auto toBody = [&](vec3 p) { p = p - mid; p = {p.x, cp * p.y + sp * p.z, -sp * p.y + cp * p.z}; return vec3{cy * p.x - sy * p.z, p.y, sy * p.x + cy * p.z} + mid; };
    auto toView = [&](vec3 p) { p = p - mid; p = {cy * p.x + sy * p.z, p.y, -sy * p.x + cy * p.z}; return vec3{p.x, cp * p.y - sp * p.z, sp * p.y + cp * p.z} + mid; };
    std::vector<Kid> all;
    for (const Part& p : parts()) if (keep(*v, p) && !p.unseen) {
        Kid k{&p, p.tissue, {}, 0};
        if (p.shape == TUBE) k.c = (p.a + p.b) * 0.5f, k.r = 0.5f * length(p.b - p.a) + std::max(p.ra, p.rb);
        else if (p.shape == RIBS) k.c = p.a - vec3{0, 0.5f * p.b.y * (p.rb - 1), 0}, k.r = 17;
        else k.c = p.a, k.r = std::max({p.b.x, p.b.y, p.b.z}) + 0.6f;
        all.push_back(k);
    }
    const vec3 key = normalize(vec3{-0.45f, 0.62f, 0.75f}), fill = normalize(vec3{0.8f, 0.1f, 0.5f}), rimL = normalize(vec3{0.35f, 0.45f, -0.55f});
    const vec3 dir = toBody(vec3{0, 0, -1} + mid) - mid, L = toBody(key + mid) - mid, L2 = toBody(fill + mid) - mid, L3 = toBody(rimL + mid) - mid;
    constexpr int TILE = 24;
    std::atomic<int> next{0};
    const int tx = (W + TILE - 1) / TILE, ty = (H + TILE - 1) / TILE;
    auto work = [&] {
        for (int t; (t = next++) < tx * ty;) {
            const int x0 = (t % tx) * TILE, y0 = (t / tx) * TILE;
            const float px = v->lo.x + (float(x0) + TILE * 0.5f) / S, py = v->hi.y - (float(y0) + TILE * 0.5f) / S, pr = TILE * 0.72f / S;
            std::vector<Kid> near, round_;                  // what the rays of this tile can meet, and what may throw a shadow on that
            for (const Kid& k : all) { const vec3 c = toView(k.c); const float d = std::hypot(c.x - px, c.y - py) - k.r - pr; if (d < 0.6f) near.push_back(k); if (d < 5) round_.push_back(k); }
            if (near.empty() && v->shell < -9) continue;
            for (int y = y0; y < std::min(y0 + TILE, H); y++) for (int x = x0; x < std::min(x0 + TILE, W); x++) {
                vec3 sum;
                float cover = 0;
                for (int s = 0; s < AA * AA; s++) {
                    const vec3 p{v->lo.x + (float(x) + (float(s % AA) + 0.5f) / AA) / S, v->hi.y - (float(y) + (float(s / AA) + 0.5f) / AA) / S, 22};
                    vec3 q = toBody(p);
                    Hit3 h;
                    float go = 0;
                    bool hit = false;
                    for (int i = 0; i < 220 && go < 46; i++) {
                        h = scene(*v, near, q);
                        if (h.d < 0.012f) { hit = true; break; }
                        const float st = std::max(h.d * (h.d < 0.8f ? 0.45f : 0.72f), 0.010f);
                        q += dir * st, go += st;
                    }
                    if (!hit) continue;
                    const float e = 0.035f;
                    auto D = [&](vec3 o) { return scene(*v, near, q + o).d; };
                    vec3 n = normalize(vec3{D({e, 0, 0}) - D({-e, 0, 0}), D({0, e, 0}) - D({0, -e, 0}), D({0, 0, e}) - D({0, 0, -e})} + vec3{1e-7f, 0, 0});
                    if (dot(n, dir) > 0) n = n - dir * (1.05f * dot(n, dir)), n = normalize(n);
                    // fine unevenness of what is wet
                    const vec3 w{noise(q * 5 + vec3{9, 0, 0}) - 0.5f, noise(q * 5 + vec3{0, 9, 0}) - 0.5f, noise(q * 5 + vec3{0, 0, 9}) - 0.5f};
                    const vec3 m = normalize(n + w * 0.10f);
                    const Mat k = matter(*v, h, q, n);
                    float sh = 1, ao = 0;
                    for (float r = 0.25f; r < 9 && sh > 0.05f;) { const float d = scene(*v, round_, q + n * 0.06f + L * r).d; sh = std::min(sh, sat(0.5f + 5 * d / r)); r += clampf(d, 0.18f, 1.3f); }
                    for (int i = 1; i <= 5; i++) { const float r = 0.28f * float(i * i) * 0.45f; ao += (r - std::min(scene(*v, round_, q + n * r).d, r)) / r * (1.f / float(i + 1)); }
                    ao = sat(1 - 0.62f * ao);
                    const vec3 eye = -dir;
                    auto spec = [&](vec3 l) { const float nh = std::max(dot(m, normalize(l + eye)), 0.f), g = 2 / sq(k.rough * k.rough + 0.004f); return std::pow(nh, std::min(g, 900.f)) * (0.05f + 0.55f * k.gloss); };
                    const float nl = dot(m, L), wrap = sat((nl + 0.30f) / 1.30f) * lerp(1, sh, 0.86f), edge = std::pow(1 - sat(dot(n, eye)), 3.f);
                    vec3 c = mul(k.c, vec3{1.02f, 0.98f, 0.94f}) * (0.98f * wrap) + mul(k.c, vec3{0.62f, 0.70f, 0.82f}) * (0.30f * sat(dot(m, L2) * 0.5f + 0.5f) * ao) + mul(k.c, vec3{0.55f, 0.5f, 0.5f}) * (0.34f * ao);
                    c += mul(k.c, {0.9f, 0.25f, 0.18f}) * (0.22f * sat(0.5f - std::fabs(nl)) * ao);                    // light that comes out again beside where it went in
                    c += vec3{1, 0.97f, 0.93f} * (spec(L) * sh) + vec3{0.8f, 0.88f, 1} * (0.35f * spec(L2) * ao) + vec3{0.9f, 0.9f, 1} * (0.20f * edge * sat(dot(n, L3) + 0.6f) * ao);
                    c = c * (0.45f + 0.55f * ao);
                    sum += c, cover += 1;
                }
                if (cover <= 0) continue;
                sum = sum * (1 / cover);
                uint8_t* o = &out[size_t((y * W + x) * 4)];
                auto g = [](float a) { a = std::max(a, 0.f); a = a * (1 + a * 0.12f) / (1 + a * 0.30f) * 1.08f; return uint8_t(clampf(std::pow(a, 1 / 1.25f), 0, 1) * 255 + 0.5f); };
                o[0] = g(sum.x), o[1] = g(sum.y), o[2] = g(sum.z), o[3] = uint8_t(cover / float(AA * AA) * 255);
            }
        }
    };
    std::vector<std::thread> th;
    for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); i++) th.emplace_back(work);
    for (auto& t : th) t.join();
    FILE* f = fopen(argv[2], "wb");
    fprintf(f, "%d %d\n", W, H), fwrite(out.data(), 1, out.size(), f), fclose(f);
}
