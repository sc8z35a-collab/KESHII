// The mounting board and the pistol, the factory's newest test of durability, and the hose that empties the pit.
#include "game/game.h"

using namespace mind;
using namespace rules;

constexpr float LEAN = 6 * PI / 180;
// Two needles through the foot of it, one through each hand. Those four places never move; whatever lies between them may struggle.
static const vec3 PINS[2] = {{-13, 9, 0}, {13, 9, 0}};     // rest space, mm: between flank and bowel, where nothing lies that it needs
static const vec3 PALM{34.5f, 57, -7.0f};                  // where a hand is nailed to the board, measured from the body as it stands there
constexpr float PIN_BEAT = 0.22f;                          // from one needle to the next

// ----------------------------------------------------------------------------------------------- the board
bool Game::board(const Stage& s, vec3& at, quat& q) const {
    // at home there is none before he has bought his first needles
    if (s.site == PIT || (s.site == HOME && !mount)) return false;
    at = s.site == HOME ? vec3{0.015f, DESK_Y, 0.136f} : vec3{0.435f, 0, -0.300f};
    q = axisAngle({0, 1, 0}, s.site == HOME ? -0.05f : -0.514f);
    return true;
}
void Game::boardStatics(Stage& s) {
    vec3 at;
    quat q;
    if (!board(s, at, q)) return;
    phys::Static b;
    b.mat = phys::M_WOOD, b.id = ST_WALL;
    b.c = at + rotate(q, {0, 0.0022f, -0.016f}), b.r = toMat(q), b.h = {0.068f, 0.0022f, 0.046f};
    s.phys.statics.push_back(b);
    const quat l = q * axisAngle({1, 0, 0}, -LEAN);
    b.c = at + vec3{0, 0.0045f, 0} + rotate(l, {0, 0.060f, -0.0075f}), b.r = toMat(l), b.h = {0.060f, 0.064f, 0.0075f};
    s.phys.statics.push_back(b);
}
Actor* Game::onBoard(Stage& s) const {
    for (auto& a : s.actors) if (a->pinned && a->bind != 2 && a->bind != 3) return a.get();
    return nullptr;
}
void Game::pin(Actor& a, Fx& fx) {
    step(a, G_PIN, fx);
    Stage& s = stage();
    a.pinned = true, a.bind = 1, a.pinT = 0, a.held = false, a.lying = false, a.slot = -1, a.freed = 0;
    a.place = atHome() ? AT_HOME : AT_LOOSE;
    s.stopGait(a), a.will.drop(), s.letGo(a);
    std::erase_if(slides_, [&](const Slide& k) { return k.id == a.e.id; });
    vec3 at;
    quat q;
    board(s, at, q);
    const quat l = q * axisAngle({1, 0, 0}, -LEAN);
    const vec3 foot = at + vec3{0, 0.0045f, 0} + rotate(l, {0, 0.010f, 0.0090f});
    for (int i = 0; i < 2; i++) a.nail[i] = foot + rotate(l, vec3{i ? -PALM.x : PALM.x, PALM.y, PALM.z} * 0.001f), a.nailed[i] = 0;
    fx.haptic(0.4f, 1);
}
void Game::unpin(Actor& a, Fx& fx) {
    if (!a.pinned) return;
    if (a.bind == 2) { untie(a, fx); return; }
    if (a.bind == 3) { stage().looses(a); return; }
    Stage& s = stage();
    a.pinned = false, a.bind = 0;
    s.phys.bodies[size_t(a.body)].held = false;
    const int id = a.e.id;
    for (int i = 0; i < std::min(4, int(a.pinT / PIN_BEAT) + 1); i++) {      // out come the needles, and with them the blood
        if (i > 1) {
            Limb& h = a.e.arm[size_t(i - 2)];
            if (a.nailed[i - 2] <= 0 || h.cut < 0.97f) continue;
            h.bleed = std::max(h.bleed, 0.16f), h.blood = sat(h.blood + 0.4f), h.sore = sat(h.sore + 0.4f);
            s.fluids.spray(a.nail[i - 2], body::dirWorld(a.g, {0, 0.2f, 1}), 0.40f, 0.6f, 5, 0.0008f, 0, id);
            continue;
        }
        a.e.pierce({PINS[i].x, PINS[i].y, 8}, {0, 0, 1}, 0.30f), a.e.pierce({PINS[i].x, PINS[i].y, -8}, {0, 0, -1}, 0.22f);
        s.fluids.spray(s.restToWorld(a, {PINS[i].x, PINS[i].y, 9}), body::dirWorld(a.g, {0, 0.2f, 1}), 0.45f, 0.6f, 6, 0.0009f, 0, id);
    }
    a.nailed[0] = a.nailed[1] = 0;
    s.feel(a, S_STABBED, 0.45f, -1, s.shoulder(a), P_CHEST), s.tended(a, Care::Free, 0.5f, fx);
    fx.play(Snd::Needle, s.shoulder(a), 0.7f, 0.9f), fx.haptic(0.5f, 1);
}

// ---------------------------------------------------------------------------------------------- the pistol
// How near a ray passes to a stretch of arm; returns the distance along the ray, or -1.
static float rayLimb(vec3 o, vec3 d, vec3 a, vec3 b, float r) {
    const vec3 u = b - a, w = o - a;
    const float uu = dot(u, u), ud = dot(u, d), wd = dot(w, d), wu = dot(w, u), den = uu - ud * ud;
    const float s = clampf(den > 1e-9f ? (wu - wd * ud) / den : 0.f, 0, 1), t = dot(a + u * s - o, d);
    return t > 0 && length(o + d * t - (a + u * s)) < r ? t : -1.f;
}
// How far it is to whatever lies under the finger, seen from its eye.
float Game::range(vec3 o, vec3 d) const {
    const Stage& s = stage();
    float best = s.phys.cast(o, d, 24, [](int) { return true; });
    if (best < 0) best = 24;
    for (auto& a : s.actors) if (!a->hidden) if (const float t = phys::rayBox(o, d, s.boxOf(*a)); t > 0) best = std::min(best, t);
    return best;
}
void Game::shoot(Fx& fx) {
    const vec3 muzzle = gunP_ + rotate(gunQ_, vec3{0, 0.0505f, -0.1265f} * bladeK_);
    shotWait_ = SHOT_WAIT;
    if (pellets <= 0) { fx.play(Snd::Click, muzzle, 0.8f, 0.8f), fx.haptic(0.3f), trigger_ = false; return; }
    pellets--, gunKickV_ += 26, shake_ = std::min(1.f, shake_ + 0.35f);
    fx.play(Snd::Shot, muzzle, 1, rng.range(0.96f, 1.04f)), fx.haptic(1, 2);
    Stage& s = stage();
    vec3 o, d;
    ray(aim_, o, d);
    d = normalize(d + why.dir() * (0.0012f + 0.024f * unsteady()));      // no hand is perfectly still, a starving one least of all
    // ---- what stands in its way?
    float best = 24;
    vec3 n = -d, side;
    int on = -1;
    const phys::Static* wall = nullptr;
    if (const float t = s.phys.cast(o, d, best, [](int) { return true; }, &side, &on); t > 0.01f) best = t, n = side, wall = &s.phys.statics[size_t(on)];
    Actor* hit = nullptr;
    int limb = -1;
    for (auto& up : s.actors) {
        Actor& a = *up;
        if (a.hidden) continue;
        vec3 q;
        const float t = phys::rayBox(o, d, s.boxOf(a), &q);
        if (t > 0 && t < best) best = t, n = q, hit = &a, limb = -1, wall = nullptr;
        for (int i = 0; i < 2; i++) {
            if (a.e.arm[size_t(i)].cut < 0.15f) continue;
            for (int k = 0; k < 2; k++) {
                const float u = rayLimb(o, d, k ? a.arms[i].e : a.arms[i].s, k ? a.arms[i].w : a.arms[i].e, 0.0034f);
                if (u > 0 && u < best) best = u, n = -d, hit = &a, limb = i, wall = nullptr;
            }
        }
    }
    for (Fly& f : s.flies)
        if (const float t = dot(f.p - o, d); f.state != Fly::Dead && t > 0 && t < best && length(o + d * t - f.p) < 0.0055f * f.size) {
            f.state = Fly::Dead, f.hp = 0, f.held = false, f.v = d * 0.4f, best = t, hit = nullptr, wall = nullptr;
            fx.play(Snd::Squish, f.p, 0.3f, 1.8f);
        }
    const vec3 at = o + d * best;
    streakA_ = muzzle, streakB_ = at, streak_ = 1;
    s.tell(S_BANG, muzzle + (at - muzzle) * 0.7f, 1.1f, 0.75f, hit ? hit->e.id : -1);
    // ---- a small bit of somebody, a sleeve, a toy: it is knocked about
    if (!hit) for (phys::Body& b : s.phys.bodies) {
        if (!b.on || b.held) continue;
        if (const float t = phys::rayBox(o, d, {b.p, toMat(b.q), b.h}); t > 0 && t < best + 0.002f) { b.impulse(d * std::min(0.0022f, 0.25f / std::max(b.invM, 1e-3f)), o + d * t); break; }
    }
    if (!hit) {
        if (!wall) return;
        if (wall->id == ST_GLASS || wall->id == ST_STOREY) home.tapGlass(at, 0.55f, fx);
        else {
            fx.play(Snd::Ricochet, at, 0.55f, rng.range(0.9f, 1.15f));
            if (wall->mat == phys::M_METAL) fx.play(Snd::Ping, at, 0.35f, rng.range(0.9f, 1.2f));
        }
        s.fluids.soil(at, n, 0.006f, 0.0016f, 0, {0, 0, 0, 1.6f});
        return;
    }
    // ---- into the flesh: next to nothing is torn away, but it goes deep
    Actor& a = *hit;
    Eraser& e = a.e;
    const int id = e.id;
    if (a.tile < 0) a.tile = s.tiles->take(id, fx);
    const vec3 r = s.worldToRest(a, at), nl = body::dirLocal(a.g, n);
    Part where = P_CHEST;
    if (limb >= 0) {
        Limb& l = e.arm[size_t(limb)];
        l.blood = sat(l.blood + 0.35f), l.harm = sat(l.harm + 0.4f), l.sore = sat(l.sore + 0.3f), l.bleed = std::max(l.bleed, 0.10f), where = limb ? P_ARM_R : P_ARM_L;
        s.fluids.spray(at, n * 0.7f + vec3{0, 0.25f, 0}, 0.9f, 0.7f, 16, 0.0008f, 0, id);
    } else {
        const vec3 q = vmin(vmax(r, e.lo), e.hi);
        const bool front = nl.z > 0.6f, face = front && q.y > 44;
        where = face ? P_FACE : q.y > 60 ? P_HEAD : nl.z < -0.6f ? P_BACK : nl.x > 0.6f ? P_LEFT : nl.x < -0.6f ? P_RIGHT : q.y < 14 ? P_BASE : q.y < 30 ? P_BELLY : P_CHEST;
        e.pierce(q, nl, SHOT_BLEED * a.e.mind.why.range(0.85f, 1.25f), body::dirLocal(a.g, d), 15, 1.0f);      // whatever lies on its way is hit
        if (!e.naked() && q.y < 42 + e.sleeve.shift - e.sleeve.lost) e.sleeve.pierce(q - vec3{0, e.sleeve.shift, 0}, 0.75f), fx.play(Snd::Card, at, 0.25f, 1.7f);
        e.bruise = sat(e.bruise + 0.02f), e.crack = sat(e.crack + 0.012f * (1.3f - e.tough));
        s.fluids.ooze(id, a.tile, q, nl, 0.85f, 0, {0.05f, 0, 1, 0});
        s.fluids.ooze(id, a.tile, q + vec3{a.e.mind.why.range(-1, 1), a.e.mind.why.range(-2, 0), 0}, nl, a.e.mind.why.range(1.8f, 3.2f), 2, {0.10f, 0, 0.05f, 0}, a.e.mind.why.range(0, 6));
        s.fluids.spray(at + n * 0.001f, n * 0.8f + vec3{0, 0.22f, 0}, 1.05f, 0.65f, 26, 0.0009f, 0, id);
        if (a.pinned) {                                    // and out at the back, into the paper
            const vec3 paper = at + d * 0.018f, back = body::dirWorld(a.g, {0, 0, 1});
            s.fluids.soil(paper, back, 0.03f, 0.0014f, 0, {0, 0, 0, 1.6f}), s.fluids.shed(id, paper, back, 0.03f, rng.range(0.005f, 0.009f), 2, {0.55f, 0, 0.1f, 0}, rng.range(0, 6));
        }
        if (face && std::fabs(std::fabs(q.x) - e.look.spacing) < 3.0f && std::fabs(q.y - 55 - e.look.faceY) < 3.2f) e.eyes = 1, e.mind.add(PANIC, 0.4f);
        if (face && std::fabs(q.x) < 5 && std::fabs(q.y - 47.6f - e.look.faceY) < 3) e.mouth = 1;
        else if (front) e.inner = sat(e.inner + 0.06f);
    }
    fx.play(Snd::Stab, at, 0.6f, 1.35f), fx.play(Snd::Squish, at, 0.35f, 1.5f);
    if (!a.pinned && !a.held) s.knock(a, d * 0.0034f, at, 0.5f);
    const float hurt = 0.55f + 0.25f * (where == P_FACE) + 0.15f * e.mind.trait[PAINFUL];
    s.feel(a, S_SHOT, sat(hurt), -1, at, where);
    s.tell(S_SEE_CUT, at, 0.45f, 0.45f, id, id);
    a.regard = cam.pos, a.regardT = 1.5f;
    // three hits, and one knows what it is made of
    if (++e.hits >= 3 && !e.dead && s.site != PIT) e.seenTough = sat(e.tough + 0.02f * a.e.mind.why.normal());
    shown_ = id, shownT_ = 3;
    if (s.site == FACTORY && !a.pinned && !a.escapee) s.misdeeds.push_back({0, 0.10f, at});
}
void Game::range(float dt, Fx& fx) {
    Stage& s = stage();
    shotWait_ = std::max(0.f, shotWait_ - dt), streak_ = std::max(0.f, streak_ - dt * 13);
    // ---- whoever is on the board stays there
    if (Actor* a = onBoard(s)) {
        vec3 at;
        quat q;
        if (!board(s, at, q) || a->held) a->pinned = false;
        else {
            const quat l = q * axisAngle({1, 0, 0}, -LEAN);
            const float was = a->pinT;
            a->pinT += dt;
            phys::Body& b = s.phys.bodies[size_t(a->body)];
            const vec3 foot = at + vec3{0, 0.0045f, 0} + rotate(l, {0, 0.010f, 0.0090f}), out = rotate(l, {0, 0, 1});
            b.held = true, b.through = true, b.mask = 1, b.grip = {}, b.targetQ = l, b.target = foot + rotate(l, a->e.centre() * 0.001f);
            b.holdForce = 7, b.holdTorque = 0.35f, b.holdRate = 55, b.holdRateQ = 40, b.wake();
            if (a->pinT > 0.35f) b.p = b.p0 = b.target, b.q = b.q0 = l, b.v = b.w = {};      // driven into the wood: nothing shifts it any more
            const int id = a->e.id;
            if (a->tile < 0) a->tile = s.tiles->take(id, fx);
            for (int i = 0; i < 4; i++) {
                const float t = PIN_BEAT * float(i + 1);
                Limb* h = i > 1 ? &a->e.arm[size_t(i - 2)] : nullptr;
                if (h && h->cut < 0.97f) { a->nailed[i - 2] = 0; continue; }      // nothing there to nail down
                if (h) a->nailed[i - 2] = smooth(t - 0.30f, t, a->pinT);
                if (was >= t || a->pinT < t || (!h && !a->e.holds({PINS[i].x, PINS[i].y, 0}))) continue;
                const vec3 p = h ? a->nail[i - 2] + out * 0.0014f : s.restToWorld(*a, {PINS[i].x, PINS[i].y, 8.5f});
                fx.play(Snd::Stab, p, 0.6f, 1.2f), fx.play(Snd::Needle, p, 0.6f, 1.1f), fx.haptic(0.7f, 1);
                s.fluids.spray(p, body::dirWorld(a->g, {0, 0.3f, 1}), 0.6f, 0.6f, 9, 0.0008f, 0, id);
                if (h) h->bleed = std::max(h->bleed, 0.07f), h->blood = sat(h->blood + 0.25f), h->sore = sat(h->sore + 0.4f), s.fluids.shed(id, p - out * 0.002f, out, 0.012f, 0.0035f, 2, {0.30f, 0, 0.05f, 0}, rng.range(0, 6));
                else s.fluids.ooze(id, a->tile, {PINS[i].x, PINS[i].y - 1, 8}, {0, 0, 1}, 2.0f, 2, {0.12f, 0, 0, 0}, why.range(0, 6));
                s.feel(*a, i ? S_STABBED : S_PINNED, i ? 0.6f : 1.f, -1, p, i == 2 ? P_ARM_L : i == 3 ? P_ARM_R : P_BASE);
                if (!i) s.tell(S_SEE_CUT, p, 0.5f, 0.5f, id, id);
            }
            // it bleeds a little around every needle for as long as it struggles
            if (!a->e.dead && a->pinT > 1 && why.builds(dt * (0.6f + 2.2f * a->e.mind.resistance()))) {
                const int i = why.turn(4);
                if (i > 1) { if (a->nailed[i - 2] >= 1) s.fluids.shed(id, a->nail[i - 2] - rotate(l, {0, 0.002f, 0}), out, 0.012f, rng.range(0.0015f, 0.0028f), 9, {0.22f, 0, 0.04f, 0}, PI / 2, 0.6f); }
                else {
                    s.fluids.ooze(id, a->tile, {PINS[i].x, PINS[i].y - 1, 8}, {0, 0, 1}, 1.3f, 5, {0.05f, 0, 0, 0});
                    s.fluids.shed(id, s.restToWorld(*a, {PINS[i].x, PINS[i].y - 3, -8.5f}), out, 0.03f, rng.range(0.002f, 0.004f), 2, {0.30f, 0, 0.05f, 0}, rng.range(0, 6));
                }
            }
        }
    }
    // ---- the pistol follows the finger; held down, it fires twice a second
    const bool out = tool == T_PISTOL && !held.kind;
    gunShow_ = approach(gunShow_, out ? 1.f : 0.f, 9, dt);
    gunKickV_ += (-gunKick_ * 900 - gunKickV_ * 34) * dt, gunKick_ = std::max(-0.05f, gunKick_ + gunKickV_ * dt);
    if (gunShow_ > 0.01f) {
        vec3 o, d;
        ray(aim_, o, d);
        const float k = 1.45f * cam.tanX / aspect(), z = 0.30f, wide = cam.tanX * z, tall = wide / aspect();      // the same size on the screen through every lens
        const vec3 p = cam.pos + cam.fwd * z + cam.right * (wide * (0.56f + 0.10f * (aim_.x / aspect() - 0.5f))) - cam.up * (tall * (0.86f + 1.3f * (1 - gunShow_)) + 0.004f * std::sin(phaseT_ * 1.1f) * k);
        reach_ = approach(reach_, clampf(range(o, d), 0.12f, 1.5f), 18, dt);
        const vec3 f = normalize(o + d * reach_ - p);              // the barrel points at what will be hit, near or far
        const vec3 r = normalize(cross(f, vec3{0, 1, 0} + cam.up * 0.2f));
        const quat q = fromMat({{r, cross(r, f), -f}}) * axisAngle({1, 0, 0}, 0.16f * gunKick_);
        gunQ_ = gunShow_ < 0.05f ? q : slerp(gunQ_, q, 1 - std::exp(-20 * dt));
        gunP_ = p - f * (0.016f * gunKick_ * k);
    }
    if (!out) { trigger_ = false; return; }
    triggerT_ += dt;
    const bool down = toolOn_;
    if (down && triggerT_ > 0.07f) {
        if (shotWait_ <= 0) trigger_ = false, shoot(fx);
    } else if (!down && trigger_) trigger_ = false, shotWait_ <= 0 ? shoot(fx) : (void)0;          // a short tap
    // whoever looks down the barrel knows it
    if ((aimT_ -= dt) < 0) {
        aimT_ = 0.7f;
        vec3 o, d;
        ray(aim_, o, d);
        const Stage::Pick k = pickAt(o, d, 0.006f);
        if (Actor* a = k.kind == 1 && viewT_ > 0.8f ? s.find(k.id) : nullptr; a && down) s.feel(*a, S_AIMED, 0.8f, -1, k.p), a->regard = gunP_, a->regardT = 1;
        else if (Actor* b = onBoard(s); b && gunShow_ > 0.6f) s.feel(*b, S_AIMED, 0.6f, -1, gunP_), b->regard = gunP_, b->regardT = 1;
    }
}
void Game::drawRange(SceneView& v) {
    Stage& s = stage();
    vec3 at;
    quat q;
    if (board(s, at, q)) {
        const quat l = q * axisAngle({1, 0, 0}, -LEAN);
        const mat3 r = toMat(l);
        BoxGpu g;
        g.c = at + vec3{0, 0.0045f, 0} + rotate(l, {0, 0.060f, -0.0075f}), g.ax = r.c[0], g.ay = r.c[1], g.az = r.c[2], g.hx = 0.053f, g.hy = 0.060f, g.hz = 0.0060f;
        PropDraw& p = prop(v, M_BOARD, trs(at, q));
        p.skipBox = int(v.extraBoxes.size()), p.par.w = 1, p.par.z = 1, p.ext = {1000, 1005, 0, -64.5f};
        v.extraBoxes.push_back(g);
        if (const Actor* a = onBoard(s))
            for (int i = 0; i < 4; i++) {
                const float k = sat((a->pinT - PIN_BEAT * (float(i) + 0.55f)) / (PIN_BEAT * 0.45f));
                if (k <= 0 || (i > 1 ? a->nailed[i - 2] <= 0 : !a->e.holds({PINS[i].x, PINS[i].y, 0}))) continue;
                const vec3 n = rotate(l, {0, 0, 1}), on = i > 1 ? a->nail[i - 2] + n * 0.0012f : s.restToWorld(*a, {PINS[i].x, PINS[i].y, 8.4f});
                prop(v, M_NEEDLE, trs(on + n * (0.024f * (1 - k) - 0.0045f), fromTo({0, 1, 0}, -n))).par.x = 0.35f * k;
            }
    }
    if (gunShow_ > 0.02f && phase != Phase::Result) {
        const float k = 1.45f * cam.tanX / aspect();
        const vec3 one{k, k, k};
        prop(v, M_PISTOL, trs(gunP_, gunQ_, one));
        prop(v, M_GUNSLIDE, trs(gunP_ + rotate(gunQ_, {0, 0, 0.020f * k * sat(gunKick_ * 1.6f)}), gunQ_, one));
    }
    if (streak_ > 0) {
        const vec3 way = streakB_ - streakA_;
        const float L = length(way);
        PropDraw& p = prop(v, M_SLAB, trs(streakA_ + way * (0.62f + 0.38f * (1 - streak_)) , fromTo({0, 0, 1}, way * (1 / std::max(L, 1e-4f))), {0.0005f, 0.0005f, std::min(L, 0.22f) * streak_}));
        p.tint = {1, 0.86f, 0.62f, 1.6f * streak_};
    }
}

// --------------------------------------------------------------------------------- the hose that empties the pit
// It is part of the room and always there (REQUIREMENTS 700): a suction duct under the ceiling, a trolley that runs along it, and a ribbed hose whose
// mouth hangs on its hook. Two hundred yen, and it comes down and takes everybody who is there, dead or alive. (Duct, drum and motor: tools/world/cellar.py)
// Blood and dirt are none of its business.
static constexpr vec3 HOOK{1.30f, 1.16f, -0.085f};                                     // where the mouth hangs when it has nothing to do
static constexpr float DUCT = 1.475f;                                                // how high the hose leaves the trolley
void Game::sweep(float dt, Fx& fx) {
    auto& w = sweep_;
    if (w.t <= 0) w.at = HOOK;
    if (!w.on) {
        pit.menaceR = 0;
        if (w.t <= 0) return;
        // up first, then along the duct back to its hook
        const vec3 up = w.at.y < 0.95f ? vec3{w.at.x, 1.1f, w.at.z} : HOOK, d = up - w.at;
        w.at += d * (std::min(1.1f * dt, length(d)) / std::max(length(d), 1e-4f)), w.low = approach(w.low, 0, 3, dt);
        if (length(HOOK - w.at) < 0.004f) w.t = 0, fx.play(Snd::Clank, HOOK, 0.5f, 1.25f);
        return;
    }
    if (w.t <= 0) pit.tell(S_SWEEP, {0, 0.1f, -0.24f}, 2, 0.8f), fx.play(Snd::Steam, HOOK, 0.6f, 0.7f), fx.play(Snd::Clank, HOOK, 0.6f, 0.8f), fx.haptic(0.7f, 2);
    w.t += dt;
    auto spared = [&](const Actor& a) { return a.held || a.hidden || a.place == AT_GATE || a.e.id == inLift_ || (a.place == AT_PRESS && ram_ < 0.7f); };
    // ---- the nearest one is next
    vec3 goal = w.at;
    float near = 1e9f;
    bool any = false;
    const int was = w.prey, kindWas = w.kind;
    w.prey = 0;
    auto look = [&](int kind, int id, vec3 c) {
        const vec3 d = c - w.at;
        const float l = std::sqrt(d.x * d.x + d.z * d.z) + 0.25f * std::fabs(d.y) - (id == was && kind == kindWas ? 0.10f : 0.f);
        any = true;
        if (l < near) near = l, w.prey = id, w.kind = kind, goal = c;
    };
    for (auto& a : pit.actors) if (!spared(*a)) look(1, a->e.id, pit.boxOf(*a).c);
    for (const Bit& b : pit.bits) if (!b.held && b.body >= 0) look(2, b.id, pit.phys.bodies[size_t(b.body)].p);
    for (const Loose& l : pit.loose) if (!l.held && l.body >= 0) look(3, l.id, pit.phys.bodies[size_t(l.body)].p);
    if (!any) {
        if ((w.idle += dt) > 0.7f) w.on = false, fx.play(Snd::Clank, w.at, 0.5f, 1.1f);
        return;
    }
    w.idle = 0, w.stuck = w.prey == was ? w.stuck + dt : 0;
    // ---- over there at height, then down upon it
    const vec3 d{goal.x - w.at.x, 0, goal.z - w.at.z};
    const float far = length(d), top = goal.y + 0.052f - std::min(0.030f, 0.012f * w.stuck);
    const float y = far > 0.075f ? std::max(top + 0.035f, 0.115f) : top;
    const float v = 1.25f * smooth(0, 0.6f, w.t);
    w.at += d * (std::min(far, v * dt) / std::max(far, 1e-4f));
    w.at.x = clampf(w.at.x, -1.50f, 1.50f), w.at.z = clampf(w.at.z, -0.53f, 0.85f);
    w.at.y += clampf(y - w.at.y, -1.5f * dt, 1.3f * dt);
    w.low = approach(w.low, w.at.y < 0.22f ? 1.f : 0.3f, 5, dt);
    pit.menace = {w.at.x, 0, w.at.z}, pit.menaceR = 0.42f;
    if (why.builds(dt * 2.4f)) pit.tell(S_SWEEP, w.at, 0.30f, 0.75f);
    // ---- the pull: what is under the mouth goes up into it, whether it wants to or not
    const float reach = 0.105f + 0.02f * std::min(w.stuck, 3.f);
    auto pull = [&](int body, float weight) {
        phys::Body& b = pit.phys.bodies[size_t(body)];
        const vec3 q = w.at - b.p;
        const float l = length(q);
        if (l > reach || w.at.y > 0.30f) return 9.f;
        const float k = sat(1.25f - l / reach) * weight;
        b.wake(), b.v = b.v + (q * (1 / std::max(l, 1e-3f)) * (0.55f + 0.75f * k) - b.v) * (1 - std::exp(-(4 + 16 * k) * dt)), b.w = b.w + cross(rotate(b.q, {0, 1, 0}), q * (1 / std::max(l, 1e-3f))) * (60 * k * dt);
        return l;
    };
    const float gone = 0.030f + 0.008f * std::min(w.stuck, 4.f);
    auto gulp = [&](vec3 at, float size) {
        fx.play(Snd::Gulp, at, 0.55f + 0.4f * size, rng.range(0.9f, 1.15f)), fx.haptic(0.35f + 0.4f * size, 1);
        pit.fluids.spray(at, {0, -0.4f, 0}, 0.35f, 1.2f, int(10 * size), 0.0009f, 0);
        w.stuck = 0;
    };
    std::vector<int> eaten;
    for (auto& a : pit.actors) {
        if (spared(*a) || a->body < 0) continue;
        const vec3 c = pit.boxOf(*a).c;
        if (length(c - w.at) < reach) pit.stopGait(*a), a->air = true, a->airT = 1;
        if (pull(a->body, 1) < gone + 0.010f) eaten.push_back(a->e.id);
    }
    for (int id : eaten) {
        gulp(w.at, 1);
        if (auto a = pit.take(id)) tiles.drop(a->tile);
        // the first one is an accident; after the second everybody has understood
        for (auto& a : pit.actors) if (!a->e.dead && ++a->spooked >= 2) pit.feel(*a, S_VACUUM, a->spooked == 2 ? 1.f : 0.5f, -1, w.at), a->e.mind.add(PANIC, 0.35f), a->think = 0;
        if (liftFor_ == id) liftFor_ = 0;
        if (shown_ == id) shown_ = 0;
    }
    std::erase_if(pit.bits, [&](Bit& b) {
        if (b.held || b.body < 0 || pull(b.body, 1) > gone) return false;
        gulp(w.at, 0.4f), pit.removeBody(b.body), tiles.drop(b.tile);
        return true;
    });
    std::erase_if(pit.loose, [&](Loose& l) {
        if (l.held || l.body < 0 || pull(l.body, 1) > gone) return false;
        for (auto& a : pit.actors) if (a->relic == l.id) a->relic = 0;
        gulp(w.at, 0.2f), pit.removeBody(l.body);
        return true;
    });
}
void Game::drawSweep(SceneView& v) {
    const auto& w = sweep_;
    if (site_ != PIT) return;
    const float T = v.time;
    const vec3 mouth = w.t <= 0 ? HOOK : w.at;
    const vec3 rattle = vec3{noise1(T * 31, 1), noise1(T * 31, 2), noise1(T * 31, 3)} * (0.0014f * w.low);
    const vec3 at = mouth + rattle;
    prop(v, M_NOZZLE, trs(at, axisAngle({0, 1, 0}, 0.3f) * axisAngle({1, 0, 0}, 0.05f * noise1(T * 2, 4)))).par.x = 0.25f;
    // the trolley under the duct follows the mouth; what is left over of two metres of hose hangs down in a loop
    const float run = clampf(mouth.x + (w.t <= 0 ? 0.16f : 0.f), -1.62f, 1.62f);
    const vec3 root{run, DUCT, HOOK.z}, a = at + vec3{0, 0.060f, 0};
    const auto box = [&](vec3 c, vec3 h, vec4 tint) { prop(v, M_SLAB, trs(c, {}, h)).tint = tint; };
    box({run, 1.510f, HOOK.z}, {0.075f, 0.022f, 0.040f}, {0.05f, 0.05f, 0.05f, 0}), box({run, 1.484f, HOOK.z}, {0.034f, 0.012f, 0.034f}, {0.55f, 0.42f, 0.03f, 0});
    for (float sx : {-0.055f, 0.055f}) for (float sz : {-0.046f, 0.046f}) prop(v, M_ROD, trs({run + sx, 1.535f, HOOK.z + sz}, axisAngle({1, 0, 0}, sz > 0 ? PI / 2 : -PI / 2), {0.014f, 0.008f, 0.014f})).tint = {0.25f, 0.25f, 0.26f, 0};
    box({HOOK.x, 1.34f, HOOK.z - 0.045f}, {0.006f, 0.15f, 0.003f}, {0.5f, 0.5f, 0.5f, 0}), box({HOOK.x, 1.222f, HOOK.z - 0.035f}, {0.022f, 0.004f, 0.016f}, {0.5f, 0.5f, 0.5f, 0});
    const float slack = clampf(1.80f - length(root - a), 0.f, 1.5f), loop = 0.62f * slack;
    const vec3 c1 = a + vec3{0.10f * slack, 0.10f + 0.10f * slack, 0.03f * slack}, c2 = root - vec3{-0.22f * slack, 0.20f + 2.1f * loop, 0.05f * slack};
    auto bend = [&](float t) {
        const float s = 1 - t;
        return a * (s * s * s) + c1 * (3 * s * s * t) + c2 * (3 * s * t * t) + root * (t * t * t) + vec3{noise1(T * 3 - t * 5, 5), 0, noise1(T * 3 - t * 5, 6)} * (0.006f * w.low * t * (1 - t) * 4);
    };
    vec3 p = a;
    float t = 0;
    for (int n = 0; n < 90 && t < 1; n++) {
        while (t < 1 && length(bend(t) - p) < 0.0295f) t += 0.004f;
        const vec3 q = bend(std::min(t, 1.f)), d = normalize(q - p);
        prop(v, M_HOSE, trs(p, fromTo({0, 1, 0}, d)));
        p += d * 0.0295f;
    }
    BoxGpu g;
    g.c = at + vec3{0, 0.03f, 0}, g.hx = 0.055f, g.hy = 0.034f, g.hz = 0.055f, g.pad = 0;
    v.extraBoxes.push_back(g);
}
