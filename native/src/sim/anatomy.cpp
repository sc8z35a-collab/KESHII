#include "sim/anatomy.h"

#include <algorithm>
#include <cmath>

#include "sim/eraser.h"

namespace anat {
static float hash1(uint32_t x) { x ^= x >> 16, x *= 0x7feb352du, x ^= x >> 15, x *= 0x846ca68bu, x ^= x >> 16; return float(x & 0xffffff) / 16777216.f; }
static vec3 closest(vec3 a, vec3 b, vec3 q) { const vec3 d = b - a; return a + d * sat(dot(q - a, d) / std::max(len2(d), 1e-6f)); }
static float between(vec3 a, vec3 b, vec3 c, vec3 d) {      // two stretches of line
    vec3 p = closest(a, b, (c + d) * 0.5f), q;
    for (int i = 0; i < 12; i++) q = closest(c, d, p), p = closest(a, b, q);
    return length(p - q);
}
static std::vector<Part> build() {
    std::vector<Part> v;
    auto ball = [&](Tissue t, Organ o, vec3 c, vec3 r, float turn = 0, bool unseen = false) { v.push_back({t, o, BALL, c, turn, r, 0, unseen}); };
    auto tube = [&](Tissue t, Organ o, std::initializer_list<vec4> p) { const vec4* q = nullptr; for (const vec4& k : p) { if (q) v.push_back({t, o, TUBE, q->xyz(), q->w, k.xyz(), k.w}); q = &k; } };
    // ---- the head
    ball(T_BRAIN, O_THOUGHT, {0, 61.4f, -0.6f}, {11.2f, 6.3f, 5.6f});
    ball(T_NONE, O_THOUGHT, {0, 62, 2.6f}, {9.4f, 5.2f, 2.6f}, 0, true);                                  // behind the brow
    ball(T_NONE, O_MOTOR_R, {5.4f, 64.0f, -1.0f}, {5.2f, 3.2f, 2.0f}, 0, true), ball(T_NONE, O_MOTOR_L, {-5.4f, 64.0f, -1.0f}, {5.2f, 3.2f, 2.0f}, 0, true);      // crosswise
    ball(T_NONE, O_SIGHT, {0, 60.4f, -4.4f}, {6.4f, 3.6f, 1.6f}, 0, true);
    ball(T_NONE, O_MEMORY, {4.8f, 58.4f, -0.8f}, {2.8f, 1.3f, 2.0f}, 0, true), ball(T_NONE, O_MEMORY, {-4.8f, 58.4f, -0.8f}, {2.8f, 1.3f, 2.0f}, 0, true);
    ball(T_NONE, O_DREAD, {3.4f, 58.6f, 1.8f}, {1.5f, 1.1f, 1.0f}, 0, true), ball(T_NONE, O_DREAD, {-3.4f, 58.6f, 1.8f}, {1.5f, 1.1f, 1.0f}, 0, true);
    ball(T_CEREBELLUM, O_BALANCE, {0, 55.0f, -4.4f}, {5.4f, 2.3f, 2.3f});
    tube(T_STEM, O_STEM, {{0, 57.4f, -2.4f, 1.8f}, {0, 53.6f, -3.6f, 1.6f}, {0, 50.6f, -5.0f, 1.2f}});
    for (float s : {1.f, -1.f}) {
        ball(T_EYE, s > 0 ? O_EYE_L : O_EYE_R, {6.2f * s, 55, 5.4f}, {2.6f, 2.6f, 2.5f});
        tube(T_NERVE, s > 0 ? O_EYE_L : O_EYE_R, {{5.6f * s, 55.2f, 3.0f, 0.45f}, {2.4f * s, 56.4f, 0.8f, 0.42f}, {0.4f * s, 57.0f, -0.8f, 0.42f}});
        ball(T_EAR, s > 0 ? O_EAR_L : O_EAR_R, {12.1f * s, 55.6f, -0.8f}, {1.1f, 1.2f, 1.1f});
        tube(T_NERVE, s > 0 ? O_EAR_L : O_EAR_R, {{11.0f * s, 55.4f, -1.0f, 0.32f}, {1.6f * s, 54.2f, -3.4f, 0.32f}});
        ball(T_GLAND, O_TONGUE, {8.6f * s, 48.2f, 3.0f}, {1.5f, 1.8f, 1.2f});                             // spittle
        ball(T_GLAND, O_LARYNX, {1.9f * s, 43.4f, 2.6f}, {1.0f, 1.6f, 0.7f});                             // and the gland at the throat
        tube(T_MUSCLE, O_TONGUE, {{10.4f * s, 53.2f, 3.6f, 1.4f}, {9.6f * s, 47.4f, 4.2f, 1.7f}});        // jaw
    }
    ball(T_MOUTH, O_TONGUE, {0, 48.7f, 5.2f}, {4.3f, 1.3f, 2.9f});
    ball(T_TONGUE, O_TONGUE, {0, 47.7f, 4.4f}, {3.2f, 1.15f, 3.0f});
    tube(T_MOUTH, O_GULLET, {{0, 48.6f, 2.4f, 1.3f}, {0, 45.6f, 0.4f, 1.2f}});
    // ---- the way of the air
    tube(T_AIRWAY, O_LARYNX, {{0, 46.0f, 1.9f, 1.25f}, {0, 43.4f, 1.7f, 1.55f}});
    tube(T_AIRWAY, O_WINDPIPE, {{0, 43.2f, 1.6f, 1.15f}, {0, 38.8f, 0.0f, 1.10f}});
    for (float s : {1.f, -1.f}) {
        const Organ lung = s > 0 ? O_LUNG_L : O_LUNG_R;
        tube(T_AIRWAY, O_WINDPIPE, {{0, 38.8f, 0.0f, 0.95f}, {4.4f * s, 36.6f, -0.8f, 0.75f}});
        tube(T_AIRWAY, lung, {{4.4f * s, 36.6f, -0.8f, 0.62f}, {7.4f * s, 39.6f, -0.4f, 0.42f}, {9.4f * s, 41.4f, 0.4f, 0.28f}}), tube(T_AIRWAY, lung, {{4.4f * s, 36.6f, -0.8f, 0.62f}, {8.2f * s, 34.4f, -1.4f, 0.42f}, {10.0f * s, 31.8f, -1.0f, 0.28f}});
        tube(T_ARTERY, O_VESSEL_LUNG, {{1.2f, 39.0f, 1.6f, 0.95f}, {5.0f * s, 37.8f, 0.6f, 0.70f}, {8.6f * s, 37.4f, 1.0f, 0.42f}});
        tube(T_VEIN, O_VESSEL_LUNG, {{1.0f, 36.4f, -0.4f, 0.75f}, {5.2f * s, 35.2f, -1.6f, 0.55f}, {8.4f * s, 33.6f, 0.4f, 0.36f}});
        ball(T_LUNG, lung, {8.0f * s, 37.6f, -0.4f}, {5.2f, 7.4f, 5.7f}, -0.10f * s);
    }
    v.push_back({T_DIAPHRAGM, O_DIAPHRAGM, DOME, {0, 24.6f, 0}, 0.55f, {13.7f, 7.0f, 7.1f}, 28.6f});
    // ---- heart and vessels
    ball(T_HEART, O_HEART, {1.9f, 36.0f, 2.8f}, {3.8f, 4.7f, 3.3f}, 0.55f);
    tube(T_ARTERY, O_AORTA, {{1.4f, 39.0f, 2.2f, 1.25f}, {0.6f, 41.6f, 1.2f, 1.25f}, {1.4f, 41.9f, -1.4f, 1.20f}, {2.2f, 39.4f, -3.2f, 1.10f}, {2.2f, 30.0f, -3.5f, 1.00f}, {1.8f, 13.5f, -3.6f, 0.90f}});
    tube(T_VEIN, O_CAVA, {{-1.6f, 42.2f, 1.4f, 1.05f}, {-1.2f, 37.6f, 1.8f, 1.20f}}), tube(T_VEIN, O_CAVA, {{-1.0f, 34.4f, 1.0f, 1.20f}, {-2.0f, 30.0f, -2.4f, 1.15f}, {-2.0f, 13.5f, -3.4f, 1.05f}});
    for (float s : {1.f, -1.f}) {
        tube(T_ARTERY, s > 0 ? O_CAROTID_L : O_CAROTID_R, {{0.9f + 0.5f * s, 42.2f, 0.4f, 0.62f}, {3.0f * s, 45.2f, 0.6f, 0.60f}, {4.0f * s, 51.0f, -0.6f, 0.55f}, {3.6f * s, 56.2f, -0.6f, 0.42f}});
        tube(T_VEIN, s > 0 ? O_CAROTID_L : O_CAROTID_R, {{-1.6f + 0.9f * s, 42.4f, 1.6f, 0.62f}, {4.4f * s, 45.4f, 1.6f, 0.62f}, {5.4f * s, 51.4f, -0.2f, 0.55f}});
        tube(T_ARTERY, s > 0 ? O_VESSEL_ARM_L : O_VESSEL_ARM_R, {{2.6f * s, 43.6f, 0.6f, 0.58f}, {9.0f * s, 44.6f, 0.4f, 0.55f}, {14.9f * s, 45.4f, 0.6f, 0.48f}});
        tube(T_VEIN, s > 0 ? O_VESSEL_ARM_L : O_VESSEL_ARM_R, {{3.2f * s, 43.0f, 2.0f, 0.55f}, {9.4f * s, 43.6f, 1.8f, 0.52f}, {14.9f * s, 44.4f, 1.6f, 0.45f}});
        tube(T_ARTERY, s > 0 ? O_KIDNEY_L : O_KIDNEY_R, {{1.8f * s, 21.6f, -3.4f, 0.52f}, {6.4f * s, 20.6f, -4.2f, 0.44f}});
        tube(T_ARTERY, s > 0 ? O_MUSCLE_LEG_L : O_MUSCLE_LEG_R, {{1.8f * s, 13.8f, -3.6f, 0.70f}, {5.6f * s, 8.6f, -2.0f, 0.58f}, {8.6f * s, 2.4f, 0.6f, 0.42f}});
        tube(T_VEIN, s > 0 ? O_MUSCLE_LEG_L : O_MUSCLE_LEG_R, {{-2.0f * -s, 13.8f, -2.4f, 0.70f}, {6.6f * s, 8.0f, -0.8f, 0.58f}, {9.6f * s, 2.2f, 1.8f, 0.42f}});
        // ---- nerves
        tube(T_NERVE, s > 0 ? O_NERVE_ARM_L : O_NERVE_ARM_R, {{0.5f * s, 47.0f, -6.4f, 0.48f}, {7.0f * s, 46.0f, -3.0f, 0.44f}, {14.9f * s, 45.8f, -0.8f, 0.38f}});
        tube(T_NERVE, s > 0 ? O_NERVE_LEG_L : O_NERVE_LEG_R, {{0.5f * s, 11.6f, -6.6f, 0.52f}, {5.4f * s, 7.6f, -4.4f, 0.48f}, {9.8f * s, 1.2f, -1.4f, 0.38f}});
        for (float y : {40.f, 33.f, 26.f, 19.f}) tube(T_NERVE, y > 30 ? O_CORD_CHEST : O_CORD_WAIST, {{0.4f * s, y, -6.7f, 0.28f}, {12.6f * s, y - 1.6f, -4.6f, 0.20f}});
        // ---- water
        ball(T_KIDNEY, s > 0 ? O_KIDNEY_L : O_KIDNEY_R, {7.8f * s, 20.4f + 0.5f * s, -4.6f}, {2.3f, 3.8f, 1.9f}, 0.16f * s);
        ball(T_GLAND, s > 0 ? O_KIDNEY_L : O_KIDNEY_R, {7.0f * s, 24.9f + 0.5f * s, -4.7f}, {1.4f, 0.8f, 0.9f}, -0.3f * s);
        tube(T_URETER, s > 0 ? O_URETER_L : O_URETER_R, {{6.0f * s, 19.6f, -4.2f, 0.40f}, {4.2f * s, 12.0f, -3.9f, 0.34f}, {1.9f * s, 6.6f, 0.6f, 0.34f}});
        // ---- what holds it upright and moves it
        tube(T_BONE, O_MUSCLE_CHEST, {{1.0f * s, 42.6f, 6.0f, 0.55f}, {8.0f * s, 43.6f, 5.0f, 0.50f}, {13.6f * s, 45.2f, 1.6f, 0.62f}});
        ball(T_BONE, O_MUSCLE_BACK, {8.8f * s, 40.0f, -6.2f}, {2.7f, 3.8f, 0.5f}, 0.2f * s);
        tube(T_BONE, O_HIP, {{0.8f * s, 5.6f, -5.0f, 1.0f}, {7.2f * s, 8.2f, -3.4f, 0.9f}, {11.4f * s, 6.4f, 0.2f, 0.9f}, {11.6f * s, 1.5f, 0.8f, 0.95f}});
        ball(T_MUSCLE, O_MUSCLE_CHEST, {6.6f * s, 38.6f, 7.0f}, {6.4f, 5.2f, 0.9f}, 0.15f * s);
        ball(T_MUSCLE, O_MUSCLE_BELLY, {3.3f * s, 18.6f, 7.0f}, {3.1f, 12.0f, 0.9f}), ball(T_MUSCLE, O_MUSCLE_BELLY, {14.0f * s, 20.0f, 0}, {0.9f, 11.0f, 5.6f});
        ball(T_MUSCLE, O_MUSCLE_BACK, {4.6f * s, 27.0f, -7.0f}, {4.2f, 18.0f, 0.9f});
        ball(T_MUSCLE, s > 0 ? O_MUSCLE_LEG_L : O_MUSCLE_LEG_R, {9.2f * s, 3.6f, 1.0f}, {5.0f, 3.5f, 6.2f});
    }
    ball(T_BLADDER, O_BLADDER, {0, 6.4f, 2.8f}, {3.7f, 2.7f, 2.9f});
    tube(T_URETER, O_URETHRA, {{0, 3.9f, 3.1f, 0.62f}, {0, 0.0f, 3.6f, 0.55f}});
    tube(T_BONE, O_SPINE, {{0, 4.0f, -5.0f, 1.35f}, {0, 28.0f, -5.0f, 1.35f}, {0, 50.4f, -4.9f, 1.05f}});
    tube(T_CORD, O_CORD_NECK, {{0, 50.8f, -5.6f, 0.75f}, {0, 45.6f, -6.8f, 0.68f}}), tube(T_CORD, O_CORD_CHEST, {{0, 45.6f, -6.8f, 0.68f}, {0, 26.0f, -6.9f, 0.62f}}), tube(T_CORD, O_CORD_WAIST, {{0, 26.0f, -6.9f, 0.62f}, {0, 11.0f, -6.8f, 0.55f}});
    v.push_back({T_BONE, O_RIBS, RIBS, {0, 43.2f, -0.2f}, 0.52f, {13.55f, 2.55f, 6.45f}, 6});              // six hoops
    tube(T_BONE, O_RIBS, {{0, 42.8f, 6.3f, 0.62f}, {0, 34.0f, 6.6f, 0.55f}});
    // ---- the way of the food
    tube(T_GULLET, O_GULLET, {{0, 45.4f, -0.3f, 0.85f}, {0, 37.0f, -1.9f, 0.80f}, {1.2f, 30.6f, -1.4f, 0.80f}, {4.2f, 28.2f, 0.0f, 0.95f}});
    ball(T_STOMACH, O_STOMACH, {7.2f, 26.4f, 1.4f}, {4.7f, 3.5f, 4.1f}, 0.45f);
    tube(T_STOMACH, O_STOMACH, {{4.6f, 24.0f, 2.4f, 2.0f}, {1.2f, 22.4f, 2.6f, 1.45f}, {-1.8f, 23.0f, 1.8f, 1.05f}});
    ball(T_LIVER, O_LIVER, {-5.4f, 27.2f, 1.0f}, {8.0f, 3.6f, 5.4f}, 0.12f), ball(T_LIVER, O_LIVER, {1.6f, 28.4f, 3.0f}, {4.4f, 1.8f, 2.8f}, 0.05f);
    ball(T_GALL, O_GALL, {-5.8f, 23.4f, 4.0f}, {1.1f, 1.8f, 1.1f}, 0.2f);
    ball(T_SPLEEN, O_SPLEEN, {11.4f, 26.2f, -3.6f}, {1.7f, 3.1f, 2.4f}, 0.2f);
    tube(T_PANCREAS, O_PANCREAS, {{-1.6f, 21.4f, -1.2f, 1.25f}, {3.6f, 22.4f, -2.0f, 1.10f}, {8.8f, 24.0f, -2.6f, 0.75f}});
    tube(T_COLON, O_COLON, {{-10.7f, 8.2f, 1.4f, 1.85f}, {-11.0f, 19.0f, 1.2f, 1.75f}, {-7.6f, 20.4f, 4.4f, 1.6f}, {0.0f, 19.2f, 5.0f, 1.6f}, {7.8f, 20.6f, 4.2f, 1.6f}, {11.1f, 19.8f, 0.6f, 1.6f}, {11.0f, 9.4f, 0.0f, 1.5f}, {6.6f, 6.0f, -2.6f, 1.45f}, {0.6f, 4.2f, -2.9f, 1.4f}, {0, 0.0f, -4.4f, 1.0f}});
    tube(T_COLON, O_COLON, {{-10.0f, 7.0f, 2.2f, 0.55f}, {-7.6f, 5.0f, 3.0f, 0.42f}});                    // a blind end nobody needs
    {   // the small bowel: one long tube laid in turns, three deep
        vec3 was{-1.8f, 23.0f, 1.8f};
        for (int layer = 0; layer < 3; layer++) for (int row = 0; row < 4; row++) {
            const int k = layer * 4 + row;
            const float y = layer & 1 ? 9.0f + 2.7f * float(row) : 17.2f - 2.7f * float(row), z = 4.5f - 2.8f * float(layer), side = k & 1 ? 1.f : -1.f, wide = 7.6f - 0.6f * float((k * 7) % 3);
            for (int i = 0; i < 4; i++) {                  // it never lies straight
                const float u = float(i) / 3;
                const vec3 q{side * wide * (1 - 2 * u), y + 1.05f * std::sin(u * 7.5f + float(k) * 1.9f) * (i == 0 || i == 3 ? 0.4f : 1.f), z + 0.55f * std::sin(u * 5.1f + float(k) * 2.7f)};
                tube(T_BOWEL, O_BOWEL, {{was, 1.22f}, {q, i == 1 ? 1.38f : 1.24f}}), was = q;
            }
        }
        tube(T_BOWEL, O_BOWEL, {{was, 1.15f}, {{-9.6f, 8.6f, 1.0f}, 1.15f}});
    }
    std::stable_sort(v.begin(), v.end(), [](const Part& a, const Part& b) { return a.tissue < b.tissue; });
    return v;
}
const std::vector<Part>& parts() { static const std::vector<Part> v = build(); return v; }

float distance(const Part& k, vec3 q) {
    if (k.shape == TUBE) {
        const vec3 ba = k.b - k.a, pa = q - k.a;
        const float h = sat(dot(pa, ba) / std::max(len2(ba), 1e-6f));
        return length(pa - ba * h) - lerp(k.ra, k.rb, h);
    }
    if (k.shape == RIBS) {
        const vec3 p = q - k.a;
        const float i = clampf(std::round(-p.y / k.b.y), 0, k.rb - 1), y = p.y + i * k.b.y + 0.10f * p.z;       // they slope forward
        const vec2 e{p.x / k.b.x, p.z / k.b.z};
        const float l = std::max(length(e), 1e-3f), ring = (l - 1) * std::min(k.b.x, k.b.z) / std::max(length(vec2{e.x * k.b.z / k.b.x, e.y}) / l, 0.3f);
        return std::sqrt(ring * ring + y * y) - k.ra;
    }
    vec3 p = q - k.a;
    if (k.shape == BALL && k.ra != 0) { const float c = std::cos(k.ra), s = std::sin(k.ra); p = {c * p.x + s * p.y, -s * p.x + c * p.y, p.z}; }
    const vec3 e{p.x / k.b.x, p.y / k.b.y, p.z / k.b.z}, g{e.x / k.b.x, e.y / k.b.y, e.z / k.b.z};
    const float k0 = length(e), k1 = std::max(length(g), 1e-5f), d = k0 < 1e-3f ? -std::min({k.b.x, k.b.y, k.b.z}) : k0 * (k0 - 1) / k1;
    if (k.shape == DOME) return std::max(std::fabs(d) - k.ra * 0.5f, k.rb - q.y);
    return d;
}
Tissue at(vec3 q, Organ* which, float* deep) {
    for (const Part& p : parts()) if (!p.unseen) if (const float d = distance(p, q); d < 0) { if (which) *which = p.organ; if (deep) *deep = -d; return p.tissue; }
    // bone round the brain, and flesh where there is nothing else
    static const Part& brain = *std::find_if(parts().begin(), parts().end(), [](const Part& p) { return p.tissue == T_BRAIN; });
    if (const float d = distance(brain, q); d < 1.15f && q.y > 54.7f) { if (which) *which = O_SKULL; if (deep) *deep = 1.15f - d; return T_BONE; }
    if (which) *which = ORGANS;
    if (deep) *deep = 0;
    return T_MUSCLE;
}

const Info INFO[ORGANS] = {
    {"thought", "前頭葉", "考える・決める・言葉を組み立てる", "目的のある行動と会話ができなくなる", 0.15f, 0.70f, 0.25f},
    {"motor_l", "右の運動野", "体の左側を動かす(左右が逆になっている)", "左腕と左足が動かなくなる", 0.10f, 0.60f, 0.20f},
    {"motor_r", "左の運動野", "体の右側を動かす(左右が逆になっている)", "右腕と右足が動かなくなる", 0.10f, 0.60f, 0.20f},
    {"sight", "視覚野", "目から届いた信号を像にする", "目が無事でも見えなくなる", 0.15f, 0.65f, 0.20f},
    {"memory", "海馬", "新しい出来事を覚える・思い出す", "新しいことを覚えられず、相手の名前が出てこなくなる", 0.10f, 0.70f, 0.10f},
    {"dread", "扁桃体", "危険を感じて怖がる", "何も怖がらなくなり、危ない所へ近づく", 0.20f, 0.80f, 0.10f},
    {"balance", "小脳", "体のつり合いをとる・動きをなめらかにする", "ふらつき、まっすぐ歩けず、よく転ぶ", 0.10f, 0.70f, 0.25f},
    {"stem", "脳幹", "呼吸と心臓を動かし、起きていさせる", "息と心臓が止まり、すぐに死ぬ", 0.05f, 0.35f, 0.40f},
    {"cord_neck", "脊髄(首)", "脳と体をつなぐ", "首から下が全部動かず、息もできなくなる", 0.05f, 0.45f, 0.10f},
    {"cord_chest", "脊髄(胸)", "脳と胴・足をつなぐ", "足が動かず、胸から下の感覚がなくなる", 0.05f, 0.40f, 0.10f},
    {"cord_waist", "脊髄(腰)", "脳と足・膀胱をつなぐ", "足が動かず、尿をがまんできなくなる", 0.05f, 0.40f, 0.10f},
    {"nerve_arm_l", "左腕の神経", "左腕に命令を伝え、痛みを返す", "左腕がだらりと垂れる", 0.10f, 0.35f, 0.05f},
    {"nerve_arm_r", "右腕の神経", "右腕に命令を伝え、痛みを返す", "右腕がだらりと垂れる", 0.10f, 0.35f, 0.05f},
    {"nerve_leg_l", "左足の神経", "左足に命令を伝え、痛みを返す", "左足を引きずる", 0.10f, 0.35f, 0.05f},
    {"nerve_leg_r", "右足の神経", "右足に命令を伝え、痛みを返す", "右足を引きずる", 0.10f, 0.35f, 0.05f},
    {"eye_l", "左目と視神経", "光を受けて脳へ送る", "左側が見えなくなる", 0.20f, 0.55f, 0.15f},
    {"eye_r", "右目と視神経", "光を受けて脳へ送る", "右側が見えなくなる", 0.20f, 0.55f, 0.15f},
    {"ear_l", "左の内耳", "音を聞く・傾きを感じる", "左の耳が聞こえなくなる", 0.15f, 0.60f, 0.05f},
    {"ear_r", "右の内耳", "音を聞く・傾きを感じる", "右の耳が聞こえなくなる", 0.15f, 0.60f, 0.05f},
    {"tongue", "口と舌", "話す・味わう・のみこむ", "はっきり話せなくなる", 0.30f, 0.85f, 0.30f},
    {"larynx", "のど(声帯)", "息をふるわせて声を出す", "声が出なくなる", 0.10f, 0.45f, 0.30f},
    {"windpipe", "気管", "空気を肺へ通す", "空気がもれて、苦しくなる", 0.12f, 0.50f, 0.20f},
    {"lung_l", "左の肺", "血に酸素を入れる", "しぼんで息が半分になり、血のあわを吐く", 0.08f, 0.75f, 0.60f},
    {"lung_r", "右の肺", "血に酸素を入れる", "しぼんで息が半分になり、血のあわを吐く", 0.08f, 0.75f, 0.60f},
    {"diaphragm", "横隔膜", "肺をふくらませる", "息が浅くなる", 0.15f, 0.75f, 0.15f},
    {"heart", "心臓", "血を全身へ送る", "血が送れなくなり、数秒で気を失って死ぬ", 0.03f, 0.22f, 1.60f},
    {"aorta", "大動脈", "心臓から出る一番太い血管", "あっという間に血を失う", 0.02f, 0.30f, 2.40f},
    {"cava", "大静脈", "血を心臓へ戻す", "おなかの中に血がたまり、力が抜ける", 0.03f, 0.35f, 1.60f},
    {"carotid_l", "左の頸動脈と頸静脈", "脳へ血を送る", "激しく血が出て、気が遠くなる", 0.03f, 0.35f, 1.70f},
    {"carotid_r", "右の頸動脈と頸静脈", "脳へ血を送る", "激しく血が出て、気が遠くなる", 0.03f, 0.35f, 1.70f},
    {"vessel_arm_l", "左腕の血管", "左腕へ血を送る", "腕の力が抜けていく", 0.05f, 0.45f, 0.80f},
    {"vessel_arm_r", "右腕の血管", "右腕へ血を送る", "腕の力が抜けていく", 0.05f, 0.45f, 0.80f},
    {"vessel_lung", "肺の血管", "心臓と肺の間で血を通わせる", "胸の中に血がたまり、息ができなくなる", 0.05f, 0.50f, 1.50f},
    {"gullet", "食道", "食べた物を胃へ送る", "食べ物がのみこめなくなる", 0.10f, 0.50f, 0.25f},
    {"stomach", "胃", "食べた物をためて溶かす", "中身がもれて、強い痛みと吐血が起きる", 0.10f, 0.75f, 0.50f},
    {"bowel", "小腸", "栄養を血に取りこむ", "中身がもれて、おなかの中が腐りはじめる", 0.12f, 0.80f, 0.45f},
    {"colon", "大腸", "水分を取りこみ、残りを外へ送る", "ばい菌がおなかの中へもれて、高い熱が出る", 0.12f, 0.80f, 0.35f},
    {"liver", "肝臓", "毒を消し、血を固まらせるもとを作る", "血が止まりにくくなり、毒がたまる", 0.25f, 0.85f, 1.10f},
    {"gall", "胆のう", "あぶらを溶かす液をためる", "消化が悪くなる", 0.30f, 0.90f, 0.15f},
    {"pancreas", "すい臓", "消化の液と、体の燃料を調節する物を作る", "やせて力が出なくなる", 0.25f, 0.85f, 0.30f},
    {"spleen", "ひ臓", "ばい菌と戦う・血をためておく", "激しく血が出て、病気にかかりやすくなる", 0.10f, 0.70f, 1.20f},
    {"kidney_l", "左の腎臓", "血をきれいにして尿を作る", "片方だけなら生きられる", 0.15f, 0.70f, 0.90f},
    {"kidney_r", "右の腎臓", "血をきれいにして尿を作る", "片方だけなら生きられる", 0.15f, 0.70f, 0.90f},
    {"ureter_l", "左の尿管", "尿を膀胱へ送る", "尿がおなかの中へもれる", 0.10f, 0.40f, 0.10f},
    {"ureter_r", "右の尿管", "尿を膀胱へ送る", "尿がおなかの中へもれる", 0.10f, 0.40f, 0.10f},
    {"bladder", "膀胱", "尿をためる", "ためられず、もれつづける", 0.10f, 0.60f, 0.25f},
    {"urethra", "尿道", "尿を外へ出す", "うまく出せなくなる", 0.15f, 0.60f, 0.15f},
    {"skull", "頭の芯", "脳を守る", "衝撃がそのまま脳に届く", 0.20f, 0.80f, 0.10f},
    {"spine", "背骨", "体をまっすぐ支え、脊髄を守る", "体を起こしていられなくなる", 0.10f, 0.55f, 0.15f},
    {"ribs", "あばら骨と胸骨", "心臓と肺を守る", "息をするたびに痛む", 0.20f, 0.80f, 0.10f},
    {"hip", "腰と足の骨", "体の重さを支える", "立っていられなくなる", 0.15f, 0.60f, 0.15f},
    {"muscle_chest", "胸の筋肉と鎖骨", "腕を前へ押し出す", "殴る力がなくなる", 0.20f, 0.85f, 0.25f},
    {"muscle_back", "背中の筋肉と肩甲骨", "体を起こす・物を持ち上げる", "重い物を持てなくなる", 0.20f, 0.85f, 0.25f},
    {"muscle_belly", "腹筋", "体を曲げる・おなかを守る", "起き上がりにくくなる", 0.25f, 0.90f, 0.20f},
    {"muscle_leg_l", "左足の筋肉と血管", "はねて歩く", "左足に力が入らなくなる", 0.15f, 0.75f, 0.45f},
    {"muscle_leg_r", "右足の筋肉と血管", "はねて歩く", "右足に力が入らなくなる", 0.15f, 0.75f, 0.45f},
};

const std::vector<vec3>& grains(Organ o) {
    static const std::array<std::vector<vec3>, ORGANS> all = [] {
        std::array<std::vector<vec3>, ORGANS> v;
        for (int o = 0; o < ORGANS; o++) {
            std::vector<const Part*> mine;
            std::vector<float> size;
            float sum = 0;
            const bool regions = o == O_THOUGHT;           // the brain as it is drawn is not all of it brow
            for (const Part& p : parts()) if (p.organ == o && !(regions && !p.unseen) && p.shape != DOME && p.shape != RIBS) {
                mine.push_back(&p);
                sum += p.shape == TUBE ? 3.14f * sq(0.5f * (p.ra + p.rb)) * (length(p.b - p.a) + 0.7f * p.ra) : 4.19f * p.b.x * p.b.y * p.b.z, size.push_back(sum);
            }
            Rng rng{uint64_t(o) * 7919 + 5};
            for (int i = 0, tries = 0; i < GRAINS && tries < 20000; tries++) {
                vec3 q;
                if (o == O_SKULL || o == O_RIBS || o == O_DIAPHRAGM) {       // shells
                    q = o == O_SKULL ? vec3{rng.range(-13, 13), rng.range(54.7f, 69), rng.range(-7.5f, 6.5f)} : o == O_RIBS ? vec3{rng.range(-15, 15), rng.range(28, 45), rng.range(-8, 8)} : vec3{rng.range(-14, 14), rng.range(28.6f, 32.4f), rng.range(-7.6f, 7.6f)};
                    Organ w = ORGANS;
                    at(q, &w);
                    if (w != o) continue;
                } else {
                    if (mine.empty()) break;
                    const float x = rng.f() * sum;
                    const Part& p = *mine[size_t(std::lower_bound(size.begin(), size.end(), x) - size.begin())];
                    const vec3 lo = p.shape == TUBE ? vmin(p.a, p.b) - vec3{p.ra, p.ra, p.ra} : p.a - vec3{std::max(p.b.x, p.b.y), std::max(p.b.x, p.b.y), p.b.z}, hi = p.shape == TUBE ? vmax(p.a, p.b) + vec3{p.ra, p.ra, p.ra} : p.a + vec3{std::max(p.b.x, p.b.y), std::max(p.b.x, p.b.y), p.b.z};
                    q = {rng.range(lo.x, hi.x), rng.range(lo.y, hi.y), rng.range(lo.z, hi.z)};
                    if (distance(p, q) > 0 || std::fabs(q.x) > 14.9f || std::fabs(q.z) > 7.9f || q.y < 0.1f) continue;
                }
                v[size_t(o)].push_back(q), i++;
            }
        }
        return v;
    }();
    return all[size_t(o)];
}

float Body::left(Organ o) const { return 1 - float(__builtin_popcountll(lost[size_t(o)])) / float(GRAINS); }
float Body::works(Organ o) const { const Info& i = INFO[o]; return 1 - smooth(i.spare, i.ends, 1 - left(o)); }
float Body::arm(int s) const { return std::min({works(s ? O_MOTOR_R : O_MOTOR_L), works(O_CORD_NECK), works(s ? O_NERVE_ARM_R : O_NERVE_ARM_L), 0.25f + 0.75f * works(s ? O_VESSEL_ARM_R : O_VESSEL_ARM_L)}); }
float Body::leg(int s) const { return std::min({works(s ? O_MOTOR_R : O_MOTOR_L), feelsBelow(), works(s ? O_NERVE_LEG_R : O_NERVE_LEG_L), works(s ? O_MUSCLE_LEG_R : O_MUSCLE_LEG_L), works(O_SPINE), works(O_HIP)}); }

static void mark(Body& b, Hit& h, int o, size_t k) {
    const uint64_t bit = uint64_t(1) << k;
    if (b.lost[size_t(o)] & bit) return;
    b.lost[size_t(o)] |= bit, h.organs |= uint64_t(1) << o, h.n[size_t(o)]++;
}
Hit Body::bore(vec3 at, vec3 dir, float depth, float radius) {
    Hit h;
    dir = normalize(dir);
    float force = depth, way = 0;
    for (; force > 0 && way < 60; way += 0.25f) {          // how far it gets
        const vec3 q = at + dir * way;
        if (std::fabs(q.x) > 15.2f || std::fabs(q.z) > 8.2f || q.y < -0.2f || q.y > 70.2f) break;
        const Tissue t = anat::at(q);
        force -= 0.25f * (t == T_BONE ? 4.0f : t == T_LUNG || t == T_MOUTH || t == T_AIRWAY ? 0.4f : t == T_MUSCLE || t == T_HEART ? 1.15f : 1.f);
    }
    const vec3 end = at + dir * way;
    for (int o = 0; o < ORGANS; o++) {
        const auto& g = grains(Organ(o));
        // soft things burst round about, tough ones only where it goes through
        const float r = radius * (o == O_THOUGHT || o <= O_STEM || o == O_LIVER || o == O_SPLEEN || o == O_KIDNEY_L || o == O_KIDNEY_R ? 1.45f : o >= O_SKULL && o <= O_HIP ? 0.9f : 1.f);
        for (size_t k = 0; k < g.size(); k++) if (len2(g[k] - closest(at, end, g[k])) < r * r) mark(*this, h, o, k);
        // what is thinner than the thing itself is cut through where it was met, whether or not one of its points lay there
        if (!(h.organs >> o & 1)) for (const Part& p : parts()) if (p.organ == o && p.shape == TUBE && !p.unseen && std::max(p.ra, p.rb) < 1.3f && between(at, end, p.a, p.b) < radius + 0.6f * p.ra) {
            size_t best = 0;
            const vec3 mid = closest(p.a, p.b, closest(at, end, (p.a + p.b) * 0.5f));
            for (size_t k = 1; k < g.size(); k++) if (len2(g[k] - mid) < len2(g[best] - mid)) best = k;
            const vec3 there = g.empty() ? vec3{} : g[best];
            for (size_t k = 0; k < g.size(); k++) if (len2(g[k] - there) < sq(1.1f)) mark(*this, h, o, k);
            break;
        }
    }
    return h;
}
Hit Body::slice(vec3 at, vec3 out, vec3 along, float half, float depth) {
    Hit h;
    const vec3 side = normalize(cross(out, along));
    for (int o = 0; o < ORGANS; o++) {
        const auto& g = grains(Organ(o));
        for (size_t k = 0; k < g.size(); k++) {
            const vec3 d = g[k] - at;
            const float a = dot(d, along) / std::max(half, 0.1f), in = -dot(d, out);
            if (std::fabs(a) < 1 && in > -0.5f && in < depth * std::sqrt(1 - a * a) && std::fabs(dot(d, side)) < 0.55f) mark(*this, h, o, k);
        }
    }
    return h;
}
Hit Body::trim(const std::function<bool(vec3)>& holds) {
    Hit h;
    for (int o = 0; o < ORGANS; o++) {
        const auto& g = grains(Organ(o));
        for (size_t k = 0; k < g.size(); k++) if (!holds(g[k])) mark(*this, h, o, k);
    }
    return h;
}
void Body::mend(float share, const std::function<bool(vec3)>& holds) {
    for (int o = 0; o < ORGANS; o++) {
        if (!lost[size_t(o)]) continue;
        const auto& g = grains(Organ(o));
        // nerves and the brain hardly come back; liver, skin and bowels do so gladly
        const float quick = o <= O_NERVE_LEG_R ? 0.25f : o == O_LIVER || o == O_BOWEL || o == O_STOMACH ? 1.8f : o == O_HEART ? 0.5f : 1.f;
        float n = share * quick * float(GRAINS);
        const float part = n - std::floor(n);
        n = std::floor(n) + (hash1(uint32_t(lost[size_t(o)]) ^ uint32_t(o * 77)) < part ? 1.f : 0.f);      // the fraction adds up over the days
        for (size_t k = 0; k < g.size() && n > 0; k++) if ((lost[size_t(o)] >> k & 1) && holds(g[k])) lost[size_t(o)] &= ~(uint64_t(1) << k), n--;
    }
    for (int s = 0; s < 2; s++) if (works(s ? O_LUNG_R : O_LUNG_L) > 0.5f) sunk[s] = std::max(0.f, sunk[s] - 2 * share);
    spill = std::max(0.f, spill - share), poison = std::max(0.f, poison - 0.5f * cleans() * (0.4f + 0.6f * works(O_LIVER)));
}
void Body::live(float dt, float blood, float strain) {
    const float stem = works(O_STEM);
    // an opened lung lets the air out beside it and falls in, within a minute or so
    for (int s = 0; s < 2; s++) if (const float open = 1 - left(s ? O_LUNG_R : O_LUNG_L); open > 0.03f) sunk[s] = std::min(sunk[s] + dt * std::min(open * 0.10f, 0.05f), std::min(1.f, open * 4));
    air = stem * works(O_CORD_NECK) * works(O_WINDPIPE) * (0.35f + 0.65f * works(O_DIAPHRAGM)) * (0.8f + 0.2f * works(O_RIBS)) * 0.5f * (works(O_LUNG_L) * (1 - sunk[0]) + works(O_LUNG_R) * (1 - sunk[1])) * (0.3f + 0.7f * works(O_VESSEL_LUNG));
    const float to = works(O_HEART) * smooth(0.02f, 0.22f, stem + 0.12f) * (0.35f + 0.65f * works(O_AORTA)) * (0.5f + 0.5f * works(O_CAVA)) * smooth(0, 0.12f, oxygen + 0.05f);
    pump = approach(pump, to, 1.6f, dt);
    const float neck = 0.5f * (works(O_CAROTID_L) + works(O_CAROTID_R)), need = 0.42f + 0.22f * strain, brings = pump * smooth(0.18f, 0.62f, blood) * (0.25f + 0.75f * neck) * sat(air * 1.9f);
    // enough for eight seconds is in the head at any time, no more
    oxygen = clampf(oxygen + dt * (brings >= need ? 0.35f * (brings - need + 0.12f) : (brings - need) * 0.30f), 0, 1);
    why = 0;
    const float b = brain();
    float dies = 0;
    if (stem < 0.25f) dies = std::max(dies, 0.55f), why |= C_BRAIN;
    if (b < 0.30f) dies = std::max(dies, 0.30f), why |= C_BRAIN;
    if (oxygen < 0.06f) dies = std::max(dies, 1.f / 22), why |= pump < 0.3f ? C_HEART : air < 0.25f ? C_BREATH : C_BLOOD;
    gone = clampf(gone + dt * (dies > 0 ? dies : -0.02f), 0, 1.4f);
    // dirt of its own: what is not washed out of the blood stays there, and what has run out of the bowels rots
    poison = clampf(poison + dt * ((1 - cleans()) * 0.8f + (1 - works(O_LIVER)) * 0.5f - 0.35f * cleans()) / 1500, 0, 1.4f);
    const float open = (1 - left(O_STOMACH)) * 0.8f + (1 - left(O_BOWEL)) * 1.2f + (1 - left(O_COLON)) * 1.6f + (1 - left(O_GALL)) * 0.3f;
    spill = clampf(spill + dt * (std::min(open, 1.f) / 260 - 0.0004f), 0, 1.4f);
}

const TableGpu& table() {
    static const TableGpu t = [] {
        TableGpu t{};
        int n = 0;
        std::vector<const Part*> drawn;
        for (const Part& p : parts()) if (!p.unseen && n < int(std::size(t.part))) t.part[n++] = {p.a, p.ra, p.b, p.rb, uint32_t(p.tissue), uint32_t(p.shape)}, drawn.push_back(&p);
        for (int x = 0; x < CX; x++) for (int y = 0; y < CY; y++) for (int z = 0; z < CZ; z++) {
            const vec3 lo{-15 + 5.f * float(x), 5.f * float(y), -8 + 4.f * float(z)}, mid = lo + vec3{2.5f, 2.5f, 2};
            uint8_t id[PER];
            std::fill(std::begin(id), std::end(id), uint8_t(255));
            struct Near { float d; int k; };
            std::vector<Near> near;
            for (size_t k = 0; k < drawn.size(); k++) {    // what comes near any corner of it, the brain a bit further on for the bone round it
                float d = distance(*drawn[k], mid);
                for (int i = 0; i < 125; i++) d = std::min(d, distance(*drawn[k], lo + vec3{1.25f * float(i % 5), 1.25f * float(i / 5 % 5), float(i / 25)}));
                if (d < (drawn[k]->tissue == T_BRAIN ? 2.4f : 0.9f)) near.push_back({d, int(k)});
            }
            if (near.size() > PER) std::sort(near.begin(), near.end(), [](Near a, Near b) { return a.d < b.d; }), near.resize(PER);
            std::sort(near.begin(), near.end(), [](Near a, Near b) { return a.k < b.k; });       // in front first
            for (size_t i = 0; i < near.size(); i++) id[i] = uint8_t(near[i].k);
            uint32_t* c = t.cell[x + CX * (y + CY * z)];
            for (int i = 0; i < PER; i++) c[i / 4] |= uint32_t(id[i]) << (8 * (i % 4));
        }
        return t;
    }();
    return t;
}
}  // namespace anat
