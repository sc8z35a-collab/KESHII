// Days, places, fingers and the eye.
#include "core/archive.h"
#include "game/game.h"

using namespace mind;
using namespace rules;
constexpr uint32_t SAVE_MAGIC = 0x4b455348, SAVE_VERSION = 5;
constexpr float DEG = PI / 180;

void Game::init(Renderer* r, uint64_t seed) {
    static const char* NAMES[MESHES] = {"carton", "lid", "tape", "label", "scissor_a", "scissor_b", "knife", "cloth", "ram", "cage", "fly", "wing", "bin", "sheet", "heap", "noodle", "feeder", "hopper", "jar", "camera",
                                        "camera_led", "camera_arm", "rod", "slab", "block"};
    R = r;
    for (int i = 0; i < MESHES; i++) mesh_[i] = R ? R->mesh(NAMES[i]) : -1;
    if (R) uiTex_ = R->texture("ui"), shopTex_ = R->texture("shop");
    rng = Rng(seed);
    Bytes pack;
    if (!g_readAsset || !g_readAsset("sounds.pack", pack) || !bank.open(std::move(pack))) logf("no sounds");
    for (Stage* s : {&factory, &pit, &home}) s->tiles = &tiles, s->nextId = &nextId, s->rng = Rng(rng.u32()), s->bank = &bank;
    factory.build(FACTORY), pit.build(PIT), home.buildHome(0);
    for (size_t i = 0; i < factory.phys.statics.size(); i++)
        if (factory.phys.statics[i].id == ST_TABLE) tableStatic_ = int(i);
    // the flap over the chute: closed while the pit is full
    phys::Static lid;
    lid.c = {CHUTE.x, 0.0135f, CHUTE.z}, lid.h = {0.062f, 0.0015f, 0.058f}, lid.id = ST_WALL, lid.on = false;
    chuteLid_ = int(factory.phys.statics.size());
    factory.phys.statics.push_back(lid);
    moneyShown_ = float(money);
}

// ------------------------------------------------------------------------------------------------ storage
bool Game::save() {
    for (Stage* s : {&factory, &pit, &home}) s->settle();
    arc::Writer w;
    uint32_t head[2] = {SAVE_MAGIC, SAVE_VERSION};
    w(head[0])(head[1]);
    saved = phase;
    // whatever is in the hand goes back where it came from
    io(w);
    return writeFileAtomic(g_dataDir + "/save.bin", w.out.data(), w.out.size());
}
void Game::storeFilms() {
    if (!R) return;
    for (int i = 0; i < 3; i++) {
        Bytes b = R->saveFilm(i);
        if (!b.empty()) writeFileAtomic(g_dataDir + "/film" + char('0' + i) + ".bin", b.data(), b.size());
    }
}
bool Game::load() {
    Bytes b;
    if (!readFile(g_dataDir + "/save.bin", b)) return false;
    arc::Reader r(b);
    uint32_t head[2] = {};
    r(head[0])(head[1]);
    if (head[0] != SAVE_MAGIC || head[1] != SAVE_VERSION) return false;
    io(r);
    if (!r.ok) { logf("save data damaged, starting over"); return false; }
    rebuildTank();
    for (Stage* s : {&factory, &pit, &home}) s->restore();
    for (auto* v : {&pocket, &returning}) for (auto& a : *v) a->body = -1, a->tile = -1;
    for (Parcel& p : parcels) for (auto& a : p.in) a->body = -1, a->tile = -1;
    for (auto& a : factory.actors)
        if (a->place == AT_BOX && a->slot >= 0) {
            phys::Body& k = factory.phys.bodies[size_t(a->body)];
            vec3 f;
            boxSlot(a->slot, f, k.targetQ);
            k.held = true, k.grip = {}, k.target = f + rotate(k.targetQ, a->e.centre() * 0.001f), k.holdForce = 0.9f, k.holdTorque = 0.012f, k.mask = 0;
        }
    for (int i = 0; i < 3; i++) films_[i].clear(), readFile(g_dataDir + "/film" + char('0' + i) + ".bin", films_[i]);
    if (R) for (int i = 0; i < 3; i++) if (!films_[i].empty()) R->restoreFilm(i, films_[i]);
    // blood and dirt on the skin are painted again from what is known about each of them
    int i = 0;
    for (Stage* s : {&factory, &pit, &home}) {
        Fx fx;
        for (auto& a : s->actors) s->repaint(*a, fx);
        owedClear_.insert(owedClear_.end(), fx.clearTiles.begin(), fx.clearTiles.end());
        owed_[i].insert(owed_[i].end(), s->fluids.splats.begin(), s->fluids.splats.end()), i++;
        s->fluids.clearFrame();
    }
    moneyShown_ = float(money);
    started = true;
    return true;
}
void Game::suspend() {
    if (held.kind) {
        Fx quiet;
        drop({}, quiet);
    }
    touches.clear();
    if (phase == Phase::Work || phase == Phase::Home) paused = true;
    if (started) save(), storeFilms();
}
bool Game::back() {
    if (phase == Phase::Work || phase == Phase::Home) { paused = !paused; return true; }
    return false;
}

std::unique_ptr<Actor> Game::make(float quality, float ageDays) {
    auto a = std::make_unique<Actor>();
    a->e.birth(nextId++, uint64_t(rng.u32()) << 20 ^ rng.u32(), rng.below(SLEEVE_KINDS), quality);
    for (float d = 0; d < ageDays; d += 1) a->e.night(AT_HOME, 0.1f, 0, 0, 0);
    if (ageDays > 0) a->e.restore();
    a->e.months = 0;
    a->e.joined = day;
    return a;
}
// The pit is older than this job. Those who live there have had years to turn into what they are.
void Game::populatePit() {
    for (int i = 0; i < 9; i++) {
        auto a = make(rng.range(0.15f, 0.5f), 0);
        Eraser& e = a->e;
        a->place = AT_PIT;
        e.mind.snapped = true;
        int days = int(rng.range(120, 1420));
        Severed s;
        if (rng.chance(0.6f)) e.cut(normalize(vec3{rng.range(-1, 1), -rng.f(), rng.range(-0.4f, 0.4f)}), rng.range(12, 30), 2, s);
        if (rng.chance(0.3f)) e.severArm(rng.below(2), rng.range(0.1f, 0.7f), s);
        for (int k = rng.below(4); k > 0; k--) e.gouge({rng.range(-15, 15), rng.range(5, 70), rng.chance(0.5f) ? 8.f : -8.f}, rng.range(1.5f, 5), true);
        e.life = std::max(e.life, float(days + 30));
        for (int d = 0; d < days && !e.dead; d++) e.night(AT_PIT, 0.7f, 0, rng.chance(0.05f) ? 0.4f : 0, 8);
        if (rng.chance(0.4f)) e.sleeve.pattern = -1, e.mind.nakedDays = 200;
        if (e.sleeve.pattern >= 0) e.sleeve.torn = sat(e.sleeve.torn + rng.f() * 0.6f), e.sleeve.crumple = rng.f();
        vec3 at{rng.range(-0.30f, 0.34f), 0.004f, rng.range(-0.50f, -0.08f)};
        Actor& b = pit.spawn(std::move(a), at, rng.range(-0.8f, 0.8f));
        if (rng.chance(0.6f)) {                 // most have been lying for a long time
            phys::Body& k = pit.phys.bodies[size_t(b.body)];
            k.q = axisAngle({0, 1, 0}, rng.range(0, 6)) * axisAngle({1, 0, 0}, -PI / 2);
            k.p.y += 0.01f;
        }
    }
    // traces of all that time
    for (int i = 0; i < 70; i++) {
        bool wall = i % 5 == 0;
        vec2 uv{sat(0.5f + 0.24f * rng.normal()), wall ? rng.range(0.45f, 0.95f) : sat(0.42f + 0.22f * rng.normal())};
        int kind = wall ? (rng.chance(0.6f) ? 3 : 4) : rng.chance(0.4f) ? 1 : 0;
        pit.fluids.stain(wall ? 1 : 0, uv, rng.range(0.005f, wall ? 0.014f : 0.022f), kind, {0, 0, rng.range(0.15f, 0.7f), rng.range(0, 0.4f)}, rng.range(0, 6));
    }
    for (int i = 0; i < 26; i++) pit.fluids.stain(0, {rng.f(), rng.f()}, rng.range(0.02f, 0.06f), 6, {0, 0, 0, rng.range(0.15f, 0.5f)}, rng.range(0, 6));
    for (const Splat& s : pit.fluids.splats) owed_[PIT].push_back(s);
    pit.fluids.clearFrame();
}
void Game::newGame() {
    money = START_MONEY, day = 1, wage = PAY_START, extraTally = 0, food = 70, drink = 70, house = 0, feeder = false;
    feederWhite = feederBlack = jarWhite = jarBlack = 0, noodles = drinks = 0, coats.clear(), pocket.clear(), returning.clear(), parcels.clear(), tally = {}, carton = {};
    suspicion = 0, clock = 0, taught = 0, nextId = 1, held = {}, slides_.clear();
    for (Stage* s : {&factory, &pit, &home}) {
        s->actors.clear(), s->bits.clear(), s->loose.clear(), s->flies.clear(), s->crumbs.clear(), s->phys.clear(), s->fluids.clearFrame(), s->misdeeds.clear();
        for (Patch& p : s->fluids.patches) memset(p.wet, 0, sizeof p.wet), memset(p.dried, 0, sizeof p.dried), memset(p.grime, 0, sizeof p.grime);
        s->day = 1;
    }
    for (int& o : tiles.owner) o = 0;
    factory.age = 0.02f, pit.age = 0.50f, home.age = 0;
    if (R) for (int i = 0; i < 3; i++) R->resetFilm(i, i == PIT ? 0.45f : 0.f);
    rebuildTank();
    populatePit();
    moneyShown_ = float(money);
    started = true;
    beginShift();
}

void Game::begin() {
    if (!load()) newGame();
    next_ = {true, true, saved, View::Inspect}, arrive();
    fading_ = false, fade_ = 1;
}

// ------------------------------------------------------------------------------------------- days and places
void Game::go(Phase p) {
    if (next_.on) return;
    next_ = {true, true, p, View::Inspect}, fading_ = true;
}
void Game::go(View v) {
    if (next_.on || v == view) return;
    if (view == View::Pit || v == View::Pit) next_ = {true, false, phase, v}, fading_ = true;
    else view = v, viewT_ = 0;
}
void Game::arrive() {
    if (held.kind) { Fx quiet; drop({}, quiet); }
    if (next_.phase) {
        phase = next_.p, phaseT_ = 0;
        view = phase == Phase::Home ? View::Tank : View::Inspect;
        shown_ = 0, coinT_ = 0;
        for (int& c : cart_) c = 0;
        if (phase == Phase::Home) orbit_ = 0.45f, tilt_ = -0.30f, dist_ = 0.42f + 0.35f * tankSize().x, look_ = {0, 0.045f, 0};
    } else view = next_.v;
    viewT_ = 0, tool = T_HAND, toolOn_ = false, yaw_ = yawV_ = pitch_ = 0;
    if (view == View::Pack) yaw_ = PACK_YAW;
    if (view == View::Pit) {
        // life went on while nobody was looking
        Fx unheard;
        for (int i = 0; i < 90; i++) pit.fluids.clearFrame(), pit.tick(1.f / 60, {}, unheard, nullptr), owed_[PIT].insert(owed_[PIT].end(), pit.fluids.splats.begin(), pit.fluids.splats.end());
        pit.fluids.clearFrame();
        owedClear_.insert(owedClear_.end(), unheard.clearTiles.begin(), unheard.clearTiles.end());
    }
    next_ = {}, touches.clear();
    save();
}
void Game::beginShift() {
    clock = 0, tally = {}, shiftT_ = 0, bossWait_ = rng.range(70, 160), bossT_ = -1, spawnT_ = 0;
    carton = {};
    // those the lift brought back wait on the belt
    saved = Phase::Work;
}
void Game::finishShift() {
    // whoever is left on the tray was good enough, only not good enough for a box
    std::vector<int> left;
    for (auto& a : factory.actors)
        if (!a->escapee && a->place != AT_BELT) left.push_back(a->e.id);
    for (int id : left) {
        auto a = factory.take(id);
        if (!a) continue;
        a->e.mind.feel(S_NOT_CHOSEN, 1);
        if (!a->e.dead) intoPit(std::move(a), false);
    }
    for (Parcel& p : parcels) for (auto& a : p.in) tiles.drop(a->tile);
    parcels.clear();
    factory.crumbs.clear(), factory.bits.clear();
    float blood = 0;
    for (const Patch& p : factory.fluids.patches) blood += p.bloody();
    if (blood > 0.16f) tally.fineFilth = FINE_FILTH;
    int extra = std::max(0, tally.boxes - MIN_BOXES);
    if (tally.bad == 0) extraTally += extra;
    while (extraTally >= RAISE_EXTRA && wage < PAY_MAX) extraTally -= RAISE_EXTRA, wage += RAISE_STEP, tally.raise += RAISE_STEP;
    money = std::max(0, money - tally.fines());
    for (auto& a : pocket) moveIn(std::move(a));
    pocket.clear();
    go(Phase::Result);
}
void Game::sleep() {
    // what the feeder holds is shared out
    float n = float(std::max(homeCount(), 1)), white = 0, black = 0;
    if (feeder) {
        white = std::min(MEAL_ML, feederWhite / n), black = std::min(MEAL_ML - white, feederBlack / n);
        feederWhite = std::max(0.f, feederWhite - white * n), feederBlack = std::max(0.f, feederBlack - black * n);
    }
    home.night(white, black), pit.night(0, 0), factory.night(0, 0);
    // iron rusts, rubber dust settles, mould spreads
    factory.age = std::min(1.f, factory.age + (1 - factory.age) * 0.032f), pit.age = std::min(1.f, pit.age + (1 - pit.age) * 0.018f);
    if (R) {
        for (int i = 0; i < 10; i++) {
            Patch& p = factory.fluids.patches[size_t(rng.below(int(factory.fluids.patches.size())))];
            factory.fluids.stain(int(&p - factory.fluids.patches.data()), {rng.f(), rng.f()}, rng.range(0.01f, 0.05f), 6, {0, 0, 0, rng.range(0.05f, 0.16f)}, rng.range(0, 6));
        }
        for (const Splat& s : factory.fluids.splats) owed_[FACTORY].push_back(s);
        factory.fluids.clearFrame();
    }
    // the pit does away with its dead by itself
    std::vector<int> gone;
    for (auto& a : pit.actors) if (a->e.dead && a->e.deadDays > 12) gone.push_back(a->e.id);
    for (int id : gone) if (auto a = pit.take(id)) tiles.drop(a->tile);
    day++, food -= FOOD_PER_DAY, drink -= DRINK_PER_DAY;
    if (food <= 0 || drink <= 0) {
        money = std::max(0, money - HOSPITAL), food = std::max(food, 45.f), drink = std::max(drink, 45.f);
        home.night(0, 0), pit.night(0, 0), factory.night(0, 0), day++;
        go(Phase::Hospital);
    } else go(Phase::Work);
    beginShift();
}
void Game::press(int id, Fx& fx) {
    fx.play(Snd::Click, ear, 0.35f, 1), fx.haptic(0.25f);
    if (int i = id - int(B_PLUS); i >= 0 && i < ITEMS) { cart_[i]++; return; }
    if (int i = id - int(B_MINUS); i >= 0 && i < ITEMS) { cart_[i] = std::max(0, cart_[i] - 1); return; }
    static const int PRICE[ITEMS] = {NOODLE_PRICE, DRINK_PRICE, ERASER_PRICE, SLEEVE_PRICE, 0, DISPENSER_PRICE};
    switch (id) {
        case B_PAUSE: paused = true; break;
        case B_RESUME: paused = false; break;
        case B_SOUND: soundOn = !soundOn; break;
        case B_BUZZ: buzzOn = !buzzOn; break;
        case B_INSPECT: go(View::Inspect); break;
        case B_PACK: go(View::Pack); break;
        case B_BELOW: go(View::Pit); fx.play(Snd::Door, ear, 0.6f, 0.9f); break;
        case B_SCISSORS: tool = tool == T_SCISSORS ? T_HAND : T_SCISSORS; if (tool) fx.play(Snd::Blade, ear, 0.5f, 1); break;
        case B_CLOTH: tool = tool == T_CLOTH ? T_HAND : T_CLOTH, clothBlood_ = clothDirt_ = 0; fx.play(Snd::Swish, ear, 0.4f, 0.8f); break;
        case B_KNIFE: tool = tool == T_KNIFE ? T_HAND : T_KNIFE; if (tool) fx.play(Snd::Blade, ear, 0.4f, 1.3f); break;
        case B_FINISH: finishShift(); break;
        case B_NEXT:
            if (phase == Phase::Result) go(Phase::Phone);
            else if (phase == Phase::Phone) go(Phase::Home);
            else if (phase == Phase::Hospital) go(Phase::Work);
            break;
        case B_SHOP: go(Phase::Phone); break;
        case B_DESK: go(view == View::Desk ? View::Tank : View::Desk); break;
        case B_EAT: if (noodles > 0) noodles--, food = std::min(GAUGE_MAX, food + NOODLE_FOOD), fx.play(Snd::Crunch, ear, 0.4f, 0.7f); break;
        case B_SIP: if (drinks > 0) drinks--, drink = std::min(GAUGE_MAX, drink + DRINK_WATER), fx.play(Snd::Pour, ear, 0.5f, 1.1f); break;
        case B_SLEEP: sleep(); break;
        case B_BUY: {
            int sum = 0;
            for (int i = 0; i < ITEMS; i++) sum += cart_[i] * (i == I_HOUSE ? HOUSE_PRICE[std::min(house + 1, 3)] : PRICE[i]);
            if (!sum || sum > money) { fx.play(Snd::Deny, ear, 0.4f, 1); break; }
            money -= sum, coin_ = -sum, coinT_ = 2;
            noodles += cart_[I_NOODLE], drinks += cart_[I_DRINK];
            if (cart_[I_HOUSE]) house = std::min(3, house + 1), rebuildTank();
            if (cart_[I_FEEDER] && !feeder) feeder = true, rebuildTank();
            for (int i = 0; i < cart_[I_ERASER]; i++) moveIn(make(0.72f, rng.range(20, 365)));
            for (int i = 0; i < cart_[I_SLEEVE]; i++) coats.push_back(rng.below(SLEEVE_KINDS));
            for (int& c : cart_) c = 0;
            fx.play(Snd::Coin, ear, 0.8f, 1), fx.haptic(0.5f, 1);
            save();
            break;
        }
        default: break;
    }
}

// ---------------------------------------------------------------------------------------------------- the eye
void Game::ray(vec2 p, vec3& o, vec3& d) const {
    float a = aspect();
    o = cam.pos;
    d = normalize(cam.fwd + cam.right * ((p.x / a * 2 - 1) * cam.tanX) + cam.up * ((1 - p.y * 2) * cam.tanX / a));
}
bool Game::project(vec3 w, vec2& p) const {
    vec3 r = w - cam.pos;
    float z = dot(r, cam.fwd), a = aspect();
    if (z < 0.01f) return false;
    p = {(dot(r, cam.right) / (z * cam.tanX) * 0.5f + 0.5f) * a, 0.5f - dot(r, cam.up) / (z * cam.tanX / a) * 0.5f};
    return true;
}
vec3 Game::tankSize() const {
    static const vec3 SZ[4] = {{0.24f, 0.13f, 0.16f}, {0.28f, 0.13f, 0.18f}, {0.36f, 0.14f, 0.22f}, {0.46f, 0.15f, 0.28f}};
    return SZ[std::min(std::max(house, 0), 3)];
}
void Game::directCamera(float dt) {
    int looking = 0;
    for (const Touch& t : touches) looking += t.role == Touch::Look;
    const float T = phaseT_ + shiftT_;
    vec3 sway{0.0007f * noise1(T * 0.45f, 1), 0.0009f * std::sin(T * 1.55f) + 0.0006f * noise1(T * 0.6f, 2), 0};
    float roll = 0.0015f * noise1(T * 0.5f, 5), jig = shake_ * 0.010f;
    shake_ = approach(shake_, 0, 6, dt);
    float yaw = 0, pitch = 0, tanX = std::tan(27 * DEG), aim = 0.47f, open = 0;
    if (view == View::Tank || view == View::Desk) {
        if (!looking) orbit_ += orbitV_ * dt, orbitV_ = approach(orbitV_, 0, 3.2f, dt);
        vec3 at = view == View::Desk ? vec3{0.06f, DESK_Y + 0.02f, 0.245f} : vec3{0, tankSize().y * 0.33f, 0};
        look_ = approach(look_, at, 5, dt);
        vec3 back{std::sin(orbit_) * std::cos(tilt_), -std::sin(tilt_), std::cos(orbit_) * std::cos(tilt_)};
        vec3 want = look_ + back * dist_;
        // the room has a floor and walls
        want = {clampf(want.x, -1.5f, 1.5f), clampf(want.y, -0.70f, 1.1f), clampf(want.z, -0.60f, 1.6f)};
        pos_ = approach(pos_, want, viewT_ < 0.05f ? 1000 : 14, dt);
        vec3 f = normalize(look_ - pos_);
        yaw = std::atan2(f.x, -f.z), pitch = std::asin(clampf(f.y, -0.999f, 0.999f));
        tanX = std::tan(26 * DEG), aim = length(look_ - pos_), open = 0.05f;
    } else {
        bool pitView = view == View::Pit;
        if (!pitView) {
            if (!looking) {
                float to = view == View::Pack ? PACK_YAW : 0;
                yawV_ += ((to - yaw_) * 46 - yawV_ * 13) * dt, yaw_ += yawV_ * dt, pitch_ = approach(pitch_, 0, 6, dt);
            }
            pitch = lerp(-12.0f, -13.4f, sat(yaw_ / PACK_YAW)) * DEG + pitch_;
            pos_ = {0, 0.2f, 0.47f};
        } else {
            // whoever carries something toward the edge sees more of what stands there
            if (held.kind && finger(held.finger)) {
                float x = finger(held.finger)->p.x / aspect(), to = x < 0.22f ? -0.105f : x > 0.78f ? 0.105f : yaw_;
                yaw_ = approach(yaw_, to, 4, dt);
            }
            pos_ = {0, 0.34f, 0.46f}, pitch = -23 * DEG + pitch_, tanX = std::tan(33 * DEG), aim = 0.72f;
        }
        yaw = yaw_;
    }
    if (held.kind) {
        aim = lerp(aim, std::max(0.12f, dot(held.at - cam.pos, cam.fwd)), 0.9f), open = held.close > 0.5f ? 0.10f : 0.13f;
        tanX *= 1 - 0.05f * held.close;
    }
    tan_ = approach(tan_, tanX, 6, dt), focus_ = approach(focus_, aim, 9, dt), aperture_ = approach(aperture_, open, 5, dt);
    cam.pos = pos_ + sway + vec3{noise1(T * 31, 8), noise1(T * 29, 9), 0} * (jig * 0.3f);
    cam.look(yaw + jig * noise1(T * 27, 10), pitch + jig * noise1(T * 25, 11), roll);
    cam.tanX = tan_;
    ear = cam.pos, earRight = cam.right;
}

// ------------------------------------------------------------------------------------------------------ fingers
Touch* Game::finger(int id) {
    for (Touch& t : touches) if (t.id == id) return &t;
    return nullptr;
}
void Game::touch(int id, int ph_, float x, float y) {
    vec2 p{x / ph, y / ph};
    Touch* t = finger(id);
    if (ph_ == 0) {
        if (t) t->id = -100 - t->id, t->up = t->lost = true;
        Touch n;
        n.id = id, n.p = n.p0 = n.last = p;
        touches.push_back(n);
    } else if (t && !t->up) {
        t->p = p;
        if (ph_ >= 2) t->up = true, t->lost = ph_ == 3;
    }
}
int Game::buttonAt(vec2 p) const {
    int best = 0;
    float bd = 1e9f;
    for (const Region& r : regions_) {
        vec2 c{p.x * 1080 - r.x - r.w / 2, p.y * 1080 - r.y - r.h / 2};
        const float m = 14;
        if (std::fabs(c.x) < r.w / 2 + m && std::fabs(c.y) < r.h / 2 + m && dot(c, c) < bd) bd = dot(c, c), best = r.id;
    }
    return best;
}
vec2 Game::buttonPos(int id) const {
    for (const Region& r : regions_) if (r.id == id) return {(r.x + r.w / 2) / 1080, (r.y + r.h / 2) / 1080};
    return {-1, -1};
}
void Game::touchDown(Touch& t, Fx& fx) {
    idle_ = 0;
    if (int b = buttonAt(t.p)) { t.role = Touch::Button, t.button = b; return; }
    if (phase == Phase::Result && phaseT_ > 0.5f && settled()) { t.role = Touch::Button, t.button = B_NEXT; return; }
    if (paused || !settled() || (phase != Phase::Work && phase != Phase::Home)) return;
    if (held.kind) {
        if (held.second < 0 && held.finger >= 0 && held.kind == 1) t.role = Touch::Second, secondHand(t, fx);
        return;
    }
    if (tool != T_HAND) { t.role = Touch::Tool, toolOn_ = true, wipePatch_ = -1, cutId_ = 0; useTool(t, 0, fx); return; }
    vec3 o, d;
    ray(t.p, o, d);
    Stage::Pick k = stage().pick(o, d, 0.0045f);
    int which = -1, spot = partAt(o, d, k.kind ? k.t : 1e9f, which);
    if (spot) { t.role = Touch::Part, t.part = spot, t.target = which, t.hit = o + d; return; }
    if (k.kind) {
        t.role = Touch::Grab, t.kind = k.kind, t.target = k.id, t.hit = k.p;
        if (k.kind == 1) if (Actor* a = stage().find(k.id)) stage().feel(*a, S_TOUCH, 0.7f, -1, k.p);
        return;
    }
    t.role = Touch::Look;
}
void Game::touchMove(Touch& t, vec2 d, float dt, Fx& fx) {
    switch (t.role) {
        case Touch::Button:
            // some icons hand something out when pulled
            if (length(t.p - t.p0) > 0.045f && !held.kind && phase == Phase::Home && !paused) {
                int kind = t.button == B_JAR_WHITE ? 5 : t.button == B_JAR_BLACK ? 6 : t.button == B_EAT ? 7 : t.button == B_SIP ? 8 : t.button == B_COATS ? 9 : 0;
                if (kind) takeOut(t, kind, fx);
            }
            break;
        case Touch::Grab:
            if (!t.lifted && !held.kind && (length(t.p - t.p0) > 0.012f || t.t > 0.22f)) grab(t, fx);
            break;
        case Touch::Look: {
            int n = 0;
            const Touch* o = nullptr;
            for (const Touch& k : touches) if (k.role == Touch::Look) { n++; if (k.id != t.id) o = &k; }
            float k = 2 * cam.tanX / aspect();
            if (view == View::Tank || view == View::Desk) {
                if (n >= 2 && o) {
                    float g0 = length(t.last - o->last), g1 = length(t.p - o->last);
                    if (g0 > 0.02f) dist_ = clampf(dist_ * std::pow(g0 / std::max(g1, 0.02f), 1.0f), 0.14f, 1.15f);
                } else {
                    orbit_ -= d.x * 2.3f, tilt_ = clampf(tilt_ - d.y * 1.9f, -1.45f, 1.05f);
                    if (dt > 0) orbitV_ = lerp(orbitV_, -d.x * 2.3f / dt, 0.3f);
                }
            } else if (view == View::Pit) {
                yaw_ = clampf(yaw_ - d.x * k, -0.105f, 0.105f), pitch_ = clampf(pitch_ + d.y * k, -0.040f, 0.040f);
            } else {
                yaw_ = clampf(yaw_ - d.x * k * 1.5f, -0.12f, PACK_YAW + 0.10f), pitch_ = clampf(pitch_ + d.y * k, -0.05f, 0.05f);
                yawV_ = clampf(-t.v.x * k * 1.5f, -4, 4);
                View v = yaw_ + 0.12f * yawV_ > PACK_YAW * (view == View::Pack ? 0.62f : 0.38f) ? View::Pack : View::Inspect;
                if (v != view) view = v, viewT_ = 0;
            }
            break;
        }
        case Touch::Tool: useTool(t, dt, fx); break;
        case Touch::Part: partMove(t, d, dt, fx); break;
        default: break;
    }
}
void Game::touchUp(Touch& t, Fx& fx) {
    switch (t.role) {
        case Touch::Button: if (!t.lifted && !t.lost && (buttonAt(t.p) == t.button || (t.button == B_NEXT && phase == Phase::Result))) press(t.button, fx); break;
        case Touch::Grab: if (!t.lifted && !t.lost) poke(t, fx); break;
        case Touch::Second: if (held.second == t.id) held.second = -1, held.mode = Held::None, held.force = 0; break;
        case Touch::Tool: endTool(t, fx), toolOn_ = false; break;
        case Touch::Part: ramPull_ = false; break;
        default: break;
    }
    if (held.kind && held.finger == t.id) {
        if (t.lost) drop({}, fx);
        else release(t.v, fx);
    }
}
// Where the inspector's hand is, for those who fear it.
void Game::findHand(float dt) {
    const Touch* t = nullptr;
    for (const Touch& k : touches) if (k.role != Touch::Button && k.role != Touch::Idle) { t = &k; break; }
    Hand h;
    h.tool = tool == T_SCISSORS ? 1 : tool == T_CLOTH ? 2 : tool == T_KNIFE ? 3 : 0;
    if (held.kind) h.there = true, h.p = held.at, h.holding = held.kind == 1 ? held.id : 0;
    else if (t) {
        vec3 o, d;
        ray(t->p, o, d);
        float reach = t->role == Touch::Tool ? length(toolAt_ - o) : t->role == Touch::Grab ? length(t->hit - o) : 0;
        if (reach <= 0) {
            Stage::Pick k = stage().pick(o, d, 0.03f);
            reach = k.kind ? k.t : d.y < -0.05f ? std::min((0.04f - o.y) / d.y, 0.9f) : 0.45f;
            // a finger only looking around keeps its distance
            reach *= t->role == Touch::Look ? 0.72f : 1;
        }
        h.there = true, h.p = o + d * reach;
    }
    if (h.there) h.v = hand_.there && dt > 0 ? lerp(hand_.v, (h.p - hand_.p) / dt, 0.35f) : normalize(h.p - cam.pos) * 0.4f;
    hand_ = h;
}

// ------------------------------------------------------------------------------------------------- one frame
std::string Game::inside() const {
    char b[256];
    snprintf(b, sizeof b, "ram %.2f pull %d under %d crushed %d | lift %d state %d t %.2f h %.2f | table %d | held %d zone %d | roles", double(ram_), ramPull_, inPress_, crushed_, inLift_, liftState_, double(liftT_), double(lift_), onTable_, held.kind, held.zone);
    std::string s = b;
    for (const Touch& t : touches) s += " " + std::to_string(int(t.role)) + ":" + std::to_string(t.part);
    return s;
}
void Game::frame(float dt, SceneView& v, Fx& fx, const std::function<float(int)>& level) {
    dt = clampf(dt, 0.0005f, 1.f / 28);
    level_ = level;
    phaseT_ += dt, viewT_ += dt, idle_ += dt;
    for (Stage* s : {&factory, &pit, &home}) s->fluids.clearFrame();
    // ---- blinks between places
    if (fading_) {
        fade_ = std::min(1.f, fade_ + dt * 4.2f);
        if (fade_ >= 1) fading_ = false, arrive();
    } else fade_ = std::max(0.f, fade_ - dt * 2.4f);
    // ---- fingers
    for (size_t i = 0; i < touches.size(); i++) {
        Touch& t = touches[i];
        if (t.fresh) t.fresh = false, touchDown(t, fx);
        vec2 d = t.p - t.last;
        t.v = t.v + (d * (1 / dt) - t.v) * (1 - std::exp(-24 * dt));
        t.travel += length(d), t.t += dt;
        touchMove(t, d, dt, fx);
        t.last = t.p;
        if (t.up) touchUp(t, fx);
        if (touches.empty()) break;
    }
    for (const Touch& t : touches)
        if (paused && t.role == Touch::Button && t.button == B_RESTART && t.t > RESTART_HOLD) {
            newGame(), paused = false, go(Phase::Work), fx.play(Snd::Stamp, ear, 0.7f, 0.8f), fx.haptic(0.8f, 2);
            break;
        }
    std::erase_if(touches, [](const Touch& t) { return t.up; });
    findHand(dt);
    directCamera(dt);
    for (Stage* s : {&factory, &pit, &home}) s->eye = cam.pos;
    if (!paused) {
        switch (phase) {
            case Phase::Work: shift(dt, fx); break;
            case Phase::Home: living(dt, fx); break;
            default: break;
        }
    }
    compose(v, dt, fx);
    mix(dt);
}

void Game::compose(SceneView& v, float dt, Fx& fx) {
    v.cam = cam, v.time = phaseT_ + shiftT_, v.dt = dt, v.fear = dread_, v.focus = focus_, v.aperture = aperture_;
    v.erasers.clear(), v.arms.clear(), v.extraBoxes.clear(), v.props.clear(), v.splats.clear(), v.strands.clear(), v.clearTiles.clear(), v.tileFlow.clear(), v.ui.clear();
    v.filmDt = paused ? 0 : dt, v.filmOnly = false, v.exposure = 1, v.dryRate = 1;
    Stage& s = stage();
    v.scene = s.site, v.age = s.age;
    v.gain = {1, 1, 1}, v.haze = {0, 0, 0, 0}, v.vignette = 0.55f, v.grain = 0.035f, v.bloom = 0.06f;
    for (int i = 0; i < 3; i++)
        if (i != s.site) {
            const Stage& o = i == FACTORY ? factory : i == PIT ? pit : home;
            if (owed_[i].size() < 3000) owed_[i].insert(owed_[i].end(), o.fluids.splats.begin(), o.fluids.splats.end());
        }
    v.clearTiles = owedClear_;
    owedClear_.clear();
    v.clearTiles.insert(v.clearTiles.end(), fx.clearTiles.begin(), fx.clearTiles.end());
    // a limited number of old stains per frame
    std::vector<Splat>& owe = owed_[s.site];
    size_t n = std::min<size_t>(owe.size(), 400);
    v.splats.insert(v.splats.end(), owe.begin(), owe.begin() + long(n));
    owe.erase(owe.begin(), owe.begin() + long(n));
    s.draw(v);
    v.sceneFlow = false;
    for (const Patch& p : s.fluids.patches) for (auto& row : p.wet) for (float w : row) v.sceneFlow |= w > 0.01f;
    v.sceneFlow |= !v.splats.empty();
    if (s.site == FACTORY) {
        // tired tubes
        v.gain = {flicker_, 0.35f + 0.65f * flicker_, 1};
        if (bossT_ > 0) { float k = smooth(0, 1.2f, bossT_) * smooth(0, 1.5f, 14 - bossT_); v.gain = v.gain * (1 - 0.32f * k); }
        drawFactory(v);
    } else if (s.site == PIT) {
        v.exposure = 1.32f;
        float swing = 1 + 0.05f * noise1(v.time * 0.9f, 4) - 0.30f * smooth(0.55f, 0.8f, noise1(v.time * 2.3f, 6));
        v.gain = {swing, 0.5f + 0.5f * swing, 1};
        v.haze = {0.010f, 0.009f, 0.007f, 0.32f}, v.vignette = 0.72f;
        drawPit(v);
    } else {
        v.vignette = 0.45f;
        drawHome(v);
    }
    drawSwarm(v, s);
    drawTools(v);
    // the inspector's lamp follows what is being looked at
    glow_ = approach(glow_, held.kind == 1 ? 1.f : 0.f, 7, dt);
    vec3 lp = cam.pos - cam.right * 0.11f + cam.up * 0.13f + cam.fwd * 0.04f;
    v.lamp = {lp.x, lp.y, lp.z, glow_ > 0.01f ? glow_ * (s.site == PIT ? 0.030f : 0.055f) : 0};
    // the shadow of the hand
    v.handBox = -1;
    if (hand_.there) {
        BoxGpu b;
        vec3 back = normalize(cam.pos - hand_.p + vec3{0, 0.10f, 0.04f});
        b.ay = back, b.ax = normalize(cross(back, {0, 0, 1})), b.az = cross(b.ax, b.ay);
        b.hx = 0.013f, b.hy = 0.05f, b.hz = 0.011f, b.c = hand_.p + back * (0.066f + (held.kind ? 0.02f : 0.f)), b.pad = 0.05f;
        v.handBox = int(v.extraBoxes.size());
        v.extraBoxes.push_back(b);
    }
    v.focusPoint = cam.pos + cam.fwd * focus_;
    v.fade = {0, 0, 0, fade_};
    hud(v, dt);
}

audio::Scene Game::hearing() const {
    audio::Scene s;
    for (int i = 0; i < int(Loop::Count); i++) s.loops[i] = loops[i];
    s.ear = ear, s.right = earRight, s.muffle = muffle, s.gain = soundOn ? 1.f : 0.f;
    s.site = phase == Phase::Work ? (view == View::Pit ? PIT : FACTORY) : phase == Phase::Home ? HOME : 3;
    return s;
}
void Game::mix(float dt) {
    float to[int(Loop::Count)] = {};
    auto L = [&](Loop l) -> float& { return to[int(l)]; };
    bool work = phase == Phase::Work;
    if (work && view != View::Pit) L(Loop::Line) = 0.55f, L(Loop::Room) = 0.5f, L(Loop::Belt) = sat(beltRun_ * 11), L(Loop::Drone) = 0.10f + 0.25f * factory.age;
    if (work && view == View::Pit) L(Loop::Pit) = 0.8f, L(Loop::Drone) = 0.45f, L(Loop::Line) = 0.07f, L(Loop::Hydraulics) = ramPull_ ? 0.8f : ram_ < 0.98f ? 0.35f : 0, L(Loop::Lift) = liftState_ == 1 ? 0.7f : 0;
    if (phase == Phase::Home) L(Loop::Home) = 0.6f;
    if (phase == Phase::Result || phase == Phase::Phone) L(Loop::Home) = 0.35f;
    if (phase == Phase::Hospital) L(Loop::Drone) = 0.5f;
    // how frightened is whoever is in the hand, and how near is the worst?
    const Stage& s = stage();
    float fear = 0, near = 0;
    for (auto& a : s.actors) {
        if (a->e.dead) continue;
        const Mind& m = a->e.mind;
        float f = sat(0.5f * m.emo[FEAR] + 0.8f * m.emo[PANIC] + 0.5f * m.painTotal() * 0.5f);
        if (a->held) near = f;
        fear = std::max(fear, f * sat(1.2f - length(s.foot(*a) - cam.pos)));
    }
    float press = view == View::Pit && inPress_ ? sat(1.1f - ram_) : 0;
    dread_ = approach(dread_, sat(0.75f * near + 0.30f * fear * (view == View::Pit ? 1.f : 0.5f) + 0.6f * press), near > dread_ ? 3.5f : 1.2f, dt);
    L(Loop::Heart) = held.kind == 1 ? sat(0.15f + near * 1.1f) : press * 0.8f;
    L(Loop::Tension) = sat(dread_ * 1.25f - 0.28f);
    int flies = 0;
    for (const Fly& f : s.flies) flies += f.wing > 0;
    L(Loop::Flies) = sat(float(flies) * 0.13f);
    L(Loop::Rub) = held.rub > 0 ? 0.9f : wipeT_ > 0 && tool == T_CLOTH ? 0.45f : 0;
    muffle = 0;
    if (paused) for (float& x : to) x *= 0.25f;
    for (int i = 0; i < int(Loop::Count); i++) loops[i] = approach(loops[i], to[i] * (1 - fade_ * 0.8f), 5, dt);
}
