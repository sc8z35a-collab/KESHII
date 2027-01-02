// Cut off in the middle of anything and taken up again, they go on as if nothing had been: the same step, the same word, the same thought.
#include "assets.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#define private public
#include "game/game.h"
#include "game/poi.h"
#undef private
#include "game/state.h"
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
template <class T> static int compare(T& a, T& b, const char* when) {
    std::vector<state::Entry> x, y;
    state::list(a, x), state::list(b, y);
    int n = 0;
    std::map<std::string, int> which;
    for (size_t i = 0; i < std::min(x.size(), y.size()); i++) {
        if (x[i].name != y[i].name) { if (!n) printf("  %s: from %s on they are not of the same length (after %s)\n", when, x[i].name, i ? x[i - 1].name : ""); n++; break; }
        if (x[i].sum != y[i].sum) { if (n++ < 1) { float p, q; memcpy(&p, &x[i].first, 4), memcpy(&q, &y[i].first, 4); printf("  %s: first %s: %g and %g (%d, %d)\n", when, x[i].name, double(p), double(q), int(x[i].first), int(y[i].first)); } which[x[i].name]++; }
    }
    if (x.size() != y.size() && !n) n++, printf("  %s: %zu and %zu\n", when, x.size(), y.size());
    if (n) { printf("  %s: %d of %zu differ:", when, n, x.size()); int k = 0; for (auto& [m, c] : which) if (k++ < 24) printf(" %s*%d", m.c_str(), c); printf("\n"); }
    return n;
}
int main(int argc, char** argv) {
    openAssets();
    const int part = argc > 1 ? atoi(argv[1]) : -1;
    const auto t0 = std::chrono::steady_clock::now();
    auto ms = [&] { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); };
    if (part < 0 || part == 0)
        for (int site : {int(FACTORY), int(PIT), int(HOME)}) {
            TilePool pa, pb;
            int na = 1, nb = 1;
            auto fresh = [&](TilePool& p, int& n) { auto s = std::make_unique<Stage>(); s->tiles = &p, s->nextId = &n, s->rng = Rng(77), s->eye = {0, 0.34f, 0.46f}, s->watcher = {0, 0.4f, 0.9f}, s->predators = true; if (site == HOME) s->buildHome(1); else s->build(Site(site)); return s; };
            auto a = fresh(pa, na);
            for (int i = 0; i < 8; i++) {
                auto up = std::make_unique<Actor>();
                up->e.birth(na, 5100 + uint64_t(i) * 31, i, 0.6f), na++, up->e.months = 14;
                Actor& x = a->spawn(std::move(up), {-0.10f + 0.06f * float(i % 4), site == HOME ? -0.125f : 0.002f, -0.05f + 0.07f * float(i / 4)}, float(i));
                x.place = site == HOME ? mind::AT_HOME : site == PIT ? mind::AT_PIT : mind::AT_LOOSE;
            }
            Fx fx;
            auto run = [&](Stage& s, float t) { for (int i = 0; i < int(t * 60); i++) { Fx f; Hand h; h.there = i % 600 > 400, h.p = {0.02f * std::sin(float(i) * 0.03f), 0.12f, 0}; s.fluids.clearFrame(), s.tick(1.f / 60, h, f, nullptr); } };
            run(*a, 45);
            Bytes z, tiles;
            const double t = ms();
            state::keep(*a, z);
            const double took = ms() - t;
            state::keep(pa, tiles);
            auto b = fresh(pb, nb);
            nb = na;
            CHECK(state::back(*b, z.data(), z.size()) && state::back(pb, tiles.data(), tiles.size()), "site %d cannot be read back", site);
            const Bytes small = state::squeeze(z);
            printf("  site %d: %zu bytes (%zu squeezed) in %.2f ms; talking %zu, hunters %zu, communes %zu\n", site, z.size(), small.size(), took, a->convos_.size(), a->hunters.size(), a->communes.size());
            CHECK(compare(*a, *b, "at once") == 0, "site %d: something is not kept", site);
            for (float s : {0.0167f, 1.f, 20.f}) { run(*a, s), run(*b, s); if (compare(*a, *b, "later")) { CHECK(false, "site %d: after %.2f s it is another story", site, double(s)); break; } }
        }
    if (part < 0 || part == 1) {
        g_dataDir = getenv("KESHII_DATA") ? getenv("KESHII_DATA") : ".";
        const std::string now = g_dataDir + "/now.bin", old = g_dataDir + "/save.bin";
        remove(now.c_str()), remove(old.c_str());
        auto step = [](Game& g, float t) { for (int i = 0; i < int(t * 60); i++) { Fx f; SceneView v; g.frame(1.f / 60, v, f, [](int) { return Mouth{}; }); } };
        auto fresh = [&](uint64_t seed) { auto g = std::make_unique<Game>(); g->init(nullptr, seed), g->resize(2400, 1080), g->begin(); return g; };
        auto a = fresh(4);
        step(*a, 60);
        // one of them is lifted, and in that moment the game is gone
        Actor* who = nullptr;
        for (auto& x : a->factory.actors) if (x->body >= 0 && !x->hidden && x->place != mind::AT_BOX) { who = x.get(); break; }
        CHECK(who, "nobody there to be lifted");
        if (who) {
            Touch t;
            t.id = 1, t.role = Touch::Grab, t.kind = 1, t.target = who->e.id, t.p = t.p0 = t.last = {0.9f, 0.4f}, t.fresh = false;
            a->touches.push_back(t);
            a->held.kind = 1, a->held.id = who->e.id, a->held.finger = 1, a->held.at = a->factory.phys.bodies[size_t(who->body)].p, who->held = true;
            step(*a, 1.5f);
        }
        // a picture is made before anything has moved: he comes back and the game is still halted; blood sticks to them in all three places
        for (Stage* q : {&a->factory, &a->pit, &a->home}) if (!q->actors.empty()) { Fluids::Streak k; k.body = q->actors[0]->body, k.b = {0, 0.01f, 0}, k.r = 0.001f; q->fluids.streaks.push_back(k); }
        a->keepNow(false), state::wait();
        for (Phase p : {Phase::Work, Phase::Home}) {
            auto b = fresh(97);
            const bool halted = b->paused;
            b->phase = p;
            for (Stage* q : {&b->factory, &b->pit, &b->home}) { SceneView v; q->draw(v); }
            Fx f; SceneView v;
            b->frame(1.f / 60, v, f, [](int) { return Mouth{}; });
            CHECK(halted && b->started, "it goes on without him");
        }
        int ids = 0;
        for (const char* how : {"in the middle of it", "put away"}) {
            ids = a->nextId;
            if (how[0] == 'p') a->suspend(); else a->keepNow(false), state::wait();
            auto b = fresh(99);
            printf("  %s: kept %u, taken up %u, what was in the hand %d\n", how, a->serial_, b->serial_, a->held.kind);
            a->resound_ = b->resound_, a->paused = b->paused, a->park();
            CHECK(compare(*a, *b, how) == 0, "%s: something is not kept", how);
            CHECK(!who || (b->held.kind == 1 && b->held.id == who->e.id && b->held.finger == PARKED), "%s: it has fallen out of the hand", how);
            // and a finger takes it over again
            if (const Touch* k = b->finger(PARKED)) {
                const vec2 p = k->p * b->ph;
                auto c = fresh(98);
                c->paused = false, c->touch(5, 0, p.x + 20, p.y), step(*c, 0.2f);
                CHECK(c->held.kind == 1 && c->held.finger == 5, "%s: the next finger does not get it", how);
            }
            a->paused = b->paused = false;
            for (float s : {0.0167f, 1.f, 25.f}) {
                a->autoT_ = b->autoT_ = -1e9f, step(*a, s), step(*b, s);
                if (compare(*a, *b, "later")) { CHECK(false, "%s: after %.2f s it is another story", how, double(s)); break; }
            }
            if (b->held.kind != 1) { printf("  it has got away from him in the meantime\n"); break; }
        }
        const double t = ms();
        Bytes z;
        for (int i = 0; i < 10; i++) z.clear(), state::keep(*a, z);
        FILE* f = fopen(now.c_str(), "rb");
        fseek(f, 0, SEEK_END);
        printf("  the whole game: %zu bytes in %.2f ms, %ld on the disk\n", z.size(), (ms() - t) / 10, ftell(f));
        fclose(f);
        // an exact state of another version is not touched; what can be read of the other one is
        { FILE* q = fopen(now.c_str(), "r+b"); fseek(q, 8, SEEK_SET); const uint32_t w = 1; fwrite(&w, 4, 1, q), fclose(q); }
        auto c = fresh(5);
        CHECK(c->started && c->money == a->money && c->nextId > ids - 6 && !c->factory.actors.empty(), "the other one is of no use: started %d money %d/%d next %d/%d there %zu/%zu", c->started, c->money, a->money, c->nextId, a->nextId, c->factory.actors.size(), a->factory.actors.size());
    }
    if (part < 0 || part == 2) {      // sixty at most in the works; elsewhere nobody is counted or thinned out; and the thoughts go to those who need them, all of them
        g_dataDir = getenv("KESHII_DATA") ? getenv("KESHII_DATA") : ".";
        remove((g_dataDir + "/now.bin").c_str()), remove((g_dataDir + "/save.bin").c_str());
        auto g = std::make_unique<Game>();
        g->init(nullptr, 31), g->resize(2400, 1080), g->begin();
        g->house = 3, g->rebuildTank();
        for (int i = 0; i < 24; i++) g->moveIn(g->make(0.7f, 90));
        for (int i = 0; i < 55; i++) g->home.settle(g->make(0.6f, 50), (i * 37) % poi::OUTSIDE);
        int most = 0, all = 0, came = 0;
        auto step = [&](float t) { for (int i = 0; i < int(t * 60); i++) { Fx f; SceneView v; g->frame(1.f / 60, v, f, [](int) { return Mouth{}; }); most = std::max(most, g->inWorks()), all = std::max(all, g->souls()); } };
        step(20);
        const int out = int(g->home.rovers.size());
        for (int d = 0; d < 4; d++) {
            // everything goes down until the chute refuses: there is always somebody left to work with, whoever lives elsewhere
            for (int k = 0; k < 40; k++) {
                for (auto& a : g->factory.actors) if (!a->e.dead && a->place == mind::AT_BELT) { auto up = g->factory.take(a->e.id); came++; if (!g->pitFull()) g->intoPit(std::move(up), true); break; }
                step(0.6f);
            }
        }
        printf("  %d alive altogether, at most %d of them in the works; %d came down the belt; pit %d of %d; %d outside, %d at the start\n", all, most, came, int(g->pit.actors.size()), rules::PIT_CAP, int(g->home.rovers.size()), out);
        CHECK(most <= rules::WORKS_CAP, "%d alive at once in the works", most);
        CHECK(all > 100 && came >= 100, "the others take the places on the line: %d alive, %d came", all, came);
        CHECK(int(g->home.rovers.size()) >= out - 8, "somebody thins them out");
        // one of them is bleeding, one sleeps
        TilePool pool;
        int next = 1;
        for (int crowd : {4, 20}) {
            auto s = std::make_unique<Stage>();
            s->tiles = &pool, s->nextId = &next, s->rng = Rng(5), s->eye = {0, 0.34f, 0.46f}, s->buildHome(2);
            for (int i = 0; i < crowd; i++) { auto up = std::make_unique<Actor>(); up->e.birth(next++, 700 + uint64_t(i), i % 8, 0.6f), up->e.months = 14; Actor& a = s->spawn(std::move(up), {-0.2f + 0.05f * float(i % 8), -0.125f, 0.05f + 0.06f * float(i / 8)}, 0); a.place = mind::AT_HOME; }
            for (int i = 0; i < 60 * 20; i++) { Fx f; s->fluids.clearFrame(), s->tick(1.f / 60, {}, f, nullptr); }
            Actor &x = *s->actors[0], &y = *s->actors[1];
            const float calm = s->claims(x);
            x.perilT = 3, x.e.mind.emo[mind::FEAR] = 1;
            const float hunted = s->claims(x);
            y.e.mind.phys[mind::AWAKE] = 0.1f;
            float u = 0, gap = s->share(x, u);
            printf("  %d of them: %.0f units a second used, %.0f left over; %.1f possibilities a thought; calm %.2f, hunted %.2f (%.2f s, %.0f units), asleep %.2f\n", crowd, double(s->heads->perSecond), double(s->heads->unused), double(s->heads->through) / double(s->heads->looks), double(calm), double(hunted), double(gap), double(u), double(s->claims(y)));
            CHECK(hunted > 1.8f * calm && s->claims(y) == 0 && gap < 0.3f, "danger does not wake its wits");
            CHECK(s->heads->perSecond < s->heads->rate * 1.05f, "more than there is");
        }
    }
    printf("state: %s, %.0f ms\n", fails ? "FAILED" : "ok", ms());
    return fails ? 1 : 0;
}
