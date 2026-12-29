// The whole game without a screen: days, money, the way up, the market, the first generation, and storage.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#define private public
#include "game/game.h"
#undef private

using namespace rules;
using namespace mind;
static int bad = 0;
#define CHECK(c, ...) \
    do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static SceneView view_;
static void run(Game& g, float secs) {
    for (int i = 0; i < int(secs * 60); i++) {
        Fx fx;
        view_ = {};
        g.frame(1.f / 60, view_, fx, [](int) { return 0.f; });
    }
}
static void until(Game& g, Phase p) { for (int i = 0; i < 40 && (g.phase != p || g.next_.on); i++) run(g, 0.25f); }
static std::unique_ptr<Game> fresh(uint64_t seed) {
    auto g = std::make_unique<Game>();
    g->init(nullptr, seed);
    remove((g_dataDir + "/save.bin").c_str());
    g->begin();
    until(*g, Phase::Work);
    return g;
}
// One day's work on paper: so many boxes of such a quality.
static void work(Game& g, int boxes, float quality) {
    g.tally = {}, g.tally.boxes = boxes, g.tally.worth = quality * float(boxes * BOX_SIZE);
    g.finishShift();
    g.food = g.drink = 90;
    g.next_ = {}, g.sleep(), g.next_ = {};
}

int main(int argc, char** argv) {
    g_dataDir = getenv("KESHII_DATA") ? getenv("KESHII_DATA") : ".";
    const int only = argc > 1 ? atoi(argv[1]) : -1;
    auto part = [&](int k) { return only < 0 || only == k; };
    if (part(0)) {   // rent, pay, the way up and the chair
        auto g = fresh(1);
        g->money = 1000;
        int rents = 0, ranks = 0, chair = 0, top = 0, extraDays = 0, offs = 0;
        std::set<int> wishes;
        for (int d = 0; d < 200; d++) {
            const int before = g->money, was = g->career.rents, rank = g->career.rank;
            work(*g, 14, 0.86f);
            if (g->career.rents > was) { rents++; CHECK(g->money == before - RENT * (g->career.rents - was) || g->tally.fines(), "the rent was %d", before - g->money); CHECK(g->day % MONTH <= 1, "rent on day %d", g->day); }
            CHECK(g->career.rank - rank <= 1 && g->career.rank <= 3, "rank %d", g->career.rank);
            ranks += g->career.rank > rank, top = std::max(top, g->wage), wishes.insert(g->career.wish), offs += g->career.off;
            if (g->career.chair == 1) {                      // the morning of the chair
                chair++;
                g->go(g->career.chair == 1 ? Phase::Chair : g->morning());
                until(*g, Phase::Chair);
                CHECK(g->phase == Phase::Chair, "nobody saw who got it");
                Fx fx;
                g->press(B_NEXT, fx);
                run(*g, 2);
                CHECK(g->career.chair == 2 && g->phase != Phase::Chair, "it never ends");
            }
            if (g->career.off) g->career.extra = true, g->tally = {}, extraDays += g->boxPay() >= g->wage + HOLIDAY_EXTRA, g->career.extra = false;
        }
        printf("career: %d rents, %d steps up, wage %d (top %d), chair %d time(s), merit %.0f, %zu wishes, %d free days, extra pay on %d\n", rents, ranks, g->wage, top, chair, g->career.merit, wishes.size(), offs, extraDays);
        CHECK(rents == 6, "%d rents in 200 days", rents);
        CHECK(ranks == 3 && g->career.rank == 3, "good work and no way up: %d", ranks);
        CHECK(chair == 1, "the chair was taken %d times", chair);
        CHECK(g->career.merit < 100 && top <= PAY_MAX, "too high");
        CHECK(wishes.size() == size_t(WISHES), "%zu wishes", wishes.size());
        CHECK(offs >= 27 && extraDays == offs, "free days %d %d", offs, extraDays);
        auto h = fresh(2);
        for (int d = 0; d < 80; d++) work(*h, 3, 0.45f);
        CHECK(h->career.rank == 0, "bad work was promoted: %d", h->career.rank);
    }
    if (part(1)) {   // the first generation: day 209, the books, and going on after that
        auto g = fresh(3);
        for (int i = 0; i < 4; i++) g->moveIn(g->make(0.6f, 300));
        g->day = LAST_DAY, g->phase = Phase::Result;
        Fx fx;
        g->press(B_NEXT, fx), until(*g, Phase::Sum);
        CHECK(g->phase == Phase::Sum, "no books on day %d", LAST_DAY);
        run(*g, 1), g->press(B_NEXT, fx), until(*g, Phase::Phone);
        CHECK(g->phase == Phase::Phone, "it ends there");
        g->next_ = {}, g->sleep(), g->next_ = {};
        CHECK(g->day == LAST_DAY + 1 && g->homeCount() >= 1, "nothing after it: day %d, %d", g->day, g->homeCount());
        g->phase = Phase::Result, g->press(B_NEXT, fx), until(*g, Phase::Phone);
        CHECK(g->phase == Phase::Phone, "the books come every day");
    }
    if (part(2)) {   // unsold ones, the shop, and meeting again
        auto g = fresh(4);
        std::set<int> best;
        for (int i = 0; i < 40; i++) { auto a = g->make(0.7f, 100); a->e.mind.emo[JOY] = i % 14 == 0 ? 1.f : 0.1f; if (i % 14 == 0 && best.size() < 3) best.insert(a->e.id); g->shipOut(std::move(a)); }
        g->career.month = UNSOLD_FROM;
        g->day = MONTH + 1, g->dawn();
        int back = 0;
        for (auto& o : g->abroad) if (o.back) { back++; CHECK(o.back > g->day && o.back <= g->day + MONTH, "back on day %d", o.back); }
        CHECK(back == UNSOLD, "%d unsold", back);
        const size_t pit = g->pit.actors.size();
        int sale = 0, own = 0, others = 0;
        std::set<int> landed;
        for (int d = 0; d < MONTH; d++) {
            g->day++, g->dawn();
            for (auto& l : g->shelf) { sale += l.sale, own += l.own != 0, others += !l.own; CHECK(!l.sale || l.price < g->marketPrice(), "no cheaper"); }
            for (auto& a : g->pit.actors) if (best.count(a->e.id)) landed.insert(a->e.id);
        }
        printf("market: %d on sale, %d of his own, %d from elsewhere; %zu came back unsold (pit %zu -> %zu)\n", sale, own, others, landed.size(), pit, g->pit.actors.size());
        CHECK(landed.size() == size_t(UNSOLD) && sale >= UNSOLD, "%zu landed", landed.size());
        CHECK(own > 0 && others > own, "%d own, %d others", own, others);
        // one whom he treated badly, bought back
        const int homeWas = g->homeCount();
        for (int d = 0; d < 60 && g->homeCount() == homeWas; d++) {
            for (size_t i = 0; i < g->shelf.size(); i++) if (g->shelf[i].own && !g->shelf[i].sale && !g->shelf[i].gone) {
                for (auto& o : g->abroad) if (o.a->e.id == g->shelf[i].own) o.a->e.mind.belief[B_HAND_CRUEL] = 0.9f, o.a->e.mind.belief[B_HAND_KIND] = 0;
                g->pick_[i] = true, g->money = 5000, g->phase = Phase::Phone;
                Fx fx;
                g->press(B_BUY, fx);
                break;
            }
            if (g->homeCount() == homeWas) g->day++, g->dawn();
        }
        CHECK(g->homeCount() == homeWas + 1, "none could be bought back");
        if (!g->home.actors.empty()) {
            Actor& a = *g->home.actors.back();
            const int id = a.e.id;
            CHECK(a.reunion > 0 && a.e.mind.belief[B_HAND_CRUEL] > 0.5f, "it has forgotten");
            g->go(Phase::Home), until(*g, Phase::Home), run(*g, 4);
            Actor* b = g->home.find(id);
            CHECK(b && b->reunion <= 0 && b->e.mind.emo[FEAR] + b->e.mind.emo[ANGER] > 0.1f, "they never met");
        }
    }
    if (part(3)) {   // hunger, the glove, the camera, the lens, an odd one, the visitor
        auto g = fresh(5);
        g->food = g->drink = 90;
        CHECK(g->unsteady() < 0.01f, "well fed and shaking");
        g->food = 4, g->drink = 3;
        CHECK(g->unsteady() > 0.7f, "starving and steady");
        g->food = g->drink = 90, g->glove = 0.9f;
        run(*g, 6);
        CHECK(g->glove > 0.8f, "it washes itself");
        Fx fx;
        g->press(B_WASH, fx), run(*g, 2);
        CHECK(g->glove < 0.01f, "it does not wash off: %.2f", g->glove);
        g->phase = Phase::Phone, g->money = 2000, g->cart_[I_CAMERA] = 1, g->press(B_BUY, fx);
        CHECK(g->camera && g->money == 2000 - CAMERA_PRICE, "camera %d, %d yen left", g->camera, g->money);
        auto a = g->make(0.8f, 100);
        a->e.dirt = 0, g->career.wish = W_ANY;
        const bool ok = g->fits(a->e);
        a->e.breed = 2;
        CHECK(ok && !g->fits(a->e), "the odd one passes");
        a->e.breed = 0, a->e.dirt = 0.6f, g->career.wish = W_CLEAN;
        CHECK(!g->fits(a->e), "a dirty one for whoever wants them clean");
        // the visitor from head office comes, listens and goes
        g->phase = Phase::Work, g->view = View::Bench, g->auditIn = 0, g->auditAt_ = g->clock + 1;
        for (auto& k : g->factory.actors) k->e.mind.belief[B_HAND_CRUEL] = 1, k->e.mind.grip = 0, k->e.mind.trait[BRAVADO] = k->e.mind.trait[TEMPER] = 0.9f, k->e.mind.trait[COWARD] = 0.1f;
        bool came = false;
        for (int i = 0; i < 90 && g->auditIn <= 0; i++) run(*g, 1), came |= g->auditT_ > 0;
        CHECK(came && g->auditIn > 5 && g->tally.audit < 0, "audit: came %d, next in %.0f, fine %d", came, g->auditIn, -g->tally.audit);
    }
    if (part(4)) {   // a life of only nights: nobody starves, everybody grows old; the white ones are the better meal
        int n = 0, lo = 9999, hi = 0;
        for (uint64_t seed = 1; seed <= 40; seed++) {
            Eraser e;
            e.birth(int(seed), seed * 77, 1, 0.6f);
            int days = 0;
            while (!e.dead && days < 9000) { e.night(AT_HOME, 0.05f, 0, 0, 3), days++; if (days < 900) CHECK(!e.dead, "it starved after %d nights", days); }
            const int lived = days / LIFE_SPEED;
            n++, lo = std::min(lo, lived), hi = std::max(hi, lived);
        }
        printf("lives without a meal: %d, %d..%d of the inspector's days\n", n, lo, hi);
        CHECK(lo >= 100 && hi <= 400, "lives of %d..%d days", lo, hi);
    }
    if (part(5)) {   // no current, the way out, storage
        auto g = fresh(6);
        run(*g, 8);
        const float belt = g->clock;
        g->outAt = g->clock + 0.2f, run(*g, 6);
        CHECK(g->dark_.left > 0, "the lamps are still on");
        const size_t line = g->factory.actors.size();
        run(*g, 10);
        CHECK(g->factory.actors.size() == line, "the belt runs without current: %zu -> %zu (%.0f)", line, g->factory.actors.size(), belt);
        for (int i = 0; i < 200 && g->dark_.left > 0; i++) run(*g, 1);
        CHECK(g->dark_.left <= 0, "it stays dark");
        for (int i = 0; i < 3; i++) g->moveIn(g->make(0.6f, 300));
        g->money = 4321, g->camera = true;
        auto odd = g->make(0.6f, 300);
        Fx fx;
        g->go(Phase::Home), until(*g, Phase::Home);
        g->twins(std::move(odd), {-0.03f, 0.002f, 0.02f}, 0, fx);
        run(*g, 1);
        const int count = g->homeCount(), day = g->day;
        CHECK(g->save(), "not saved");
        auto h = std::make_unique<Game>();
        h->init(nullptr, 99);
        CHECK(h->load(), "not loaded");
        CHECK(h->money == 4321 && h->camera && h->homeCount() == count && h->day == day, "lost: %d yen, %d residents, day %d", h->money, h->homeCount(), h->day);
        int fused = 0, pacts = 0, all = 0;
        for (auto& a : h->home.actors) fused += a->fused >= 0;
        for (size_t i = 0; i < h->home.actors.size(); i++) {
            const Actor &a = *g->home.actors[i], &b = *h->home.actors[i];
            all++, pacts += a.e.id == b.e.id && a.e.mind.memory.size() == b.e.mind.memory.size() && a.e.breed == b.e.breed;
        }
        CHECK(fused == 2 && pacts == all, "fused %d, same %d of %d", fused, pacts, all);
        h->next_ = {true, true, h->saved, View::Bench}, h->arrive(), run(*h, 5);
        CHECK(h->homeCount() == count, "somebody is missing after loading");
    }
    printf("game: %s\n", bad ? "FAILED" : "ok");
    return bad != 0;
}
