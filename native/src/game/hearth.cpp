// The heater and the little clear room on the desk, as the player handles them. What they do to an eraser: comfort.cpp.
#include "game/game.h"

using namespace mind;
using namespace rules;
using namespace will;

static const quat HEAT_Q = axisAngle({0, 1, 0}, 0.38f);
static const vec3 ROPES[2] = {{0, 20, 0}, {0, 40, 0}};
Actor* Game::onHeater() const {
    for (auto& a : home.actors) if (a->pinned && a->bind == 2) return a.get();
    return nullptr;
}
bool Game::overHeater(vec3 o, vec3 d, float* t) const {
    const float k = heater && atHome() ? phys::rayBox(o, d, {HEATER_AT + vec3{0, 0.052f, 0.004f}, toMat(HEAT_Q), {0.034f, 0.054f, 0.020f}}) : -1;
    if (t) *t = k;
    return k > 0;
}
void Game::tie(Actor& a, Fx& fx) {
    if (Actor* b = onHeater()) untie(*b, fx);
    a.pinned = true, a.bind = 2, a.pinT = 0, a.held = false, a.lying = false, a.slot = -1, a.place = AT_HOME, a.freed = 0;
    home.stopGait(a), a.will.drop(), a.will.chained = 0;
    std::erase_if(slides_, [&](const Slide& k) { return k.id == a.e.id; });
    home.feel(a, S_HELD_FAST, 1, -1, home.shoulder(a)), home.say(a, Topic::Unhand, 0.7f, fx);
    fx.play(Snd::Cloth, HEATER_AT, 0.6f, 0.9f), fx.play(Snd::Creak, HEATER_AT, 0.4f, 1.2f), fx.haptic(0.5f, 1);
}
void Game::untie(Actor& a, Fx& fx) {
    if (!a.pinned || a.bind != 2) return;
    a.pinned = false, a.bind = 0;
    if (a.body >= 0) home.phys.bodies[size_t(a.body)].held = false, home.phys.bodies[size_t(a.body)].mask = 1, home.phys.bodies[size_t(a.body)].wake();
    home.tended(a, Care::Free, 0.5f, fx);
    if (a.burn > 0.03f && !a.e.dead) home.say(a, Topic::HotAfter, 0.5f, fx), a.wear = Mien::Hollow, a.wearT = 3;
    fx.play(Snd::Cloth, HEATER_AT, 0.4f, 1.1f);
}
// The heater and the little room, every frame at home.
void Game::hearth(float dt, Fx& fx) {
    home.podTick(dt, fx);
    heatA_ = approach(heatA_, heater && heatOn ? 1.f : 0.f, heatOn ? 0.55f : 0.35f, dt);
    if (heatA_ > 0.3f && rng.f() < dt * 0.5f) fx.play(Snd::Clank, HEATER_AT, 0.05f, 2.2f);
    if (Actor* a = onHeater()) {
        if (a->held || !heater) { untie(*a, fx); return; }
        a->pinT += dt;
        phys::Body& b = home.phys.bodies[size_t(a->body)];
        b.held = true, b.through = true, b.mask = 1, b.grip = {}, b.targetQ = HEAT_Q, b.target = HEATER_AT + rotate(HEAT_Q, vec3{0, 0.014f, 0.0215f} + a->e.centre() * 0.001f);
        b.holdForce = 6, b.holdTorque = 0.3f, b.holdRate = 50, b.holdRateQ = 36, b.wake();
        home.scorch(*a, heatA_, dt, fx);
        if (heatA_ > 0.3f) a->e.mind.trust = std::max(-1.f, a->e.mind.trust - 0.02f * dt), a->e.mind.belief[B_HAND_CRUEL] = sat(a->e.mind.belief[B_HAND_CRUEL] + 0.02f * dt);
    }
    // ---- a finger on the little room: a tap turns the key, a drag lifts it and shakes it
    bool lifted = false;
    for (Touch& t : touches) {
        if (t.role == Touch::Heat) { if (t.up && !t.lost && t.travel < 0.02f) heatOn = !heatOn, fx.play(Snd::Click, HEATER_AT, 0.7f, 0.8f), fx.haptic(0.4f, 1); continue; }
        if (t.role != Touch::Pod) continue;
        if (t.up) {
            if (!t.lost && t.travel < 0.014f && t.t < 0.4f) home.podOpen = !home.podOpen, fx.play(home.podOpen ? Snd::Latch : Snd::Click, POD_AT, 0.7f, home.podOpen ? 1.3f : 1.0f), fx.haptic(0.4f, 1);
            continue;
        }
        if (t.travel < 0.014f) continue;
        const float k = 2 * cam.tanX / aspect() * std::max(0.1f, dot(t.hit - cam.pos, cam.fwd));
        const vec2 d = t.p - t.p0;
        vec3 to = cam.right * (d.x * k) + vec3{0, std::max(0.f, -d.y * k), 0} + normalize(vec3{cam.fwd.x, 0, cam.fwd.z}) * (-std::max(0.f, d.y) * k * 0.6f);
        if (const float l = length(to); l > 0.12f) to = to * (0.12f / l);
        home.podTo = to, lifted = true;
        if (!home.podOpen) continue;
        home.podOpen = false;                                          // nobody carries it about with the door open
    }
    if (!lifted) home.podTo = {};
}
void Game::drawHearth(SceneView& v) {
    if (home.podThere) {
        const vec3 S = POD_AT + home.podP, h = POD_H;
        const float t = 0.003f;
        auto slab = [&](vec3 at, vec3 size, quat q = {}) { PropDraw& p = prop(v, M_SLAB, trs(at + S, q, size)); p.clear = true; };
        slab({0, 0.001f, 0}, {2 * h.x, t, 2 * h.z}), slab({-h.x, h.y, 0}, {t, 2 * h.y, 2 * h.z}), slab({h.x, h.y, 0}, {t, 2 * h.y, 2 * h.z}), slab({0, h.y, -h.z}, {2 * h.x, 2 * h.y, t});
        const quat door = axisAngle({0, 1, 0}, -1.9f * smooth(0, 1, home.podDoorA)), lid = axisAngle({1, 0, 0}, -1.7f * smooth(0, 1, home.podLid));
        slab(vec3{-h.x, h.y, h.z} + rotate(door, {h.x, 0, 0}), {2 * h.x, 2 * h.y, t}, door);
        slab(vec3{0, 2 * h.y, -h.z} + rotate(lid, {0, 0, h.z}), {2 * h.x + t, t, 2 * h.z + t}, lid);
        const vec3 lock = vec3{-h.x, h.y, h.z} + rotate(door, {2 * h.x - 0.006f, 0, t});
        prop(v, M_CATCH, trs(lock + S, door)), prop(v, M_LEVER, trs(lock + S, door * axisAngle({0, 0, 1}, PI + 1.35f * home.podDoorA)));
        for (float x : {-1.f, 1.f}) prop(v, M_KNOB, trs(S + vec3{x * 0.012f, 2 * h.y, 0} * vec3{1, 1, 1}, {}));
    }
    if (heater) {
        const mat3 r = toMat(HEAT_Q);
        BoxGpu g;
        g.c = HEATER_AT + vec3{0, 0.052f, -0.004f}, g.ax = r.c[0], g.ay = r.c[1], g.az = r.c[2], g.hx = 0.030f, g.hy = 0.050f, g.hz = 0.008f;
        PropDraw& p = prop(v, M_HEATER, trs(HEATER_AT, HEAT_Q));
        p.skipBox = int(v.extraBoxes.size());
        v.extraBoxes.push_back(g);
        prop(v, M_HEATBAR, trs(HEATER_AT, HEAT_Q)).tint = {0.25f + 1.0f * heatA_, 0.10f + 0.20f * heatA_ * heatA_, 0.06f + 0.03f * heatA_, 0.02f + 1.0f * heatA_ * (0.95f + 0.05f * std::sin(phaseT_ * 31))};
        if (const Actor* a = onHeater()) for (const vec3& k : ROPES) if (a->e.holds({0, k.y, 0})) prop(v, M_ROPE, trs(HEATER_AT + rotate(HEAT_Q, vec3{0, 0.014f + 0.001f * k.y, 0.0215f}), HEAT_Q));
    }
}
