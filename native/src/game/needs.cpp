// The state it lives in: dirt without an upper limit, hunger, stress, the dark. None of this is a mood; it is what moods grow out of.
#include "game/stage.h"

using namespace mind;
using namespace will;
using life::Squalor;
using phys::Body;
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }

// ------------------------------------------------------------------------------------------------- how dirty it is
// Everything is added up: stains on floor and walls, puddles, what hangs in the air, what sticks to its own skin, sick neighbours, flies,
// the dead. Whoever has no eyes left knows only what it smells, touches and carries on itself.
void Stage::squalor(Actor& a) {
    Squalor& q = a.squalor;
    q.of = {};
    const vec3 f = foot(a), nose = restToWorld(a, {0, 50, 8});
    const bool sees = a.e.sees() > 0;
    const float R = sees ? 0.20f : 0.035f;
    auto near = [&](vec3 p) { const float d = length(p - f); return d < R ? sq(1 - d / R) : 0.f; };
    // what lies on the floors it knows by heart, by area: a patch of 3 cm by 3 cm, soaked, counts 12 when it stands on it
    for (const Patch& k : fluids.patches) {
        const vec3 mid = k.point({0.5f, 0.5f});
        if (length(mid - f) > R + 0.5f * (k.w + k.h)) continue;
        const float cw = k.w / Patch::GX, ch = k.h / Patch::GY, cell = cw * ch / 0.0009f;
        for (int y = 0; y < Patch::GY; y++) for (int x = 0; x < Patch::GX; x++) {
            const float d = k.wet[y][x] + 0.8f * k.dried[y][x] + 0.45f * k.grime[y][x];
            if (d > 0.01f) q.of[Squalor::Stains] += 12 * d * cell * near(k.point({(float(x) + 0.5f) / Patch::GX, (float(y) + 0.5f) / Patch::GY}));
        }
    }
    // and on everything else, walls as well
    if (sees) for (const auto& [_, s] : fluids.spots) q.of[Squalor::Stains] += 12 * std::min(s.wet + 0.8f * s.dried + 0.45f * s.grime, 2.f) * near(s.p);
    q.of[Squalor::Stains] += 9 * age * (sees ? 1.f : 0.3f);
    for (const life::Wet& w : wets) q.of[Squalor::Water] += (16 * std::min(w.ml / 0.12f, 3.f) + 9 * std::min(w.trace / 0.12f, 3.f)) * near(w.p);
    for (const Whiff& w : whiffs_) q.of[Squalor::Air] += 38 * smellAt(w, nose);
    // its own skin and sleeve
    const Eraser& e = a.e;
    float gore = 0;
    for (const Limb& l : e.arm) gore += 0.5f * l.blood;
    q.of[Squalor::Body] = 26 * e.dirt + 14 * std::min(gore + 6 * e.bleeding(), 2.f) + 10 * e.sleeve.wet + 16 * e.mould + 20 * e.rot + 12 * a.sole;
    q.of[Squalor::Illness] = 22 * e.sick() + 18 * e.germs;
    for (auto& o : actors) {
        if (o.get() == &a || o->hidden) continue;
        const float d = length(boxOf(*o).c - f);
        if (!o->e.dead) { if (d < 0.25f) q.of[Squalor::Illness] += 20 * o->e.sick() * sq(1 - d / 0.25f) * (sees ? 1.f : 0.5f); continue; }
        // a corpse: nearness counts most, and every day it has been lying there
        const float reach = sees ? 0.45f : 0.12f + 0.05f * o->e.deadDays;
        if (d < reach) q.of[Squalor::Dead] += (42 + 26 * o->e.deadDays) * sq(1 - d / reach);
    }
    for (const Bit& b : bits) if (b.body >= 0) if (const float n = near(phys.bodies[size_t(b.body)].p); n > 0) q.of[Squalor::Dead] += 11 * n * (1 + 0.5f * b.days);
    for (const Fly& y : flies) if (y.state != Fly::Dead) if (const float d = length(y.p - f); d < 0.35f) q.of[Squalor::Flies] += 9 * sq(1 - d / 0.35f) * (y.ill ? 1.8f : 1.f);
    q.sum = 0;
    for (float x : q.of) q.sum += x;
}
void Stage::puddle(vec3 p, float ml, int from) {
    for (life::Wet& w : wets) if (len2(w.p - p) < sq(0.018f)) { w.p = lerp(w.p, p, ml / (w.ml + w.trace + ml + 1e-6f)), w.ml += ml; return; }
    if (wets.size() > 160) wets.erase(std::min_element(wets.begin(), wets.end(), [](const life::Wet& x, const life::Wet& y) { return x.ml + x.trace < y.ml + y.trace; }));
    wets.push_back({p, ml, 0, from});
}
void Stage::drying(float dt) {
    for (const auto& l : fluids.landed) if (l.owner == JUICE && l.kind == 1) puddle(l.p, 4.18879e6f * l.r * l.r * l.r, -1);
    for (size_t i = 0; i < wets.size();) {
        life::Wet& w = wets[i];
        // as large as a puddle is that may spread as it likes, and as fast as the air takes it away
        const nature::Flow& f = nature::of(nature::URINE);
        const float deep = std::min(nature::puddle(f, 0.9f), 0.45f * std::cbrt(w.ml * 1e-6f)), area = w.ml * 1e-6f / std::max(deep, 1e-4f), dry = std::min(w.ml, dt * rules::SLOW * nature::dries(20, 0.5f, 0.1f) * area * 1000);
        w.ml -= dry, w.trace += dry;
        if (w.ml + w.trace < 0.002f) wets.erase(wets.begin() + long(i)); else i++;
    }
}
// ------------------------------------------------------------------------------------------------- hunger, stress, the dark
// Whoever is very hungry has other things in its head than company.
float Stage::famished(const Actor& a) const { return a.e.mind.starved() * (1.1f - 0.4f * a.e.mind.trait[PATIENT]); }

// What it gets out of rubber that is not its own: it fills up, its blood comes back, and its own cells close over what is missing.
void Stage::regrow(Actor& a, float ml, Fx& fx) {
    Eraser& e = a.e;
    e.mind.eat(24 * ml);
    e.blood = std::min(1.f, e.blood + 0.45f * ml);
    float left = 1.5f * ml;
    for (int k = 0; k < 6 && left > 0; k++) {
        Nick* worst = nullptr;
        for (Nick& n : e.nick) if (n.r > 0 && n.healed < 1 && (!worst || n.r * (1 - n.healed) > worst->r * (1 - worst->healed))) worst = &n;
        if (!worst) break;
        const float need = 1 - worst->healed, get = std::min(need, left * 6 / (1 + worst->r));
        worst->healed += get, worst->bleed *= 1 - get, worst->fresh *= 1 - get, left -= get * (1 + worst->r) / 6;
        if (get < 1e-3f) break;
    }
    for (Hole& h : e.hole) if (left > 0 && h.healed < 1) h.healed = std::min(1.f, h.healed + 3 * left), h.bleed *= 0.6f, left -= 0.05f;
    e.organs.mend(sat(0.8f * ml), [&](vec3 p) { return e.holds(p); });
    e.measure(), refit(a), feasted_++;
    fx.play(Snd::Crunch, shoulder(a), 0.28f, 1.1f);
}
void Stage::needs(Actor& a, float dt, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    if (e.dead || a.hidden) return;
    if ((a.squalor.wait -= dt) <= 0) {
        a.squalor.wait = 0.6f + 0.05f * float(e.id % 7);
        squalor(a);
        const float was = m.squalor;
        m.squalor = a.squalor.sum;
        // it was tidy here a moment ago: worth a remark
        if (m.squalor > 45 && was < 45 && !a.held && a.speaking <= 0) talk(a, Topic::Filthy, 0.35f, fx);
        // stains in the lungs, on the hands, in the wounds
        if (m.squalor > 60) e.germs = std::min(e.germs + 0.6f * std::log1p(m.squalor / 60) * e.exposed() * 0.0016f, 1.4f);
    }
    m.blind = e.sees() == 0;
    // ---- the stomach speaks up
    if (m.hunger > 7 && a.speaking <= 0 && m.why.builds(dt * 0.012f * famished(a))) fx.play(Snd::Growl, shoulder(a), 0.12f, m.why.range(1.4f, 1.9f)), talk(a, Topic::Hungry, 0.3f, fx), betrays(a, says::State::Hungry);
    // ---- no light any more
    if (m.blind) {
        a.gropeT = std::max(0.f, a.gropeT - dt);
        Body& b = phys.bodies[size_t(a.body)];
        const float v = flat(b.v);
        const bool goes = !a.held && !a.air && !a.lying && a.guide.kind == Guide::None && v > 0.004f;
        if (goes) {
            a.trip += dt * (0.10f + 5 * v) * (1.2f - 0.5f * m.trait[AGILE]);
            if (a.order.left <= 0.1f && e.hands()) act(a, Act::Reach, shoulder(a) + body::dirWorld(a.g, normalize(vec3{0.25f * std::sin(time * 2.1f), -0.1f, 1})) * 0.05f, 0.8f, 0.7f);      // feels its way
            if (a.trip > 1) {
                a.trip = m.why.range(-0.6f, 0.2f), falls_++;
                b.wake(), b.w += cross(vec3{0, 1, 0}, body::dirWorld(a.g, normalize(vec3{0.5f * m.why.normal(), 0, 1}))) * 7.f, b.v += body::dirWorld(a.g, {0, 0, 1}) * 0.10f;
                stopGait(a), a.will.interrupt(), a.think = m.why.pause(1.5f, 4.f), m.stress += 1.2f;
                cry(a, Voice::Yelp, 0.4f, fx);
            }
        }
        if (a.speaking <= 0 && m.why.builds(dt * 0.016f * (1 + m.strain()))) talk(a, Topic::Blind, 0.35f, fx);
    }
    // ---- so much of it that it has to come out: screams at nobody, pulls at itself, cannot sit still
    const float s = m.strain();
    if (s > 1.2f && !a.held && a.order.left <= 0.05f && a.speaking <= 0 && !a.will.busy && m.why.builds(dt * 0.020f * (s - 1.0f))) {
        const float rage = m.trait[TEMPER] + 0.5f * m.trait[DOMINANT], tears = m.trait[TEARFUL] + 0.4f * m.trait[COWARD];
        outbursts_++;
        if (rage > tears) act(a, m.why.turn(2) ? Act::ShakeFist : Act::PoundGround, foot(a) + body::dirWorld(a.g, {0, 0, 0.1f}), 1.4f, 1.8f), a.wear = Mien::Furious, a.wearT = 2.2f, m.add(ANGER, 0.3f), cry(a, Voice::Angry, 0.5f, fx);
        else act(a, Act::HeadInHands, shoulder(a), 1.2f, 2.4f), a.wear = Mien::Weeping, a.wearT = 2.6f, m.add(SADNESS, 0.3f), m.phys[TEARS] = sat(m.phys[TEARS] + 0.3f), cry(a, Voice::Sob, 0.45f, fx);
        talk(a, Topic::Stressed, 0.4f, fx), m.ease(2.0f);                                  // it helps, a little
    }
    // ---- wind is let go outside one's own four walls
    if (a.turf.on && a.gas > 0.86f * a.gasMax && a.windT <= 0 && owns(a, foot(a)) && spare(a) && !a.will.busy && m.phys[AWAKE] > 0.3f) queue(a, D_STROLL, -1, -1, true, abroadFrom(a, foot(a)), 0.02f), a.gas = std::min(a.gas, 0.93f * a.gasMax);
}
// Somewhere near that belongs neither to it nor, if possible, to a friend.
vec3 Stage::abroadFrom(const Actor& a, vec3 from) const {
    vec3 best = refuge(a, from);
    float top = -1e9f;
    for (int k = 0; k < 14; k++) {
        const float t = 0.4488f * float(k) + a.e.mind.why.range(0, 0.4f), r = 0.07f + 0.05f * float(k % 3);
        const vec3 p = onFloor(foot(a) + vec3{std::cos(t), 0, std::sin(t)} * r, foot(a));
        const float w = way(foot(a), p);
        if (w > 0.6f || owns(a, p, 0.06f)) continue;
        float s = -w;
        for (auto& o : actors) if (o.get() != &a && !o->e.dead) {
            if (o->turf.on && owns(*o, p)) s += bond(a, o->e.id) > 0.2f ? -1.f : dislikes(a, *o) ? 0.25f : -0.35f;
            if (flat(foot(*o) - p) < 0.06f) s -= 0.4f;
        }
        for (const life::Wet& u : wets) if (u.from == a.e.id && len2(u.p - p) < sq(0.05f)) s += 0.12f;          // where it always goes
        if (s > top) top = s, best = p;
    }
    return best;
}
bool Stage::dislikes(const Actor& a, const Actor& o) const { const Relation* r = a.e.mind.knows(o.e.id); return r && r->like < -0.3f; }
// What somebody without eyes can know of: what it touches, and whoever makes a noise.
bool Stage::sensed(const Actor& a, vec3 p, int who) const {
    if (a.e.sees()) return true;
    if (length(p - foot(a)) < 0.055f) return true;
    if (who < 0 || !a.e.hears()) return false;
    const Actor* o = find(who);
    return o && length(shoulder(*o) - shoulder(a)) < 0.5f && (o->speaking > 0 || flat(phys.bodies[size_t(o->body)].v) > 0.02f);
}
void Stage::needsNight() {
    for (life::Wet& w : wets) w.trace = 0.75f * (w.trace + w.ml), w.ml = 0;
    std::erase_if(wets, [](const life::Wet& w) { return w.trace < 0.004f; });
    for (auto& a : actors) if (!a->e.dead) squalor(*a), a->e.mind.squalor = a->squalor.sum, a->squalor.wait = 0;
}
