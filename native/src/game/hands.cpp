// What fingers can do: lift, throw, pull, strip, tear, cut, wipe, rub.
#include "sim/nature.h"
#include "game/game.h"

#include <cstring>

using namespace mind;
using namespace rules;

static quat upright(vec3 at, vec3 eye) { return axisAngle({0, 1, 0}, std::atan2(eye.x - at.x, eye.z - at.z)); }
static float hitPlane(vec3 o, vec3 d, vec3 p, vec3 n) {
    float k = dot(d, n);
    return std::fabs(k) < 1e-5f ? -1 : dot(p - o, n) / k;
}

// What solid thing lies under the finger, and how far away; the glass houses do not count.
float Game::under(vec3 o, vec3 d, float far, vec3& n, int* which) const {
    const phys::World& w = stage().phys;
    return w.cast(o, d, far, [&](int i) { return !w.statics[size_t(i)].anchor; }, &n, which);
}
// The height of whatever carries at that place.
float Game::floorAt(vec3 p) const {
    if (atHome()) if (const int k = home.storeyOf(p); k >= 0) return home.planAt(p).level(k);
    vec3 n;
    const float t = under(p + vec3{0, 0.030f, 0}, {0, -1, 0}, 4, n);
    return t < 0 ? -1e3f : p.y + 0.030f - t;
}

// The place under the finger, if it is one where something can be done; t: distance along the ray at which to carry.
// The glass house. Closed glass stops the finger; through the open door it reaches every storey, through the open roof only
// the topmost one.
int Game::houseZone(vec3 o, vec3 d, float& t, vec3& foot) const {
    int which = 0;
    float k = -1;
    for (int n = 0; n < 1 + int(annex); n++) {
        const vec3 q = home.plan(n).size() * 0.5f;
        if (float g = phys::rayBox(o, d, {{home.plan(n).x0, q.y, 0}, {}, q}); g > 0 && (k <= 0 || g < k)) k = g, which = n;
    }
    if (k <= 0) return Z_AIR;
    const TankPlan& tp = home.plan(which);
    const vec3 h = tp.size() * 0.5f, in = o + d * k;
    const Cage& c = home.cages[which];
    if (c.cloth || (!c.door && !c.window)) { t = std::max(0.10f, k - 0.035f), foot = in; return Z_GLASS; }
    const int storey = c.door ? tp.storey(in.y) : tp.floors - 1;
    const float y = tp.level(storey), over = hitPlane(o, d, {0, y + 0.036f, 0}, {0, 1, 0});
    vec3 at = over > 0 ? o + d * over : in + normalize(vec3{d.x, 0, d.z} + vec3{0, 0, -1e-4f}) * (0.5f * std::min(h.x, h.z));
    if (over > 0 && !tp.inside(at, 0.03f)) at = in + normalize(vec3{d.x, 0, d.z} + vec3{0, 0, -1e-4f}) * h.z;
    foot = {tp.x0 + clampf(at.x - tp.x0, -h.x + 0.019f, h.x - 0.019f), y, clampf(at.z, storey ? -h.z + TankPlan::HOLE_D + 0.012f : -h.z + 0.014f, h.z - 0.014f)};
    t = std::max(0.10f, dot(foot + vec3{0, 0.036f, 0} - o, d));
    return Z_TANK;
}
bool Game::reachable(vec3 p) const {
    if (!atHome() || home.storeyOf(p) < 0) return true;
    const Cage& c = home.cageAt(p);
    return !c.cloth && (c.door || (c.window && home.storeyOf(p) == home.planAt(p).floors - 1));
}
Stage::Pick Game::pickAt(vec3 o, vec3 d, float slack) const {
    return stage().pick(o, d, slack, [this](vec3 p) { return reachable(p); });
}
// Where the finger's ray meets the carton on its stand, looked at from its open side; -1: not at all.
float Game::overCarton(vec3 o, vec3 d) const {
    if (site_ != FACTORY || watch_ || carton.arrive < 1 || dot(o - STAND_AT, STAND.c[1]) <= 0) return -1;
    return phys::rayBox(o, d, {STAND_AT + STAND.c[1] * 0.012f, STAND, {0.095f, 0.014f, 0.082f}});
}
// The nearest place on the same ground where somebody can really stand: not inside whatever else is there.
vec3 Game::clear(vec3 f) const {
    const float r = 0.020f, y = f.y;
    const vec3 f0 = f;
    const Stage& s = stage();
    for (int turn = 0; turn < 3; turn++) {
        bool moved = false;
        auto keep = [&](vec3 c, float hx, float hz, bool round) {
            const float dx = f.x - c.x, dz = f.z - c.z;
            if (round) {
                const float d = std::sqrt(dx * dx + dz * dz), k = hx + r;
                if (d >= k) return;
                const vec3 n = d > 1e-4f ? vec3{dx / d, 0, dz / d} : vec3{0, 0, 1};
                f.x = c.x + n.x * (k + 0.0005f), f.z = c.z + n.z * (k + 0.0005f), moved = true;
            } else {
                const float px = hx + r - std::fabs(dx), pz = hz + r - std::fabs(dz);
                if (px <= 0 || pz <= 0) return;
                px < pz ? void(f.x += (dx < 0 ? -1.f : 1.f) * (px + 0.0005f)) : void(f.z += (dz < 0 ? -1.f : 1.f) * (pz + 0.0005f));
                moved = true;
            }
        };
        s.phys.near(f + vec3{0, 0.035f, 0}, 0.06f, [&](int i) {
            const phys::Static& w = s.phys.statics[size_t(i)];
            if (!w.on || w.open) return;
            const mat3& m = w.r;
            const vec3 e = w.disc ? vec3{w.h.x, w.h.y, w.h.x} : vec3{std::fabs(m.c[0].x) * w.h.x + std::fabs(m.c[1].x) * w.h.y + std::fabs(m.c[2].x) * w.h.z,
                std::fabs(m.c[0].y) * w.h.x + std::fabs(m.c[1].y) * w.h.y + std::fabs(m.c[2].y) * w.h.z, std::fabs(m.c[0].z) * w.h.x + std::fabs(m.c[1].z) * w.h.y + std::fabs(m.c[2].z) * w.h.z};
            if (std::max(e.x, e.z) > 0.5f && std::fabs(m.c[0].x) < 0.98f && std::fabs(m.c[0].z) < 0.98f) return;       // something long that stands askew: its corners say nothing
            if (w.c.y - e.y < y + 0.075f && w.c.y + e.y > y + 0.004f) keep(w.c, e.x, e.z, w.disc);
        });
        if (atHome() && std::fabs(y - DESK_Y) < 0.02f) {
            if (heater) keep(HEATER_AT, 0.045f, 0.045f, false);
        }
        if (s.podThere && std::fabs(s.podP.y - y) < 0.09f) { const vec3 e = vabs(rotate(s.podQ, {POD_H.x, 0, 0})) + vabs(rotate(s.podQ, {0, POD_H.y, 0})) + vabs(rotate(s.podQ, {0, 0, POD_H.z})); keep(s.podP, e.x, e.z, false); }
        if (!moved) break;
    }
    return std::fabs(floorAt({f.x, y, f.z}) - y) < 0.008f ? f : f0;
}
int Game::zoneFor(vec3 o, vec3 d, float& t, vec3& foot) const {
    const float lift = 0.034f;                             // the finger holds it this far above the foot
    auto on = [&](vec3 c, vec3 n, float hover, float rx, float rz, vec3& at, float& k) {
        k = hitPlane(o, d, c + n * (hover + lift), n);
        if (k <= 0) return false;
        at = o + d * k - n * (hover + lift);
        return std::fabs(at.x - c.x) < rx && std::fabs(at.z - c.z) < rz;
    };
    float k;
    vec3 at;
    const vec3 Y{0, 1, 0};
    quat bq;
    if (vec3 bp; board(stage(), bp, bq)) {
        phys::Box b{bp + rotate(bq, {0, 0.060f, -0.004f}), toMat(bq), {0.056f, 0.064f, 0.016f}};
        const float near = d.y < -0.02f ? hitPlane(o, d, {0, bp.y + 0.004f + lift, 0}, Y) : -1;       // the table in front of the board
        if ((k = phys::rayBox(o, d, b)) > 0 && (near <= 0 || k < near + 0.012f)) { t = std::max(0.10f, k - 0.018f), foot = bp; return Z_BOARD; }
    }
    if (held.kind != 18) if (const Stage& s = stage(); s.podThere && s.podUpright())      // over the little room its lid goes up: from above, in
        if (const float q = phys::rayBox(o, d, s.podBox()); q > 0) {
            foot = s.podPoint({0, -POD_H.y + POD_T, 0}), t = std::max(0.10f, dot(s.podPoint({0, POD_H.y + 0.050f, 0}) - o, d));
            return Z_POD;
        }
    if (site_ == PIT) {
        if (on(PRESS, Y, 0.012f, 0.085f, 0.085f, at, k)) { t = k, foot = PRESS; return Z_PRESS; }
        if (on(LIFT, Y, 0.012f, 0.085f, 0.085f, at, k)) { t = k, foot = LIFT; return Z_LIFT; }
        return Z_AIR;
    }
    if (atHome()) {
        if (float q; overHeater(o, d, &q)) { t = std::max(0.10f, q - 0.02f), foot = HEATER_AT; return Z_HEATER; }
        // whatever flat thing lies under the finger, the table, a shelf, the floor, unless it points at the glass house in front of it
        float house = 1e9f;
        for (int n = 0; n < 1 + int(annex); n++) { const vec3 q = home.plan(n).size() * 0.5f; if (const float g = phys::rayBox(o, d, {{home.plan(n).x0, q.y, 0}, {}, q}); g > 0) house = std::min(house, g); }
        vec3 n;
        const float q = under(o, d, 2.0f, n);
        const vec3 hit = o + d * std::max(q, 0.f);
        const float desk = q > 0 && n.y > 0.8f && d.y < -0.02f ? std::max(0.05f, hitPlane(o, d, {0, hit.y + 0.004f + lift, 0}, Y)) : -1;
        if (house < 1e8f && (desk <= 0 || house < desk)) if (int z = houseZone(o, d, t, foot)) return z;
        if ((k = phys::rayBox(o, d, {HOME_BIN + vec3{0, 0.15f, 0}, {}, {0.115f, 0.15f, 0.115f}})) > 0 && k < 2 && (q < 0 || k < q + 0.05f)) { t = k + 0.05f, foot = HOME_BIN; return Z_SCRAP; }
        if (desk > 0) {
            at = o + d * desk;
            if (std::fabs(floorAt({at.x, hit.y, at.z}) - hit.y) > 0.006f) at = hit;      // over the edge: where the finger points, then
            t = desk, foot = clear({at.x, hit.y, at.z});
            return Z_PAPER;
        }
        return Z_AIR;
    }
    if (on(STAND_AT, STAND.c[1], 0.012f, 0.10f, 0.085f, at, k)) {
        vec3 l = STAND.tmul(at - STAND_AT);
        if (dot(d, STAND.c[1]) < 0 && std::fabs(l.x) < 0.098f && std::fabs(l.z) < 0.088f) { t = k, foot = at; return Z_CARTON; }
    }
    // over the rim or against a side of it: still the opening is meant, never the space behind
    if ((k = overCarton(o, d)) > 0) {
        const float q = hitPlane(o, d, STAND_AT + STAND.c[1] * (0.012f + lift), STAND.c[1]);
        vec3 l = STAND.tmul(o + d * (q > 0 && q < k + 0.1f ? q : k) - STAND_AT);
        foot = STAND_AT + STAND * vec3{clampf(l.x, -0.085f, 0.085f), 0, clampf(l.z, -0.070f, 0.070f)};
        t = std::max(0.10f, dot(foot + STAND.c[1] * (0.012f + lift) - o, d));
        return Z_CARTON;
    }
    if (on(TRAY, Y, 0.014f, 0.104f, 0.078f, at, k)) { t = k, foot = at; return Z_TRAY; }
    if (on({0, 0.036f, 0}, Y, 0.010f, 0.070f, 0.075f, at, k)) { t = k, foot = {0, 0.036f, 0}; return Z_TABLE; }
    if (on(CHUTE, Y, 0.022f, 0.064f, 0.072f, at, k)) { t = k, foot = at; return Z_CHUTE; }
    if ((k = phys::rayBox(o, d, {{-0.135f, 0.075f, -0.345f}, {}, {0.056f, 0.075f, 0.056f}})) > 0) { t = k + 0.03f, foot = {-0.135f, 0, -0.345f}; return Z_SCRAP; }
    return Z_AIR;
}

// ------------------------------------------------------------------------------------ fixed things with a use
int Game::partAt(vec3 o, vec3 d, float before, int& index) const {
    float t;
    if (site_ == PIT) {
        // the machine answers to a finger anywhere on it, except on the one who stands there
        phys::Box b{{PRESS.x, 0.21f, PRESS.z}, {}, {0.095f, 0.21f, 0.085f}};
        t = phys::rayBox(o, d, b);
        if (t > 0 && !crushed_ && (before > 1e8f || before > t + 0.2f)) return P_RAM;
        return P_NONE;
    }
    if (atHome()) for (int i = 0; i < 2; i++) {           // a finger on a tap, or right beside it
        const phys::Box b = i ? phys::Box{{1.52f, -0.150f, -5.35f}, {}, {0.14f, 0.045f, 0.09f}} : phys::Box{{0.655f, 0.140f, -2.45f}, {}, {0.05f, 0.145f, 0.11f}};
        if ((t = phys::rayBox(o, d, b)) > 0 && t < 1.7f && t < before) { index = i; return P_TAP; }
    }
    if (site_ != FACTORY) return P_NONE;
    if (packed() >= BOX_SIZE && carton.arrive >= 1 && !carton.sealed) {
        phys::Box b{STAND_AT + STAND * vec3{0, 0.02f, -0.02f}, STAND, {0.098f, 0.03f, 0.115f}};
        t = phys::rayBox(o, d, b);
        if (t > 0) {
            // an open box is still a box to rummage in: only the flap and the rim close it
            vec3 l = STAND.tmul(o + d * t - STAND_AT);
            if (carton.shut) return P_TAPE;
            if (l.z < -0.030f || carton.lid > 0.05f) return P_LID;
        }
    }
    for (size_t i = 0; i < parcels.size(); i++) {
        vec3 at;
        phys::Box b;
        parcelPose(parcels[i], at, b.r);
        b.c = at + b.r.c[1] * 0.013f, b.h = {0.09f, 0.015f, 0.078f};
        t = phys::rayBox(o, d, b);
        if (t > 0 && t < before) { index = int(i); return P_PARCEL; }
    }
    return P_NONE;
}
void Game::partMove(Touch& t, vec2 d, float dt, Fx& fx) {
    switch (t.part) {
        case P_LID: {
            float was = carton.lid;
            carton.lid = clampf(carton.lid + d.y * 3.4f, 0, 1.02f);
            if (int(was * 6) != int(carton.lid * 6)) fx.play(Snd::Card, STAND_AT, 0.22f, 0.8f + 0.3f * carton.lid);
            if (carton.shut) t.part = P_NONE;
            break;
        }
        case P_TAPE: {
            if (!carton.shut || carton.sealed) break;
            if (d.x > 0) {
                float was = carton.tape;
                carton.tape = std::min(1.f, carton.tape + d.x * 2.3f);
                if (int(was * 9) != int(carton.tape * 9)) fx.play(Snd::Tape, STAND_AT, 0.55f, 0.9f + 0.25f * carton.tape), fx.haptic(0.18f);
            } else if (d.y < -0.02f && carton.tape <= 0) carton.shut = false, carton.lid = 0.5f, t.part = P_LID;
            break;
        }
        case P_TAP:
            if (t.t < dt * 1.5f && t.target >= 0 && t.target < 2) {
                bool& on = tapOn_[t.target];
                on = !on, tapT_ = 0, fx.play(Snd::Click, t.hit, 0.35f, on ? 1.0f : 0.8f), fx.haptic(0.3f, 1);
            }
            break;
        case P_RAM: ramPull_ = !crushed_; if (dt > 0 && ramPull_) fx.haptic(0.06f); break;
        case P_PARCEL: {
            if (t.target < 0 || t.target >= int(parcels.size())) break;
            Parcel& p = parcels[size_t(t.target)];
            if (t.t < dt * 1.5f) {                          // a knock from outside
                p.shake = 1, p.bulgeTo = -0.7f, p.knock = std::min(p.knock, 0.25f);
                p.whole -= 0.035f, p.wait += 1.2f;
                fx.play(Snd::Knock, t.hit, 0.6f, 0.9f), fx.haptic(0.35f, 1);
                if (why.due(0.18f)) p.wild = true;
            } else if (t.t > 0.7f && p.wild) {              // a hand laid on it calms them down
                if (why.builds(dt * 0.9f)) p.wild = false, fx.play(Snd::Swish, t.hit, 0.3f, 0.7f);
            }
            if (d.x > 0.004f && p.whole < 0.95f) p.whole = std::min(1.f, p.whole + d.x * 0.7f), fx.play(Snd::Tape, t.hit, 0.3f, 1);
            break;
        }
        default: break;
    }
}

// ------------------------------------------------------------------------------------------- taking hold
void Game::grab(Touch& t, Fx& fx) {
    Stage& s = stage();
    Held h;
    h.kind = t.kind, h.id = t.target, h.finger = t.id;
    vec3 o, d;
    ray(t.p, o, d);
    h.dist = h.reach = clampf(length(t.hit - o), 0.12f, 1.2f), h.at = t.hit;
    t.lifted = true;
    if (t.kind == 1) {
        Actor* a = s.find(t.target);
        if (!a || a->place == AT_GATE || (a->place == AT_PRESS && (ram_ < 0.62f || crushed_))) return;
        phys::Body& b = s.phys.bodies[size_t(a->body)];
        vec3 l = b.local(t.hit);
        h.grip = {clampf(l.x, -0.008f, 0.008f), clampf(l.y, -0.016f, 0.010f), 0};
        h.q = b.q;
        std::erase_if(slides_, [&](const Slide& k) { return k.id == a->e.id; });
        b.mask = b.layer = 1;
        bool leftBox = a->place == AT_BOX || a->place == AT_TRAY;
        if (a->pinned) unpin(*a, fx);
        if (s.inPod(s.boxOf(*a).c)) s.podLid = 1.2f;
        a->held = true, a->slot = -1, a->order = {}, a->foe = -1, a->hidden = false;
        a->handKind = float(a->place);
        a->place = AT_HAND;
        s.feel(*a, S_GRAB, 0.8f, -1, t.hit), s.feel(*a, S_LIFT, 0.7f, -1, t.hit);
        if (leftBox) s.feel(*a, S_NOT_CHOSEN, 0.3f);
        shown_ = a->e.id, shownT_ = 3;
        if (!a->passed && s.site == FACTORY) s.tell(S_SEE_CHOSEN, t.hit, 0.3f, 0.15f, a->e.id, a->e.id);
        a->passed = false;
        if (leftBox && t.kind == 1 && h.kind == 1) h.hope = 1;
        fx.play(a->e.naked() ? Snd::Squish : Snd::Tap, t.hit, 0.25f, 1), fx.haptic(0.3f);
    } else if (t.kind == 2) {
        Bit* b = s.bit(t.target);
        if (!b) return;
        b->held = true, h.q = s.phys.bodies[size_t(b->body)].q;
        fx.play(Snd::Squish, t.hit, 0.3f, 1.2f), fx.haptic(0.2f);
    } else if (t.kind == 3) {
        Loose* l = s.looseSleeve(t.target);
        if (!l) return;
        l->held = true, h.q = s.phys.bodies[size_t(l->body)].q;
        fx.play(Snd::Card, t.hit, 0.25f, 1.4f);
    } else if (t.kind == 10) {
        Thing* k = s.thing(t.target);
        if (!k || k->body < 0) return;
        if (Actor* w = k->holder >= 0 ? s.find(k->holder) : nullptr; w && w->gifted == k->id && !w->e.dead && w->e.hands() && !wrest(t, *w, fx)) { t.lifted = false; return; }
        if (Actor* w = k->holder >= 0 ? s.find(k->holder) : nullptr) {
            w->item = w->item == k->id ? -1 : w->item, w->regard = t.hit, w->regardT = 2;
            if (k->kind == Thing::Mikan) s.mikanGone(*w, t.hit, fx); else if (k->kind == Thing::Bale) w->load = -1, k->owner = w->e.id; else s.feel(*w, S_ROBBED, 0.9f, -1, t.hit);
        }
        if (k->kind == Thing::Bale) s.baleGone(*k, -1, t.hit, fx);
        k->holder = -1, k->held = true, h.q = s.phys.bodies[size_t(k->body)].q;
        fx.play(k->sharp() ? Snd::Needle : Snd::Tap, t.hit, 0.3f, 1.2f), fx.haptic(0.2f);
    } else return;
    held = h;
}
// What he gave it, it will not give back. Pull, and it pulls; pull on, and the hand comes away with it.
bool Game::wrest(Touch& t, Actor& w, Fx& fx) {
    Stage& s = stage();
    Thing* k = s.thing(t.target);
    if (!k) return true;
    const float pull = length(t.p - t.p0);
    const vec3 hand = w.arms[k->side].w;
    w.regard = cam.pos, w.regardT = 0.6f, w.think = std::max(w.think, 0.6f), k->away = 0;
    w.order = {Act::Grip, hand + (cam.pos - hand) * 0.10f, 1.4f, 0.3f};
    if (pull < 0.03f) { wrestT_ = 0, wrestCry_ = 0; return false; }
    w.order.lean = {-0.5f * sat(pull * 4), 0, 0};
    wrestT_ += std::min(pull, 0.35f) * 0.055f;
    if (wrestCry_ <= 0) wrestCry_ = 0.9f, s.feel(w, S_STRETCH, 0.55f, -1, hand, k->side ? P_ARM_R : P_ARM_L), s.say(w, Topic::Mine, 0.7f, fx), fx.play(Snd::Creak, hand, 0.4f, 1.3f), fx.haptic(0.5f, 1);
    wrestCry_ -= 1.f / 60;
    if (wrestT_ < 1.1f + 0.9f * w.e.mind.trait[VIGOUR]) return false;
    wrestT_ = 0, w.gifted = -1;
    s.severArm(w, k->side, 0.90f, 1, fx), fx.play(Snd::Rip, hand, 0.9f, 1.1f), fx.haptic(1, 2);
    w.e.mind.handWhy = S_TEAR, w.e.mind.trust = clampf(w.e.mind.trust - 0.6f, -1, 1), w.e.mind.belief[B_HAND_CRUEL] = sat(w.e.mind.belief[B_HAND_CRUEL] + 0.3f);
    return true;
}
// Something handed out by an icon: crumbs, food, a new sleeve.
void Game::takeOut(Touch& t, int kind, Fx& fx) {
    Held h;
    h.kind = kind, h.finger = t.id;
    int& stock = kind == 11 ? needles : kind == 12 ? blades : kind == 13 ? putties : kind == 14 ? leads : kind == 15 ? bales : kind == 17 ? chips : mikans;
    if (kind == 5 || kind == 6) {
        float& jar = kind == 5 ? jarWhite : jarBlack;
        if (jar < 0.05f) return;
        h.ml = std::min(jar, 2.5f), jar -= h.ml;
    } else if (kind == 7 || kind == 8) {                   // opened once, it is shared out into little cups
        int &whole = kind == 7 ? noodles : drinks, &cups = kind == 7 ? cupsN : cupsD;
        if (cups <= 0) { if (whole <= 0) return; whole--, cups = CUPS, fx.play(kind == 7 ? Snd::Rip : Snd::Click, ear, 0.4f, 1.3f); }
        cups--, h.ml = CUP_ML;
    }
    else if (kind == 9) { if (coats.empty()) return; h.pattern = coats.back(), coats.pop_back(); }
    else if (stock <= 0) return;
    t.role = Touch::Grab, t.lifted = true;
    vec3 o, d;
    ray(t.p, o, d);
    h.dist = h.reach = clampf(focus_ * 0.85f, 0.14f, 0.45f);
    h.at = o + d * h.dist;
    if (kind >= 11) {                                      // from now on it is a thing like any other
        stock--;
        Thing& k = stage().put(kind == 11 ? Thing::Needle : kind == 12 ? Thing::Blade : kind == 13 ? Thing::Putty : kind == 14 ? Thing::Lead : kind == 15 ? Thing::Bale : kind == 17 ? Thing::Chip : Thing::Mikan, h.at);
        k.held = true, h.kind = 10, h.id = k.id, h.q = axisAngle({0, 0, 1}, -0.5f), held = h;
        if (kind == 15 || kind == 16) held.q = {};
        fx.play(kind == 13 || kind == 16 ? Snd::Squish : kind == 15 ? Snd::Cloth : Snd::Needle, h.at, 0.5f, kind == 11 ? 1.1f : kind == 14 ? 1.5f : 0.8f), fx.haptic(0.3f);
        return;
    }
    held = h;
    fx.play(kind == 9 ? Snd::Card : Snd::Pour, h.at, 0.35f, 1.3f), fx.haptic(0.25f);
}

// ------------------------------------------------------------------------------------------------- carrying
void Game::carry(float dt, Fx& fx) {
    if (!held.kind) return;
    if (held.kind == 18) { podCarry(dt, fx); return; }
    Stage& s = stage();
    Touch* f = finger(held.finger);
    Actor* a = held.kind == 1 ? s.find(held.id) : nullptr;
    if (!f || (held.kind == 1 && !a)) { drop({}, fx); return; }
    held.t += dt;
    if (held.kind == 1) handled_ = held.t, rough_ = held.t <= dt * 1.5f ? 0.f : approach(rough_, 0, 0.12f, dt);
    Touch* g = held.second >= 0 ? finger(held.second) : nullptr;
    if (held.second >= 0 && !g) held.second = -1, held.mode = Held::None;
    held.close = approach(held.close, g ? 1.f : 0.f, 9, dt);
    vec2 p = f->p;
    if (g) p = lerp(f->p, (f->p + g->p) * 0.5f, held.close * 0.6f);
    vec3 o, d, foot{};
    ray(p, o, d);
    float t = 0;
    int zone = g ? Z_AIR : zoneFor(o, d, t, foot);
    if (atHome() && buttonAt(p) == B_BIN) zone = Z_SCRAP, t = held.reach;
    if (held.kind == 1 && zone == Z_SCRAP && !a->e.dead) zone = Z_AIR;      // only the dead go into the bin
    if (zone == Z_BOARD && (held.kind != 1 || a->e.volume < 0.5f || onBoard(s))) zone = Z_AIR;
    if (held.kind != 1 && (zone == Z_CARTON || zone == Z_TABLE || zone == Z_TRAY || zone == Z_PRESS || zone == Z_LIFT)) zone = Z_AIR;
    if (const Actor* two = held.kind == 1 ? stage().find(held.id) : nullptr; two && two->fused >= 0 && (zone == Z_CARTON || zone == Z_TRAY || zone == Z_LIFT || zone == Z_BOARD || zone == Z_POD)) zone = Z_AIR;      // there is no room for two
    if (zone == Z_CARTON && (carton.shut || carton.arrive < 1 || (packed() >= BOX_SIZE))) zone = Z_AIR;
    if (zone != held.zone) { held.zone = zone; if (zone != Z_AIR) fx.haptic(0.12f); }
    const bool home_ = atHome();
    // over the icon of the other place the hand goes there with what it holds
    if (const int over = buttonAt(p); over != B_DESK && over != B_HOUSE && over != B_HOME) hover_ = 0;
    else if (hover_ += dt; hover_ > 0.30f && hover_ - dt <= 0.30f) press(over, fx);
    // It stays where it was taken hold of: never drawn toward the eye, only kept from sinking into what lies below.
    float near = held.reach;
    if (const float k = zone == Z_AIR ? overCarton(o, d) : -1; k > 0) near = std::max(0.10f, std::min(near, k - 0.035f));      // shut or full: in front of it, not behind
    vec3 side;
    const float hits = under(o, d, std::max(near + 0.40f, 1.3f), side);
    if (hits > 0) near = std::max(0.06f, std::min(near, hits - 0.030f / std::max(0.25f, -dot(d, side))));
    // ---- scrubbing: quick strokes back and forth press it down onto whatever lies under the finger
    float speed = length(f->v);
    held.turnT -= dt;
    if (held.turnT < 0) held.turns = 0;
    if (speed > 0.55f) {
        vec2 dir = f->v * (1 / speed);
        if (dot(dir, held.dir) < -0.3f && length(held.dir) > 0.5f) held.turns++, held.turnT = 0.45f;
        if (length(held.dir) < 0.5f || dot(dir, held.dir) < 0.2f) held.dir = dir;
    }
    float floorT = -1;
    if (held.kind == 1 && !g && (zone == Z_AIR || zone == Z_PAPER || zone == Z_TABLE) && hits > 0 && side.y > 0.8f && d.y < -0.06f) floorT = hits + 0.0274f / d.y;
    bool press = held.turns >= 2 && held.turnT > 0 && floorT > 0 && floorT < 1.1f;
    if (press) zone = held.zone = Z_AIR == zone ? Z_AIR : zone, t = floorT;
    float want = zone != Z_AIR || press ? t : near;
    held.dist = approach(held.dist, want, held.t < 0.25f ? 11 : home_ ? 24 : 15, dt);
    held.raise = approach(held.raise, zone == Z_TRAY ? 0.070f : press || zone != Z_AIR ? 0.f : 0.006f, 12, dt);
    if (len2(vec3{tremor_.x, tremor_.y, 0}) > 1e-9f) ray(p + tremor_ * (g ? 0.5f : 1.f), o, d);          // an empty stomach
    vec3 at = o + d * held.dist + vec3{0, held.raise, 0};
    if (home_ || s.podThere) {                             // it is shown where it will stand, beside the jar and not in it; above the little room, whose lid is up
        const vec3 lid = s.podPoint({0, POD_H.y + 0.050f, 0});
        held.aside = lerp(held.aside, zone == Z_POD ? lid - (o + d * t) : home_ && zone == Z_PAPER && !press ? vec3{foot.x, 0, foot.z} - vec3{(o + d * t).x, 0, (o + d * t).z} : vec3{}, 1 - std::exp(-20 * dt));
        at += held.aside;
        if (zone == Z_POD) s.podLid = std::max(s.podLid, 0.25f);
    }
    vec3 was = held.at;
    held.at = at;
    vec3 v = (at - was) / dt;
    vec3 dv = v - held.vel;
    held.vel = held.vel + dv * (1 - std::exp(-20 * dt));
    // ---- how it is turned
    quat face = upright(at, cam.pos);
    quat front = fromMat({{cam.right, cam.up, -cam.fwd}});
    if (home_ && eye_.pitch < -0.9f) face = front;
    quat q = zone == Z_AIR && !press ? slerp(face, front, 0.75f) : face;
    if (zone == Z_CARTON) q = fromMat({{STAND.c[0], -STAND.c[2], STAND.c[1]}});
    float lean = clampf(-f->v.x * 0.16f, -0.5f, 0.5f), nod = clampf(f->v.y * 0.10f, -0.35f, 0.35f);
    if (!press && zone != Z_CARTON) q = q * axisAngle({0, 0, 1}, lean) * axisAngle({1, 0, 0}, nod);
    held.q = slerp(held.q, q, 1 - std::exp(-13 * dt));
    if (held.kind == 1) {
        phys::Body& b = s.phys.bodies[size_t(a->body)];
        b.held = true, b.grip = lerp(b.grip, home_ && zone != Z_AIR && !press && !g ? vec3{} : held.grip, 0.2f), b.target = at, b.targetQ = held.q, b.wake();
        if (leap_) b.p = b.p0 = at - rotate(held.q, b.grip), b.q = b.q0 = held.q, b.v = b.w = {}, leap_ = false;
        b.through = !home_ || zone == Z_TANK || home.storeyOf(s.boxOf(*a).c) >= 0 || length(b.p) > 1.2f || s.inPod(b.p, 0.030f);      // in and out by the open side, never through closed glass
        // left behind at a jar or a pane while the finger went on: the hand lifts it over
        held.stuck = home_ && zone != Z_GLASS && length(b.p + rotate(b.q, b.grip) - at) > 0.035f ? held.stuck + dt : std::max(0.f, held.stuck - 2 * dt);
        b.lifted = home_ && (b.lifted ? held.stuck > 0 : held.stuck > 0.10f);
        held.stuck = std::min(held.stuck, 0.25f);
        b.holdForce = press ? 5.f : 4.f, b.holdTorque = press ? 0.25f : 0.10f, b.holdRate = 30, b.holdRateQ = 16;
        shown_ = held.id, shownT_ = 2;
        // so near to being shipped: whoever takes that away again has broken a promise
        if (zone == Z_CARTON) held.hope = std::min(1.f, held.hope + dt * 1.3f);
        // how it is held stays in the flesh
        a->e.mind.hold(dt, length(v), length(dv) / dt);
        // tossed about
        held.shakeT -= dt;
        if (length(dv) / dt > 28 && held.shakeT < 0 && !press) held.shakeT = 0.4f, rough_ += 0.4f, s.feel(*a, S_SHAKE, sat(length(dv) / dt / 90)), a->a.reel = std::min(1.f, a->a.reel + 0.3f);
        rubbing(*a, dt, fx);
        // Whoever is beside itself with fear works its way out between the fingers; blood and sweat help it. One feels it coming.
        const mind::Mind& m = a->e.mind;
        const float res = m.resistance(), slick = 0.55f + 0.5f * sat(a->e.bleeding()) + 0.3f * m.phys[TEARS] + 0.4f * m.phys[SWEAT];
        const mind::Mind::Nerve nv = m.nerve();
        const float zeal = m.out() || m.ordeal.rules() ? 0.f : nv == mind::Mind::Nerve::Freeze || nv == mind::Mind::Nerve::GiveUp ? 0.25f : 1.f;
        if (!g && !press && held.t > 0.8f && res > 0.62f) a->wriggle += dt * (res - 0.60f) * 0.75f * slick * zeal;
        else a->wriggle = std::max(0.f, a->wriggle - dt * (g ? 0.4f : 0.12f));
        if (a->wriggle > 0.45f) {
            const float k = smooth(0.45f, 1, a->wriggle);
            b.target.y -= 0.011f * k, b.grip.y = lerp(b.grip.y, held.grip.y + 0.010f, 0.3f * k);
            if (why.builds(dt * (2 + 9 * k))) fx.haptic(0.10f + 0.30f * k, 0);
            if (why.builds(dt * 2.5f * k)) fx.play(Snd::Squish, at, 0.2f + 0.2f * k, rng.range(1.2f, 1.5f));
        }
        if (a->wriggle >= 1) {
            fx.play(Snd::Squish, at, 0.6f, 1.3f), fx.play(Snd::Swish, at, 0.3f, 1.4f), fx.haptic(0.8f, 1);
            a->a.utter(Voice::Effort, 0.9f);
            a->wriggle = 0;
            drop(cam.right * rng.range(-0.45f, 0.45f) + vec3{0, 0.30f, 0} + cam.fwd * rng.range(0.15f, 0.40f), fx);
            f->role = Touch::Idle;
            // and then only away
            will::Offer run;
            run.deed = will::D_FLEE, run.at = s.refuge(*a, cam.pos), run.reach = 0.03f, run.value = 1;
            a->will.begin(run), a->think = 2.5f, a->bolted = s.site == FACTORY;
            s.tell(S_ESCAPED, at, 0.5f, 0.5f, a->e.id, a->e.id);
            return;
        }
    } else if (held.kind == 2 || held.kind == 3 || held.kind == 10) {
        int bi = -1;
        if (held.kind == 2) { if (Bit* b = s.bit(held.id)) bi = b->body; } else if (held.kind == 10) { if (Thing* k = s.thing(held.id)) bi = k->body; } else if (Loose* l = s.looseSleeve(held.id)) bi = l->body;
        if (bi < 0) { held = {}; return; }
        phys::Body& b = s.phys.bodies[size_t(bi)];
        if (leap_) b.p = b.p0 = at, b.v = b.w = {}, leap_ = false;
        b.held = true, b.grip = {}, b.target = at, b.targetQ = held.q, b.holdForce = 2, b.holdTorque = 0.03f, b.mask = 1, b.through = true, b.lifted = home_ && length(b.p - at) > 0.035f, b.wake();
    }
    if (!g && held.t > 0.15f) edgePan(f->p, dt);
    if (g && held.kind == 1) twoHands(dt, fx);
    if (a && held.mode != Held::Pull && held.kind) a->stretch = approach(a->stretch, 0, 14, dt), a->neck = approach(a->neck, 0, 11, dt), a->tug = held.mode == Held::Coat ? a->tug : approach(a->tug, 0, 8, dt);      // rubber springs back
}

// Crumbs come off where rubber meets paper, wood or steel.
void Game::rubbing(Actor& a, float dt, Fx& fx) {
    Stage& s = stage();
    Eraser& e = a.e;
    // it is rubbed on the edge it is tilted to
    vec3 f = s.restToWorld(a, {0, e.lo.y, 0});
    for (int i = 0; i < 4; i++) {
        vec3 c = s.restToWorld(a, {i & 1 ? e.hi.x : e.lo.x, e.lo.y, i & 2 ? e.hi.z : e.lo.z});
        if (c.y < f.y) f = c;
    }
    float ground = floorAt(f);
    bool paper = atHome() && sheet_ > 0.5f && std::fabs(f.x - SHEET.x) < 0.148f && std::fabs(f.z - SHEET.z) < 0.105f && ground < -0.1f;
    float v = length(vec2{held.vel.x, held.vel.z});
    bool on = held.turns >= 2 && f.y - ground < 0.0045f && v > 0.12f;
    held.rub = on ? held.rub + dt : 0;
    if (!on) return;
    float dist = v * dt, mm = dist * (paper ? 1.35f : 0.9f);
    float before = e.volume;
    float ml = e.abrade(mm * (1.3f - 0.6f * e.tough)) * CRUMB_BULK;
    if (e.volume != before) s.refit(a), s.phys.bodies[size_t(a.body)].held = true;
    // graphite is on the right half of the sheet
    bool black = paper && f.x > SHEET.x;
    int n = int(dist * 90) + (a.e.mind.why.due(std::fmod(dist * 90, 1.f)) ? 1 : 0);
    for (int i = 0; i < n; i++)
        s.fluids.emit(f + vec3{a.e.mind.why.range(-0.012f, 0.012f), 0.001f, a.e.mind.why.range(-0.006f, 0.006f)}, held.vel * a.e.mind.why.range(-0.1f, 0.45f) + vec3{a.e.mind.why.range(-0.1f, 0.1f), a.e.mind.why.range(0.05f, 0.35f), a.e.mind.why.range(-0.1f, 0.1f)}, a.e.mind.why.range(0.0005f, 0.0010f), black ? 3 : 2, e.id);
    Crumbs* heap = nullptr;
    for (Crumbs& c : s.crumbs) if (c.black == black && !c.food && length(c.p - vec3{f.x, ground, f.z}) < 0.05f) heap = &c;
    if (!heap) s.crumbs.push_back({{f.x, ground, f.z}, 0.021f, black, 0}), heap = &s.crumbs.back(), heap->rubbed = true;
    heap->ml += ml;
    heap->p = lerp(heap->p, vec3{f.x, ground, f.z}, 0.02f);
    if (a.e.mind.why.builds(dt * 3)) s.feel(a, S_RUBBED, sat(0.35f + v * 0.5f), -1, f, P_BASE);
    if (a.e.mind.why.builds(dt * 14)) fx.play(Snd::Rub, f, 0.25f + 0.25f * sat(v), rng.range(0.9f, 1.15f));
    fx.haptic(0.22f);
    if (e.bleeding() > 0.05f && a.e.mind.why.builds(dt * 12)) s.fluids.shed(e.id, f, {0, 1, 0}, 0.01f, 0.010f, 1, {0.02f, 0, 0.03f, 0}, std::atan2(held.vel.z, held.vel.x), 0.35f);
    if (s.site == FACTORY && !a.escapee && a.e.mind.why.builds(dt * 0.5f)) s.misdeeds.push_back({4, 0.25f, f});
    e.dirt = sat(e.dirt + (black ? 0.05f : 0.f) * dt), e.wear = sat(e.wear + 0.01f * dt);
    if (e.dead && !a.order.left) a.order = {};
}

// ------------------------------------------------------------------------------------------- the other hand
void Game::secondHand(Touch& t, Fx& fx) {
    Actor* a = stage().find(held.id);
    Touch* f = finger(held.finger);
    if (!a || !f) return;
    held.second = t.id, held.b0 = t.p, held.force = 0, held.holdT = held.breakT = held.feelT = 0, held.creakT = 0;
    vec2 g = t.p - f->p;
    held.gap0 = held.gap = std::max(length(g), 0.02f), held.axis = g * (1 / held.gap0);
    // which part of it lies under the second finger?
    float best = 0.050f;
    int side = -1;
    vec3 o, d;
    ray(t.p, o, d);
    phys::Box trunk = stage().boxOf(*a);
    bool onBody = phys::rayBox(o, d, trunk) > 0;
    for (int k = 0; k < 2 && !onBody; k++) {
        if (a->e.arm[size_t(k)].cut < 0.25f) continue;
        vec2 w, e;
        if (!project(a->arms[k].w, w) || !project(a->arms[k].e, e)) continue;
        // distance to the forearm, on the screen
        vec2 s = w - e, r = t.p - e;
        float dw = length(r - s * clampf(dot(r, s) / std::max(dot(s, s), 1e-6f), 0, 1.25f));
        if (dw < best) best = dw, side = k;
    }
    bool firm = site_ == FACTORY && f->p.x > 0 && held.at.x > 0.30f;       // the last test, beside the box: with everything on
    held.side = std::max(side, 0);
    held.mode = side >= 0 && !firm ? Held::Arm : a->e.naked() || firm ? Held::Pull : Held::Coat;
    stage().feel(*a, S_TOUCH, 0.8f, -1, held.at);
    a->e.mind.cueTrace[C_TWO_FINGERS] = 1;
    fx.haptic(0.2f);
}
void Game::twoHands(float dt, Fx& fx) {
    Stage& s = stage();
    Actor* a = s.find(held.id);
    Touch *f = finger(held.finger), *g = finger(held.second);
    if (!a || !f || !g) return;
    Eraser& e = a->e;
    const float depth = std::max(dot(held.at - cam.pos, cam.fwd), 0.1f), far = depth;
    // fingers count by the way they travel on the glass, however far away it is held
    float gap = length(g->p - f->p), scale = std::min(2 * cam.tanX / aspect() * depth, 0.155f);
    float was = held.gap;
    held.gap = gap;
    held.jerk = approach(held.jerk, std::max(0.f, (gap - was) / dt) * scale, 12, dt);
    float pull = (gap - held.gap0) * scale;               // metres in the hand
    held.feelT -= dt, held.creakT -= dt;
    // a slow finger that goes nowhere in particular is a caress
    float slide = length(g->v);
    if (std::fabs(pull) < 0.0022f && slide > 0.02f && slide < 0.55f && g->travel > 0.05f) {
        if (held.feelT < 0) held.feelT = 0.45f, s.feel(*a, S_STROKE, 0.8f, -1, held.at), s.tended(*a, Care::Stroke, 1, fx), fx.play(Snd::Swish, held.at, 0.10f, 1.5f), fx.haptic(0.08f), shown_ = a->e.id, shownT_ = 3;
        return;
    }
    if (pull < -0.0015f) {                                 // squeezing
        float k = sat(-pull / 0.010f);
        a->stretch = -0.10f * k;
        if (held.feelT < 0) held.feelT = 0.35f, rough_ += 0.5f * k, s.feel(*a, S_SQUEEZE, k, -1, held.at, P_BELLY), fx.haptic(0.2f + 0.3f * k), fx.play(Snd::Squish, held.at, 0.15f + 0.2f * k, 0.9f);
        return;
    }
    pull = std::max(pull, 0.f);
    if (held.mode == Held::Coat) {
        // friction first, then it slips
        const float dear = e.sleeve.pattern == a->dear.cloth && !e.dead && e.hands() ? a->dear.ofCloth : 0.f;      // this one it does not let go of so easily
        float slip = std::max(0.f, pull * 1000 - 2.0f - 6 * dear) * (0.75f + 0.5f * e.sleeve.loose) * (1 - 0.35f * dear);
        if (dear > 0.3f && pull > 0.0008f) {
            a->order = {Act::Grip, s.restToWorld(*a, {0, 38, 9}), 1.5f, 0.2f}, a->wear = Mien::Bawling, a->wearT = 0.4f;
            if (a->speaking <= 0 && a->e.mind.why.builds(dt * 0.9f)) s.say(*a, Topic::DearTaken, 0.9f, fx, -1, 2);
        }
        a->tug = pull > 0.0008f ? 1.f : a->tug;
        if (pull > 0.0008f && held.feelT < 0) held.feelT = 0.30f, s.feel(*a, S_SLEEVE_TUG, sat(0.4f + slip / 20), -1, held.at), fx.haptic(0.18f);
        if (e.sleeve.wet > 0.3f && slip > 8 * nature::paper(e.sleeve.wet) + 2 && a->e.mind.why.builds(dt * 5 * e.sleeve.wet)) e.sleeve.torn = sat(e.sleeve.torn + 0.06f), e.sleeve.lost = std::min(e.sleeve.lost + 1.f, 16.f), fx.play(Snd::Rip, held.at, 0.35f, 0.8f), fx.haptic(0.12f);      // soaked cardboard comes away in the fingers
        float target = -std::min(slip, 40.f), before = e.sleeve.shift;
        e.sleeve.shift = std::min(e.sleeve.shift, approach(e.sleeve.shift, target, 18, dt));
        if (before - e.sleeve.shift > 0.25f && held.creakT < 0) held.creakT = 0.12f, fx.play(Snd::SleeveSlide, held.at, 0.5f, rng.range(0.9f, 1.2f));
        if (e.sleeve.shift < -24) {
            if (Loose* l = s.strip(*a, fx, true)) {
                step(*a, G_STRIP, fx);
                fx.haptic(0.6f, 1);
                phys::Body& b = s.phys.bodies[size_t(l->body)];
                b.v = cam.right * (sgn(g->p.x - f->p.x) * 0.25f) + vec3{0, -0.2f, 0};
            }
            held.second = -1, held.mode = Held::None, g->role = Touch::Idle;
        }
        return;
    }
    if (held.mode == Held::Arm) {
        const float hold = 9 + 13 * e.tough;               // newtons an arm holds
        if (a->sly > 0.05f && pull > 0.0010f) unmask(*a, fx);     // the hand comes away from what it was hiding
        held.force = pull * 2600;
        a->order = {Act::Reach, cam.pos + cam.right * ((g->p.x / aspect() * 2 - 1) * cam.tanX * far) + cam.up * ((1 - g->p.y * 2) * cam.tanX / aspect() * far) + cam.fwd * (far - 0.006f), 1.4f, 0.2f};
        if (held.feelT < 0 && held.force > 2) held.feelT = 0.3f, s.feel(*a, S_STRETCH, sat(held.force / hold), -1, held.at, held.side ? P_ARM_R : P_ARM_L), fx.haptic(0.2f + 0.3f * sat(held.force / hold));
        if (held.force > hold) {
            held.breakT += dt;
            if (held.breakT > 0.10f) {
                s.severArm(*a, held.side, why.range(0.06f, 0.35f), 0, fx);
                held.second = -1, held.mode = Held::None, g->role = Touch::Idle;
            }
        } else held.breakT = 0;
        return;
    }
    // ---- a straight pull along the body
    float limit = (PULL_BREAK_BASE + PULL_BREAK_SPAN * e.pull) * (1 - 0.8f * e.damage()) * (1 - 0.35f * e.crack);
    held.force = pull * 3600;
    float k = held.force / limit;
    vec3 end = s.worldToRest(*a, cam.pos + cam.right * ((g->p.x / aspect() * 2 - 1) * cam.tanX * depth) + cam.up * ((1 - g->p.y * 2) * cam.tanX / aspect() * depth) + cam.fwd * depth);
    a->neckY = clampf(end.y < 35 ? 20.f : 41.f, 14, 46);
    a->stretch = 0.055f * std::min(held.force / 30, 2.2f) / nature::stiffens(10 + 45 * e.mind.phys[WARMTH]) + 0.05f * sat(k), a->neck = 0.55f * smooth(0.55f, 1, k);
    if (held.force > 3 && held.feelT < 0) held.feelT = 0.34f, s.feel(*a, S_STRETCH, sat(0.25f + 0.75f * k), -1, held.at, P_BELLY);
    if (held.force > 6 && held.creakT < 0) held.creakT = lerp(0.35f, 0.12f, sat(k)), fx.play(Snd::Creak, held.at, 0.15f + 0.4f * sat(k), 0.8f + 0.6f * sat(k));
    fx.haptic(0.10f + 0.35f * sat(k));
    if (held.force >= PULL_PASS_N && k < 1) {
        held.holdT += dt;
        if (held.holdT > 0.5f && e.seenPull < 0) {
            e.seenPull = sat(e.pull + 0.02f * why.normal());
            step(*a, G_PULL, fx);
            fx.play(Snd::Accept, held.at, 0.35f, 1.3f), fx.haptic(0.6f, 1);
            s.feel(*a, S_SHIP_HINT, 0.7f);
        }
    }
    if (k >= 1) {
        held.breakT += dt;
        if (held.breakT > 0.09f) tear(*a, sat(0.25f * (k - 1) + 1.6f * held.jerk), fx);
    } else held.breakT = 0;
}
// It gives way: a corner, an end, or half of it, depending on how brutally it was pulled.
void Game::tear(Actor& a, float violence, Fx& fx) {
    Stage& s = stage();
    Eraser& e = a.e;
    e.seenPull = std::min(e.seenPull < 0 ? 1.f : e.seenPull, sat(std::min(e.pull, (PULL_PASS_N - PULL_BREAK_BASE) / PULL_BREAK_SPAN - 0.01f)));
    float share = clampf(a.e.mind.why.range(0.035f, 0.085f) + 0.26f * violence * violence, 0.03f, 0.40f);
    vec3 n = normalize(vec3{a.e.mind.why.due(0.5f) ? a.e.mind.why.range(0.35f, 0.9f) : a.e.mind.why.range(-0.9f, -0.35f), -a.e.mind.why.range(0.55f, 1.1f), a.e.mind.why.range(-0.25f, 0.25f)});
    // slide the plane inward until the wanted share lies beyond it
    float lo = -60, hi = 60;
    for (int i = 0; i < 18; i++) {
        float mid = (lo + hi) / 2;
        int out = 0, all = 0;
        for (int x = 0; x < 8; x++) for (int y = 0; y < 18; y++) for (int z = 0; z < 4; z++) {
            vec3 p{(float(x) + 0.5f) * 3.75f - 15, (float(y) + 0.5f) * 3.89f, (float(z) + 0.5f) * 4 - 8};
            if (!e.holds(p)) continue;
            all++, out += dot(n, p) > mid;
        }
        (float(out) > share * float(std::max(all, 1)) ? lo : hi) = mid;
    }
    s.sever(a, n, hi, 0, fx), glove = sat(glove + 0.12f + 0.4f * share);
    shake_ = std::min(1.f, shake_ + 0.5f);
    held.second = -1, held.mode = Held::None, held.force = 0;
    for (Touch& t : touches) if (t.role == Touch::Second) t.role = Touch::Idle;
}

// ------------------------------------------------------------------------------------------------ letting go
void Game::putDown(Actor& a, vec3 foot, float yaw, float dur, int then, Fx* fx) {
    Stage& s = stage();
    if (fx && then != Z_PRESS && handled_ > 1.0f && rough_ < 0.15f && a.e.mind.grip > 0.45f) s.tended(a, Care::Gentle, sat(handled_ / 4), *fx);
    phys::Body& b = s.phys.bodies[size_t(a.body)];
    Slide k;
    k.id = a.e.id, k.q0 = b.q, k.q1 = axisAngle({0, 1, 0}, yaw), k.t = 0, k.dur = dur, k.then = then;
    if (then == Z_CARTON) boxSlot(a.slot, foot, k.q1);
    k.from = b.p, k.to = foot + rotate(k.q1, (a.e.centre() - vec3{0, then == Z_CARTON ? 0 : a.e.lo.y, 0}) * 0.001f) + (then == Z_CARTON ? vec3{} : vec3{0, 0.0006f, 0});
    if (then == Z_CARTON) {                                // in over the open side; whoever is behind the carton first goes up and over its edge
        const vec3 up = STAND.c[1], over = k.to + up * 0.070f;
        if (dot(k.from - STAND_AT, up) < 0.012f) k.via[k.vias++] = STAND_AT - STAND.c[2] * 0.105f + up * 0.060f, k.dur *= 1.8f;
        k.via[k.vias++] = over;
    }
    std::erase_if(slides_, [&](const Slide& q) { return q.id == a.e.id; });
    slides_.push_back(k);
    a.held = false;
}
void Game::slides(float dt, Fx& fx) {
    Stage& s = stage();
    for (size_t i = 0; i < slides_.size(); i++) {
        Slide& k = slides_[i];
        Actor* a = s.find(k.id);
        if (!a || a->held) { slides_.erase(slides_.begin() + long(i--)); continue; }
        phys::Body& b = s.phys.bodies[size_t(a->body)];
        k.t += dt / k.dur;
        float t = smooth(0, 1, k.t);
        vec3 up = k.then == Z_CARTON ? STAND.c[1] : vec3{0, 1, 0}, way = k.to - k.from;
        // sideways first, then down (or up first): nobody below is run over
        float rise = dot(way, up), ta = smooth(0, 0.60f, k.t), tb = smooth(0.35f, 1, k.t);
        if (rise > 0) std::swap(ta, tb);
        vec3 to = k.from + (way - up * rise) * ta + up * (rise * tb);
        if (k.vias) {
            const float u = sat(k.t) * float(k.vias + 1);
            const int i = std::min(int(u), k.vias);
            to = lerp(i ? k.via[i - 1] : k.from, i < k.vias ? k.via[i] : k.to, smooth(0, 1, u - float(i)));
        }
        b.held = true, b.through = true, b.grip = {}, b.target = to, b.targetQ = slerp(k.q0, k.q1, t), b.holdForce = 5, b.holdTorque = 0.2f, b.holdRate = 40, b.holdRateQ = 30, b.mask = k.t < 0.7f ? 0 : 1, b.lifted = atHome() && k.then == Z_PAPER && k.t < 0.7f, b.wake();       // lifted over the heads of the others
        if (k.t < 1.12f) continue;
        a->thrown = 0;
        if (k.then == Z_CARTON) {
            // lies in its slot, held by the walls: it may still wriggle
            b.target = k.to, b.targetQ = k.q1, b.holdForce = 0.9f, b.holdTorque = 0.012f, b.holdRate = 20, b.holdRateQ = 9, b.mask = 0, b.through = false;
            if (length(b.p - k.to) > 0.012f) b.p = b.p0 = k.to, b.q = b.q0 = k.q1, b.v = b.w = {};      // nothing may keep it from getting there
        } else b.held = false, b.v = b.w = {};
        fx.play(k.then == Z_CARTON || k.then == Z_TRAY ? Snd::Card : Snd::Tap, k.to, 0.35f, rng.range(0.9f, 1.1f)), fx.haptic(0.2f, 1);
        slides_.erase(slides_.begin() + long(i--));
    }
}
void Game::drop(vec3 vel, Fx& fx) {
    Stage& s = stage();
    // a thing let go over the desk stays where it was shown; it does not fly on
    int thing = -1;
    if (held.kind == 2) { if (Bit* b = s.bit(held.id)) thing = b->body; } else if (held.kind == 3) { if (Loose* l = s.looseSleeve(held.id)) thing = l->body; } else if (held.kind == 10) { if (Thing* k = s.thing(held.id)) thing = k->body; }
    if (thing >= 0) {
        phys::Body& b = s.phys.bodies[size_t(thing)];
        b.lifted = false;
        if (held.zone == Z_PAPER && length(vel) < 1.2f) vel = {}, b.w = {}, b.p.x = held.at.x, b.p.z = held.at.z;
    }
    if (held.kind == 18 && s.podBody >= 0) {               // from now on it is heavy: it falls, topples, slides on as fast as the hand moved it
        phys::Body& b = s.phys.bodies[size_t(s.podBody)];
        b.held = false, b.v = clampLen(b.v, 3.4f), b.w = clampLen(b.w, 14), b.wake(), podShown_ = 2.5f;
        held = {};
        return;
    }
    if (held.kind == 1) {
        if (Actor* a = s.find(held.id)) {
            phys::Body& b = s.phys.bodies[size_t(a->body)];
            a->held = false, a->tug = 0, a->stretch = a->neck = 0;
            a->place = s.site == PIT ? AT_PIT : s.site == HOME ? AT_HOME : AT_LOOSE;
            b.held = b.lifted = false, b.v = vel, b.wake();
            if (a->e.sleeve.shift < 0 && a->e.sleeve.shift > -20) a->e.sleeve.shift *= 0.5f;
            s.feel(*a, S_RELEASED, 0.6f);
        }
    } else if (held.kind == 2) {
        if (Bit* b = s.bit(held.id)) b->held = false, s.phys.bodies[size_t(b->body)].held = false, s.phys.bodies[size_t(b->body)].v = vel;
    } else if (held.kind == 3) {
        if (Loose* l = s.looseSleeve(held.id)) l->held = false, s.phys.bodies[size_t(l->body)].held = false, s.phys.bodies[size_t(l->body)].v = vel;
    } else if (held.kind == 10) {
        if (Thing* k = s.thing(held.id)) k->held = false, s.phys.bodies[size_t(k->body)].held = false, s.phys.bodies[size_t(k->body)].v = vel, s.phys.bodies[size_t(k->body)].wake();
    } else if (held.kind == 5) jarWhite += held.ml;
    else if (held.kind == 6) jarBlack += held.ml;
    else if (held.kind == 7) cupsN++;
    else if (held.kind == 8) cupsD++;
    else if (held.kind == 9) coats.push_back(held.pattern);
    (void)fx;
    held = {};
}
// A dead one goes into the bin. Those who see it do not forget it.
// Under its skin, in the back, where its arms do not reach. It hurts, and it never likes it.
void Game::implant(int thing, Actor& w, Fx& fx) {
    Stage& s = stage();
    Thing* k = s.thing(thing);
    if (!k || w.tour.gps) return;
    s.removeBody(k->body), std::erase_if(s.things, [&](const Thing& q) { return q.id == thing; });
    Mind& m = w.e.mind;
    w.tour.gps = true;
    const vec3 rest{2, 24, -8}, at = s.restToWorld(w, rest);
    w.e.gouge(rest, 1.1f, true), s.refit(w);
    s.fluids.ooze(w.e.id, w.tile, rest, {0, 0, -1}, 2.2f, 2, {0.30f, 0, 0, 0}), s.fluids.spray(at, body::dirWorld(w.g, {0, 0.1f, -1}), 0.35f, 0.7f, 9, 0.0008f, 0, w.e.id);
    s.feel(w, S_STABBED, 0.55f, -1, at), m.handWhy = S_PINNED, m.trust = clampf(m.trust - 0.10f, -1, 1), m.stress += 4, s.befalls(w, says::Tide::HTag, 0.9f);
    s.say(w, Topic::GpsIn, 0.9f, fx), w.order = {Act::RubSpot, at, 1.3f, 2.5f};
    fx.play(Snd::Needle, at, 0.8f, 0.8f), fx.play(Snd::Squish, at, 0.3f, 1.5f), fx.haptic(0.7f, 1);
    shown_ = w.e.id, shownT_ = 4;
}
// Where those with a transmitter in them are: from above, he in the middle, ahead is up. Whoever is dead sends nothing.
void Game::radar(SceneView& v, float x, float y, float r, float alpha) {
    struct Blip { vec3 p; bool trouble; };
    std::vector<Blip> b;
    for (Stage* s : {&factory, &pit, &home}) {
        for (auto& a : s->actors) if (a->tour.gps && !a->e.dead) b.push_back({s->foot(*a) + ORIGIN[s->site], a->e.blood < 0.55f || a->e.bleeding() > 0.15f});
        for (auto& a : s->rovers) if (a->tour.gps && !a->e.dead) b.push_back({a->tour.at, a->tour.leg == life::Tour::Prey || a->tour.leg == life::Tour::Down || a->tour.leg == life::Tour::Lost || a->e.blood < 0.55f});
    }
    float far = 1;
    for (const Blip& q : b) far = std::max(far, std::hypot(q.p.x - seen_.p.x, q.p.z - seen_.p.z));
    far = std::pow(2.f, std::ceil(std::log2(far * 1.05f)));
    quad(v, 1, x - r, y - r, 2 * r, 2 * r, {0.02f, 0.03f, 0.03f, 0.62f * alpha}, {r, 0, 0, 0});
    for (float k : {1.f, 0.5f}) quad(v, 1, x - r * k, y - r * k, 2 * r * k, 2 * r * k, {0.90f, 0.88f, 0.82f, 0.22f * alpha}, {r * k, 1.6f, 0, 0});
    icon(v, Icon::Up, x, y, 26, {0.90f, 0.88f, 0.82f, alpha});
    number(v, lround(far), x + r * 0.72f, y - r * 0.82f, 22, {0.90f, 0.88f, 0.82f, 0.8f * alpha}, 0);
    const float c = std::cos(seen_.yaw), s = std::sin(seen_.yaw);
    for (const Blip& q : b) {
        const float dx = q.p.x - seen_.p.x, dz = q.p.z - seen_.p.z, rx = dx * c - dz * s, up = -dx * s - dz * c;
        const float px = x + rx / far * r, py = y - up / far * r, beat = q.trouble ? 0.55f + 0.45f * std::sin(phaseT_ * 8) : 1;
        const vec4 col = q.trouble ? vec4{0.95f, 0.16f, 0.10f, alpha * beat} : vec4{0.98f, 0.70f, 0.16f, alpha};
        quad(v, 1, px - 8, py - 8, 16, 16, col, {8, 0, 0, 0});
        number(v, lround(length(q.p - seen_.p)), px + 12, py - 2, 20, col, 0);
    }
}
// Into its hand. For somebody of this size a needle is a sword.
void Game::give(int thing, Actor& w, Fx& fx) {
    Stage& s = stage();
    Thing* k = s.thing(thing);
    if (!k) return;
    Mind& m = w.e.mind;
    auto thank = [&](int kind, float first) {              // the first of its kind means the most
        m.handWhy = S_GIFT, m.trust = clampf(m.trust + (w.gifts & (1u << kind) ? first * 0.15f : first) * (1 - std::max(m.trust, 0.f)), -1, 1), w.gifts |= 1u << kind;
        m.belief[B_HAND_KIND] = sat(m.belief[B_HAND_KIND] + 0.5f * first), w.regard = cam.pos, w.regardT = 2.5f, w.think = 0.6f;
    };
    if (k->kind == Thing::Putty || (k->kind == Thing::Lead && (w.wants > 0 || w.item >= 0 || (w.lore & 1u)))) {
        if (k->kind == Thing::Putty) w.putty++, thank(1, 0.12f); else w.leads++, w.wants = std::max(0, w.wants - 1), thank(2, 0.16f);
        s.removeBody(k->body), std::erase_if(s.things, [&](const Thing& q) { return q.id == thing; });
        s.feel(w, S_GIFT, 0.8f), s.say(w, Topic::GiftJoy, 0.45f, fx), fx.haptic(0.3f, 1);
        if (w.e.bleeding() > 0.05f || w.e.mind.painTotal() > 0.3f) s.tended(w, Care::Bandage, 1, fx);          // it was meant for the wound
        shown_ = w.e.id, shownT_ = 4;
        return;
    }
    if (k->kind == Thing::Mikan) {
        k->held = false, w.wants_ = 0, thank(3, 0.14f);
        if (w.item < 0) k->holder = w.e.id, k->side = w.e.arm[0].usable() ? 0 : 1, w.item = k->id;
        will::Offer q;
        q.deed = will::D_FEAST, q.thing = k->id, q.at = s.phys.bodies[size_t(k->body)].p, q.reach = 0.036f, q.value = 1;
        w.will.begin(q), w.think = 1.5f, fx.haptic(0.3f, 1);
        return;
    }
    thank(0, 0.25f), w.gifted = k->id;
    k->holder = w.e.id, k->held = false, k->side = w.e.arm[0].usable() ? 0 : 1, w.item = k->id;
    fx.play(Snd::Needle, s.shoulder(w), 0.6f, 1), fx.haptic(0.4f, 1);
    s.feel(w, S_GOT_BLADE, 1), w.e.mind.add(SWAGGER, 0.3f), w.think = 0.6f;
    for (auto& q : s.actors) if (q.get() != &w && !q->e.dead && length(s.foot(*q) - s.foot(w)) < 0.22f) s.feel(*q, S_ARMED, 0.6f, w.e.id, s.shoulder(w));
    s.say(w, Topic::Found, 0.5f, fx);
}
void Game::discard(Actor& a, Fx& fx) {
    Stage& s = stage();
    const int id = a.e.id;
    const vec3 at = s.boxOf(a).c;
    s.tell(S_SEE_CORPSE, at, 0.7f, 0.7f, id, id);
    held = {};
    if (auto gone = s.take(id)) tiles.drop(gone->tile);
    fx.play(Snd::Thud, at, 0.6f, 1.1f), fx.play(Snd::Bag, at, 0.4f, 1), fx.haptic(0.5f, 1);
}
void Game::release(vec2 v, Fx& fx) {
    if (held.kind == 18) { drop({}, fx); return; }
    Stage& s = stage();
    Held h = held;
    Actor* a = h.kind == 1 ? s.find(h.id) : nullptr;
    vec3 o, d, foot{};
    float t = 0;
    Touch* f = finger(h.finger);
    vec2 p = f ? f->p : vec2{aspect() / 2, 0.5f};
    ray(p, o, d);
    int b = buttonAt(p);
    // ---- food, crumbs, sleeves from the shop
    if (h.kind >= 5 && h.kind < 10) {
        int z = zoneFor(o, d, t, foot);
        if (h.kind == 9) {
            Stage::Pick k = pickAt(o, d, 0.012f);
            Actor* w = k.kind == 1 ? s.find(k.id) : nullptr;
            if (w && w->e.naked() && !w->e.dead) {
                Sleeve n;
                n.pattern = h.pattern, n.loose = why.range(0.05f, 0.25f);
                s.dress(*w, n, fx), s.tended(*w, Care::Dress, 1, fx), fx.haptic(0.4f, 1), shown_ = w->e.id, shownT_ = 4;
                held = {};
                return;
            }
        }
        // straight into its mouth
        if (h.kind <= 8) {
            Stage::Pick k = pickAt(o, d, 0.012f);
            if (Actor* w = k.kind == 1 ? s.find(k.id) : nullptr; w && s.feedBy(*w, h.ml, h.kind == 6, h.kind == 7 ? 1 : h.kind == 8 ? 2 : 0, fx)) {
                fx.play(h.kind == 8 ? Snd::Pour : Snd::Crunch, k.p, 0.4f, 1.2f), fx.haptic(0.3f), shown_ = w->e.id, shownT_ = 4;
                held = {};
                return;
            }
        }
        if (vec3 n; h.kind <= 8 && !b && z != Z_POD && z != Z_TANK && z != Z_GLASS) {       // a heap of it wherever he likes
            const float down = under(o, d, 1.9f, n);
            const vec3 to = o + d * down;
            if (down > 0 && n.y > 0.8f) {
                s.crumbs.push_back({to, h.ml, h.kind == 6, h.kind == 7 ? 1 : h.kind == 8 ? 2 : 0});
                if (h.kind <= 6) s.fluids.spray(to + vec3{0, 0.05f, 0}, {0, -1, 0}, 0.2f, 0.5f, 40, 0.0008f, h.kind == 6 ? 3 : 2);
                fx.play(h.kind == 8 ? Snd::Pour : Snd::Rub, to, 0.5f, 1.2f), fx.haptic(0.3f), s.tell(S_CRUMB_SEEN, to, 0.5f, 0.9f);
                held = {};
                return;
            }
        }
        if (h.kind == 9) {
        } else if (z == Z_POD) {
            Crumbs c;
            c.p = s.podPoint({0.020f, -POD_H.y + POD_T, 0.012f}), c.ml = h.ml, c.black = h.kind == 6, c.food = h.kind == 7 ? 1 : h.kind == 8 ? 2 : 0;
            s.podLid = 0.6f, s.crumbs.push_back(c), fx.play(h.kind == 8 ? Snd::Pour : Snd::Rub, c.p, 0.5f, 1.2f), fx.haptic(0.3f);
            held = {};
            return;
        } else if (z == Z_TANK || (z == Z_GLASS && !home.cageAt(foot).cloth)) {
            const TankPlan& tp = home.planAt(foot);
            const int which = home.houseOf(foot) == 1;
            if (z == Z_GLASS) {                         // the hatch in the roof goes up by itself: it lands on the top storey
                foot = {tp.x0 + clampf(foot.x - tp.x0, -tp.w / 2 + 0.02f, tp.w / 2 - 0.02f), tp.level(tp.floors - 1), clampf(foot.z, -tp.d / 2 + 0.045f, tp.d / 2 - 0.02f)};
                here_ = which, home.openWindow(true, fx, which), autoRoof_ = 1.1f;
            } else if (autoRoof_ > 0) autoRoof_ = 1.1f;
            Crumbs c;
            c.p = foot, c.ml = h.ml, c.black = h.kind == 6, c.food = h.kind == 7 ? 1 : h.kind == 8 ? 2 : 0;
            s.crumbs.push_back(c);
            vec3 from{foot.x, foot.y + 0.060f, foot.z};
            if (h.kind <= 6) s.fluids.spray(from, {0, -1, 0}, 0.2f, 0.5f, 40, 0.0008f, h.kind == 6 ? 3 : 2);
            fx.play(h.kind == 8 ? Snd::Pour : Snd::Rub, from, 0.5f, 1.2f), fx.haptic(0.3f);
            s.tell(S_CRUMB_SEEN, c.p, 0.5f, h.kind == 6 ? 0.5f : 0.9f);
            held = {};
            return;
        }
        drop({}, fx);
        return;
    }
    // ---- a needle, a blade, a toy: into somebody's hand, or wherever it falls
    if (h.kind == 10) {
        Thing* k = s.thing(h.id);
        int zone = zoneFor(o, d, t, foot);
        Actor* w = nullptr;
        float best = 1e9f;
        if (k) for (auto& q : s.actors) {
            phys::Box x = s.boxOf(*q);
            x.h += vec3{0.012f, 0.006f, 0.012f};
            float l = phys::rayBox(o, d, x);
            if (k && k->kind == Thing::Chip) { if (l > 0 && l < best && !q->e.dead && !q->held && !q->tour.gps && reachable(x.c)) best = l, w = q.get(); continue; }
            if (l > 0 && l < best && !q->e.dead && !q->held && (q->item < 0 || (k && (k->kind == Thing::Putty || k->kind == Thing::Lead || k->kind == Thing::Mikan))) && (!k || k->kind != Thing::Mikan || q->belly < 1.2f) && q->e.hands() && reachable(x.c)) best = l, w = q.get();
        }
        if (k && k->kind == Thing::Chip && w) { drop({}, fx), implant(h.id, *w, fx); return; }
        if (k && (k->sharp() || k->kind == Thing::Gun || k->kind == Thing::Putty || k->kind == Thing::Mikan) && w) { drop({}, fx), give(h.id, *w, fx); return; }
        if (k && zone == Z_POD) { const vec3 in = s.podPoint({0.012f, POD_H.y + 0.012f, 0}); drop({}, fx), s.podLid = 0.8f, s.phys.bodies[size_t(k->body)].p = s.phys.bodies[size_t(k->body)].p0 = in, s.phys.bodies[size_t(k->body)].v = {}; return; }
        if (k && zone == Z_TANK) { drop({}, fx), s.phys.bodies[size_t(k->body)].p = foot + vec3{0, 0.030f, 0}; return; }
        if (zone == Z_GLASS) fx.play(Snd::GlassTap, h.at, 0.5f, 1.3f), doorHint_ = 1.6f;
        if (k && zone == Z_SCRAP) {
            const bool needle = k->kind == Thing::Needle, blade = k->kind == Thing::Blade;
            if (needle) needles++;                      // back into the packet rather than thrown away
            if (blade) blades++;
            const bool putty = k->kind == Thing::Putty, lead = k->kind == Thing::Lead;
            if (putty) putties++;
            if (lead) leads++;
            const bool bale = k->kind == Thing::Bale, mikan = k->kind == Thing::Mikan, chip = k->kind == Thing::Chip;
            if (chip) chips++;
            if (chip || needle || blade || putty || lead || bale || mikan || k->kind == Thing::Eyeball || k->kind == Thing::Gun) {
                s.removeBody(k->body), std::erase_if(s.things, [&](const Thing& q) { return q.id == h.id; });
                held = {}, fx.play(Snd::Needle, h.at, 0.4f, 1);
                return;
            }
        }
        drop(cam.right * (0.10f * v.x) + vec3{0, -0.05f, 0}, fx);
        return;
    }
    // ---- into the pocket
    if (b == B_POCKET && h.kind == 1 && a && s.site != PIT) {
        // three at work; on the last morning at home, everybody
        if ((s.site == HOME || int(pocket.size()) + int(a->fused >= 0) < POCKET_MAX) && !a->e.dead) { intoPocket(*a, fx); return; }
        fx.play(Snd::Deny, ear, 0.3f, 1), pocketFlash_ = 1;
        drop({}, fx);
        bool taken = false;
        for (auto& w : s.actors) taken |= w->place == AT_TABLE;
        putDown(*a, taken ? vec3{0.105f, 0, 0.02f} : vec3{0, 0.036f, 0}, 0, 0.4f, taken ? Z_AIR : Z_TABLE, &fx);
        return;
    }
    float speed = length(v);
    int zone = zoneFor(o, d, t, foot);
    // the way to the other floor is also a way for whoever is carried
    if (a && a->fused >= 0 && (zone == Z_CARTON || zone == Z_TRAY || zone == Z_LIFT || zone == Z_BOARD || zone == Z_POD)) zone = Z_AIR;
    if (b == B_BELOW && h.kind == 1) speed = 0, zone = site_ == PIT ? Z_LIFT : Z_CHUTE;
    if (b == B_BIN) speed = 0, zone = Z_SCRAP;
    // ---- pieces and sleeves
    if (h.kind == 2 || h.kind == 3) {
        if (h.kind == 3) {
            Stage::Pick k = pickAt(o, d, 0.012f);
            if (k.kind != 1) {                          // the held sleeve itself lies in front: look past it
                float best = 1e9f;
                for (auto& w : s.actors) {
                    phys::Box x = s.boxOf(*w);
                    x.h += vec3{0.012f, 0.012f, 0.012f};
                    float q = phys::rayBox(o, d, x);
                    if (q > 0 && q < best && reachable(x.c)) best = q, k.kind = 1, k.id = w->e.id;
                }
            }
            Actor* w = k.kind == 1 ? s.find(k.id) : nullptr;
            Loose* l = s.looseSleeve(h.id);
            if (w && l && w->e.naked() && !w->e.dead && w->e.volume > 0.55f) {
                Sleeve sl = l->s;
                s.removeBody(l->body);
                std::erase_if(s.loose, [&](const Loose& q) { return q.id == h.id; });
                held = {};
                s.dress(*w, sl, fx), s.tended(*w, Care::Dress, 1, fx), fx.haptic(0.4f, 1), shown_ = w->e.id, shownT_ = 4;
                return;
            }
        }
        if (zone == Z_SCRAP) {
            if (Bit* k = h.kind == 2 ? s.bit(h.id) : nullptr) {
                if (Actor* w = s.find(k->s.owner)) s.feel(*w, S_PART_BINNED, 1, -1, h.at), w->a.glance = 2;
                s.removeBody(k->body), tiles.drop(k->tile);
                std::erase_if(s.bits, [&](const Bit& q) { return q.id == h.id; });
            } else if (Loose* l = h.kind == 3 ? s.looseSleeve(h.id) : nullptr) {
                if (Actor* w = s.find(l->owner)) s.feel(*w, S_ROBBED, 0.6f, -1, h.at);
                s.removeBody(l->body);
                std::erase_if(s.loose, [&](const Loose& q) { return q.id == h.id; });
            }
            fx.play(Snd::Thud, h.at, 0.4f, 1.4f), fx.haptic(0.3f, 1);
            held = {};
            return;
        }
        const float k = std::min(speed, 5.f) * 0.28f;
        vec3 fly = speed > 1.2f ? cam.right * (v.x / speed * k * 0.7f) + cam.up * (-v.y / speed * k * 0.7f) + cam.fwd * k : vec3{0, -0.1f, 0};
        drop(fly, fx);
        return;
    }
    if (!a) { held = {}; return; }
    a->tug = 0, a->stretch = a->neck = 0;
    if (h.hope > 0.40f && zone != Z_CARTON && s.site == FACTORY && !a->e.dead && !a->e.mind.contrary) {
        s.feel(*a, S_PROMISE, h.hope, -1, h.at), s.tell(S_SEE_PROMISE, h.at, 1.0f, 0.4f + 0.5f * h.hope, h.id, h.id);
        a->regard = cam.pos, a->regardT = 5, a->order = {a->e.mind.trait[TEMPER] > 0.45f ? Act::ShakeFist : Act::ReachNothing, a->e.mind.trait[TEMPER] > 0.45f ? cam.pos : STAND_AT, 1.3f, 3};
    }
    // ---- thrown
    if (speed > 1.75f && h.t > 0.08f) {
        float k = std::min(speed, 6.5f);
        vec3 dir;
        if (v.y > 0.62f * speed) dir = normalize(cam.fwd * 0.9f - vec3{0, 1.6f, 0} + cam.right * (v.x / speed) * 0.4f);                 // slammed down
        else dir = normalize(cam.fwd * 1.5f + cam.right * (v.x / speed) * 1.1f + vec3{0, 0.32f + 0.35f * std::max(0.f, -v.y / speed), 0});
        vec3 vel = dir * (THROW_BASE + THROW_SPAN * k * (1 + 0.35f * unsteady()));
        step(*a, G_THROW, fx);
        phys::Body& body = s.phys.bodies[size_t(a->body)];
        drop(vel, fx);
        body.w = cam.right * (-1.7f * k * (0.5f + why.range(0, 1))) + vec3{0, why.range(-3, 3), why.range(-3, 3)};
        a->thrown = 2.5f;
        s.feel(*a, S_THROWN, sat(0.35f + k * 0.13f), -1, h.at);
        s.tell(S_SEE_THROWN, h.at, 0.7f, 0.7f, a->e.id, a->e.id);
        if (s.site == FACTORY && !a->escapee && k > 5) s.misdeeds.push_back({0, 0.08f, h.at});
        fx.play(Snd::Swish, h.at, 0.4f + 0.08f * k, 1), fx.haptic(0.4f, 1);
        shown_ = a->e.id, shownT_ = 5;
        return;
    }
    // ---- set down
    float yaw = std::atan2(cam.pos.x - h.at.x, cam.pos.z - h.at.z);
    switch (zone) {
        case Z_SCRAP:
            if (a->e.dead) { discard(*a, fx); return; }
            break;
        case Z_TABLE:
            drop({}, fx);
            for (auto& w : s.actors)                        // one at a time
                if (w->e.id != h.id && w->place == AT_TABLE) s.phys.bodies[size_t(w->body)].impulse({0.02f, 0.012f, 0.01f}, s.foot(*w) + vec3{0, 0.05f, 0}), s.feel(*w, S_PUSHED, 0.5f);
            putDown(*a, {0, 0.036f, 0}, yaw, 0.20f, Z_TABLE, &fx);
            step(*a, G_TABLE, fx);
            return;
        case Z_TRAY: {
            int best = -1;
            float bd = 1e9f;
            for (int i = 0; i < TRAY_COLS * TRAY_ROWS; i++) {
                bool used = false;
                for (auto& w : s.actors) used |= w.get() != a && !w->held && len2(s.foot(*w) - trayFoot(i)) < sq(0.027f);        // they walk about in there
                used |= s.server.there && std::fabs(s.server.at.x - trayFoot(i).x) < 0.030f && std::fabs(s.server.at.z - trayFoot(i).z) < 0.022f;
                float q = len2(trayFoot(i) - foot);
                if (!used && q < bd) bd = q, best = i;
            }
            drop({}, fx);
            if (best < 0) { putDown(*a, {0.10f, 0, 0.01f}, yaw, 0.25f, Z_AIR, &fx); return; }
            vec3 to = trayFoot(best);
            putDown(*a, to, std::atan2(cam.pos.x - to.x, cam.pos.z - to.z), 0.26f, Z_TRAY, &fx);
            a->place = AT_TRAY, a->slot = best, a->passed = true, a->escapee = false;
            step(*a, G_TRAY, fx);
            s.feel(*a, S_PASSED, 1, -1, to);
            s.tell(S_SEE_CHOSEN, to, 0.7f, 0.5f, a->e.id, a->e.id);
            return;
        }
        case Z_CARTON: {
            if (carton.shut || carton.arrive < 1 || packed() >= BOX_SIZE || a->e.dead) break;
            int best = -1;
            float bd = 1e9f;
            for (int i = 0; i < BOX_SIZE; i++) {
                bool used = false;
                for (auto& w : s.actors) used |= w->place == AT_BOX && w->slot == i;
                vec3 c;
                quat q;
                boxSlot(i, c, q);
                float dd = len2(c - STAND.c[2] * 0.035f - foot);
                if (!used && dd < bd) bd = dd, best = i;
            }
            if (best < 0) break;
            drop({}, fx);
            a->place = AT_BOX, a->slot = best, a->escapee = false;
            putDown(*a, {}, 0, 0.20f, Z_CARTON, &fx);
            step(*a, G_BOX, fx);
            s.feel(*a, S_BOXED, 1, -1, STAND_AT);
            s.tell(S_SEE_CHOSEN, STAND_AT, 0.6f, 0.6f, a->e.id, a->e.id);
            fx.haptic(0.35f, 1);
            return;
        }
        case Z_CHUTE:
            if (s.phys.statics[size_t(chuteLid_)].on) { fx.play(Snd::Deny, CHUTE, 0.6f, 0.8f), red_ = 1.5f; break; }
            step(*a, G_PIT, fx), career.pitted++;
            drop({(CHUTE.x - h.at.x) * 3, -0.35f, (CHUTE.z - h.at.z) * 3}, fx);
            s.feel(*a, S_CHUTE_DROP, 1, -1, CHUTE);
            s.tell(S_SEE_THROWN, CHUTE, 0.5f, 0.5f, a->e.id, a->e.id);
            fx.play(Snd::Swish, CHUTE, 0.4f, 0.6f);
            return;
        case Z_PRESS:
            if (ram_ < 0.6f) break;
            drop({}, fx);
            putDown(*a, PRESS, std::atan2(cam.pos.x - PRESS.x, cam.pos.z - PRESS.z), 0.24f, Z_PRESS, &fx);
            return;
        case Z_LIFT:
            if (liftState_ || a->e.dead) { if (a->e.dead) red_ = 1.6f, fx.play(Snd::Deny, LIFT, 0.6f, 0.9f); break; }
            drop({}, fx);
            liftFor_ = a->e.id, liftT_ = 0;
            putDown(*a, LIFT, std::atan2(cam.pos.x - LIFT.x, cam.pos.z - LIFT.z), 0.24f, Z_LIFT, &fx);
            fx.haptic(0.4f, 1);
            return;
        case Z_TANK:
            drop({}, fx);
            putDown(*a, foot, yaw, 0.26f, Z_TANK, &fx);
            return;
        case Z_GLASS:                                       // shut: it bumps against it and stays outside
            fx.play(Snd::GlassKnock, h.at, 0.5f, 1.1f), fx.haptic(0.5f, 1), doorHint_ = 1.8f;
            drop({}, fx);
            putDown(*a, {clampf(foot.x, -0.36f, 0.20f), DESK_Y, home.plan().d / 2 + 0.075f}, yaw, 0.30f, Z_AIR, &fx);
            return;
        case Z_HEATER:
            if (a->e.dead || a->e.volume < 0.5f) break;
            drop({}, fx);
            tie(*a, fx);
            return;
        case Z_POD: {
            int in = 0;
            bool left = false;
            for (auto& w : s.actors) if (w.get() != a && s.inPod(s.boxOf(*w).c)) in++, left |= s.podLocal(s.foot(*w)).x < 0;
            drop({}, fx);
            if (in >= POD_CAP) { fx.play(Snd::Deny, h.at, 0.4f, 1), putDown(*a, clear(s.podPoint({0, -POD_H.y - POD_T, POD_H.z + 0.05f})), yaw, 0.26f, Z_AIR, &fx); return; }
            s.podLid = 0.75f;
            {
                const vec3 front = rotate(s.podQ, {0, 0, 1});
                putDown(*a, s.podPoint({left ? 0.024f : -0.024f, -POD_H.y + POD_T, 0}), std::atan2(front.x, front.z), 0.36f, Z_POD, &fx);
            }
            return;
        }
        case Z_BOARD:
            drop({}, fx);
            pin(*a, fx);
            return;
        case Z_PAPER:
            drop({}, fx);
            putDown(*a, foot + vec3{0, 0.0006f, 0}, yaw, 0.20f, Z_PAPER, &fx);
            return;
        default: break;
    }
    // bare floor: the hand lowers it, unless it is high above everything
    vec3 at = o + d * h.dist, n;
    const float k = under(o, d, 2.1f, n);
    drop({h.vel.x * 0.25f, std::min(0.f, h.vel.y) * 0.2f, h.vel.z * 0.25f}, fx);
    if (k > 0 && n.y > 0.8f) {
        vec3 g = o + d * k;
        float y = g.y;
        bool belt = false;
        if (s.site == FACTORY) {
            vec3 r = g - BELT_END;
            float along = dot(r, BELT_DIR), side = std::fabs(r.x * -0.6f + r.z * 0.8f);
            belt = along < 0 && along > -0.5f && side < 0.04f;
            if (belt) g = BELT_END + BELT_DIR * along, y = BELT_END.y;
        }
        putDown(*a, {g.x, y, g.z}, yaw, 0.12f + 0.25f * sat(length(vec3{g.x, y, g.z} - at)), Z_AIR, &fx);
        if (belt) a->place = AT_BELT;
    }
}
void Game::poke(Touch& t, Fx& fx) {
    Stage& s = stage();
    if (t.kind == 4) return;
    if (t.kind != 1) return;
    Actor* a = s.find(t.target);
    if (!a) return;
    vec3 o, d;
    ray(t.p, o, d);
    phys::Body& b = s.phys.bodies[size_t(a->body)];
    if (!b.held) b.impulse(d * 0.004f, t.hit);
    vec3 r = s.worldToRest(*a, t.hit);
    s.feel(*a, S_POKE, 0.7f, -1, t.hit, r.y > 44 ? P_FACE : P_BELLY);
    if (a->sly > 0.05f && why.due(0.6f)) unmask(*a, fx);
    if (!a->e.dead) a->a.pulse = std::min(1.f, a->a.pulse + 0.3f);
    if (a->tile >= 0 && r.y > 40) s.fluids.onBody(a->tile, r, {0, 0, 1}, 2, 8, {0.3f, 0.5f, 0, 0});     // wipes a tear away
    shown_ = a->e.id, shownT_ = 3;
    fx.play(Snd::Tap, t.hit, 0.3f, rng.range(0.9f, 1.2f)), fx.haptic(0.35f);
}

// ---------------------------------------------------------------------------------------------------- tools
// What the cloth comes to lie on: the first thing under the finger. Through glass it reaches what is behind, unless the pane
// itself is dirty, on this side or on the other.
bool Game::wipes(vec3 o, vec3 d, vec3& at, vec3& n, int& solid) const {
    const Stage& s = stage();
    int seen[8], c = 0;
    bool any = false;
    for (; c < 8; c++) {
        vec3 m;
        int i = -1;
        const float t = s.phys.cast(o, d, 3.2f, [&](int k) {
            for (int j = 0; j < c; j++) if (seen[j] == k) return false;
            const int a = s.phys.statics[size_t(k)].anchor;
            return !a || !home.cages[a - 1].cloth;
        }, &m, &i);
        if (t < 0) break;
        const phys::Static& w = s.phys.statics[size_t(i)];
        seen[c] = i;
        const vec3 p = o + d * t;
        if (!w.anchor) { if (any) return true; at = p, n = m, solid = i; return true; }
        int ax = 0;
        for (int k = 1; k < 3; k++) if (std::fabs(dot(w.r.c[k], m)) > std::fabs(dot(w.r.c[ax], m))) ax = k;
        const vec3 far = p + d * (2 * w.h[ax] / std::max(0.05f, std::fabs(dot(d, m))));
        if (s.fluids.soiledAt(far, -m) > 0.04f) { at = far, n = -m, solid = i; return true; }
        at = p, n = m, solid = i, any = true;
        if (m.y > 0.8f && w.id != ST_GLASS) return true;   // one of its floors
        if (s.fluids.soiledAt(p, m) > 0.04f) return true;
    }
    return any;
}
// Crumbs of rubber, bullets, scraps, whatever lies loose is pushed along before the mop, and so is one of them that does not get out of the way.
// It is a push like any other: so many newtons at most, along the way the head moves, against the weight and the friction of what lies there.
void Game::sweepAlong(vec3 at, vec3 n, vec3 v, float dt, Fx& fx) {
    Stage& s = stage();
    const vec3 way = v - n * dot(v, n);
    const float speed = length(way);
    if (speed < 0.02f) return;
    const vec3 f = way / speed, side = cross(n, f);
    float moved = 0;
    for (phys::Body& b : s.phys.bodies) {
        if (b.held || b.invM <= 0 || b.through) continue;
        const vec3 e = b.p - at;
        const float r = std::max({b.h.x, b.h.y, b.h.z});
        if (std::fabs(dot(e, n)) > r + 0.030f || std::fabs(dot(e, side)) > 0.078f + r || std::fabs(dot(e, f)) > 0.030f + r) continue;
        const float slow = std::min(speed, 1.2f) - dot(b.v, f);
        if (slow <= 0) continue;
        b.v += f * std::min(slow, 2.2f * b.invM * dt), b.wake(), moved += 1;
    }
    for (Crumbs& c : s.crumbs) if (const vec3 e = c.p - at; std::fabs(dot(e, n)) < 0.02f && std::fabs(dot(e, side)) < 0.080f && std::fabs(dot(e, f)) < 0.026f) c.p += f * (std::min(speed, 1.2f) * dt);
    if (moved > 0 && why.builds(dt * 6)) fx.play(Snd::Sweep, at, 0.12f, rng.range(0.9f, 1.2f));
}
void Game::useTool(Touch& t, float dt, Fx& fx) {
    Stage& s = stage();
    vec3 o, d;
    ray(t.p, o, d);
    const Stage::Pick k = s.pick(o, d, 0.001f, [this](vec3 p) { return !atHome() || home.storeyOf(p) < 0 || !home.cageAt(p).cloth; });
    const float speed = length(t.v);
    vec3 at, n;
    int solid = -1;
    const bool hit = wipes(o, d, at, n, solid);
    const float best = hit ? length(at - o) : 1e9f;
    wipeT_ = std::max(0.f, wipeT_ - dt);
    // nothing is open: the hatch in the roof goes up for the hand and comes down behind it
    if (s.site == HOME && ((hit && s.phys.statics[size_t(solid)].anchor) || (k.kind == 1 && home.storeyOf(k.p) >= 0))) {
        const int which = k.kind == 1 && home.storeyOf(k.p) >= 0 ? home.houseOf(k.p) == 1 : s.phys.statics[size_t(solid)].anchor > 1;
        if (Cage& c = home.cages[which]; !c.door && !c.window) here_ = which, home.openWindow(true, fx, which), autoRoof_ = 0.9f;
        else if (autoRoof_ > 0) autoRoof_ = 0.9f;
    }
    if (k.kind == 1 && k.t < best - 0.01f) {               // washing one of them
        Actor* a = s.find(k.id);
        toolAt_ = k.p, toolN_ = -d;
        if (a && speed > 0.1f && tool != T_MOP) {
            if (soap > 0) soap = std::max(0.f, soap - 2 * dt), a->e.mould = std::max(0.f, a->e.mould - 0.12f * dt), a->e.dirt = std::max(0.f, a->e.dirt - 0.4f * dt);
            a->e.dirt = std::max(0.f, a->e.dirt - 0.25f * dt), a->e.mould = std::max(0.f, a->e.mould - 0.05f * dt);
            vec3 r = s.worldToRest(*a, k.p);
            if (a->tile >= 0) s.fluids.onBody(a->tile, r, std::fabs(r.x) > 14 ? vec3{sgn(r.x), 0, 0} : vec3{0, 0, sgn(r.z)}, 7, 8, {0.25f, 0.5f, 0.03f, 0.1f});
            wipeT_ = 0.15f, a->e.health.wash(dt * 1.2f);
            // mould that is still young comes off for good; old mould has roots, and the cloth only keeps it down
            a->e.mould = std::max(a->e.mould < 0.35f ? 0.f : 0.30f, a->e.mould - dt * (a->e.mould < 0.35f ? 0.07f : 0.015f));
            for (float& g : a->e.sleeve.germs) g *= std::exp(-dt * 0.8f);
            if (why.builds(dt * 2.2f)) s.feel(*a, S_WIPED, 0.7f, -1, k.p), s.tended(*a, Care::Wipe, 1, fx), shown_ = a->e.id, shownT_ = 3;
            if (why.builds(dt * 6)) fx.play(Snd::Wipe, k.p, 0.2f, 1.3f);
        }
        wipePatch_ = -1;
        return;
    }
    if (speed > 0.05f && wipesThing(o, d, best, dt)) return;
    if (!hit) { wipePatch_ = -1, toolAt_ = o + d * 0.5f; return; }
    const int side = solid * 8 + Stains::sideOf(n);
    toolAt_ = at, toolN_ = n;
    if (wipePatch_ == side) {
        const float len = length(toolAt_ - wipeLast_);
        if (len > 0.003f) {
            // the mop is broad and carries more; what comes out of the bottle dissolves what has dried on, mould and all
            const bool wide = tool == T_MOP && !s.phys.statics[size_t(solid)].anchor;
            const float r = wide ? 0.080f : 0.034f, big = wide ? 4.f : 1.f, foam = soap > 0 ? 1.f : 0.f;
            const float clean = 1 - 0.55f * (1 - 0.7f * foam) * sat(clothBlood_ * 0.06f / big);
            const float wet = s.fluids.soak(wipeLast_, toolAt_, n, r), off = s.fluids.rub(solid, wipeLast_, toolAt_, n, r, clean, foam) + wet * 0.004f;
            s.cleanse(toolAt_, r + 0.006f, 1 - 0.5f * (1 - foam) * sat(clothBlood_ * 0.06f / big));
            if (foam > 0) soap = std::max(0.f, soap - SOAP_PER_M * len * (wide ? 2.f : 1.f)), s.age = std::max(0.f, s.age - 0.004f * len * r / 0.034f);
            if (wide) sweepAlong(toolAt_, n, (toolAt_ - wipeLast_) / std::max(dt, 1e-3f), dt, fx);
            clothBlood_ += off * 0.35f / big, clothDirt_ = sat(clothDirt_ + off * 0.02f / big);
            wipeT_ = 0.2f;
            if (off > 0.02f) {
                fx.haptic(0.10f);
                if (why.due(0.25f)) s.tell(S_CLEANED_PLACE, toolAt_, 0.6f, sat(0.25f + off));
            }
            if (why.due(0.2f + len * 6)) fx.play(Snd::Wipe, toolAt_, 0.16f + 0.2f * sat(off * 4), rng.range(0.85f, 1.2f));
            wipeLast_ = toolAt_;
        }
    } else wipePatch_ = side, wipeLast_ = toolAt_;
    clothBlood_ = std::max(0.f, clothBlood_ - dt * 0.35f);  // it is rinsed now and then
}
