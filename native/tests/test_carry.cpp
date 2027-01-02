// Whoever lived in an older version lives on (REQUIREMENTS 586): the same body, character, memories and ties; and a file of any later
// version can be read by its names. tests/save05.bin was written by the 0.5 the user has; save05.txt says who was in it.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include "assets.h"
#include "core/util.h"
#define private public
#include "game/game.h"
#undef private
#include "game/carry.h"
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static Bytes file(const std::string& p) { std::ifstream f(p, std::ios::binary); return Bytes(std::istreambuf_iterator<char>(f), {}); }

int main(int argc, char** argv) {
    openAssets();
    const std::string at = argc > 1 ? argv[1] : "tests", save = g_dataDir + "/save.bin";
    const Bytes old = file(at + "/save05.bin");
    CHECK(old.size() > 1000, "no old save");
    writeFileAtomic(save, old.data(), old.size()), remove((g_dataDir + "/now.bin").c_str());
    auto g = std::make_unique<Game>();
    g->init(nullptr, 5);
    CHECK(g->load(), "the save of 0.5 is not read");
    std::ifstream f(at + "/save05.txt");
    int people = 0, same = 0;
    auto check = [&](Game& g, const char* when) {
        std::ifstream f(at + "/save05.txt");
        people = same = 0;
        for (std::string l; std::getline(f, l);) {
            std::istringstream s(l);
            std::string k;
            s >> k;
            if (k != "W") continue;
            int site, id, parts, pattern;
            unsigned long long seed;
            double traits, like, bond, vol, px, py, life, a0, a1;
            size_t log, rel;
            unsigned lived, lore;
            s >> site >> id >> seed >> traits >> log >> lived >> rel >> like >> bond >> parts >> vol >> px >> py >> pattern >> lore >> life >> a0 >> a1;
            people++;
            const Actor* x = (site == HOME ? g.home : g.pit).find(id);
            CHECK(x, "%s: number %d is gone", when, id);
            if (!x) continue;
            const mind::Mind& m = x->e.mind;
            double t = 0, li = 0, bo = 0;
            for (float v : m.trait) t += v;
            for (auto& r : m.relations) li += r.like, bo += r.bond;
            int p = 0;
            for (auto& w : x->e.wound) p += w.on();
            for (auto& w : x->e.nick) p += w.r > 0;
            const bool ok = x->e.seed == seed && std::fabs(t - traits) < 0.01 && m.annals.log.size() >= log && m.relations.size() >= rel && std::fabs(li - like) < 0.3 && std::fabs(bo - bond) < 0.1 && p == parts && std::fabs(x->e.volume - vol) < 0.002 &&
                std::fabs(x->purse.x - px) < 0.01 && std::fabs(x->purse.y - py) < 0.01 && x->e.sleeve.pattern == pattern && x->lore == lore && std::fabs(x->e.arm[0].len - a0) < 0.01 && std::fabs(x->e.arm[1].len - a1) < 0.01;
            CHECK(ok, "%s: number %d is not itself: seed %d traits %.2f/%.2f memories %zu/%zu ties %zu/%zu like %.2f/%.2f bond %.2f/%.2f wounds %d/%d volume %.3f/%.3f purse %.2f/%.2f sleeve %d/%d lore %u/%u", when, id, x->e.seed == seed, t, traits, m.annals.log.size(), log, m.relations.size(), rel, li, like, bo, bond, p, parts, double(x->e.volume), vol, double(x->purse.x), px, x->e.sleeve.pattern, pattern, x->lore, lore);
            same += ok;
        }
        printf("  %s: %d of %d are themselves; day %d, %d yen, %zu at home, %zu in the pit, %zu things\n", when, same, people, g.day, g.money, g.home.actors.size(), g.pit.actors.size(), g.home.things.size());
    };
    check(*g, "from 0.5");
    CHECK(g->day == 24 && g->money == 41230 && g->house == 2, "belongings: day %d, %d yen, house %d", g->day, g->money, g->house);
    // they go on living, and nothing about them is broken
    for (int i = 0; i < 60 * 20; i++) { Fx fx; g->home.fluids.clearFrame(), g->home.tick(1.f / 60, {}, fx, nullptr); g->pit.fluids.clearFrame(), g->pit.tick(1.f / 60, {}, fx, nullptr); }
    for (Stage* s : {&g->home, &g->pit}) for (auto& a : s->actors) CHECK(a->e.mind.sane() && std::isfinite(s->foot(*a).x), "number %d has gone wrong", a->e.id);
    // written and read again by this version; then the same file as if another version had written it: only the names help
    g->go(Phase::Home), g->save();
    const Bytes now = file(save);
    auto count = [](Game& g) { double n = 0; for (Stage* s : {&g.home, &g.pit}) for (auto& a : s->actors) { for (float t : a->e.mind.trait) n += t; n += double(a->e.mind.annals.log.size()) + double(a->e.mind.relations.size()) + double(a->e.blood) + double(a->purse.x) + a->e.id; } return n; };
    const double was = count(*g);
    auto h = std::make_unique<Game>();
    h->init(nullptr, 6);
    CHECK(h->load() && std::fabs(count(*h) - was) < 1e-3 && h->day == g->day, "the same version: %f, %f", count(*h), was);
    std::string mine(carry::today()), theirs = mine;
    Bytes b = now;
    uint32_t len;
    memcpy(&len, b.data() + 8, 4);
    CHECK(len == mine.size(), "the names are not in the file");
    // an imaginary later version has turned two numbers round and calls one of them otherwise: swap `money` and `day`, rename `wage`
    const size_t m0 = theirs.find(" money:i4 day:i4 wage:i4");
    CHECK(m0 != theirs.npos, "money and day are not where they were");
    if (m0 != theirs.npos) theirs.replace(m0, 24, " day:i4 money:i4 lohn:i4");
    memcpy(b.data() + 12, theirs.data(), theirs.size());
    writeFileAtomic(save, b.data(), b.size());
    auto k = std::make_unique<Game>();
    k->init(nullptr, 7);
    CHECK(k->load() && std::fabs(count(*k) - was) < 1e-3 && k->day == g->money && k->money == g->day, "another version: %f, %f, day %d", count(*k), was, k->day);
    // a damaged file ends in nothing worse than a new game
    int read = 0;
    for (size_t cut : {size_t(9), size_t(20), size_t(12000), old.size() / 3, old.size() - 5}) { writeFileAtomic(save, old.data(), std::min(cut, old.size())); auto z = std::make_unique<Game>(); z->init(nullptr, 8); read += z->load(); }
    for (size_t i = 200; i < old.size(); i += old.size() / 7) { Bytes c = old; for (size_t j = 0; j < 40 && i + j < c.size(); j++) c[i + j] = uint8_t(j * 37 + i); writeFileAtomic(save, c.data(), c.size()); auto z = std::make_unique<Game>(); z->init(nullptr, 8); read += z->load(); for (int q = 0; q < 60; q++) { Fx fx; z->home.tick(1.f / 60, {}, fx, nullptr); } }
    printf("  damaged ones survived, %d of them still gave something\n", read);
    printf(fails ? "carry: FAILED\n" : "carry: ok\n");
    return fails != 0;
}
