// The room: the glass house, the desk in front of it, and those who live there.
#include "game/game.h"

using namespace mind;
using namespace rules;

// The dispenser stands in the back right corner of the ground floor, a little smaller than the shop's picture of it.
const vec3 TAP[2] = {{0.64f, 0.236f, -2.365f}, {1.52f, -0.178f, -5.29f}}, TAP_OUT[2] = {{0, -1, 0.35f}, {0, -1, 0.5f}}, DRAIN[2] = {{0.64f, -0.183f, -2.28f}, {1.52f, -0.842f, -5.17f}};
constexpr float DISPENSER_K = 0.84f;
static vec3 dispenserAt(const TankPlan& tp) { return {tp.x0 + tp.w / 2 - 0.0245f, 0.0004f, -tp.d / 2 + 0.0185f}; }

void Game::rebuildTank() {
    const bool grown = home.cage.level != house;
    const float was = home.second.x0;
    const bool fresh = pod && !home.podThere && !factory.podThere && !pit.podThere;
    home.podThere = pod && !factory.podThere && !pit.podThere, home.buildHome(house, annex);
    if (fresh) {                                           // it is put down where there is room for it, as near as can be to its old place
        const vec3 at = home.podP = POD_AT + vec3{0, POD_H.y + POD_T + 0.0005f, 0};
        home.podQ = {}, home.podOpen = false, home.podDoorA = home.podLidA = 0;
        for (int k = 0; k < 60 && !home.podFree(home.podP); k++) home.podP = at + vec3{0.045f * float(k % 10 + 1) * (k & 1 ? 1.f : -1.f), 0, 0.02f * float(k / 10)};
        home.phys.bodies[size_t(home.podBody)].p = home.phys.bodies[size_t(home.podBody)].p0 = home.podP, home.phys.carry();
    }
    if (!annex) here_ = 0;
    // the small house makes way for a bigger one, with all who are in it
    if (annex && was != 0 && was != home.second.x0) {
        const vec3 by{home.second.x0 - was, 0, 0};
        for (auto& a : home.actors) if (a->body >= 0) if (phys::Body& b = home.phys.bodies[size_t(a->body)]; b.p.y > -0.02f && std::fabs(b.p.x - was) < home.second.w / 2) b.p += by, b.wake(), home.stopGait(*a), home.letGo(*a);
        for (Thing& t : home.things) if (t.body >= 0) if (phys::Body& b = home.phys.bodies[size_t(t.body)]; b.p.y > -0.02f && std::fabs(b.p.x - was) < home.second.w / 2) b.p += by, b.wake();
        for (Crumbs& c : home.crumbs) if (c.p.y > -0.02f && std::fabs(c.p.x - was) < home.second.w / 2) c.p += by;
    }
    const TankPlan& tp = home.plan();
    if (feeder) for (int h = 0; h < 1 + int(annex); h++) {
        phys::Static f;
        f.c = dispenserAt(home.plan(h)) + vec3{0, 0.041f, 0}, f.h = {0.0205f, 0.041f, 0.0150f}, f.mat = phys::M_PLASTIC, f.id = ST_FEEDER, f.anchor = uint8_t(h + 1);
        if (!h) f.rides = home.houseBody_, f.c1 = f.c, f.c0 = f.c - vec3{0, tp.h() * 0.5f, 0};
        home.phys.statics.push_back(f);
    }
    if (heater) {                                          // it stands there, for them as well; and so does the strip its cord goes to
        phys::Static f;
        f.c = HEATER_AT + vec3{0, 0.052f, 0}, f.r = toMat(axisAngle({0, 1, 0}, 0.38f)), f.h = {0.030f, 0.052f, 0.009f}, f.mat = phys::M_METAL, f.id = ST_WALL, home.phys.statics.push_back(f);
        phys::Static g;
        g.c = STRIP_AT + vec3{0, 0.008f, 0}, g.h = {0.016f, 0.008f, 0.032f}, g.mat = phys::M_PLASTIC, g.id = ST_FLOOR, home.phys.statics.push_back(g);
    }
    boardStatics(home);
    if (!grown) return;
    // a bigger house: nobody is left standing over a hole or inside a wall
    for (auto& a : home.actors) {
        if (a->body < 0 || a->held || home.houseOf(home.foot(*a)) != 0) continue;
        const vec3 f = home.foot(*a);
        const int k = tp.storey(f.y);
        if ((k && f.z < -tp.d / 2 + TankPlan::HOLE_D + 0.012f) || (feeder && !k && length(f - dispenserAt(tp)) < 0.045f)) home.putAt(*a, freeSpot(k, a->e.id), a->e.mind.why.range(-1, 1));
    }
    toys(house);
}
// What they get to play with; a bigger house comes with more of it.
void Game::toys(int level) {
    const int BALLS[4] = {1, 1, 2, 2}, BLOCKS[4] = {1, 2, 2, 3};
    int have[2] = {};
    for (const Thing& t : home.things) if (t.kind == Thing::Ball || t.kind == Thing::Block) have[t.kind == Thing::Block]++;
    const int at = std::clamp(level, 0, 3);
    for (int k = 0; k < 2; k++)
        for (int n = have[k]; n < (k ? BLOCKS[at] : BALLS[at]); n++) {
            vec3 at = freeSpot(why.turn(home.plan().floors)) + vec3{0, 0.012f, 0};
            home.put(k ? Thing::Block : Thing::Ball, at);
        }
}
// Somewhere to stand: away from the others, from the holes over the ladders, out of private rooms and the dispenser's corner.
vec3 Game::freeSpot(int storey, int except, int h) const {
    const TankPlan& tp = home.plan(h);
    Rng r(uint64_t(nextId) * 7919 + uint64_t(except) * 104729 + uint64_t(day) * 31 + uint64_t(home.actors.size()) * 613 + uint64_t(home.things.size()));
    vec3 best{tp.x0, tp.level(std::max(storey, 0)), 0.02f};
    float far = -1;
    for (int i = 0; i < 90; i++) {
        const int k = storey < 0 ? r.below(tp.floors) : storey;
        vec3 p{tp.x0 + r.range(-tp.w / 2 + 0.022f, tp.w / 2 - 0.022f), tp.level(k), r.range(k ? -tp.d / 2 + TankPlan::HOLE_D + 0.012f : -tp.d / 2 + 0.034f, tp.d / 2 - 0.018f)};
        if (feeder && !k && p.x > tp.x0 + tp.w / 2 - 0.066f && p.z < -tp.d / 2 + 0.060f) continue;
        if (tp.rooms && k == tp.floors - 1 && std::fabs(p.x) > tp.w / 2 - TankPlan::ROOM - 0.02f) continue;
        float d = 1;
        for (auto& o : home.actors) if (o->e.id != except && o->body >= 0) d = std::min(d, length((home.boxOf(*o).c - p) * vec3{1, 0.5f, 1}));
        if (d > far) far = d, best = p;
    }
    return best;
}
void Game::moveIn(std::unique_ptr<Actor> a) {
    const bool full = living(0) >= HOUSE_CAP[house];
    vec3 best = freeSpot(-1, 0, full && annex && living(1) < ANNEX_CAP ? 1 : 0);
    if (a->fused >= 0) if (const Actor* o = home.find(a->fused)) best = home.foot(*o) + rotate(home.phys.bodies[size_t(o->body)].q, a->fuseAt);
    if (homeCount() >= roomFor()) best = {why.range(-0.3f, -0.18f), DESK_Y, why.range(0.18f, 0.36f)};       // no room: it has to live on the desk
    a->place = AT_HOME, a->homeOwned = true, a->escapee = a->passed = a->lodger = false, a->slot = -1, a->order = {};
    a->e.joined = day;
    Actor& b = home.spawn(std::move(a), best + vec3{0, 0.001f, 0}, rng.range(-0.7f, 0.7f));
    home.feel(b, S_HOME, 1);
}

void Game::furnish(int level, int residents) {
    together();
    house = std::clamp(level, 0, 3), feeder = true, feederWhite = 300, feederBlack = 120, jarWhite = 60, jarBlack = 25;
    needles = 9, mount = true, blades = 2, drape = true, noodles = 2, drinks = 2;
    rebuildTank();
    for (int i = 0; i < residents; i++) moveIn(make(why.range(0.55f, 0.9f), why.range(60, 900)));
    go(Phase::Home);
}

// The door only stays shut when the lever has been pushed home until it clicks. Until then it merely looks shut.
void Game::doors(float dt, Fx& fx) {
    doorHint_ = std::max(0.f, doorHint_ - dt), podShown_ = std::max(0.f, podShown_ - dt);
    for (int h = 0; h < 1 + int(annex); h++) {
        Cage& c = home.cages[h];
        const TankPlan& tp = home.plan(h);
        const vec3 clasp{tp.x0, tp.h() * 0.5f, tp.d / 2};
        bool pushing = false;
        if (h == here_) for (const Touch& t : touches) pushing |= t.role == Touch::Button && t.button == B_DOOR && !t.up && latching_;
        if (pushing && c.door) home.openDoor(false, fx, h);
        else if (pushing && !c.latched && c.doorA < 0.05f) {
            const float was = c.seat;
            c.seat = std::min(1.f, c.seat + dt / 0.45f);
            if (int(was * 6) != int(c.seat * 6)) fx.haptic(0.16f + 0.34f * c.seat), fx.play(Snd::Click, clasp, 0.10f + 0.12f * c.seat, 0.7f + 0.3f * c.seat);
            // a hungry hand lets go too soon: it feels like a click, and is none
            if (const float k = unsteady(); k > 0.4f && was < 0.82f && c.seat >= 0.82f && why.due(0.5f * k)) c.seat = 0.80f, latching_ = false, fx.play(Snd::Latch, clasp, 0.45f, 0.8f), fx.haptic(0.5f, 1);
            if (c.seat >= 1) c.latched = true, fx.play(Snd::Latch, clasp, 1, 1), fx.haptic(1, 1);
        } else if (!c.latched && !c.door) {
            c.seat = std::max(0.f, c.seat - dt * 0.25f);
            // somebody by the glass finds out sooner or later
            for (auto& a : home.actors) {
                if (a->e.dead || a->held || a->hidden || a->lying || home.houseOf(home.foot(*a)) != h || a->e.mind.phys[AWAKE] < 0.4f) continue;
                const Mind& m = a->e.mind;
                const float near = sat(1.4f - (tp.d / 2 - home.foot(*a).z) / 0.045f) * sat(1.6f - std::fabs(home.foot(*a).x - tp.x0) / 0.09f);
                if (a->e.mind.why.builds(dt * near * (0.03f + 0.10f * m.trait[CURIOUS] + 0.12f * m.belief[B_ESCAPE]) * (0.4f + 0.6f * float(a->e.hands() > 0)) * (a->lore & L_LATCH ? 2.5f : 1.f))) {
                    a->regard = clasp, a->regardT = 2;
                    if (noticed(*a, h, fx)) home.openDoor(true, fx, h);
                    break;
                }
            }
            if (h == 0 && length(home.shakeA) > 9 && why.builds(dt * 1.5f)) home.openDoor(true, fx);
        }
    }
    // the hatch the inspector's hand goes in through while it feeds or wipes
    if (autoRoof_ > 0 && (autoRoof_ -= dt) <= 0) autoRoof_ = 0, home.openWindow(false, fx, here_);
}

// One machine is enough for all of them: the small house has its own spout.
void Game::dishes() {
    for (int h = 0; h < 2; h++) {
        Feeder& f = home.feeders[h];
        f.there = feeder && (!h || annex), f.at = dispenserAt(home.plan(h)) + vec3{0, 0.0025f, 0.0105f}, f.white = &feederWhite, f.black = &feederBlack, f.mix = blend;
    }
}

// The taps. The pipes in the house press with about two bar; most of it is lost in the valve, the rest is how fast it comes out, and when
// both of them run each gets less. It falls, breaks up, washes what is under it, and goes down the drain.
void Game::taps(float dt, Fx& fx) {
    float open = 0;
    for (int i = 0; i < 2; i++) tapOpen_[i] = approach(tapOpen_[i], tapOn_[i] && site_ == HOME ? 1.f : 0.f, 9, dt), open += tapOpen_[i];
    if (open < 0.01f) return;
    constexpr float MAINS = 2.0e5f, MOUTH = 0.0035f, KEPT = 1.6e-3f, BEAD = 0.0032f;      // Pa, m, share of the pressure behind the valve, m
    const nature::Flow& f = nature::of(nature::TEARS);
    const float pa = MAINS / (1 + 0.35f * open * open);
    tapT_ -= dt;
    for (int i = 0; i < 2; i++) {
        if (tapOpen_[i] < 0.02f) { tapFrom_[i] = tapTo_[i] = 0; continue; }
        const float v = nature::outflow(pa * KEPT * tapOpen_[i] * tapOpen_[i], f), ml = 3.14159f * MOUTH * MOUTH * v;
        const vec3 out = normalize(TAP_OUT[i]);
        tapSpeed_[i] = std::max(v, 0.05f), tapTo_[i] = std::min(tapTo_[i] + dt, 1.f), tapFrom_[i] = tapOn_[i] ? 0.f : tapFrom_[i] + dt;
        for (tapOwed_[i] += ml / (4.18879f * BEAD * BEAD * BEAD) * dt; tapOwed_[i] >= 1; tapOwed_[i]--) {
            int link = -1;
            const int jet = 990001 + i;
            if (!home.fluids.drops.empty()) for (int k = int(home.fluids.drops.size()) - 1, n = 0; k >= 0 && n < 6; k--, n++) if (home.fluids.drops[size_t(k)].stream == jet && home.fluids.drops[size_t(k)].age < 0.03f) { link = k; break; }
            home.fluids.emit(TAP[i] + rng.dir() * 0.0004f, out * v + rng.dir() * (0.02f * v), BEAD * rng.range(0.92f, 1.08f), 1, Fluids::JET, link, jet);
        }
        if (tapT_ <= 0) {
            fx.play(Snd::Pour, TAP[i], 0.20f * tapOpen_[i], rng.range(0.95f, 1.1f));
            home.fluids.soak(DRAIN[i] - vec3{0.02f, 0, 0}, DRAIN[i] + vec3{0.02f, 0, 0}, {0, 1, 0}, 0.14f);
        }
    }
    if (tapT_ <= 0) tapT_ = 0.17f;
}

void Game::drawTaps(SceneView& v) const {
    for (int i = 0; i < 2; i++) {
        if (tapTo_[i] <= tapFrom_[i]) continue;
        const vec3 u = normalize(TAP_OUT[i]) * tapSpeed_[i], g{0, -9.81f, 0};
        constexpr float STEP = 0.016f;
        vec3 a = TAP[i] + u * tapFrom_[i] + g * (0.5f * sq(tapFrom_[i]));
        auto thick = [&](float t, float seed) { return 0.0035f * std::sqrt(tapSpeed_[i] / std::max(length(u + g * t), 0.05f)) * (1 + 0.10f * smooth(0.05f, 0.3f, t) * std::sin(140 * t - 34 * phaseT_ + seed)); };
        for (float t = tapFrom_[i]; t < tapTo_[i]; t += STEP) {
            vec3 b = TAP[i] + u * (t + STEP) + g * (0.5f * sq(t + STEP));
            const float l = length(b - a);
            float hit = home.phys.cast(a, (b - a) / l, l, [](int) { return true; });
            for (const phys::Body& k : home.phys.bodies) if (k.on && len2(k.p - a) < 0.01f) if (const float q = phys::rayBox(a, (b - a) / l, {k.p, toMat(k.q), k.h}); q >= 0 && q < l && (hit < 0 || q < hit)) hit = q;
            const bool end = hit >= 0 && hit < l && t > 0.01f;
            if (end) b = a + (b - a) * (hit / l);
            v.strands.push_back({a, thick(t, float(i)), b, thick(t + STEP, float(i)), 1, 0.3f + 0.2f * float(i)});
            if (end) break;
            a = b;
        }
    }
}

void Game::living(float dt, Fx& fx) {
    doors(dt, fx), taps(dt, fx);
    home.age = std::min(home.age, 0.6f), home.dark = 0.25f;
    const Cage& seen = home.cages[here_];
    home.wall = watch_ ? 1.4f : seen.cloth ? 1.5f : seen.door ? 0.4f : seen.window ? 0.7f : 1.f;
    dishes(), missing(dt, fx);
    bool shoved = false;
    for (const Touch& t : touches) shoved |= t.role == Touch::Glass && t.part && !t.up;
    if (!shoved) home.shakeTo = {};
    // heaps on the desk are brushed into the jars by a tap, or when the desk is left alone
    bool rubbingNow = held.kind == 1 && held.turnT > -1.5f;
    for (Crumbs& c : home.crumbs) {
        if (c.food || !c.rubbed || rubbingNow) continue;
        // over the edge of the table into the hollow of his hand
        const vec3 to = std::fabs(c.p.y - DESK_Y) < 0.02f ? vec3{clampf(c.p.x, -0.5f, 0.5f), DESK_Y, 0.42f} : c.p;
        const vec3 d = to - c.p;
        const float l = length(vec3{d.x, 0, d.z});
        if (l > 0.03f) c.p += normalize(vec3{d.x, 0, d.z}) * std::min(l, dt * 0.16f);
        else (c.black ? jarBlack : jarWhite) += c.ml, c.ml = 0, fx.play(Snd::Pour, to, 0.25f, 1.5f), fx.haptic(0.15f);
    }
    sheet_ = approach(sheet_, atHome() && length(eye_.p - pose(View::Desk).p) < 0.30f ? 1.f : 0.f, 7, dt);
    if (!seen.cloth && phaseT_ > 0.8f)
        for (size_t i = 0; i < home.actors.size(); i++)
            if (Actor& a = *home.actors[i]; a.reunion > 0 && !a.e.dead && (a.reunion -= dt) <= 0) meet(a, fx);
    hearth(dt, fx);
    leaveStore(fx), home.sunHour = hour(), home.watcher = seen_.p, home.gaze = {std::sin(seen_.yaw), 0, -std::cos(seen_.yaw)};
    for (Stage* s : {&factory, &pit, &home}) s->clockOf = s->site == HOME ? hour_ : hour();
    home.tick(dt, ghost_ || !atHome() ? Hand{} : hand_, fx, level_);
    home.misdeeds.clear();
    // those who look on when one of them is taken to the desk
    if (held.kind == 1 && held.t < dt * 1.5f) home.tell(S_SEE_CHOSEN, held.at, 0.6f, 0.4f, held.id, held.id);
}

void Game::drawTank(SceneView& v, int which) {
    const TankPlan& tp = home.plan(which);
    const Cage& c = home.cages[which];
    const vec3 S = (which ? vec3{} : home.shakeP) + vec3{tp.x0, 0, 0}, X{1, 0, 0}, Y{0, 1, 0};
    const float t = TankPlan::SLAB, w = tp.w / 2, d = tp.d / 2, H = tp.h(), HD = TankPlan::HOLE_D, HW = TankPlan::HOLE_W;
    auto slab = [&](vec3 at, vec3 size, int joined = 0, int type = 0) {
        PropDraw& p = prop(v, M_SLAB, trs(at + S, {}, size));
        p.clear = true, p.ext.x = float(joined), p.ext.z = float(which + 1), p.par.w = float(type);
    };
    auto part = [&](int mesh, vec3 at, quat q = {}, vec3 size = {1, 1, 1}) -> PropDraw& { return prop(v, mesh, trs(at + S, q, size)); };
    // ---- the shell
    slab({0, -t / 2, 0}, {2 * w + 2 * t, t, 2 * d + 2 * t});
    slab({-w - t / 2, H / 2, 0}, {t, H, 2 * d}), slab({w + t / 2, H / 2, 0}, {t, H, 2 * d});
    slab({0, H / 2, -d - t / 2}, {2 * w + 2 * t, H, t});
    // ---- storeys with their holes, ladders, the two rooms at the top
    for (int k = 1; k < tp.floors; k++) {
        const float y = tp.level(k) - t / 2;
        slab({0, y, HD / 2}, {2 * w, t, 2 * d - HD}, 4);
        float x = -w;
        auto back = [&](float a, float b) { if (b - a > 0.002f) slab({(a + b) / 2, y, -d + HD / 2}, {b - a, t, HD}, 8); };
        for (const Ladder& l : tp.ladders) if (l.from == k - 1) back(x, l.x - tp.x0 - HW / 2), x = l.x - tp.x0 + HW / 2;
        back(x, w);
    }
    for (const Ladder& l : tp.ladders) part(M_LADDER, {l.x - tp.x0, tp.level(l.from), -d});
    if (tp.rooms) for (float k : {-1.f, 1.f}) {
        const float x = k * (w - TankPlan::ROOM), y0 = tp.level(tp.floors - 1), hi = TankPlan::PITCH - t, low = TankPlan::LINTEL;
        slab({x, y0 + hi / 2, -TankPlan::GAP / 2}, {0.0024f, hi, 2 * d - TankPlan::GAP}, 0, 3);
        slab({x, y0 + (low + hi) / 2, d - TankPlan::GAP / 2}, {0.0024f, hi - low, TankPlan::GAP}, 0, 3);
    }
    // ---- the two leaves of the door, each with its half of the latch
    for (float k : {-1.f, 1.f}) {
        const vec3 hinge{k * w, 0, d};
        const quat q = axisAngle(Y, k * (165 * PI / 180) * smooth(0, 1, c.doorA));
        const vec3 edge = hinge + rotate(q, {-k * (w - 0.0004f), H * 0.5f, t});
        PropDraw& p = part(M_SLAB, hinge + rotate(q, {-k * w / 2, H / 2, t / 2}), q, {w - 0.0008f, H, t});
        p.clear = true;
        part(k < 0 ? M_CLASP : M_CATCH, edge, q);
        if (k < 0) part(M_LEVER, edge + rotate(q, {-0.0062f, 0, 0}), q * axisAngle({0, 0, 1}, (1 - (c.latched ? 1.f : c.seat)) * 1.35f));
    }
    // ---- the roof
    {
        const vec3 hinge{0, H, -d};
        const quat q = axisAngle(X, -(110 * PI / 180) * smooth(0, 1, c.windowA));
        PropDraw& p = part(M_SLAB, hinge + rotate(q, {0, t / 2, d}), q, {2 * w + 2 * t, t, 2 * d + 2 * t});
        p.clear = true;
        part(M_KNOB, hinge + rotate(q, {0, t, 2 * d - 0.014f}), q);
    }
    // ---- a wire stand carries it above the desk; its feet stay where they are
    auto rod = [&](vec3 a, vec3 b, float r) {
        vec3 k = b - a;
        PropDraw& p = prop(v, M_ROD, trs(a, fromTo(Y, normalize(k)), {r, length(k), r}));
        p.tint = {0.16f, 0.16f, 0.17f, 0};
    };
    const float r = 0.0021f, y = -t - r, x1 = w - 0.004f, z1 = d - 0.004f, x0 = x1 + 0.012f, z0 = z1 + 0.012f, m = 0.35f;
    vec3 mid[4];
    for (int k = 0; k < 4; k++) {
        const float a = k & 1 ? 1.f : -1.f, b = k & 2 ? 1.f : -1.f;
        const vec3 foot{tp.x0 + a * x0, DESK_Y, b * z0}, top = vec3{a * x1, y, b * z1} + S;
        rod(foot, top, r), mid[k] = lerp(foot, top, m);
    }
    for (int k : {0, 1, 2, 3}) {
        const int n = k == 0 ? 1 : k == 1 ? 3 : k == 2 ? 0 : 2;
        auto corner = [&](int i) { return vec3{(i & 1 ? 1.f : -1.f) * x1, y, (i & 2 ? 1.f : -1.f) * z1} + S; };
        rod(corner(k), corner(n), r), rod(mid[k], mid[n], r * 0.8f);
    }
    if (feeder) {
        const vec3 at = dispenserAt(tp) - vec3{tp.x0, 0, 0}, one{DISPENSER_K, DISPENSER_K, DISPENSER_K};
        part(M_FEEDER, at, {}, one);
        const float fill = (feederWhite + feederBlack) / DISPENSER_ML;
        if (fill > 0.0005f) part(M_HEAP, at + vec3{0, 0.021f, -0.006f} * DISPENSER_K, {}, vec3{0.0142f, 0.004f + 0.062f * fill, 0.0142f} * DISPENSER_K).par.z = feederBlack / std::max(feederWhite + feederBlack, 1e-3f);
        PropDraw& g = part(M_HOPPER, at, {}, one);
        g.clear = true, g.par.w = 2;
    }
    if (c.clothA > 0.02f) {
        const float up = 1 - smooth(0, 1, c.clothA);
        part(M_DRAPE, {0, -0.004f + 0.45f * up * up, 0.10f * up}, axisAngle(X, 0.35f * up), {2 * w + 0.026f, H + 0.018f, 2 * d + 0.030f});
    }
}
void Game::drawHome(SceneView& v) {
    const vec3 Y{0, 1, 0};
    v.shove = home.shakeP, v.beside = annex ? home.second.x0 : 0;
    drawTank(v, 0);
    if (annex) drawTank(v, 1);
    drawHearth(v), drawTrail(v), drawTaps(v);
    drawBeasts(v, home);
    // ---- the paper to rub them on; otherwise there is nothing on the table
    if (sheet_ > 0.02f) {
        PropDraw& p = prop(v, M_SHEET, trs(SHEET + vec3{0, 0, 0.45f * (1 - sheet_)}, axisAngle(Y, -0.03f)));
        p.par.w = 1, p.par.z = 0, p.ext = {1000, 1000, 0, 0};
    }
}

// Somebody has found out that the door only looks shut. What it does with that is its own affair; true: it pushes.
bool Game::noticed(Actor& a, int h, Fx& fx) {
    const Mind& m = a.e.mind;
    const vec3 clasp{home.plan(h).x0, home.plan(h).h() * 0.5f, home.plan(h).d / 2};
    // out of here, or is it better in here? Those who are fond of the hand show it what it forgot.
    const float want = 0.75f * m.need[N_FREEDOM] + 0.45f * m.belief[B_HAND_CRUEL] + 0.25f * m.trait[IMPULSE] + 0.20f * m.emo[PANIC] - 0.85f * std::max(m.trust, 0.f) - 0.35f * m.trait[LOYAL] * (1 - m.belief[B_HAND_CRUEL]) - 0.30f * m.trait[COWARD] - (m.contrary ? 0.4f : 0.f);
    const bool knew = a.lore & L_LATCH;
    a.lore |= L_LATCH;
    if (want > 0.12f) {
        // one that has friends in there tells them first, under its breath, and they wait until he has gone
        const bool sly = m.trait[CLEVER] + 0.5f * m.trait[LOYAL] > 0.75f;
        if (!sly || !a.e.hands()) return true;
        if (knew && !hand_.there) return true;
        if (!knew) {
            int told = 0;
            for (auto& o : home.actors) {
                if (o.get() == &a || o->e.dead || o->held || home.houseOf(home.foot(*o)) != h || length(home.foot(*o) - home.foot(a)) > 0.16f || o->lore & L_LATCH) continue;
                o->lore |= L_LATCH, o->regard = home.foot(a) + vec3{0, 0.055f, 0}, o->regardT = 2, o->e.mind.belief[B_ESCAPE] = sat(o->e.mind.belief[B_ESCAPE] + 0.35f), o->e.mind.add(HOPE, 0.25f), told++;
            }
            home.say(a, Topic::LatchFound, 0.2f, fx), a.order = {told ? Act::Beckon : Act::Peer, clasp, 1.0f, 1.8f};
            if (!told) return true;
        }
        return false;
    }
    a.regard = cam.pos, a.regardT = 2;
    if (a.order.left <= 0) {
        a.order = {Act::Beckon, cam.pos, 1.2f, 2.0f}, fx.play(Snd::GlassKnock, home.foot(a) + vec3{0, 0.04f, 0}, 0.35f, h ? 1.1f : 1.f);
        home.say(a, Topic::LatchTell, 0.75f, fx), doorHint_ = std::max(doorHint_, 1.6f);
    }
    return false;
}
