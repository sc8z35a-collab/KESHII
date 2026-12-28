// What fingers can do: lift, throw, pull, strip, tear, cut, wipe, rub.
#include "game/game.h"

using namespace mind;
using namespace rules;
constexpr float CRUMB_BULK = 8;                        // loose crumbs take this many times the room of solid rubber

static quat upright(vec3 at, vec3 eye) { return axisAngle({0, 1, 0}, std::atan2(eye.x - at.x, eye.z - at.z)); }
static float hitPlane(vec3 o, vec3 d, vec3 p, vec3 n) {
    float k = dot(d, n);
    return std::fabs(k) < 1e-5f ? -1 : dot(p - o, n) / k;
}

float Game::floorAt(vec3 p) const {
    if (view == View::Pit) {
        if (std::fabs(p.x - PRESS.x) < 0.075f && std::fabs(p.z - PRESS.z) < 0.065f) return PRESS.y;
        if (std::fabs(p.x - LIFT.x) < 0.08f && std::fabs(p.z - LIFT.z) < 0.07f) return LIFT.y;
        return -0.010f + 0.0238f * sat(length(vec2{p.x - 0.02f, p.z + 0.24f}));
    }
    if (view == View::Tank || view == View::Desk) {
        vec3 s = tankSize();
        return std::fabs(p.x) < s.x / 2 && std::fabs(p.z) < s.z / 2 && p.y > -0.02f ? 0 : DESK_Y;
    }
    if (p.x * p.x + p.z * p.z < 0.07f * 0.07f) return 0.036f;
    if (std::fabs(p.x - TRAY.x) < 0.098f && std::fabs(p.z - TRAY.z) < 0.070f) return 0.007f;
    if (p.x > -0.25f && p.x < 0.35f && p.z < -0.175f && p.z > -0.515f) return 0.006f;
    return 0;
}

// The place under the finger, if it is one where something can be done; t: distance along the ray at which to carry.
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
    if (view == View::Pit) {
        if (on(PRESS, Y, 0.012f, 0.085f, 0.085f, at, k)) { t = k, foot = PRESS; return Z_PRESS; }
        if (on(LIFT, Y, 0.012f, 0.085f, 0.085f, at, k)) { t = k, foot = LIFT; return Z_LIFT; }
        return Z_AIR;
    }
    if (view == View::Tank || view == View::Desk) {
        vec3 s = tankSize();
        k = hitPlane(o, d, {0, 0.040f, 0}, Y);
        if (k > 0) {
            at = o + d * k;
            if (std::fabs(at.x) < s.x / 2 + 0.01f && std::fabs(at.z) < s.z / 2 + 0.01f) { t = k, foot = {at.x, 0, at.z}; return Z_TANK; }
        }
        // a glance through the glass from the side also means the tank
        phys::Box b{{0, s.y / 2, 0}, {}, s * 0.5f};
        k = phys::rayBox(o, d, b);
        if (k > 0) {
            float far = k;
            vec3 c = o + d * (far + 0.5f * std::min(s.x, s.z));
            foot = {clampf(c.x, -s.x / 2 + 0.018f, s.x / 2 - 0.018f), 0, clampf(c.z, -s.z / 2 + 0.018f, s.z / 2 - 0.018f)};
            t = std::max(0.12f, far - 0.02f);
            return Z_TANK;
        }
        if (on(SHEET, Y, 0.004f, 0.150f, 0.106f, at, k)) { t = k, foot = at; return Z_PAPER; }
        if (on(JAR_WHITE, Y, 0.03f, 0.03f, 0.03f, at, k) || on(JAR_BLACK, Y, 0.03f, 0.03f, 0.03f, at, k)) { t = k, foot = at; return Z_JAR; }
        if ((k = phys::rayBox(o, d, {HOME_BIN + vec3{0, 0.075f, 0}, {}, {0.058f, 0.075f, 0.058f}})) > 0) { t = k + 0.03f, foot = HOME_BIN; return Z_SCRAP; }
        return Z_AIR;
    }
    if (on(STAND_AT, STAND.c[1], 0.012f, 0.10f, 0.085f, at, k)) {
        vec3 l = STAND.tmul(at - STAND_AT);
        if (std::fabs(l.x) < 0.098f && std::fabs(l.z) < 0.088f) { t = k, foot = at; return Z_CARTON; }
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
    if (view == View::Pit) {
        // the machine answers to a finger anywhere on it, except on the one who stands there
        phys::Box b{{PRESS.x, 0.21f, PRESS.z}, {}, {0.095f, 0.21f, 0.085f}};
        t = phys::rayBox(o, d, b);
        if (t > 0 && inPress_ && !crushed_ && (before > 1e8f || before > t + 0.2f)) return P_RAM;
        return P_NONE;
    }
    if (view != View::Pack && view != View::Inspect) return P_NONE;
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
        case P_RAM: ramPull_ = inPress_ != 0 && !crushed_; if (dt > 0 && ramPull_) fx.haptic(0.06f); break;
        case P_PARCEL: {
            if (t.target < 0 || t.target >= int(parcels.size())) break;
            Parcel& p = parcels[size_t(t.target)];
            if (t.t < dt * 1.5f) {                          // a knock from outside
                p.shake = 1, p.bulgeTo = -0.7f, p.knock = std::min(p.knock, 0.25f);
                p.whole -= 0.035f, p.wait += 1.2f;
                fx.play(Snd::Knock, t.hit, 0.6f, 0.9f), fx.haptic(0.35f, 1);
                if (rng.chance(0.18f)) p.wild = true;
            } else if (t.t > 0.7f && p.wild) {              // a hand laid on it calms them down
                if (rng.f() < dt * 0.9f) p.wild = false, fx.play(Snd::Swish, t.hit, 0.3f, 0.7f);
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
    h.dist = clampf(length(t.hit - o), 0.12f, 1.2f), h.at = t.hit;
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
        a->held = true, a->slot = -1, a->order = {}, a->foe = -1, a->hidden = false;
        a->handKind = float(a->place);
        a->place = AT_HAND;
        s.feel(*a, S_GRAB, 0.8f, -1, t.hit), s.feel(*a, S_LIFT, 0.7f, -1, t.hit);
        if (leftBox) s.feel(*a, S_NOT_CHOSEN, 0.3f);
        shown_ = a->e.id, shownT_ = 3;
        if (!a->passed && s.site == FACTORY) s.tell(S_SEE_CHOSEN, t.hit, 0.3f, 0.15f, a->e.id, a->e.id);
        a->passed = false;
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
    } else return;
    held = h;
}
// Something handed out by an icon: crumbs, food, a new sleeve.
void Game::takeOut(Touch& t, int kind, Fx& fx) {
    Held h;
    h.kind = kind, h.finger = t.id;
    if (kind == 5 || kind == 6) {
        float& jar = kind == 5 ? jarWhite : jarBlack;
        if (jar < 0.05f) return;
        h.ml = std::min(jar, 2.5f), jar -= h.ml;
    } else if (kind == 7) { if (noodles <= 0) return; noodles--, h.ml = 3; }
    else if (kind == 8) { if (drinks <= 0) return; drinks--, h.ml = 3; }
    else if (kind == 9) { if (coats.empty()) return; h.pattern = coats.back(), coats.pop_back(); }
    t.role = Touch::Grab, t.lifted = true;
    vec3 o, d;
    ray(t.p, o, d);
    h.at = o + d * h.dist;
    held = h;
    fx.play(kind == 9 ? Snd::Card : Snd::Pour, h.at, 0.35f, 1.3f), fx.haptic(0.25f);
}

// ------------------------------------------------------------------------------------------------- carrying
void Game::carry(float dt, Fx& fx) {
    if (!held.kind) return;
    Stage& s = stage();
    Touch* f = finger(held.finger);
    Actor* a = held.kind == 1 ? s.find(held.id) : nullptr;
    if (!f || (held.kind == 1 && !a)) { drop({}, fx); return; }
    held.t += dt;
    Touch* g = held.second >= 0 ? finger(held.second) : nullptr;
    if (held.second >= 0 && !g) held.second = -1, held.mode = Held::None;
    held.close = approach(held.close, g ? 1.f : 0.f, 9, dt);
    vec2 p = f->p;
    if (g) p = lerp(f->p, (f->p + g->p) * 0.5f, held.close * 0.6f);
    vec3 o, d, foot{};
    ray(p, o, d);
    float t = 0;
    int zone = g ? Z_AIR : zoneFor(o, d, t, foot);
    if (held.kind == 1 && zone == Z_SCRAP) zone = Z_AIR;
    if (held.kind != 1 && (zone == Z_CARTON || zone == Z_TABLE || zone == Z_TRAY || zone == Z_PRESS || zone == Z_LIFT)) zone = Z_AIR;
    if (zone == Z_CARTON && (carton.shut || carton.arrive < 1 || (packed() >= BOX_SIZE))) zone = Z_AIR;
    if (zone != held.zone) { held.zone = zone; if (zone != Z_AIR) fx.haptic(0.12f); }
    const bool home_ = view == View::Tank || view == View::Desk;
    float near = view == View::Pit ? 0.33f : home_ ? clampf(dist_ * 0.62f, 0.16f, 0.36f) : 0.245f;
    if (held.kind == 2 || held.kind == 3) near *= 0.85f;
    if (g) near = 0.172f;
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
    if (held.kind == 1 && !g && (zone == Z_AIR || zone == Z_PAPER || zone == Z_TABLE)) {
        vec3 l = o + d * near;
        float y = zone == Z_PAPER ? DESK_Y + 0.0006f : floorAt(o + d * (hitPlane(o, d, {0, floorAt(l), 0}, {0, 1, 0}) > 0 ? hitPlane(o, d, {0, floorAt(l), 0}, {0, 1, 0}) : near));
        floorT = d.y < -0.06f ? (y + 0.028f - o.y) / d.y : -1;
    }
    bool press = held.turns >= 2 && held.turnT > 0 && floorT > 0 && floorT < (view == View::Pit ? 1.1f : 0.8f);
    if (press) zone = held.zone = Z_AIR == zone ? Z_AIR : zone, t = floorT;
    float want = zone != Z_AIR || press ? t : near;
    held.dist = approach(held.dist, want, held.t < 0.25f ? 9 : 15, dt);
    held.raise = approach(held.raise, zone == Z_TRAY ? 0.070f : 0.f, 12, dt);
    vec3 at = o + d * held.dist + vec3{0, held.raise, 0};
    vec3 was = held.at;
    held.at = at;
    vec3 v = (at - was) / dt;
    vec3 dv = v - held.vel;
    held.vel = held.vel + dv * (1 - std::exp(-20 * dt));
    // ---- how it is turned
    quat face = upright(at, cam.pos);
    quat front = fromMat({{cam.right, cam.up, -cam.fwd}});
    if (home_ && tilt_ < -0.9f) face = front;
    quat q = zone == Z_AIR && !press ? slerp(face, front, 0.75f) : face;
    if (zone == Z_CARTON) q = fromMat({{STAND.c[0], -STAND.c[2], STAND.c[1]}});
    float lean = clampf(-f->v.x * 0.16f, -0.5f, 0.5f), nod = clampf(f->v.y * 0.10f, -0.35f, 0.35f);
    if (!press && zone != Z_CARTON) q = q * axisAngle({0, 0, 1}, lean) * axisAngle({1, 0, 0}, nod);
    held.q = slerp(held.q, q, 1 - std::exp(-13 * dt));
    if (held.kind == 1) {
        phys::Body& b = s.phys.bodies[size_t(a->body)];
        b.held = true, b.grip = lerp(b.grip, held.grip, 0.2f), b.target = at, b.targetQ = held.q, b.wake();
        b.holdForce = press ? 5.f : 4.f, b.holdTorque = press ? 0.25f : 0.10f, b.holdRate = 30, b.holdRateQ = 16;
        shown_ = held.id, shownT_ = 2;
        // tossed about
        held.shakeT -= dt;
        if (length(dv) / dt > 28 && held.shakeT < 0 && !press) held.shakeT = 0.4f, s.feel(*a, S_SHAKE, sat(length(dv) / dt / 90)), a->a.reel = std::min(1.f, a->a.reel + 0.3f);
        rubbing(*a, dt, fx);
        // blood, sweat and fury are slippery
        float res = a->e.mind.resistance(), slick = 0.25f + 0.6f * sat(a->e.bleeding()) + 0.4f * a->e.mind.phys[TEARS] + 0.4f * a->e.mind.phys[SWEAT];
        if (!g && held.t > 1.2f && res > 0.72f && rng.f() < dt * 0.16f * (res - 0.6f) * 3 * slick) {
            fx.play(Snd::Squish, at, 0.5f, 1.3f), fx.haptic(0.6f, 1);
            a->a.utter(Voice::Effort, 0.8f);
            drop(cam.right * rng.range(-0.3f, 0.3f) + vec3{0, 0.35f, 0} + cam.fwd * 0.25f, fx);
            f->role = Touch::Idle;
            return;
        }
        // over the edge of the screen the other bench waits
        if (s.site == FACTORY && !g) {
            float x = f->p.x / aspect();
            edge_ = x > 0.93f && view == View::Inspect ? edge_ + dt : x < 0.07f && view == View::Pack ? edge_ + dt : 0;
            if (edge_ > 0.28f) edge_ = -0.6f, go(view == View::Pack ? View::Inspect : View::Pack);
        }
    } else if (held.kind == 2 || held.kind == 3) {
        int bi = -1;
        if (held.kind == 2) { if (Bit* b = s.bit(held.id)) bi = b->body; } else if (Loose* l = s.looseSleeve(held.id)) bi = l->body;
        if (bi < 0) { held = {}; return; }
        phys::Body& b = s.phys.bodies[size_t(bi)];
        b.held = true, b.grip = {}, b.target = at, b.targetQ = held.q, b.holdForce = 2, b.holdTorque = 0.03f, b.wake();
    }
    if (home_ && !g) {
        float y = f->p.y;
        edge_ = (y > 0.91f && view == View::Tank) || (y < 0.09f && view == View::Desk) ? edge_ + dt : std::min(edge_ + dt, 0.f);
        if (edge_ > 0.25f) edge_ = -0.7f, go(view == View::Tank ? View::Desk : View::Tank);
    }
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
    bool paper = (view == View::Tank || view == View::Desk) && std::fabs(f.x - SHEET.x) < 0.148f && std::fabs(f.z - SHEET.z) < 0.105f && ground < -0.1f;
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
    int n = int(dist * 90) + (rng.f() < std::fmod(dist * 90, 1.f) ? 1 : 0);
    for (int i = 0; i < n; i++)
        s.fluids.emit(f + vec3{rng.range(-0.012f, 0.012f), 0.001f, rng.range(-0.006f, 0.006f)}, held.vel * rng.range(-0.1f, 0.45f) + vec3{rng.range(-0.1f, 0.1f), rng.range(0.05f, 0.35f), rng.range(-0.1f, 0.1f)}, rng.range(0.0005f, 0.0010f), black ? 3 : 2, e.id);
    Crumbs* heap = nullptr;
    for (Crumbs& c : s.crumbs) if (c.black == black && !c.food && length(c.p - vec3{f.x, ground, f.z}) < 0.05f) heap = &c;
    if (!heap) s.crumbs.push_back({{f.x, ground, f.z}, 0.021f, black, 0}), heap = &s.crumbs.back();
    heap->ml += ml;
    heap->p = lerp(heap->p, vec3{f.x, ground, f.z}, 0.02f);
    if (rng.f() < dt * 3) s.feel(a, S_RUBBED, sat(0.35f + v * 0.5f), -1, f, P_BASE);
    if (rng.f() < dt * 14) fx.play(Snd::Rub, f, 0.25f + 0.25f * sat(v), rng.range(0.9f, 1.15f));
    fx.haptic(0.22f);
    if (e.bleeding() > 0.05f && rng.f() < dt * 12) {
        vec2 uv;
        for (size_t k = 0; k < s.fluids.patches.size(); k++)
            if (s.fluids.patches[k].at(f, 0.01f, uv)) s.fluids.stain(int(k), uv, 0.010f, 1, {0.03f, 0, 0.05f, 0}, std::atan2(held.vel.z, held.vel.x), 0.35f);
    }
    if (s.site == FACTORY && !a.escapee && rng.f() < dt * 0.5f) s.misdeeds.push_back({4, 0.25f, f});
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
    bool firm = view == View::Pack;                        // the last test before the box: with everything on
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
    float gap = length(g->p - f->p), scale = 2 * cam.tanX / aspect() * std::max(dot(held.at - cam.pos, cam.fwd), 0.1f);
    float was = held.gap;
    held.gap = gap;
    held.jerk = approach(held.jerk, std::max(0.f, (gap - was) / dt) * scale, 12, dt);
    float pull = (gap - held.gap0) * scale;               // metres in the hand
    held.feelT -= dt, held.creakT -= dt;
    // a slow finger that goes nowhere in particular is a caress
    float slide = length(g->v);
    if (std::fabs(pull) < 0.0022f && slide > 0.02f && slide < 0.55f && g->travel > 0.05f) {
        if (held.feelT < 0) held.feelT = 0.45f, s.feel(*a, S_STROKE, 0.8f, -1, held.at), fx.play(Snd::Swish, held.at, 0.10f, 1.5f), fx.haptic(0.08f);
        return;
    }
    if (pull < -0.0015f) {                                 // squeezing
        float k = sat(-pull / 0.010f);
        a->stretch = -0.10f * k;
        if (held.feelT < 0) held.feelT = 0.35f, s.feel(*a, S_SQUEEZE, k, -1, held.at, P_BELLY), fx.haptic(0.2f + 0.3f * k), fx.play(Snd::Squish, held.at, 0.15f + 0.2f * k, 0.9f);
        return;
    }
    pull = std::max(pull, 0.f);
    if (held.mode == Held::Coat) {
        // friction first, then it slips
        float slip = std::max(0.f, pull * 1000 - 2.0f) * (0.75f + 0.5f * e.sleeve.loose);
        a->tug = pull > 0.0008f ? 1.f : a->tug;
        if (pull > 0.0008f && held.feelT < 0) held.feelT = 0.30f, s.feel(*a, S_SLEEVE_TUG, sat(0.4f + slip / 20), -1, held.at), fx.haptic(0.18f);
        float target = -std::min(slip, 40.f), before = e.sleeve.shift;
        e.sleeve.shift = std::min(e.sleeve.shift, approach(e.sleeve.shift, target, 18, dt));
        if (before - e.sleeve.shift > 0.25f && held.creakT < 0) held.creakT = 0.12f, fx.play(Snd::SleeveSlide, held.at, 0.5f, rng.range(0.9f, 1.2f));
        if (e.sleeve.shift < -24) {
            if (Loose* l = s.strip(*a, fx, true)) {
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
        held.force = pull * 2600;
        a->order = {Act::Reach, cam.pos + cam.right * ((g->p.x / aspect() * 2 - 1) * cam.tanX * 0.17f) + cam.up * ((1 - g->p.y * 2) * cam.tanX / aspect() * 0.17f) + cam.fwd * 0.165f, 1.4f, 0.2f};
        if (held.feelT < 0 && held.force > 2) held.feelT = 0.3f, s.feel(*a, S_STRETCH, sat(held.force / hold), -1, held.at, held.side ? P_ARM_R : P_ARM_L), fx.haptic(0.2f + 0.3f * sat(held.force / hold));
        if (held.force > hold) {
            held.breakT += dt;
            if (held.breakT > 0.10f) {
                s.severArm(*a, held.side, rng.range(0.06f, 0.35f), 0, fx);
                held.second = -1, held.mode = Held::None, g->role = Touch::Idle;
            }
        } else held.breakT = 0;
        return;
    }
    // ---- a straight pull along the body
    float limit = (PULL_BREAK_BASE + PULL_BREAK_SPAN * e.pull) * (1 - 0.8f * e.damage()) * (1 - 0.35f * e.crack);
    held.force = pull * 3600;
    float k = held.force / limit;
    vec3 far = s.worldToRest(*a, cam.pos + cam.right * ((g->p.x / aspect() * 2 - 1) * cam.tanX * 0.17f) + cam.up * ((1 - g->p.y * 2) * cam.tanX / aspect() * 0.17f) + cam.fwd * 0.172f);
    a->neckY = clampf(far.y < 35 ? 20.f : 41.f, 14, 46);
    a->stretch = 0.055f * std::min(held.force / 30, 2.2f) + 0.05f * sat(k), a->neck = 0.55f * smooth(0.55f, 1, k);
    if (held.force > 3 && held.feelT < 0) held.feelT = 0.34f, s.feel(*a, S_STRETCH, sat(0.25f + 0.75f * k), -1, held.at, P_BELLY);
    if (held.force > 6 && held.creakT < 0) held.creakT = lerp(0.35f, 0.12f, sat(k)), fx.play(Snd::Creak, held.at, 0.15f + 0.4f * sat(k), 0.8f + 0.6f * sat(k));
    fx.haptic(0.10f + 0.35f * sat(k));
    if (held.force >= PULL_PASS_N && k < 1) {
        held.holdT += dt;
        if (held.holdT > 0.5f && e.seenPull < 0) {
            e.seenPull = sat(e.pull + 0.02f * rng.normal());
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
    float share = clampf(rng.range(0.035f, 0.085f) + 0.26f * violence * violence, 0.03f, 0.40f);
    vec3 n = normalize(vec3{rng.chance(0.5f) ? rng.range(0.35f, 0.9f) : rng.range(-0.9f, -0.35f), -rng.range(0.55f, 1.1f), rng.range(-0.25f, 0.25f)});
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
    s.sever(a, n, hi, 0, fx);
    shake_ = std::min(1.f, shake_ + 0.5f);
    held.second = -1, held.mode = Held::None, held.force = 0;
    for (Touch& t : touches) if (t.role == Touch::Second) t.role = Touch::Idle;
}

// ------------------------------------------------------------------------------------------------ letting go
void Game::putDown(Actor& a, vec3 foot, float yaw, float dur, int then) {
    Stage& s = stage();
    phys::Body& b = s.phys.bodies[size_t(a.body)];
    Slide k;
    k.id = a.e.id, k.q0 = b.q, k.q1 = axisAngle({0, 1, 0}, yaw), k.t = 0, k.dur = dur, k.then = then;
    if (then == Z_CARTON) boxSlot(a.slot, foot, k.q1);
    k.from = b.p, k.to = foot + rotate(k.q1, (a.e.centre() - vec3{0, then == Z_CARTON ? 0 : a.e.lo.y, 0}) * 0.001f) + (then == Z_CARTON ? vec3{} : vec3{0, 0.0006f, 0});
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
        b.held = true, b.grip = {}, b.target = k.from + (way - up * rise) * ta + up * (rise * tb), b.targetQ = slerp(k.q0, k.q1, t), b.holdForce = 5, b.holdTorque = 0.2f, b.holdRate = 40, b.holdRateQ = 30, b.mask = k.t < 0.7f ? 0 : 1, b.wake();       // lifted over the heads of the others
        if (k.t < 1.12f) continue;
        a->thrown = 0;
        if (k.then == Z_CARTON) {
            // lies in its slot, held by the walls: it may still wriggle
            b.target = k.to, b.targetQ = k.q1, b.holdForce = 0.9f, b.holdTorque = 0.012f, b.holdRate = 20, b.holdRateQ = 9, b.mask = 0;
        } else b.held = false, b.v = b.w = {};
        fx.play(k.then == Z_CARTON || k.then == Z_TRAY ? Snd::Card : Snd::Tap, k.to, 0.35f, rng.range(0.9f, 1.1f)), fx.haptic(0.2f, 1);
        slides_.erase(slides_.begin() + long(i--));
    }
}
void Game::drop(vec3 vel, Fx& fx) {
    Stage& s = stage();
    if (held.kind == 1) {
        if (Actor* a = s.find(held.id)) {
            phys::Body& b = s.phys.bodies[size_t(a->body)];
            a->held = false, a->tug = 0, a->stretch = a->neck = 0;
            a->place = s.site == PIT ? AT_PIT : s.site == HOME ? AT_HOME : AT_LOOSE;
            b.held = false, b.v = vel, b.wake();
            if (a->e.sleeve.shift < 0 && a->e.sleeve.shift > -20) a->e.sleeve.shift *= 0.5f;
            s.feel(*a, S_RELEASED, 0.6f);
        }
    } else if (held.kind == 2) {
        if (Bit* b = s.bit(held.id)) b->held = false, s.phys.bodies[size_t(b->body)].held = false, s.phys.bodies[size_t(b->body)].v = vel;
    } else if (held.kind == 3) {
        if (Loose* l = s.looseSleeve(held.id)) l->held = false, s.phys.bodies[size_t(l->body)].held = false, s.phys.bodies[size_t(l->body)].v = vel;
    } else if (held.kind == 5) jarWhite += held.ml;
    else if (held.kind == 6) jarBlack += held.ml;
    else if (held.kind == 7) noodles++;
    else if (held.kind == 8) drinks++;
    else if (held.kind == 9) coats.push_back(held.pattern);
    (void)fx;
    held = {};
}
void Game::release(vec2 v, Fx& fx) {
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
    if (h.kind >= 5) {
        int z = zoneFor(o, d, t, foot);
        if (h.kind == 9) {
            Stage::Pick k = s.pick(o, d, 0.012f);
            Actor* w = k.kind == 1 ? s.find(k.id) : nullptr;
            if (w && w->e.naked() && !w->e.dead) {
                Sleeve n;
                n.pattern = h.pattern, n.loose = rng.range(0.05f, 0.25f);
                s.dress(*w, n, fx), fx.haptic(0.4f, 1);
                held = {};
                return;
            }
        } else if (z == Z_TANK) {
            Crumbs c;
            c.p = {foot.x, 0, foot.z}, c.ml = h.ml, c.black = h.kind == 6, c.food = h.kind == 7 ? 1 : h.kind == 8 ? 2 : 0;
            s.crumbs.push_back(c);
            vec3 from{foot.x, tankSize().y * 0.7f, foot.z};
            if (h.kind <= 6) s.fluids.spray(from, {0, -1, 0}, 0.2f, 0.5f, 40, 0.0008f, h.kind == 6 ? 3 : 2);
            else if (h.kind == 8) s.fluids.spray(from, {0, -1, 0}, 0.3f, 0.3f, 30, 0.0016f, 1);
            fx.play(h.kind == 8 ? Snd::Pour : Snd::Rub, from, 0.5f, 1.2f), fx.haptic(0.3f);
            s.tell(S_CRUMB_SEEN, c.p, 0.5f, h.kind == 6 ? 0.5f : 0.9f);
            held = {};
            return;
        }
        drop({}, fx);
        return;
    }
    // ---- into the pocket
    if (b == B_POCKET && h.kind == 1 && a && s.site == FACTORY) {
        if (int(pocket.size()) < POCKET_MAX && !a->e.dead) {
            s.feel(*a, S_POCKETED, 1);
            vec3 at = h.at;
            bool runaway = a->escapee;
            drop({}, fx);
            auto up = factory.take(h.id);
            up->place = AT_POCKET, up->escapee = false, up->tile = (tiles.drop(up->tile), -1);
            pocket.push_back(std::move(up));
            // taking a runaway home is the one theft nobody minds
            if (!runaway) factory.misdeeds.push_back({2, 0.8f, at});
            fx.play(Snd::Swish, ear, 0.6f, 0.7f), fx.haptic(0.5f, 1);
            return;
        }
        fx.play(Snd::Deny, ear, 0.3f, 1), pocketFlash_ = 1;
        drop({}, fx);
        bool taken = false;
        for (auto& w : s.actors) taken |= w->place == AT_TABLE;
        putDown(*a, taken ? vec3{0.105f, 0, 0.02f} : vec3{0, 0.036f, 0}, 0, 0.4f, taken ? Z_AIR : Z_TABLE);
        return;
    }
    float speed = length(v);
    int zone = zoneFor(o, d, t, foot);
    // ---- pieces and sleeves
    if (h.kind == 2 || h.kind == 3) {
        if (h.kind == 3) {
            Stage::Pick k = s.pick(o, d, 0.012f);
            if (k.kind != 1) {                          // the held sleeve itself lies in front: look past it
                float best = 1e9f;
                for (auto& w : s.actors) {
                    phys::Box x = s.boxOf(*w);
                    x.h += vec3{0.012f, 0.012f, 0.012f};
                    float q = phys::rayBox(o, d, x);
                    if (q > 0 && q < best) best = q, k.kind = 1, k.id = w->e.id;
                }
            }
            Actor* w = k.kind == 1 ? s.find(k.id) : nullptr;
            Loose* l = s.looseSleeve(h.id);
            if (w && l && w->e.naked() && !w->e.dead && w->e.volume > 0.55f) {
                Sleeve sl = l->s;
                s.removeBody(l->body);
                std::erase_if(s.loose, [&](const Loose& q) { return q.id == h.id; });
                held = {};
                s.dress(*w, sl, fx), fx.haptic(0.4f, 1);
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
        vec3 fly = speed > 1.2f ? cam.right * (v.x * 0.5f) + cam.up * (-v.y * 0.5f) + cam.fwd * speed * 0.8f : vec3{0, -0.1f, 0};
        drop(fly, fx);
        return;
    }
    if (!a) { held = {}; return; }
    a->tug = 0, a->stretch = a->neck = 0;
    // ---- thrown
    if (speed > 1.75f && h.t > 0.08f) {
        float k = std::min(speed, 6.5f);
        vec3 dir;
        if (v.y > 0.62f * speed) dir = normalize(cam.fwd * 0.9f - vec3{0, 1.6f, 0} + cam.right * (v.x / speed) * 0.4f);                 // slammed down
        else dir = normalize(cam.fwd * 1.5f + cam.right * (v.x / speed) * 1.1f + vec3{0, 0.32f + 0.35f * std::max(0.f, -v.y / speed), 0});
        vec3 vel = dir * (1.25f * k + 0.9f);
        phys::Body& body = s.phys.bodies[size_t(a->body)];
        drop(vel, fx);
        body.w = cam.right * (-2.4f * k * (0.5f + rng.f())) + vec3{0, rng.range(-3, 3), rng.range(-3, 3)};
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
        case Z_TABLE:
            drop({}, fx);
            for (auto& w : s.actors)                        // one at a time
                if (w->e.id != h.id && w->place == AT_TABLE) s.phys.bodies[size_t(w->body)].impulse({0.02f, 0.012f, 0.01f}, s.foot(*w) + vec3{0, 0.05f, 0}), s.feel(*w, S_PUSHED, 0.5f);
            putDown(*a, {0, 0.036f, 0}, yaw, 0.20f, Z_TABLE);
            return;
        case Z_TRAY: {
            int best = -1;
            float bd = 1e9f;
            for (int i = 0; i < TRAY_COLS * TRAY_ROWS; i++) {
                bool used = false;
                for (auto& w : s.actors) used |= w->place == AT_TRAY && w->slot == i;
                float q = len2(trayFoot(i) - foot);
                if (!used && q < bd) bd = q, best = i;
            }
            drop({}, fx);
            if (best < 0) { putDown(*a, {0.10f, 0, 0.01f}, yaw, 0.25f, Z_AIR); return; }
            vec3 to = trayFoot(best);
            putDown(*a, to, std::atan2(cam.pos.x - to.x, cam.pos.z - to.z), 0.26f, Z_TRAY);
            a->place = AT_TRAY, a->slot = best, a->passed = true, a->escapee = false;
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
            putDown(*a, {}, 0, 0.20f, Z_CARTON);
            s.feel(*a, S_BOXED, 1, -1, STAND_AT);
            s.tell(S_SEE_CHOSEN, STAND_AT, 0.6f, 0.6f, a->e.id, a->e.id);
            fx.haptic(0.35f, 1);
            return;
        }
        case Z_CHUTE:
            if (s.phys.statics[size_t(chuteLid_)].on) { fx.play(Snd::Deny, CHUTE, 0.6f, 0.8f), red_ = 1.5f; break; }
            drop({(CHUTE.x - h.at.x) * 3, -0.35f, (CHUTE.z - h.at.z) * 3}, fx);
            s.feel(*a, S_CHUTE_DROP, 1, -1, CHUTE);
            s.tell(S_SEE_THROWN, CHUTE, 0.5f, 0.5f, a->e.id, a->e.id);
            fx.play(Snd::Swish, CHUTE, 0.4f, 0.6f);
            return;
        case Z_PRESS:
            if (inPress_) break;
            drop({}, fx);
            putDown(*a, PRESS, std::atan2(cam.pos.x - PRESS.x, cam.pos.z - PRESS.z), 0.24f, Z_PRESS);
            return;
        case Z_LIFT:
            if (inLift_ || liftState_) break;
            drop({}, fx);
            putDown(*a, LIFT, std::atan2(cam.pos.x - LIFT.x, cam.pos.z - LIFT.z), 0.24f, Z_LIFT);
            return;
        case Z_TANK: {
            vec3 z = tankSize();
            drop({}, fx);
            putDown(*a, {clampf(foot.x, -z.x / 2 + 0.019f, z.x / 2 - 0.019f), 0, clampf(foot.z, -z.z / 2 + 0.013f, z.z / 2 - 0.013f)}, yaw, 0.26f, Z_TANK);
            return;
        }
        case Z_PAPER:
            drop({}, fx);
            putDown(*a, {foot.x, DESK_Y + 0.0006f, foot.z}, yaw, 0.20f, Z_PAPER);
            return;
        default: break;
    }
    // bare floor: the hand lowers it, unless it is high above everything
    vec3 at = o + d * h.dist;
    float y = floorAt(at), k = d.y < -0.05f ? (y + 0.028f - o.y) / d.y : -1;
    if (k > 0) y = floorAt(o + d * k), k = (y + 0.028f - o.y) / d.y;
    drop({h.vel.x * 0.25f, std::min(0.f, h.vel.y) * 0.2f, h.vel.z * 0.25f}, fx);
    if (k > 0 && k < (s.site == PIT ? 1.15f : 0.95f)) {
        vec3 g = o + d * k;
        if (s.site == HOME) g.x = clampf(g.x, -0.62f, 0.62f), g.z = clampf(g.z, 0.13f, 0.40f);
        else if (s.site == PIT) g.x = clampf(g.x, -0.58f, 0.58f), g.z = clampf(g.z, -0.57f, 0.14f);
        else g.x = clampf(g.x, -0.36f, 1.2f), g.z = clampf(g.z, -0.49f, 0.30f);
        bool belt = false;
        if (s.site == FACTORY) {
            vec3 r = g - BELT_END;
            float along = dot(r, BELT_DIR), side = std::fabs(r.x * -0.6f + r.z * 0.8f);
            belt = along < 0 && along > -0.5f && side < 0.04f;
            if (belt) g = BELT_END + BELT_DIR * along, y = BELT_END.y;
        }
        putDown(*a, {g.x, y, g.z}, yaw, 0.12f + 0.25f * sat(length(vec3{g.x, y, g.z} - at)), Z_AIR);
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
    a->a.pulse = std::min(1.f, a->a.pulse + 0.3f);
    if (a->tile >= 0 && r.y > 40) s.fluids.onBody(a->tile, r, {0, 0, 1}, 2, 8, {0.3f, 0.5f, 0, 0});     // wipes a tear away
    shown_ = a->e.id, shownT_ = 3;
    fx.play(Snd::Tap, t.hit, 0.3f, rng.range(0.9f, 1.2f)), fx.haptic(0.35f);
}

// ---------------------------------------------------------------------------------------------------- tools
void Game::useTool(Touch& t, float dt, Fx& fx) {
    Stage& s = stage();
    vec3 o, d;
    ray(t.p, o, d);
    Stage::Pick k = s.pick(o, d, 0.001f);
    float speed = length(t.v);
    if (speed > 0.15f) toolDir_ = lerp(toolDir_, t.v * (1 / speed), 0.25f);
    if (tool == T_CLOTH) {
        // the nearest wall or floor under the finger
        int hit = -1;
        float best = 1e9f;
        vec2 uv{};
        for (size_t i = 0; i < s.fluids.patches.size(); i++) {
            const Patch& p = s.fluids.patches[i];
            float q = hitPlane(o, d, p.o, p.n);
            if (q <= 0 || q > best || dot(d, p.n) > 0) continue;
            vec2 w;
            if (p.at(o + d * q, 0.01f, w)) best = q, hit = int(i), uv = w;
        }
        wipeT_ = std::max(0.f, wipeT_ - dt);
        if (k.kind == 1 && k.t < best - 0.01f) {           // washing one of them
            Actor* a = s.find(k.id);
            toolAt_ = k.p, toolN_ = -d;
            if (a && speed > 0.1f) {
                a->e.dirt = std::max(0.f, a->e.dirt - 0.25f * dt), a->e.mould = std::max(0.f, a->e.mould - 0.05f * dt);
                vec3 r = s.worldToRest(*a, k.p);
                if (a->tile >= 0) s.fluids.onBody(a->tile, r, std::fabs(r.x) > 14 ? vec3{sgn(r.x), 0, 0} : vec3{0, 0, sgn(r.z)}, 7, 8, {0.25f, 0.5f, 0.03f, 0.1f});
                wipeT_ = 0.15f;
                if (rng.f() < dt * 2.2f) s.feel(*a, S_WIPED, 0.7f, -1, k.p);
                if (rng.f() < dt * 6) fx.play(Snd::Wipe, k.p, 0.2f, 1.3f);
            }
            wipePatch_ = -1;
            return;
        }
        if (hit < 0) { wipePatch_ = -1; toolAt_ = o + d * 0.5f; return; }
        const Patch& p = s.fluids.patches[size_t(hit)];
        toolAt_ = o + d * best, toolN_ = p.n;
        if (wipePatch_ == hit) {
            vec3 mv = toolAt_ - wipeLast_;
            float len = length(mv);
            if (len > 0.003f) {
                vec2 a;
                p.at(wipeLast_, 1, a);
                float off = s.fluids.wipe(hit, a, uv, 0.034f, 1 - 0.55f * sat(clothBlood_ * 0.06f));
                clothBlood_ += off * 0.35f, clothDirt_ = sat(clothDirt_ + off * 0.02f);
                wipeT_ = 0.2f;
                if (off > 0.02f) {
                    fx.haptic(0.10f);
                    if (rng.f() < 0.25f) s.tell(S_CLEANED_PLACE, toolAt_, 0.6f, sat(0.25f + off));
                }
                if (rng.f() < 0.2f + len * 6) fx.play(Snd::Wipe, toolAt_, 0.16f + 0.2f * sat(off * 4), rng.range(0.85f, 1.2f));
                wipeLast_ = toolAt_;
            }
        } else wipePatch_ = hit, wipeLast_ = toolAt_;
        clothBlood_ = std::max(0.f, clothBlood_ - dt * 0.35f);  // it is rinsed now and then
        return;
    }
    // ---- a blade
    int kind = tool == T_KNIFE ? 2 : 1;
    int over = k.kind == 1 || k.kind == 2 ? k.id : 0;
    float depth = over ? k.t : cutId_ ? length(toolAt_ - o) : std::min(d.y < -0.05f ? (floorAt(toolAt_) + 0.03f - o.y) / d.y : 0.5f, view == View::Pit ? 1.0f : 0.75f);
    toolAt_ = lerp(toolAt_, o + d * depth, dt > 0 ? 1 - std::exp(-22 * dt) : 1.f), toolN_ = -d;
    if (over && !cutId_ && k.kind == 1) {
        cutId_ = over, cutIn_ = t.last;
        if (Actor* a = s.find(over)) s.feel(*a, kind == 1 ? S_SCISSORS_NEAR : S_KNIFE_NEAR, 1, -1, k.p);
        fx.play(Snd::Blade, k.p, 0.35f, 1.1f);
    } else if (cutId_ && over != cutId_) {
        cutAlong(cutId_, cutIn_, t.p, kind, fx);
        cutId_ = 0;
    }
    jaw_ = approach(jaw_, cutId_ ? 0.28f : 0.62f, 12, dt);
}
void Game::endTool(Touch& t, Fx& fx) {
    if (cutId_ && (tool == T_SCISSORS || tool == T_KNIFE)) {
        // stopped half way: it snips as far as it got, if that was far enough
        if (length(t.p - cutIn_) > 0.05f) {
            vec2 n = (t.p - cutIn_) * (1 / length(t.p - cutIn_));
            cutAlong(cutId_, cutIn_, t.p + n * 0.02f, tool == T_KNIFE ? 2 : 1, fx);
        } else if (Actor* a = stage().find(cutId_)) stage().feel(*a, S_POKE, 1, -1, toolAt_), fx.haptic(0.4f);
    }
    cutId_ = 0;
}
// Cuts along a stroke across the screen: the plane through the eye and both ends of it.
void Game::cutAlong(int id, vec2 a, vec2 b, int kind, Fx& fx) {
    Stage& s = stage();
    Actor* w = s.find(id);
    jaw_ = 0.02f;
    if (!w || length(b - a) < 0.02f) return;
    vec3 o, da, db;
    ray(a, o, da), ray(b, o, db);
    // arms that lie across the stroke go first
    for (int k = 0; k < 2; k++) {
        if (w->e.arm[size_t(k)].cut < 0.08f) continue;
        vec2 q[3];
        if (!project(w->arms[k].s, q[0]) || !project(w->arms[k].e, q[1]) || !project(w->arms[k].w, q[2])) continue;
        for (int i = 0; i < 2; i++) {
            vec2 r = b - a, e = q[i + 1] - q[i], m = q[i] - a;
            float den = r.x * e.y - r.y * e.x;
            if (std::fabs(den) < 1e-7f) continue;
            float u = (m.x * e.y - m.y * e.x) / den, v = (m.x * r.y - m.y * r.x) / den;
            float at = (float(i) + v) * 0.5f;
            if (u > 0 && u < 1 && v >= 0 && v <= 1 && at > 0.08f && at < w->e.arm[size_t(k)].cut) { s.severArm(*w, k, at, kind, fx); break; }
        }
    }
    vec3 n = normalize(cross(da, db));
    vec3 r = body::dirLocal(w->g, n);
    float d = dot(r, s.worldToRest(*w, cam.pos));
    bool escapee = w->escapee;
    size_t deeds = s.misdeeds.size();
    // a skilled blade takes nothing but skin
    if (kind == 2) {
        float beyond = w->e.share(r, d);
        if (beyond > 0.0005f && beyond < 0.045f && s.site == HOME) {
            w->e.shave(r, d);
            s.refit(*w);
            float ml = beyond * 33.6f * CRUMB_BULK;
            vec3 at = toolAt_;
            float y = floorAt(at);
            s.crumbs.push_back({{at.x, y, at.z}, ml + 0.021f, false, 0});
            s.fluids.spray(at, {0, 0.6f, 0.3f}, 0.4f, 1, 26, 0.0008f, 2, id);
            s.feel(*w, S_KNIFE_CUT, 0.45f, -1, at);
            fx.play(Snd::Slice, at, 0.6f, 1.3f), fx.haptic(0.35f, 1);
            return;
        }
    }
    s.sever(*w, r, d, kind, fx);
    if (escapee || s.site != FACTORY) s.misdeeds.resize(deeds);        // whoever ran away may be dealt with
    shake_ = std::min(1.f, shake_ + 0.35f);
}
