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
// One blow from the shoulder: drawn back, driven home at CONTACT, recoiling to the guard. The other hand keeps the guard up.
static HandPose blow(Swing k, int side, float u, vec3 S, vec3 dir, float dist, vec3 tg) {
    if (k == Swing::Pummel && side < 0) u = std::fmod(u + 0.5f, 1.f);                    // left, right, left
    const float hit = u < CONTACT ? smooth(0.24f, CONTACT, u) : 1 - smooth(CONTACT + 0.10f, 0.96f, u), wind = smooth(0, 0.22f, u) * (1 - smooth(0.24f, CONTACT, u));
    const vec3 guard{16.5f, 51, 13}, end = S + dir * std::min(dist, 27.f);
    if (side < 0 && !twoHanded(k)) return make({14.5f + 1.5f * wind, 50 + 2 * hit, 14 - 3 * hit}, {-0.25f, 0.92f, 0.2f}, {0.6f, 0.1f, -0.6f}, 1, 0, {1, -0.7f, 0});
    auto fist = [&](vec3 back, vec3 at, vec3 f, vec3 b, vec3 elbow = {1, -0.5f, -0.5f}) {
        vec3 w = lerp(guard, back, wind);
        w = lerp(w, at, hit);
        return make(w, normalize(lerp(vec3{-0.2f, 0.85f, 0.45f}, f, std::max(hit, 0.6f * wind))), b, 1, 0, elbow);
    };
    // around the shoulder in the plane of the floor: phi 0 straight ahead, positive outward
    auto around = [&](float phi, float r, float y) { return vec3{S.x + r * std::sin(phi), y, S.z + r * std::cos(phi)}; };
    switch (k) {
        case Swing::Jab: return fist({16, 48, 5}, end, dir, {0.35f, 0.9f, -0.2f});
        case Swing::Cross: return fist({20.5f, 46, -10}, end, dir, {0.35f, 0.9f, -0.2f}, {1, -0.35f, -0.8f});
        case Swing::Hook: {
            const float phi = u < CONTACT ? lerp(0.35f, 1.55f, wind) * (1 - hit) + hit * std::atan2(dir.x, dir.z) : lerp(-0.75f, std::atan2(dir.x, dir.z), hit);
            const vec3 w = around(phi, 23.5f - 3 * wind, lerp(49.f, clampf(end.y, 40, 60), hit));
            return make(w, normalize(vec3{-std::cos(phi), 0.15f, std::sin(phi)}), {0.1f, 0.95f, -0.2f}, 1, 0, {0.9f, 0.4f, -0.4f});
        }
        case Swing::Uppercut: {
            vec3 low{17, 25, 3}, top{7, std::min(end.y + 6, 63.f), 19.5f};
            vec3 w = lerp(guard, low, wind);
            w = lerp(w, top, hit), w.z += 5 * std::sin(hit * PI);
            return make(w, normalize(vec3{-0.15f, 0.95f, 0.2f}), {0, 0.1f, -1}, 1, 0, {0.8f, -1, -0.2f});
        }
        case Swing::Hammer: return fist({10.5f, 67.5f, 2}, {end.x * 0.6f, std::max(end.y, 26.f), end.z}, normalize(vec3{-0.2f, -0.35f, 0.9f}), {0.9f, 0.2f, 0.2f}, {1, 0.5f, 0.2f});
        case Swing::BodyBlow: return fist({19, 31, -9}, {end.x, std::min(end.y, 33.f), end.z}, normalize(vec3{dir.x, -0.15f, dir.z}), {0.5f, 0.8f, -0.1f}, {1, -0.8f, -0.6f});
        case Swing::Slap: {
            const float phi = u < CONTACT ? lerp(0.35f, 1.75f, wind) * (1 - hit) + hit * std::atan2(dir.x, dir.z) : lerp(-0.95f, std::atan2(dir.x, dir.z), hit);
            HandPose h = make(around(phi, 23, lerp(52.f, clampf(end.y, 46, 62), hit)), normalize(vec3{0.55f * std::sin(phi) - 0.25f * std::cos(phi), 0.45f, std::cos(phi)}), normalize(vec3{std::cos(phi), 0.1f, -std::sin(phi)}), 0.10f, 0.35f, {0.9f, 0.1f, -0.4f});
            return h;
        }
        case Swing::Backhand: {
            const vec3 across{-3.5f, 48, 17}, out{25, 53, 16};
            vec3 w = lerp(guard, across, wind);
            w = u < CONTACT ? lerp(w, end, hit) : lerp(out, end, hit);
            return make(w, normalize(vec3{0.5f, 0.55f, 0.6f}), normalize(vec3{0.6f, 0, 0.8f}), 0.35f, 0.1f, {0.8f, -0.4f, 0.3f});
        }
        case Swing::Headbutt: return make(lerp(vec3{16, 44, 12}, vec3{21, 31, -9}, std::max(hit, wind)), {0.1f, -0.6f, -0.5f}, {1, 0.2f, 0}, 1, 0, {0.8f, 0.3f, -0.8f});
        case Swing::Charge: return make({8, 37 + 2 * hit, 13.2f}, {-0.75f, 0.6f, 0}, {0.1f, 0.1f, 1}, 0.95f, 0, {1, -0.3f, 0.5f});
        case Swing::DoubleFist: {
            // both fists as one: up over the shoulder, then down across the other one's face
            const float d = side > 0 ? 1.f : -1.f, x = lerp(lerp(3.f, 3 + 9 * d, wind), 3 - 7 * d, hit), y = lerp(lerp(48.f, 66.f, wind), std::max(end.y - 2, 40.f), hit), z = lerp(lerp(16.f, 9.f, wind), 22.f, hit);
            return make({clampf(x, -5, 13), y, z}, {-0.25f, 0.6f, 0.6f}, {0.9f, 0.3f, -0.2f}, 1, 0, {1, -0.1f, 0});
        }
        case Swing::Elbow: return make(lerp(vec3{14, 47, 13}, vec3{4, 45, 13.5f}, std::max(hit, 0.5f * wind)), {-0.95f, 0.1f, 0.1f}, {0, 0.9f, 0.3f}, 1, 0, normalize(lerp(vec3{1, -0.3f, -0.6f}, vec3{0.35f, 0.15f, 1}, hit)));
        case Swing::Spin: return make(lerp(guard, S + vec3{23.5f, 4, 3}, std::max(hit, wind)), {1, 0.1f, 0.1f}, {0, 0.9f, -0.3f}, 1, 0, {0.2f, -1, -0.4f});
        case Swing::Stomp: return make(lerp(vec3{20, 34, 4}, vec3{22.5f, 61, 5}, std::max(wind, 0.4f * hit)), {0.35f, 0.85f, 0.1f}, {0.6f, 0.1f, -0.7f}, 0.9f, 0.1f, {1, -0.2f, -0.2f});
        case Swing::Pummel: return fist({13, 66, 4}, {end.x * 0.8f, std::max(end.y, 24.f), end.z}, normalize(vec3{-0.1f, -0.4f, 0.9f}), {0.7f, 0.6f, 0.1f}, {1, 0.4f, 0});
        case Swing::Throttle: {
            const vec3 w = S + dir * (std::min(dist - 2, 24.f) + 1.4f * std::sin(u * 38));
            return make({std::max(w.x, 2.5f), w.y, w.z}, normalize(dir + vec3{-0.5f, 0.35f, 0}), {0.75f, 0.5f, -0.2f}, 0.82f, 0.25f, {1, -0.3f, -0.2f});
        }
        default: break;
    }
    (void)tg;
    return make(guard, {-0.2f, 0.9f, 0.3f}, {0.6f, 0.1f, -0.6f}, 1, 0);
}

// Everything is described for the arm at x>0; target and down are given in that arm's mirrored frame.
HandPose gesture(Act a, int side, float t, float vig, vec3 tg, vec3 down, uint32_t seed, int style) {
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
        case Act::Blow: return blow(Swing(style), side, clampf(t, 0, 1), S, dir, dist, tg);
        case Act::HandsKnees: {                                      // propped on its own belly, heaving
            const float br = std::sin(t * 7.5f);
            return make({12.2f, 21.5f + 0.5f * br, 12.4f}, {-0.25f, -0.86f, 0.18f}, {0.25f, 0.05f, 1}, 0.30f, 0.35f, {1, 0.25f, 0.15f});
        }
        case Act::Rip: {                                             // both fists in the cloth, wrenching at it, a little further every time
            const float ph = std::fmod(t * 1.9f, 1.f), k = (ph < 0.7f ? smooth(0, 0.7f, ph) : smooth(1, 0.7f, ph)) * (0.6f + 0.4f * n(9, 1));
            return make({3.6f + 6.2f * k, 41.5f + 1.8f * k * float(side), 13.2f + 1.2f * k}, {-0.55f, -0.35f, 0.25f}, {0.45f, 0.75f, 0.5f}, 0.98f, 0, {1, 0.15f + 0.3f * k, 0.1f});
        }
        case Act::Wrap: {                                            // round and round, hand over hand
            const float p = t * 6.4f + (side > 0 ? 0.f : PI);
            const vec3 w = S + dir * std::min(dist - 1.6f, 22.f);
            return make({std::max(w.x + 5.5f * std::cos(p), -2.f), w.y + 3.2f * std::sin(p), w.z + 1.4f + 1.2f * std::sin(p * 2)}, normalize(vec3{-0.7f, 0.3f * std::cos(p), 0} + dir * 0.5f), normalize(vec3{0.3f, 0.5f, 0} - dir), 0.62f, 0.08f, {1, -0.5f, 0});
        }
        case Act::LickHand: {
            if (side < 0) {                                          // the other one holds on
                const vec3 w = S + dir * std::min(dist - 1, 22.f) + vec3{3, -2, 0};
                return make(w, normalize(vec3{-0.6f, 0.5f, 0} + dir * 0.4f), -dir, 0.3f, 0.3f);
            }
            const float ph = std::fmod(t * 0.62f, 1.f), up = smooth(0.42f, 0.56f, ph) * (1 - smooth(0.88f, 1, ph));
            const vec3 at = S + dir * std::min(dist - 0.8f, 24.f) + vec3{1.6f * std::sin(t * 7), 1.2f * std::cos(t * 7), 0} * (1 - up);
            return make(lerp(at, vec3{4.2f, 47.4f + 0.7f * std::sin(t * 9), 13.4f}, up), normalize(lerp(normalize(vec3{-0.5f, 0.2f, 0} + dir * 0.7f), vec3{-0.75f, 0.6f, -0.2f}, up)), normalize(lerp(-dir, vec3{0.1f, 0.3f, 1}, up)), 0.22f, 0.15f, {1, -0.6f, 0.2f});
        }
        case Act::Pat: {
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            const float p = std::fabs(std::sin(t * 5.2f));
            const vec3 w = S + dir * (std::min(dist, 24.f) - 1.2f - 3.2f * p);
            return make(w, normalize(vec3{-0.3f, 0.75f, 0} + dir * 0.45f), -dir, 0.12f, 0.3f, {1, -0.4f, 0});
        }
        case Act::CoverEye: {
            if (side < 0) return make({9.5f, 44.5f + 0.6f * n(13, 1), 15}, {-0.55f, 0.72f, 0.1f}, {0.2f, 0.1f, 1}, 0.75f, 0.1f, {1, -0.6f, 0.2f});       // clutches the other wrist
            return make({8.2f + 0.5f * n(12, 2), 53.2f + 0.8f * n(11, 3), 12.9f}, {-0.35f, 0.9f, -0.1f}, {0.15f, 0.05f, 1}, 0.30f, 0.05f, {1, -0.4f, 0.3f});
        }
        case Act::Aim: {
            if (side < 0) {                                          // steadies the other one from below
                const vec3 w = S + normalize(vec3{-0.75f, -0.12f, 0.75f} + dir * 0.35f) * 20.f;
                return make(w, normalize(vec3{-0.8f, 0.25f, 0.5f}), {0, -0.9f, 0.3f}, 0.7f, 0, {1, -0.8f, 0});
            }
            return make(S + dir * 23.5f + vec3{0, 0.15f * n(3, 1), 0}, normalize(dir + vec3{-0.04f, 0, 0}), normalize(vec3{0.8f, 0.5f, 0.1f}), 0.90f, 0, {0.7f, -0.7f, -0.3f});
        }
        case Act::Reload: {
            const float p = std::fmod(t * 3.2f, 1.f), k = p < 0.5f ? smooth(0, 0.5f, p) : smooth(1, 0.5f, p);
            if (side < 0) return make({3.6f, 37.5f, 16.5f}, {-0.45f, 0.6f, 0.5f}, {0.3f, -0.5f, 0.7f}, 0.85f, 0, {1, -0.7f, 0});
            return make(lerp(vec3{4.4f, 40.5f, 17.2f}, vec3{13, 31, 12.6f}, k), {-0.7f, 0.35f, 0.4f}, {0.2f, 0.8f, 0.4f}, 0.8f, 0, {1, -0.6f, 0});
        }
        case Act::CrackFists: {                                      // one fist ground into the other palm
            const float p = std::fmod(t * 0.9f, 1.f), k = p < 0.12f ? smooth(0, 0.12f, p) : 1.f, tw = std::sin(t * 9);
            if (side < 0) return make({4.0f, 41, 16.8f}, {-0.85f, 0.45f, 0}, {0.1f, 0, 1}, 0.25f, 0.2f, {1, -0.4f, 0});
            return make(lerp(vec3{13, 43, 18}, vec3{4.6f, 40.6f + 0.5f * tw, 15.0f}, k), normalize(vec3{-0.95f, 0.15f * tw, 0.1f}), {0.1f, 0.85f, 0.4f}, 1, 0, {1, -0.1f, 0.2f});
        }
        case Act::Grip: {                                            // takes hold with both hands and shakes it
            const float sh = 2.6f * vig * std::sin(t * (9 + 6 * vig));
            const vec3 w = S + dir * (std::min(dist - 1, 22.5f) + sh);
            return make({std::max(w.x, 4.5f), w.y + 1.0f * float(side), w.z}, normalize(dir + vec3{-0.35f, 0.35f, 0}), normalize(vec3{0.85f, 0.35f, -0.2f}), 0.72f, 0.15f, {1, -0.4f, -0.1f});
        }
        case Act::LiftLid: {
            if (side < 0) return gesture(Act::HandOnChest, 1, t, vig, tg, down, seed);
            HandPose h = make(S + dir * std::min(dist - 6.5f, 23.f) + vec3{0, 0.9f * std::sin(t * 2.2f), 0}, normalize(dir + vec3{0, 0.1f, 0}), {0.1f, 0.95f, 0.1f}, 0.9f, 0, {1, -0.5f, 0});
            h.curl[3] = 0.08f, h.curl[4] = 0.55f;
            return h;
        }
        case Act::StrokeHead: {
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            const float s = std::sin(t * 2.3f);
            const vec3 across = normalize(cross(dir, vec3{0.2f, 1, 0.1f}));
            return make(S + dir * (std::min(dist, 24.f) - 0.8f) + across * (4.2f * s), normalize(vec3{-0.35f, 0.5f, 0} + dir * 0.6f), normalize(vec3{0, 0.6f, 0} - dir * 0.7f), 0.18f, 0.25f, {1, -0.3f, 0});
        }
        case Act::HoldHand: {
            const vec3 w = S + dir * std::min(dist - 1, 23.5f) + vec3{0, side > 0 ? 0.f : 2.6f, 0} + vec3{0.3f * n(6, 1), 0.3f * n(5, 2), 0} * vig;
            return make(w, normalize(dir + vec3{-0.25f, side > 0 ? 0.1f : -0.25f, 0}), side > 0 ? vec3{0.2f, -0.9f, 0.1f} : vec3{0.1f, 0.95f, 0.1f}, 0.62f, 0.05f, {1, -0.7f, 0});
        }
        case Act::PeekFingers: {
            const float gap = smooth(-0.1f, 0.5f, n(0.8f, 5)), sh = 0.7f * vig * n(12, 2);
            return make({9.2f, 52.6f - 1.4f * gap + sh, 13.8f}, {-0.36f, 0.9f, 0.05f}, {0.15f, 0.02f, 1}, 0.10f, 0.25f + 0.75f * gap, {1, -0.6f, 0.25f});
        }
        case Act::Grovel: {                                          // face down, both palms flat on the ground before it
            const vec3 d2 = normalize(down * 0.72f + vec3{-0.12f, 0, 0.70f});
            return make(S + d2 * 23.5f, normalize(vec3{-0.25f, 0, 1} + down * 0.15f), -down, 0.06f, 0.35f, {1, 0.4f, 0});
        }
        case Act::NapeCover: return make({7.4f + 0.4f * n(9, 1), 63.5f + 0.6f * n(10, 2) * vig, -11.4f}, {-0.86f, 0.35f, 0.05f}, {0.15f, 0.2f, -1}, 0.35f, 0.15f, {1, 0.35f, 0.7f});
        case Act::PointTremble: {
            if (side < 0) return make({6.6f, 46.6f + 0.5f * n(9, 3), 14.2f}, {-0.45f, 0.86f, 0}, {0.2f, 0, 1}, 0.55f, 0.1f, {1, -0.7f, 0.2f});
            HandPose h = make(S + dir * 23 + vec3{1.3f * n(15, 1), 1.3f * n(14, 2), 0}, normalize(dir + vec3{0.06f * n(16, 4), 0.06f * n(15, 5), 0}), {0.3f, 0.9f, -0.1f}, 0.95f, 0, {1, -0.5f, 0});
            h.curl[0] = h.curl[3] = 0.05f;
            return h;
        }
        case Act::BiteFist: {
            if (side < 0) return gesture(Act::HugSelf, side, t, vig, tg, down, seed);
            return make({4.4f + 0.3f * n(12, 1), 46.8f + 0.4f * n(13, 2), 13.2f}, {-0.85f, 0.5f, -0.1f}, {0.1f, 0.3f, 1}, 1, 0, {1, -0.7f, 0.3f});
        }
        case Act::HugLow: return make({6.5f, 24 + 1.5f * float(side) + 0.4f * n(5, 1), 12.8f}, {-0.95f, 0.05f, -0.1f}, {0.05f, 0, 1}, 0.55f, 0.05f, {1, 0.1f, 0.2f});
        case Act::SmearEyes: {
            const float s = 0.5f + 0.5f * std::sin(t * 4.4f + (side > 0 ? 0.f : 1.3f));
            return make({lerp(4.6f, 11.5f, s), 54.5f - 1.6f * s, 12.8f}, {-0.88f, 0.4f, 0}, {0.05f, 0.15f, 1}, 0.55f, 0.05f, {1, -0.2f, 0.4f});
        }
        case Act::Knead: {                                           // a lump between the palms
            const float p = t * 5.6f + (side > 0 ? 0.f : PI);
            return make({4.6f + 0.6f * std::cos(p), 35.5f + 1.7f * std::sin(p), 15.6f + 1.2f * std::cos(p)}, {-0.3f, 0.75f, 0.45f}, {0.9f, 0.1f, 0.35f}, 0.42f, 0.05f, {1, -0.6f, 0});
        }
        case Act::Scribble: {
            if (side < 0) return make({5, 33.5f, 16.5f}, {-0.85f, 0.15f, 0.4f}, {0, -0.95f, 0.2f}, 0.08f, 0.2f, {1, -0.6f, 0});       // the palm it works things out on
            HandPose h = make({6.0f + 1.7f * std::sin(t * 8.3f), 38.8f + 0.5f * std::sin(t * 13), 16.2f + 1.3f * std::cos(t * 6.1f)}, {-0.5f, -0.75f, 0.35f}, {0.4f, 0.35f, 0.8f}, 0.92f, 0, {1, 0.2f, 0});
            h.curl[3] = 0.12f;
            return h;
        }
        case Act::Stretch: {
            const float k = smooth(0, 0.7f, t) * (1 - smooth(1.7f, 2.3f, t));
            return make(lerp(vec3{19, 26, 3}, vec3{19.5f, 68.2f + 0.5f * n(9, 1), -2.5f}, k), normalize(lerp(vec3{0, -1, 0.1f}, vec3{0.15f, 0.95f, -0.15f}, k)), {0.7f, 0.1f, -0.7f}, 0.75f - 0.45f * k, 0.3f * k, {1, 0, -0.3f});
        }
        case Act::Dust: {                                            // knocks the dust off its sleeve
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            const float p = std::fmod(t * 2.4f, 1.f);
            return make({12.5f - 5 * p, lerp(37.f, 25.f, p), 13.6f + 2.2f * std::sin(p * PI)}, {-0.55f, -0.45f, 0.1f}, {0.2f, 0.15f, 1}, 0.20f, 0.2f, {1, -0.3f, 0.1f});
        }
        // ---- in company
        case Act::HighFive: {
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            const float k = smooth(0, 0.28f, t) * (1 - smooth(0.75f, 1.05f, t));
            return make(lerp(vec3{18, 40, 10}, S + dir * std::min(dist, 23.f) + vec3{0, 3, 0}, k), normalize(vec3{0.05f, 0.98f, 0.15f}), normalize(-dir + vec3{0, 0.1f, 0}), 0.06f, 0.45f, {1, -0.4f, 0});
        }
        case Act::Clap: {
            const float o = 4.2f + 4.6f * std::fabs(std::sin(t * 9.5f));
            return make({o, 45 + 0.6f * float(side), 17.5f}, {-0.18f, 0.88f, 0.4f}, {0.97f, 0.12f, 0.1f}, 0.08f, 0.15f, {1, -0.5f, 0});
        }
        case Act::Salute:
            if (side < 0) return make({15.6f, 21, 1}, {0, -1, 0}, {1, 0, 0}, 0.2f, 0, {0.8f, 0, -0.6f});
            return make(lerp(vec3{17, 30, 8}, vec3{13.6f, 59.5f, 10}, smooth(0, 0.22f, t)), {-0.72f, 0.68f, 0.05f}, {0.35f, 0.4f, 0.85f}, 0.04f, 0, {1, 0.35f, 0});
        case Act::ThumbUp: {
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            HandPose h = make({11.5f, 46 + 1.6f * smooth(0, 0.25f, t) + 0.5f * std::sin(t * 7), 21}, {-0.85f, 0.1f, 0.5f}, {0.45f, 0.1f, 0.88f}, 1, 0, {1, -0.7f, 0});
            h.curl[4] = 0;
            return h;
        }
        case Act::ShooAway: {
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            const float p = std::sin(t * 8.5f);
            return make(S + dir * 18.f + vec3{0, 2 + 1.5f * p, 0}, normalize(dir * (0.55f + 0.4f * p) + vec3{0, -0.75f * p, 0} + vec3{0, 0, 0.1f}), normalize(vec3{0, 0.75f, 0} + dir * 0.6f), 0.15f + 0.2f * sat(-p), 0.2f, {1, -0.2f, 0});
        }
        case Act::Listen:
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            return make({19.2f, 56 + 0.3f * n(1, 1), 5.5f}, {-0.15f, 0.95f, -0.15f}, {0.3f, 0.05f, -0.95f}, 0.28f, 0.05f, {1, -0.3f, 0.2f});
        case Act::Peer: {
            if (side < 0) return make({16, 40, 14}, {-0.5f, 0.75f, 0.3f}, {0.3f, 0.3f, 0.9f}, 0.5f, 0.1f, {1, -0.6f, 0});
            return make({9.5f + 1.2f * std::sin(t * 1.4f), 63.5f, 13.5f}, {-0.95f, 0.12f, 0.12f}, {0.05f, 0.92f, -0.3f}, 0.10f, 0, {1, 0.35f, 0.2f});
        }
        case Act::ArmsWide: {
            const float k = smooth(0, 0.35f, t);
            return make(lerp(vec3{17, 38, 12}, vec3{33, 49 + 1.2f * std::sin(t * 3), 9}, k), normalize(vec3{0.85f, 0.35f, 0.4f}), {0.25f, -0.55f, -0.8f}, 0.12f, 0.5f, {0.6f, -0.7f, -0.2f});
        }
        case Act::FistPump: {
            if (side < 0) return gesture(Act::Rigid, side, t, vig, tg, down, seed);
            const float p = std::fabs(std::sin(t * 6.2f));
            return make({18, 47 + 20 * p, 10 - 2 * p}, {-0.05f, 0.98f, 0.1f}, {0.7f, 0.05f, -0.7f}, 1, 0, {1, -0.5f, 0.1f});
        }
        case Act::ElbowOut: {
            if (side < 0) return gesture(Act::Crossed, side, t, vig, tg, down, seed);
            const float p = smooth(0.1f, 0.24f, t) * (1 - smooth(0.32f, 0.6f, t));
            return make({7 + 5.5f * p, 42, 14.5f}, {-0.95f, 0.15f, 0.1f}, {0.05f, 0.7f, 0.7f}, 0.95f, 0, {1, 0.05f + 0.1f * p, 0});
        }
        case Act::KnockUp: {
            const float p = std::fabs(std::sin(t * 5.4f + (side > 0 ? 0.f : 1.4f)));
            return make({11, 58 + 9 * p, 13}, {0, 0.95f, 0.2f}, {0.2f, 0.25f, -0.95f}, lerp(0.95f, 0.2f, float(seed & 1)), 0.2f, {1, -0.3f, 0.2f});
        }
        case Act::CountFingers: {
            if (side < 0) {
                HandPose h = make({7.5f, 45, 18}, {-0.1f, 0.95f, 0.2f}, {0.2f, -0.1f, 0.97f}, 1, 0, {1, -0.7f, 0});
                const int k = int(t * 2.2f) % 6;
                for (int i = 0; i < k && i < 5; i++) h.curl[i == 0 ? 4 : 4 - i] = 0.05f;
                return h;
            }
            HandPose h = make({5.5f + 0.7f * std::sin(t * 13.8f), 50, 20.5f}, {-0.75f, 0.35f, -0.35f}, {0.4f, 0.8f, 0.4f}, 0.9f, 0, {1, 0, 0.2f});
            h.curl[3] = 0.1f;
            return h;
        }
        case Act::TalkHands: {                                       // both palms open, one after the other, with the words
            const float p = t * 4.1f + (side > 0 ? 0.f : 1.9f), b = 0.6f * n(1.1f, 3);
            return make({15 + 3.4f * std::sin(p) + 2 * b, 41 + 4.2f * std::sin(p * 0.83f + 1) + 2 * b, 17 + 2 * std::cos(p)}, normalize(vec3{0.1f + 0.35f * std::sin(p), 0.45f + 0.25f * std::cos(p * 0.7f), 0.8f}), normalize(vec3{0.35f, -0.85f, 0.25f * std::sin(p)}), 0.16f, 0.35f, {1, -0.7f, 0});
        }
        case Act::TalkSelf: {                                        // "I ... and you"
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            const float k = smooth(-0.35f, 0.35f, std::sin(t * 2.9f));
            HandPose h = make(lerp(vec3{5.5f, 39.5f, 14}, S + dir * 20.f, k), normalize(lerp(vec3{-0.75f, 0.35f, -0.4f}, dir, k)), normalize(vec3{0.4f, 0.8f, 0.35f}), 0.7f, 0, {1, -0.6f, 0});
            h.curl[3] = 0.05f;
            return h;
        }
        case Act::TapHead: {
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            HandPose h = make({16.8f + 1.2f * std::fabs(std::sin(t * 8)), 59.5f, 7.5f}, {-0.62f, 0.74f, -0.1f}, {0.55f, 0.35f, 0.7f}, 0.95f, 0, {1, -0.1f, 0.2f});
            h.curl[3] = 0.06f;
            return h;
        }
        case Act::YawnCover: {
            const float k = smooth(0.1f, 0.6f, t) * (1 - smooth(1.7f, 2.2f, t));
            if (side < 0) return make(lerp(vec3{19, 25, 3}, vec3{25, 60, -5}, k), normalize(lerp(vec3{0, -1, 0}, vec3{0.35f, 0.9f, -0.1f}, k)), {0.7f, 0.1f, -0.7f}, 0.7f, 0.1f, {1, 0, -0.3f});
            return make(lerp(vec3{19, 25, 3}, vec3{7.5f, 47.5f + 0.8f * std::sin(t * 11), 14.6f}, k), normalize(lerp(vec3{0, -1, 0}, vec3{-0.6f, 0.75f, 0.05f}, k)), normalize(vec3{0.2f, 0, 1}), 0.2f, 0.08f, {1, -0.5f, 0.2f});
        }
        case Act::Flex: {
            const float k = smooth(0, 0.3f, t), sq = 0.8f * std::sin(t * 6);
            return make(lerp(vec3{18, 32, 6}, vec3{22.5f - 0.5f * sq, 58 + sq, 3}, k), {-0.35f, 0.9f, 0.1f}, {0.2f, -0.1f, 0.95f}, 1, 0, {1, 0.05f, 0});
        }
        case Act::Sway: {
            const float p = std::sin(t * 3.1f);
            return make({18 + 5.5f * p * float(side), 64 - 1.2f * std::fabs(p), 5}, normalize(vec3{0.45f * p * float(side), 0.95f, 0}), {0.1f, 0.05f, -1}, 0.14f, 0.5f, {1, 0, 0.1f});
        }
        case Act::PinDown: {                                         // the whole weight on two stiff arms
            const vec3 w = S + dir * std::min(dist, 25.f) + vec3{0, 0.5f * n(7, 1), 0};
            return make(w, normalize(vec3{-0.2f, 0.25f, 0.6f} + dir * 0.5f), normalize(-dir + vec3{0, 0.25f, 0}), 0.3f, 0.6f, {1, 0.3f, -0.3f});
        }
        case Act::Haul: {                                            // dug in, and torn back with everything it has
            const float p = smooth(0.35f, 1.2f, t), j = std::sin(t * 31 + float(side)) * 0.9f * p;
            const vec3 at = S + dir * std::min(dist, 25.f), away = lerp(at, vec3{15.5f, 41, 11}, 0.42f * p);
            return make(away + vec3{0.6f * j, j, 0}, normalize(dir + vec3{-0.1f, 0.15f, 0}), normalize(vec3{0.35f, 0.9f, -0.2f}), 0.94f, 0, {1, 0.1f + 0.2f * p, -0.6f});
        }
        case Act::Facepalm:
            if (side < 0) return gesture(Act::Hang, side, t, vig, tg, down, seed);
            return make({6.8f, 54 + 0.4f * std::sin(t * 2), 13.2f}, {-0.5f, 0.85f, -0.05f}, {0.15f, 0.1f, 1}, 0.12f, 0.25f, {1, -0.3f, 0.3f});
        case Act::HoldNose:                                          // two fingers on what would be a nose, the other hand keeps the air away
            if (side < 0) return gesture(Act::Fan, side, t, vig, tg, down, seed);
            return make({6.2f, 49.5f + 0.3f * n(4, 1), 13.6f}, {-0.55f, 0.80f, -0.1f}, {0.5f, 0.2f, 0.8f}, 0.55f, 0.05f, {1, -0.5f, 0.35f});
        case Act::Fan: {
            const float p = std::sin(t * 15);
            return make({11.5f + 6.0f * p, 54 + 0.8f * std::cos(t * 15), 18.5f}, normalize(vec3{0.45f * p - 0.1f, 0.95f, 0.1f}), {0.15f, 0.05f, 1}, 0.08f, 0.10f, {1, -0.5f, 0.1f});
        }
        case Act::Sneeze: {                                          // out into the bend of the arm, then the hand under what runs
            const float out = 1 - smooth(0.5f, 1.0f, t), up = 1 - out;
            if (side < 0) return make({14, 34 + 6 * up, 12}, {-0.5f, 0.7f, 0.3f}, {0.5f, 0, 0.8f}, 0.7f, 0.05f);
            return make(lerp(lerp(vec3{12, 44, 15}, vec3{9, 57, 16}, up), vec3{-6.5f, 50, 14.5f}, out), normalize(vec3{-0.9f, 0.35f, 0.1f}), {0.1f, 0.3f, 1}, 0.75f, 0.05f, {1, 0.35f, 0.5f});
        }
        case Act::BlowNose: {
            const float p = std::max(0.f, std::sin(t * 4.2f));
            return make({4.6f, 48.5f + 0.7f * p, 13.4f + 0.4f * p}, {-0.5f, 0.85f, -0.05f}, {0.45f, 0.1f, 0.9f}, 0.62f + 0.12f * p, 0.04f, {1, -0.65f, 0.3f});
        }
        case Act::Bow: return make({13.8f, 24 + 0.4f * n(2, 1), 11.8f}, {-0.10f, -0.98f, 0.1f}, {0.25f, 0.05f, 1}, 0.10f, 0.05f, {1, 0.1f, -0.6f});       // hands down along the front, as one was taught
        case Act::Bless: {
            const float p = std::sin(t * 1.4f);
            return make({15.5f, 63 + 1.3f * p, 14.5f}, normalize(vec3{0.05f, 0.35f, 0.9f}), {0.1f, 0.95f, -0.3f}, 0.06f, 0.75f, {1, -0.5f, -0.1f});
        }
        case Act::Conduct: {                                         // one in the air, two, three, and
            const float w = t * 5.2f, x = std::sin(w), y = std::fabs(std::sin(w * 0.5f + 0.4f));
            return make({15 + 5.5f * x * float(side), 48 + 13 * y, 15 + 2.5f * std::cos(w)}, normalize(vec3{0.2f * x, 0.75f, 0.55f}), {0.5f, 0.3f, -0.6f}, side > 0 ? 0.80f : 0.22f, 0.25f, {1, -0.4f, -0.1f});
        }
        case Act::March: {
            const float p = std::sin(t * 7.5f + (side < 0 ? PI : 0));
            return make({17.5f, 33 + 7 * std::max(p, 0.f), 3.5f + 12.5f * p}, normalize(vec3{-0.1f, 0.25f + 0.35f * p, 0.9f * std::max(p, -0.2f) + 0.25f}), {0.95f, 0.1f, 0}, 1, 0, {0.8f, -0.5f, -0.9f});
        }
        case Act::Telescope: return make({side > 0 ? 6.0f : 7.5f, 53.5f + 0.4f * n(1.5f, 1), side > 0 ? 14.2f : 21.5f}, {-0.35f, 0.92f, 0.05f}, {0.9f, 0.3f, 0.1f}, 0.66f, 0.02f, {1, -0.35f, 0.2f});
        case Act::HeartArms: {                                       // both arms round above the head
            const float p = 0.5f + 0.5f * std::sin(t * 3.4f);
            return make({3.4f, 71.5f + 1.2f * p, 4.5f}, normalize(vec3{-0.75f, -0.55f, 0.05f}), {0.4f, 0.85f, 0}, 0.30f, 0.06f, {1, 0.75f, 0});
        }
        case Act::Balance: {
            const float w = n(1.6f, 1);
            return make({36, 46 + 6.5f * w * float(side) + 1.2f * std::sin(t * 5), 1}, normalize(vec3{0.95f, 0.22f * w * float(side), 0}), {0, 0.95f, -0.2f}, 0.08f, 0.5f, {0.2f, -1, -0.3f});
        }
        case Act::ShadowBox: {
            const float w = std::fmod(t * 2.6f + (side < 0 ? 0.5f : 0.f), 1.f), hit = smooth(0.15f, 0.32f, w) * (1 - smooth(0.42f, 0.8f, w));
            return make(lerp(vec3{13.5f, 51, 13.5f}, vec3{9, 50 + 3 * n(0.9f, 1), 33}, hit), normalize(lerp(vec3{-0.15f, 0.9f, 0.35f}, vec3{-0.1f, 0.05f, 1}, hit)), {0.4f, 0.8f, -0.3f}, 1, 0, {1, -0.6f, -0.2f});
        }
        case Act::Dig: {
            const float w = std::fmod(t * 2.1f + (side < 0 ? 0.5f : 0.f), 1.f), p = std::sin(w * 2 * PI), q = std::cos(w * 2 * PI);
            return make({9 + 1.5f * q, 13 + 5 * std::max(q, 0.f), 17 + 6 * p}, normalize(vec3{-0.1f, -0.75f + 0.4f * q, 0.55f - 0.6f * p}), {0.2f, 0.6f, 0.75f}, 0.45f, 0.08f, {1, 0.25f, -0.4f});
        }
        case Act::ThumbDown: {
            if (side < 0) return gesture(Act::HandsHips, side, t, vig, tg, down, seed);
            HandPose h = make({14, 43 - 2.2f * std::max(0.f, std::sin(t * 6)), 21}, {-0.85f, -0.05f, 0.45f}, {0.3f, 0.2f, 0.9f}, 1, 0, {1, 0.35f, -0.2f});
            h.curl[4] = 0;
            return h;
        }
        case Act::Cradle: {
            const float p = std::sin(t * 2.1f);
            return make({4.5f + 2.6f * p * float(side), 33 + 1.1f * std::fabs(p) + (side > 0 ? 3.f : 0.f), 15.5f}, {-0.95f, 0.12f, 0.1f}, {0.05f, -0.75f, 0.6f}, 0.35f, 0.08f, {1, -0.45f, 0.15f});
        }
        case Act::WaveBoth: {
            const float p = std::sin(t * 8.5f);
            return make({15 + 8.5f * p * float(side), 71 - 1.5f * std::fabs(p), 5}, normalize(vec3{0.6f * p * float(side), 0.95f, 0.05f}), {0.05f, 0.05f, -1}, 0.05f, 0.6f, {1, 0.1f, 0});
        }
        case Act::BellyDrum: {
            const float p = std::fabs(std::sin(t * 9 + (side < 0 ? PI / 2 : 0)));
            return make({7.5f, 27.5f, 12.4f + 6.5f * p}, normalize(vec3{-0.7f, 0.15f, -0.35f + 0.6f * p}), {0.35f, 0.2f, 0.9f}, 0.10f, 0.08f, {1, -0.35f, 0});
        }
        case Act::Hush: {                                            // a finger on the lips
            if (side < 0) return make({15.5f, 36 + 1.2f * std::sin(t * 4), 18}, {0.1f, 0.25f, 0.95f}, {0.1f, 0.95f, -0.2f}, 0.10f, 0.3f);
            HandPose h = make({5.5f, 41.5f, 14.8f}, {-0.35f, 0.93f, -0.05f}, {0.6f, 0.1f, 0.8f}, 0.95f, 0, {1, -0.7f, 0.2f});
            h.curl[0] = 0;
            return h;
        }
        case Act::Juggle: {
            const float w = t * 7 + (side < 0 ? PI : 0), p = std::sin(w);
            return make({13 - 2.5f * std::cos(w), 38 + 6 * std::max(p, 0.f), 18}, normalize(vec3{-0.15f, 0.35f + 0.4f * std::max(p, 0.f), 0.85f}), {0.1f, -0.9f, 0.35f}, 0.32f, 0.25f, {1, -0.7f, -0.3f});
        }
        case Act::Offer: {                                           // something on both palms, held out
            const float p = smooth(0, 0.5f, t);
            const vec3 w = S + dir * std::min(dist, 16 + 8 * p);
            return make({std::max(4.0f, w.x * 0.45f), clampf(w.y - 3, 26, 56), w.z}, normalize(vec3{-0.25f, 0.25f, 0.9f}), {0.1f, -0.95f, 0.25f}, 0.20f, 0.10f, {1, -0.7f, -0.2f});
        }
        case Act::CatchLow: return make({17 + 1.5f * n(6, 1) * vig, 27 + 1.8f * n(7, 2) * vig, 19}, normalize(vec3{0.1f, 0.1f, 0.95f}), {0.75f, -0.45f, 0.2f}, 0.22f, 0.7f, {1, -0.2f, -0.6f});
        case Act::Swim: {
            const float w = t * 4.2f + (side < 0 ? PI : 0);
            return make({17, 48 + 15 * std::cos(w), 9 + 16 * std::sin(w)}, normalize(vec3{-0.05f, 0.6f * std::cos(w), 0.8f * std::sin(w) + 0.3f}), {0.4f, 0.6f, -0.5f}, 0.12f, 0.06f, {1, 0.1f, -0.4f});
        }
        case Act::HoldIt: {                                          // both hands pressed between where the legs would be
            const float p = n(6, 1) * vig;
            return make({3.6f + 0.5f * p, 12.5f + 0.8f * n(7, 2) * vig, 12.6f}, {-0.35f, -0.92f, 0.05f}, {0.35f, 0.05f, 0.95f}, 0.55f, 0.03f, {1, 0.05f, -0.15f});
        }
        case Act::TipToe: {                                          // pulls itself up by the edge of something
            const vec3 w = S + dir * std::min(dist, 26.f);
            return make({13.5f, std::max(w.y, 66.f) + 0.5f * n(3, 1), std::max(w.z, 12.f)}, normalize(vec3{0, 0.35f, 0.9f}), {0.05f, 0.95f, -0.3f}, 0.70f, 0.18f, {1, -0.3f, 0});
        }
        // ---- with all its strength
        case Act::Thrash: {                                          // one arm up, the other down, as if it could beat it off
            const float w = t * 15 + (side > 0 ? 0.f : 2.6f) + 0.9f * n(3, 1), s = std::sin(w);
            return make({20 + 5 * n(5, 2), 44 + 21 * s, 9 + 9 * std::cos(w * 0.9f)}, normalize(vec3{0.35f + 0.3f * n(4, 3), 0.9f * s, 0.45f}), normalize(vec3{0.3f, 0.2f, -1}), 0.35f + 0.55f * smooth(0.2f, 0.9f, n(3, 4)), 0.6f, {1, -0.2f, -0.3f});
        }
        case Act::SlapFloor: {                                       // open palms, again and again
            const float ph = std::fmod(t * 3.6f + (side > 0 ? 0.f : 0.5f), 1.f), k = ph < 0.45f ? smooth(0, 0.40f, ph) : smooth(0.62f, 0.45f, ph);
            const vec3 hit = S + normalize(down + vec3{0.45f, 0.1f, 0.35f}) * 24.f;
            return make(lerp(hit, vec3{24, 58, 12}, k), normalize(lerp(down + vec3{0.3f, 0, 0.3f}, vec3{0.3f, 0.9f, 0.2f}, k)), normalize(down * 0.8f + vec3{0, 0, 0.4f}), 0.06f, 0.9f, {1, 0, -0.3f});
        }
        case Act::ClawWound: {                                       // digs at the place as though it could be taken out
            const float a = t * 17 + (side > 0 ? 0.f : PI);
            const vec3 w = tg + normalize(vec3{tg.x * 0.3f + 2.4f, 0, tg.z + 3}) * (3.4f + 0.8f * std::sin(a)) + vec3{2.2f * std::sin(a * 0.7f), 3.2f * std::sin(a), side < 0 ? 1.8f : 0.f};
            return make(w, normalize(vec3{-0.7f, 0.55f + 0.4f * std::sin(a), 0}), normalize(vec3{0.1f, 0.2f, 1}), 0.62f + 0.25f * std::sin(a), 0.45f, {1, -0.2f, 0});
        }
        case Act::TearHead: {                                        // both hands in it, and it throws the head from side to side
            const float s = std::sin(t * 13);
            return make({15.5f + 2.2f * s * float(side), 63 + 2.4f * std::fabs(s), 5.5f + 1.5f * n(6, 1)}, {-0.55f, 0.78f, -0.18f}, {0.75f, 0.35f, 0.5f}, 0.78f, 0.3f, {1, 0.35f, 0.5f});
        }
        case Act::BeatHead: {
            const float ph = std::fmod(t * 3.1f + (side > 0 ? 0.f : 0.5f), 1.f), k = std::fabs(std::sin(PI * ph));
            return make({lerp(14.f, 23.f, k), lerp(64.f, 74.f, k), lerp(6.f, 11.f, k)}, normalize(vec3{-0.8f, 0.4f, -0.2f}), {0.4f, 0.8f, 0.4f}, 1, 0, {1, 0.4f, 0.3f});
        }
        case Act::ReachOut: {                                        // one hand held out to whoever could end it, the other on the wound
            if (side < 0) return gesture(Act::PressWound, side, t, vig, tg, down, seed);
            const vec3 d = normalize(dir + vec3{0.10f * n(9, 1), 0.10f * n(10, 2) + 0.12f, 0});
            return make(S + d * (22.5f + 1.6f * std::sin(t * 6)), d, {0.15f, -0.9f, 0.35f}, 0.10f + 0.10f * n(11, 3), 0.95f);
        }
        case Act::BiteArm: {
            if (side > 0) return make({2.5f + 0.9f * n(12, 1), 47.5f + 0.7f * n(11, 2), 15.2f}, {-0.93f, 0.20f, 0.1f}, {0.1f, 0.9f, 0.3f}, 0.95f, 0, {1, 0.05f, 0.55f});
            return make({9.5f + 0.8f * n(12, 3), 40.5f + 0.7f * n(11, 4), 15.6f}, {-0.35f, 0.85f, 0.1f}, {0.2f, 0.2f, -0.9f}, 0.85f, 0.1f, {1, -0.7f, 0.1f});
        }
        case Act::ArchFists: return make({25 + 0.8f * n(16, 1), 27 + 1.1f * n(15, 2), -3.5f + 0.8f * n(17, 3)}, normalize(vec3{0.35f, -0.9f, -0.25f}), {0.9f, 0.3f, 0}, 1, 0, {0.7f, 0.1f, -0.9f});
        case Act::Whirl: {
            const float w = -t * 13.5f + (side < 0 ? PI : 0.f);
            return make({22, 46 + 20 * std::cos(w), 6 + 18 * std::sin(w)}, normalize(vec3{0.3f, std::cos(w), std::sin(w)}), normalize(vec3{0.3f, 0.1f, -1}), 0.25f, 0.85f, {1, 0, -0.3f});
        }
        case Act::WringSelf: {                                       // arms locked across the body, wrenching this way and that
            const float s = std::sin(t * 7.5f);
            HandPose h = make({-9.5f + 1.6f * s, (side > 0 ? 36.f : 29.f) + 2.6f * s * float(side), 13.6f + (side > 0 ? 1.8f : 0.f)}, {-0.96f, 0.10f, -0.2f}, {0.05f, 0, 1}, 0.80f, 0.1f, {1, -0.5f, 0.2f});
            return h;
        }
        // ---- in floods of tears
        case Act::BawlRub: {                                         // fists grinding in the eyes
            const float a = t * 9.5f + (side > 0 ? 0.f : 1.7f);
            return make({7.0f + 1.7f * std::cos(a), 56.0f + 1.6f * std::sin(a), 13.6f}, {-0.50f, 0.80f, -0.2f}, {0.25f, 0.1f, 1}, 0.96f, 0.05f, {1, -0.35f, 0.35f});
        }
        case Act::BawlSky: {                                         // the arms simply hang out and shake, the mouth is wide open to the ceiling
            const float s = std::sin(t * 8 + (side > 0 ? 0.f : 0.6f));
            return make({25 + 0.9f * n(9, 1), 29 + 1.9f * s, 7 + 0.9f * n(8, 2)}, normalize(vec3{0.55f, -0.62f + 0.1f * s, 0.5f}), normalize(vec3{0.3f, -0.4f, 0.9f}), 0.45f + 0.45f * std::sin(t * 3.1f), 0.5f, {0.8f, -0.5f, -0.4f});
        }
        default: return make({19, 21, 2}, {0, -1, 0.1f}, {1, 0, 0}, 0.35f, 0.1f);
    }
}

bool quickAct(Act a) {
    switch (a) {
        case Act::Punch: case Act::Stab: case Act::Climb: case Act::Wave: case Act::Flail: case Act::Swat: case Act::Beg: case Act::Scratch: case Act::RubHands:
        case Act::PoundGround: case Act::Convulse: case Act::ShakeHand: case Act::ShakeFist: case Act::ChestThump: case Act::SlowClap: case Act::Flick: case Act::FingerWag:
        case Act::SwingArms: case Act::LeapArms: case Act::Push: case Act::RubSpot: case Act::ClawFloor: case Act::Clasp: case Act::Prop: case Act::Dance: case Act::HoldSides:
        case Act::Blow: case Act::Rip: case Act::Wrap: case Act::Aim: case Act::Reload: case Act::CrackFists: case Act::Grip: case Act::Scribble: case Act::Dust: case Act::SmearEyes:
        case Act::HighFive: case Act::Clap: case Act::ShooAway: case Act::FistPump: case Act::ElbowOut: case Act::KnockUp: case Act::CountFingers: case Act::TapHead: case Act::Haul: case Act::PinDown:
        case Act::Fan: case Act::Sneeze: case Act::Conduct: case Act::March: case Act::ShadowBox: case Act::Dig: case Act::WaveBoth: case Act::BellyDrum: case Act::Juggle: case Act::Swim: case Act::HoldNose:
        case Act::Thrash: case Act::SlapFloor: case Act::ClawWound: case Act::TearHead: case Act::BeatHead: case Act::ReachOut: case Act::BiteArm: case Act::ArchFists: case Act::Whirl: case Act::WringSelf: case Act::BawlRub: case Act::BawlSky: return true;
        default: return false;
    }
}
