#include "sim/anim.h"

using namespace mind;
using body::HandPose;

// ------------------------------------------------------------------------------------------------ gestures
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
        default: return make({19, 21, 2}, {0, -1, 0.1f}, {1, 0, 0}, 0.35f, 0.1f);
    }
}

// --------------------------------------------------------------------------------------------------- set-up
void Anim::start(const Eraser& e) {
    rng = Rng(e.seed * 31 + 7);
    t = rng.range(0, 100);
    breath = rng.f(), beat = rng.f(), blinkWait = rng.range(0.3f, 4);
    voiceWait = rng.range(0.5f, 4);
    FaceGpu& f = face;
    const Look& l = e.look;
    for (int s = 0; s < 2; s++) f.lid[s] = {0.7f, 0.1f, 0, 0}, f.brow[s] = {0, 0, 0, 0.3f}, f.eye[s] = {0.4f, 0.1f, 0, 0};
    f.mouth0 = {0, 0.6f, 0, 0};
    f.iris = {l.iris, seedFloat(e.seed * 3 + 1)};
    f.geo = {l.spacing, l.eye, l.mouthY, l.faceY};
    f.geo2 = {l.nose, l.lips, l.lids, l.brow};
    f.tint = l.tint;
    f.seed = seedFloat(e.seed);
    vec3 down{0, -1, 0};
    for (int s = 0; s < 2; s++) hand[s] = gesture(Act::Hang, s ? -1 : 1, t, 0, {}, down, uint32_t(e.seed));
}

// ------------------------------------------------------------------------------------------------- reflexes
void Anim::jolt(const Eraser& e, const Event& ev) {
    if (e.dead) return;
    const Appraisal& a = appraisal(ev.type);
    float s = sat(ev.strength);
    const Mind& m = e.mind;
    if (m.phys[AWAKE] < 0.15f) return;
    bool brave = m.trait[BRAVADO] > 0.6f;
    switch (ev.type) {
        case S_HAND_NEAR: if (m.show(FEAR) > 0.35f && voiceWait < 0.8f) utter(Voice::Whimper, 0.2f + 0.35f * m.show(FEAR), Topic::HandNear, 0.75f); break;
        case S_IMPACT: reel = std::max(reel, s); utter(s > 0.55f ? Voice::Scream : Voice::Yelp, 0.5f + 0.5f * s, Topic::Hurt, 0.35f); break;
        case S_THROWN: utter(Voice::Scream, 0.95f, Topic::Thrown, 0.6f); break;
        case S_PRESSED: utter(Voice::Scream, 1.2f, Topic::Press, 0.3f); break;
        case S_TEAR: case S_CUT: case S_KNIFE_CUT: utter(Voice::Scream, 1.2f, Topic::Torn, 0.5f); break;
        case S_RUBBED: utter(m.rng.s & 1 ? Voice::Scream : Voice::Moan, 0.7f, Topic::Hurt, 0.5f); break;
        case S_STRETCH: utter(s > 0.5f ? Voice::Scream : Voice::Effort, 0.5f + 0.4f * s, s > 0.5f ? Topic::Plead : Topic::Effort, 0.5f); break;
        case S_POKE: case S_SQUEEZE: utter(m.trait[TEMPER] > 0.55f ? Voice::Angry : Voice::Yelp, 0.35f + 0.3f * s, Topic::Poked, 0.65f); break;
        case S_PUNCHED: utter(m.rng.s & 2 ? Voice::Yelp : Voice::Angry, 0.5f, m.trait[COWARD] > 0.55f ? Topic::Lose : Topic::InsultBack, 0.35f); break;
        case S_GRAB: utter(m.emo[FEAR] > 0.4f ? Voice::Gasp : Voice::Yelp, 0.3f + 0.3f * m.emo[FEAR], Topic::Grabbed, 0.65f); break;
        case S_SLEEVE_TUG: utter(Voice::Shy, 0.55f, Topic::SleeveTug, 1); break;
        case S_SLEEVE_OFF: utter(brave ? Voice::Angry : Voice::Shy, 0.9f, Topic::Naked, 1); break;
        case S_SLEEVE_ON: utter(Voice::Sigh, 0.4f, Topic::Dressed, 0.8f); break;
        case S_SCISSORS_NEAR: case S_PRESS_NEAR:
            utter(m.emo[DESPAIR] > 0.6f ? Voice::Whimper : m.resistance() > 0.6f ? Voice::Scream : Voice::Beg, 0.55f + 0.3f * s, m.emo[DESPAIR] > 0.7f ? Topic::GaveUp : ev.type == S_PRESS_NEAR ? Topic::Press : Topic::Scissors, 0.8f);
            break;
        case S_KNIFE_NEAR: utter(m.emo[DESPAIR] > 0.6f ? Voice::Sob : Voice::Plead, 0.6f, Topic::Plead, 0.8f); break;
        case S_CHUTE_NEAR: utter(m.emo[DESPAIR] > 0.6f ? Voice::Sob : Voice::Plead, 0.6f, m.emo[DESPAIR] > 0.7f ? Topic::GaveUp : Topic::Chute, 0.85f); break;
        case S_CHUTE_DROP: utter(Voice::Scream, 0.9f, Topic::Chute, 0.35f); break;
        case S_BOXED: utter(Voice::Happy, 0.7f, Topic::Boxed, 0.8f); break;
        case S_SEALED: utter(Voice::Happy, 0.6f, Topic::BoxJoy, 0.5f); break;
        case S_LIFT_ACCEPT: case S_PASSED: utter(m.trait[PRIDE] > 0.6f ? Voice::Boast : Voice::Happy, 0.6f, Topic::Passed, 0.8f); break;
        case S_SHIP_HINT: if (voiceWait < 0.5f) utter(Voice::Happy, 0.35f, Topic::BoxJoy, 0.7f); break;
        case S_NOT_CHOSEN: case S_LIFT_REJECT: utter(m.trait[TEMPER] > 0.6f ? Voice::Angry : Voice::Sob, 0.7f, Topic::NotChosen, 0.8f); break;
        case S_SEE_DEATH: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.45f * s, Topic::Death, 0.75f); break;
        case S_SEE_CUT: case S_SEE_TORN: case S_SEE_THROWN: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.4f * s, Topic::Queue, 0.55f); break;
        case S_SEE_CHOSEN: if (s > 0.4f && voiceWait < 0.3f) utter(Voice::Angry, 0.25f, Topic::NotChosen, 0.6f); break;
        case S_SEE_NAKED: if (voiceWait < 0.6f) utter(Voice::Shy, 0.3f, Topic::SeeNaked, 1); break;
        case S_SEE_CLEANING: if (m.belief[B_CLEANING_SHIPS] > 0.4f && voiceWait < 0.6f) utter(Voice::Happy, 0.3f, Topic::Cleaning, 1); break;
        case S_FLY_PECK: utter(m.emo[ANGER] > 0.5f ? Voice::Angry : Voice::Yelp, 0.45f, Topic::Fly, 0.5f); break;
        case S_FLY_KILLED: case S_WON_FIGHT: utter(Voice::Taunt, 0.5f, Topic::Win, 0.7f); break;
        case S_PART_LOST: utter(Voice::Sob, 0.6f, Topic::PartLost, 0.8f); break;
        case S_PART_BINNED: utter(Voice::Sob, 0.8f, Topic::PartBinned, 0.9f); break;
        case S_ATE_WHITE: case S_ATE_BLACK: chew = 1.6f; utter(Voice::Chew, 0.3f, Topic::Eat, 0.4f); break;
        case S_FLY_EATEN: case S_ATE_JUNK: chew = 1.6f; utter(Voice::Chew, 0.3f, Topic::BadFood, 0.7f); break;
        case S_ATE_SELF: chew = 1.6f; utter(Voice::Chew, 0.3f, Topic::Muddled, 0.7f); break;
        case S_WIPED: if (voiceWait < 0.5f) utter(Voice::Sigh, 0.3f, Topic::Wiped, 0.9f); break;
        case S_STROKE: if (m.belief[B_HAND_KIND] > 0.4f && voiceWait < 0.4f) utter(Voice::Sigh, 0.25f, Topic::Stroked, 0.8f); break;
        case S_MOULD: case S_BLOOD_ON_ME: case S_DIRT: if (voiceWait < 0.4f) utter(Voice::Disgust, 0.25f + 0.2f * s, Topic::Filth, 0.6f); break;
        case S_FLY_NEAR: if (voiceWait < 0.4f) utter(Voice::Disgust, 0.25f, Topic::Fly, 0.6f); break;
        case S_DARK: if (voiceWait < 0.6f) utter(Voice::Gasp, 0.3f, Topic::Dark, 0.9f); break;
        case S_POCKETED: utter(Voice::Gasp, 0.35f, Topic::Pocket, 1); break;
        case S_HOME: utter(Voice::Gasp, 0.35f, Topic::NewHome, 0.9f); break;
        case S_MANAGER: if (voiceWait < 0.6f) utter(Voice::Gasp, 0.2f, Topic::Boss, 0.9f); break;
        case S_SICK: utter(Voice::Moan, 0.3f, Topic::Sick, 0.7f); break;
        case S_MOCKED: utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Whimper, 0.35f, Topic::InsultBack, 0.8f); break;
        case S_ROBBED: utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Sob, 0.5f, Topic::Bullied, 0.6f); break;
        case S_HELPED: case S_COMFORTED: if (voiceWait < 1.2f) utter(Voice::Sigh, 0.3f, Topic::HelpBack, 0.9f); break;
        case S_ROOM_GOT: utter(Voice::Boast, 0.45f, Topic::Mine, 0.8f); break;
        case S_ROOM_LOST: utter(m.trait[TEMPER] > 0.45f ? Voice::Angry : Voice::Sob, 0.65f, Topic::RoomLost, 0.85f); break;
        case S_CANT_CLIMB: if (voiceWait < 1.5f) utter(m.trait[TEMPER] > 0.5f ? Voice::Angry : Voice::Sob, 0.5f, Topic::NoArms, 0.8f); break;
        case S_ARMED: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.35f + 0.35f * s, Topic::Disarm, 0.65f); break;
        case S_STABBED: reel = 1, utter(Voice::Scream, 1.15f, Topic::Stabbed, 0.6f); break;
        case S_GLASS_TAP: if (voiceWait < 0.9f) utter(m.belief[B_HAND_CRUEL] > 0.5f ? Voice::Gasp : Voice::Mutter, 0.3f, m.belief[B_HAND_CRUEL] > 0.5f ? Topic::HandNear : Topic::Demand, 0.6f); break;
        case S_DOOR_OPEN: if (s > 0.4f) utter(Voice::Gasp, 0.4f, Topic::Door, 0.7f); break;
        case S_COVERED: utter(Voice::Sigh, 0.35f, Topic::Calm, 0.8f); break;
        case S_YOUR_TURN: utter(m.trait[TEMPER] > 0.6f ? Voice::Angry : Voice::Plead, 0.5f, Topic::Queue, 0.75f); break;
        case S_UNSOLD: utter(m.trait[TEMPER] > 0.55f ? Voice::Angry : Voice::Sob, 0.85f, Topic::Unsold, 1); break;
        case S_BLACKOUT: utter(m.trait[COWARD] > 0.5f ? Voice::Scream : Voice::Gasp, 0.6f, Topic::Dark, 0.7f); break;
        case S_SHAKE: if (voiceWait < 0.8f) utter(s > 0.6f ? Voice::Scream : Voice::Yelp, 0.35f + 0.4f * s, Topic::Shake, 0.6f); break;
        case S_FALL: utter(Voice::Yelp, 0.5f, Topic::Fallen, 0.3f); break;
        case S_MEMENTO: utter(Voice::Sob, 0.3f, Topic::Memento, 0.8f); break;
        default: break;
    }
    if (a.arousal > 0.5f) blinkWait = std::min(blinkWait, 0.05f), blink = std::min(blink, 0.6f);
}

// ------------------------------------------------------------------------------------------------- the voice
void Anim::speak(const Eraser& e, const In& in) {
    const Mind& m = e.mind;
    voiceWait -= in.dt;
    if (e.dead || in.quietTime) { say = Voice::None, sayForce = 0; return; }
    if (sayForce > 0) { voiceWait = std::max(voiceWait, 0.6f + 0.9f * (1 - sat(sayForce))); return; }
    if (in.talking) voiceWait = std::max(voiceWait, 0.7f);
    if (voiceWait > 0) return;
    float talk = 0.35f + 0.9f * m.trait[TALKATIVE] + 0.4f * m.trait[LOUD];
    voiceWait = rng.range(2.0f, 8.0f) / talk;
    float pain = m.painTotal(), De = m.emo[DESPAIR];
    bool home = in.place == AT_HOME, pit = in.place == AT_PIT, belt = in.place == AT_BELT;
    struct C { Voice v; float w; Topic t; float words; } c[24];
    int n = 0;
    auto add = [&](Voice v, float w, Topic t = Topic::Count, float words = 0.6f) { if (w > 0.06f && n < 24) c[n++] = {v, w, t, words}; };
    if (in.place == AT_BOX && (m.show(PANIC) > 0.3f || m.show(FEAR) > 0.5f)) add(Voice::Scream, 1.5f * m.show(PANIC) + 0.3f, Topic::Panic, 0.8f);
    add(Voice::Scream, 1.6f * m.show(PANIC) - 0.5f);
    add(Voice::Moan, 1.2f * pain - 0.2f, Topic::Hurt, 0.35f);
    add(Voice::Sob, 1.3f * m.phys[TEARS] - 0.15f, De > 0.5f ? Topic::GaveUp : Topic::Count, 0.25f);
    add(Voice::Whimper, 0.9f * m.show(FEAR) - 0.12f, belt ? Topic::Queue : in.handNear > 0.25f ? Topic::HandNear : Topic::Count, 0.5f);
    add(in.held ? Voice::Beg : Voice::Plead, in.handNear > 0.3f ? m.show(FEAR) * (0.4f + m.trait[COWARD]) - 0.1f : 0, Topic::Plead, 0.8f);
    add(Voice::Angry, 1.0f * m.show(ANGER) + 0.8f * m.show(RAGE) - 0.15f, m.belief[B_HAND_CRUEL] > 0.5f && in.handNear > 0.1f ? Topic::Hate : Topic::Count, 0.5f);
    add(Voice::Taunt, 0.7f * m.show(CONTEMPT) + 0.3f * m.show(SWAGGER) - 0.12f);
    add(Voice::Laugh, 0.7f * m.show(JOY) - 0.3f + 0.3f * m.show(CONTEMPT) * m.trait[HUMOUR]);
    add(Voice::Happy, 0.8f * m.show(JOY) - 0.2f, in.place == AT_BOX ? Topic::Boxed : Topic::Count, 0.5f);
    add(Voice::Boast, 0.8f * m.show(SWAGGER) * m.trait[PRIDE] - 0.1f, Topic::Boast, 1);
    add(Voice::Sigh, 0.6f * De + 0.3f * m.phys[FATIGUE] - 0.1f, De > 0.45f ? Topic::GaveUp : Topic::Count, 0.4f);
    add(Voice::Sigh, 0.55f * m.show(BOREDOM) - 0.1f, Topic::Bored, 0.8f);
    add(Voice::Disgust, 0.6f * m.show(DISGUST) - 0.15f, Topic::Filth, 0.5f);
    add(Voice::Mutter, 0.10f + 0.3f * m.quirk[Q_MUTTER] + 0.4f * m.phys[DEMENTIA], m.phys[DEMENTIA] > 0.3f ? Topic::Muddled : Topic::Mutter, 1);
    add(Voice::Sigh, (home || pit) && !e.dead ? 0.35f * m.need[N_PRIVACY] - 0.05f : 0, Topic::Alone, 1);
    add(Voice::Mutter, home && in.handNear < 0.2f ? 0.22f * m.trait[GREED] * m.need[N_FOOD] : 0, Topic::Demand, 1);
    add(Voice::Moan, 0.7f * m.phys[STIFFNESS] - 0.15f, Topic::Old, 0.9f);
    add(Voice::Moan, 0.8f * e.ill - 0.15f, Topic::Sick, 0.8f);
    add(Voice::Effort, in.lying && !in.held ? 0.45f * (1 - De) : 0, Topic::Fallen, 0.75f);
    if (m.quirk[Q_HUM] > 0 && m.valence() > 0) add(Voice::Hum, 0.4f * m.quirk[Q_HUM], Topic::Hum, 1);
    float sum = 0;
    for (int i = 0; i < n; i++) sum += c[i].w;
    float quietness = 0.40f * (1 - m.arousal()) + 0.5f * De;
    if (sum <= 0 || rng.f() < quietness) return;
    float r = rng.f() * sum;
    for (int i = 0; i < n; i++)
        if ((r -= c[i].w) <= 0) {
            utter(c[i].v, clampf(0.14f + 0.45f * c[i].w + 0.2f * (m.trait[LOUD] - 0.5f), 0.08f, 0.9f), c[i].t, c[i].words * (0.5f + 0.7f * m.trait[TALKATIVE]));
            break;
        }
}

// ------------------------------------------------------------------------------------------------- the arms
void Anim::chooseActs(const Eraser& e, const EraserGpu& g, const In& in) {
    const Mind& m = e.mind;
    float F = m.show(FEAR), P = m.show(PANIC), A = m.show(ANGER), R = m.show(RAGE), S = m.show(SHAME), De = m.emo[DESPAIR], pain = m.painTotal(), res = m.resistance();
    float near = in.handNear;
    float limp = std::max({1.35f * De * De * (1 - 0.7f * res), 2.2f * (0.45f - m.phys[AWAKE]), m.traffic.flow() == Flow::Dissociated ? 1.4f : m.traffic.flow() == Flow::Frozen ? 0.55f : 0.f});
    for (int s = 0; s < 2; s++) {
        actT[s] += in.dt, dwell[s] -= in.dt;
        float u[int(Act::Count)] = {};
        auto U = [&](Act a) -> float& { return u[int(a)]; };
        U(Act::Hang) = 0.24f;
        U(Act::Limp) = limp;
        U(Act::Shield) = (0.95f * F + 0.5f * P) * (0.35f + 0.75f * near) * (in.held ? 0.55f : 1.f) - 0.05f;
        U(Act::Beg) = (0.75f * F + 0.2f * P) * (0.4f + 0.8f * m.trait[COWARD]) * (1 - A) * (0.45f + 0.6f * near) + (m.traffic.focus().ev.type == S_SCISSORS_NEAR || m.traffic.focus().ev.type == S_PRESS_NEAR || m.traffic.focus().ev.type == S_CHUTE_NEAR ? 0.32f * (1 - R) : 0.f);
        U(Act::Flail) = in.held ? 1.25f * res - 0.32f : in.airborne ? 0.9f : 0.75f * P - 0.35f + 0.4f * R * m.trait[IMPULSE] - 0.1f;
        U(Act::PushAway) = in.held || near > 0.45f ? 0.95f * res + 0.25f * A - 0.05f : 0;
        U(Act::Brace) = in.airborne ? 1.0f * (1 - De) : in.lying ? 0.30f * F : 0;
        U(Act::CoverEyes) = 0.62f * P * m.trait[COWARD] * (1 - near) + 0.5f * F * m.trait[COWARD] - 0.12f;
        U(Act::CoverMouth) = 0.55f * F * (1 - m.trait[COWARD]) + 0.4f * m.show(DISGUST) - 0.10f;
        U(Act::HideBody) = e.naked() ? 0.25f + 1.05f * S : 0.25f * S;
        U(Act::HoldSleeve) = in.sleeveTug > 0 ? 1.0f + 0.6f * S - 0.8f * De : 0;
        U(Act::HoldWound) = pain > 0.25f && e.bleeding() > 0.05f ? 0.30f + 0.75f * pain - (s == (e.id & 1) ? 0.28f : 0.f) : 0;
        U(Act::WipeTears) = m.phys[TEARS] > 0.3f ? 0.55f * m.phys[TEARS] * (1 - near) + 0.12f - 0.3f * R : 0;
        U(Act::Fists) = 0.75f * A + 0.7f * R - 0.12f;
        U(Act::RubHands) = 0.65f * m.show(CRAVING) + 0.42f * m.show(HOPE) * m.trait[GREED] + 0.2f * m.show(JOY) + 0.3f * m.quirk[Q_RUB_HANDS] - 0.12f;
        U(Act::Cheer) = 1.05f * m.show(JOY) + 0.3f * m.show(HOPE) - 0.62f;
        U(Act::HeadInHands) = 0.55f * m.show(GRIEF) + 0.42f * De + 0.3f * m.show(SADNESS) - 0.12f;
        U(Act::Crossed) = 0.42f * m.show(CONTEMPT) + 0.38f * m.show(BOREDOM) + 0.3f * m.show(ENVY) + 0.25f * A - 0.08f;
        U(Act::Scratch) = 0.45f * m.show(DISGUST) * (0.4f + std::max(e.dirt, e.mould)) + 0.3f * m.quirk[Q_SCRATCH] * smooth(0.5f, 0.8f, noise1(t * 0.13f, uint32_t(e.id))) - 0.03f;
        if (in.boxed) U(Act::Brace) = 0, U(Act::Flail) *= 0.5f, U(Act::PushAway) = 0;
        if (chew > 0) U(Act::Eat) = 1.1f;
        if (in.order.left > 0 && in.order.act != Act::Count) U(in.order.act) = std::max(U(in.order.act), in.order.urge);
        U(act[s]) += 0.14f;                                     // finishing what it has begun
        int b = 0;
        for (int i = 1; i < int(Act::Count); i++)
            if (u[i] > u[b]) b = i;
        if (Act(b) != act[s] && (dwell[s] <= 0 || u[b] > u[int(act[s])] + 0.45f)) {
            // the second arm usually follows the first
            act[s] = Act(b), actT[s] = rng.range(0, 0.15f), dwell[s] = rng.range(0.45f, 1.3f) * (1 + m.stiff());
        }
    }
    (void)g;
}

// ------------------------------------------------------------------------------------------------- the face
void Anim::faceTargets(const Eraser& e, const In& in, FaceGpu& f) const {
    const Mind& m = e.mind;
    auto v = [&](Emo x) { return m.show(x); };
    float F = v(FEAR), P = v(PANIC), A = v(ANGER), R = v(RAGE), S = v(SHAME), G = v(DISGUST), Sa = sat(v(SADNESS) + 0.8f * v(GRIEF)), J = v(JOY), H = v(HOPE), Sw = v(SWAGGER);
    float C = v(CONTEMPT), B = v(BOREDOM), I = v(INTEREST), Cr = v(CRAVING), E = v(ENVY), De = m.emo[DESPAIR], Re = v(RELIEF);
    float pain = sat(m.painTotal() * 1.1f), tr = m.phys[TREMOR], cry = m.phys[TEARS], old = m.phys[STIFFNESS], dem = m.phys[DEMENTIA], awake = m.phys[AWAKE];
    // strong feelings crowd out weak ones, so that a face says one thing at a time
    float neg = std::max({F, P, A, R, pain, S, Sa});
    J *= 1 - 0.85f * neg, H *= 1 - 0.7f * neg, Cr *= 1 - 0.8f * neg, Sw *= 1 - 0.8f * neg, B *= 1 - neg, I *= 1 - 0.8f * neg, C *= 1 - 0.7f * std::max({F, P, pain}), G *= 1 - 0.5f * std::max(P, pain), E *= 1 - 0.7f * neg;
    A *= 1 - 0.65f * P, S *= 1 - 0.7f * std::max(P, R), Sa *= 1 - 0.5f * R;
    float wince = smooth(0.35f, 0.8f, pain) * (0.6f + 0.4f * std::sin(t * 1.7f + float(e.id)));
    float n1 = noise1(t * 0.7f, uint32_t(e.id) * 3), n2 = noise1(t * 0.9f, uint32_t(e.id) * 5 + 1);
    float side = seedFloat(e.seed + 5) > 0.5f ? 1.f : 0.f;       // its favourite corner of the mouth
    for (int s = 0; s < 2; s++) {
        float fav = s == int(side) ? 1.f : 0.f;
        float open = 0.74f + 0.30f * F + 0.36f * P - 0.22f * A - 0.10f * R - 0.24f * S - 0.22f * J - 0.34f * B - 0.30f * De - 0.18f * Cr - 0.16f * C + 0.14f * I - 0.28f * m.phys[FATIGUE] - 0.9f * wince - 0.22f * old - 0.12f * E + 0.03f * n1;
        open = lerp(open, 0.05f, smooth(0.45f, 0.1f, awake));
        f.lid[s] = {clampf(open, 0, 1.15f), sat(0.10f + 0.55f * J + 0.42f * A + 0.35f * R + 0.5f * wince + 0.25f * S + 0.32f * Sw + 0.4f * Cr + 0.3f * C), clampf(0.55f * A + 0.42f * R + 0.18f * C + 0.15f * E - 0.45f * F - 0.45f * Sa - 0.3f * S - 0.35f * De, -1, 1), sat(0.75f * wince + 0.22f * J + 0.16f * R + 0.25f * C + 0.3f * Cr)};
        f.brow[s] = {clampf(0.75f * F + 0.75f * P + 0.5f * I + 0.3f * H + 0.2f * J + 0.25f * Cr - 0.60f * A - 0.55f * R - 0.35f * wince - 0.15f * B + 0.55f * fav * std::max(C, 0.7f * Sw) + 0.05f * n2 - 0.12f * old, -1, 1),
                     clampf(0.85f * Sa + 0.75f * F + 0.45f * P + 0.6f * S + 0.55f * wince + 0.35f * De - 0.95f * A - 0.95f * R - 0.2f * E, -1, 1), sat(0.95f * A + R + 0.25f * F + 0.65f * wince + 0.25f * G + 0.2f * De + 0.35f * E), sat(0.22f + 0.4f * Sw + 0.35f * Cr + 0.45f * I + 0.3f * F - 0.3f * De)};
        f.eye[s] = {clampf(0.44f + 0.15f * I + 0.15f * Cr + 0.1f * S - 0.24f * P - 0.16f * F - 0.08f * R + 0.15f * (e.dead ? 1.f : 0.f), 0.15f, 0.85f), eyeRed, cry, sat(swell + 0.7f * e.bruise * fav)};
    }
    float env = sat(voiceLevel);
    float hush = lerp(1.f, 0.15f, sat(0.6f * B + De));
    float open = 0.55f * P + 0.20f * F * hush + 0.20f * J + 0.30f * R * (0.5f + 0.5f * n1) + 0.35f * wince + 0.10f * De + 0.12f * dem + 0.95f * env + 0.12f * m.phys[BREATH] * m.phys[ADRENALINE] + 0.06f * I;
    float chewing = chew > 0 ? 0.22f + 0.22f * std::sin(t * 15) : 0;
    f.mouth0 = {clampf(std::max(open, chewing), 0, 1.1f), sat(0.55f + 0.35f * J + 0.35f * R + 0.15f * A + 0.2f * P + 0.25f * Cr + 0.25f * Sw - 0.30f * S - 0.15f * Sa - 0.2f * B + 0.12f * env),
                clampf(0.95f * J + 0.45f * H + 0.45f * Sw + 0.6f * Cr + 0.35f * Re + 0.25f * C - 0.75f * Sa - 0.55f * F - 0.45f * P - 0.45f * A - 0.25f * R - 0.45f * G - 0.35f * S - 0.45f * De - 0.4f * wince - 0.3f * E - 0.12f * old, -1, 1), sat(0.42f * S + 0.30f * B + 0.28f * E + 0.2f * C - 0.4f * env)};
    float shut = 1 - 0.75f * sat(open * 1.4f);
    f.mouth1 = {sat(0.75f * G + 0.4f * A + 0.75f * R + 0.35f * wince + (side < 0.5f ? 0.75f * C : 0.f)), sat(0.75f * G + 0.4f * A + 0.75f * R + 0.35f * wince + (side > 0.5f ? 0.75f * C : 0.f)), sat((0.85f * R + 0.35f * A + 0.65f * wince + 0.3f * F + 0.25f * Cr) * shut), sat(0.35f * Cr + 0.2f * dem + 0.15f * J)};
    if (lick > 0) f.mouth0.x = std::max(f.mouth0.x, 0.42f + 0.12f * std::sin(t * 9)), f.mouth1.w = 1, f.mouth1.z = 0;
    f.mouth2 = {sat(0.75f * Sa + 0.3f * S + 0.35f * E + 0.25f * De), (side > 0.5f ? 1.f : -1.f) * sat(0.5f * Sw + 0.6f * C), 0.5f * R * n2 + 0.4f * dem * n1 + (chew > 0 ? 0.6f * std::sin(t * 7.5f) : 0.f), sat(0.9f * tr * (0.3f + 0.7f * std::max({F, P, Sa, S, cry})))};
    f.skin0 = {sat(1.05f * S + 0.25f * A + 0.35f * R + 0.15f * J), sat(0.45f * F + 0.55f * P + 1.4f * (1 - e.blood) + 0.35f * e.ill + 0.2f * De), m.phys[SWEAT], sat(0.7f * cry + 0.35f * eyeRed + 0.3f * S)};
    f.skin1 = {sat(1.15f * old + 0.35f * e.wear), sat(e.ill * 0.9f + m.phys[INFECTION] * 0.6f + 0.6f * e.rot), e.bruise, sat(0.8f * R + 0.3f * A + (in.held ? 0.35f * m.resistance() : 0.f))};
    f.mark = {sat(e.dirt * 1.2f), sat(e.black * e.fedDays * 0.5f), e.wear, e.dead ? 1.f : 0.f};
    if (e.dead) {
        for (int s = 0; s < 2; s++) f.lid[s] = {0.42f + 0.2f * seedFloat(e.seed + uint64_t(s)), 0.05f, -0.1f, 0}, f.brow[s] = {-0.05f, 0.25f, 0.05f, 0.2f}, f.eye[s] = {0.72f, 0.35f, 0, swell};
        f.mouth0 = {0.22f, 0.5f, -0.3f, 0}, f.mouth1 = {0, 0, 0, 0.25f}, f.mouth2 = {0.1f, 0.3f, 0.5f, 0}, f.skin0 = {0, 0.9f, 0, 0.2f};
    }
}

static void ease(vec4& a, const vec4& b, float k) { a = lerp(a, b, k); }

// ----------------------------------------------------------------------------------------------- every frame
void Anim::update(Eraser& e, EraserGpu& g, const In& in) {
    Mind& m = e.mind;
    float dt = in.dt;
    t += dt;
    chew = std::max(0.f, chew - dt), lick = std::max(0.f, lick - dt), reel = std::max(0.f, reel - 1.6f * dt);
    float slow = 1 - 0.62f * m.phys[STIFFNESS] - 0.25f * m.phys[FATIGUE];
    float tr = e.dead ? 0 : m.phys[TREMOR];
    vec3 down = body::dirLocal(g, {0, -1, 0});

    // ---- breath and pulse
    float br = (0.22f + 0.95f * m.phys[BREATH] * m.phys[BREATH]) * (e.dead ? 0.f : 1.f);
    breath += dt * br;
    float hr = e.dead ? 0 : 1.05f + 2.3f * m.phys[HEART];
    beat += dt * hr;
    float bp = beat - std::floor(beat);
    pulse = e.dead ? 0 : std::exp(-sq((bp - 0.08f) / 0.05f)) + 0.6f * std::exp(-sq((bp - 0.27f) / 0.06f));
    float bw = std::sin(breath * 2 * PI);
    float sob = m.phys[TEARS] > 0.35f ? std::pow(std::max(0.f, std::sin(t * 9.f)), 3.f) * smooth(-0.2f, 0.5f, noise1(t * 0.6f, uint32_t(e.id) + 40)) * m.phys[TEARS] : 0;

    // ---- eyes
    vec3 headLocal{0, 58, 8};
    auto aim = [&](vec3 world) {
        vec3 d = normalize(body::toLocal(g, world) - headLocal);
        float z = std::max(d.z, 0.18f);
        return vec2{clampf(d.x / z * 0.95f, -1.25f, 1.25f), clampf(d.y / z * 0.95f, -1, 1)};
    };
    float panic = m.emo[PANIC], dem = m.phys[DEMENTIA];
    gazeHold -= dt;
    if (gazeHold <= 0 && !e.dead) {
        float pull = in.lookPull * (1 - 0.6f * dem);
        if (m.traffic.flow() == Flow::Dissociated) pull = 0;
        if (rng.f() < pull) {
            gazeTo = aim(in.look);
            glance = 1;
            // ashamed ones look away from whoever is watching
            if (m.show(SHAME) > 0.35f && rng.f() < m.show(SHAME)) gazeTo = {gazeTo.x > 0 ? -0.8f : 0.8f, -0.65f}, glance = 0;
            gazeHold = rng.range(0.25f, 1.1f) * (1 - 0.6f * panic);
        } else if (m.emo[DESPAIR] > 0.6f || m.traffic.flow() == Flow::Dissociated) {
            gazeTo = {0.15f * rng.normal(), -0.45f + 0.1f * rng.normal()}, glance = 0, gazeHold = rng.range(1.5f, 5);
        } else {
            gazeTo = {0.45f * rng.normal(), -0.05f + 0.25f * rng.normal()}, glance = 0;
            if (m.quirk[Q_SIDE_EYE] > 0 && rng.chance(0.3f)) gazeTo.x = rng.chance(0.5f) ? 1.f : -1.f;
            gazeHold = rng.range(0.4f, 2.6f) * (1 - 0.75f * panic);
        }
        gazeHold *= 1 + 1.2f * m.phys[STIFFNESS];
        if (length(gazeTo - gaze) > 0.9f && rng.chance(0.5f)) blinkWait = 0;
    } else if (glance == 1 && !e.dead) gazeTo = aim(in.look);           // smooth pursuit
    float sacc = 1 - std::exp(-dt * (glance == 1 && length(gazeTo - gaze) < 0.3f ? 18.f : 42.f) * (1 - 0.6f * m.phys[STIFFNESS]));
    if (!e.dead) gaze = gaze + (gazeTo - gaze) * sacc;
    float jx = 0.02f * noise1(t * 7, 91u + uint32_t(e.id)) * (1 + 4 * tr), jy = 0.02f * noise1(t * 7, 92u + uint32_t(e.id)) * (1 + 3 * tr);

    // ---- blinking
    blinkWait -= dt;
    if (blinkWait <= 0 && !e.dead) {
        blink = std::max(0.f, blink - dt * 13 * slow);
        if (blink <= 0) blinkWait = rng.range(1.2f, 5.5f) * (m.quirk[Q_BLINKER] > 0 ? 0.35f : 1.f) * (panic > 0.5f ? 2.2f : 1.f) * (m.phys[TEARS] > 0.3f ? 0.45f : 1.f) + 0.2f;
    } else blink = std::min(1.f, blink + dt * 8 * slow);
    if (e.dead) blink = 1;

    eyeRed = approach(eyeRed, sat(0.75f * m.phys[TEARS] + 0.35f * m.emo[RAGE] + 0.3f * m.phys[FATIGUE] + 0.4f * m.phys[INFECTION] + 0.25f * e.ill), 0.06f, dt);
    swell = approach(swell, sat(0.55f * m.phys[TEARS] + 0.2f * m.phys[INFLAMED]), 0.03f, dt);

    // ---- muscles move at their own speed
    FaceGpu f = face;
    faceTargets(e, in, f);
    float quick = 1 - std::exp(-dt * (7 + 13 * m.arousal()) * slow), mk = 1 - std::exp(-dt * 26);
    for (int s = 0; s < 2; s++) {
        vec4 l = f.lid[s];
        ease(face.lid[s], l, quick), ease(face.brow[s], f.brow[s], quick * 0.8f), ease(face.eye[s], f.eye[s], quick * 0.4f);
        face.gaze[s] = {gaze.x + jx, gaze.y + jy};
        // a lazy eye in the demented, convergence on what is near
        if (dem > 0.2f) face.gaze[s].x += (s ? 0.25f : -0.1f) * dem;
        if (glance == 1 && in.lookPull > 0.4f) face.gaze[s].x += (s == 0 ? 0.07f : -0.07f);
    }
    ease(face.mouth0, f.mouth0, std::max(quick, voiceLevel > 0.02f ? mk : 0.f)), ease(face.mouth1, f.mouth1, quick), ease(face.mouth2, f.mouth2, quick * 0.8f);
    float colour = 1 - std::exp(-dt * 1.6f);
    ease(face.skin0, f.skin0, colour), ease(face.skin1, f.skin1, colour), face.mark = f.mark;
    face.geo.y = e.look.eye * (1 + 0.05f * m.emo[PANIC]);
    blush = face.skin0.x, sweat = face.skin0.z;

    // ---- arms
    if (!e.dead) chooseActs(e, g, in);
    else act[0] = act[1] = Act::Limp;
    vec3 hl = body::toLocal(g, in.hand), ol = body::toLocal(g, in.order.target), ol2 = body::toLocal(g, in.order.target2);
    // where it hurts most: the freshest wound
    vec3 wound{0, 30, 9};
    float worst = 0;
    for (const Wound& w : e.wound)
        if (w.on() && w.bleed > worst) {
            worst = w.bleed;
            vec3 c = e.centre();
            wound = c + w.n * (w.d - dot(w.n, c));
        }
    for (const Nick& n : e.nick) if (n.r > 0 && n.bleed * 0.6f > worst) worst = n.bleed * 0.6f, wound = n.c;
    float vig = sat(0.25f + 0.9f * m.arousal());
    for (int s = 0; s < 2; s++) {
        int side = s ? -1 : 1;
        Act a = act[s];
        if (a == Act::Stab && in.armed >= 0 && in.armed != s) a = Act::PushAway;
        vec3 tg = a == Act::HoldWound ? wound : in.order.left > 0 && (a == in.order.act || act[s] == in.order.act) ? (s && in.order.two ? ol2 : ol) : hl;
        vec3 mt = tg, md = down;
        mt.x *= float(side), md.x *= float(side);
        HandPose h = gesture(a, side, actT[s], vig, mt, md, uint32_t(e.seed));
        // nerves
        h.wrist += vec3{noise1(t * 11, uint32_t(e.id) * 9 + uint32_t(s)), noise1(t * 12, uint32_t(e.id) * 9 + 3 + uint32_t(s)), noise1(t * 10, uint32_t(e.id) * 9 + 6 + uint32_t(s))} * (1.5f * tr);
        if (in.armed == s) for (float& c : h.curl) c = std::max(c, 0.9f);
        if (side < 0) h = h.mirrored();
        if (in.boxed) {
            // shoulder to shoulder between cardboard walls: the arms stay in front
            float x = h.wrist.x * float(side);
            h.wrist = {float(side) * clampf(x, -5, 11), clampf(h.wrist.y, 14, 60), std::max(h.wrist.z, 11.5f)};
            h.elbow = {float(side) * 0.25f, -0.7f, 0.9f};
        }
        bool snap = a == Act::Punch || a == Act::Stab || a == Act::Climb || a == Act::Wave || a == Act::Flail || a == Act::Swat || a == Act::Beg || a == Act::Scratch || a == Act::RubHands;
        float k = 1 - std::exp(-dt * (snap ? 26.f : a == Act::Limp ? 5.f : 9.f + 9 * vig) * slow);
        hand[s] = body::mix(hand[s], h, actT[s] < 0.18f ? k * 0.7f : k);
    }
    swing(e, g, in);

    // ---- posture: forward/back, sideways, twist, as a springy column
    vec3 acc = (in.vel - lastV) * (1 / std::max(dt, 1e-3f));
    lastV = in.vel;
    acc = acc * std::min(1.f, 60 / std::max(length(acc), 1e-3f));
    vec3 al = body::dirLocal(g, acc);
    float F = m.show(FEAR), A = std::max(m.show(ANGER), m.show(RAGE)), De = m.emo[DESPAIR], S = m.show(SHAME), Sa = m.show(SADNESS), J = m.show(JOY), Sw = m.show(SWAGGER);
    vec3 want;
    if (!e.dead) {
        vec2 away{0, 0};
        if (in.handNear > 0.02f && !in.held) {
            vec3 h2 = hl - vec3{0, 45, 0};
            float l = std::max(std::sqrt(h2.x * h2.x + h2.z * h2.z), 1.f);
            float dirn = (F * 1.2f + 0.3f * S - 0.7f * A - 0.5f * sat(m.belief[B_HAND_KIND] - 0.5f)) * in.handNear;
            away = {-h2.x / l * dirn, -h2.z / l * dirn};
        }
        want.x = 0.30f * De + 0.20f * Sa + 0.14f * S - 0.10f * Sw + 0.08f * A + 0.34f * away.y - 0.05f * J + 0.18f * m.phys[STIFFNESS] + 0.10f * sob;
        want.y = 0.34f * away.x + 0.05f * noise1(t * 0.21f, uint32_t(e.id) + 17) + (J > 0.3f ? 0.10f * J * std::sin(t * 8.5f) : 0.f);
        want.z = clampf((std::fabs(gaze.x) > 0.45f ? gaze.x * 0.30f : 0.f) + (S > 0.4f && glance == 0 ? 0.3f * S * sgn(gaze.x) : 0.f), -0.5f, 0.5f);
        float res = in.held ? m.resistance() : 0;
        if (res > 0.05f) {
            float w = 2.6f + 3.4f * res;
            want.x += 0.42f * res * noise1(t * w, uint32_t(e.id) + 23), want.y += 0.46f * res * noise1(t * w, uint32_t(e.id) + 24), want.z += 0.75f * res * noise1(t * w * 0.8f, uint32_t(e.id) + 25);
        }
        // the arms are short: what lies on the ground is reached by bowing to it
        if (!in.lying && !in.held && in.order.left > 0 && (in.order.act == Act::Eat || in.order.act == Act::Reach || in.order.act == Act::Scratch || in.order.act == Act::Swat) && ol.y < 34) {
            float l = std::max(std::sqrt(ol.x * ol.x + ol.z * ol.z), 6.f), bow = 0.85f * smooth(34, 4, ol.y) * smooth(75, 45, l);
            want.x += bow * ol.z / l, want.y += bow * ol.x / l;
        }
        if (in.lying) want.x *= 0.4f, want.y *= 0.5f;
        if (in.boxed) want = want * 0.45f;
        if (act[0] == Act::Crawl) want.y += 0.12f * std::sin(actT[0] * 0.85f * 2 * PI);
    }
    float K = 520 * (e.dead ? 0.8f : 1.f), D = 21;
    vec3 push{-al.z * 5.5f, -al.x * 5.5f, 0};
    swayV += ((want - sway) * K - swayV * D + push) * dt;
    sway += swayV * dt;
    sway = {clampf(sway.x, -1, 1), clampf(sway.y, -1, 1), clampf(sway.z, -1, 1)};
    float shake = tr * 0.020f + reel * 0.10f;
    float shx = shake * noise1(t * 23, uint32_t(e.id) + 60), shy = shake * noise1(t * 21, uint32_t(e.id) + 61), shz = shake * 1.6f * noise1(t * 19, uint32_t(e.id) + 62);
    float cower = e.dead ? 0 : -0.055f * F - 0.03f * De - 0.02f * S + 0.022f * Sw + 0.015f * J;
    pose0 = {in.stretch + cower * (in.stretch > 0.01f ? 0.f : 1.f) + 0.010f * reel * std::sin(t * 60), sway.x + shx, sway.y + shy, sway.z + shz};
    pose1 = {in.neckY, in.neck, 0.022f * bw * (0.5f + 1.5f * m.phys[BREATH]) + 0.03f * sob, e.ill * 0.05f};

    speak(e, in);
}

// The hand as a weight on a short tether: muscles pull it to where it belongs, whatever tone is missing gravity takes over.
void Anim::swing(const Eraser& e, const EraserGpu& g, const In& in) {
    const Mind& m = e.mind;
    const int N = 3;
    const float h = std::min(in.dt, 0.033f) / float(N);
    float awake = e.dead ? 0.f : smooth(0.08f, 0.4f, m.phys[AWAKE]);
    for (int s = 0; s < 2; s++) {
        shown[s] = hand[s];
        float side = s ? -1.f : 1.f, L = 0.001f * std::max(4.f, 24.6f * e.arm[size_t(s)].len);
        vec3 S = body::toWorld(g, {14.4f * side, body::SHOULDER_Y, 0.4f}), goal = body::toWorld(g, hand[s].wrist);
        if (!wristOn || length(wristP[s] - goal) > 0.06f || in.dt <= 0) wristP[s] = goal, wristV[s] = in.vel;
        float tone = act[s] == Act::Limp ? 0.05f * awake : awake * (1 - 0.35f * m.phys[STIFFNESS]);
        bool quick = act[s] == Act::Punch || act[s] == Act::Stab || act[s] == Act::Climb || act[s] == Act::Flail || act[s] == Act::Scratch || act[s] == Act::RubHands || act[s] == Act::Swat || act[s] == Act::Wave;
        float K = (quick ? 5200.f : 1500.f) * tone, D = 1.25f * std::sqrt(std::max(K, 1.f)) + 2.2f;
        vec3 &x = wristP[s], &v = wristV[s];
        for (int i = 0; i < N; i++) {
            v += ((goal - x) * K - (v - in.vel) * D + vec3{0, -9.81f * (1 - tone), 0}) * h;
            x += v * h;
            vec3 d = x - S;
            float l = length(d);
            if (l > L) {                                             // the arm is only that long
                d = d * (1 / l), x = S + d * L;
                float out = dot(v - in.vel, d);
                if (out > 0) v -= d * out;
            }
            // not through its own body, not through the ground
            vec3 q = body::toLocal(g, x);
            if (std::fabs(q.x) < 16 && std::fabs(q.z) < 9 && q.y > e.lo.y && q.y < e.hi.y) {
                float ex = 16 - std::fabs(q.x), ez = 9 - std::fabs(q.z);
                vec3 n = ex < ez ? vec3{side, 0, 0} : vec3{0, 0, sgn(q.z)};
                q += n * std::min(ex, ez), x = body::toWorld(g, q);
                vec3 w = body::dirWorld(g, n);
                float in_ = dot(v - in.vel, w);
                if (in_ < 0) v -= w * (in_ * 1.1f);
            }
            if (x.y < in.floor + 0.0022f) x.y = in.floor + 0.0022f, v.y = std::max(v.y, 0.f), v.x *= 0.9f, v.z *= 0.9f;
        }
        vec3 q = body::toLocal(g, x), lag = q - hand[s].wrist;
        if (!std::isfinite(q.x + q.y + q.z)) { x = goal, v = in.vel; continue; }
        shown[s].wrist = q;
        // the hand itself trails behind the wrist; a dangling one points away from the shoulder
        vec3 out = normalize(q - vec3{14.4f * side, body::SHOULDER_Y, 0.4f} + vec3{0, 0, 1e-3f});
        shown[s].fwd = normalize(lerp(hand[s].fwd - lag * 0.045f, out, 0.8f * (1 - tone)));
        if (std::fabs(dot(shown[s].fwd, shown[s].back)) > 0.93f) shown[s].back = normalize(cross(shown[s].fwd, vec3{side, 0.2f, 0.3f}));
    }
    wristOn = true;
}

void Anim::finish(const Eraser& e, EraserGpu& g, ArmGpu arms[2]) const {
    g.pose0 = pose0, g.pose1 = pose1;
    g.skinB.y = blush, g.skinB.z = sweat;
    g.heart = {0, 26, 0}, g.beat = pulse;
    const Mind& m = e.mind;
    for (int s = 0; s < 2; s++) {
        const Limb& l = e.arm[size_t(s)];
        ArmGpu& a = arms[s];
        a = ArmGpu{};
        a.len = l.len;
        a.r = 1;
        a.cut = l.cut, a.healed = l.healed, a.fresh = l.fresh;
        a.seed = seedFloat(e.seed * 5 + uint64_t(s));
        body::solveArm(g, s ? -1.f : 1.f, wristOn ? shown[s] : hand[s], a);
        a.tint = {e.look.tint, std::max(l.grey, e.grey)};
        a.mark = {std::max(l.dirt, e.dirt), l.blood, l.dried, sat(l.sore + 0.25f * m.show(RAGE))};
        a.rot = e.rot;
    }
}
