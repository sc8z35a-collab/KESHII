// What the hands do can be heard, and every floor answers a step in its own way.
#include "game/stage.h"

using namespace mind;

// What is it standing on?
Snd Stage::floorSnd(vec3 p) const {
    float top = -1e9f;
    phys::Material mat = phys::M_CONCRETE;
    phys.near(p + vec3{0, -0.01f, 0}, 0.03f, [&](int i) {
        const phys::Static& s = phys.statics[size_t(i)];
        if (!s.on) return;
        const vec3 q = p + vec3{0, 0.004f, 0} - s.c, l{dot(q, s.r.c[0]), dot(q, s.r.c[1]), dot(q, s.r.c[2])};
        if (s.disc ? l.x * l.x + l.z * l.z > sq(s.h.x) : std::fabs(l.x) > s.h.x || std::fabs(l.z) > s.h.z) return;
        const float y = p.y + 0.004f - (l.y - s.h.y);
        if (y < p.y + 0.012f && y > top) top = y, mat = s.mat;
    });
    switch (mat) {
        case phys::M_METAL: return Snd::StepMetal;
        case phys::M_CARD: case phys::M_WOOD: return Snd::StepCard;
        case phys::M_PLASTIC: return Snd::StepGlass;
        default: return Snd::Tap;
    }
}
void Stage::step(vec3 p, float gain, float pitch, Fx& fx) {
    const Snd k = floorSnd(p);
    fx.play(k, p, gain * (k == Snd::StepMetal ? 0.75f : 1.f), k == Snd::Tap ? pitch : pitch * 0.72f);
    // whoever walks through a puddle is heard to
    vec2 uv;
    for (const Patch& s : fluids.patches) if (s.n.y > 0.7f && s.at(p, 0.010f, uv) && s.wetAt(uv) > 0.25f) { fx.play(Snd::Lick, p, gain * 0.9f, pitch * 0.8f); break; }
}

namespace {
// How often a gesture touches something, and in what part of its course. rate 0: once, `at` seconds after it began.
struct Beat { Act act; Snd snd; float rate, at, gain, pitch; };
constexpr Beat BEATS[] = {
    {Act::Clap, Snd::HandClap, 3.024f, 0, 0.13f, 1.5f}, {Act::SlowClap, Snd::HandClap, 0.95f, 0.72f, 0.16f, 1.25f}, {Act::ChestThump, Snd::ChestThump, 1.5f, 0.16f, 0.17f, 1.5f},
    {Act::PoundGround, Snd::StepCard, 1.7f, 0.74f, 0.20f, 0.8f}, {Act::DrumFingers, Snd::Drum, 6.37f, 0, 0.05f, 1.7f}, {Act::Pat, Snd::Pat, 1.655f, 0, 0.12f, 1.45f},
    {Act::Scratch, Snd::Scratch, 1.9f, 0, 0.08f, 1.5f}, {Act::RubArm, Snd::Rub, 1.4f, 0.1f, 0.045f, 1.5f}, {Act::RubHands, Snd::Rub, 2.7f, 0, 0.05f, 1.8f},
    {Act::RubSpot, Snd::Rub, 1.6f, 0, 0.05f, 1.5f}, {Act::StrokeHead, Snd::Rub, 0.73f, 0, 0.06f, 1.2f}, {Act::Dust, Snd::Pat, 2.4f, 0.4f, 0.09f, 1.8f},
    {Act::HighFive, Snd::HandClap, 0, 0.30f, 0.26f, 1.3f}, {Act::Wrap, Snd::Cloth, 1.02f, 0, 0.10f, 1.5f}, {Act::KnockUp, Snd::Knock, 1.72f, 0.5f, 0.09f, 1.7f},
    {Act::CrackFists, Snd::Snap, 0.9f, 0.14f, 0.10f, 0.7f}, {Act::Dance, Snd::Pat, 1.97f, 0, 0.09f, 1.1f}, {Act::Hug, Snd::Hug, 0, 0.35f, 0.22f, 1.35f},
    {Act::Cling, Snd::Hug, 0, 0.30f, 0.12f, 1.6f}, {Act::Eat, Snd::Munch, 1.7f, 0.3f, 0.12f, 1.5f}, {Act::Push, Snd::Whoosh, 0, 0.08f, 0.12f, 1.5f},
    {Act::Flail, Snd::Whoosh, 2.6f, 0, 0.08f, 1.7f}, {Act::Swat, Snd::Whoosh, 2.2f, 0.2f, 0.12f, 1.6f}, {Act::ShooAway, Snd::Whoosh, 1.35f, 0, 0.05f, 1.9f},
    {Act::Facepalm, Snd::HandClap, 0, 0.24f, 0.14f, 1.1f}, {Act::Stretch, Snd::Creak, 0, 0.45f, 0.07f, 1.5f}, {Act::Aim, Snd::GunCock, 0, 0.25f, 0.26f, 1.4f},
    {Act::Reload, Snd::GunCock, 0.7f, 0.5f, 0.24f, 1.5f}, {Act::Blow, Snd::Whoosh, 0, 0.10f, 0.14f, 1.4f}, {Act::Punch, Snd::Whoosh, 2, 0.1f, 0.12f, 1.5f},
    {Act::WipeTears, Snd::Sniff, 0.55f, 0.2f, 0.09f, 1.3f}, {Act::SmearEyes, Snd::Sniff, 0.6f, 0.2f, 0.09f, 1.35f}, {Act::FaceBuried, Snd::Sniff, 0.33f, 0.4f, 0.07f, 1.2f},
    {Act::ClawFloor, Snd::Scratch, 1.4f, 0, 0.12f, 1.1f}, {Act::ClawHead, Snd::Scratch, 1.2f, 0, 0.06f, 1.6f}, {Act::Haul, Snd::Creak, 0.7f, 0.3f, 0.10f, 1.3f},
    {Act::HugSelf, Snd::Shiver, 0, 0.5f, 0.06f, 1.4f}, {Act::TugCollar, Snd::Cloth, 0, 0.2f, 0.09f, 1.9f}, {Act::HoldSleeve, Snd::Cloth, 0, 0.12f, 0.07f, 2.0f},
    {Act::Shield, Snd::Guard, 0, 0.10f, 0.07f, 1.7f}, {Act::Brace, Snd::Guard, 0, 0.10f, 0.05f, 1.5f}, {Act::LickHand, Snd::Lick, 1.1f, 0.2f, 0.10f, 1.4f},
    {Act::BiteFingers, Snd::Munch, 0.9f, 0.4f, 0.04f, 2.0f}, {Act::NibbleNails, Snd::Munch, 1.6f, 0.1f, 0.04f, 2.2f}, {Act::Knead, Snd::Squish, 0.9f, 0, 0.05f, 1.7f},
    {Act::Scribble, Snd::Scratch, 1.3f, 0, 0.04f, 2.1f}, {Act::ElbowOut, Snd::Guard, 0, 0.18f, 0.10f, 1.5f}, {Act::Grovel, Snd::BodyFall, 0, 0.35f, 0.08f, 1.7f},
    {Act::PinDown, Snd::Grab, 0, 0.12f, 0.16f, 1.4f}, {Act::Grip, Snd::Grab, 0, 0.12f, 0.18f, 1.3f}, {Act::Clutch, Snd::Grab, 0, 0.12f, 0.08f, 1.7f},
    {Act::Reach, Snd::Cloth, 0, 0.10f, 0.03f, 2.1f}, {Act::Clasp, Snd::Pat, 0, 0.15f, 0.07f, 1.7f}, {Act::Tend, Snd::Cloth, 0.8f, 0.2f, 0.08f, 1.6f},
    {Act::Thrash, Snd::Slap, 2.4f, 0.2f, 0.10f, 1.3f}, {Act::SlapFloor, Snd::Slap, 3.6f, 0.45f, 0.13f, 1.2f}, {Act::ClawWound, Snd::Scratch, 2.7f, 0, 0.09f, 1.6f},
    {Act::BeatHead, Snd::ChestThump, 3.1f, 0.5f, 0.12f, 1.5f}, {Act::Whirl, Snd::Whoosh, 2.1f, 0, 0.09f, 1.8f}, {Act::BawlRub, Snd::Sniff, 0.7f, 0.2f, 0.11f, 1.25f}, {Act::BawlSky, Snd::Sniff, 0.45f, 0.5f, 0.12f, 1.15f},
    {Act::LiftLid, Snd::Paper, 0, 0.2f, 0.06f, 1.8f}, {Act::HoldHand, Snd::Pat, 0, 0.2f, 0.05f, 1.4f}, {Act::HoldSides, Snd::Pat, 2.4f, 0.2f, 0.05f, 1.3f},
};
}

void Stage::noises(Actor& a, float dt, Fx& fx) {
    if (a.e.dead || a.hidden) return;
    const Mind& m = a.e.mind;
    const vec3 at = shoulder(a);
    const Act k = a.a.act[1];
    const float t = a.a.actT[1], phase = t + 0.4f * float(a.e.id % 7);
    if (k != a.beatOf) a.beatOf = k, a.beat[0] = t, a.beat[1] = phase;
    else {
        for (const Beat& b : BEATS) {
            if (b.act != k) continue;
            const bool hit = b.rate <= 0 ? a.beat[0] < b.at && t >= b.at : std::floor(phase * b.rate - b.at) > std::floor(a.beat[1] * b.rate - b.at);
            if (hit) fx.play(b.snd, at, b.gain * (a.e.id == focus ? 1.25f : 0.8f), b.pitch * rng.range(0.94f, 1.06f));
        }
        a.beat[0] = t, a.beat[1] = phase;
    }
    // an empty stomach, a nose that runs, teeth that chatter
    if (m.need[N_FOOD] > 0.72f && a.e.mind.why.builds(dt / 16)) fx.play(Snd::Growl, at, 0.13f, rng.range(1.4f, 1.8f)), betrays(a, says::State::Hungry, 0.16f);
    if (m.phys[TEARS] > 0.5f && a.e.mind.why.builds(dt / 5)) fx.play(Snd::Sniff, at, 0.08f, rng.range(1.2f, 1.5f));
    if ((a.a.mien == Mien::Shivering || m.phys[WARMTH] < 0.2f) && a.e.mind.why.builds(dt / 2.2f)) fx.play(Snd::Shiver, at, 0.07f, rng.range(1.3f, 1.6f));
}
