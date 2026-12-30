// What it dies of. Nothing here kills by itself alone if it is small, and hardly anything kills quite alone: every harm is a
// share of the way to the end, and the shares add up (as a norm, so that the worst one counts most).
#include "sim/eraser.h"

using namespace mind;

// A blow goes on inside: a shaken head, a bleeding belly, and the rest that shows only hours later.
void Eraser::shock(vec3 at, float force, bool own) {
    if (force <= 0.12f) return;
    const float f = force * (1.25f - 0.5f * tough) * (old() ? 1.3f : 1.f), k = f * f;
    if (at.y > 42) toll.daze = std::min(toll.daze + 0.17f * k, 1.4f), toll.brain = std::min(toll.brain + (0.022f + 0.05f * toll.daze) * k, 1.4f);      // a second blow to a shaken head does far more
    else toll.daze = std::min(toll.daze + 0.03f * k, 1.4f);
    toll.late = std::min(toll.late + 0.050f * k, 1.5f);
    toll.vigor = std::max(0.f, toll.vigor - 0.02f * k);
    if (own) toll.folly = std::min(toll.folly + 0.25f * k, 1.f);
}
void Eraser::toil(float dt, float stress, float effort) {
    Toll& t = toll;
    t.daze = std::max(0.f, t.daze - dt / 210);
    // what has been done inside comes to light over some minutes, and only rest lets it pass
    const float come = std::min(t.late, dt * (0.0006f + t.late / 260));
    t.late -= come, t.worn = std::min(t.worn + come, 1.5f);
    // dread beyond bearing, minute after minute
    const float s = std::max(stress - 0.55f, 0.f) / 0.45f;
    t.strain = clampf(t.strain + dt * (s * s * (1.4f - 0.8f * mind.trait[RESILIENT]) / 2600 - (stress < 0.35f ? 1.f / 5200 : 0.f)), 0, 1.4f);
    // the healthy get tired and no worse; the sick and the wounded have nothing to fall back on
    const float weak = std::max({sick(), 1.2f * (1 - blood), t.worn, 1.5f * damage(), 0.8f * t.strain});
    const float floor_ = 1 - smooth(0.25f, 0.95f, weak);
    const float to = clampf(1 - 0.75f * weak * effort - 0.35f * weak, floor_ * 0.35f, 1);
    t.vigor = clampf(t.vigor + dt * (to < t.vigor ? -(0.3f + effort) * weak / 170 : 1.f / 240), 0, 1);
    t.folly = std::max(0.f, t.folly - dt / 3600);
}
void Eraser::toilNight(float calm, bool nursed) {
    Toll& t = toll;
    t.worn = std::min(t.worn + 0.6f * t.late, 1.5f), t.late *= 0.4f;
    t.worn = std::max(0.f, t.worn - (0.10f + 0.10f * fedDays + (nursed ? 0.08f : 0.f)) * (old() ? 0.5f : 1.f));
    t.daze *= 0.25f, t.brain = std::max(0.f, t.brain - 0.012f), t.folly *= 0.5f;
    t.strain = clampf(t.strain + 0.06f * (0.45f - calm) - 0.05f * calm, 0, 1.4f);
    t.vigor = std::min(1.f, t.vigor + 0.5f * (1 - 0.8f * sick()));
    // an infection that nobody looks after gets worse every day, and in the end it is everywhere
    const float inf = std::max(sick() > 0.35f ? sick() : 0.f, germs > 0.5f ? germs : 0.f);
    t.untended = inf > 0 ? (nursed || sealed > 0 ? std::max(0.f, t.untended - 1) : t.untended + inf) : std::max(0.f, t.untended - 1.5f);
}
float Eraser::doom(uint16_t* why, float bloodThen) const {
    const Toll& t = toll;
    const float b = bloodThen >= 0 ? bloodThen : blood;
    const struct { Cause c; float x; } share[] = {
        {C_BLOOD, (1 - b) / (1 - rules::BLOOD_FATAL)},
        {C_LOSS, damage() / (fatalLoss + 0.12f)},
        {C_AGE, age >= life ? 1.f : 0.45f * smooth(healthy * 0.9f, life, age)},
        {C_SPENT, t.vigor < 0.6f ? 1 - t.vigor : 0.f},
        {C_GRIEF, t.strain},
        {C_DAZE, t.daze / 1.1f},
        {C_BRAIN, t.brain},
        {C_SEPSIS, std::max({0.72f * germs, 0.75f * virus, 0.55f * ill * smooth(0, 1, germs), 0.92f * health.peril()}) * (0.8f + 0.09f * t.untended)},
        {C_WORN, t.worn},
        {C_POISON, 0.92f * organs.poison},
        {Cause(organs.why ? organs.why : uint16_t(C_HEART)), organs.gone},
    };
    float sum = 0, top = 0;
    for (auto& s : share) if (s.x > 0) sum += std::pow(s.x, 2.6f), top = std::max(top, s.x);
    if (why) {
        *why = 0;
        for (auto& s : share) if (s.x > 0.42f && s.x > 0.5f * top) *why |= s.c;
        if (t.folly > 0.35f) *why |= C_FOLLY;
    }
    return std::pow(sum, 1 / 2.6f);
}
