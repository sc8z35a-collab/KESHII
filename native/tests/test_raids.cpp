// What a community undertakes against him: raids on his table and his hand, the belt, those in the works and the pit; and the great family. One part each.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "why.h"
#include "core/archive.h"
#define private public
#include "game/game.h"
#undef private
#include "assets.h"
#include "game/poi.h"
using namespace mind;
using life::Commune;
using life::Tour;
using life::War;
static int bad = 0;
#define CHECK(c, ...) \
    do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static TilePool pool;
static int nextId = 1;
static std::unique_ptr<Actor> make(int& id, uint64_t seed) {
    auto a = std::make_unique<Actor>();
    a->e.birth(id++, seed, int(seed % 20), 0.6f);
    a->e.months = 24, a->e.mind.social = 0.6f, a->homeOwned = true, a->e.health = {};
    Mind& m = a->e.mind;
    m.trait[COWARD] = 0.25f, m.trait[BRAVADO] = 0.7f, m.trait[LOYAL] = 0.7f, m.trait[DECEIT] = m.trait[SELFISH] = 0.2f, m.trait[EMPATHY] = 0.6f, m.trust = -0.3f, m.belief[B_HAND_CRUEL] = 0.8f;
    return a;
}
static Commune& troop(Stage& s, std::vector<Actor*> v, Commune::Scale scale) {
    Commune c;
    c.scale = scale, c.id = ++s.communeId_, c.lead = v[0]->e.id, c.hour = 200, c.grudge = 1.5f, c.war.next = 0, c.spirit = 0.7f;
    for (Actor* a : v) c.all.push_back({a->e.id, 0, true, false});
    if (v.size() > 1) c.second = v[1]->e.id;
    for (Actor* a : v) for (Actor* b : v) if (a != b) { Relation& r = a->e.mind.relation(b->e.id); r.like = 0.5f, r.bond = 0.4f, r.known = 0.8f; }
    s.communes.push_back(c);
    return s.communes.back();
}
static const char* AIM[] = {"none", "his table", "the belt", "the works", "the pit"};

int main(int argc, char** argv) {
    openAssets();
    const int part = argc > 1 ? atoi(argv[1]) : -1;
    if (part < 0 || part == 0) {      // his table: with him there and with him away
        int decided = 0, touched = 0, looted = 0, opened = 0;
        for (int round = 0; round < 3; round++) {
            Stage s;
            s.tiles = &pool, s.nextId = &nextId, s.rng = Rng(11 + uint64_t(round)), s.eye = {0, 0.34f, 0.46f}, s.predators = false, s.day = 12;
            s.buildHome(0), s.watcher = {0, 0.4f, 0.9f};
            float white = 9, black = 3;
            s.feeder = {true, {-0.45f, s.lo.y, 0.25f}, &white, &black, 0.7f, 0};
            std::vector<Actor*> v;
            for (int i = 0; i < 5; i++) { Actor& a = s.spawn(make(nextId, 700 + uint64_t(round * 17 + i) * 31), {0.30f + 0.05f * float(i % 3), s.lo.y + 0.001f, 0.22f + 0.05f * float(i / 3)}, 0); a.place = AT_HOME, v.push_back(&a); }
            Actor& shut = s.spawn(make(nextId, 77), {s.plan().x0, s.plan().level(0), 0.02f}, 0);
            shut.place = AT_HOME;
            Commune& c0 = troop(s, v, Commune::House);
            const int id = c0.id;
            auto com = [&]() -> Commune& { for (Commune& c : s.communes) if (c.id == id) return c; static Commune none; none = {}; return none; };
            { Fx fx; s.warCouncil(com(), v, fx); }
            decided += com().war.step == War::Muster && com().war.aim == War::Player;
            printf("round %d: %zu men, aim %s\n", round, com().war.men.size(), AIM[com().war.aim]);
            int said = 0, answers = 0;
            s.onLine = [&](const Actor&, const Actor&, const Line& l) { said += l.move == Move::Army || l.move == Move::Lead, answers += l.move == Move::ArmyBack; };
            float went = 0;
            for (int i = 0; i < 60 * 160; i++) {
                Fx fx;
                Hand h;
                if (round < 2) h.there = true, h.p = {0.10f, s.lo.y + 0.055f, 0.24f};
                s.fluids.clearFrame(), s.tick(1.f / 60, h, fx, nullptr);
                went = float(i) / 60;
                if (i > 600 && com().war.step == War::Rest) break;
            }
            touched += s.stings > 0.4f, looted += white < 8.5f, opened += s.cages[0].door;
            printf("  %.0f s; his hand %.2f, crumbs left %.1f, door %d, blows %d, won %d lost %d; %d orders, %d answers, store %.1f\n", went, s.stings, white, s.cages[0].door, com().war.hits, com().war.won, com().war.lost, said, answers, com().store);
            CHECK(com().war.fought == 1 && com().war.step == War::Rest, "it never ended: step %d", int(com().war.step));
            for (Actor* a : v) CHECK(a->war < 0, "still under arms");
        }
        CHECK(decided >= 2, "nothing decided against him");
        CHECK(touched >= 2, "nobody touched his hand");
        CHECK(looted + opened >= 1, "nothing done while he was away");
    }
    if (part < 0 || part == 1 || part == 2) {      // the works and the pit, with everything that goes on there
        for (int what : {int(War::Pit), int(War::Line), int(War::Works)}) {
            if ((part == 1) != (what == War::Pit) && part >= 0) continue;
            g_dataDir = getenv("KESHII_DATA") ? getenv("KESHII_DATA") : ".";
            remove((g_dataDir + "/now.bin").c_str()), remove((g_dataDir + "/save.bin").c_str());
            auto g = std::make_unique<Game>();
            g->init(nullptr, 5 + uint64_t(what)), g->resize(2400, 1080), g->begin();
            g->home.rovers.clear(), g->home.communes.clear();
            for (Stage* s : {&g->factory, &g->pit, &g->home}) s->predators = false;
            auto step = [&](float t, const std::function<bool()>& until) { for (int i = 0; i < int(t * 60); i++) { Fx f; SceneView v; g->autoT_ = -1e9f, g->frame(1.f / 60, v, f, [](int) { return Mouth{}; }); if (until()) return float(i) / 60; } return t; };
            step(18, [] { return false; });
            std::vector<Actor*> v;
            for (int i = 0; i < 5; i++) {
                auto a = make(g->nextId, 900 + uint64_t(i * 7 + what));
                a->tour.leg = Tour::Vagrant, a->tour.den = int16_t(40 + i), a->tour.at = poi::NODE[g->home.crossing(vec3{-84, -3.8f, -27})], a->homeOwned = false;
                v.push_back(a.get()), g->home.rovers.push_back(std::move(a));
            }
            Commune& c0 = troop(g->home, v, Commune::Town);
            const int id = c0.id;
            auto com = [&]() -> Commune& { for (Commune& c : g->home.communes) if (c.id == id) return c; static Commune none; none = {}; return none; };
            // one they miss is where they are going
            Stage& there = what == War::Pit ? g->pit : g->factory;
            Actor* missed = nullptr;
            for (auto& a : there.actors) if (!a->e.dead && a->e.hands() && !a->held && a->place != AT_BOX) { missed = a.get(); if (a->e.blood > 0.8f) break; }
            CHECK(missed, "nobody there");
            if (!missed) continue;
            for (Actor* a : v) { Relation& r = a->e.mind.relation(missed->e.id); r.like = 0.7f, r.bond = 0.8f, r.known = 0.8f; Relation& q = missed->e.mind.relation(a->e.id); q.like = 0.6f, q.bond = 0.6f, q.known = 0.8f; }
            War& w = com().war;
            w.aim = War::Aim(what), w.step = War::March, w.lead = v[0]->e.id;
            for (size_t i = 0; i < v.size(); i++) { War::Man m; m.id = v[i]->e.id, m.role = i == 4 ? War::Lookout : i == 1 ? War::Rope : War::First, w.men.push_back(m), v[i]->war = id, v[i]->warRole = m.role; g->home.marchTo(*v[i], vec3{-90.2f, -2.5f, -31}, v[0]->e.id); }
            const float a = step(120, [&] { return com().war.step == War::Strike; });
            int said = 0, back = 0;
            there.onLine = [&](const Actor&, const Actor&, const Line& l) { said += l.move == Move::Save || l.move == Move::Army, back += l.move == Move::SaveBack || l.move == Move::ArmyBack; };
            float jam = 0;
            int tick = 0;
            const float b = step(what == War::Pit ? 330 : 240, [&] {
                if (getenv("LOG")) {
                    static std::map<int, std::array<int, 3>> was;
                    for (auto& k : there.actors) if (k->war >= 0 || k->ledBy >= 0) if (const std::array<int, 3> x{k->will.now.who, k->will.step, int(k->will.now.deed)}; was[k->e.id] != x) {
                        const vec3 f = there.foot(*k); const Actor* o = there.find(x[0]);
                        was[k->e.id] = x, printf("LOG %.1f %d: who %d step %d deed %d at (%.2f %.2f %.2f) from him %.3f wait %.1f hushed %d warN %d speaking %.1f\n", there.storm.t, k->e.id, x[0], x[1], x[2], f.x, f.y, f.z, o ? length(there.foot(*o) - f) : -1.f, k->waitT, k->hushed, k->warN, k->speaking);
                    }
                }
                tick++;
                if (getenv("LOOK") && tick % 900 == 1) { printf("t %.0f back %d done %d jam %.2f phase %d dark %.1f:", there.storm.t, there.storm.back, there.storm.done, there.storm.jam, int(g->phase), g->dark_.left); for (auto& k : there.actors) if (k->war >= 0 || k->ledBy >= 0) { const vec3 f = there.foot(*k); printf(" [%d%s (%.2f %.2f %.2f) deed %d.%d busy %d guide %d.%d aw %.1f dead %d fit %d]", k->e.id, k->war < 0 ? "*" : "", f.x, f.y, f.z, int(k->will.now.deed), k->will.step, k->will.busy, int(k->guide.kind), k->guide.phase, k->e.mind.phys[AWAKE], k->e.dead, there.fit(*k)); } printf("\n"); }
                jam = std::max(jam, g->jam_); return com().war.step == War::Back || com().war.step == War::Rest; });
            const int freed = int(com().war.freed.size()), souls = g->souls();
            const float c = step(70, [&] { return com().war.step == War::Rest; });
            printf("%s: there after %.0f s, %.0f s of it, over after %.0f; wrecked %.2f, stood %.0f s; brought out %d (said %d, answered %d, argued %d, refused %d); won %d lost %d; now %zu of them, %d souls\n", AIM[what], a, b, c, there.storm.jam, jam, freed, said, back, there.argued_, there.refusedHelp_, com().war.won, com().war.lost, com().all.size(), souls);
            CHECK(com().war.fought + com().war.won + com().war.lost > 0 && com().war.step == War::Rest, "it never ended: step %d, on %d", int(com().war.step), there.storm.on);
            if (what == War::Line) CHECK(jam > 1 && com().war.stops == 1, "the belt ran on");
            else { CHECK(freed >= 1 && com().all.size() > 5 && com().war.saved == freed, "nobody was brought out"); CHECK((said >= 2 && back >= 1) || !there.takes->ready(), "without a word"); }
            int stuck = 0;
            for (Stage* s : {&g->factory, &g->pit}) for (auto& k : s->actors) stuck += k->war >= 0 && !k->e.dead;
            CHECK(stuck == 0, "%d left behind under arms", stuck);
        }
    }
    if (part < 0 || part == 3) {      // from a circle to a people: no limit, offices, orders, a rising against orders; and years that weigh less
        Stage s;
        s.tiles = &pool, s.nextId = &nextId, s.rng = Rng(5), s.day = 20;
        s.buildHome(0), s.watcher = {0, 900, 0};
        std::vector<Actor*> v;
        auto more = [&](int n) { for (int i = 0; i < n; i++) { auto a = make(nextId, 4000 + uint64_t(nextId) * 13); a->tour.leg = Tour::Vagrant, a->tour.den = 60, a->tour.at = poi::NODE[s.crossing(poi::ALL[60].p)]; v.push_back(a.get()), s.rovers.push_back(std::move(a)); } };
        more(9);
        v[0]->e.mind.trait[DOMINANT] = 0.6f, v[0]->e.mind.trait[CRUEL] = 0.1f, v[0]->e.mind.trait[EMPATHY] = 0.8f;
        Commune& c = troop(s, v, Commune::Town);
        c.met = 6, c.spirit = 0.8f;
        Fx fx;
        for (int i = 0; i < 3; i++) s.regime(c, v, fx), c.met++;
        CHECK(c.people && c.rule == Commune::Chief, "no family: %d rule %d", c.people, c.rule);
        more(20);
        int in = 0;
        for (size_t i = 9; i < v.size(); i++) { v[i]->e.mind.trait[LOYAL] = i % 4 ? 0.9f : 0.05f, v[i]->e.mind.social = i % 4 ? 0.7f : 0.1f; const size_t was = c.all.size(); s.admit(c, *v[i], *v[0], fx), in += c.all.size() > was; if (c.all.size() > was) CHECK(i % 4, "one who stands by nobody"); }
        if (getenv("LOOK")) for (size_t i = 9; i < v.size(); i++) printf("  %zu loyal %.2f social %.2f scum %.2f exam %.2f\n", i, v[i]->e.mind.trait[LOYAL], v[i]->e.mind.social, v[i]->e.mind.scum(), s.examined(c, *v[i]));
        for (int i = 0; i < 3; i++) s.regime(c, v, fx), c.met++;
        int office[Commune::OFFICES] = {};
        for (const Commune::Mate& k : c.all) office[k.office]++;
        printf("family of %zu (%d of 20 let in), rule %d; guards %d foragers %d nurses %d scouts %d teachers %d keepers %d\n", c.all.size(), in, c.rule, office[3], office[4], office[5], office[6], office[7], office[8]);
        CHECK(c.all.size() > 14 && c.rule == Commune::State && office[Commune::Guard] >= 4 && office[Commune::Nurse] >= 2 && office[Commune::Keeper] == 1, "no state");
        // the years
        std::vector<float> left;
        auto alone = make(nextId, 4711);
        const float h0 = alone->e.healthy - alone->e.age, h1 = v[1]->e.healthy - v[1]->e.age;
        for (int d = 0; d < 60; d++) { s.familyNight(); alone->e.age += 1, v[1]->e.age += 1; }
        printf("sixty days: alone %.0f days of health less, in the family %.0f\n", h0 - (alone->e.healthy - alone->e.age), h1 - (v[1]->e.healthy - v[1]->e.age));
        CHECK(h1 - (v[1]->e.healthy - v[1]->e.age) < 0.5f * (h0 - (alone->e.healthy - alone->e.age)), "it does not do them good");
        // he lays hands on one of them: from then on one plan after the other
        s.wronged(*v[2], 0.8f);
        CHECK(c.wary && v[3]->e.mind.belief[B_HAND_CRUEL] >= 0.9f, "forgotten");
        c.war.next = 0, s.warCouncil(c, v, fx);
        CHECK(c.war.step == War::Muster, "nothing is planned");
        c.war = {};
        // and one who only gives orders: they go because they have to, until somebody has had enough
        Actor& l = *v[0];
        l.e.mind.trait[DOMINANT] = 1, l.e.mind.trait[CRUEL] = 1, l.e.mind.trait[GREED] = 1, l.e.mind.trait[EMPATHY] = 0;
        for (Actor* a : v) if (a != &l) { Relation& r = a->e.mind.relation(l.e.id); r.like = -0.5f, r.bond = 0, r.fear = 0.6f; a->e.mind.trait[BRAVADO] = a == v[5] ? 0.95f : 0.2f, a->e.mind.trait[COWARD] = 0.7f; }
        s.regime(c, v, fx);
        const bool tyrant = c.rule == Commune::Dictator;
        c.war.next = 0, s.warCouncil(c, v, fx);
        int forced = 0;
        for (const War::Man& m : c.war.men) forced += m.forced;
        const int was = c.lead;
        for (int i = 0; i < 8 && c.lead == was; i++) s.regime(c, v, fx);
        printf("a tyrant %d: %zu under arms, %d of them forced; coups %d\n", tyrant, c.war.men.size(), forced, c.coups);
        CHECK(tyrant && forced > 3 && c.coups == 1 && c.lead != was, "they put up with everything");
    }
    printf("raids: %s\n", bad ? "FAILED" : "ok");
    return bad ? 1 : 0;
}
