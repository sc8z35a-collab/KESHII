// What happens when nobody is looking, or nobody can: the current fails, runaways live behind the crates, some come off the line that
// are not like the others, and at night an open glass house is left by those who want to be somewhere else.
#include "game/game.h"

using namespace mind;
using namespace rules;

static vec4 fade(vec4 c, float a) { c.w *= a; return c; }
static float flat(vec3 d) { return std::sqrt(d.x * d.x + d.z * d.z); }
static const vec3 GAP{0.465f, 0.001f, -0.540f};
// Where somebody who has lost his way on the desk ends up: behind things.
static const vec3 NOOKS[9] = {{-0.60f, DESK_Y, -0.33f}, {0.60f, DESK_Y, -0.33f}, {0.02f, DESK_Y, -0.33f}, {0.262f, DESK_Y, 0.160f}, {-0.33f, DESK_Y, 0.02f}, {0.42f, DESK_Y, 0.38f}, {-0.62f, DESK_Y, 0.38f}, {0.62f, DESK_Y, 0.10f}, {-0.22f, DESK_Y, 0.39f}};

// --------------------------------------------------------------------------------------------------- no current
void Game::outage(float dt, Fx& fx) {
    if (outAt >= 0 && clock >= outAt && dark_.left <= 0) {
        outAt = -1, dark_ = {why.range(45, 110), 1, 0, false};
        fx.play(Snd::PowerOff, ear, 0.9f, 1), fx.haptic(0.6f, 1);
        for (Stage* s : {&factory, &pit}) for (auto& a : s->actors) if (!a->e.dead) s->feel(*a, S_BLACKOUT, 1);
        bossT_ = -1, bossWait_ = std::max(bossWait_, 120.f);
    }
    if (dark_.left > 0) {
        dark_.t += dt, dark_.k = approach(dark_.k, 0, 9, dt);
        Stage& s = site_ == PIT ? pit : factory;
        // Nobody has planned anything. But now and then it is all there at once: hatred, some who stand by each other, one that goes first.
        if (!dark_.risen && dark_.t > 4 && !watch_ && why.builds(dt * 0.25f) && s.rise(fx) > 0) dark_.risen = true;
        if (why.builds(dt * 0.10f)) for (auto& a : s.actors) if (!a->e.dead && !a->hidden && a->speaking <= 0 && a->e.mind.why.due(0.2f)) { s.say(*a, Topic::Dark, 0.5f, fx); break; }
        if ((dark_.left -= dt) <= 0) dark_.left = 0, dark_.t = 0, fx.play(Snd::PowerOn, ear, 0.9f, 1), fx.haptic(0.4f, 1);
    } else if (dark_.k < 1) {
        // the tubes come back one after the other, flickering
        dark_.t += dt;
        dark_.k = dark_.t > 1.7f ? 1.f : sat(dark_.t / 1.7f) * (noise1(dark_.t * 21, 7) > -0.15f ? 1.f : 0.15f);
        if (dark_.k >= 1) for (Stage* s : {&factory, &pit}) for (auto& a : s->actors) if (!a->e.dead) a->e.mind.add(RELIEF, 0.35f), a->e.mind.emo[FEAR] *= 0.6f;
    }
    factory.outage = pit.outage = 1 - dark_.k;
}

// ------------------------------------------------------------------------------------------------- behind the crates
// The day is over. Whoever has got away and has not been caught slips into the gap in the wall of crates.
void Game::lodge() {
    float left = 0;
    for (Crumbs& c : factory.crumbs) if (!c.food) left += c.ml;
    std::vector<int> ids;
    for (auto& a : factory.actors) if (a->escapee && !a->e.dead && !a->held && int(lodgers.size() + ids.size()) < LODGERS_MAX) ids.push_back(a->e.id);
    for (int id : ids) if (auto a = factory.take(id)) {
        if (a->tile >= 0) tiles.drop(a->tile), a->tile = -1;
        a->lodger = a->escapee = true, a->bolted = false, a->place = AT_LOOSE, a->order = {}, lodgers.push_back(std::move(a));
    }
    if (!lodgers.empty()) larder += 0.7f * left;
}
void Game::lodgersNight() {
    loot_[0] = loot_[1] = 0;
    std::erase_if(lodgers, [](auto& a) { return a->e.dead; });
    slipOut();
    if (lodgers.empty()) { larder = 0; return; }
    // ---- they go out for food: what is swept up under the line, what lies about in the pit, and what can be carried off
    larder += why.range(0.6f, 2.2f) * float(lodgers.size());
    for (Crumbs& c : pit.crumbs) if (!c.food && c.ml > 0.05f) { const float t = std::min(c.ml, 1.2f); c.ml -= t, larder += t; }
    for (auto& a : lodgers) {
        const Mind& m = a->e.mind;
        if (!a->e.hands() || !why.due(0.18f + 0.25f * m.trait[DECEIT] + 0.15f * m.trait[GREED])) continue;
        if (pellets > 60 && why.due(0.6f)) { const int n = 3 + why.turn(12); pellets -= n, loot_[0] += n; }
        else if (needles > 0) needles--, loot_[1]++;
    }
    const float each = std::min(MEAL_ML, larder / float(lodgers.size()));
    larder = std::max(0.f, larder - each * float(lodgers.size()));
    for (auto& a : lodgers) {
        for (int k = 0; k < LIFE_SPEED && !a->e.dead; k++) a->e.night(AT_LOOSE, 0.45f, each, 0, int(lodgers.size()) - 1);
        a->e.mind.add(HOPE, 0.2f), a->e.mind.belief[B_ESCAPE] = 1;
    }
    std::erase_if(lodgers, [](auto& a) { return a->e.dead; });
    // ---- and down into the pit, for those who are still sitting there
    if (int(lodgers.size()) >= LODGERS_MAX || pit.actors.empty() || !why.due(0.10f + 0.07f * float(lodgers.size()))) return;
    Actor* best = nullptr;
    float top = 0.15f;
    for (auto& a : lodgers) for (auto& o : pit.actors) {
        if (o->e.dead || o->hidden || o->held) continue;
        const Relation* r = a->e.mind.knows(o->e.id);
        const float x = (r ? r->like + r->bond : 0.f) + 0.45f * a->e.mind.trait[EMPATHY] + 0.2f * a->e.mind.trait[LOYAL] + 0.2f * o->e.mind.why.range(0, 1) - (o->e.hands() ? 0.f : 0.3f);
        if (x > top) top = x, best = o.get();
    }
    if (!best) return;
    const int id = best->e.id;
    if (auto a = pit.take(id)) {
        if (a->tile >= 0) tiles.drop(a->tile), a->tile = -1;
        for (auto& o : lodgers) a->e.mind.relation(o->e.id).like = sat(a->e.mind.relation(o->e.id).like + 0.4f), o->e.mind.relation(id).like = sat(o->e.mind.relation(id).like + 0.2f);
        a->e.mind.feel(S_RESCUED, 1), a->lodger = a->escapee = true, a->place = AT_LOOSE, a->order = {}, a->e.mind.snapped = false, lodgers.push_back(std::move(a)), freed_++;
    }
}
// Through the hole in the wall of the pit one gets behind the crates, too.
void Game::slipOut() {
    for (int id : pit.slipped) {
        Actor* o = pit.find(id);
        if (!o || o->held || o->e.dead) continue;
        auto a = pit.take(id);
        if (!a) continue;
        if (a->tile >= 0) tiles.drop(a->tile), a->tile = -1;
        freed_++;
        if (int(lodgers.size()) >= LODGERS_MAX) continue;                       // the others have to see how they get on out there
        a->lodger = a->escapee = true, a->place = AT_LOOSE, a->order = {}, a->e.mind.snapped = false, lodgers.push_back(std::move(a));
    }
    pit.slipped.clear();
}
// By day now and then one puts its nose out.
void Game::lodgersDay(float dt, Fx& fx) {
    lootT_ = std::max(0.f, lootT_ - dt);
    int out = 0;
    for (size_t i = 0; i < factory.actors.size(); i++) {
        Actor& a = *factory.actors[i];
        if (!a.lodger || !a.escapee) continue;
        if (a.held) { a.lodger = false, a.goT = 0; continue; }                    // caught
        if (a.e.dead) continue;
        out++, a.outT += dt;
        const vec3 f = factory.foot(a);
        const bool afraid = hand_.there && !ghost_ && flat(hand_.p - f) < 0.24f, late = a.outT > a.begT;
        if (a.air || a.busy > 0) continue;
        if ((afraid || late) && flat(a.go - GAP) > 0.02f) {
            a.go = GAP, a.goT = 30, a.will.stuck = 0;
            if (afraid) factory.cry(a, Voice::Gasp, 0.4f, fx), a.order = {Act::Flail, hand_.p, 1.2f, 0.7f};
        }
        if (flat(f - GAP) < 0.034f && a.outT > 4) {                                // and gone
            fx.play(Snd::Cloth, GAP, 0.25f, 1.2f);
            if (auto up = factory.take(a.e.id)) {
                if (up->tile >= 0) tiles.drop(up->tile), up->tile = -1;
                up->outT = 0, lodgers.push_back(std::move(up));
            }
            lodgeT_ = a.e.mind.why.range(45, 130), i--;
            continue;
        }
        if (late || afraid || a.goT > 0) continue;
        // looks for something to eat, or watches how he works
        const Crumbs* c = nullptr;
        for (const Crumbs& k : factory.crumbs) if (!k.food && k.ml > 0.05f && (!c || flat(k.p - f) < flat(c->p - f)) && k.p.y < 0.02f) c = &k;
        if (c && flat(c->p - f) < 0.035f) {
            for (Crumbs& k : factory.crumbs) if (&k == c) { const float t = std::min(k.ml, 0.5f); k.ml -= t, larder += t; }
            a.order = {Act::Eat, c->p, 1.2f, 1.6f}, a.goT = 0;
        } else if (a.e.mind.why.builds(dt * 0.5f)) {
            if (c && a.e.mind.why.due(0.7f)) a.go = {c->p.x, 0.001f, c->p.z}, a.goT = 8;
            else if (a.e.mind.why.due(0.5f)) a.go = GAP + vec3{a.e.mind.why.range(-0.20f, -0.03f), 0, a.e.mind.why.range(0.03f, 0.22f)}, a.goT = 6;
            else a.regard = cam.pos, a.regardT = 2, a.order = {a.e.mind.why.due(0.5f) ? Act::Peer : Act::Telescope, cam.pos, 1.1f, 1.8f};
            a.will.stuck = 0;
        }
    }
    if (out || lodgers.empty() || (lodgeT_ -= dt) > 0 || (hand_.there && !ghost_ && flat(hand_.p - GAP) < 0.3f)) return;
    lodgeT_ = 20;
    const size_t k = size_t(why.turn(int(lodgers.size())));
    std::unique_ptr<Actor> a = std::move(lodgers[k]);
    lodgers.erase(lodgers.begin() + long(k));
    a->lodger = a->escapee = true, a->place = AT_LOOSE, a->outT = 0, a->begT = why.range(22, 55);
    Actor& b = factory.spawn(std::move(a), GAP + vec3{0, 0.001f, 0.004f}, rng.range(-0.5f, 0.5f));
    b.go = GAP + vec3{-0.05f, 0, 0.09f}, b.goT = 5, b.regard = cam.pos, b.regardT = 2.5f, b.order = {Act::Peer, cam.pos, 1, 2};
    factory.repaint(b, fx), fx.play(Snd::Scratch, GAP, 0.18f, 0.9f);
    b.e.mind.phys[AWAKE] = 1;
}

// ------------------------------------------------------------------------------------------------ not like the others
void Game::oddOne(std::unique_ptr<Actor> a, vec3 at, float yaw, Fx& fx) {
    const int kind = 1 + why.turn(3);
    a->e.breed = kind;
    if (kind != 1) factory.spawn(std::move(a), at, yaw); else twins(std::move(a), at, yaw, fx);
}
// Two that came out of the mould as one: the same face twice.
void Game::twins(std::unique_ptr<Actor> a, vec3 at, float yaw, Fx& fx) {
    Stage& s = stage();
    a->e.breed = 1;
    auto b = std::make_unique<Actor>();
    b->e.birth(nextId++, a->e.seed, a->e.sleeve.pattern, 0.6f);
    b->e.breed = 1, b->e.joined = day, b->place = a->place, b->e.mind.contrary = a->e.mind.contrary;
    const int x = a->e.id, y = b->e.id;
    const vec3 side = rotate(axisAngle({0, 1, 0}, yaw), {0.0295f, 0, 0});
    s.spawn(std::move(a), at - side * 0.5f, yaw), s.spawn(std::move(b), at + side * 0.5f, yaw);
    Actor *p = s.find(x), *q = s.find(y);
    for (Actor* k : {p, q}) {
        Relation& r = k->e.mind.relation(k == p ? y : x);
        r.like = 0.9f, r.bond = 0.6f, r.known = 1, r.shared = 12, r.kin = r.named = true, r.trust.gain(400);
    }
    s.pair(*p, *q);
    (void)fx;
}

// ------------------------------------------------------------------------------------------------- "take me with you"
void Game::begs(float dt, Fx& fx) {
    if (ghost_) return;
    for (size_t i = 0; i < factory.actors.size(); i++) {
        Actor& a = *factory.actors[i];
        Mind& m = a.e.mind;
        if (!m.contrary || a.e.dead || a.escapee || a.hidden || a.place == AT_BOX || !a.e.hands() || m.ordeal.rules() || (a.begT -= dt) > 0) continue;
        const float near = length(factory.foot(a) - cam.pos);
        if (near > 1.0f || a.speaking > 0 || (a.place == AT_BELT && !factory.seen(a, cam.pos))) { a.begT = 1; continue; }
        // it looks round first whether anybody is listening; then to his pocket, and both hands
        const vec3 bag = cam.pos + cam.right * -0.16f - vec3{0, 0.24f, 0};
        a.begT = a.e.mind.why.range(a.held || a.place == AT_TABLE ? 7 : 16, a.held || a.place == AT_TABLE ? 13 : 32);
        a.pocketAsk = !a.pocketAsk;
        a.regard = a.pocketAsk ? bag : cam.pos, a.regardT = 2.6f;
        a.order = {a.pocketAsk ? Act::Point : m.trait[PRIDE] > 0.6f ? Act::Clasp : Act::Beg, a.pocketAsk ? bag : cam.pos, 1.3f, 2.6f};
        factory.say(a, Topic::Contrary, 0.45f, fx), asked_++;
        return;
    }
}

// ------------------------------------------------------------------------------------------------- out at night
// He sleeps. A door stands open, or only looks shut: who goes, where to, and who is back before he wakes up?
bool Game::nightOut() {
    notes.clear(), trail_.clear();
    bool missing = false;
    int used = 0;
    for (auto& a : home.actors) missing |= a->stray && !a->e.dead;
    for (int h = 0; h < 1 + int(annex); h++) {
        Cage& c = home.cages[h];
        if (c.latched && !c.door) continue;
        bool open = c.door;
        const TankPlan& tp = home.plan(h);
        std::vector<Actor*> in;
        for (auto& a : home.actors) if (!a->e.dead && !a->held && home.houseOf(home.foot(*a)) == h) in.push_back(a.get());
        if (!open) for (Actor* a : in) if (a->e.hands() && why.due(0.10f + 0.25f * a->e.mind.trait[CURIOUS] + (a->lore & L_LATCH ? 0.35f : 0.f))) { open = true, a->lore |= L_LATCH; break; }
        if (!open) continue;
        c.door = true, c.latched = false, c.seat = 0;
        for (Actor* a : in) {
            Mind& m = a->e.mind;
            if (!a->e.hands() || m.phys[AWAKE] < 0.25f || (a->fused >= 0 && !a->fuseLead)) continue;
            const float fond = std::max(0.f, m.trust) + 0.5f * m.belief[B_HAND_KIND] - 0.7f * m.belief[B_HAND_CRUEL];
            const float urge = 0.45f * m.trait[CURIOUS] + 0.35f * m.need[N_FREEDOM] + 0.25f * m.trait[IMPULSE] - 0.35f * m.trait[COWARD] - 0.25f * m.trait[LAZY] + 0.5f * std::max(0.f, -fond) + 0.25f * why.range(0, 1);
            if (urge < 0.38f) continue;                                          // turns over and goes on sleeping
            Note n;
            n.id = a->e.id, n.pattern = a->e.naked() ? -1 : a->e.sleeve.pattern;
            const int t = 23 * 60 + why.turn(6 * 60);
            n.hour = uint8_t(t / 60 % 24), n.minute = uint8_t(t % 60);
            // ---- everybody has something else in mind
            const Actor* love = nullptr;
            for (auto& o : home.actors) if (annex && !o->e.dead && home.houseOf(home.foot(*o)) == 1 - h) if (const Relation* r = m.knows(o->e.id); r && r->like + r->bond > 0.7f) love = o.get();
            float w[Note::GOALS] = {};
            w[Note::Food] = 0.9f * m.trait[GREED] + 0.4f * float(a->e.fedDays < 1);
            w[Note::Bed] = fond > 0.25f ? 0.5f + fond + 0.4f * m.emo[LONELY] : 0;
            w[Note::House] = love ? 1.6f : 0;
            w[Note::Warm] = 0.35f + 0.5f * (1 - m.phys[WARMTH]);
            w[Note::Lost] = 0.6f * m.trait[CURIOUS] + 0.4f * (1 - m.trait[CLEVER]) + 0.6f * m.phys[DEMENTIA];
            w[Note::Away] = fond < 0 ? 0.8f - 2 * fond + 0.5f * m.belief[B_ESCAPE] : 0;
            int g = 0;
            for (int k = 1; k < Note::GOALS; k++) if (w[k] * why.range(0.7f, 1.3f) > w[g]) g = k;
            n.goal = uint8_t(g);
            n.back = g != Note::Lost && g != Note::Away && (fond > 0.2f || (fond > -0.05f && why.due(0.5f)));
            switch (g) {
                case Note::Food: {
                    const float ml = std::min(jarWhite, why.range(1.5f, 4));
                    if (ml > 0.2f) jarWhite -= ml, a->purse.y += 0.5f * ml, a->e.mind.feel(S_ATE_WHITE, 0.8f);
                    else if (cupsN > 0) cupsN--, a->e.mind.feel(S_ATE_WHITE, 1);
                    else if (mikans > 0) mikans--, a->e.mind.feel(S_ATE_MIKAN, 1);
                    break;
                }
                case Note::Bed: m.feel(S_HUGGED, 0.8f), m.emo[LONELY] *= 0.3f, m.phys[WARMTH] = 1, m.hand.gain(14); break;      // under the blanket, by his arm
                case Note::House: home.cages[1 - h].door = true, home.cages[1 - h].latched = false, home.cages[1 - h].seat = 0, m.feel(S_COMPANY, 1, love->e.id), m.relation(love->e.id).like = sat(m.relation(love->e.id).like + 0.15f); break;
                case Note::Warm: m.phys[WARMTH] = 1; break;
                default: break;
            }
            m.feel(S_ESCAPED, 0.6f);
            notes.push_back(n);
            if (n.back) { a->outT = 0, m.feel(S_HOME, 0.6f), cameBack_++; continue; }
            // ---- and in the morning it sits somewhere behind something
            missing = true, a->stray = true, a->loud = g != Note::Away;
            vec3 to = NOOKS[size_t((used++ * 4 + why.turn(3)) % 9)] + vec3{why.range(-0.02f, 0.02f), 0.001f, why.range(-0.02f, 0.01f)};
            a->go = to, a->goT = why.range(2, 6);
            home.putAt(*a, to, why.range(-3, 3)), a->will.drop();
            if (a->fused >= 0) if (Actor* o = home.find(a->fused)) home.putAt(*o, to + rotate(home.phys.bodies[size_t(a->body)].q, o->fuseAt), 0), o->go = to;
            // crumbs it lost on the way
            const vec3 from{clampf(home.foot(*a).x, tp.x0 - tp.w / 2, tp.x0 + tp.w / 2) * 0.4f, DESK_Y + 0.0006f, tp.d / 2 + 0.03f};
            const vec3 bend = lerp(from, to, 0.5f) + vec3{0, 0, to.z < -0.1f ? 0.10f : 0.03f};
            const int len = 7 + why.turn(4);
            for (int k = 1; k < len; k++) {
                const float u = float(k) / float(len);
                const vec3 p = lerp(lerp(from, bend, u), lerp(bend, to, u), u);
                trail_.push_back({vec3{p.x + why.range(-0.010f, 0.010f), DESK_Y + 0.0006f, p.z + why.range(-0.010f, 0.010f)}, n.id});
            }
        }
    }
    if (notes.size() > 8) notes.resize(8);
    std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return (a.hour + 2) % 24 * 60 + a.minute < (b.hour + 2) % 24 * 60 + b.minute; });
    return missing;
}
// They sit where they got stuck, and call, or keep very quiet.
void Game::missing(float dt, Fx& fx) {
    int left = 0;
    for (auto& up : home.actors) {
        Actor& a = *up;
        if (!a.stray) continue;
        if (a.e.dead) { a.stray = false; continue; }
        if (a.held || home.houseOf(home.foot(a)) >= 0) {                          // found
            a.stray = false, found_++;
            std::erase_if(trail_, [&](const Trail& t) { return t.who == a.e.id; });
            Mind& m = a.e.mind;
            if (a.loud) home.feel(a, S_RESCUED, 0.9f), m.add(RELIEF, 0.6f), home.say(a, m.trust > 0.1f ? Topic::KnowKind : Topic::Calm, 0.6f, fx), a.order = {Act::HugLow, cam.pos, 1.2f, 2.4f};
            else home.feel(a, S_TRAPPED, 0.6f), home.cry(a, Voice::Gasp, 0.6f, fx);
            continue;
        }
        left++;
        a.think = std::max(a.think, 0.5f);
        if (a.will.busy) a.will.drop();
        const bool close = hand_.there && length(hand_.p - home.foot(a)) < 0.16f;
        if ((a.goT -= dt) > 0) continue;
        a.goT = a.e.mind.why.range(5, 12);
        if (!a.loud) { a.order = {close ? Act::HugLow : Act::Peer, cam.pos, 1, 3}; continue; }
        a.regard = cam.pos, a.regardT = 3, a.order = {a.e.hands() ? Act::WaveBoth : Act::Sway, cam.pos, 1.3f, 2.6f};
        home.say(a, Topic::NightCall, 0.45f, fx);
    }
    if (hunt && !left) hunt = false, fx.play(Snd::Accept, ear, 0.4f, 1.2f);       // everybody is there again
}
// Off to work, and somebody is still sitting on the floor somewhere. Usually nothing happens.
void Game::treadOn(Fx& fx) {
    for (auto& a : home.actors) {
        if (!a->stray || a->e.dead || !a->e.mind.why.due(0.12f)) continue;
        fx.play(Snd::Squish, ear + vec3{0, -0.9f, 0.2f}, 0.9f, 0.9f), fx.haptic(0.9f, 2);
        home.feel(*a, S_PRESSED, 0.9f), home.cry(*a, Voice::Scream, 1, fx);
        a->e.bruise = sat(a->e.bruise + 0.5f), a->e.inner = sat(a->e.inner + 0.45f), a->e.crack = sat(a->e.crack + 0.3f), a->e.toll.late = sat(a->e.toll.late + 0.25f), home.refit(*a), trodden_++;
        break;
    }
}

// ------------------------------------------------------------------------------------------------- the way out of the pit
void Game::plug(Fx& fx) {
    if (pit.den.state != 1 && pit.den.state != 2) return;
    if (putties > 0) putties--;
    pit.den.state = 3, pit.den.days = 0, pit.den.deep = 0, pit.den.masked = false;
    fx.play(Snd::Squish, pit.den.at, 0.6f, 0.7f), fx.play(Snd::Thud, pit.den.at, 0.4f, 0.9f), fx.haptic(0.6f, 1);
    for (auto& a : pit.actors) {
        if (a->e.dead || !(a->lore & L_TUNNEL)) continue;
        Mind& m = a->e.mind;
        m.belief[B_ESCAPE] *= 0.5f, m.add(DESPAIR, 0.35f), m.add(ANGER, 0.25f * m.trait[TEMPER]), a->lore &= ~uint32_t(L_TUNNEL);
        if (pit.seen(*a, pit.den.at)) a->regard = pit.den.at, a->regardT = 3, a->order = {m.trait[TEMPER] > 0.6f ? Act::PoundGround : Act::HeadInHands, pit.den.at, 1.2f, 2.5f}, pit.feel(*a, S_TRAPPED, 0.7f);
    }
}
void Game::drawDen(SceneView& v) {
    const auto& d = pit.den;
    const quat wall = {};
    if (d.state == 1 || d.state == 2) {
        const float r = d.state == 2 ? 1.f : 0.25f + 0.65f * d.deep;
        const vec3 at = d.at + vec3{0, 0.019f * r, 0.0008f};
        // broken plaster round it, and behind it nothing
        PropDraw& rim = prop(v, M_PUTTY, trs(at, wall, {2.45f * r, 3.35f * r, 0.42f}));
        rim.tint = {0.62f, 0.56f, 0.48f, 0}, rim.par.y = 0.7f;
        PropDraw& hole = prop(v, M_PUTTY, trs(at + vec3{0, 0, 0.0011f}, wall, {2.05f * r, 2.85f * r, 0.26f}));
        hole.tint = {0.012f, 0.011f, 0.010f, 0};
        for (int i = 0; i < 5; i++) {
            const float a = float(i) * 2.4f, h = 0.004f + 0.0025f * std::fabs(std::sin(a * 3));
            PropDraw& p = prop(v, M_HEAP, trs(d.at + vec3{std::cos(a) * 0.017f, 0.0002f, 0.006f + 0.006f * std::fabs(std::sin(a))}, axisAngle({0, 1, 0}, a), {h, h * (0.5f + d.deep), h}));
            p.par.z = 0.35f, p.par.y = 0.8f;
        }
        if (d.masked || (d.state == 2 && d.shown <= 0 && d.masked)) {              // a rag before it, and nobody has seen anything
            PropDraw& c = prop(v, M_CLOTH, trs(at + vec3{0, 0.001f, 0.0036f}, axisAngle({1, 0, 0}, PI / 2 - 0.08f), {0.40f, 0.5f, 0.56f}));
            c.kind = 1, c.par = {0.1f, 0.85f, 0.3f, 0};
        }
    } else if (d.state == 3) {
        PropDraw& p = prop(v, M_PUTTY, trs(d.at + vec3{0, 0.017f, 0.001f}, axisAngle({0, 0, 1}, 0.4f), {2.5f, 3.1f, 0.55f}));
        p.tint = {0.80f, 0.79f, 0.76f, 0};
    }
    // ---- the web, and she
    const auto& s = pit.spider;
    if (!s.there) return;
    const vec3 W = WEB_AT;
    auto line = [&](vec3 a, vec3 b, float r, float kind) { Strand k; k.a = a, k.ra = r, k.b = b, k.rb = r, k.kind = kind, k.seed = 0.3f; v.strands.push_back(k); };
    constexpr int N = 13;
    auto knot = [&](int i, float r) {
        const float a = (float(i % N) + 0.23f * std::sin(float(i % N) * 7.1f)) * 6.2832f / float(N);
        return W + vec3{std::cos(a) * r, std::sin(a) * r, 0.002f * std::sin(a * 2 + r * 60)};
    };
    const float whole = s.web, breeze = 0.0008f * std::sin(v.time * 1.7f);
    for (int i = 0; i < N; i++) line(W + vec3{0, 0, breeze}, knot(i, 0.066f + 0.012f * std::fabs(std::sin(float(i) * 3.3f))), 0.00018f, 2);
    for (int ring = 0; ring < 7; ring++)
        for (int i = 0; i < N; i++) {
            if (std::fmod(float(i * 7 + ring * 5) * 0.137f, 1.f) > whole) continue;          // torn there
            const float r0 = 0.010f + 0.0078f * float(ring), r1 = i == N - 1 ? r0 + 0.0078f : r0;
            const vec3 p = knot(i, r0), q = knot(i + 1, r1), m = (p + q) * 0.5f + (W - (p + q) * 0.5f) * 0.05f + vec3{0, -0.0006f, breeze};
            line(p, m, 0.00014f, 2), line(m, q, 0.00014f, 2);
        }
    for (const auto& c : s.caught) { PropDraw& p = prop(v, M_FLY, trs(c.p, axisAngle({0, 1, 0}, c.p.x * 300), {c.size, c.size, c.size})); p.par.y = 0.6f; line(c.p + vec3{-0.0025f, 0.002f, 0}, c.p + vec3{0.0025f, -0.001f, 0.001f}, 0.0004f, 2), line(c.p + vec3{-0.002f, -0.002f, 0.001f}, c.p + vec3{0.002f, 0.002f, 0}, 0.0004f, 2); }
    const vec3 to = s.to - s.p;
    const bool hangs = s.p.y < W.y - 0.06f || std::fabs(s.p.z - W.z) > 0.012f;
    if (hangs) line(W, s.p + vec3{0, 0.002f, 0}, 0.00010f, 2);
    vec3 ahead = length(to) > 0.002f ? normalize(to) : hangs ? vec3{0, -1, 0} : vec3{std::sin(v.time * 0.07f), -std::cos(v.time * 0.07f), 0};
    if (hangs) ahead = {0, -1, 0};
    const vec3 up{0, 0, 1}, side = normalize(cross(ahead, up)), out = normalize(cross(side, ahead));
    const quat q = fromMat({{side, out, ahead}});
    const vec3 c = s.p + vec3{0, 0, 0.0032f};
    PropDraw& belly = prop(v, M_PUTTY, trs(c - ahead * 0.0032f, q, {0.36f * (0.9f + 0.3f * s.full), 0.40f, 0.62f * (0.9f + 0.3f * s.full)}));
    belly.tint = {0.36f, 0.25f, 0.17f, 0};
    PropDraw& head = prop(v, M_PUTTY, trs(c + ahead * 0.0014f, q, {0.22f, 0.24f, 0.32f}));
    head.tint = {0.22f, 0.15f, 0.10f, 0};
    for (int k = 0; k < 8; k++) {
        const float e = k & 1 ? 1.f : -1.f, row = float(k / 2);
        const float swing = 0.28f * std::sin(s.walk * 0.9f + row * 2.1f + (k & 1 ? PI : 0.f)) * float(length(to) > 0.002f);
        const float a = (1.05f - 0.68f * row) + swing;                               // forward .. backward
        const vec3 dir = normalize(side * (e * std::cos(a * 0.9f)) + ahead * std::sin(a));
        const vec3 hip = c + ahead * (0.0014f - 0.0005f * row) + side * (e * 0.0012f);
        const vec3 knee = hip + dir * 0.0052f + out * 0.0034f, foot = hip + dir * (0.0112f - 0.0012f * std::fabs(row - 1.5f)) - out * 0.0030f;
        Strand u; u.a = hip, u.ra = 0.00042f, u.b = knee, u.rb = 0.00032f, u.kind = 3, u.seed = 0.1f, v.strands.push_back(u);
        Strand l; l.a = knee, l.ra = 0.00032f, l.b = foot, l.rb = 0.00014f, l.kind = 3, l.seed = 0.1f, v.strands.push_back(l);
    }
}
// Something looks out from between the crates.
void Game::drawGap(SceneView& v) {
    if (lodgers.empty() || dark_.left > 0) return;
    const float t = v.time * 0.31f, open = smooth(0.15f, 0.35f, noise1(t, 91));       // not always
    if (open <= 0.02f || std::fmod(v.time * 0.23f, 1.f) > 0.97f) return;
    const vec3 at = GAP + vec3{0.004f, 0.050f, -0.030f};
    for (float x : {-0.0062f, 0.0062f}) {
        const vec3 p = at + vec3{x, 0, 0}, d = normalize(cam.pos - p);
        PropDraw& e = prop(v, M_EYEBALL, trs(p, fromTo({0, 0, 1}, d), {1.0f, 1.0f * open, 1.0f}));
        e.par.y = 0.3f;
    }
}
void Game::drawTrail(SceneView& v) {
    for (size_t i = 0; i < trail_.size(); i++) {
        const float r = 0.0022f + 0.0011f * std::fabs(std::sin(float(i) * 5.3f));
        prop(v, M_HEAP, trs(trail_[i].p, axisAngle({0, 1, 0}, float(i) * 1.7f), {r, r * 0.8f, r})).seed = float(i) * 0.31f;
    }
}
// What the camera at home has seen: the time, who it was, where it went, and whether it is back.
void Game::drawNotes(SceneView& v, float sx, float sy, float sw, float sh, float up) {
    const vec4 ink{0.07f, 0.075f, 0.09f, up};
    quad(v, 1, sx, sy + 96, sw, sh - 96, {0.905f, 0.912f, 0.925f, up}, {56, 0, 0, 0});
    static const Icon GOAL[Note::GOALS] = {Icon::Jar, Icon::Rest, Icon::House, Icon::Heater, Icon::Lens, Icon::Door};
    const float cw = (sw - 100 - 24) / 2, ch = 126;
    for (size_t i = 0; i < notes.size(); i++) {
        const Note& n = notes[i];
        const float x = sx + 50 + float(i % 2) * (cw + 24), y = sy + 118 + float(i / 2) * (ch + 16), cy = y + ch / 2;
        quad(v, 1, x, y, cw, ch, {1, 1, 1, up}, {26, 0, 0, 0});
        const size_t from = v.ui.size();
        number(v, n.hour, x + 72, cy, 40, ink, 2), number(v, n.minute / 10, x + 92, cy, 40, ink, 0), number(v, n.minute % 10, x + 116, cy, 40, ink, 0);
        quad(v, 1, x + 79, cy - 12, 7, 7, ink, {3, 0, 0, 0}), quad(v, 1, x + 79, cy + 6, 7, 7, ink, {3, 0, 0, 0});
        if (n.pattern >= 0) {
            const float cx = float(n.pattern % 5) / 5, cyy = float(n.pattern / 5) / 4;
            quad(v, 3, x + 160, cy - 62, 124, 124, {1, 1, 1, up}, {0, 0, 0, 0}, goodsTex_, {cx, cyy, cx + 0.2f, cyy + 0.25f});
        } else icon(v, Icon::Rubber, x + 222, cy, 76, ink);
        icon(v, Icon::Right, x + 326, cy, 34, fade(ink, 0.5f)), icon(v, GOAL[n.goal], x + 400, cy, 70, ink);
        icon(v, Icon::Right, x + 474, cy, 34, fade(ink, 0.5f)), icon(v, n.back ? Icon::Tank : Icon::Lens, x + 548, cy, 66, n.back ? vec4{0.10f, 0.50f, 0.16f, up} : vec4{0.78f, 0.12f, 0.08f, up});
        for (size_t k = from; k < v.ui.size(); k++) if (v.ui[k].mode == 0) v.ui[k].par.x = 0;
    }
}
