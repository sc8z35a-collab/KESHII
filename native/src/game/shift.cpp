// The working day: belt, turntable, tray, cartons, rollers, the pit and everybody who keeps an eye on it.
#include "game/game.h"

using namespace mind;
using namespace rules;

static float yawTo(vec3 from, vec3 to) { return std::atan2(to.x - from.x, to.z - from.z); }

vec3 Game::trayFoot(int i) const { return TRAY + vec3{float(i % TRAY_COLS - 2) * 0.0375f, 0, float(i / TRAY_COLS - 1) * 0.0440f}; }
void Game::boxSlot(int i, vec3& foot, quat& q) const {
    bool upper = i >= 5;
    vec3 c{float(i % 5 - 2) * 0.0346f, 0.0104f, upper ? -0.0020f : 0.0743f};
    foot = STAND_AT + STAND * c;
    q = fromMat({{STAND.c[0], -STAND.c[2], STAND.c[1]}});
}
int Game::packed() const {
    int n = 0;
    for (auto& a : factory.actors) n += a->place == AT_BOX && a->slot >= 0;
    return n;
}
int Game::trayCount() const {
    int n = 0;
    for (auto& a : factory.actors) n += a->place == AT_TRAY;
    return n;
}

// The bench and everything that runs there; without a shift only whoever has stayed behind.
void Game::hall(float dt, Fx& fx) {
    const bool work = phase == Phase::Work;
    if (work) line(dt, fx);
    else beltRun_ = approach(beltRun_, 0, 6, dt), factory.beltSpeed = beltRun_;
    turntable(dt, fx);
    packing(dt, fx);
    if (work) {
        rollers(dt, fx);
        watchers(dt, fx);
        wiles(dt, fx), begs(dt, fx), audit(dt, fx);
        lodgersDay(dt, fx), squatters(dt, fx);
        factory.dark = lerp(0.95f, bossT_ > 0 || auditT_ > 0 ? 0.35f : 0.12f + 0.2f * factory.age, dark_.k);
    } else factory.dark = 0.8f;
    factory.tick(dt, ghost_ || site_ != FACTORY ? Hand{} : hand_, fx, level_);
    // whoever fell down the shaft
    for (size_t i = 0; i < factory.actors.size(); i++) {
        Actor& a = *factory.actors[i];
        if (a.held || a.body < 0) continue;
        vec3 p = factory.phys.bodies[size_t(a.body)].p;
        if (p.y < -0.13f && std::fabs(p.x - CHUTE.x) < 0.09f && std::fabs(p.z - CHUTE.z) < 0.09f) {
            fx.play(Snd::Thud, p, 0.5f, 0.7f);
            intoPit(factory.take(a.e.id), true);           // counted when the hand let go of it
            i--;
        }
    }
    for (Bit& b : factory.bits)
        if (const vec3 p = b.body >= 0 ? factory.phys.bodies[size_t(b.body)].p : vec3{}; b.body >= 0 && p.y < -0.13f && std::fabs(p.x - CHUTE.x) < 0.09f && std::fabs(p.z - CHUTE.z) < 0.09f) factory.removeBody(b.body), tiles.drop(b.tile), b.id = 0;
    std::erase_if(factory.bits, [](const Bit& b) { return b.id == 0; });
    // a pit full to the brim takes nobody
    factory.phys.statics[size_t(chuteLid_)].on = pitFull();
}

// Whoever came up in the lift stands at the head of the line when the inspector is back: the others make room.
void Game::bringBack() {
    const float GAP = 0.050f;
    const size_t LINE = 8;                                 // as many as the belt carries in the open
    std::vector<std::pair<float, int>> line;
    for (auto& a : factory.actors)
        if (a->place == AT_BELT && !a->held) line.push_back({-dot(factory.foot(*a) - BELT_END, BELT_DIR), a->e.id});
    std::sort(line.begin(), line.end());
    std::vector<std::unique_ptr<Actor>> up;
    while (!returning.empty() && up.size() < LINE) up.push_back(std::move(returning.front())), returning.erase(returning.begin());
    const size_t n = up.size();
    for (size_t i = line.size(); i-- > 0;) {
        if (i + n >= LINE) { returning.insert(returning.begin(), factory.take(line[i].second)); continue; }       // back behind the wall, to come again
        Actor* a = factory.find(line[i].second);
        factory.phys.bodies[size_t(a->body)].p += BELT_DIR * (-GAP * float(n));
        factory.phys.bodies[size_t(a->body)].v = {};
    }
    for (size_t i = 0; i < n; i++) {
        up[i]->place = AT_BELT;
        factory.spawn(std::move(up[i]), BELT_END + BELT_DIR * (-0.018f - GAP * float(i)), 0.42f + rng.range(-0.2f, 0.2f));
    }
    for (auto& a : returning) if (a->tile >= 0) tiles.drop(a->tile), a->tile = -1;
}

// ------------------------------------------------------------------------------------------------- the belt
void Game::line(float dt, Fx& fx) {
    const float START = -0.44f, GAP = 0.050f;
    float front = -1e9f, last = 1e9f;
    int n = 0;
    for (auto& up : factory.actors) {
        Actor& a = *up;
        if (!a.held && !beingPut(a.e.id) && (a.place == AT_TRAY || a.place == AT_LOOSE)) {
            // where it stands decides, not how high it hops: over the rim it is gone, and whoever stands within it is on the tray
            const vec3 f = factory.foot(a);
            const bool within = f.y < 0.09f && factory.penned({f.x, 0.007f, f.z});
            if (a.place == AT_TRAY && !within && !a.air) a.place = AT_LOOSE, a.slot = -1, a.passed = false, a.escapee = a.bolted = true;
            else if (a.place == AT_LOOSE && within && !a.lodger && a.war < 0 && a.gait.kind == Gait::None) a.place = AT_TRAY, a.escapee = a.bolted = false;
        }
        if (a.held || a.place == AT_BOX || a.place == AT_TRAY) continue;
        vec3 r = factory.foot(a) - BELT_END;
        float s = dot(r, BELT_DIR), side = std::fabs(r.x * -0.6f + r.z * 0.8f);
        bool on = std::fabs(r.y) < 0.03f && side < 0.036f && s < 0.02f;
        if (on && a.place == AT_LOOSE) a.place = AT_BELT;
        if (!on && a.place == AT_BELT) a.place = AT_LOOSE;
        if (!on) continue;
        n++, front = std::max(front, s), last = std::min(last, s);
        if (beltRun_ > 0.01f || s < -0.10f) factory.phys.bodies[size_t(a.body)].wake();       // the rubber moves under its feet
    }
    bool go = n > 0 && front < -0.017f;
    const bool dead = dark_.left > 0 || jam_ > 0;          // no current, or the drive wrecked: no belt
    bool was = beltRun_ > 0.02f;
    beltRun_ = approach(beltRun_, !dead && (go || n == 0) ? 0.095f : 0, go ? 5 : 16, dt);
    if (go && !was && !dead) fx.play(Snd::Clank, BELT_END, 0.18f, 0.8f);
    factory.beltSpeed = beltRun_;
    spawnT_ -= dt;
    if (!dead && n < 14 && spawnT_ <= 0 && (n == 0 || last > START + GAP) && (!returning.empty() || roomToBeBorn())) {
        spawnT_ = 0.05f;
        std::unique_ptr<Actor> a;
        if (!returning.empty()) a = std::move(returning.front()), returning.erase(returning.begin());
        else a = make(0.6f, 0);
        vec3 at = BELT_END + BELT_DIR * (n == 0 ? START : std::min(START, last - GAP)) + vec3{-0.6f, 0, 0.8f} * why.range(-0.004f, 0.004f);
        a->place = AT_BELT;
        if (why.due(ODD_ONE) && !a->visits && roomToBeBorn(2)) { oddOne(std::move(a), at, 0.42f, fx); return; }
        Actor& b = factory.spawn(std::move(a), at, 0.42f + rng.range(-0.22f, 0.22f));
        // still warm from the mould
        b.e.mind.phys[WARMTH] = 0.9f;
        if (b.visits) factory.repaint(b, fx);
        fx.play(Snd::Steam, at, 0.12f, rng.range(0.9f, 1.1f));
    }
    // a day begins with a full belt
    if (clock < 0.2f) factory.serverToys();
    if (n == 0 && clock < 0.2f)
        for (int i = 0; i < 7 && roomToBeBorn(); i++) {
            auto a = make(0.6f, 0);
            a->place = AT_BELT;
            factory.spawn(std::move(a), BELT_END + BELT_DIR * (-0.016f - GAP * float(i)), 0.42f + rng.range(-0.22f, 0.22f));
        }
}

void Game::turntable(float dt, Fx& fx) {
    Actor* on = nullptr;
    for (auto& a : factory.actors) {
        if (a->held) continue;
        vec3 f = factory.foot(*a);
        bool here = f.x * f.x + f.z * f.z < 0.058f * 0.058f && std::fabs(f.y - 0.036f) < 0.012f;
        if (here && !on) on = a.get(), a->place = AT_TABLE;
        else if (a->place == AT_TABLE) a->place = AT_LOOSE;
    }
    int id = on ? on->e.id : 0;
    if (id != onTable_) onTable_ = id, spun_ = 0, tableRest_ = 0.35f;
    // The table stands still. Whoever stays on it is measured where he stands; the ring beside him fills.
    if (on && !on->e.dead && on->e.seenShape < 0 && (tableRest_ -= dt) < 0) {
        spun_ += dt / SHAPE_SECONDS;
        shown_ = id, shownT_ = 2.5f;
        if (spun_ > 1) {
            on->e.seenShape = sat(on->e.shape - 0.8f * on->e.damage() + 0.02f * why.normal());
            // measured with a hand over the bad spot: too good to be true
            if (on->sly > 0.14f) on->faked = true, on->e.seenShape = std::max(on->e.seenShape, sat(0.60f + 0.22f * on->sly + 0.03f * why.normal()));
            fx.play(on->e.seenShape > 0.4f ? Snd::Accept : Snd::Deny, on->g.r1 * 0.05f, 0.35f, 1.3f), fx.haptic(0.3f);
            if (on->e.seenShape > 0.4f) factory.feel(*on, S_SHIP_HINT, 0.6f);
            else factory.feel(*on, S_NOT_CHOSEN, 0.35f);
        }
    } else if (!on) spun_ = 0;
}

// ------------------------------------------------------------------------------------------------ packing
void Game::packing(float dt, Fx& fx) {
    int n = packed();
    // the open carton draws them; whoever gets over the edge by its own strength is in
    const bool open = !carton.shut && carton.arrive >= 1 && carton.lid < 0.3f && n < BOX_SIZE;
    factory.boxFront = {0.4276f, 0, 0.0607f}, factory.boxUp = STAND.c[1], factory.boxAt = STAND_AT, factory.boxR = open ? 0.075f : 0, factory.boxLid = carton.lid;
    if (Actor* a = factory.boarding >= 0 ? factory.find(factory.boarding) : nullptr; a && open && !a->held && !a->e.dead) {
        uint32_t used = 0;
        for (auto& w : factory.actors) if (w->place == AT_BOX && w->slot >= 0) used |= 1u << w->slot;
        for (int i = 0; i < BOX_SIZE; i++) if (!(used >> i & 1)) {
            a->place = AT_BOX, a->slot = i, a->escapee = false, a->bolted = false, a->will.drop(), factory.stopGait(*a);
            putDown(*a, {}, 0, 0.45f, Z_CARTON);
            factory.tell(S_SEE_CHOSEN, STAND_AT, 0.6f, 0.6f, a->e.id, a->e.id);
            break;
        }
    }
    factory.boarding = -1;
    // everybody who counts as packed lies in the carton, on the side one can see
    for (auto& w : factory.actors) {
        if (w->place != AT_BOX || w->slot < 0 || w->held || w->body < 0 || std::any_of(slides_.begin(), slides_.end(), [&](const Slide& q) { return q.id == w->e.id; })) continue;
        vec3 f;
        quat q;
        boxSlot(w->slot, f, q);
        const vec3 p = factory.phys.bodies[size_t(w->body)].p;
        if (dot(p - STAND_AT, STAND.c[1]) < 0.002f || length(p - f - rotate(q, w->e.centre() * 0.001f)) > 0.045f) putDown(*w, {}, 0, 0.35f, Z_CARTON);
    }
    if (carton.arrive < 1) {
        carton.arrive = std::min(1.f, carton.arrive + dt * 1.6f);
        if (carton.arrive >= 1) fx.play(Snd::Card, STAND_AT, 0.4f, 1);
    }
    bool dragging = false;
    for (const Touch& t : touches) dragging |= t.role == Touch::Part && (t.part == P_LID || t.part == P_TAPE);
    if (!carton.shut) {
        if (!dragging) carton.lid = approach(carton.lid, carton.lid > 0.55f && n >= BOX_SIZE ? 1.02f : 0, 7, dt);
        if (carton.lid >= 1) {
            carton.lid = 1, carton.shut = true;
            fx.play(Snd::Flap, STAND_AT, 0.8f, 0.9f), fx.haptic(0.5f, 1);
            for (auto& a : factory.actors) if (a->place == AT_BOX) factory.feel(*a, S_SEALED, 1, -1, STAND_AT + vec3{0, 0.1f, 0});
            factory.tell(S_SEE_CHOSEN, STAND_AT, 1.2f, 0.7f);
        }
    } else if (!carton.sealed) {
        if (carton.tape >= 1) carton.sealed = true, carton.label = 0, fx.play(Snd::Stamp, STAND_AT, 0.7f, 1), fx.haptic(0.6f, 1);
    } else {
        carton.label += dt * 1.7f;
        if (carton.label > 1) {
            // off it goes
            Parcel p;
            p.wait = why.range(5, 9), p.seed = why.range(0, 1);
            float unrest = 0;
            std::vector<int> ids;
            for (auto& a : factory.actors) if (a->place == AT_BOX && a->slot >= 0) ids.push_back(a->e.id);
            for (int id : ids) {
                auto a = factory.take(id);
                const Eraser& e = a->e;
                p.bad |= !fits(e), tally.worth += e.score();
                unrest += 0.35f * e.mind.painTotal() + 0.5f * e.mind.emo[RAGE] + 0.3f * e.mind.emo[PANIC] + 0.12f * e.mind.trait[CLAUSTRO];
                tiles.drop(a->tile), a->tile = -1;
                p.in.push_back(std::move(a));
            }
            p.wild = why.due(0.03f + 0.16f * unrest / float(std::max<size_t>(p.in.size(), 1)) * 2);
            if (p.wild) p.wait += why.range(5, 10);
            parcels.push_back(std::move(p));
            carton = {}, carton.arrive = 0;
            // paid on the spot
            tally.boxes++;
            const int pay = boxPay();
            parcels.back().paid = pay, tally.pay += wage, tally.extra += pay - wage;
            if (parcels.back().bad) tally.bad++, tally.fineBox += FINE_BAD_BOX;
            money += pay, coin_ = pay, coinT_ = 2.6f;
            fx.play(Snd::Coin, ear, 0.8f, 1), fx.haptic(0.45f, 1);
            save();
        }
    }
    for (auto& a : factory.actors) a->hidden = a->place == AT_BOX && carton.lid > 0.985f;
}

// Seat on the stand -> flat on the rollers -> behind the curtain.
void Game::parcelPose(const Parcel& p, vec3& at, mat3& r) const {
    const vec3 A{0.78f, 0.0485f, -0.10f}, D{0.8290f, 0, -0.5592f};
    quat q0 = fromMat(STAND), q1 = axisAngle({0, 1, 0}, std::atan2(-D.z, D.x));
    if (p.s < 1) {
        float t = smooth(0, 1, p.s);
        vec3 mid = lerp(STAND_AT, A, 0.5f) + vec3{0, 0.05f, 0};
        at = lerp(lerp(STAND_AT, mid, t), lerp(mid, A, t), t);
        r = toMat(slerp(q0, q1, t));
    } else at = A + D * ((p.s - 1) * 1.05f), r = toMat(q1);
}
void Game::rollers(float dt, Fx& fx) {
    for (size_t i = 0; i < parcels.size(); i++) {
        Parcel& p = parcels[i];
        p.shake = approach(p.shake, 0, 5, dt), p.bulge = approach(p.bulge, p.bulgeTo, 16, dt), p.bulgeTo = approach(p.bulgeTo, 0, 5, dt);
        vec3 at;
        mat3 r;
        parcelPose(p, at, r);
        if (p.s < 1) { p.s = std::min(1.f, p.s + dt * 1.1f); if (p.s >= 1) fx.play(Snd::Card, at, 0.6f, 0.8f), fx.haptic(0.2f, 1); continue; }
        // queue up along the rollers
        float stop = 1.30f;
        if (i > 0) stop = std::min(stop, parcels[i - 1].s - 0.19f);
        bool leave = p.wait <= 0;
        if (leave) stop = 2.1f;
        if (i > 0 && leave) stop = std::min(stop, parcels[i - 1].s - 0.19f);
        if (p.s < stop - 0.002f) p.s = std::min(stop, p.s + dt * 0.24f);
        else if (!leave) {
            p.wait -= dt;
            p.knock -= dt;
            if (p.knock <= 0) {
                // those inside: glad, impatient, or beside themselves
                float mood = p.wild ? 1.f : 0.25f;
                p.knock = p.wild ? why.range(0.25f, 0.9f) : why.range(1.5f, 4);
                p.shake = 0.35f + 0.65f * mood, p.bulgeTo = 0.4f + 0.6f * mood, p.at = {why.range(-0.06f, 0.06f), why.range(-0.05f, 0.05f)};
                fx.play(Snd::Knock, at, 0.18f + 0.6f * mood, rng.range(0.85f, 1.2f));
                Actor& a = *p.in[size_t(why.turn(int(p.in.size())))];
                if (a.e.mind.why.due(0.4f + 0.4f * mood)) {
                    // nobody can be seen in there, only heard through the cardboard
                    size_t n = fx.sounds.size();
                    if (a.e.mind.why.due(0.6f)) {
                        static constexpr Topic GLAD[] = {Topic::Boxed, Topic::BoxSing, Topic::BoxWhere, Topic::BoxDream, Topic::BoxSqueeze, Topic::BoxSqueezeBack, Topic::BoxCheer, Topic::BoxLid, Topic::BoxWait}, SHY[] = {Topic::BoxWorry, Topic::BoxCalm, Topic::BoxLid, Topic::BoxWhere, Topic::BoxSqueeze};
                        const bool shy = a.e.mind.trait[COWARD] + a.e.mind.trait[CLAUSTRO] > 1.0f;
                        factory.say(a, p.wild ? Topic::Panic : shy ? SHY[a.e.mind.why.turn(5)] : GLAD[a.e.mind.why.turn(9)], 0.35f + 0.4f * mood, fx);
                    }
                    else factory.cry(a, p.wild ? (a.e.mind.why.due(0.5f) ? Voice::Angry : Voice::Scream) : Voice::Happy, 0.3f + 0.4f * mood, fx);
                    for (; n < fx.sounds.size(); n++) fx.sounds[n].at = at, fx.sounds[n].wall = 2;
                }
                if (p.wild) p.whole -= a.e.mind.why.range(0.03f, 0.09f), fx.haptic(0.25f, 1);
            }
        }
        if (p.whole <= 0) { burst(p, fx); parcels.erase(parcels.begin() + long(i)); return; }
        if (p.s >= 2) {
            for (auto& a : p.in) shipOut(std::move(a));
            parcels.erase(parcels.begin() + long(i)), i--;
        }
    }
}
void Game::burst(Parcel& p, Fx& fx) {
    vec3 at;
    mat3 r;
    parcelPose(p, at, r);
    fx.play(Snd::CardBurst, at, 1, 1), fx.play(Snd::Sting, ear, 0.5f, 1), fx.haptic(1, 2);
    for (size_t i = 0; i < p.in.size(); i++) {
        std::unique_ptr<Actor> a = std::move(p.in[i]);
        a->escapee = true, a->place = AT_LOOSE, a->passed = false;
        int id = a->e.id;
        vec3 v{why.range(-0.9f, 0.1f), why.range(0.8f, 1.7f), why.range(0.1f, 0.8f)};
        Actor& b = factory.spawn(std::move(a), at + r * vec3{(float(i % 5) - 2) * 0.034f, 0.03f + 0.02f * float(i / 5), (float(i / 5) - 0.5f) * 0.05f}, rng.range(-1, 1), v);
        factory.phys.bodies[size_t(b.body)].w = b.e.mind.why.dir() * 6;
        factory.feel(b, S_ESCAPED, 1);
        b.think = b.e.mind.why.range(0.5f, 2);
        (void)id;
    }
    p.in.clear();
    factory.tell(S_NOISE, at, 2, 0.8f);
    // a carton that never left earns nothing
    tally.boxes--, tally.pay -= wage;
    const int back = p.paid;
    tally.extra -= back - wage;
    if (p.bad) tally.bad--, tally.fineBox -= FINE_BAD_BOX;
    charge(back), coin_ = -back, coinT_ = 2.6f;
}

// Runaways settle in and make a nuisance of themselves.
void Game::squatters(float dt, Fx& fx) {
    for (auto& up : factory.actors) {
        Actor& a = *up;
        if (!a.escapee || a.held || a.e.dead || a.air || a.busy > 0 || a.lodger) continue;
        vec3 f = factory.foot(a);
        const Mind& m = a.e.mind;
        if (a.e.mind.why.builds(dt * 0.45f) && a.goT <= 0) {
            // where can it do the most harm?
            static const vec3 GOALS[5] = {{0.085f, 0, 0.02f}, {0.14f, 0, -0.02f}, {0.41f, 0, 0.055f}, {-0.05f, 0, -0.05f}, {0.30f, 0, 0.06f}};
            vec3 goal = GOALS[a.e.mind.why.turn(5)];
            if (m.emo[FEAR] > 0.5f && hand_.there) goal = f + normalize(vec3{f.x - hand_.p.x, 0, f.z - hand_.p.z}) * 0.2f;
            a.go = goal, a.goT = a.e.mind.why.range(4, 9), a.will.stuck = 0;
            if (a.e.mind.why.due(0.4f)) a.a.utter(a.e.mind.why.due(0.5f) ? Voice::Taunt : Voice::Laugh, 0.5f);
        }
        if (a.e.mind.why.range(0, 1) > dt * 0.8f) continue;
        // within reach of something it can spoil
        for (auto& o : factory.actors) {
            if (o->held || o->escapee || (o->place != AT_TABLE && o->place != AT_TRAY)) continue;
            vec3 d = factory.foot(*o) - f;
            if (len2(d) > 0.07f * 0.07f) continue;
            o->struckBy = a.e.id, o->struckT = 4;
            factory.knock(*o, normalize(d + vec3{0, 0.01f, 0}) * 0.012f, factory.foot(*o) + vec3{0, 0.055f, 0}, 0.6f);
            factory.feel(*o, S_PUSHED, 0.9f, a.e.id, f);
            a.order = {Act::PushAway, factory.foot(*o) + vec3{0, 0.05f, 0}, 1.3f, 0.7f};
            a.a.utter(Voice::Taunt, 0.6f);
            fx.play(Snd::Slap, f, 0.35f, 1.1f);
            break;
        }
        if (length(vec3{f.x - 0.42f, 0, f.z - 0.05f}) < 0.08f && !carton.sealed && a.e.mind.why.due(0.5f)) {
            // rips at the open carton
            fx.play(Snd::Card, STAND_AT, 0.6f, 1.2f);
            if (carton.shut) carton.shut = false, carton.lid = 0.6f, carton.tape = 0;
            for (auto& o : factory.actors)
                if (o->place == AT_BOX && o->e.mind.why.due(0.2f)) factory.feel(*o, S_ROBBED, 0.6f, a.e.id, f);
        }
        if (spun_ > 0 && length(f) < 0.10f) spun_ = std::max(0.f, spun_ - 0.4f);
    }
}

// ------------------------------------------------------------------------------------------- the watchers
void Game::watchers(float dt, Fx& fx) {
    if (dark_.left > 0) {                                  // the camera is blind, and nobody finds his way down here
        factory.misdeeds.clear();
        flicker_ = 1;
        return;
    }
    // the camera pans, stops, pans back
    float to = 0.55f * smooth(-0.35f, 0.35f, std::sin(clock * 0.23f)) - 0.12f;
    if (const float was = std::sin((clock - dt) * 0.23f), now = std::sin(clock * 0.23f); (was < -0.3f && now >= -0.3f) || (was > 0.3f && now <= 0.3f)) fx.play(Snd::Camera, {-0.25f, 0.34f, -0.5f}, 0.10f, 1.3f);
    camYaw_ = approach(camYaw_, to, 1.6f, dt);
    // old tubes
    flickT_ -= dt;
    if (flickT_ < 0) flickT_ = why.range(6, 22) * (1.15f - 0.8f * factory.age);
    float f = flickT_ < 0.35f && factory.age > 0.10f ? (why.due(0.5f) ? 0.55f : 1.f) : 1;
    flicker_ = approach(flicker_, f, 45, dt);
    // ---- the manager's rounds
    bossWait_ -= dt;
    if (bossWait_ <= 0 && bossT_ < 0) bossT_ = 0, stepT_ = 0, bossWait_ = why.range(110, 260);
    if (bossT_ >= 0) {
        bossT_ += dt, stepT_ -= dt;
        bool near = bossT_ > 5 && bossT_ < 12;
        if (stepT_ <= 0 && bossT_ < 18 && !(bossT_ > 7 && bossT_ < 11)) {
            stepT_ = 0.62f;
            float d = bossT_ < 7 ? 1 - bossT_ / 7 : (bossT_ - 11) / 7;
            fx.play(Snd::Step, cam.pos + vec3{-1.8f * d * 2, -0.9f, 0.7f}, 0.75f * (1 - 0.75f * d), 1);
        }
        if (bossT_ < dt * 1.5f) fx.play(Snd::Door, {-2.5f, 0.3f, 1}, 0.5f, 0.8f);
        if (near && why.builds(dt * 0.6f)) factory.tell(S_MANAGER, {0.1f, 0.1f, 0.2f}, 1.6f, 0.8f);
        if (bossT_ > 19) bossT_ = -1;
    }
    bool boss = (bossT_ > 5 && bossT_ < 12) || (auditT_ > 3 && auditT_ < AUDIT_SECONDS - 5);
    for (const Misdeed& m : factory.misdeeds) {
        if (auditT_ > 3) blame_ += 0.5f * m.weight;
        float w = m.weight * (m.kind == 1 ? 0.75f : m.kind == 2 ? 0.55f : 0.30f) * (boss ? 2.2f : 0.6f + 0.4f * sat(1 - 2 * std::fabs(camYaw_ - 0.6f * std::atan2(m.at.x + 0.25f, m.at.z + 0.5f))));
        suspicion += w;
        if (m.kind == 2 && (boss || why.due(0.15f))) scold_ = 2;
        else if (suspicion > 1) scold_ = 1;
    }
    factory.misdeeds.clear();
    suspicion = std::max(0.f, suspicion - dt * 0.0022f);
    if (scold_ && scoldT_ <= 0) {
        // called to order: a stamp on the wage slip, and everybody saw it
        scoldT_ = 3.2f;
        (scold_ == 2 ? tally.fineTheft : tally.fineCruelty) += scold_ == 2 ? FINE_THEFT : FINE_CRUELTY;
        coin_ = -(scold_ == 2 ? FINE_THEFT : FINE_CRUELTY), coinT_ = 3;
        suspicion = 0.25f;
        fx.play(Snd::Sting, ear, 0.8f, 1), fx.play(Snd::Stamp, ear, 0.9f, 0.8f), fx.haptic(1, 2);
        factory.tell(S_MANAGER, {0.1f, 0.1f, 0.2f}, 1.6f, 1);
        if (scold_ == 2) {
            for (auto& a : pocket) if (a) a->place = AT_BELT, a->passed = false, returning.push_back(std::move(a));
            pocket.clear();
        }
    }
    if (scoldT_ > 0) { scoldT_ -= dt; if (scoldT_ <= 0) scold_ = 0; }
}

// ------------------------------------------------------------------------------------------------- the pit
void Game::intoPit(std::unique_ptr<Actor> a, bool chute) {
    a->place = AT_PIT, a->slot = -1, a->passed = false, a->escapee = false, a->order = {};
    a->e.joined = day, a->e.mind.snapped = true;
    a->e.seenShape = a->e.seenTough = a->e.seenPull = -1;
    vec3 at = chute ? vec3{why.range(-0.02f, 0.02f), 0.235f, -0.560f} : vec3{why.range(-0.25f, 0.3f), 0.02f, why.range(-0.5f, -0.1f)};
    Actor& b = pit.spawn(std::move(a), at, rng.range(-3, 3), chute ? vec3{rng.range(-0.2f, 0.2f), -0.3f, rng.range(0.45f, 0.75f)} : vec3{});
    if (chute) pit.phys.bodies[size_t(b.body)].w = b.e.mind.why.dir() * 7;
    if (chute) pit.feel(b, S_CHUTE_DROP, 1, b.struckT > 0 ? b.struckBy : -1);
    pit.feel(b, S_PIT_ARRIVE, 1);
    pitAwake_ = 5;
}
void Game::pitWork(float dt, Fx& fx) {
    pit.dark = lerp(0.95f, 0.62f, dark_.k);
    const float current = dark_.left > 0 ? 0.f : 1.f;
    if (!current) ramPull_ = false;
    // ---- the press: whatever lies on the anvil, whoever it is, or as much of him as lies there
    const float want = ramPull_ && !crushed_ ? -0.125f : crushed_ ? 0.12f : 0.34f;
    ramV_ = approach(ramV_, want, ramPull_ ? 5 : 3, dt);
    const float before = ram_;
    ram_ = clampf(ram_ + ramV_ * dt / RAM_TRAVEL, 0.012f, 1);
    if (ramPull_ && before >= 1 && ram_ < 1) fx.play(Snd::Steam, PRESS + vec3{0, 0.25f, 0}, 0.5f, 0.8f);
    const int flat = pit.press(PRESS, {0.070f, 0.060f}, ram_ * RAM_TRAVEL, dt, fx);
    inPress_ = pit.pressed.empty() ? 0 : pit.pressed[0];
    if (ramPull_ && !crushed_ && ram_ <= 0.013f) {
        crushed_ = true, scrape_ = 0;
        if (flat) {
            tally.recycled += flat;
            fx.play(Snd::Crush, PRESS, 1, 1), fx.haptic(1, 2), pit.stainAround(PRESS + vec3{0.02f, 0, 0.09f}, 0.16f, 26, inPress_);
        } else fx.play(Snd::Clank, PRESS, 0.9f, 0.7f), fx.haptic(0.6f, 1);
    }
    if (crushed_ && ram_ > 0.35f) {
        // what is left is rubber; the scraper takes it
        scrape_ += dt * 1.4f;
        bool any = false;
        for (size_t i = 0; i < pit.actors.size(); i++) {
            Actor& a = *pit.actors[i];
            if (a.squash <= 0.5f || !a.e.dead) continue;
            any = true;
            phys::Body& b = pit.phys.bodies[size_t(a.body)];
            b.held = true, b.target.x -= dt * 0.12f * smooth(0.2f, 0.9f, scrape_), b.wake();
            if (scrape_ > 1.15f) { if (auto gone = pit.take(a.e.id)) tiles.drop(gone->tile); i--; }
        }
        if (any && scrape_ > 1.15f) fx.play(Snd::Squish, PRESS, 0.6f, 0.7f);
        if (!any || scrape_ > 1.15f) crushed_ = false;
    }
    // ---- the lift back to the line
    green_ = std::max(0.f, green_ - dt * 0.7f), amber_ = std::max(0.f, amber_ - dt * 0.7f), red_ = std::max(0.f, red_ - dt * 0.9f);
    auto inCage = [&](const Actor& a) {
        vec3 c = pit.boxOf(a).c;
        return !a.held && std::fabs(c.x - LIFT.x) < 0.052f && std::fabs(c.z - LIFT.z) < 0.044f && c.y < 0.075f + lift_ * 0.4f;
    };
    if (liftState_ == 0) {
        // The one the inspector put in goes up, whoever it is: choosing is his business. The lamp only says what the scales think.
        Actor* on = liftFor_ ? pit.find(liftFor_) : nullptr;
        if (on && on->held) on = nullptr;
        lift_ = approach(lift_, 0, 5, dt);
        if (on && lift_ < 0.03f && inCage(*on) && current > 0) {
            liftT_ += dt;
            if (liftT_ > 0.45f) {
                bool fit = !on->e.dead && on->e.score() >= GATE_SCORE;
                liftState_ = 1, inLift_ = on->e.id, liftFor_ = 0, liftT_ = 0, lift_ = 0;
                (fit ? green_ : amber_) = 3, on->place = AT_GATE;
                // whoever stands in the way is shoved out
                for (auto& w : pit.actors)
                    if (w->e.id != inLift_ && inCage(*w)) pit.phys.bodies[size_t(w->body)].impulse(vec3{-0.05f, 0.02f, 0.035f}, pit.boxOf(*w).c), pit.feel(*w, S_PUSHED, 0.8f);
                pit.feel(*on, S_LIFT_ACCEPT, 1, -1, LIFT + vec3{0, 0.4f, 0});
                pit.tell(S_SEE_CHOSEN, LIFT, 1.3f, 1, inLift_, inLift_);
                fx.play(Snd::Accept, LIFT, 0.8f, 1), fx.play(Snd::Clank, LIFT, 0.5f, 0.9f), fx.haptic(0.7f, 1);
                tally.returned++;
            }
        } else if (!on) liftFor_ = 0, liftT_ = 0;
        else if (!slides_.size() && (liftT_ -= dt) < -1.5f) liftFor_ = 0, liftT_ = 0;      // it got away
    } else {
        lift_ += dt * 0.55f * current;
        if (Actor* a = pit.find(inLift_)) {
            phys::Body& b = pit.phys.bodies[size_t(a->body)];
            b.held = true, b.grip = {}, b.holdForce = 3, b.targetQ = axisAngle({0, 1, 0}, yawTo(LIFT, cam.pos)), b.target = LIFT + vec3{0, lift_ * 0.40f - a->e.lo.y * 0.001f, 0} + rotate(b.targetQ, a->e.centre() * 0.001f), b.wake();
            if (lift_ >= 1) {
                fx.play(Snd::Gate, LIFT + vec3{0, 0.4f, 0}, 0.7f, 1), fx.haptic(0.4f, 1);
                auto up = pit.take(inLift_);
                up->visits++, up->place = AT_BELT, up->e.mind.snapped = false, up->order = {};
                tiles.drop(up->tile), up->tile = -1;
                returning.push_back(std::move(up));
                liftState_ = 0, inLift_ = 0;
            }
        } else liftState_ = 0, inLift_ = 0;
    }
    sweep(dt, fx);
    pit.tick(dt, ghost_ || site_ != PIT ? Hand{} : hand_, fx, level_);
    pit.misdeeds.clear();                              // nobody up there cares
}
