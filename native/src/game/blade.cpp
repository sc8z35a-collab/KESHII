// Scissors and knife: laid on first, seen to lie right, and only then pressed home, a few millimetres at a time.
#include "game/game.h"

using namespace mind;
using namespace rules;

static const vec4 CHALK{0.96f, 0.95f, 0.90f, 1}, BLOODY{0.93f, 0.10f, 0.07f, 1};
constexpr float JAW = 0.034f;                              // where on the blades the rubber lies, from the pivot
static float side_(float x) { return x < 0 ? -1.f : 1.f; }

// Where the edge would go in if it closed under this finger. Nothing is touched yet.
bool Game::aimBlade(vec2 p, int only, Snip& k) const {
    const Stage& s = stage();
    vec3 o, d;
    ray(p, o, d);
    // the body under the finger
    const Actor* who = nullptr;
    float t = 1e9f;
    for (auto& up : s.actors) {
        if (up->hidden || up->held || (only && up->e.id != only) || !reachable(s.boxOf(*up).c)) continue;
        float q = phys::rayBox(o, d, s.boxOf(*up));
        if (q > 0 && q < t) t = q, who = up.get();
    }
    // an arm is thin: whoever aims at one means it, unless the trunk stands before it
    float best = 1e9f;
    const Actor* owner = nullptr;
    int arm = -1;
    float at = 0;
    for (auto& up : s.actors) {
        const Actor& a = *up;
        if (a.hidden || a.held || (only && a.e.id != only) || !reachable(s.boxOf(a).c)) continue;
        for (int i = 0; i < 2; i++) {
            const float whole = a.e.arm[size_t(i)].cut;
            if (whole < 0.12f) continue;
            vec3 j[3] = {a.arms[i].s, a.arms[i].e, a.arms[i].w};
            j[2] = j[2] + normalize(j[2] - j[1]) * 0.005f;   // and the hand
            vec2 q[3];
            if (!project(j[0], q[0]) || !project(j[1], q[1]) || !project(j[2], q[2])) continue;
            float z = dot(j[1] - cam.pos, cam.fwd), px = aspect() / (z * 2 * cam.tanX);      // screen heights per metre
            for (int n = 0; n < 2; n++) {
                vec2 e = q[n + 1] - q[n], m = p - q[n];
                float v = clampf(dot(m, e) / std::max(dot(e, e), 1e-7f), 0, 1), far = length(m - e * v), f = (float(n) + v) * 0.5f;
                bool before = !who || length(lerp(j[n], j[n + 1], v) - o) < t + 0.003f;
                if (!before || f > whole + 0.03f || far > 0.0030f * px + (who ? 0.f : 0.016f) || far > best) continue;
                best = far, owner = &a, arm = i, at = clampf(f, 0.09f, std::min(0.96f, whole - 0.04f));
            }
        }
    }
    float turn = k.turn;
    if (owner) {
        k = Snip{};
        k.id = owner->e.id, k.arm = arm, k.at = at, k.need = 5.0f, k.from = -2.5f;
        return true;
    }
    if (!who) return false;
    const Eraser& e = who->e;
    vec3 r = s.worldToRest(*who, o + d * t), c = e.centre(), h = vmax(e.half(), vec3{1, 1, 1}), v = {(r.x - c.x) / h.x, (r.y - c.y) / h.y, (r.z - c.z) / h.z};
    r = vmin(vmax(r, e.lo + vec3{1.0f, 1.0f, 0}), e.hi - vec3{1.0f, 1.0f, 0});
    Snip n;
    n.id = e.id, n.turn = turn;
    float ax = std::fabs(v.x), ay = std::fabs(v.y), az = std::fabs(v.z);
    // the outer part comes off, the smaller the nearer the finger is to the edge: near a side a strip, near a corner the corner
    if (az >= ax && az >= ay) {
        n.f = {0, 0, side_(v.z)};
        vec2 m{side_(v.x) * smooth(0.45f, 1.0f, ax), side_(v.y) * (0.30f + 0.70f * smooth(0.f, 0.7f, ay))};       // straight across, unless near a side
        float cs = std::cos(turn), sn = std::sin(turn) * n.f.z;
        m = m * (1 / length(m));
        n.n = {m.x * cs - m.y * sn, m.x * sn + m.y * cs, 0};
        n.half = h.z;
    } else if (ax >= ay) n.f = {side_(v.x), 0, 0}, n.n = {0, side_(v.y), 0}, n.half = h.x;
    else n.f = {0, side_(v.y), 0}, n.n = {side_(v.x), 0, 0}, n.half = 12;
    n.spot = r;
    n.d = dot(n.n, r);
    if (dot(n.n, {0, 58, 5}) > n.d) n.n = -n.n, n.d = -n.d;       // the face stays with its owner
    n.u = cross(n.f, n.n);
    // the handles are on the right, below
    vec3 w = body::dirWorld(who->g, n.u);
    if (dot(w, cam.right * 0.62f - cam.up * 0.78f) > 0) n.u = -n.u;
    vec3 mid = r - n.f * dot(n.f, r - c);                         // half way through
    float t0 = 1e9f, t1 = -1e9f;
    for (float q = -82; q <= 82; q += 0.5f) if (e.holds(mid + n.u * q)) t0 = std::min(t0, q), t1 = std::max(t1, q);
    if (t1 < t0) return false;
    n.from = t0, n.need = std::max(t1 - t0, 1.5f);
    k = n;
    return true;
}
// Leaves the rubber again. What has been cut into stays cut into.
void Game::liftBlade(Fx& fx) {
    Stage& s = stage();
    Actor* a = snip.id ? s.find(snip.id) : nullptr;
    unpinBlade();
    if (a && snip.arm < 0 && snip.deep > 0.6f && tool == T_KNIFE) {
        // a knife that comes out again has taken nothing away: it leaves a slit, the longer the deeper
        const float l = std::min(snip.deep, 24.f);
        a->e.slash(snip.spot + snip.u * (snip.from + 0.5f * l), snip.f, snip.u, 0.5f * l + 0.8f, 1.2f + 0.34f * l), s.refit(*a);
        if (a->tile < 0) a->tile = s.tiles->take(a->e.id, fx);
        s.feel(*a, S_KNIFE_CUT, std::min(0.25f + 0.05f * l, 1.f), -1, s.restToWorld(*a, snip.spot));
    } else if (a && snip.arm < 0 && snip.deep > 1.2f) {
        int n = 1 + int(snip.deep > 9);
        for (int i = 0; i < n; i++) {
            vec3 q = snip.spot + snip.u * (snip.from + std::min(snip.deep, 18.f) * (float(i) + 0.45f) / float(n));
            if (a->e.gouge(q, 1.5f, true)) s.refit(*a);
        }
        if (a->tile < 0) a->tile = s.tiles->take(a->e.id, fx);
        s.feel(*a, S_POKE, 0.6f, -1, s.restToWorld(*a, snip.spot));
    } else if (a && snip.arm >= 0 && snip.deep > 0.8f) {
        Limb& l = a->e.arm[size_t(snip.arm)];
        l.sore = 1, l.blood = sat(l.blood + 0.5f), l.bleed = std::max(l.bleed, 0.25f);
    }
    snip = {};
}
void Game::bladeDown(Touch& t, Fx& fx) {
    t.role = Touch::Tool, t.part = 0;
    if (snip.id) {
        vec2 a, b;
        bool seen = project(bladeSpot_, a), grip = project(bladeGrip_, b);
        // the handles swing the cut around the spot
        if (seen && grip && snip.arm < 0 && snip.deep < 0.3f && length(t.p - b) < 0.09f && length(t.p - b) < length(t.p - a)) { t.part = 2; return; }
        if (seen && length(t.p - a) < 0.10f) { t.part = 1, bladeAim_ = a; return; }
    }
    Snip k;
    k.turn = 0;
    if (!aimBlade(t.p, 0, k)) {
        t.role = Touch::Look, t.part = 9;                  // nobody there: the finger turns the head; a mere tap takes the blades away
        return;
    }
    if (snip.id) liftBlade(fx);
    snip = k, t.part = 1, bladeAim_ = t.p;
    if (Actor* a = stage().find(k.id)) {
        vec3 at = k.arm >= 0 ? a->arms[k.arm].e : stage().restToWorld(*a, k.spot);
        stage().feel(*a, tool == T_KNIFE ? S_KNIFE_NEAR : S_SCISSORS_NEAR, 1, -1, at);
        fx.play(Snd::Blade, at, 0.35f, tool == T_KNIFE ? 1.4f : 1.1f), fx.haptic(0.3f, 1);
    }
}
void Game::bladeMove(Touch& t, vec2 d, Fx& fx) {
    if (!snip.id || (d.x == 0 && d.y == 0)) return;
    if (t.part == 2) {
        vec2 a;
        if (!project(bladeSpot_, a)) return;
        vec2 m = t.last - a, q = t.p - a;
        if (length(q) < 0.02f || length(m) < 0.02f) return;
        Snip k = snip;
        float was = snip.turn;
        k.turn = was - std::atan2(m.x * q.y - m.y * q.x, dot(m, q));
        if (aimBlade(a, snip.id, k) && k.arm < 0) k.pinned = snip.pinned, k.feelT = snip.feelT, snip = k; else snip.turn = was;
        return;
    }
    if (snip.deep > 0.3f) {                                // it is stuck in the rubber until pulled out
        if (length(t.p - t.p0) < 0.05f) return;
        int id = snip.id;
        liftBlade(fx);
        snip.id = id, t.p0 = t.p;
    }
    bladeAim_ = bladeAim_ + d;
    Snip k = snip;
    if (aimBlade(bladeAim_, snip.id, k)) {
        if (k.arm != snip.arm) fx.haptic(0.15f);
        k.pinned = snip.pinned, k.feelT = snip.feelT, snip = k;
    }
}
// Whoever has laid the blades on bends down to see what he is doing, and stays there until they are put away.
void Game::leanIn() {
    if (!snip.id || atHome()) return;
    float share = 0.070f * aspect() / (2 * cam.tanX * std::max(dot(bladeSpot_ - cam.pos, cam.fwd), 0.1f));
    if (share > 0.46f) return;
    vec3 r = bladeSpot_ - pos_;
    if (!lean_) back_ = gaze();
    lean_ = true;
    goal_.lens = clampf(0.070f * aspect() / (2 * length(r) * 0.62f), 0.12f, gaze().lens);
    goal_.yaw = std::atan2(r.x, -r.z) + std::atan(goal_.lens * 0.12f), goal_.pitch = std::asin(clampf(r.y / length(r), -1, 1));
    glide_ = 1, yawV_ = pitchV_ = 0;
}
void Game::blade(float dt, Fx& fx) {
    const bool out = tool == T_SCISSORS || tool == T_KNIFE;
    if (!out) {
        if (snip.id) liftBlade(fx);
        bladeShow_ = 0;
        if (lean_ && !atHome()) lean_ = false, goal_ = back_, glide_ = 1;
        return;
    }
    Stage& s = stage();
    Actor* a = snip.id ? s.find(snip.id) : nullptr;
    if (snip.id && (!a || a->held || a->hidden || (snip.arm >= 0 && a->e.arm[size_t(snip.arm)].cut < snip.at + 0.02f))) {
        if (a && !a->held) unpinBlade();
        snip = {}, a = nullptr;
    }
    bool on = false;
    for (const Touch& t : touches) on |= t.role == Touch::Button && t.button == B_SQUEEZE;
    const bool knife = tool == T_KNIFE;
    bladeShow_ = std::min(1.f, bladeShow_ + dt * 5);
    // ---- in the hand: low on the right, ready
    vec3 at = cam.pos + cam.fwd * 0.200f + cam.right * (0.200f * cam.tanX * 0.50f) - cam.up * (0.200f * cam.tanX / aspect() * 1.10f);
    const float small = 1.55f * cam.tanX / aspect();        // the same size on the screen through every lens
    vec3 dir = normalize(cam.up * 0.80f - cam.right * 0.50f + cam.fwd * 0.42f), open = normalize(cam.right * 0.80f + cam.up * 0.50f);
    float jaw = 0.30f;
    if (a) {
        vec3 E, U, F, N;
        float half;
        if (snip.arm >= 0) {
            const ArmGpu& l = a->arms[snip.arm];
            float q = snip.at * 2;
            vec3 p = q < 1 ? lerp(l.s, l.e, q) : lerp(l.e, l.w, q - 1);
            N = normalize(q < 1 ? l.e - l.s : l.w - l.e), F = normalize(cam.pos - p);
            U = normalize(cross(F, N)), F = normalize(cross(N, U));
            if (dot(U, cam.right * 0.62f - cam.up * 0.78f) > 0) U = -U;
            E = p + U * (snip.from * 0.001f), half = 0.0040f;
            bladeSpot_ = p;
        } else {
            U = body::dirWorld(a->g, snip.u), F = body::dirWorld(a->g, snip.f), N = body::dirWorld(a->g, snip.n);
            vec3 mid = snip.spot - snip.f * dot(snip.f, snip.spot - a->e.centre());
            E = body::toWorld(a->g, mid + snip.u * snip.from), half = snip.half * 0.001f + 0.0015f;
            bladeSpot_ = body::toWorld(a->g, snip.spot);
        }
        const float bite = snip.bite * 0.001f, deep = snip.deep * 0.001f;
        if (knife) {
            vec3 top = E + U * std::max(deep, 0.001f) + F * (half - std::min(deep, 0.004f));
            at = top + U * (on ? 0.0022f * std::sin(phaseT_ * 17) : 0.f), dir = normalize(F * 0.62f - U * 0.78f), open = normalize(cross(dir, N));
        } else {
            at = E + U * (deep - bite - JAW), dir = U;
            open = normalize(F * 0.80f + N * (0.60f * side_(dot(N, cam.up))));
            jaw = lerp(2 * std::asin(std::min(half / JAW, 0.62f)), 0.03f, snip.grip);
        }
        // ---- pressing
        float hard = snip.arm >= 0 ? 0.55f + 0.3f * a->e.tough : 0.75f + 0.55f * a->e.tough;
        const float limit = snip.arm >= 0 ? 5.5f : 8.0f;   // what one closing of the handles gets through
        snip.press = on ? snip.press + dt : 0;
        snip.feelT -= dt;
        // the other hand keeps it where it is; it may writhe, not leave
        phys::Body& b = s.phys.bodies[size_t(a->body)];
        if (!b.held) b.held = true, b.grip = {}, b.target = b.p, b.targetQ = b.q, b.holdForce = 1.4f, b.holdTorque = 0.035f, b.holdRate = 24, b.holdRateQ = 12, snip.pinned = true, b.wake();
        if (on && (knife || snip.bite < limit)) {
            float v = (knife ? 15.f : 6.2f) / hard * smooth(0.05f, 0.50f, snip.press);
            float was = snip.deep;
            snip.deep += v * dt, snip.bite += v * dt;
            // rubber gives in little jerks
            if (int(was / 1.1f) != int(snip.deep / 1.1f)) {
                vec3 now = E + U * deep + F * half;
                fx.haptic(0.30f + 0.35f * hard, 0);
                fx.play(knife ? Snd::Slice : Snd::Creak, now, 0.16f + 0.14f * hard, rng.range(1.0f, 1.25f));
                if (rng.chance(0.4f)) fx.play(Snd::Squish, now, 0.22f, rng.range(1.0f, 1.3f));
                if (a->tile < 0) a->tile = s.tiles->take(a->e.id, fx);
                if (snip.arm < 0) {
                    vec3 q = snip.spot + snip.u * (snip.from + snip.deep);
                    s.fluids.ooze(a->e.id, a->tile, q, snip.f, rng.range(0.8f, 1.5f), 2, {0.16f, 0, 0, 0}, rng.range(0, 6));
                } else a->e.arm[size_t(snip.arm)].blood = sat(a->e.arm[size_t(snip.arm)].blood + 0.12f);
                s.fluids.spray(now, F * 0.5f + vec3{0, -0.3f, 0}, 0.20f, 0.8f, 1 + int(rng.f() * 3), 0.0008f, 0, a->e.id);
                bladeBlood_ = sat(bladeBlood_ + 0.06f);
            }
            if (snip.feelT < 0) {
                snip.feelT = 0.34f;
                s.feel(*a, knife ? S_KNIFE_CUT : S_CUT, sat(0.35f + 0.5f * snip.deep / snip.need), -1, bladeSpot_, snip.arm >= 0 ? (snip.arm ? P_ARM_R : P_ARM_L) : P_BELLY);
                s.tell(S_SEE_CUT, bladeSpot_, 0.6f, 0.4f, a->e.id, a->e.id);
            }
            if (snip.deep >= snip.need) {
                int id = snip.id;
                Snip k = snip;
                unpinBlade();
                snip = {}, bladeBlood_ = sat(bladeBlood_ + 0.25f);
                part(*a, k, fx);
                snip.press = -1, (void)id;
                return;
            }
            if (!knife && snip.bite >= limit) fx.play(Snd::Blade, bladeSpot_, 0.45f, 1.3f), fx.haptic(0.7f, 1);
        } else if (!on) {
            snip.bite = approach(snip.bite, 0, 9, dt);
            if (snip.feelT < -0.7f) snip.feelT = 0, s.feel(*a, knife ? S_KNIFE_NEAR : S_SCISSORS_NEAR, 0.45f, -1, bladeSpot_);
        }
        snip.grip = approach(snip.grip, on ? sat(0.12f + 0.88f * snip.bite / limit) : 0.f, on ? 18 : 9, dt);
    }
    mat3 m = knife ? mat3{{open, dir, cross(open, dir)}} : mat3{{normalize(open - dir * dot(open, dir)), dir, {}}};
    if (!knife) m.c[2] = cross(m.c[0], m.c[1]);
    quat q = fromMat(m);
    bool jump = bladeShow_ < dt * 6;
    bladeP_ = jump ? at - cam.up * 0.05f : approach(bladeP_, at, a ? 26 : 13, dt);
    bladeQ_ = jump ? q : slerp(bladeQ_, q, 1 - std::exp(-(a ? 22.f : 11.f) * dt));
    bladeK_ = jump ? small : approach(bladeK_, a ? 1.f : small, 14, dt);
    jaw_ = approach(jaw_, jaw, 24, dt);
    bladeGrip_ = bladeP_ + rotate(bladeQ_, vec3{0, knife ? 0.09f : -0.045f, 0});
    bladeBlood_ = std::max(0.f, bladeBlood_ - dt * 0.004f);
}
void Game::unpinBlade() {
    if (!snip.pinned) return;
    if (Actor* a = stage().find(snip.id)) stage().phys.bodies[size_t(a->body)].held = false;
    snip.pinned = false;
}
// The last fibre gives way.
void Game::part(Actor& w, const Snip& aimed, Fx& fx) {
    Snip k = aimed;
    if (const float u = unsteady(); u > 0.15f && k.arm < 0) k.d += rng.normal() * 2.2f * u;       // hunger slips
    Stage& s = stage();
    const int kind = tool == T_KNIFE ? 2 : 1, id = w.e.id;
    bool runaway = w.escapee;
    size_t deeds = s.misdeeds.size();
    glove = sat(glove + 0.16f);
    if (k.arm >= 0) s.severArm(w, k.arm, k.at, kind, fx);
    else {
        // a skilled blade takes nothing but skin
        float beyond = kind == 2 ? w.e.share(k.n, k.d) : 1;
        if (beyond > 0.0005f && beyond < 0.045f && s.site == HOME) {
            vec3 at = bladeSpot_;
            w.e.shave(k.n, k.d);
            s.refit(w);
            s.crumbs.push_back({{at.x, floorAt(at), at.z}, beyond * 33.6f * CRUMB_BULK + 0.021f, false, 0});
            s.fluids.spray(at, {0, 0.6f, 0.3f}, 0.4f, 1, 26, 0.0008f, 2, id);
            s.feel(w, S_KNIFE_CUT, 0.45f, -1, at);
            fx.play(Snd::Slice, at, 0.6f, 1.3f), fx.haptic(0.35f, 1);
            return;
        }
        s.sever(w, k.n, k.d, kind, fx);
    }
    if (runaway || s.site != FACTORY) s.misdeeds.resize(std::min(deeds, s.misdeeds.size()));        // whoever ran away may be dealt with
    shake_ = std::min(1.f, shake_ + 0.25f);
}

// ------------------------------------------------------------------------------------------------- what it looks like
void Game::drawBlade(SceneView& v) {
    if (paused || bladeShow_ <= 0 || (tool != T_SCISSORS && tool != T_KNIFE)) return;
    float red = clampf(0.03f + 0.75f * bladeBlood_, 0, 0.8f);
    const vec3 k3{bladeK_, bladeK_, bladeK_};
    if (tool == T_KNIFE) { prop(v, M_KNIFE_, trs(bladeP_, bladeQ_, k3)).par.x = red; return; }
    for (int k = 0; k < 2; k++) prop(v, k ? M_SCISSOR_B : M_SCISSOR_A, trs(bladeP_, bladeQ_ * axisAngle({0, 0, 1}, (k ? 1.f : -1.f) * jaw_ * 0.5f), k3)).par = {red, 0, 0, 0};
}
// The line it will follow, and how much will be gone.
void Game::bladeMarks(SceneView& v, float alpha) {
    const Stage& s = stage();
    const Actor* a = nullptr;
    for (auto& up : s.actors) if (up->e.id == snip.id) a = up.get();
    if (!a) return;
    auto stroke = [&](vec3 p, vec3 q, float w, vec4 c) {
        vec2 m, n;
        if (!project(p, m) || !project(q, n)) return;
        vec2 d = (n - m) * 1080, c0 = (m + n) * 540;
        float l = length(d);
        if (l < 1) return;
        c.w *= alpha;
        quad(v, 1, c0.x - l / 2 - w / 2, c0.y - w / 2, l + w, w, c, {w / 2, 0, 0, 0}, 0, {0, 0, 1, 1}, std::atan2(d.y, d.x));
    };
    const vec4 dark{0, 0, 0, 0.55f}, gone{BLOODY.x, BLOODY.y, BLOODY.z, 0.50f};
    if (snip.arm >= 0) {
        const ArmGpu& l = a->arms[snip.arm];
        auto on = [&](float f) { float q = f * 2; return q < 1 ? lerp(l.s, l.e, q) : lerp(l.e, l.w, q - 1); };
        vec3 p = on(snip.at), N = normalize(snip.at < 0.5f ? l.e - l.s : l.w - l.e), F = normalize(cam.pos - p), U = normalize(cross(F, N));
        if (dot(U, cam.right * 0.62f - cam.up * 0.78f) > 0) U = -U;
        float end = a->e.arm[size_t(snip.arm)].cut;
        for (float f = snip.at + 0.12f; f < end; f += 0.12f) stroke(on(f) - U * 0.0026f + F * 0.003f, on(f) + U * 0.0026f + F * 0.003f, 4, gone);
        vec3 p0 = p + F * 0.003f - U * 0.0060f, p1 = p + F * 0.003f + U * 0.0060f;
        stroke(p0, p1, 10, dark), stroke(p0, p1, 5, CHALK);
        if (snip.deep > 0.1f) stroke(p0, lerp(p0, p1, sat(snip.deep / snip.need)), 7, BLOODY);
        return;
    }
    const Eraser& e = a->e;
    vec3 c = e.centre(), skin = snip.f * dot(snip.f, snip.spot - c), mid = snip.spot - skin;
    auto at = [&](vec3 q) { return body::toWorld(a->g, q + skin + snip.f * 0.4f); };
    // the part that will fall is hatched
    float reach = 0;
    for (int i = 0; i < 8; i++) reach = std::max(reach, dot(snip.n, vec3{i & 1 ? e.hi.x : e.lo.x, i & 2 ? e.hi.y : e.lo.y, i & 4 ? e.hi.z : e.lo.z}) - snip.d);
    float step = std::max(2.6f, reach / 12);
    for (float k = step; k < reach; k += step) {
        float t0 = 1e9f, t1 = -1e9f;
        for (float q = -82; q <= 82; q += 1.0f) if (e.holds(mid + snip.n * k + snip.u * q)) t0 = std::min(t0, q), t1 = std::max(t1, q);
        if (t1 - t0 > 2.5f) stroke(at(mid + snip.n * k + snip.u * (t0 + 0.8f)), at(mid + snip.n * k + snip.u * (t1 - 0.8f)), 3.5f, gone);
    }
    vec3 p0 = at(mid + snip.u * (snip.from - 1.5f)), p1 = at(mid + snip.u * (snip.from + snip.need + 1.5f));
    stroke(p0, p1, 10, dark), stroke(p0, p1, 5, CHALK);
    if (snip.deep > 0.1f) stroke(at(mid + snip.u * snip.from), at(mid + snip.u * (snip.from + std::min(snip.deep, snip.need))), 8, BLOODY);
}
