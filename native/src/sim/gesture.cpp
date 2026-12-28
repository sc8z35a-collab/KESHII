#include "sim/gesture.h"
#include "sim/eraser.h"

// ------------------------------------------------------------------------------------------------ gestures
using body::HandPose;

static HandPose make(vec3 w, vec3 f, vec3 b, float curl, float spread, vec3 elbow = {1, -0.6f, -0.2f}) {
    HandPose h;
    h.wrist = w, h.fwd = f, h.back = b, h.spread = spread, h.elbow = elbow;
    for (int i = 0; i < 5; i++) h.curl[i] = curl * (i == 4 ? 0.7f : 0.92f + 0.06f * float(i));
    return h;
}
// Everything is described for the arm at x>0; target and down are given in that arm's mirrored frame.
HandPose gesture(Act a, int side, float t, float vig, vec3 tg, vec3 down, uint32_t seed) {
    auto n = [&](float f, uint32_t k) { return noise1(t * f, seed * 7 + k * 13 + uint32_t(side + 2)); };
    vec3 S{14.4f, body::SHOULDER_Y, 0.4f};
    vec3 to = tg - S;
    float dist = length(to);
    vec3 dir = dist > 1e-3f ? to * (1 / dist) : vec3{0, 0, 1};
    switch (a) {
        case Act::Hang: {
            HandPose h = make({19 + 0.6f * n(0.35f, 1), 21.3f + 0.4f * n(0.5f, 2), 2 + 1.2f * n(0.3f, 3)}, {0.02f, -1, 0.12f}, {1, 0, 0}, 0.32f + 0.08f * n(0.4f, 4), 0.12f, {0.6f, -0.3f, -1});
            // arms follow gravity when it is not upright
            float k = smooth(0.94f, 0.55f, -down.y);
            if (k > 0) h = body::mix(h, gesture(Act::Limp, side, t, vig, tg, down, seed), k);
            return h;
        }
        case Act::Limp: {
            vec3 d = down;
            if (d.x < 0.05f) d.x = lerp(d.x, 0.05f, 0.8f);       // the body is in the way
            d = normalize(d);
            vec3 b = std::fabs(d.x) < 0.8f ? vec3{1, 0, 0} : vec3{0, 0, 1};
            return make(S + d * 23.5f + vec3{1.8f, 0, 0}, normalize(d + vec3{0.05f, 0, 0.05f}), b, 0.38f, 0.05f, {0.5f, 0.1f, -0.8f});
        }
        case Act::Shield: return make({15.5f + 1.2f * n(5, 1) * vig, 56 + 1.5f * n(4, 2) * vig, 21 + 1.4f * n(4.5f, 3) * vig}, {0.1f, 0.95f, 0.25f}, {0.1f, 0.2f, -1}, 0.10f, 0.8f);
        case Act::CoverMouth: return make({8 + 0.4f * n(3, 1), 47 + 0.5f * n(3, 2), 18}, {-0.35f, 0.9f, 0.15f}, {0.2f, -0.1f, 1}, 0.18f, 0.35f, {1, -0.6f, 0.3f});
        case Act::CoverEyes: {
            float peek = smooth(0.3f, 0.6f, n(0.5f, 5));
            return make({9.5f, 52 - 2.5f * peek + 0.4f * n(4, 1), 14}, {-0.42f, 0.88f, 0.12f}, {0.2f, 0, 1}, 0.16f, 0.15f + 0.8f * peek, {1, -0.5f, 0.2f});
        }
        case Act::Beg: {
            float s = std::sin(t * (7 + 4 * vig)) * (0.8f + 1.4f * vig);
            return make({3.2f, 46 + s, 17.5f + 0.4f * s}, {-0.10f, 0.95f, 0.2f}, {1, 0.05f, 0.15f}, 0.08f, 0.02f, {1, -0.7f, 0.1f});
        }
        case Act::PushAway: {
            float shove = 0.75f + 0.25f * std::sin(t * (9 + 5 * vig) + float(side));
            vec3 w = S + dir * (std::min(dist - 3, 24.f) * shove);
            w.z = std::max(w.z, 9.5f);
            return make(w, normalize(vec3{0, 0.8f, 0} + dir * 0.35f + vec3{-0.1f, 0, 0}), -dir, 0.15f + 0.1f * n(6, 2), 0.6f);
        }
        case Act::Cling: return make(S + dir * std::min(dist, 24.f), normalize(dir + vec3{0, 0.4f, 0}), normalize(vec3{0.5f, 0.6f, 0.4f}), 0.78f, 0.1f);
        case Act::Punch: {
            float ph = std::fmod(t * (1.9f + 1.2f * vig) + (side > 0 ? 0.f : 0.5f), 1.f);
            float ext = ph < 0.16f ? smooth(0, 0.16f, ph) : smooth(0.55f, 0.16f, ph);
            vec3 rest{17.5f, 49, 8}, hit = S + dir * std::min(dist, 25.f);
            return make(lerp(rest, hit, ext), normalize(lerp(vec3{-0.15f, 0.8f, 0.5f}, dir, 0.35f + 0.65f * ext)), {0.35f, 0.9f, -0.2f}, 1, 0, {1, -0.6f, -0.5f});
        }
        case Act::Fists: return make({18.5f + n(7, 1) * vig, 54 + 1.6f * std::sin(t * 13) * vig, 14}, {-0.1f, 0.9f, 0.2f}, {0.6f, 0.1f, -0.6f}, 1, 0, {1, -0.5f, 0});
        case Act::RubHands: {
            float s = std::sin(t * 8.5f + (side > 0 ? 0.f : PI)) * 2.1f;
            HandPose h = make({4.5f, 45 + s, 17}, {-0.75f, 0.5f, 0.1f}, {0.2f, 0.4f, 1}, 0.4f, 0.08f, {1, -0.5f, 0.2f});
            if (side < 0) h.wrist.y -= 2, h.wrist.z += 3;
            return h;
        }
        case Act::HideBody: {
            HandPose h = make({8 + 0.5f * n(3, 1), 31 + 0.6f * n(3, 2), 13}, {-0.95f, 0.1f, 0.05f}, {0, 0.1f, 1}, 0.22f, 0.22f, {1, -0.6f, 0});
            if (side < 0) h.wrist.y -= 9;
            return h;
        }
        case Act::HoldSleeve: return make({12 + 0.5f * n(8, 1) * vig, 43 - 1.2f * std::fabs(n(6, 2)) * vig, 12.5f}, {-0.25f, -0.95f, 0.1f}, {0.25f, 0.1f, 1}, 0.72f, 0.15f, {1, 0.1f, 0.2f});
        case Act::HoldWound: {
            vec3 w = tg + normalize(vec3{tg.x * 0.4f + 4, 0, tg.z + 3}) * 4.f;
            return make(w, normalize(tg - w + vec3{-1, 1.5f, 0}), normalize(vec3{0.4f, 0.1f, 1}), 0.35f, 0.3f);
        }
        case Act::WipeTears: {
            float s = 0.5f + 0.5f * std::sin(t * 4.2f + (side > 0 ? 0.f : 2.4f));
            return make({lerp(5.f, 11.5f, s), 53, 14.5f}, {-0.45f, 0.85f, 0}, {0.3f, 0, 1}, 0.75f, 0.05f, {1, -0.6f, 0.2f});
        }
        case Act::Point: {
            HandPose h = make(S + dir * 23.f, dir, {0.2f, 1, -0.1f}, 1, 0);
            h.curl[3] = 0.05f, h.curl[4] = 0.55f;
            return h;
        }
        case Act::Cheer: return make({20 + 2 * std::sin(t * 9), 66 + 2.5f * std::sin(t * 11 + float(side)), 5}, {0.25f * std::sin(t * 9), 0.98f, 0}, {0, 0.1f, -1}, 0.12f, 0.75f, {1, 0, 0.2f});
        case Act::Reach: return make(S + dir * std::min(dist, 24.5f), dir, normalize(vec3{0.1f, 1, 0.1f}), 0.25f + 0.25f * std::max(0.f, n(3, 1)), 0.45f);
        case Act::Crawl: {
            // reach past the head, plant, pull
            float ph = std::fmod(t * 0.85f + (side > 0 ? 0.f : 0.12f), 1.f);
            float y = ph < 0.4f ? lerp(38.f, 63.f, smooth(0, 0.4f, ph)) : lerp(63.f, 38.f, smooth(0.45f, 1, ph));
            float lift = ph < 0.4f ? std::sin(ph / 0.4f * PI) * 5 : 0;
            float z = (down.z < 0 ? -7.f + lift : 7.f - lift);
            return make({21.5f, y, z}, normalize(vec3{0.15f, 0.9f, down.z * 0.35f}), vec3{0, 0, -sgn(down.z)}, ph > 0.42f ? 0.45f : 0.2f, 0.5f, {1, 0, -down.z});
        }
        case Act::Brace: return make({31, 47 + 2 * n(5, 1), 2 + 3 * n(4, 2)}, {0.95f, 0.3f, 0.1f}, {0, 0.5f, -0.6f}, 0.08f, 0.95f, {0, -1, 0});
        case Act::Flail: {
            float f = 3.2f + 2.4f * vig;
            return make({23 + 7 * n(f, 1), 50 + 15 * n(f, 2), 8 + 13 * n(f, 3)}, normalize(vec3{0.3f + n(f, 4), 0.6f + n(f, 5), 0.3f + n(f, 6)}), normalize(vec3{0.2f, n(f, 7), -1}), 0.25f + 0.25f * n(f, 8), 0.8f);
        }
        case Act::Scratch: {
            float s = std::sin(t * 24) * 1.7f;
            return make({12.5f, 33 + s, 12}, {-0.7f, 0.15f, 0.1f}, {0.1f, 0.3f, 1}, 0.55f, 0.3f);
        }
        case Act::Eat: {
            float s = smooth(-0.4f, 0.7f, std::sin(t * 3.4f + (side > 0 ? 0.f : 1.5f)));
            return make(lerp(vec3{11, 38, 17}, vec3{5, 47.5f, 17.5f}, s), {-0.5f, 0.75f, 0.1f}, {0.2f, -0.2f, 1}, 0.72f, 0.05f);
        }
        case Act::Swat: {
            float ph = std::fmod(t * 2.6f, 1.f);
            vec3 hit = S + dir * std::min(dist, 25.f);
            return make(lerp(vec3{20, 62, 8}, hit, ph < 0.22f ? smooth(0, 0.22f, ph) : smooth(1, 0.3f, ph)), normalize(dir + vec3{0, 0.3f, 0}), normalize(vec3{0.1f, 1, 0.3f}), 0.12f, 0.4f);
        }
        case Act::Hug: return make({lerp(24.f, tg.x, 0.5f), 48, std::max(tg.z, 10.f) * 0.8f}, normalize(vec3{-0.2f, 0.1f, 1}), {1, 0.2f, 0}, 0.3f, 0.2f);
        case Act::HeadInHands: return make({14.5f + 0.4f * n(2, 1), 58, 9}, {-0.25f, 0.95f, -0.05f}, {1, 0.1f, 0.35f}, 0.3f, 0.45f, {1, -0.2f, 0.4f});
        case Act::Crossed: {
            HandPose h = make({-1.5f, 42.5f, 13.2f}, {-0.95f, 0.15f, 0}, {0, 0.15f, 1}, 0.35f, 0.1f, {1, -0.6f, 0.1f});
            if (side < 0) h.wrist.y -= 3.5f, h.wrist.z += 2.8f;
            return h;
        }
        case Act::Climb: return make(tg - vec3{0, 4.2f, 3.4f}, {0, 0.9f, 0.35f}, {0.1f, 0.2f, -1}, 0.86f, 0.1f, {1, -0.75f, -0.3f});
        case Act::Stab: {
            float ph = std::fmod(t * (1.15f + 0.8f * vig), 1.f);
            float ext = ph < 0.14f ? smooth(0, 0.14f, ph) : smooth(0.70f, 0.20f, ph);
            vec3 rest{21, 61, -2}, hit = S + dir * std::min(dist, 25.f);
            return make(lerp(rest, hit, ext), normalize(lerp(vec3{-0.1f, 0.9f, 0.1f}, dir, 0.25f + 0.6f * ext)), {0.6f, 0.6f, -0.4f}, 0.95f, 0, {1, 0.1f, -0.5f});
        }
        case Act::Wave: {
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            float s = std::sin(t * 11);
            return make({21 + 1.5f * s, 63, 7}, {0.42f * s, 0.95f, 0.05f}, {0.05f, 0.1f, -1}, 0.10f, 0.45f, {1, -0.4f, 0.1f});
        }
        case Act::Clutch: {
            HandPose h = make({3.5f + 0.3f * n(2, 1), 33, 15}, {-0.92f, 0.25f, 0.05f}, {0.05f, 0.1f, 1}, 0.6f, 0.08f, {1, -0.6f, 0.2f});
            if (side < 0) h.wrist.y += 5, h.wrist.z += 1.5f;
            return h;
        }
        // ---- fear and unease
        case Act::PalmsOut: return make({19 + 1.3f * n(5, 1), 50 + 1.6f * n(4, 2), 20.5f + 2.2f * std::sin(t * 6 + float(side))}, {0.05f, 0.96f, 0.12f}, {0, 0.12f, -1}, 0.05f, 1);
        case Act::HugSelf: {
            HandPose h = make({-3.5f, 43 + 1.3f * std::sin(t * 2.8f), 13}, {-0.95f, 0.14f, -0.16f}, {0, 0.1f, 1}, 0.36f, 0.2f, {1, -0.6f, 0.3f});
            if (side < 0) h.wrist.y -= 6, h.wrist.z += 3.2f;
            return h;
        }
        case Act::BiteFingers: return make({5.4f + 0.3f * n(9, 1), 42.5f + 0.6f * n(8, 2), 16}, {-0.34f, 0.92f, -0.12f}, {0.3f, 0.1f, 1}, 0.55f, 0.1f, {1, -0.7f, 0.2f});
        case Act::CoverEars: return make({18.2f + 0.3f * n(6, 1), 54.5f + 0.5f * n(5, 2), 2.5f}, {-0.05f, 0.98f, -0.08f}, {1, 0, 0.05f}, 0.14f, 0.2f, {1, 0.1f, 0.5f});
        case Act::ClaspOverhead: return make({15.8f, 67.5f + 0.5f * n(7, 1), 3 + 2 * float(side)}, {-0.86f, 0.42f, 0.05f}, {0.35f, 0.92f, 0}, 0.28f, 0.2f, {1, 0.3f, 0.4f});
        case Act::ArmOverBrow: {
            if (side < 0) return make({5.5f, 49 + 0.6f * n(6, 1), 17.5f}, {-0.7f, 0.65f, 0.1f}, {0.1f, 0.1f, -1}, 0.2f, 0.4f, {1, -0.4f, 0.4f});
            return make({2.5f, 61 + 0.7f * n(6, 2), 13.6f}, {-0.93f, 0.26f, 0.12f}, {0, 0.2f, -1}, 0.25f, 0.3f, {1, 0.7f, 0.5f});
        }
        case Act::DragCheeks: {
            float s = 0.5f - 0.5f * std::cos(t * 1.7f);
            return make({12.8f, 46.5f - 3.6f * s, 12.4f}, {-0.05f, 0.98f, -0.1f}, {0.55f, 0, 0.85f}, 0.16f + 0.18f * s, 0.35f, {1, -0.6f, 0.2f});
        }
        case Act::FrozenHands: return make({21 + 0.12f * n(17, 1), 45 + 0.12f * n(16, 2), 13}, {-0.08f, 0.9f, 0.42f}, {0.2f, 0.4f, -0.9f}, 0.46f, 0.9f, {1, -0.7f, 0});
        case Act::Rigid: return make({18, 22.4f + 0.1f * n(15, 1), 1.5f}, {0, -1, 0.05f}, {1, 0, 0}, 0.96f, 0, {0.5f, 0, -1});
        case Act::Clasp: {
            HandPose h = make({3.6f, 48.5f + 0.9f * std::sin(t * 9) * (0.4f + vig), 16.6f}, {-0.16f, 0.95f, -0.08f}, {0.95f, 0.05f, 0.3f}, 0.72f, 0.05f, {1, -0.7f, 0.1f});
            if (side < 0) h.wrist.y -= 0.8f;
            return h;
        }
        case Act::WringHands: {
            float s = std::sin(t * 4.6f + (side > 0 ? 0.f : 1.5f));
            HandPose h = make({4.4f + 0.7f * s, 33.5f, 15.3f}, {-0.85f, -0.2f + 0.45f * s, 0.1f}, {0.15f, 0.5f, 0.85f}, 0.62f, 0.05f, {1, -0.4f, 0.1f});
            if (side < 0) h.wrist.y += 3.6f, h.wrist.z += 2.8f;
            return h;
        }
        case Act::RubArm: {
            if (side < 0) return make({18.2f, 24.5f, 6}, {-0.1f, -0.95f, 0.25f}, {1, 0, 0.1f}, 0.5f, 0.05f, {0.7f, -0.2f, -1});
            return make({-5.3f, 38.5f + 4.2f * std::sin(t * 4.4f), 12.6f}, {-0.95f, 0.2f, -0.2f}, {0, 0.1f, 1}, 0.42f, 0.1f, {1, -0.6f, 0.4f});
        }
        case Act::TugCollar: {
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            float s = std::fabs(std::sin(t * 2.4f));
            return make({6.5f, 39.5f, 13 + 2.4f * s}, {-0.45f, 0.45f, -0.7f}, {0.5f, 0.7f, 0.4f}, 0.8f, 0.05f, {1, -0.5f, 0.3f});
        }
        case Act::DrumFingers: {
            HandPose h = gesture(Act::Crossed, side, t, vig, tg, down, seed);
            if (side > 0) for (int i = 0; i < 4; i++) h.curl[i] = 0.32f + 0.30f * std::max(0.f, std::sin(t * 10 + float(i) * 0.9f));
            return h;
        }
        case Act::NibbleNails: {
            if (side < 0) return make({-2.5f, 35.5f, 13.4f}, {-0.92f, 0.1f, 0}, {0, 0.1f, 1}, 0.45f, 0.1f, {1, -0.6f, 0.1f});
            return make({4.7f + 0.25f * n(12, 1), 42.8f + 0.5f * std::sin(t * 13), 15.6f}, {-0.3f, 0.93f, -0.16f}, {0.2f, 0, 1}, 0.72f, 0.05f, {1, -0.8f, 0.2f});
        }
        // ---- despair
        case Act::ClawHead: return make({16.8f + 0.5f * n(7, 1), 60.5f + 1.1f * std::sin(t * 7 + float(side)), 6.5f}, {-0.62f, 0.72f, -0.22f}, {0.7f, 0.4f, 0.55f}, 0.55f + 0.2f * std::sin(t * 7 + float(side)), 0.5f, {1, 0.2f, 0.5f});
        case Act::PoundGround: {
            float ph = std::fmod(t * 1.7f + (side > 0 ? 0.f : 0.12f), 1.f), k = ph < 0.6f ? smooth(0, 0.55f, ph) : smooth(0.74f, 0.6f, ph);
            vec3 hit = S + normalize(down + vec3{0.12f, 0, 0.55f}) * 24.f;
            return make(lerp(hit, vec3{18, 57, 15}, k), normalize(lerp(down, vec3{-0.1f, 0.9f, 0.3f}, k) + vec3{0, 0, 0.2f}), {0.8f, 0.2f, -0.3f}, 1, 0, {1, 0, -0.3f});
        }
        case Act::ArmsToHeaven: return make({17 + 0.9f * n(1.4f, 1), 65 + 0.9f * n(5, 2) * (0.3f + vig), 11.5f}, {0.08f, 0.88f, 0.42f}, {0.3f, -0.3f, -0.9f}, 0.32f, 0.5f, {1, -0.3f, 0});
        case Act::FaceBuried: return make({7.4f, 46.5f + 0.4f * n(4, 1), 14.6f}, {-0.24f, 0.96f, -0.06f}, {0.15f, 0, 1}, 0.10f, 0.22f, {1, -0.6f, 0.2f});
        case Act::ReachNothing: {
            if (side < 0) return gesture(Act::Limp, side, t, vig, tg, down, seed);
            float s = smooth(0, 0.55f, std::fmod(t * 0.21f, 1.f)) * smooth(1, 0.86f, std::fmod(t * 0.21f, 1.f));
            vec3 d = normalize(lerp(vec3{0.2f, -0.85f, 0.45f}, vec3{-0.12f, 0.30f, 0.95f}, s));
            return make(S + d * (20 + 3.6f * s), normalize(d + vec3{0.1f * n(1.3f, 1), 0.25f * s, 0}), {0.2f, 1, -0.1f}, 0.5f - 0.32f * s, 0.2f + 0.4f * s);
        }
        case Act::Supplicate: return make({9.2f + 0.5f * n(5, 1), 36 + 0.7f * n(6, 2), 20}, {-0.1f, 0.26f, 0.95f}, {0.1f, -0.97f, 0.2f}, 0.24f, 0.25f, {1, -0.8f, 0});
        // ---- no strength left for anything
        case Act::DangleForward: return make({8 + 0.6f * n(0.4f, 1), 26, 12.6f + 1.8f * std::sin(t * 1.15f + 0.5f * float(side))}, {0, -1, 0.06f}, {0.15f, 0, 1}, 0.32f, 0.08f, {1, -0.1f, 0.2f});
        case Act::PalmsUpLimp: return make({22.6f, 27.5f + 0.2f * n(0.5f, 1), 8}, {0.35f, -0.74f, 0.55f}, {0.2f, -0.4f, -0.9f}, 0.46f, 0.12f, {0.8f, -0.2f, -0.8f});
        case Act::TrailingArm:
            if (side < 0) return make({3, 29, 13}, {-0.75f, -0.5f, 0.05f}, {0.1f, 0.1f, 1}, 0.42f, 0.08f, {1, -0.6f, 0});
            return make({19.6f, 22.2f, -4.5f + 0.7f * n(0.3f, 1)}, {0.03f, -0.98f, -0.18f}, {1, 0, 0}, 0.42f, 0.05f, {0.5f, 0, -1});
        case Act::SlowDrop: {
            if (side < 0) return gesture(Act::Limp, side, t, vig, tg, down, seed);
            float ph = std::fmod(t * 0.23f, 1.f), k = ph < 0.62f ? smooth(0, 0.6f, ph) : smooth(0.70f, 0.62f, ph);
            return make(lerp(vec3{19, 22, 3}, vec3{16, 39, 17.5f}, k), normalize(lerp(vec3{0, -1, 0.1f}, vec3{-0.05f, 0.2f, 1}, k)), normalize(vec3{0.8f - 0.6f * k, 0.9f * k, -0.1f}), 0.42f, 0.1f);
        }
        case Act::HandsLap: {
            HandPose h = make({5.4f, 27.6f, 12}, {-0.78f, -0.58f, 0.08f}, {0.2f, 0.35f, 0.9f}, 0.42f, 0.05f, {1, -0.3f, -0.2f});
            if (side < 0) h.wrist.y += 2.6f, h.wrist.z += 2.6f;
            return h;
        }
        // ---- pain
        case Act::RubSpot: {
            if (tg.x < -7) return gesture(Act::HugSelf, side, t, vig, tg, down, seed);      // out of this arm's reach
            vec3 w = tg + normalize(vec3{tg.x * 0.45f + 3, 0, tg.z + 2}) * 4.2f;
            w += vec3{1.8f * std::cos(t * 11), 1.8f * std::sin(t * 11), 0};
            return make(w, normalize(tg - w + vec3{-1, 2, 0}), normalize(vec3{0.35f, 0.1f, tg.z < -2 ? -1.f : 1.f}), 0.22f, 0.25f);
        }
        case Act::ClutchStump: {
            vec3 w = tg + normalize(vec3{tg.x * 0.35f + 3.5f, tg.y > 62 ? 2.f : 0.f, tg.z + 3}) * 3.4f + vec3{0.7f * n(13, 1), 0.7f * n(12, 2), 0};
            if (side < 0) w += vec3{0.8f, 3, 1.2f};
            return make(w, normalize(tg - w + vec3{-1.5f, 1, 0}), normalize(vec3{0.35f, 0.3f, 1}), 0.62f + 0.12f * n(9, 3), 0.18f);
        }
        case Act::GripBelly: {
            HandPose h = make({5 + 0.4f * n(8, 1), 27.5f + 0.5f * n(7, 2), 13.2f}, {-0.86f, 0.1f, -0.2f}, {0.1f, 0.1f, 1}, 0.72f, 0.15f, {1, -0.5f, 0.1f});
            if (side < 0) h.wrist.y += 6.2f, h.wrist.z += 1;
            return h;
        }
        case Act::ShakeHand: {
            if (side < 0) return make({-1, 34, 13.4f}, {-0.93f, 0.1f, 0}, {0, 0.1f, 1}, 0.5f, 0.05f, {1, -0.6f, 0.1f});
            float s = std::sin(t * 27);
            return make({21.5f + 2.6f * s, 41, 13}, {0.25f + 0.3f * s, -0.65f + 0.45f * std::sin(t * 27 + 1), 0.6f}, {0.5f, 0.7f, 0.2f}, 0.16f, 0.6f);
        }
        case Act::ClawFloor: {
            float s = std::sin(t * 8 + (side > 0 ? 0.f : 1.9f)), dz = down.z < -0.2f ? -1.f : down.z > 0.2f ? 1.f : 0.f;
            if (dz == 0) return make({15, 27 + 2 * s, 15}, {0, -0.92f, 0.3f}, {0.5f, 0.2f, 0.8f}, 0.75f, 0.35f);
            return make({22.5f + 1.2f * s, 47 + 7 * s, 5.5f * dz}, normalize(vec3{0.1f, 0.85f, 0.35f * dz}), vec3{0, 0, -dz}, 0.62f + 0.25f * s, 0.6f, {1, 0, -dz});
        }
        case Act::PressWound: {
            float s = 0.5f + 0.5f * std::sin(t * 7);
            vec3 w = tg + normalize(vec3{tg.x * 0.3f + 2.4f, 0, tg.z + 3}) * (3.0f + 0.5f * s) + vec3{side < 0 ? 0.f : 1.2f, side < 0 ? 2.6f : -0.6f, side < 0 ? 2.f : 0.f};
            return make(w, normalize(vec3{-0.8f, 0.5f, 0}), normalize(vec3{0.1f, 0.2f, 1}), 0.16f, 0.3f);
        }
        case Act::Convulse: {
            uint32_t k = uint32_t(t * 6.5f), id = seed * 31 + k * 7 + uint32_t(side + 2);
            auto r = [&](uint32_t j) { return seedFloat(uint64_t(id) * 2654435761u + j) * 2 - 1; };
            return make({22.5f + 5 * r(1), 42 + 15 * r(2), 7 + 11 * r(3)}, normalize(vec3{0.35f + r(4) * 0.6f, r(5), 0.3f + 0.6f * r(6)}), normalize(vec3{0.2f, r(7), -1}), r(8) > 0 ? 0.95f : 0.12f, 0.8f);
        }
        case Act::ClutchThroat: {
            HandPose h = make({6.4f + 0.4f * n(9, 1), 41.5f + 0.5f * n(8, 2), 12.6f}, {-0.6f, 0.76f, -0.2f}, {0.3f, 0.1f, 1}, 0.55f, 0.15f, {1, -0.7f, 0.1f});
            if (side < 0) h.wrist.y -= 2.5f, h.wrist.z += 2;
            return h;
        }
        case Act::WipeMouth: {
            if (side < 0) return gesture(Act::GripBelly, side, t, vig, tg, down, seed);
            float s = 0.5f + 0.5f * std::sin(t * 4.5f);
            return make({lerp(-1.f, 8.f, s), 49, 13.8f}, {-0.93f, 0.2f, 0}, {0, 0.25f, 1}, 0.4f, 0.05f, {1, -0.2f, 0.6f});
        }
        // ---- cheek
        case Act::Shrug: {
            float ph = std::fmod(t * 0.55f, 1.f), k = smooth(0, 0.14f, ph) * smooth(0.75f, 0.55f, ph);
            return make({22 + 4 * k, 37 + 6.5f * k, 10.5f}, {0.80f, 0.30f + 0.15f * k, 0.42f}, {0.1f, -0.95f, -0.1f}, 0.22f, 0.45f, {0.8f, -1, -0.2f});
        }
        case Act::Flick: {
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            float s = std::max(0.f, std::sin(t * 6.5f));
            return make({15.5f, 45 + 0.8f * s, 19.5f}, {0.15f, -0.45f + 1.15f * s, 0.75f}, {0, 0.95f, 0.3f}, 0.12f + 0.25f * (1 - s), 0.1f);
        }
        case Act::HandsHips: return make({18.8f, 28.5f, 5.2f}, {-0.55f, -0.3f, 0.55f}, {0.7f, 0.4f, 0.5f}, 0.92f, 0, {1, 0.25f, -0.35f});
        case Act::SlowClap: {
            float ph = std::fmod(t * 0.95f, 1.f), o = ph < 0.72f ? std::sin(ph / 0.72f * PI) : 0;
            return make({2.5f + 9.5f * o, 44.5f + (side < 0 ? -0.8f : 0.8f), 18}, {-0.1f, 0.78f, 0.58f}, {1, 0, 0.12f}, 0.10f, 0.1f, {1, -0.7f, 0});
        }
        case Act::Beckon: {
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            HandPose h = make({14, 46.5f, 20}, {-0.05f, 0.38f, 0.92f}, {0, -0.94f, 0.28f}, 0.15f, 0.1f, {1, -0.8f, 0});
            float c = 0.45f + 0.45f * std::sin(t * 6);
            for (int i = 0; i < 4; i++) h.curl[i] = c;
            return h;
        }
        case Act::PointLaugh:
            if (side < 0) return gesture(Act::HoldSides, side, t, vig, tg, down, seed);
            return gesture(Act::Point, side, t, vig, tg + vec3{0, 1.6f * std::sin(t * 12), 0}, down, seed);
        case Act::FingerWag: {
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            float s = std::sin(t * 8.5f);
            HandPose h = make({13.5f + 1.6f * s, 53, 18}, {0.42f * s, 0.95f, 0.08f}, {0.1f, 0.1f, -1}, 1, 0, {1, -0.7f, 0});
            h.curl[3] = 0.04f, h.curl[4] = 0.6f;
            return h;
        }
        case Act::MoneyRub: {
            HandPose h = make({13.5f, 45, 19}, {-0.08f, 0.72f, 0.66f}, {0.1f, -0.66f, 0.72f}, 0.85f, 0, {1, -0.8f, 0});
            float s = std::sin(t * 9 + (side > 0 ? 0.f : 1.f));
            h.curl[3] = 0.55f + 0.08f * s, h.curl[4] = 0.55f + 0.20f * s;
            return h;
        }
        case Act::ChestThump: {
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            float ph = std::fmod(t * 1.5f, 1.f), k = ph < 0.18f ? smooth(0, 0.18f, ph) : smooth(0.9f, 0.35f, ph);
            return make(lerp(vec3{16, 43, 18}, vec3{5.4f, 39.5f, 12.2f}, k), {-0.85f, 0.45f, -0.1f}, {0.1f, 0.2f, 1}, 0.95f, 0, {1, -0.4f, 0.3f});
        }
        case Act::Akanbe: {                                          // pulls down one lower lid with a fingertip
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            HandPose h = make({8.8f, 46.2f - 0.7f * std::fabs(std::sin(t * 2)), 14.6f}, {-0.16f, 0.95f, -0.26f}, {0.25f, 0, 1}, 0.95f, 0, {1, -0.6f, 0.2f});
            h.curl[3] = 0.05f, h.curl[4] = 0.7f;
            return h;
        }
        case Act::HoldSides: {
            float s = std::sin(t * 13);
            return make({11 + 0.5f * s, 29.5f + 1.2f * s, 12.6f}, {-0.72f, 0.12f, -0.1f}, {0.3f, 0.1f, 1}, 0.42f, 0.2f, {1, -0.2f, -0.1f});
        }
        case Act::Dance: {
            float a0 = t * 6.2f + (side > 0 ? 0.f : PI);
            return make({21 + 2 * std::sin(a0), 55 + 9.5f * std::sin(a0), 9 + 4 * std::cos(a0)}, normalize(vec3{0.35f * std::sin(a0 + 0.8f), 0.9f, 0.15f}), {0.05f, 0.1f, -1}, 0.15f, 0.75f, {1, -0.2f, 0.1f});
        }
        case Act::HandsBehind: {
            HandPose h = make({11, 27.5f, -11.6f}, {-0.86f, -0.38f, -0.1f}, {0.1f, 0.1f, -1}, 0.45f, 0.05f, {1, 0, -0.7f});
            if (side < 0) h.wrist.y += 3, h.wrist.z -= 2;
            return h;
        }
        case Act::Steeple: {
            float s = std::max(0.f, std::sin(t * 5));
            return make({4.7f + 0.9f * s, 39.5f, 17}, {-0.36f, 0.92f, 0.08f}, {0.92f, 0.1f, 0.38f}, 0.12f, 0.5f, {1, -0.7f, 0});
        }
        // ---- the rest
        case Act::ChinRub: {
            if (side < 0) return gesture(Act::NibbleNails, side, t, vig, tg, down, seed);
            return make({5.6f, 40.8f + 0.9f * std::sin(t * 3.1f), 14.4f}, {-0.36f, 0.9f, -0.2f}, {0.25f, 0.05f, 1}, 0.62f, 0.05f, {1, -0.8f, 0.1f});
        }
        case Act::HandOnChest:
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            return make({3.4f, 38.5f + 0.4f * n(1, 1), 12.4f}, {-0.86f, 0.42f, -0.05f}, {0, 0, 1}, 0.15f, 0.25f, {1, -0.6f, 0.1f});
        case Act::ShakeFist:
            if (side < 0) return gesture(Act::Rigid, side, t, vig, tg, down, seed);
            return make({19, 57 + 2.4f * std::sin(t * 15), 14 + 1.2f * std::sin(t * 15 + 0.6f)}, {-0.1f, 0.92f, 0.25f}, {0.6f, 0.1f, -0.6f}, 1, 0, {1, -0.6f, 0});
        case Act::WipeBrow: {
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            float s = 0.5f + 0.5f * std::sin(t * 2.6f);
            return make({lerp(2.6f, 11.f, s), 61.5f, 13}, {-0.92f, 0.22f, 0.08f}, {0, 0.2f, 1}, 0.25f, 0.1f, {1, 0.5f, 0.6f});
        }
        case Act::Push: {
            float k = 0.62f + 0.38f * smooth(-0.5f, 0.7f, std::sin(t * 6 + 0.35f * float(side)));
            vec3 w = S + dir * (std::min(dist - 3, 24.f) * k);
            return make(w, normalize(vec3{0, 0.9f, 0} + dir * 0.3f), -dir, 0.10f, 0.45f, {1, -0.3f, -0.4f});
        }
        case Act::Tend: {
            vec3 w = S + dir * std::min(dist - 1.2f, 24.f) + vec3{side > 0 ? 1.4f : 0.4f, side > 0 ? -0.8f : 2.4f, 0} + vec3{0, 0.4f * n(3, 1), 0};
            return make(w, normalize(vec3{-0.75f, 0.45f, 0} + dir * 0.35f), -dir, 0.18f, 0.25f, {1, -0.6f, 0});
        }
        case Act::SwingArms: {                                       // counter to the feet
            float s = vig * float(side);
            return make({19.6f, 24 + 5 * s * s, 2 + 12.5f * s}, normalize(vec3{0, -0.9f, 0.55f * s}), {1, 0, 0.05f}, 0.75f, 0, {0.6f, -0.2f, -1});
        }
        case Act::LeapArms: {                                        // back when it crouches, up when it flies
            float u = 0.5f + 0.5f * vig;
            return make(lerp(vec3{20.5f, 30, -11}, vec3{23, 62, 10}, u), normalize(lerp(vec3{0.1f, -0.7f, -0.7f}, vec3{0.35f, 0.9f, 0.15f}, u)), normalize(vec3{0.9f, 0.2f, -0.4f * u}), 0.35f - 0.2f * u, 0.6f * u, {1, -0.2f, -0.3f});
        }
        case Act::Prop: {                                            // plants the hand on the ground and pushes itself up
            vec3 d = normalize(down + vec3{0.75f, -0.25f, 0});
            float push = 0.78f + 0.2f * std::sin(t * 7 + float(side));
            return make(S + d * (24 * push), normalize(vec3{0.7f, 0.15f, 0.1f} + down * 0.25f), -down, 0.10f, 0.7f, {0.4f, 1, 0});
        }
        default: return make({19, 21, 2}, {0, -1, 0.1f}, {1, 0, 0}, 0.35f, 0.1f);
    }
}

bool quickAct(Act a) {
    switch (a) {
        case Act::Punch: case Act::Stab: case Act::Climb: case Act::Wave: case Act::Flail: case Act::Swat: case Act::Beg: case Act::Scratch: case Act::RubHands:
        case Act::PoundGround: case Act::Convulse: case Act::ShakeHand: case Act::ShakeFist: case Act::ChestThump: case Act::SlowClap: case Act::Flick: case Act::FingerWag:
        case Act::SwingArms: case Act::LeapArms: case Act::Push: case Act::RubSpot: case Act::ClawFloor: case Act::Clasp: case Act::Prop: case Act::Dance: case Act::HoldSides: return true;
        default: return false;
    }
}
