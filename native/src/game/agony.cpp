// How pain and fear sound. Never one scream for everything: what hurts, how much of it, on whom, with how much breath and voice left,
// what comes a moment later, and how fear climbs step by step, holds one fast, breaks out, and ebbs away again.
#include "game/stage.h"

using namespace mind;
using namespace will;
namespace P_N = says::Pain;
namespace D_R = says::Dread;

// Called with every rise of pain: d is by how much, 0..1.
void Stage::ache(Actor& a, Stim s, Part p, float d) {
    Actor::Agony& w = a.agony;
    int k = P_N::Sharp;
    float heavy = 1;
    switch (s) {
        case S_SQUEEZE: case S_PRESSED: case S_PINNED: case S_TRAPPED: k = P_N::Crush, heavy = 1.15f; break;
        case S_TEAR: case S_STRETCH: case S_PART_LOST: k = p == P_ARM_L || p == P_ARM_R ? P_N::Arm : P_N::Tear, heavy = 1.35f; break;
        case S_PUNCHED: case S_IMPACT: case S_FALL: case S_THROWN: case S_TOPPLED: case S_PUSHED: case S_SHAKE: k = p == P_HEAD || p == P_FACE ? P_N::Head : p == P_BELLY || p == P_GUTS ? P_N::Belly : P_N::Sharp, heavy = 0.85f; break;
        case S_WOUND_THROB: k = P_N::Sore, heavy = 0.7f; break;
        case S_FLY_PECK: case S_POKE: k = P_N::Nick, heavy = 0.6f; break;
        default: break;
    }
    if (p == P_EYES) k = P_N::Eye, heavy = 1.4f;
    const float x = heavy * (1.25f * d + 0.35f * a.e.mind.painTotal());
    if (s == S_SQUEEZE || s == S_PRESSED) w.choke = std::max(w.choke, d > 0.05f || a.e.mind.painTotal() > 0.5f ? 0.8f : 0.f);
    if (w.wait > 0 && x < w.hit) return;                           // the worse of two at once
    if (w.wait <= 0) w.wait = 0.05f + 0.10f * a.e.mind.why.pause(0, 1) + 0.14f * a.e.mind.stiff() + (x > 0.85f ? a.e.mind.why.range(0.15f, 0.55f) : 0.f);      // the very worst takes the breath away first
    w.hit = x, w.kind = k, w.part = p, a.a.voiceWait = std::max(a.a.voiceWait, 0.7f);
    if (x > 0.85f) a.wear = a.e.mind.why.due(0.5f) ? Mien::HeldBreath : Mien::AgonyWide, a.wearT = w.wait + 0.1f, hushed_++;
}
// Words if there are any for it, else a sound.
void Stage::wail(Actor& a, Move m, int arg, Voice v, float force, float words, Fx& fx) {
    Actor::Agony& w = a.agony;
    w.force = force, w.strain = sat(1.3f * force - 0.45f);
    a.a.voiceWait = std::max(a.a.voiceWait, 1.2f + 1.5f * force);
    if (v == Voice::Scream && w.hoarse > 0.62f) v = Voice::Moan, force *= 0.8f;                 // there is nothing left to scream with
    // a wound that goes on throbbing is not told anew every few seconds: the hand on it and the face say it, the words come now and then
    if (m == Move::Pain && force < 0.62f && !a.held && w.byHand <= 0) {
        if (float(lived_) - a.ached < 11 + 9 * a.e.mind.trait[BRAVADO] - 5 * a.e.mind.trait[DRAMA]) return;
        a.ached = float(lived_);
    }
    if (force > 0.6f) w.hoarse = sat(w.hoarse + 0.05f * force * (v == Voice::Scream ? 2.f : 1.f));
    (m == Move::Pain ? aches_[size_t(arg)] : dreads_[size_t(arg)])++;
    if ((a.e.mind.why.due(words) || !mayCry(a, v, force)) && saying(a, m, arg, std::min(force, 1.1f), fx)) { a.rank = force > 0.75f ? 3 : force > 0.4f ? 2 : 1; return; }
    if (v == Voice::None) return;
    cry(a, v, force, fx), a.rank = std::max(a.rank, force > 0.75f ? 3 : force > 0.4f ? 2 : 1);
    if (v == Voice::Scream && force > 0.6f) tell(S_SCREAM, foot(a), 0.6f, 0.5f * force, a.e.id, a.e.id);
}
void Stage::agony(Actor& a, float dt, Fx& fx) {
    Actor::Agony& w = a.agony;
    Mind& m = a.e.mind;
    if (a.e.dead) return;
    auto T = [&](Trait t) { return m.trait[t]; };
    w.hoarse = std::max(0.f, w.hoarse - dt * (a.speaking > 0 ? 0.002f : 0.007f)), w.strain = std::max(0.f, w.strain - 0.5f * dt), w.level *= std::exp(-dt / (5 + 9 * w.level));
    const bool choked = (w.choke -= dt) > 0;
    if (choked) w.air = std::max(0.f, w.air - 0.30f * dt); else if (w.air < 1) {
        if (w.air < 0.45f && w.choke > -dt * 1.5f) wail(a, Move::Pain, P_N::Choke, Voice::Gasp, 0.6f, 0.4f, fx), a.wear = Mien::Winded, a.wearT = 2, a.e.hands() ? act(a, Act::ClutchThroat, shoulder(a), 1.2f, 1.6f) : void();      // air at last
        w.air = std::min(1.f, w.air + 0.5f * dt);
    }
    if (m.out() || m.phys[AWAKE] < 0.12f) { w.wait = 0, w.hit = 0, w.stage = 0; return; }
    if (w.byHand <= 0) w.pleas = 0;
    const bool fading = a.e.blood < 0.42f || m.phys[AWAKE] < 0.42f || a.dying > 0;
    // ---- pain, the moment it strikes
    if (w.wait > 0 && (w.wait -= dt) <= 0) {
        // the same blow is not the same for everybody, nor in a rage, nor the tenth time
        const float x = clampf(w.hit * (1.12f - 0.38f * T(BRAVADO) + 0.28f * T(COWARD) + 0.12f * T(DRAMA) + 0.22f * (T(PAINFUL) - 0.5f) - 0.35f * m.show(RAGE) - 0.25f * sat(m.phys[ADRENALINE] - 0.5f)) * a.e.mind.why.range(0.9f, 1.1f), 0, 1.35f);
        const int k = w.kind;
        const bool his = w.byHand > 0;
        w.hit = 0, w.level = std::max(w.level, x), w.step = 0;
        if (x > 0.3f) hush(a, fx);
        if (fading) wail(a, Move::Pain, P_N::Fade, x > 0.4f ? Voice::Moan : Voice::Sigh, 0.16f + 0.2f * x, 0.6f, fx);
        else if (his && x >= 0.30f && !(choked && w.air < 0.45f) && implore(a, x, true, fx)) {}                                            // it is him, and he can hear it
        else if (choked && x > 0.25f) wail(a, Move::Pain, w.air > 0.5f ? P_N::Crush : P_N::Choke, w.air > 0.5f ? Voice::Moan : Voice::Gasp, w.air > 0.5f ? 0.65f : 0.35f, 0.75f, fx);
        else if (x < 0.14f) { if (a.e.mind.why.due(0.55f)) wail(a, Move::Pain, P_N::Nick, Voice::None, 0.2f, 0.6f, fx); }                                       // a hiss through the teeth, or nothing
        else if (T(BRAVADO) > 0.62f && x < 0.62f && a.e.mind.why.due(0.6f)) { a.wear = Mien::Teeth, a.wearT = 1.2f, swallowed_++, wail(a, Move::Pain, P_N::Nick, Voice::Effort, 0.30f, 0.15f, fx); }      // it would never let anybody hear that
        else if (x < 0.36f) wail(a, Move::Pain, P_N::Nick, Voice::Yelp, 0.30f + 0.5f * x, 0.55f, fx);
        else if (x < 0.66f) wail(a, Move::Pain, k, a.e.mind.why.due(0.75f) ? Voice::Yelp : Voice::Scream, 0.45f + 0.5f * x, 0.6f, fx);
        else if (x < 0.95f) wail(a, Move::Pain, k, Voice::Scream, 0.40f + 0.62f * x, 0.45f, fx);
        else wail(a, Move::Pain, P_N::Tear, Voice::Scream, 1.12f, 0.35f, fx);
        w.after = his ? a.e.mind.why.range(0.5f, 1.4f) : x > 0.66f ? a.e.mind.why.range(0.9f, 1.7f) : a.e.mind.why.range(1.8f, 3.8f);
        // it closes round the place that hurts, or throws itself about
        w.thrash = 0;
        if (x > 0.2f && a.e.hands() && (a.order.left <= 0.1f || x > 0.45f)) contort(a, x);
        return;
    }
    // ---- and what comes after it
    const float hurt = m.painTotal();
    w.byHand = std::max(0.f, w.byHand - dt);
    // as long as it has the upper hand, the arms do not stay with anything
    if ((m.ordeal.rules() || (m.ordeal.tier() >= 3 && m.ordeal.left() > 0.45f)) && (w.thrash -= dt) <= 0 && !fading) { if (a.e.hands()) contort(a, std::max(w.level, 0.7f)); else w.thrash = 1; }
    if (w.level > 0.10f && hurt > 0.10f && a.speaking <= 0.05f && (w.stage < 3 || w.byHand > 0) && (w.after -= dt) <= 0) {
        const float f = 0.16f + 0.45f * w.level;
        const bool his = w.byHand > 0 && w.pleas < 9;
        if (fading) wail(a, Move::Pain, P_N::Fade, Voice::Moan, 0.18f, 0.7f, fx);
        else if (his && implore(a, std::max(w.level, 0.8f * hurt), false, fx)) { w.pleas++, w.after = a.e.mind.why.pause(0.4f, 1.6f) + 0.15f * float(w.pleas); return; }
        else if (m.ordeal.rules() && a.e.mind.why.due(0.6f)) { wail(a, Move::Pain, w.kind, Voice::Scream, 0.65f + 0.4f * m.ordeal.left(), 0.35f, fx), w.after = a.e.mind.why.pause(0.5f, 1.5f); return; }      // on and on
        else switch (w.step) {
            case 0: wail(a, Move::Pain, w.level > 0.6f ? w.kind : P_N::Sore, w.level > 0.6f ? Voice::Moan : Voice::Whimper, f + 0.15f, 0.7f, fx); break;         // now it has words for it
            case 1: wail(a, Move::Pain, P_N::Moan, T(TEARFUL) > 0.55f ? Voice::Sob : Voice::Moan, f, 0.5f, fx); break;
            default: wail(a, Move::Pain, P_N::Sore, T(BRAVADO) > 0.6f ? Voice::Sigh : Voice::Whimper, 0.8f * f, 0.6f, fx);
        }
        w.step++, w.after = a.e.mind.why.pause(2.4f, 5.0f) * (1 + 0.45f * float(w.step));
        if (w.step == 2 && a.e.hands() && a.order.left <= 0.05f) act(a, a.e.mind.why.due(0.5f) ? Act::RubSpot : Act::HoldWound, shoulder(a), 0.8f, 2.2f);
    }
    // ---- fear has steps too
    w.dreadT -= dt;
    const bool near = menaced(a) && hand_.there && length(hand_.p - shoulder(a)) < 0.22f;
    const float f = sat(0.62f * m.show(FEAR) + 0.75f * m.show(PANIC) + (near ? 0.12f : 0.f)), rise = f - w.fear;
    w.fear += (f - w.fear) * std::min(1.f, 1.6f * dt);
    if (m.ordeal.tier() >= 3) return;
    const int want = f < 0.16f ? 0 : f < 0.38f ? 1 : f < 0.62f ? 2 : 3;
    const vec3 from = near ? hand_.p : a.foe >= 0 && find(a.foe) ? shoulder(*find(a.foe)) : shoulder(a) + a.g.r2 * 0.1f;
    if (want > w.stage && (w.dreadT <= 0 || rise > 0.25f)) {
        w.stage = rise > 0.3f ? want : w.stage + 1;                // overtaken by it, or creeping up
        w.peak = std::max(w.peak, w.stage), w.last = 0;
        switch (w.stage) {
            case 1: if (a.speaking <= 0) wail(a, Move::Dread, D_R::Uneasy, Voice::Mutter, 0.22f, 0.7f, fx); a.wear = Mien::Uneasy, a.wearT = 2.5f, a.regard = from, a.regardT = 1.4f, w.dreadT = a.e.mind.why.pause(2, 4); if (a.e.hands() && a.order.left <= 0.05f) act(a, fitting(a, {Act::HugSelf, Act::Clasp, Act::TugCollar, Act::RubArm, Act::Peer}), from, 0.8f, 2); break;
            case 2: wail(a, Move::Dread, D_R::Rising, Voice::Whimper, 0.42f + 0.2f * f, 0.75f, fx), a.wear = a.e.mind.why.due(0.5f) ? Mien::Dread : Mien::Nervous, a.wearT = 2.5f, w.dreadT = a.e.mind.why.pause(1.4f, 3); if (a.e.hands()) act(a, fitting(a, {Act::BiteFist, Act::WringHands, Act::PalmsOut, Act::DragCheeks, Act::PointTremble}), from, 1.2f, 1.8f), a.order.lean = {-0.14f, 0, 0}; break;
            default:
                if (0.55f * T(COWARD) + 0.45f * T(JUMPY) + 0.35f * a.e.mind.why.range(0, 1) - 0.3f * T(TEMPER) > 0.62f && !w.froze) {       // cannot move, cannot call out
                    w.froze = true, w.stage = 2, w.dreadT = a.e.mind.why.pause(1.0f, 2.2f), a.wear = Mien::Frozen, a.wearT = w.dreadT, hush(a, fx), wail(a, Move::Dread, D_R::Frozen, Voice::Gasp, 0.26f, 0.6f, fx), froze_++;
                    if (!a.held) a.will.drop(), a.think = w.dreadT;
                    if (a.e.hands()) act(a, a.e.mind.why.due(0.5f) ? Act::FrozenHands : Act::Rigid, from, 1.3f, w.dreadT);
                    break;
                }
                hush(a, fx), wail(a, Move::Dread, D_R::Break, Voice::Scream, 0.80f + 0.35f * f, 0.45f, fx), a.wear = a.e.mind.why.due(0.5f) ? Mien::Scream : Mien::Panic, a.wearT = 1.6f, w.dreadT = a.e.mind.why.pause(2.4f, 4.4f), broke_++;
                if (a.e.hands()) act(a, fitting(a, {Act::Flail, Act::ClawHead, Act::NapeCover, Act::PushAway, Act::Shield}), from, 1.5f, 1.4f);
                if (!a.held && spare(a) && T(BRAVADO) < 0.75f && (near || a.foe >= 0)) queue(a, D_FLEE, -1, -1, true, refuge(a, from), 0.03f);
        }
        return;
    }
    if (w.stage >= 3 && (w.last += dt) > 0 && w.dreadT <= 0 && a.speaking <= 0.05f) {              // it goes on: begs, sobs, or something gives way in its head
        w.dreadT = a.e.mind.why.pause(2.6f, 5.5f);
        if (w.last > 22 && m.emo[DESPAIR] > 0.4f && a.e.mind.why.due(0.5f)) wail(a, Move::Dread, D_R::Laugh, Voice::Laugh, 0.6f, 0.8f, fx), a.wear = Mien::Delirious, a.wearT = 3, a.order.lean = {-0.2f, 0, 0};
        else if (T(BRAVADO) > 0.7f && a.e.mind.why.due(0.5f)) wail(a, Move::Dread, D_R::Break, Voice::Angry, 0.8f, 0.3f, fx), a.wear = Mien::Roar, a.wearT = 1.5f;
        else wail(a, Move::Dread, D_R::Beg, a.held ? Voice::Beg : Voice::Plead, 0.50f + 0.35f * f, 0.65f, fx), a.wear = Mien::Begging, a.wearT = 2, a.e.hands() ? act(a, a.e.mind.why.due(0.5f) ? Act::Supplicate : Act::Clasp, from, 1.3f, 2) : void();
        return;
    }
    if (w.stage > want && w.fear < (w.stage == 3 ? 0.40f : w.stage == 2 ? 0.24f : 0.10f)) {
        w.stage = want;
    }
    if (w.peak >= 2 && w.stage < 2 && want < 2 && w.fear < 0.24f) {     // over, however quickly it went: now the knees give
        w.peak = 0, w.froze = false, w.dreadT = 3, ebbed_++;
        if (a.speaking <= 0) wail(a, Move::Dread, D_R::After, T(TEARFUL) > 0.5f ? Voice::Sob : Voice::Sigh, 0.32f, 0.75f, fx);
        a.wear = a.e.mind.why.due(0.5f) ? Mien::Winded : Mien::Shivering, a.wearT = 3, m.add(RELIEF, 0.15f);
        if (a.e.hands() && a.order.left <= 0.3f) act(a, fitting(a, {Act::HandsKnees, Act::HandOnChest, Act::WipeBrow, Act::HugSelf}), shoulder(a), 1.0f, 2.6f), a.order.lean = {0.22f, 0, 0};
    }
}
// The hands fly to the place, beat, claw, tear, reach for help: everybody has its own few ways, and it never stays with one.
void Stage::contort(Actor& a, float x) {
    Actor::Agony& w = a.agony;
    const Mind& m = a.e.mind;
    const bool wild = x > 0.55f || m.ordeal.rules(), down = a.lying, head = w.part == P_HEAD || w.part == P_FACE, arm = w.part == P_ARM_L || w.part == P_ARM_R, belly = w.part == P_BELLY || w.part == P_GUTS;
    struct K { Act a; float w; };
    const K k[] = {
        {Act::PressWound, wild ? 0.5f : 1.2f}, {Act::ClawWound, wild ? 1.3f : 0.5f}, {Act::ClutchStump, w.kind == P_N::Tear || arm ? 0.9f : 0.2f}, {Act::Thrash, wild ? 1.2f : 0.1f}, {Act::Convulse, wild ? 0.6f : 0.f},
        {Act::SlapFloor, wild && down ? 1.3f : 0.f}, {Act::PoundGround, down ? 0.7f : 0.1f}, {Act::ClawFloor, down ? 0.8f : 0.f}, {Act::TearHead, head ? 1.4f : wild ? 0.8f : 0.1f}, {Act::BeatHead, head ? 0.9f : wild ? 0.45f : 0.f},
        {Act::HeadInHands, head ? 0.9f : 0.05f}, {Act::ClaspOverhead, head ? 0.6f : 0.05f}, {Act::CoverEye, w.part == P_EYES ? 4.f : 0.f}, {Act::GripBelly, belly ? 1.6f : 0.1f}, {Act::WringSelf, belly || wild ? 0.8f : 0.3f},
        {Act::ShakeHand, arm ? 1.6f : 0.f}, {Act::BiteArm, wild ? 0.7f : 0.25f}, {Act::ArchFists, wild ? 0.9f : 0.2f}, {Act::Whirl, wild && !down ? 0.8f : 0.f}, {Act::ReachOut, wild ? 0.7f : 0.15f}, {Act::Flail, wild ? 0.6f : 0.f}, {Act::ClutchThroat, w.choke > -1 ? 1.5f : 0.f}};
    float sum = 0, v[std::size(k)];
    for (size_t i = 0; i < std::size(k); i++) {
        v[i] = k[i].w * (0.45f + 1.1f * seedFloat(a.e.seed * 53 + uint64_t(k[i].a)));
        for (Act q : w.acts) if (q == k[i].a) v[i] = 0;
        sum += v[i];
    }
    float pick = a.e.mind.why.range(0, 1) * sum;
    Act g = Act::PressWound;
    for (size_t i = 0; i < std::size(k); i++) if (v[i] > 0 && (pick -= v[i]) <= 0) { g = k[i].a; break; }
    w.acts[2] = w.acts[1], w.acts[1] = w.acts[0], w.acts[0] = g;
    const float secs = wild ? a.e.mind.why.range(0.45f, 1.15f) : a.e.mind.why.range(1.0f, 2.0f);
    w.thrash = secs;
    act(a, g, g == Act::ReachOut && hand_.there ? hand_.p : shoulder(a) + a.g.r2 * 0.05f, 1.5f + 0.4f * x, secs + 0.05f);
    // and the body goes with it
    const float s = w.part == P_ARM_L || w.part == P_LEFT ? -1.f : w.part == P_ARM_R || w.part == P_RIGHT ? 1.f : a.e.mind.why.due(0.5f) ? 1.f : -1.f;
    const float b = 0.30f + 0.75f * std::min(x, 1.1f);
    a.order.lean = g == Act::ArchFists || g == Act::Whirl ? vec3{-0.75f * b, a.e.mind.why.range(-0.3f, 0.3f), 0} : w.part == P_BACK ? vec3{-0.6f * b, 0, a.e.mind.why.range(-0.3f, 0.3f)} : vec3{a.e.mind.why.range(0.35f, 0.85f) * b, s * a.e.mind.why.range(0.1f, 0.6f) * b, a.e.mind.why.range(-0.9f, 0.9f) * b};
}
