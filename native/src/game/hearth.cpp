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
    for (Touch& t : touches) if (t.role == Touch::Heat && t.up && !t.lost && t.travel < 0.02f) heatOn = !heatOn, fx.play(Snd::Click, HEATER_AT, 0.7f, 0.8f), fx.haptic(0.4f, 1);
}
// ------------------------------------------------------------------------------------------------- the little room in his hand
float Game::overPod(vec3 o, vec3 d) const {
    const Stage& s = stage();
    if (!s.podThere) return -1;
    float t = phys::rayBox(o, d, s.podBox());
    if (s.podDoorA > 0.05f) { phys::Box leaf = s.podLeaf(); leaf.h.z += 0.004f; if (const float q = phys::rayBox(o, d, leaf); q > 0 && (t <= 0 || q < t)) t = q; }
    return t;
}
// A tap turns the key: what was locked opens, what is open shuts and locks.
void Game::podTap(vec3 at, Fx& fx) {
    Stage& s = stage();
    s.podOpen = !s.podOpen, podShown_ = 3.5f;
    fx.play(s.podOpen ? Snd::Latch : Snd::Click, at, 0.75f, s.podOpen ? 1.3f : 1.0f), fx.haptic(0.45f, 1);
    phys::Body& b = s.phys.bodies[size_t(s.podBody)];
    b.wake();
    for (auto& a : s.actors) if (!a->e.dead && s.inPod(s.foot(*a))) a->regard = s.podPoint({0, 0, POD_H.z}), a->regardT = 1.5f, s.feel(*a, S_DOOR_OPEN, s.podOpen ? 0.7f : 0.2f, -1, a->regard);
}
void Game::podTake(Touch& t, Fx& fx) {
    Stage& s = stage();
    phys::Body& b = s.phys.bodies[size_t(s.podBody)];
    vec3 o, d;
    ray(t.p, o, d);
    Held h;
    h.kind = 18, h.id = POD_ID, h.finger = t.id;
    const vec3 l = b.local(t.hit);
    h.grip = vmin(vmax(l, -b.h), b.h), h.q0 = h.q = b.q;
    h.dist = h.reach = clampf(length(t.hit - o), 0.14f, 1.3f), h.at = t.hit;
    held = h, t.lifted = true, podShown_ = 2.5f;
    fx.play(Snd::GlassTap, t.hit, 0.35f, 0.9f), fx.haptic(0.35f, 1);
    for (auto& a : s.actors) if (!a->e.dead && s.inPod(s.foot(*a))) s.feel(*a, S_LIFT, 0.5f, -1, t.hit);
}
// It hangs from the fingers like any weight: they pull with so many newtons and no more, it swings, it knocks against things and never
// goes through them, and whoever is inside feels every jerk of it. The other hand turns it over (twist, or up and down) and fetches it nearer.
void Game::podCarry(float dt, Fx& fx) {
    Stage& s = stage();
    Touch* f = finger(held.finger);
    if (!f || !s.podThere || s.podBody < 0) { held = {}; return; }
    phys::Body& b = s.phys.bodies[size_t(s.podBody)];
    held.t += dt, podShown_ = std::max(podShown_, 0.5f);
    Touch* g = held.second >= 0 ? finger(held.second) : nullptr;
    if (held.second >= 0 && !g) held.second = -1;
    if (g) {
        const vec2 k = g->p - f->p;
        const float gap = std::max(length(k), 0.02f), turn = std::remainder(std::atan2(k.y, k.x) - std::atan2(held.axis.y, held.axis.x), 2 * PI);
        if (length(held.axis) > 0) held.roll -= turn, held.reach = clampf(held.reach * clampf(held.gap / gap, 0.9f, 1.1f), 0.14f, 1.3f);
        held.pitch += (g->v.y + f->v.y) * 0.5f * dt * 1.6f;
        held.axis = k * (1 / gap), held.gap = gap;
    } else held.axis = {}, held.gap = 0;
    vec3 o, d;
    ray(f->p, o, d);
    // how it is turned: as it stood, leaning with the speed of the hand, and as far as the other hand has turned it
    const float lean = clampf(-f->v.x * 0.20f, -0.6f, 0.6f), nod = clampf(f->v.y * 0.12f, -0.4f, 0.4f);
    const vec3 flatR = normalize(vec3{cam.right.x, 0, cam.right.z}), flatF = normalize(cross(vec3{0, 1, 0}, flatR)) * -1;
    const quat q = axisAngle(flatF, held.roll + lean) * axisAngle(flatR, held.pitch + nod) * held.q0;
    held.q = slerp(held.q, q, 1 - std::exp(-16 * dt));
    // where it is: as far away as it was taken hold of, but above whatever solid thing is there
    const mat3 r = toMat(held.q);
    const auto down = [&](vec3 n) { return std::fabs(dot(r.c[0], n)) * b.h.x + std::fabs(dot(r.c[1], n)) * b.h.y + std::fabs(dot(r.c[2], n)) * b.h.z; };
    vec3 n;
    held.dist = approach(held.dist, held.reach, 14, dt);
    vec3 at = o + d * held.dist;
    vec3 mid = at - r * held.grip;
    if (const float t = under(o, d, held.dist + 0.5f, n); t > 0) {
        const vec3 on = o + d * t;
        if (const float over = dot(mid - on, n) - down(n) - 0.004f; over < 0) at -= n * over, mid -= n * over;
    }
    if (const float t = under(mid + vec3{0, 0.10f, 0}, {0, -1, 0}, 0.14f + b.h.y, n); t > 0 && n.y > 0.8f)
        if (const float over = mid.y + 0.10f - t; mid.y - down({0, 1, 0}) - 0.003f < over) at.y += over - (mid.y - down({0, 1, 0}) - 0.003f);
    const vec3 v = (at - held.at) / std::max(dt, 1e-4f), dv = v - held.vel;
    held.vel = held.vel + dv * (1 - std::exp(-20 * dt)), held.at = at;
    b.held = true, b.through = b.lifted = false, b.grip = held.grip, b.target = at, b.targetQ = held.q;
    b.holdForce = 16, b.holdTorque = 0.60f, b.holdRate = 26, b.holdRateQ = 15, b.wake();
    if (leap_) b.p = b.p0 = mid, b.q = b.q0 = held.q, b.v = b.w = {}, leap_ = false;
    if (s.podRough > 0.2f) fx.haptic(0.5f * s.podRough, 1);
    if (!g && held.t > 0.15f) edgePan(f->p, dt);
}
void Game::drawPod(SceneView& v) {
    const Stage& s = stage();
    if (!s.podThere) return;
    v.podDown = rotate(conj(s.podQ), {0, -1, 0});
    const phys::Static* w = &s.phys.statics[size_t(s.podAt_)];
    for (int k = 0; k < phys::WALLS; k++) {
        const mat3 r = toMat(s.podQ);                      // (not as of the last step: as it is now)
        PropDraw& p = prop(v, M_SLAB, trs(s.podP + r * w[k].c0, s.podQ * fromMat(w[k].r0), w[k].h * 2));
        p.clear = true, p.ext.z = 3, p.tint = {w[k].c1.x, w[k].c1.y, w[k].c1.z, 1};
    }
    const vec3 h = POD_H;
    const quat door = s.podQ * axisAngle({0, 1, 0}, -1.9f * s.podDoorA);
    const vec3 lock = s.podPoint({-h.x, 0, h.z}) + rotate(door, {2 * h.x - 0.006f, 0, 0.003f});
    prop(v, M_CATCH, trs(lock, door)), prop(v, M_LEVER, trs(lock, door * axisAngle({0, 0, 1}, PI + 1.35f * (s.podOpen ? 1.f : 0.f))));
    const quat lid = s.podQ * axisAngle({1, 0, 0}, -1.7f * s.podLidA);
    for (float x : {-1.f, 1.f}) prop(v, M_KNOB, trs(s.podPoint({0, h.y, -h.z}) + rotate(lid, {x * 0.012f, 0.0015f, h.z}), lid));
}
void Game::drawHearth(SceneView& v) {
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
