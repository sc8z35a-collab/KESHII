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
    cord(dt, fx);
    heatA_ = approach(heatA_, heater && heatOn && plugged ? 1.f : 0.f, heatOn && plugged ? 0.55f : 0.35f, dt);
    home.stoveP = HEATER_AT + rotate(HEAT_Q, {0, 0, 0.02f}), home.stoveN = rotate(HEAT_Q, {0, 0, 1}), home.stove = heatA_;
    if (heatA_ > 0.3f && rng.f() < dt * 0.5f) fx.play(Snd::Clank, HEATER_AT, 0.05f, 2.2f);
    if (Actor* a = onHeater()) {
        if (a->held || !heater) { untie(*a, fx); return; }
        a->pinT += dt;
        phys::Body& b = home.phys.bodies[size_t(a->body)];
        b.held = true, b.through = true, b.mask = 1, b.grip = {}, b.targetQ = HEAT_Q, b.target = HEATER_AT + rotate(HEAT_Q, vec3{0, 0.014f, 0.0215f} + a->e.centre() * 0.001f);
        b.holdForce = 6, b.holdTorque = 0.3f, b.holdRate = 50, b.holdRateQ = 36, b.wake();
        home.scorch(*a, heatA_, dt, fx);
        if (heatA_ > 0.3f) a->e.mind.handWhy = S_BURN, a->agony.byHand = 12, a->agony.by = -1, a->e.mind.trust = std::max(-1.f, a->e.mind.trust - 0.02f * dt), a->e.mind.belief[B_HAND_CRUEL] = sat(a->e.mind.belief[B_HAND_CRUEL] + 0.02f * dt);
    }
    for (Touch& t : touches) if (t.role == Touch::Heat && t.up && !t.lost && t.travel < 0.02f) {      // its switch; without current it only clicks, and shows where the plug goes
        if (plugged) heatOn = !heatOn; else heatOn = true, plugAsk_ = 5;
        fx.play(Snd::Click, HEATER_AT, 0.7f, 0.8f), fx.haptic(0.4f, 1);
    }
}
// ------------------------------------------------------------------------------------------------- its cord
// Twenty-two points with weight, held at the same distance from each other; the first hangs on the heater, the last is the plug. It can be
// taken with the finger and pushed into the socket, or tapped: then it goes in, or comes out, by itself.
constexpr float LINK = 0.0145f, CORD_R = 0.0015f;
static vec3 cordRoot() { return HEATER_AT + rotate(HEAT_Q, vec3{-0.030f, 0.010f, -0.010f}); }
bool Game::overPlug(vec3 o, vec3 d, float* t) const {
    if (!heater || !atHome()) return false;
    const float a = phys::rayBox(o, d, {plugged ? SOCKET + vec3{0, 0.006f, 0} : plugP_, {}, {0.016f, 0.016f, 0.016f}}), b = phys::rayBox(o, d, {STRIP_AT + vec3{0, 0.009f, 0}, {}, {0.022f, 0.013f, 0.042f}});
    const float k = a > 0 && (b <= 0 || a < b) ? a : b;
    if (t) *t = k;
    return k > 0;
}
void Game::plugIn(bool in, Fx& fx) {
    if (in == plugged) return;
    plugged = in, plugT_ = 0, plugAsk_ = 0;
    if (in) heatOn = true, plugP_ = SOCKET;                 // whoever plugs it in wants it warm
    fx.play(Snd::Latch, SOCKET, 0.55f, in ? 1.5f : 1.8f), fx.play(Snd::Click, SOCKET, 0.5f, in ? 0.9f : 1.2f), fx.haptic(0.6f, 1);
}
void Game::cord(float dt, Fx& fx) {
    if (!heater) { cordThere_ = false; return; }
    if (plugP_.y < DESK_Y - 0.5f || len2(plugP_) < 1e-8f) plugP_ = STRIP_AT + vec3{0.075f, 0.007f, 0.050f}, plugAsk_ = 9;      // new: it lies ready before the strip, and says so
    const vec3 root = cordRoot();
    if (!cordThere_) {
        for (int i = 0; i < LINKS; i++) cord_[i] = lerp(root, plugged ? SOCKET + vec3{0, 0.012f, 0} : plugP_, float(i) / (LINKS - 1)) + vec3{0, 0.004f, 0.05f * std::sin(PI * float(i) / (LINKS - 1))}, cordV_[i] = {};
        cordThere_ = true;
    }
    plugAsk_ = std::max(0.f, plugAsk_ - dt);
    bool lifted = false;
    for (Touch& t : touches) {
        if (t.role != Touch::Cord) continue;
        const bool far = length(t.p - t.p0) > 0.012f;
        if (t.up) {
            if (t.lost) continue;
            if (!far && !t.lifted) {                       // tapped: it finds its way
                if (plugged) plugIn(false, fx), plugP_ = STRIP_AT + vec3{0.075f, 0.007f, 0.050f}; else plugT_ = 0.35f;
            } else if (t.lifted && length(plugP_ - SOCKET) < 0.055f) plugT_ = 0.20f;       // let go close by: it goes in
            continue;
        }
        if (!far && !t.lifted) continue;
        if (!t.lifted) { t.lifted = true, fx.haptic(0.35f, 1); if (plugged) plugIn(false, fx); }
        // the finger holds it a little above the table; near the socket it is drawn in
        vec3 o, d;
        ray(t.p, o, d);
        if (const float k = (d.y < -0.01f ? (DESK_Y + 0.028f - o.y) / d.y : -1.f); k > 0) {
            vec3 at = o + d * k;
            const vec3 e = at - root;
            if (const float l = length(e); l > LINK * (LINKS - 2)) at = root + e * (LINK * (LINKS - 2) / l);          // no longer than it is
            vec2 q;                                        // a finger is broad: what counts is also how near it is to the socket in the picture
            const float near = std::max(smooth(0.050f, 0.016f, length(vec3{at.x - SOCKET.x, 0, at.z - SOCKET.z})), project(SOCKET, q) ? smooth(0.10f, 0.045f, length(t.p - q)) : 0.f);
            at = lerp(at, SOCKET + vec3{0, 0.010f, 0}, near);
            plugP_ = lerp(plugP_, at, 1 - std::exp(-22 * dt)), lifted = true, plugAsk_ = std::max(plugAsk_, 0.3f);
            if (near > 0.97f && length(plugP_ - SOCKET) < 0.014f) t.role = Touch::Idle, plugIn(true, fx);
        }
    }
    if (plugT_ > 0) {                                      // by itself, in an arc
        plugT_ -= dt, lifted = true;
        const float k = sat(1 - plugT_ / 0.35f);
        plugP_ = lerp(plugP_, SOCKET + vec3{0, 0.030f * (1 - k), 0}, 1 - std::exp(-16 * dt));
        if (plugT_ <= 0) plugIn(true, fx);
    }
    const vec3 end = plugged ? SOCKET + vec3{0, 0.021f, 0} : plugP_ + vec3{0, 0.004f, 0.010f};
    // the chain itself: weight, stiffness, equal links, and nothing below the table while it is over the table
    const auto floor = [&](vec3 p) { return std::fabs(p.x) < 0.75f && std::fabs(p.z) < 0.465f ? DESK_Y + CORD_R : DESK_Y - 0.5f; };
    const float h = std::min(dt, 1 / 60.f) / 4;
    for (int n = 0; n < 4; n++) {
        vec3 was[LINKS];
        for (int i = 0; i < LINKS; i++) was[i] = cord_[i], cordV_[i].y -= 9.81f * h, cordV_[i] *= std::exp(-5 * h), cord_[i] += cordV_[i] * h;
        for (int k = 0; k < 10; k++) {
            cord_[0] = root, cord_[1] = root + rotate(HEAT_Q, vec3{-LINK, 0, -LINK * 0.3f}), cord_[LINKS - 1] = end, cord_[LINKS - 2] = end + (plugged ? vec3{0, LINK * 0.8f, LINK * 0.5f} : vec3{0, 0, LINK});
            auto apart = [&](int a, int b, float l, float s) {
                const vec3 e = cord_[b] - cord_[a];
                const float m = length(e);
                if (m < 1e-6f) return;
                const vec3 c = e * (0.5f * s * (m - l) / m);
                cord_[a] += c, cord_[b] -= c;
            };
            for (int i = 0; i + 1 < LINKS; i++) apart(i, i + 1, LINK, 1);
            for (int i = 0; i + 2 < LINKS; i++) if (length(cord_[i + 2] - cord_[i]) < LINK * 1.75f) apart(i, i + 2, LINK * 1.75f, 0.35f);       // it does not kink
            for (vec3& p : cord_) {
                p.y = std::max(p.y, floor(p));
                const vec3 q = rotate(conj(HEAT_Q), p - HEATER_AT);
                if (std::fabs(q.x) < 0.026f && q.y < 0.10f && std::fabs(q.z) < 0.012f) p += rotate(HEAT_Q, {0, 0, q.z < 0 ? -0.013f - q.z : 0.013f - q.z});       // round the heater, not through it
                if (std::fabs(p.x - STRIP_AT.x) < 0.017f && std::fabs(p.z - STRIP_AT.z) < 0.034f) p.y = std::max(p.y, DESK_Y + 0.0165f);
            }
        }
        for (int i = 0; i < LINKS; i++) {
            cordV_[i] = (cord_[i] - was[i]) / h;
            if (cord_[i].y < floor(cord_[i]) + 0.0004f) cordV_[i] *= std::exp(-30 * h);        // it lies: it slides hardly at all
            if (const float v = length(cordV_[i]); v > 2) cordV_[i] *= 2 / v;
        }
    }
    if (!plugged && !lifted) plugP_.y = approach(plugP_.y, DESK_Y + 0.0065f, 14, dt);
}
static void drawCord(SceneView& v, const std::function<PropDraw&(const mat4&)>& rod, const vec3* p, int n) {
    (void)v;
    for (int i = 0; i + 1 < n; i++) {
        const vec3 a = p[std::max(i - 1, 0)], b = p[i], c = p[i + 1], d = p[std::min(i + 2, n - 1)];
        vec3 was = b;
        for (int k = 1; k <= 3; k++) {                     // rounded between its points
            const float t = float(k) / 3;
            const vec3 q = (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * (t * t) + (b * 3 - a - c * 3 + d) * (t * t * t)) * 0.5f, e = q - was;
            if (const float l = length(e); l > 1e-6f) rod(trs(was, fromTo({0, 1, 0}, e / l), {CORD_R, l * 1.04f, CORD_R})).tint = {0.035f, 0.035f, 0.038f, 0};
            was = q;
        }
    }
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
        const auto rod = [&](const mat4& m) -> PropDraw& { return prop(v, M_ROD, m); };
        const auto box = [&](vec3 c, vec3 size, vec4 tint, quat q = {}) { prop(v, M_SLAB, trs(c, q, size)).tint = tint; };
        if (cordThere_) drawCord(v, rod, cord_, LINKS);
        // the plug, and the strip with its two sockets, one of them still free; its own cord runs off behind the table
        const vec3 pl = plugged ? SOCKET + vec3{0, 0.0075f, 0} : plugP_;
        const quat pq = plugged ? quat{} : axisAngle({1, 0, 0}, -PI / 2);
        box(pl, {0.0150f, 0.0120f, 0.0090f}, {0.045f, 0.045f, 0.048f, 0}, pq), box(pl + rotate(pq, {0, 0.0075f, 0}), {0.0070f, 0.0050f, 0.0062f}, {0.045f, 0.045f, 0.048f, 0}, pq);
        for (float x : {-0.0035f, 0.0035f}) box(pl + rotate(pq, {x, -0.0100f, 0}), {0.0010f, 0.0090f, 0.0036f}, {0.62f, 0.50f, 0.26f, 0}, pq);
        box(STRIP_AT + vec3{0, 0.0080f, 0}, {0.0320f, 0.0155f, 0.0640f}, {0.80f, 0.80f, 0.77f, 0});
        for (float z : {-0.015f, 0.015f}) {
            const vec3 c = STRIP_AT + vec3{0, 0.0159f, z};
            box(c, {0.0220f, 0.0006f, 0.0220f}, {0.70f, 0.70f, 0.67f, 0});
            for (float x : {-0.0035f, 0.0035f}) box(c + vec3{x, 0.0002f, 0}, {0.0014f, 0.0006f, 0.0050f}, {0.01f, 0.01f, 0.01f, 0});
        }
        box(STRIP_AT + vec3{0, 0.0162f, 0}, {0.0060f, 0.0008f, 0.0026f}, {1.0f, 0.10f, 0.03f, 0.8f});
        static const vec3 LEAD[] = {STRIP_AT + vec3{0, 0.007f, -0.030f}, STRIP_AT + vec3{-0.004f, 0.0025f, -0.060f}, {-0.470f, DESK_Y + 0.0016f, -0.090f}, {-0.520f, DESK_Y + 0.0016f, -0.250f}, {-0.560f, DESK_Y + 0.0016f, -0.400f}, {-0.566f, DESK_Y + 0.0010f, -0.462f}, {-0.567f, DESK_Y - 0.030f, -0.474f}, {-0.568f, DESK_Y - 0.250f, -0.480f}, {-0.570f, DESK_Y - 0.700f, -0.490f}};
        drawCord(v, rod, LEAD, int(std::size(LEAD)));
        if (const Actor* a = onHeater()) for (const vec3& k : ROPES) if (a->e.holds({0, k.y, 0})) prop(v, M_ROPE, trs(HEATER_AT + rotate(HEAT_Q, vec3{0, 0.014f + 0.001f * k.y, 0.0215f}), HEAT_Q));
    }
}
