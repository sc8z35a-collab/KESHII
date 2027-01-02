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

#include <chrono>
int main() {
    openAssets();
    for (int site = 0; site < 2; site++) for (int n : {12, 30, 60}) {
        Stage s;
        s.tiles = &pool, s.nextId = &nextId, s.rng = Rng(11), s.eye = {0, 0.34f, 0.46f}, s.predators = false, s.day = 12;
        if (site) s.build(PIT); else s.buildHome(0);
        for (int i = 0; i < n; i++) s.spawn(make(nextId, 700 + uint64_t(i) * 31), {-0.30f + 0.06f * float(i % 10), s.lo.y + 0.002f, -0.20f + 0.06f * float(i / 10)}, 0.5f * float(i));
        double sum = 0, all = 0; int frames = 1200;
        Fx fx; 
        for (int f = 0; f < frames; f++) {
            for (auto& a : s.actors) a->lookT += 1.f / 60;      // held back below, measured here
            auto t = std::chrono::steady_clock::now(); for (auto& a : s.actors) s.looks(*a, 1.f / 60 + 1.f / 60); auto u = std::chrono::steady_clock::now(); fx = {}, s.fluids.clearFrame(), s.tick(1.f / 60, {}, fx, nullptr); auto w = std::chrono::steady_clock::now();
            if (f > 120) sum += std::chrono::duration<double>(u - t).count(), all += std::chrono::duration<double>(w - t).count();
        }
        printf("%s, %2zu of them: looks %.3f ms, all %.2f ms per frame\n", site ? "pit" : "home", s.actors.size(), sum / (frames - 121) * 1000, all / (frames - 121) * 1000);
    }
}
