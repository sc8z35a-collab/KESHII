// Days, places, fingers and the eye.
#include "game/carry.h"
#include "core/archive.h"
#include "game/game.h"
#include "game/state.h"
#include "render/daylight.h"

using namespace mind;
using namespace rules;
constexpr uint32_t SAVE_MAGIC = 0x4b455348, SAVE_VERSION = 19;        // from 19 on every file says itself what it consists of, see carry.h

void Game::init(Renderer* r, uint64_t seed) {
    static const char* NAMES[MESHES] = {"carton", "lid", "tape", "label", "scissor_a", "scissor_b", "knife", "cloth", "ram", "cage", "fly", "wing", "bin", "sheet", "heap", "noodle", "feeder", "hopper", "jar", "camera",
                                        "camera_led", "camera_arm", "rod", "slab", "block", "ladder", "ball", "toyblock", "needle", "blade", "clasp", "catch", "lever", "knob", "drape", "pistol", "gunslide", "board", "nozzle", "hose", "eyeball", "putty", "leadgun", "lead", "bale", "mikan", "heater", "heatbar", "rope", "cup", "car_van", "car_hatch", "wheel", "blob"};
    R = r;
    for (int i = 0; i < MESHES; i++) mesh_[i] = R ? R->mesh(NAMES[i]) : -1;
    if (R) for (int i = 0; i < Stage::SKINS; i++) { const std::string n = Stage::skinName(i); Stage::skins[size_t(i)] = n.empty() ? -1 : R->mesh(n.c_str(), true); }
    if (R) uiTex_ = R->texture("ui"), shopTex_ = R->texture("shop"), goodsTex_ = R->texture("goods"), chairTex_ = R->texture("chair"), roadTex_ = R->texture("road");
    rng = Rng(seed);
    Bytes pack;
    for (int i = 0; g_readAsset && i < 9; i++) {                 // the pack comes in pieces of at most 90 MB
        std::vector<uint8_t> more;
        if (!g_readAsset(i ? ("sounds" + std::to_string(i) + ".pack").c_str() : "sounds.pack", more) || more.empty()) break;
        if (i) pack.insert(pack.end(), more.begin(), more.end()); else pack = std::move(more);
    }
    if (pack.empty() || !bank.open(std::move(pack))) logf("no sounds");
    std::vector<uint8_t> script;
    if (!g_readAsset || !g_readAsset("script.pack", script) || !bank.script(std::move(script))) logf("no words");
    if (!g_readAsset || !g_readAsset("words.dic", words)) logf("nobody knows how to read");
    for (int i = 0; g_mapAsset && i < 32; i++) {                 // the recordings lie in several files, in one package or in more
        size_t n = 0;
        const uint8_t* p = g_mapAsset(("takes" + std::to_string(i) + ".pack").c_str(), n);
        if (!p) break;
        if (!takes.add(p, n)) logf("takes%d.pack cannot be read", i);
    }
    if (const int without = bank.voiced(takes, net().second > 0)) logf("%d sentences have no recording yet; %zu recordings", without, takes.size());
    for (Stage* s : {&factory, &pit, &home}) s->tiles = &tiles, s->heads = &heads, s->nextId = &nextId, s->rng = Rng(rng.u32()), s->bank = &bank, s->takes = &takes, s->predators = true;
    earth.build();
    factory.build(FACTORY), pit.build(PIT), home.buildHome(0);
    for (size_t i = 0; i < factory.phys.statics.size(); i++)
        if (factory.phys.statics[i].id == ST_TABLE) tableStatic_ = int(i);
    // the flap over the chute: closed while the pit is full
    phys::Static lid;
    lid.c = {CHUTE.x, 0.0135f, CHUTE.z}, lid.h = {0.062f, 0.0015f, 0.058f}, lid.id = ST_WALL, lid.on = false;
    chuteLid_ = int(factory.phys.statics.size());
    factory.phys.statics.push_back(lid);
    boardStatics(factory);
    moneyShown_ = float(money);
    // whatever an exact state refers to by number: the walls, the recordings, the list of what there is
    stamp_ = state::key();
    auto more = [&](const void* p, size_t n) { for (size_t i = 0; i < n; i++) stamp_ = (stamp_ ^ static_cast<const uint8_t*>(p)[i]) * 16777619u; };
    for (Stage* s : {&factory, &pit, &home}) for (const phys::Static& k : s->phys.statics) more(&k.c, sizeof k.c), more(&k.h, sizeof k.h);
    const int n = bank.size();
    more(&n, sizeof n), more(&SAVE_VERSION, sizeof SAVE_VERSION);
    blank_.clear(), state::keep(*this, blank_);
}

// ------------------------------------------------------------------------------------------------ storage
bool Game::save() {
    together();
    for (Stage* s : {&factory, &pit, &home}) s->settle();
    arc::Writer w;
    uint32_t head[2] = {SAVE_MAGIC, SAVE_VERSION};
    w(head[0])(head[1]);
    std::vector<char> names(carry::today(), carry::today() + strlen(carry::today()));
    w(names);
    saved = phase;
    // whatever is in the hand goes back where it came from
    io(w);
    const bool ok = writeFileAtomic(g_dataDir + "/save.bin", w.out.data(), w.out.size());
    keepNow(true);
    return ok;
}
void Game::keepNow(bool all) {
    together();
    serial_++, autoT_ = 0;
    const uint32_t head[4] = {SAVE_MAGIC, SAVE_VERSION, stamp_, serial_};
    Bytes b = state::buffer();
    state::keep(*this, b);
    state::later(g_dataDir + "/now.bin", std::move(b), [head = std::array<uint32_t, 4>{head[0], head[1], head[2], head[3]}](const Bytes& b) {
        Bytes z = state::squeeze(b), o(16 + z.size());
        memcpy(o.data(), head.data(), 16), memcpy(o.data() + 16, z.data(), z.size());
        return o;
    });
    if (all) storeFilms(), state::wait();
}
void Game::storeFilms() {
    if (!R) return;
    Bytes o(4);
    memcpy(o.data(), &serial_, 4);
    for (int i = 0; i < 4; i++) {
        const Bytes b = i < 3 ? R->saveFilm(i) : R->saveSkins(), z = state::squeeze(b);
        const uint32_t n = uint32_t(z.size());
        o.insert(o.end(), reinterpret_cast<const uint8_t*>(&n), reinterpret_cast<const uint8_t*>(&n) + 4), o.insert(o.end(), z.begin(), z.end());
    }
    writeFileAtomic(g_dataDir + "/films.bin", o.data(), o.size());
}
// The stains come back as they were; the skins too, if they are from the same moment, and else they are painted again from what is
// known about each of them.
void Game::putFilms(uint32_t stamp) {
    if (!R) return;
    Bytes f;
    uint32_t from = 0;
    bool skins = false;
    if (R && readFile(g_dataDir + "/films.bin", f) && f.size() > 4) {
        memcpy(&from, f.data(), 4);
        for (size_t at = 4, i = 0; i < 4 && at + 4 <= f.size(); i++) {
            uint32_t n;
            Bytes b;
            memcpy(&n, f.data() + at, 4), at += 4;
            if (n > f.size() - at) break;
            if (!state::swell(f.data() + at, n, b)) break;
            at += n;
            if (i < 3) { if (!b.empty()) R->restoreFilm(int(i), b); } else if (stamp && from == stamp) R->restoreSkins(b), skins = true;
        }
    }
    if (skins) return;
    for (Stage* s : {&factory, &pit, &home}) {
        Fx fx;
        for (auto& a : s->actors) s->repaint(*a, fx);
        owedClear_.insert(owedClear_.end(), fx.clearTiles.begin(), fx.clearTiles.end());
        owe(*s);
    }
}
// What he holds stays in his hand when the finger is gone: the next one that comes down takes it over.
void Game::park() {
    held.second = -1, held.mode = Held::None;
    std::erase_if(touches, [&](const Touch& t) { return !held.kind || t.id != held.finger || t.up; });
    for (Touch& t : touches) t.id = held.finger = PARKED, t.v = {};
    if (held.kind && touches.empty()) { Fx quiet; drop({}, quiet); }
}
bool Game::resume() {
    together();
    Bytes f, b;
    uint32_t head[4];
    if (!readFile(g_dataDir + "/now.bin", f) || f.size() < 24) return false;
    memcpy(head, f.data(), 16);
    if (head[0] != SAVE_MAGIC || head[1] != SAVE_VERSION || head[2] != stamp_ || !state::swell(f.data() + 16, f.size() - 16, b)) return false;
    if (!state::back(*this, b.data(), b.size())) { logf("the exact state cannot be read"), state::back(*this, blank_.data(), blank_.size()); return false; }
    serial_ = head[3], resound_ = true, autoT_ = 0;
    putFilms(serial_);
    park();
    return true;
}
// A save from before: bodies and minds were built differently then, but what he owns can still be read, and is his.
bool Game::salvage(arc::Reader& r, int version) {
    Game* g = this;
    carry::People folk;
    const bool known = version == 16 && carry::people(carry::Names(carry::v16()), r.p, size_t(r.end - r.p), folk);        // 0.5: all of them can be read
    int m = 0, d = 1, w = 0, e = 0, h = 0, n[10] = {}, pel = 0;
    float f = 0, dr = 0, fw = 0, fb = 0, jw = 0, jb = 0, bl = 0.7f;
    bool fe = false, po = false, he = false, dp = false, ca = false, an = false;
    std::vector<int> co;
    r(m)(d)(w)(e)(f)(dr)(h)(fe)(fw)(fb)(jw)(jb)(n[0])(n[1])(n[2])(n[3])(n[4])(n[5])(n[6])(n[7])(n[8])(n[9])(po)(he)(pel)(dp)(ca)(an)(bl)(co);
    if (!r.ok || d < 1 || d > 100000 || h < 0 || h > 3 || m < -1000000 || co.size() > 100000) { logf("old save cannot be read"); return false; }
    g->newGame();
    money = m, day = d, wage = std::clamp(w, PAY_START, PAY_MAX), extraTally = e, food = clampf(f, 0, GAUGE_MAX), drink = clampf(dr, 0, GAUGE_MAX), house = h, feeder = fe, feederWhite = fw, feederBlack = fb, jarWhite = jw, jarBlack = jb;
    noodles = n[0], drinks = n[1], needles = n[2], blades = n[3], putties = n[4], leads = n[5], bales = n[6], mikans = n[7], cupsN = n[8], cupsD = n[9];
    pod = po, heater = he, pellets = pel, drape = dp, camera = ca, annex = an, blend = clampf(bl, 0, 1), coats = co;
    for (int& c : coats) c = std::clamp(c, 0, SLEEVE_KINDS - 1);
    rebuildTank(), toys(house), career.days = d - 1, career.off = day % REST_EVERY == 0;
    if (known) settle(folk);
    else for (int i = 0; i < std::min(4, roomFor()); i++) moveIn(make(why.range(0.55f, 0.9f), why.range(60, 500)));      // somebody has to live there
    moneyShown_ = float(money), saved = career.off ? Phase::Home : Phase::Work;
    logf("taken over from version %d: day %d, %d yen, %zu at home, %zu in the pit", version, day, money, home.actors.size(), pit.actors.size());
    return true;
}
// Everybody who lived in 0.5 moves over: the same body with its wounds, the same character, all it remembers, whom it likes and whom it fears.
void Game::settle(carry::People& f) {
    nextId = std::max(nextId, f.nextId);
    auto whole = [&](std::unique_ptr<Actor>& a) {
        if (!a || a->e.id <= 0) return false;          // the dead too: they are mourned
        // what 0.5 did not know of yet grows out of the same seed
        Eraser born;
        born.birth(a->e.id, a->e.seed, a->e.sleeve.pattern, 0.6f);
        a->e.organs = born.organs, a->e.look = born.look, a->e.mind.why = born.mind.why;
        a->body = a->tile = -1, a->voiced.clear();
        return true;
    };
    auto keep = [&](std::vector<std::unique_ptr<Actor>>& v) { std::erase_if(v, [&](auto& a) { return !whole(a); }); };
    keep(f.home), keep(f.pocket), keep(f.pit), keep(f.returning), keep(f.lodgers);
    for (auto* v : {&f.home, &f.pocket})
        for (auto& a : *v) {
            const int joined = a->e.joined;
            const float turf = a->step;
            moveIn(std::move(a));
            home.actors.back()->e.joined = joined, home.actors.back()->step = uint8_t(turf);
        }
    if (!f.pit.empty()) {
        pit.actors.clear();
        for (size_t i = pit.phys.bodies.size(); i-- > 0;) if (pit.phys.bodies[i].user > 0) pit.phys.remove(int(i));
        for (auto& a : f.pit) a->place = AT_PIT, pit.spawn(std::move(a), {why.range(-0.30f, 0.34f), 0.004f, why.range(-0.50f, -0.08f)}, why.range(-0.8f, 0.8f));
    }
    for (auto& a : f.returning) returning.push_back(std::move(a));
    for (auto& a : f.lodgers) lodgers.push_back(std::move(a));
    for (size_t i = 0; i < f.away.size(); i++) if (whole(f.away[i])) { Abroad b; b.a = std::move(f.away[i]), b.left = f.awayLeft[i], b.back = f.awayBack[i], b.joy = f.awayJoy[i], abroad.push_back(std::move(b)); }
    // what they hold in their hands or have about them; the rest of his things lies where there is room
    home.things.clear();
    for (size_t i = home.phys.bodies.size(); i-- > 0;) if (std::any_of(f.things.begin(), f.things.end(), [&](const Thing& t) { return t.id == home.phys.bodies[i].user; })) home.phys.remove(int(i));
    for (Thing& t : f.things) {
        t.body = -1, t.held = false, t.away = 0;
        if (t.holder >= 0 && !home.find(t.holder)) t.holder = -1;
        if (t.owner >= 0 && !home.find(t.owner)) t.owner = -1;
        t.restP = freeSpot(-1) + vec3{0, 0.012f, 0}, t.restQ = {}, home.things.push_back(t);
    }
    for (Loose& l : f.loose) l.body = -1, l.restP = freeSpot(-1) + vec3{0, 0.004f, 0}, l.restQ = {}, home.loose.push_back(l);
    // nobody may have a number twice, and nobody may be told of one that is gone
    for (Stage* s : {&home, &pit}) for (auto& a : s->actors) { nextId = std::max(nextId, a->e.id + 1); if (a->item >= 0 && std::none_of(s->things.begin(), s->things.end(), [&](const Thing& t) { return t.id == a->item; })) a->item = -1; }
    for (const Thing& t : home.things) nextId = std::max(nextId, t.id + 1);
    for (const Loose& l : home.loose) nextId = std::max(nextId, l.id + 1);
    for (Stage* s : {&home, &pit}) s->settle(), s->restore();
}
bool Game::load() {
    together();
    Bytes b;
    if (!readFile(g_dataDir + "/save.bin", b)) return false;
    arc::Reader r(b);
    uint32_t head[2] = {};
    r(head[0])(head[1]);
    if (head[0] != SAVE_MAGIC) return false;
    if (head[1] < 11 || head[1] > 1000000) return false;
    if (head[1] < 19) return salvage(r, int(head[1]));
    std::vector<char> names;
    r(names);
    if (!r.ok) { logf("save data damaged, starting over"); return false; }
    if (const std::string_view theirs(names.data(), names.size()); theirs == carry::today()) io(r);
    else {                         // another version wrote it: everything that has a name still is taken over
        logf("a save of version %u is read by its names", head[1]);
        if (!carry::all(carry::Names(theirs), r.p, size_t(r.end - r.p), *this)) { newGame(); return false; }
    }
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
            k.held = true, k.grip = {}, k.target = f + rotate(k.targetQ, a->e.centre() * 0.001f), k.holdForce = 0.9f, k.holdTorque = 0.012f, k.mask = 0, k.through = false, k.p = k.p0 = k.target, k.q = k.q0 = k.targetQ;
        }
    putFilms(0);
    moneyShown_ = float(money);
    started = true;
    return true;
}
void Game::suspend() {
    together();
    park();
    if (phase == Phase::Work || phase == Phase::Home) paused = true;
    if (started) save();
}
bool Game::back() {
    together();
    if (phase == Phase::Work || phase == Phase::Home) { paused = !paused; return true; }
    return false;
}

std::unique_ptr<Actor> Game::make(float quality, float ageDays) {
    auto a = std::make_unique<Actor>();
    a->e.birth(nextId++, uint64_t(rng.u32()) << 20 ^ rng.u32(), why.turn(SLEEVE_KINDS), quality);
    a->e.mind.contrary = a->e.mind.contrary || why.due(CONTRARY);
    for (float d = 0; d < ageDays; d += 1) a->e.night(AT_HOME, 0.1f, 0, 0, 0);
    if (ageDays > 0) a->e.restore();
    a->e.months = 0, a->e.health = {};
    if (why.due(0.06f)) { const int g = why.turn(5); a->e.health.load[size_t(g)] = why.range(0.03f, 0.35f); }       // brings something with it
    for (int g = 0; g < 5; g++) if (why.due(0.15f)) a->e.health.guard[size_t(g)] = why.range(0.4f, 0.95f);            // or has had it
    a->e.joined = day;
    return a;
}
// The pit is older than this job. Those who live there have had years to turn into what they are.
void Game::populatePit() {
    for (int i = 0; i < 9; i++) {
        auto a = make(why.range(0.15f, 0.5f), 0);
        Eraser& e = a->e;
        a->place = AT_PIT;
        e.mind.snapped = true;
        int days = int(why.range(120, 1420));
        Severed s;
        if (why.due(0.6f)) e.cut(normalize(vec3{why.range(-1, 1), -why.range(0, 1), why.range(-0.4f, 0.4f)}), why.range(12, 30), 2, s);
        if (why.due(0.3f)) e.severArm(why.turn(2), why.range(0.1f, 0.7f), s);
        for (int k = why.turn(4); k > 0; k--) e.gouge({why.range(-15, 15), why.range(5, 70), why.due(0.5f) ? 8.f : -8.f}, why.range(1.5f, 5), true);
        e.life = std::max(e.life, float(days + 30));
        for (int d = 0; d < days && !e.dead; d++) e.night(AT_PIT, 0.7f, 0, why.due(0.05f) ? 0.4f : 0, 8);
        if (why.due(0.4f)) e.sleeve.pattern = -1, e.mind.nakedDays = 200;
        if (e.sleeve.pattern >= 0) e.sleeve.torn = sat(e.sleeve.torn + why.range(0, 1) * 0.6f), e.sleeve.crumple = why.range(0, 1);
        vec3 at{why.range(-0.30f, 0.34f), 0.004f, why.range(-0.50f, -0.08f)};
        Actor& b = pit.spawn(std::move(a), at, rng.range(-0.8f, 0.8f));
        if (b.e.mind.why.due(0.6f)) {                 // most have been lying for a long time
            phys::Body& k = pit.phys.bodies[size_t(b.body)];
            k.q = axisAngle({0, 1, 0}, b.e.mind.why.range(0, 6)) * axisAngle({1, 0, 0}, -PI / 2);
            k.p.y += 0.01f;
        }
    }
    // traces of all that time
    for (int i = 0; i < 70; i++) {
        bool wall = i % 5 == 0;
        vec2 uv{sat(0.5f + 0.24f * why.normal()), wall ? why.range(0.45f, 0.95f) : sat(0.42f + 0.22f * why.normal())};
        int kind = wall ? (why.due(0.6f) ? 3 : 4) : why.due(0.4f) ? 1 : 0;
        pit.fluids.stain(wall ? 1 : 0, uv, why.range(0.005f, wall ? 0.014f : 0.022f), kind, {0, 0, why.range(0.15f, 0.7f), why.range(0, 0.4f)}, why.range(0, 6));
    }
    for (int i = 0; i < 26; i++) pit.fluids.stain(0, {why.range(0, 1), why.range(0, 1)}, why.range(0.02f, 0.06f), 6, {0, 0, 0, why.range(0.15f, 0.5f)}, why.range(0, 6));
    owe(pit);
}
// Stains made while nobody could see them are painted later, some of them with every picture.
void Game::owe(Stage& s) {
    if (owed_.size() < 6000) owed_.insert(owed_.end(), s.fluids.splats.begin(), s.fluids.splats.end());
    if (owedLays_.size() < 6000) owedLays_.insert(owedLays_.end(), s.fluids.lays.begin(), s.fluids.lays.end());
    s.fluids.clearFrame();
}
void Game::newGame() {
    together();
    if (!blank_.empty()) {                                 // as if nothing had ever been
        const bool s = soundOn, b = buzzOn;
        const Rng r = rng;
        const Reason w = why;
        state::back(*this, blank_.data(), blank_.size()), soundOn = s, buzzOn = b, rng = r, why = w;
    }
    money = START_MONEY, day = 1, wage = PAY_START, extraTally = 0, food = 70, drink = 70, house = 0, feeder = false;
    feederWhite = feederBlack = jarWhite = jarBlack = 0, noodles = drinks = 0, needles = chips = blades = putties = leads = bales = mikans = cupsN = cupsD = 0, pod = heater = heatOn = plugged = mop = false, soap = 0, plugP_ = {}, cordThere_ = false, pellets = PELLETS_START, drape = false, blend = 0.7f, coats.clear(), pocket.clear(), returning.clear(), parcels.clear(), tally = {}, carton = {};
    career = {}, abroad.clear(), shelf.clear(), camera = annex = false, glove = 0, auditIn = 24, memset(routine, 0, sizeof routine);
    auditT_ = -1, auditAt_ = blame_ = praise_ = 0;
    for (Stage* s : {&factory, &pit, &home}) s->rovers.clear(), s->beasts.clear(), s->hunters.clear(), s->communes.clear(), s->plans.clear(), s->cars.clear(), s->council = {}, s->parley = {};
    chips = 0, map_ = false;
    suspicion = 0, clock = 0, nextId = 1, held = {}, snip = {}, slides_.clear();
    lodgers.clear(), notes.clear(), trail_.clear(), outAt = -1, larder = 0, hunt = false, dark_ = {}, lodgeT_ = 40, loot_[0] = loot_[1] = 0;
    hour_ = 8.5f, due_ = false, owed_.clear(), owedLays_.clear(), stand(pose(View::Bench));
    for (Stage* s : {&factory, &pit, &home}) {
        s->actors.clear(), s->bits.clear(), s->loose.clear(), s->things.clear(), s->flies.clear(), s->crumbs.clear(), s->phys.clear(), s->fluids.clearFrame(), s->misdeeds.clear(), s->den = {}, s->spider = {}, s->slipped.clear(), s->heat_ = 0, s->outage = 0;
        for (Patch& p : s->fluids.patches) memset(p.wet, 0, sizeof p.wet), memset(p.dried, 0, sizeof p.dried), memset(p.grime, 0, sizeof p.grime);
        s->day = 1, s->podBody = s->houseBody_ = -1, s->podThere = s->podOpen = false, s->podDoorA = s->podLidA = s->podLid = 0, s->shakeP = s->shakeV = s->shakeTo = {};
    }
    podShown_ = 0;
    for (int& o : tiles.owner) o = 0;
    factory.age = 0.02f, pit.age = 0.50f, home.age = 0;
    if (R) for (int i = 0; i < 3; i++) R->resetFilm(i);
    home.cages[0] = home.cages[1] = Cage{}, sweep_ = {}, tool = T_HAND;
    rebuildTank(), toys(0);
    populatePit(), townsfolk(6);
    moneyShown_ = float(money);
    started = true;
    stock();
    beginShift();
}

void Game::begin() {
    together();
    if (resume()) { paused = paused || phase == Phase::Work || phase == Phase::Home; return; }
    const bool was = load();
    if (!was) newGame();
    const Viewpoint e = eye_;
    next_ = {true, true, was && (saved == Phase::Work || saved == Phase::Home), saved, View::Bench}, arrive();
    if (was) putHim(e);
    stood_ = true;
    fading_ = false, fade_ = 1;
}

// ------------------------------------------------------------------------------------------- days and places
void Game::go(Phase p, bool stay) {
    if (next_.on) return;
    next_ = {true, true, stay, p, View::Bench}, fading_ = true;
}
// To a place at once: a few steps are taken, everything farther away is a blink.
void Game::go(View v) {
    if (next_.on || (v == View::Watch && watch_)) return;
    if (v != View::Watch && !watch_)
        if (const Viewpoint e = pose(v); siteAt(e.p, site_) == site_ && length(e.p - eye_.p) < 2.6f) { if (int(v) <= int(View::Desk)) settle(int(v)); else aimAt(e.yaw, e.pitch, 1, 0.5f); return; }
    next_ = {true, false, false, phase, v}, fading_ = true;
}
void Game::arrive() {
    const Next to = next_;
    Fx quiet;
    if (snip.id) liftBlade(quiet);
    if (to.phase) {
        if (held.kind) drop({}, quiet);
        phase = to.p, phaseT_ = 0;
        shown_ = 0, coinT_ = 0, watch_ = ghost_ = false;
        for (int& c : cart_) c = 0;
        for (bool& p : pick_) p = false;
        shelfOpen_ = replay_ = false;
        if (phase == Phase::Home) here_ = 0;
    }
    if (!to.stay && (!to.phase || phase == Phase::Work || phase == Phase::Home)) {
        const View v = !to.phase ? to.v : phase == Phase::Home ? View::Tank : View::Bench;
        if (watch_ = v == View::Watch; !watch_) {
            eye_ = seen_ = pose(v);
            const int was = site_;
            const int to_ = siteAt(eye_.p);
            site_ = was, moveOver(to_, quiet), leap_ = held.kind != 0;
            if (int(v) <= int(View::Desk)) settle(int(v), true); else { const int q = site_; putHim(pose(v)), site_ = q; }
            safe_ = hero_.s.foot;
            if (site_ == PIT) {
                // life went on while nobody was looking
                for (int i = 0; i < (pit.unseen_ > 1 ? 0 : 90); i++) pit.tick(1.f / 60, {}, quiet, nullptr), owe(pit);
            }
        } else if (held.kind) drop({}, quiet);
    }
    owedClear_.insert(owedClear_.end(), quiet.clearTiles.begin(), quiet.clearTiles.end());
    viewT_ = 0, tool = T_HAND, toolOn_ = lean_ = aiming_ = false, yawV_ = pitchV_ = 0, walkV_ = {}, stride_ = 0;
    if (site_ == FACTORY && !returning.empty()) bringBack();
    next_ = {};
    std::erase_if(touches, [&](const Touch& t) { return to.phase || (t.role != Touch::Stick && !(held.kind && t.id == held.finger)); });
    save();
}
void Game::beginShift() {
    dark_ = {}, lodgeT_ = why.range(25, 80), lootT_ = loot_[0] + loot_[1] ? 7.f : 0.f;
    clock = 0, tally = {}, shiftT_ = 0, bossWait_ = why.range(70, 160), bossT_ = -1, spawnT_ = 0;
    carton = {};
    // those the lift brought back wait on the belt
    saved = Phase::Work;
}
void Game::finishShift() {
    if (sweep_.on) {                                       // what has been paid for is done
        while (!pit.actors.empty()) if (auto a = pit.take(pit.actors.back()->e.id)) tiles.drop(a->tile);
        for (Bit& b : pit.bits) pit.removeBody(b.body), tiles.drop(b.tile);
        for (Loose& l : pit.loose) pit.removeBody(l.body);
        pit.bits.clear(), pit.loose.clear(), sweep_ = {};
    }
    hour_ = clampf(hour(), 17.5f, 24);
    { Fx far; pullOut(far); }
    jam_ = 0;
    // whoever is left on the tray was good enough, only not good enough for a box
    std::vector<int> left;
    for (auto& a : factory.actors)
        if (!a->escapee && a->place != AT_BELT) left.push_back(a->e.id);
    for (int id : left) {
        auto a = factory.take(id);
        if (!a) continue;
        a->e.mind.feel(S_NOT_CHOSEN, 1);
        if (!a->e.dead) career.pitted++, intoPit(std::move(a), false);
    }
    for (Parcel& p : parcels) for (auto& a : p.in) shipOut(std::move(a));
    parcels.clear();
    lodge();
    factory.crumbs.clear(), factory.bits.clear();
    float blood = 0;
    for (const Patch& p : factory.fluids.patches) blood += p.bloody();
    if (blood > 0.16f) tally.fineFilth = FINE_FILTH;
    int extra = std::max(0, tally.boxes - MIN_BOXES);
    if (tally.bad == 0) extraTally += extra;
    while (extraTally >= RAISE_EXTRA && wage < PAY_MAX) {
        const int before = wage;
        extraTally -= RAISE_EXTRA, wage = std::min(PAY_MAX, wage + RAISE_STEP), tally.raise += wage - before;
    }
    charge(tally.fines());
    assess(), payRent();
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
    hunt = nightOut();
    home.night(white, black), pit.night(0, 0), factory.night(0, 0), lodgersNight();
    // iron rusts, rubber dust settles, mould spreads
    const float more[2] = {(1 - factory.age) * 0.032f, (1 - pit.age) * 0.018f};
    factory.age = std::min(1.f, factory.age + more[0]), pit.age = std::min(1.f, pit.age + more[1]);
    if (R) {
        // what can be wiped gathers the same dust as what cannot
        for (Stage* s : {&factory, &pit})
            for (size_t i = 0; i < s->fluids.patches.size(); i++) s->fluids.veil(int(i), more[s == &pit]);
        owe(pit);
        for (int i = 0; i < 10; i++) {
            Patch& p = factory.fluids.patches[size_t(why.turn(int(factory.fluids.patches.size())))];
            factory.fluids.stain(int(&p - factory.fluids.patches.data()), {why.range(0, 1), why.range(0, 1)}, why.range(0.01f, 0.05f), 6, {0, 0, 0, why.range(0.05f, 0.16f)}, why.range(0, 6));
        }
        owe(factory);
    }
    // the pit does away with its dead by itself
    std::vector<int> gone;
    for (auto& a : pit.actors) if (a->e.dead && a->e.deadDays > 12) gone.push_back(a->e.id);
    for (int id : gone) if (auto a = pit.take(id)) tiles.drop(a->tile);
    payRent();                                             // a day off is no way round it
    for (auto& a : pocket) moveIn(std::move(a));
    pocket.clear();
    day++, food -= FOOD_PER_DAY, drink -= DRINK_PER_DAY;
    dawn();
    if (food <= 0 || drink <= 0) {
        charge(HOSPITAL), food = std::max(food, 45.f), drink = std::max(drink, 45.f);
        home.night(0, 0), pit.night(0, 0), factory.night(0, 0), day++, dawn();
        go(Phase::Hospital);
    } else go(career.chair == 1 ? Phase::Chair : Phase::Home);
    beginShift();
    hour_ = 7.4f, due_ = !career.off, saved = Phase::Home;
}
void Game::press(int id, Fx& fx) {
    fx.play(Snd::Click, ear, 0.35f, 1), fx.haptic(0.25f);
    if (int i = id - int(B_PLUS); i >= 0 && i < ITEMS) { cart_[i]++; return; }
    if (int i = id - int(B_MINUS); i >= 0 && i < ITEMS) { cart_[i] = std::max(0, cart_[i] - 1); return; }
    if (int i = id - int(B_PICK); i >= 0 && i < SHELF) { pick_[i] = !pick_[i]; return; }
    switch (id) {
        case B_PAUSE: paused = true; break;
        case B_RESUME: paused = false; break;
        case B_SOUND: soundOn = !soundOn; break;
        case B_BUZZ: buzzOn = !buzzOn; break;
        case B_BELOW: go(site_ == PIT ? View::Bench : View::Pit), fx.play(Snd::Door, ear, 0.6f, 0.9f); break;
        case B_SCISSORS: tool = tool == T_SCISSORS ? T_HAND : T_SCISSORS; if (tool) fx.play(Snd::Blade, ear, 0.5f, 1); break;
        case B_CLOTH: tool = tool == T_CLOTH ? T_HAND : T_CLOTH, clothBlood_ = clothDirt_ = 0; fx.play(Snd::Swish, ear, 0.4f, 0.8f); break;
        case B_MAP: map_ = !map_, fx.play(Snd::Click, ear, 0.4f, 1.3f); break;
        case B_SPRAY: tool = tool == T_SPRAY ? T_HAND : T_SPRAY, sprayOwed_ = 0; fx.play(Snd::Swish, ear, 0.4f, 1.1f); break;
        case B_MOP: tool = tool == T_MOP ? T_HAND : T_MOP, clothBlood_ = clothDirt_ = 0; fx.play(Snd::Swish, ear, 0.5f, 0.6f); break;
        case B_KNIFE: tool = tool == T_KNIFE ? T_HAND : T_KNIFE; if (tool) fx.play(Snd::Blade, ear, 0.4f, 1.3f); break;
        case B_FINISH: finishShift(); break;
        case B_WASH: washT_ = 1.5f, fx.play(Snd::Pour, ear, 0.7f, 0.9f), fx.haptic(0.3f); break;
        case B_WATCH: go(watch_ ? view_ : View::Watch), view_ = site_ == PIT ? View::Pit : site_ == HOME ? View::Tank : View::Bench, fx.play(Snd::Click, ear, 0.4f, 1.4f); break;
        case B_POCKET:                                     // at home a tap lets them all out again
            if (phase != Phase::Home || pocket.empty()) break;
            for (auto& a : pocket) moveIn(std::move(a));
            pocket.clear(), fx.play(Snd::Swish, ear, 0.5f, 1.1f);
            break;
        case B_GUN: tool = tool == T_PISTOL ? T_HAND : T_PISTOL, trigger_ = false; fx.play(tool ? Snd::Click : Snd::Swish, ear, 0.6f, tool ? 0.7f : 0.9f); break;
        case B_DOOR:                                       // held: shut it and push the lever home; tapped: open it
            if (latching_) latching_ = false; else if (home.cages[here_].cloth) home.cover(false, fx, here_); else home.openDoor(true, fx, here_);
            break;
        case B_WINDOW: autoRoof_ = 0; if (home.cages[here_].cloth) home.cover(false, fx, here_); else home.openWindow(!home.cages[here_].window, fx, here_); break;
        case B_COVER:
            if (!home.cages[here_].cloth) home.openWindow(false, fx, here_), home.openDoor(false, fx, here_);
            home.cover(!home.cages[here_].cloth, fx, here_);
            break;
        case B_MIX_MORE: blend = std::min(1.f, blend + 0.1f), fx.play(Snd::Click, ear, 0.3f, 1.2f); break;
        case B_MIX_LESS: blend = std::max(0.f, blend - 0.1f), fx.play(Snd::Click, ear, 0.3f, 0.9f); break;
        case B_NEXT:
            if (phase == Phase::Result) go(day == LAST_DAY ? Phase::Sum : Phase::Phone), fx.play(Snd::Phone, ear, 0.18f, 1.2f);
            else if (phase == Phase::Sum) go(Phase::Phone);
            else if (phase == Phase::Phone && (shelfOpen_ || replay_)) shelfOpen_ = replay_ = false;
            else if (phase == Phase::Phone) go(Phase::Home, atHome());
            else if (phase == Phase::Hospital) go(career.chair == 1 ? Phase::Chair : Phase::Home);
            else if (phase == Phase::Chair) career.chair = 2, go(Phase::Home);
            else if (phase == Phase::Leave) newGame(), go(Phase::Work);
            break;
        case B_WALK: if (phase == Phase::Phone) go(Phase::Home, true); break;                          // on foot, from where he stands
        case B_SHELF: shelfOpen_ = !shelfOpen_, fx.play(Snd::Swish, ear, 0.3f, 1.3f); break;
        case B_WORK: if (hunt) treadOn(fx); career.extra = career.off, career.off = hunt = due_ = false, beginShift(), go(Phase::Work); break;      // on a free day: more pay
        case B_REPLAY: replay_ = !replay_, fx.play(Snd::Click, ear, 0.4f, 1.3f); break;
        case B_PLUG: plug(fx); break;
        case B_SHOP: go(Phase::Phone), fx.play(Snd::Phone, ear, 0.22f, 1.2f); break;
        case B_LIFE: startReel(fx); break;
        case B_SPECTATE: ghost_ = !ghost_, tool = T_HAND, shown_ = 0, fx.play(Snd::Click, ear, 0.4f, ghost_ ? 0.8f : 1.1f); break;
        case B_HOUSE: turnTo(1 - here_, fx); break;
        case B_DESK: go(length(eye_.p - pose(View::Desk).p) < 0.12f ? View::Tank : View::Desk); break;
        case B_HOME: go(View::Tank), fx.play(Snd::Step, ear, 0.5f, 1); break;
        case B_LEAP: leap(fx); break;
        case B_STOOP: if (const int w = workNear(1.3f); w >= 0) settle(w), fx.play(Snd::Swish, ear, 0.25f, 0.9f); break;
        case B_GAUGE: gauge.start(); break;
        case B_LESS: sense = std::max(0.2f, sense - (sense > 1.05f ? 0.2f : 0.1f)); break;
        case B_MORE: sense = std::min(4.f, sense + (sense >= 0.95f ? 0.2f : 0.1f)); break;
        case B_BAGS: bags_ = !bags_; break;
        case B_EAT: if (noodles > 0) noodles--, food = std::min(GAUGE_MAX, food + NOODLE_FOOD), fx.play(Snd::Crunch, ear, 0.4f, 0.7f); break;
        case B_SIP: if (drinks > 0) drinks--, drink = std::min(GAUGE_MAX, drink + DRINK_WATER), fx.play(Snd::Pour, ear, 0.5f, 1.1f); break;
        case B_SLEEP: if (!due_ && (!hunt || career.off)) sleep(); break;
        case B_BUY: {
            int sum = shelfSum();
            for (int i = 0; i < ITEMS; i++) sum += cart_[i] * priceOf(i, house);
            if (!sum || sum > money) { fx.play(Snd::Deny, ear, 0.4f, 1); break; }
            money -= sum, coin_ = -sum, coinT_ = 2;
            noodles += cart_[I_NOODLE], drinks += cart_[I_DRINK];
            needles += cart_[I_NEEDLES] * NEEDLE_PACK, blades += cart_[I_BLADE], pellets += cart_[I_PELLETS] * PELLET_PACK, drape = drape || cart_[I_COVER], camera = camera || cart_[I_CAMERA];
            putties += cart_[I_PUTTY] * PUTTY_PACK, leads += cart_[I_LEADS] * LEAD_PACK, bales += cart_[I_BALE], mikans += cart_[I_MIKAN] * MIKAN_PACK;
            if ((cart_[I_POD] && !pod) || (cart_[I_HEATER] && !heater)) pod = pod || cart_[I_POD], heater = heater || cart_[I_HEATER], rebuildTank();
            if (cart_[I_ANNEX] && !annex) annex = true, rebuildTank();
            chips += cart_[I_GPS];
            mop = mop || cart_[I_MOP], soap += float(cart_[I_SOAP]) * SOAP_ML;
            if (cart_[I_HOUSE]) house = std::min(3, house + 1), rebuildTank();
            if (cart_[I_FEEDER] && !feeder) feeder = true, rebuildTank();
            buyShelf();
            for (int i = 0; i < cart_[I_SLEEVE]; i++) coats.push_back(why.turn(SLEEVE_KINDS));
            for (int& c : cart_) c = 0;
            fx.play(Snd::Coin, ear, 0.8f, 1), fx.haptic(0.5f, 1);
            save();
            break;
        }
        default: pressStore(id, fx); break;
    }
}

vec3 Game::tankSize() const {
    return home.plan(here_).size();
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
    if (reel_.on) { t.role = Touch::Idle; if (reel_.t > 0.4f || reel_.k > 0) reel_.on = false, reel_.after = 1; return; }
    const bool free = !paused && settled() && (phase == Phase::Work || phase == Phase::Home) && !watch_;
    if (free && length(t.p - STICK) < STICK_R * 1.35f && std::none_of(touches.begin(), touches.end(), [](const Touch& k) { return k.role == Touch::Stick; })) { t.role = Touch::Stick; return; }
    if (int b = buttonAt(t.p)) {
        t.role = Touch::Button, t.button = b;
        if (b == B_DOOR) latching_ = home.cages[here_].door || !home.cages[here_].latched;
        return;
    }
    if (phase == Phase::Result && phaseT_ > 0.5f && settled()) { t.role = Touch::Button, t.button = B_NEXT; return; }
    if (!free) return;
    if (held.kind && held.finger == PARKED && t.id >= 0) {
        // the hand still holds it: this finger goes on where the other left off
        const int id = t.id;
        Touch* k = finger(PARKED);
        if (k && length(t.p - k->p) < 0.45f) {
            const vec2 p = t.p;
            t.role = Touch::Idle, t.id = -100 - id, t.up = t.lost = true;
            k->id = held.finger = id, k->last = k->p, k->p = p, k->travel = 1;
            return;
        }
        t.role = Touch::Look;
        return;
    }
    if (ghost_) {
        // only looking on. Whoever wants to touch somebody all the same is told so, and the second time he means it
        vec3 o, d;
        ray(t.p, o, d);
        const bool wants = pickAt(o, d, 0.0045f).kind != 0;
        if (!wants || ghostAsk_ <= 0) { t.role = Touch::Look; if (wants) ghostAsk_ = 3, fx.haptic(0.4f, 1), fx.play(Snd::Click, ear, 0.4f, 0.7f); return; }
        ghost_ = false, ghostAsk_ = 0;
    }
    if (held.kind) {
        // near what is held: the other hand; far away: the head turns while the hand stays
        vec2 c;
        float z = std::max(dot(held.at - cam.pos, cam.fwd), 0.05f), tall = 0.042f * aspect() / (z * 2 * cam.tanX);
        bool near = project(held.at, c) && length(t.p - c) < std::max(tall * 1.3f + 0.10f, 0.30f);
        if (held.second < 0 && held.finger >= 0 && held.kind == 18) t.role = Touch::Second, held.second = t.id, held.axis = {}, fx.haptic(0.2f);
        else if (held.second < 0 && held.finger >= 0 && held.kind == 1 && near) t.role = Touch::Second, secondHand(t, fx);
        else if (!near) t.role = Touch::Look;
        return;
    }
    // a second finger beside the first: both together turn and draw near
    for (Touch& k : touches)
        if (k.id != t.id && !k.up && k.role != Touch::Stick && (k.role == Touch::Look || k.role == Touch::Tool || k.role == Touch::Glass || (k.role == Touch::Grab && !k.lifted))) {
            if (k.role == Touch::Tool) toolOn_ = false;
            k.role = t.role = Touch::Look;
            return;
        }
    if (tool == T_SCISSORS || tool == T_KNIFE) { bladeDown(t, fx); return; }
    if (tool == T_PISTOL) { t.role = Touch::Tool, toolOn_ = trigger_ = true, triggerT_ = 0, aim_ = t.p; return; }
    if (tool == T_SPRAY) { t.role = Touch::Tool, toolOn_ = true, aim_ = t.p; return; }
    if (tool != T_HAND) { t.role = Touch::Tool, toolOn_ = true, wipePatch_ = -1; useTool(t, 0, fx); return; }
    vec3 o, d;
    ray(t.p, o, d);
    Stage::Pick k = pickAt(o, d, 0.0045f);
    int which = -1, spot = partAt(o, d, k.kind ? k.t : 1e9f, which);
    if (spot) { t.role = Touch::Part, t.part = spot, t.target = which, t.hit = o + d; return; }
    // the little room: locked, every finger is on its walls; open, those inside can be reached
    if (const float q = overPod(o, d); q > 0 && (!k.kind || (stage().inPod(k.p, 0.012f) ? stage().podShut() : k.t > q))) { t.role = Touch::Pod, t.hit = o + d * q, podShown_ = 3; return; }
    if (k.kind && hero_.at == -1 && k.t > 2.1f) k = {};    // out of his reach: he has to go there
    if (k.kind) {
        t.role = Touch::Grab, t.kind = k.kind, t.target = k.id, t.hit = k.p;
        if (hero_.at == -1) if (const int w = workNear(1.3f); w >= 0 && length(k.p + ORIGIN[site_] - pose(View(w)).p) < 1.0f) settle(w);      // he comes back to his work with that very movement
        if (k.kind == 1) if (Actor* a = stage().find(k.id)) stage().feel(*a, S_TOUCH, 0.7f, -1, k.p);
        return;
    }
    t.role = Touch::Look;
    if (!nearHouse(2.2f)) return;
    if (float q; overPlug(o, d, &q)) { t.role = Touch::Cord, t.hit = o + d * q; return; }
    if (float q; overHeater(o, d, &q)) { t.role = Touch::Heat, t.hit = o + d * q; return; }
    // the house itself: a tap knocks on the glass, held a moment it can be shaken; the other one is turned to first
    float g = -1;
    int glass = 0;
    for (int n = 0; n < 1 + int(annex); n++) {
        const vec3 h = home.plan(n).size() * 0.5f;
        if (float q = phys::rayBox(o, d, {{home.plan(n).x0, h.y, 0}, {}, h}); q > 0 && (g <= 0 || q < g)) g = q, glass = n;
    }
    if (g <= 0 || home.cages[glass].cloth) return;
    if (glass != here_) { turnTo(glass, fx); return; }
    t.role = Touch::Glass, t.part = 0, t.hit = o + d * g;
    Stage::Pick behind = home.pick(o, d, 0.0045f);
    t.target = behind.kind == 1 ? behind.id : 0;
}
void Game::touchMove(Touch& t, vec2 d, float dt, Fx& fx) {
    switch (t.role) {
        case Touch::Button:
            // some icons hand something out when pulled
            if (t.button == B_POCKET && length(t.p - t.p0) > 0.045f && !held.kind && !paused) { outOfPocket(t, fx); break; }
            if (length(t.p - t.p0) > 0.045f && !held.kind && (phase == Phase::Home || phase == Phase::Work) && !paused) {
                int kind = t.button == B_JAR_WHITE ? 5 : t.button == B_JAR_BLACK ? 6 : t.button == B_EAT ? 7 : t.button == B_SIP ? 8 : t.button == B_COATS ? 9 : t.button == B_NEEDLE ? 11 : t.button == B_GPS ? 17 : t.button == B_BLADE ? 12 : t.button == B_PUTTY ? 13 : t.button == B_LEAD ? 14 : t.button == B_BALE ? 15 : t.button == B_MIKAN ? 16 : 0;
                if (kind) takeOut(t, kind, fx);
            }
            break;
        case Touch::Grab:
            if (!t.lifted && !held.kind && (length(t.p - t.p0) > 0.012f || t.t > 0.22f)) grab(t, fx);
            break;
        case Touch::Pod: if (!t.lifted && !held.kind && (length(t.p - t.p0) > 0.014f || t.t > 0.30f)) podTake(t, fx); break;
        case Touch::Look: turnEye(t, dt); break;
        case Touch::Tool: if (tool == T_CLOTH || tool == T_MOP) useTool(t, dt, fx); else if (tool == T_PISTOL || tool == T_SPRAY) aim_ = t.p; else bladeMove(t, d, fx); break;
        case Touch::Part: partMove(t, d, dt, fx); break;
        case Touch::Glass: {
            if (!t.part) {
                if (t.travel > 0.012f) { t.role = Touch::Look; break; }
                if (t.t < 0.35f || here_) break;           // only the big one can be pushed about
                t.part = 1, t.p0 = t.p, fx.haptic(0.5f, 1), fx.play(Snd::Rattle, t.hit, 0.3f, 1);
                if (t.target) doorHint_ = 1.6f;
            }
            const float k = 2 * cam.tanX / aspect() * std::max(0.1f, dot(t.hit - cam.pos, cam.fwd));
            const vec3 side = normalize(vec3{cam.right.x, 0, cam.right.z}), away = normalize(cross(vec3{0, 1, 0}, side));
            vec3 to = (side * (t.p.x - t.p0.x) + away * (t.p0.y - t.p.y)) * k;
            const float l = length(to);
            home.shakeTo = l > 0.040f ? to * (0.040f / l) : to;
            break;
        }
        default: break;
    }
}
void Game::touchUp(Touch& t, Fx& fx) {
    switch (t.role) {
        case Touch::Button: if (!t.lifted && !t.lost && (buttonAt(t.p) == t.button || (t.button == B_NEXT && phase == Phase::Result))) press(t.button, fx); break;
        case Touch::Grab: if (!t.lifted && !t.lost) poke(t, fx); break;
        case Touch::Pod: if (!t.lifted && !t.lost) podTap(t.hit, fx); break;
        case Touch::Second: if (held.second == t.id) held.second = -1, held.mode = Held::None, held.force = 0; break;
        case Touch::Tool: toolOn_ = false; if (tool == T_SCISSORS || tool == T_KNIFE) leanIn(); break;
        case Touch::Glass:
            if (t.part || t.lost) break;
            home.tapGlass(t.hit, 0.35f, fx);
            {
                // whoever stands behind it there: how he feels about him
                vec3 o, d;
                ray(t.p, o, d);
                if (const Stage::Pick k = home.pick(o, d, 0.006f, [](vec3) { return true; }); k.kind == 1) shown_ = k.id, shownT_ = 3;
            }
            if (t.target) doorHint_ = 1.6f;
            tapEye(t.p);
            break;
        case Touch::Look:
            if (t.lost || t.t > 0.24f || t.travel > 0.022f) break;
            if (t.part == 9 && snip.id) liftBlade(fx), fx.play(Snd::Blade, ear, 0.25f, 0.8f), fx.haptic(0.15f);
            else tapEye(t.p);
            break;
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
    // a finger that only turns the head or walks is no hand: nobody has to be afraid of being looked at
    for (const Touch& k : touches) if (k.role != Touch::Button && k.role != Touch::Idle && k.role != Touch::Look && k.role != Touch::Stick) { t = &k; break; }
    Hand h;
    h.tool = tool == T_SCISSORS ? 1 : cleaning() ? 2 : tool == T_KNIFE ? 3 : 0;
    if (held.kind) h.there = true, h.p = held.at, h.holding = held.kind == 1 ? held.id : 0;
    else if (snip.id) h.there = true, h.p = bladeSpot_ + (cam.pos - bladeSpot_) * 0.06f;
    else if (t) {
        vec3 o, d;
        ray(t->p, o, d);
        float reach = t->role == Touch::Tool ? length(toolAt_ - o) : t->role == Touch::Grab ? length(t->hit - o) : 0;
        if (reach <= 0) {
            Stage::Pick k = stage().pick(o, d, 0.03f);
            reach = k.kind ? k.t : std::min(depthAt(t->p), 0.9f);
        }
        h.there = numb_ <= 0, h.p = o + d * reach;
        if (!reachable(h.p)) {                             // it stops at the glass
            const TankPlan& tp = home.planAt(h.p);
            const vec3 k = tp.size() * 0.5f;
            const float g = phys::rayBox(o, d, {{tp.x0, k.y, 0}, {}, k});
            if (g > 0) h.p = o + d * std::max(0.05f, g - 0.015f);
        }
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
void Game::frame(float dt, SceneView& v, Fx& fx, const std::function<Mouth(int)>& level) {
    together();
    dt = clampf(dt, 0.0005f, 1.f / 28);
    level_ = level;
    for (SoundReq& q : faint_) fx.sounds.push_back(std::move(q));
    faint_.clear();
    if (resound_) {                                        // they go on with what they were saying, from the syllable they had come to
        resound_ = false;
        if (bank.ready()) for (Stage* s : {&factory, &pit, &home}) if (inSight(s->site)) for (auto& a : s->actors)
            if (a->speaking > 0.05f && !a->words.empty()) fx.sounds.push_back(s->aloud(*a, std::max(a->lasting - a->speaking * a->pitch, 0.f)));
    }
    if ((autoT_ += dt) > 3 && started && !paused && state::idle()) keepNow(false);
    phaseT_ += dt, viewT_ += dt;
    if (!why.ready()) why.born((uint64_t(rng.u32()) << 32) | rng.u32());
    why.state({}, 0, float(day) * 1000 + phaseT_);
    for (Stage* s : {&factory, &pit, &home}) s->fluids.clearFrame();
    if (!paused) heads.fill(dt);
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
    for (Touch& t : touches)
        if (!paused && t.role == Touch::Button && t.button == B_LEAVE && t.t > LEAVE_HOLD && !t.lost && homeCount() == 0 && !pocket.empty()) {
            // the only end there is: out of the door, with all of them
            t.role = Touch::Idle, fx.play(Snd::Door, ear, 0.9f, 0.8f), fx.haptic(0.8f, 1), go(Phase::Leave);
            break;
        }
    for (Touch& t : touches)
        if (!paused && t.role == Touch::Button && t.button == B_SWEEP && t.t > SWEEP_HOLD && !t.lost) {
            t.role = Touch::Idle;
            if (sweep_.on || money < SWEEP_PRICE || (pit.actors.empty() && pit.bits.empty() && pit.loose.empty())) { fx.play(Snd::Deny, ear, 0.4f, 1); break; }
            money -= SWEEP_PRICE, coin_ = -SWEEP_PRICE, coinT_ = 2.6f, sweep_ = {}, sweep_.on = true;
            fx.play(Snd::Coin, ear, 0.7f, 1), fx.haptic(0.6f, 1);
        }
    std::erase_if(touches, [](const Touch& t) { return t.up; });
    for (const Touch& t : touches) if (t.role != Touch::Button && t.role != Touch::Stick) beam_ = t.p;
    findHand(dt);
    directCamera(dt, fx);
    if (!paused && !reel_.on && (phase == Phase::Work || phase == Phase::Home)) handState(dt, fx), pocketLife(dt, fx);
    shownT_ -= dt;
    if (shownT_ <= 0 && !held.kind) shown_ = 0;
    reel(dt, fx), reel_.after = std::max(0.f, reel_.after - dt * 1.1f);
    if (!paused && !reel_.on) blade(dt, fx);
    for (Stage* s : {&factory, &pit, &home}) s->eye = cam.pos + ORIGIN[stage().site] - ORIGIN[s->site], s->lens = s->eye + cam.fwd * 0.4f;
    if (!paused && !reel_.on) {                             // while its life passes, everything else stands still
        switch (phase) {
            case Phase::Work: case Phase::Home: places(dt, fx); break;
            case Phase::Leave: leaving(dt, fx); break;
            default: break;
        }
        if (phase == Phase::Work || phase == Phase::Home) range(dt, fx), sprays(dt, fx);
        stainsLeft(dt, fx);
        for (Stage* s : {&factory, &pit, &home}) career.died += s->deaths, s->deaths = 0;
    }
    compose(v, dt, fx);
    mix(dt);
    gate_.pass(fx.sounds, dt);
}

// Whether what happens at one of the three places can be seen from where he stands.
bool Game::inSight(int site) const {
    if (watch_) return site == HOME;
    if (site == site_) return true;
    const vec3 p = eye_.p;
    if (site == PIT) return site_ == FACTORY && p.y < HALL_Y + 0.9f && length(vec3{p.x - ORIGIN[PIT].x, 0, p.z - ORIGIN[PIT].z}) < 9;      // down the stairs
    if (site == FACTORY) return site_ == PIT ? p.y > HALL_Y - 1.1f : p.x > HALL_LO.x - 3 && p.x < HALL_HI.x + 3 && p.z < HALL_HI.z + 9 && p.z > HALL_LO.z && p.y < HALL_HI.y;
    return site_ == FACTORY && p.z > HALL_HI.z - 5;        // out through the gate
}
// Everything that goes on where he is and wherever he can see from there.
void Game::places(float dt, Fx& fx) {
    shiftT_ += dt, home.lights = phaseT_ + shiftT_;
    if (phase == Phase::Work) clock += dt, outage(dt, fx), slipOut();
    else {
        hour_ = std::min(hour_ + dt / HOUR, 27.f);
        // whoever walks in at the gate in the morning has begun his day
        if (due_ && site_ == FACTORY && hour_ > 5) { if (hunt) treadOn(fx); due_ = hunt = false, beginShift(), phase = Phase::Work, fx.play(Snd::Stamp, ear, 0.5f, 1.2f), fx.haptic(0.5f, 1); }
    }
    slides(dt, fx);
    carry(dt, fx);
    campaigns(dt, fx);
    meanwhile(dt);
    if (inSight(FACTORY)) hall(dt, fx);
    else if ((watch_ || factory.storm.on) && phase == Phase::Work) {             // the belt goes on while he looks after those at home
        Fx far;
        watchers(dt, far);
        owedClear_.insert(owedClear_.end(), far.clearTiles.begin(), far.clearTiles.end());
    } else if (phase == Phase::Work) rollers(dt, fx);
    if (inSight(PIT)) pitWork(dt, fx);
    else pitAwake_ = std::max(0.f, pitAwake_ - dt);
    if (inSight(HOME)) living(dt, fx);
}

// The hour, the weather and the switches.
void Game::atmosphere(SceneView& v) {
    Daylight d;
    d.hour = hour(), d.day = float((90 + day) % 365), d.gust = v.time;
    Rng w(uint64_t(day) * 7919 + 101);
    const float x = w.f(), y = w.f();
    d.cloud = x < 0.55f ? 0.05f + 0.25f * y : x < 0.80f ? 0.30f + 0.25f * y : 0.75f + 0.25f * y, d.sheet = w.below(9);
    if (home.heat_ > 0.4f) d.cloud = std::min(d.cloud, 0.12f);
    if (phase == Phase::Work && dark_.left > 0) d.cloud = std::max(d.cloud, 0.95f);
    const float out = brightness(d.hour, d.day);
    const bool dim = out * (1 - 0.6f * smooth(0.5f, 1, d.cloud)) < 0.42f, on = phase == Phase::Work;
    lampsHome_ = approach(lampsHome_, dim && phase != Phase::Work ? 1.f : watch_ && dim ? 0.5f : 0.f, 7, v.dt), lampsPlant_ = approach(lampsPlant_, on ? 1.f : dim ? 0.10f : 0.f, 5, v.dt);
    if (viewT_ < 0.05f) lampsHome_ = dim && !on ? 1.f : 0.f, lampsPlant_ = on ? 1.f : dim ? 0.10f : 0.f;
    d.home = lampsHome_, d.plant = lampsPlant_;
    shine(d, v);
    // tired tubes, a visitor before the lamps, a bulb that swings below
    world::Lit& p = v.lit[world::PLANT];
    float tubes = flicker_, bulbs = 1 + 0.05f * noise1(v.time * 0.9f, 4) - 0.30f * smooth(0.55f, 0.8f, noise1(v.time * 2.3f, 6));
    if (bossT_ > 0) tubes *= 1 - 0.32f * smooth(0, 1.2f, bossT_) * smooth(0, 1.5f, 14 - bossT_);
    if (on) tubes *= dark_.k, bulbs *= dark_.k, p.g[1] = p.g[1] * lerp(0.12f, 1.f, dark_.k);
    p.g[0] = p.g[0] * tubes, p.g[2] = p.g[2] * bulbs;
}

void Game::paint(SceneView& v, Stage& s) {
    const size_t ne = v.erasers.size(), na = v.arms.size(), nb = v.extraBoxes.size(), np = v.props.size(), ns = v.strands.size(), nf = v.puffs.size(), ng = v.glows.size();
    // everything is drawn from where he stands, but in the measure of that place
    const vec3 d = ORIGIN[s.site] - v.origin;
    const Camera was = cam;
    cam.pos = cam.pos - d;
    s.draw(v);
    if (s.site == FACTORY) drawFactory(v); else if (s.site == PIT) drawPit(v); else drawHome(v);
    if (const vec4 r = s.fluids.ring; r.w < v.ring.w) v.ring = {r.x + d.x, r.y + d.y, r.z + d.z, r.w};
    drawPod(v), drawSwarm(v, s);
    cam = was;
    if (len2(d) == 0) return;
    for (size_t i = ne; i < v.erasers.size(); i++) { EraserDraw& e = v.erasers[i]; e.g.tx += d.x, e.g.ty += d.y, e.g.tz += d.z, e.box.c += d; }
    for (size_t i = na; i < v.arms.size(); i++) v.arms[i].g.s += d, v.arms[i].g.e += d, v.arms[i].g.w += d;
    for (size_t i = nb; i < v.extraBoxes.size(); i++) v.extraBoxes[i].c += d;
    for (size_t i = np; i < v.props.size(); i++) for (int k = 0; k < 3; k++) v.props[i].m.at(k, 3) += d[k];
    for (size_t i = ns; i < v.strands.size(); i++) v.strands[i].a += d, v.strands[i].b += d;
    for (size_t i = nf; i < v.puffs.size(); i++) v.puffs[i].a += d, v.puffs[i].b += d;
    for (size_t i = ng; i < v.glows.size(); i++) v.glows[i].p += d;
}

void Game::compose(SceneView& v, float dt, Fx& fx) {
    Stage& s = stage();
    v.cam = cam, v.origin = ORIGIN[s.site], v.time = phaseT_ + shiftT_, v.dt = dt, v.fear = dread_, v.focusPoint = cam.pos + cam.fwd * focus_;
    v.erasers.clear(), v.arms.clear(), v.extraBoxes.clear(), v.props.clear(), v.splats.clear(), v.lays.clear(), v.strands.clear(), v.puffs.clear(), v.glows.clear(), v.ring.w = 9, v.clearTiles.clear(), v.tileFlow.clear(), v.parts.clear(), v.ui.clear();
    v.filmDt = paused ? 0 : dt, v.filmOnly = false, v.exposure = 1, v.dryRate = 1, v.age = factory.age, v.unstained = false, v.shove = {}, v.beside = 0;
    v.vignette = 0.30f, v.grain = 0.018f, v.bloom = 0.05f;
    atmosphere(v);
    // ---- the doors
    v.figures.clear(), home.drawFolk(v.figures, seen_.p), drawMyself(v);
    if (const size_t n = v.extraBoxes.size(); s.site == HOME || seen_.p.z > HALL_HI.z - 8) { home.shadeFolk(v.extraBoxes, seen_.p); for (size_t i = n; i < v.extraBoxes.size(); i++) v.extraBoxes[i].c -= v.origin; }
    v.parts.push_back({"door_home", [&] {
        const vec3 h{-1.78f, 0, -6.39f};
        mat4 m = trs({}, axisAngle({0, 1, 0}, -1.75f * doorA_[0]));
        const vec3 k = h - rotate(axisAngle({0, 1, 0}, -1.75f * doorA_[0]), h);
        for (int i = 0; i < 3; i++) m.at(i, 3) = k[i];
        return m;
    }()});
    v.parts.push_back({"door_plant", trs({0, 3.05f * doorA_[1], 0}, {})});
    // ---- stains and wet skins, wherever they came about
    for (Stage* o : {&factory, &pit, &home}) owe(*o);
    v.clearTiles = std::move(owedClear_), owedClear_.clear();
    v.clearTiles.insert(v.clearTiles.end(), fx.clearTiles.begin(), fx.clearTiles.end());
    const size_t n = std::min<size_t>(owed_.size(), 500), m = std::min<size_t>(owedLays_.size(), 500);
    v.splats.assign(owed_.begin(), owed_.begin() + long(n)), owed_.erase(owed_.begin(), owed_.begin() + long(n));
    v.lays.assign(owedLays_.begin(), owedLays_.begin() + long(m)), owedLays_.erase(owedLays_.begin(), owedLays_.begin() + long(m));
    // ---- everybody who can be seen
    for (int i : {int(s.site), int(FACTORY), int(PIT), int(HOME)}) if (i == s.site ? v.erasers.empty() && v.props.empty() : inSight(i)) paint(v, of(i));
    drawTools(v);
    if (watch_) v.vignette = 0.95f, v.grain = 0.15f, v.bloom = 0.02f, v.exposure = 0.8f;
    // the inspector's lamp follows what he holds
    glow_ = approach(glow_, held.kind == 1 ? 1.f : 0.f, 7, dt);
    vec3 lp = cam.pos - cam.right * 0.11f + cam.up * 0.13f + cam.fwd * 0.04f;
    v.lamp = {lp.x, lp.y, lp.z, glow_ > 0.01f ? glow_ * (s.site == PIT ? 0.022f : 0.012f) : 0};
    if (dark_.k < 0.995f && s.site != HOME && phase == Phase::Work) {
        // no current: nothing but the lamp of his phone, wherever the finger points it
        v.bloom = lerp(0.12f, v.bloom, dark_.k), v.vignette = lerp(1.05f, v.vignette, dark_.k);
        vec3 o, d;
        ray(beam_, o, d);
        lp = o + d * (clampf(depthAt(beam_), 0.12f, 0.9f) * 0.52f) + vec3{0, 0.05f, 0};
        v.lamp = {lp.x, lp.y, lp.z, (1 - dark_.k) * 0.060f};
    }
    v.handBox = -1;                                        // A-11 no. 29: there is no hand, so it casts no shadow
    v.fade = {0, 0, 0, fade_};
    if (reel_.on) { project(v); return; }
    if (reel_.after > 0 && fade_ <= 0) v.fade = {1.5f, 1.25f, 0.92f, reel_.after * reel_.after};
    hud(v, dt);
    if (vec2 at; !paused && !held.kind && phaseT_ > 0.5f && lantern(&at)) {
        const float pulse = 1 + 0.06f * std::sin(v.time * 3.1f);
        button(v, B_LIFE, Icon::Lantern, clampf(at.x + 0.13f, 0.2f, aspect() - 0.25f) * 1080, clampf(at.y - 0.13f, 0.14f, 0.8f) * 1080, 96 * pulse, true, 0.95f);
    }
}

audio::Scene Game::hearing() const {
    audio::Scene s;
    for (int i = 0; i < int(Loop::Count); i++) s.loops[i] = loops[i];
    s.ear = ear, s.right = earRight, s.muffle = muffle, s.gain = soundOn ? 1.f : 0.f;
    s.focus = stage().focus, s.zoom = 1;
    s.site = phase == Phase::Work || phase == Phase::Home ? stage().site : 3;
    if (s.site == 2 && !watch_) if (const vec3 p = eye_.p; !(p.x > -4.7f && p.x < 2.7f && p.z > -6.3f && p.z < 2.9f && p.y > -1 && p.y < 1.6f)) s.site = 4;       // out of doors nothing comes back
    for (const auto& a : stage().actors) if (a->speaking > 0) s.spots.push_back(stage().mouthOf(*a, ear));
    return s;
}
void Game::mix(float dt) {
    float to[int(Loop::Count)] = {};
    auto L = [&](Loop l) -> float& { return to[int(l)]; };
    bool work = phase == Phase::Work;
    const bool about = work || phase == Phase::Home;
    if (about && watch_) L(Loop::Home) = 0.5f, L(Loop::Line) = work ? 0.12f : 0, L(Loop::Room) = 0.15f;
    else if (about) {
        const vec3 p = eye_.p;
        const float on = work ? 1.f : 0.f, near = sq(sat(1 - length(p - GATE) / 20)), bench_ = 1 / (1 + sq(length(cam.pos) / 2.2f));
        if (site_ == FACTORY) L(Loop::Line) = 0.55f * on, L(Loop::Room) = 0.25f + 0.25f * on, L(Loop::Belt) = sat(beltRun_ * 11) * bench_, L(Loop::Drone) = 0.10f + 0.25f * factory.age;
        else if (site_ == PIT) L(Loop::Pit) = 0.8f, L(Loop::Drone) = 0.45f, L(Loop::Line) = 0.07f * on, L(Loop::Hydraulics) = ramPull_ ? 0.8f : ram_ < 0.98f ? 0.35f : 0, L(Loop::Lift) = liftState_ == 1 ? 0.7f : 0, L(Loop::Suction) = sweep_.on ? 0.35f + 0.65f * sweep_.low : 0;
        else {
            // within his own four walls, or under the sky
            const float in = p.x > -4.7f && p.x < 2.7f && p.z > -6.3f && p.z < 2.9f && p.y > -1 && p.y < 1.6f ? 1.f : 0.f;
            L(Loop::Home) = 0.6f * in, L(Loop::Outside) = in > 0 ? 0.06f : 0.75f, L(Loop::Line) = 0.35f * near * on;
        }
    }
    if (phase == Phase::Result || phase == Phase::Phone) L(Loop::Home) = 0.35f;
    if (phase == Phase::Hospital) L(Loop::Drone) = 0.5f;
    if (phase == Phase::Chair) L(Loop::Room) = 0.35f, L(Loop::Drone) = 0.12f + 0.25f * smooth(2, 8, phaseT_);
    if (phase == Phase::Leave) L(Loop::Outside) = 0.9f * smooth(1, 5, phaseT_) * (1 - smooth(24, 28, phaseT_));
    // how frightened is whoever is in the hand, and how near is the worst?
    const Stage& s = stage();
    float fear = 0, near = 0;
    bool pulse = false;                                    // a dead one in the hand has none
    for (auto& a : s.actors) {
        if (a->e.dead) continue;
        pulse |= a->held;
        const Mind& m = a->e.mind;
        float f = sat(0.5f * m.emo[FEAR] + 0.8f * m.emo[PANIC] + 0.5f * m.painTotal() * 0.5f);
        if (a->held) near = f;
        fear = std::max(fear, f * sat(1.2f - length(s.foot(*a) - cam.pos)));
    }
    float press = site_ == PIT && inPress_ ? sat(1.1f - ram_) : 0;
    dread_ = approach(dread_, sat(0.75f * near + 0.30f * fear * (site_ == PIT ? 1.f : 0.5f) + 0.6f * press), near > dread_ ? 3.5f : 1.2f, dt);
    L(Loop::Heart) = held.kind == 1 ? (pulse ? sat(0.15f + near * 1.1f) : 0.f) : press * 0.8f;
    L(Loop::Tension) = sat(dread_ * 1.25f - 0.28f);
    int flies = 0;
    for (const Fly& f : s.flies) flies += f.wing > 0;
    L(Loop::Flies) = sat(float(flies) * 0.13f);
    L(Loop::Rub) = held.rub > 0 ? 0.9f : wipeT_ > 0 && (tool == T_CLOTH || tool == T_MOP) ? 0.45f : 0;
    if (dark_.k < 1 && work) { L(Loop::Line) *= dark_.k, L(Loop::Belt) *= dark_.k, L(Loop::Room) *= 0.25f + 0.75f * dark_.k, L(Loop::Drone) *= dark_.k, L(Loop::Hydraulics) *= dark_.k, L(Loop::Lift) *= dark_.k; }
    muffle = 0;
    if (paused) for (float& x : to) x *= 0.25f;
    if (reel_.on) { for (float& x : to) x *= 0.12f; L(Loop::Heart) = 0.55f, L(Loop::Home) = std::max(L(Loop::Home), 0.12f), muffle = 0.55f; }
    for (int i = 0; i < int(Loop::Count); i++) loops[i] = approach(loops[i], 0.78f * to[i] * (1 - fade_ * 0.8f), 5, dt);
}
