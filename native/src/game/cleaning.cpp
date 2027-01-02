// Blood on the ground, on walls and on machines, and how it goes away again (REQUIREMENTS 522 to 526): a damp cloth, a mop, and a bottle
// that sprays water. It works alike in the works, in the pit and at home, costs nothing, and one sees how much there still is, and where.
#include "game/game.h"
#include "game/icons.h"
#include "game/rules.h"

using namespace mind;
static vec4 fade(vec4 c, float a) { return {c.x, c.y, c.z, c.w * a}; }

bool Game::cleaning() const { return tool == T_CLOTH || tool == T_MOP || tool == T_SPRAY; }

// ------------------------------------------------------------------------------------------------- the spray bottle
// Drops of real water: they fly, fall, strike, loosen what lies there and run down with it.
void Game::sprays(float dt, Fx& fx) {
    const bool out = tool == T_SPRAY && !held.kind && !paused;
    sprayShow_ = approach(sprayShow_, out ? 1.f : 0.f, 9, dt);
    if (sprayShow_ < 0.01f) return;
    vec3 o, d;
    ray(aim_, o, d);
    Stage& s = stage();
    // what it is pointed at
    const Stage::Pick a = s.pick(o, d, 0.002f, [this](vec3 q) { return !atHome() || home.storeyOf(q) < 0 || !home.cageAt(q).cloth; });
    vec3 at, n;
    int solid = -1;
    float far = 1.6f;
    if (wipes(o, d, at, n, solid)) far = length(at - o);
    if (a.kind && a.t < far) far = a.t;
    // it is held between his eye and that, and the nearer he bends the closer he holds it
    sprayZ_ = approach(sprayZ_, clampf(0.62f * far, 0.05f, 0.32f), 14, dt);
    const float z = sprayZ_, k = 1.45f * cam.tanX / aspect() * z / 0.32f, wide = cam.tanX * z, tall = wide / aspect();
    const vec3 p = cam.pos + cam.fwd * z + cam.right * (wide * (0.50f + 0.12f * (aim_.x / aspect() - 0.5f))) - cam.up * (tall * (0.62f + 1.3f * (1 - sprayShow_)) + 0.002f * k * std::sin(phaseT_ * 1.1f));
    const vec3 to = o + d * far, f = normalize(to - p), r = normalize(cross(f, vec3{0, 1, 0} + cam.up * 0.2f));
    const quat q = fromMat({{r, cross(r, f), -f}});
    sprayQ_ = sprayShow_ < 0.05f ? q : slerp(sprayQ_, q, 1 - std::exp(-20 * dt)), sprayP_ = p;
    squirt_ = approach(squirt_, out && toolOn_ ? 1.f : 0.f, 24, dt);
    if (!out || !toolOn_) { sprayOwed_ = 0; return; }
    toolAt_ = to, toolN_ = n;
    // the glass has to be open for it, as for a hand
    if (s.site == HOME && solid >= 0 && home.storeyOf(to) >= 0) {
        const int which = home.houseOf(to) == 1;
        if (Cage& c = home.cages[which]; !c.door && !c.window) here_ = which, home.openWindow(true, fx, which), autoRoof_ = 0.9f;
        else if (autoRoof_ > 0) autoRoof_ = 0.9f;
    }
    const vec3 mouth = p + f * (0.020f * k);
    constexpr float SPEED = 5.2f;
    const float t = length(to - mouth) / SPEED;
    const vec3 v = (to - mouth) / std::max(t, 0.01f) + vec3{0, 0.5f * 9.81f * t, 0};
    for (sprayOwed_ += rules::SPRAY_DROPS * dt; sprayOwed_ >= 1; sprayOwed_--) {
        const vec3 w = rng.dir();
        s.fluids.emit(mouth, v + w * (SPEED * 0.030f * std::sqrt(rng.f())), rng.range(0.0008f, 0.0015f), 1, Fluids::JET);
    }
    wipeT_ = 0.1f;
    if ((hissT_ -= dt) <= 0) hissT_ = 0.16f, fx.play(Snd::Spurt, mouth, 0.10f, rng.range(1.7f, 2.0f)), fx.play(Snd::Pour, to, 0.10f, rng.range(1.3f, 1.6f));
    if (a.kind == 1 && a.t <= far + 1e-4f) wipePatch_ = -1;
    // whoever lives there sees that somebody cares for the place
    if (s.fluids.scoured_ > 0.05f) {
        const float off = s.fluids.scoured_;
        s.fluids.scoured_ = 0;
        if (why.due(0.10f)) s.tell(S_CLEANED_PLACE, to, 0.6f, sat(0.25f + off));
        s.cleanse(to, 0.03f, 0.25f);
    }
}
// One drop of it on one of them. Cool water; it washes, it pushes a little, and whoever does not trust the hand takes fright.
void Stage::doused(Actor& a, const Fluids::Landing& l, Fx& fx) {
    Eraser& e = a.e;
    Mind& m = e.mind;
    const float g = 4.18879f * l.r * l.r * l.r * 1000;               // kg
    if (a.body >= 0 && !a.held) phys.bodies[size_t(a.body)].impulse(normalize(l.p - watcher) * (g * 4.5f), l.p);
    const bool foul = e.dirt + e.mould + e.rot > 0.12f || e.sleeve.dirt > 0.2f;
    e.dirt = std::max(0.f, e.dirt - 0.0035f), e.mould = std::max(e.mould < 0.35f ? 0.f : 0.30f, e.mould - 0.0006f), e.health.wash(0.010f);
    for (float& x : e.sleeve.germs) x *= 0.995f;
    if (!e.naked()) e.sleeve.wet = sat(e.sleeve.wet + g / 0.0011f);       // the cardboard drinks it
    if (e.dead) return;
    m.phys[WARMTH] = std::max(0.f, m.phys[WARMTH] - 0.0012f);
    a.dousedT -= 1;
    if (a.dousedT > 0) return;
    a.dousedT = 45;                                                  // drops until it says something again
    if (foul || m.trust > 0.55f) feel(a, S_WIPED, 0.5f, -1, l.p), tended(a, Care::Wipe, 0.4f, fx);
    else m.add(FEAR, 0.10f * (1 - m.trust)), m.stress += 0.5f, cry(a, Voice::Gasp, 0.4f, fx);
    if (e.hands() && a.order.left <= 0.2f) act(a, m.phys[WARMTH] < 0.3f ? Act::HugSelf : foul ? Act::Scratch : Act::WipeTears, restToWorld(a, {0, 50, 9}), 1.2f, 1.2f);
}

// --------------------------------------------------------------------------------- on what lies about: a part, a crate, a tool
bool Game::wipesThing(vec3 o, vec3 d, float best, float dt) {
    Stage& s = stage();
    int which = -1;
    vec3 n;
    for (size_t i = 0; i < s.phys.bodies.size(); i++) {
        const phys::Body& b = s.phys.bodies[i];
        if (!b.on || b.hollow) continue;
        vec3 m;
        if (const float t = phys::rayBox(o, d, {b.p, toMat(b.q), b.h}, &m); t > 0 && t < best) best = t, which = int(i), n = m;
    }
    if (which < 0) return false;
    bool soiled = false;
    for (const Fluids::Streak& q : s.fluids.streaks) soiled |= q.body == which;
    if (!soiled) return false;
    toolAt_ = o + d * best, toolN_ = n, wipePatch_ = -1;
    const float off = s.fluids.rinse(which, toolAt_, 0.022f, sat(5 * dt));
    clothBlood_ += off * 0.1f, wipeT_ = 0.15f;
    return true;
}

// ----------------------------------------------------------------------------------------------------- how much is left, and where
void Game::stainsLeft(float dt, Fx& fx) {
    const bool on = cleaning() && !paused && (phase == Phase::Work || phase == Phase::Home);
    gaugeShow_ = approach(gaugeShow_, on ? 1.f : 0.f, 8, dt);
    if (!on) { bloodT_ = 0, bloodWas_ = 0; return; }
    spotless_ = std::max(0.f, spotless_ - dt);
    if ((bloodT_ -= dt) > 0) return;
    bloodT_ = 0.25f;
    const Fluids& f = stage().fluids;
    bloodCm_ = f.bloodArea(), f.bloodSpots(bloodAt_);
    if (bloodAt_.empty()) bloodCm_ = 0;
    if (bloodCm_ > bloodWas_) bloodWas_ = bloodCm_;
    if (bloodCm_ < 0.5f && bloodWas_ > 3) spotless_ = 2.5f, bloodWas_ = 0, fx.haptic(0.3f), fx.play(Snd::Accept, ear, 0.3f, 1.3f);
    if (bloodAt_.size() > 24) bloodAt_.resize(24);
}
void Game::stainMarks(SceneView& v, float up) {
    const float k = up * gaugeShow_;
    if (k < 0.02f) return;
    const float cx = 640, cy = 70;
    // a drop, and how many square centimetres there still are; round it how far he has come
    if (bloodCm_ < 0.5f) { icon(v, Icon::Drop, cx, cy, 44, fade({0.55f, 0.55f, 0.55f, 0.6f}, k)), icon(v, Icon::Check, cx + 20, cy + 16, 34 + 14 * sat(spotless_), fade({0.35f, 0.85f, 0.40f, 1}, k)); return; }
    icon(v, Icon::Drop, cx, cy, 44, fade({0.86f, 0.10f, 0.08f, 1}, k));
    quad(v, 2, cx - 40, cy - 40, 80, 80, fade({0.86f, 0.10f, 0.08f, 1}, k), {sat(bloodCm_ / std::max(bloodWas_, 1.f)), 7, 0, 0});
    number(v, long(std::ceil(bloodCm_)), cx + 52, cy - 17, 34, fade({0.95f, 0.94f, 0.90f, 1}, k), 0);
    // rings where it is; if none of it is in the picture, an arrow to the nearest
    int seen = 0;
    const float beat = 0.5f + 0.5f * std::sin(phaseT_ * 4);
    const std::pair<vec3, float>* next = nullptr;
    for (const auto& s : bloodAt_) {
        const vec3 w = s.first;
        if (!next || length(w - cam.pos) < length(next->first - cam.pos)) next = &s;
        vec2 q;
        if (seen >= 8 || length(w - cam.pos) > 4 || !project(w, q) || q.x < 0.03f || q.x > aspect() - 0.03f || q.y < 0.03f || q.y > 0.97f) continue;
        const float r = clampf(0.030f / std::max(length(w - cam.pos), 0.05f) * 1080 * 0.5f, 26, 90) + 5 * beat;
        quad(v, 2, q.x * 1080 - r, q.y * 1080 - r, 2 * r, 2 * r, fade({1.f, 0.62f, 0.18f, 0.55f + 0.35f * beat}, k), {1, 4, 0, 0}), seen++;
    }
    if (!seen && next) {
        const vec3 e = next->first - cam.pos;
        const float x = dot(e, cam.right), y = dot(e, cam.up), a = std::atan2(-y, x);
        const vec2 c{aspect() * 540 + std::cos(a) * 380 * (aspect() > 1.6f ? 1.2f : 1.f), 540 + std::sin(a) * 330};
        icon(v, Icon::Drop, c.x, c.y, 40, fade({0.86f, 0.10f, 0.08f, 1}, k * (0.6f + 0.4f * beat)));
        icon(v, Icon::Right, c.x + std::cos(a) * 48, c.y + std::sin(a) * 48, 40, fade({1.f, 0.62f, 0.18f, 1}, k * (0.6f + 0.4f * beat)), a);
    }
}
void Game::drawSpray(SceneView& v) {
    if (sprayShow_ < 0.02f) return;
    const float k = 1.45f * cam.tanX / aspect() * sprayZ_ / 0.32f;
    const mat3 R = toMat(sprayQ_);
    const vec3 f = -R.c[2], u = R.c[1];
    auto part = [&](int mesh, vec3 at, quat q, vec3 size, vec4 tint) { prop(v, mesh, trs(sprayP_ + R * (at * k), sprayQ_ * q, size * k)).tint = tint; };
    const quat along = axisAngle({1, 0, 0}, -PI / 2);
    part(M_ROD, {0, -0.070f, 0.010f}, {}, {0.0165f, 0.052f, 0.0165f}, {0.34f, 0.62f, 0.80f, 0});                    // the bottle, with water in it
    part(M_ROD, {0, -0.018f, 0.010f}, {}, {0.0070f, 0.010f, 0.0070f}, {0.86f, 0.86f, 0.84f, 0});
    part(M_SLAB, {0, 0.0f, 0.004f}, {}, {0.0070f, 0.0085f, 0.0190f}, {0.86f, 0.86f, 0.84f, 0});
    part(M_ROD, {0, 0.002f, -0.014f}, along, {0.0038f, 0.0065f, 0.0038f}, {0.80f, 0.12f, 0.08f, 0});                // the nozzle
    part(M_SLAB, {0, -0.018f, -0.008f + 0.004f * squirt_}, axisAngle({1, 0, 0}, 0.30f + 0.35f * squirt_), {0.0030f, 0.0120f, 0.0022f}, {0.80f, 0.12f, 0.08f, 0});     // the trigger
    (void)f, (void)u;
}
// What they have done to him and his works: the belt that stands still, the hand they have been at, and where it is going on.
void Game::drawWar(SceneView& v, float up) {
    const float beat = 0.5f + 0.5f * std::sin(phaseT_ * 6);
    float x = 640 + 250;
    if (jam_ > 0 && phase == Phase::Work) {
        icon(v, Icon::Turn, x, 70, 44, fade({0.98f, 0.62f, 0.16f, 1}, up * (0.6f + 0.4f * beat)));
        quad(v, 2, x - 40, 30, 80, 80, fade({0.98f, 0.62f, 0.16f, 1}, up), {sat(jam_ / 75), 7, 0, 0});
        number(v, long(std::ceil(jam_)), x + 52, 53, 34, fade({0.95f, 0.94f, 0.90f, 1}, up), 0), x += 190;
        vec2 q;
        if (site_ == FACTORY && project(factory.storm.mark + vec3{0, 0.02f, 0}, q)) quad(v, 2, q.x * 1080 - 46, q.y * 1080 - 46, 92, 92, fade({0.98f, 0.62f, 0.16f, 0.5f + 0.4f * beat}, up), {1, 4, 0, 0});
    }
    if (sore_ > 0.03f || numb_ > 0) {
        const vec4 red = numb_ > 0 ? vec4{0.95f, 0.10f, 0.08f, 1} : vec4{0.95f, 0.45f + 0.4f * (1 - sat(sore_)) - 0.3f * raw_, 0.35f, 1};
        icon(v, numb_ > 0 ? Icon::Medic : Icon::Finger, x, 70, 44 + 10 * raw_, fade(red, up * sat(0.4f + 6 * sore_)));
        quad(v, 2, x - 40, 30, 80, 80, fade(red, up * sat(0.4f + 6 * sore_)), {sat(sore_), 7, 0, 0}), x += 120;
    }
    if (raidT_ > 0 && site_ != raidAt_) icon(v, raidAt_ == PIT ? Icon::Pit : Icon::Carton, x, 70, 52, fade({0.95f, 0.16f, 0.12f, 1}, up * sat(raidT_) * (0.35f + 0.65f * beat)));
}
