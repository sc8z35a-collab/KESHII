// The world beyond the table, and what they are to each other in it. One part each: see main.
#include "why.h"
#include "assets.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "core/archive.h"
#define private public
#include "game/stage.h"
#undef private
#include "game/poi.h"
using namespace mind;
using life::Board;
using life::Commune;
using life::Spot;
using life::Tour;
static int bad = 0;
#define CHECK(c, ...) \
    do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static TilePool pool;
static int nextId = 1;
static std::unique_ptr<Actor> make(uint64_t seed, float months = 24) {
    auto a = std::make_unique<Actor>();
    a->e.birth(nextId++, seed, int(seed % 20), 0.5f);
    a->e.months = months, a->e.mind.social = 0.4f, a->homeOwned = true;
    return a;
}
static std::unique_ptr<Stage> place(int site, int level = 0) {
    auto s = std::make_unique<Stage>();
    s->tiles = &pool, s->nextId = &nextId, s->rng = Rng(11), s->eye = {0, 0.34f, 0.46f};
    if (site == HOME) s->buildHome(level); else s->build(Site(site));
    s->watcher = {0, 0.4f, 0.9f};
    return s;
}
static void run(Stage& s, float secs, const std::function<bool()>& until = {}) {
    for (int i = 0; i < int(secs * 60); i++) {
        Fx fx;
        s.fluids.clearFrame(), s.tick(1.f / 60, {}, fx, nullptr);
        if (i % 10 == 0) { SceneView v; s.draw(v); }
        for (auto& a : s.actors) { const phys::Body& b = s.phys.bodies[size_t(a->body)]; if (!std::isfinite(b.p.x + b.p.y + b.p.z) || b.p.y < -7) { CHECK(false, "actor %d is nowhere: %.2f %.2f %.2f", a->e.id, b.p.x, b.p.y, b.p.z); return; } }
        if (until && until()) return;
    }
}
// Only what happens out of sight: a hundred times as fast.
static void roam(Stage& s, float secs, const std::function<bool()>& until = {}) {
    for (int i = 0; i < int(secs * 10); i++) { Fx fx; s.lived_ += 0.1, s.roam(0.1f, fx), s.community(0.1f, fx); if (until && until()) return; }
}
static int near(vec3 p, Spot s, int from = 0, int to = poi::COUNT) { int b = -1; for (int i = from; i < to; i++) if (Spot(poi::ALL[i].spot) == s && poi::ALL[i].site == HOME && (b < 0 || length(poi::ALL[i].p - p) < length(poi::ALL[b].p - p))) b = i; return b; }

int main(int argc, char** argv) {
    openAssets();
    const int part = argc > 1 ? atoi(argv[1]) : -1;
    auto on = [&](int k) { return part < 0 || part == k; };
    auto t0 = std::chrono::steady_clock::now();
    if (on(0)) {  // there is a way to everything, and one who goes far off comes back a different one
        std::vector<uint16_t> p;
        int none = 0;
        for (int i = 0; i < poi::OUTSIDE + poi::INSIDE; i += 7) none += !Stage::route(poi::TABLE_NODE, Stage::crossing(poi::ALL[i].p), p);
        CHECK(!none, "%d places cannot be reached", none);
        auto s = place(HOME);
        s->beasts.push_back({}), s->beasts.back().id = 1, s->beasts.back().kind = 39, s->beasts.back().p = {99, -3.8f, 99};
        int back = 0, seen = 0, lost = 0;
        for (int n = 0; n < 6; n++) {
            auto up = make(500 + uint64_t(n) * 31);
            Actor& a = *up;
            const float social = a.e.mind.social;
            a.place = AT_HOME, a.tour.at = poi::NODE[poi::TABLE_NODE];
            s->rovers.push_back(std::move(up));
            CHECK(s->setOut(a, near({-30, -3.8f, -14}, Spot::Park), Board::Park_, -1), "it does not set out");
            s->beasts.resize(1), s->beasts[0].fed = 1;
            float t = 0;
            const int strays = s->strayed_;
            for (; t < 3600 && a.tour.away() && a.body < 0 && !a.e.dead; t += 0.1f) { Fx fx; s->beasts.resize(1), s->watcher = {40, 20, 40}, s->roam(0.1f, fx); }
            printf("  far: %4.0f s, %2d places, sociality %.2f -> %.2f, leg %d%s%s\n", double(t), a.tour.seen, double(social), double(a.e.mind.social), int(a.tour.leg), a.e.dead ? ", dead" : "", s->strayed_ > strays ? ", lost its way" : "");
            back += !a.tour.away() || a.body >= 0, seen += a.atlas.outside(), lost += s->strayed_ > strays;
            CHECK(a.e.dead || a.e.mind.social > social + 0.08f, "it has learned nothing out there");
            s->rovers.clear();
            while (!s->actors.empty()) s->take(s->actors[0]->e.id);
        }
        CHECK(back >= 4 && seen > 20, "%d came back, %d places seen", back, seen);
    }
    if (on(1)) {  // before our eyes: down the table leg with its hands, over the floor, and up again
        auto s = place(HOME);
        Actor& a = s->spawn(make(77), {0.55f, -0.125f, 0.30f}, 0);
        a.place = AT_HOME;
        run(*s, 1);
        const int goal = near({1.2f, -0.845f, 0.8f}, Spot::Floor, poi::OUTSIDE, poi::OUTSIDE + poi::INSIDE);
        const int to = goal >= 0 ? goal : near({1, -0.845f, 1}, Spot::Living, poi::OUTSIDE);
        printf("  goes to %d at %.2f %.2f %.2f\n", to, double(poi::ALL[to].p.x), double(poi::ALL[to].p.y), double(poi::ALL[to].p.z));
        CHECK(s->setOut(a, to, Board::OutIn, -1), "no way");
        Fx fx;
        s->queue(a, will::D_JOURNEY, -1, -1, true, s->foot(a), 1);
        float t = 0, low = 9;
        double said = -1;
        for (; t < 420 && a.tour.away(); t += 2) {
            run(*s, 2);
            const vec3 f = s->foot(a);
            low = std::min(low, f.y);
            if (getenv("LOG") && t - said >= 6) said = t, printf("  %5.0f s  %.3f %.3f %.3f leg %d step %d/%zu guide %d deed %d lying %d stuck %.0f lost hold %d\n", double(t), double(f.x), double(f.y), double(f.z), int(a.tour.leg), a.tour.step, a.tour.path.size(), int(a.guide.kind), a.will.busy ? int(a.will.now.deed) : -1, a.lying, double(a.tour.stuck), s->lostHold_);
        }
        printf("  before our eyes: %.0f s, lowest %.2f m, %d reached, %d back, leg %d, detours %d, lost hold %d\n", double(t), double(low), s->reached_, s->homecomings_, int(a.tour.leg), s->detours_, s->lostHold_);
        CHECK(low < -0.80f, "it never got down from the table (%.2f)", double(low));
        CHECK(s->reached_ >= 1 && s->homecomings_ >= 1, "%d reached, %d came back", s->reached_, s->homecomings_);
    }
    if (on(2)) {  // the animals keep going by themselves, and they do go for erasers
        auto s = place(HOME);
        s->watcher = {40, 20, 40};
        for (int n = 0; n < 8; n++) { s->settle(make(900 + uint64_t(n) * 13), near(vec3{-20.f - 6 * float(n), -3.8f, -14}, n % 2 ? Spot::Park : Spot::Grounds)); }
        roam(*s, 900);
        int kinds = 0, all = 0;
        for (int k : s->attacks_) kinds += k > 0, all += k;
        printf("  animals %zu; %d attacks by %d kinds, %d driven off, %d bitten, %d carried off, %d got away, %d ticks, %d dead\n", s->beasts.size(), all, kinds, s->repelled_, s->bitten_, s->grabbed_, s->survived_, s->ticks_, s->fallen_);
        CHECK(all > 5 && kinds >= 3, "nobody hunts them: %d by %d", all, kinds);
        CHECK(s->hunted_ > 5, "nor each other: %d", s->hunted_);
        CHECK(s->fallen_ < 7, "nobody survives that: %d", s->fallen_);
        size_t lo = 9999, hi = 0;
        for (int d = 0; d < 60; d++) { roam(*s, 25), s->day++, s->faunaNight(), lo = std::min(lo, s->beasts.size()), hi = std::max(hi, s->beasts.size()); }
        std::set<int> live;
        for (auto& b : s->beasts) live.insert(b.kind);
        printf("  after 60 days: %zu of %zu kinds (%zu..%zu), born %d, starved %d, eaten %d\n", s->beasts.size(), live.size(), lo, hi, s->born_, s->starved_, s->hunted_);
        CHECK(live.size() >= 32 && lo > 60 && hi < 420 && s->born_ > 60, "the balance is lost");
    }
    if (on(3)) {  // cars keep to the road and off each other, and what lies under the wheel is flat
        auto s = place(HOME);
        s->watcher = {40, 20, 40};
        s->beasts.push_back({}), s->beasts.back().p = {99, 0, 99};
        float v = 0, tight = 99, off = 0;
        int n = 0;
        for (int i = 0; i < 6000; i++) {
            Fx fx;
            s->traffic(0.05f, fx);
            for (auto& c : s->cars) { v += c.v, n++; for (auto& o : s->cars) if (&o > &c) tight = std::min(tight, length(o.p - c.p)); const float y = -c.p.z, x = c.p.x; const bool road = (y > 10 && y < 18) || (x > -63 && x < -53) || (y > -13 && y < -7) || (x > -86 && x < -72 && y < 29 && y > 10) || (x > -46 && x < -37 && y > 5 && y < 18); off += !road; }
        }
        printf("  cars: %.1f m/s on average, never nearer than %.1f m, off the road %.1f%%\n", double(v / float(n)), double(tight), double(100 * off / float(n)));
        CHECK(v / float(n) > 2 && v / float(n) < 9, "they do not drive");
        CHECK(tight > 1.6f, "two of them in one place: %.2f", double(tight));
        CHECK(off / float(n) < 0.01f, "over the lawn");
        int run = 0;
        for (int k = 0; k < 6; k++) { auto up = make(40 + uint64_t(k)); up->place = AT_HOME, up->tour.leg = Tour::Lost, up->tour.at = {-20.f + 5 * float(k), -3.845f, -12.5f + 0.66f * (k % 2 ? 1.f : -1.f)}, up->e.mind.phys[AWAKE] = 0; s->rovers.push_back(std::move(up)); }
        for (int i = 0; i < 60 * 200; i++) { Fx fx; s->traffic(1.f / 60, fx); }
        for (auto& a : s->rovers) run += a->e.dead;
        printf("  %d of 6 lying in the wheel track were run over\n", run);
        CHECK(run >= 3, "the wheels pass through them: %d", run);
    }
    if (on(4)) {  // down the drain, and out again somewhere else
        auto s = place(HOME);
        int out = 0;
        float hops = 0;
        for (int k = 0; k < 10; k++) {
            auto up = make(60 + uint64_t(k) * 7);
            Actor& a = *up;
            a.place = AT_HOME, a.tour.at = poi::NODE[poi::DRAIN[k * 3 % poi::DRAINS]], a.tour.leg = Tour::Out;
            const vec3 in = a.tour.at;
            const float stress = a.e.mind.stress;
            s->rovers.push_back(std::move(up)), s->fallsIn(a);
            for (int i = 0; i < 9000 && a.tour.leg == Tour::Down; i++) { Fx fx; s->down(a, 0.1f, fx); }
            out += a.tour.leg != Tour::Down, hops += length(a.tour.at - in);
            CHECK(a.e.mind.stress > stress, "it does not mind the dark");
        }
        printf("  drains: %d of 10 out again, %.0f m off on average\n", out, double(hops / 10));
        CHECK(out >= 8 && hops > 50, "%d out, %.0f m", out, double(hops));
    }
    if (on(5)) {  // a ring on the table: everybody says what he wants, and what most of them want is done
        for (int shut = 0; shut < 2; shut++) {
            auto s = place(shut ? PIT : HOME);
            for (int i = 0; i < 5; i++) { Actor& a = s->spawn(make(300 + uint64_t(i) * 17 + uint64_t(shut)), shut ? vec3{-0.12f + 0.06f * float(i), 0, -0.10f} : vec3{0.25f + 0.05f * float(i), -0.125f, 0.12f}, 0); a.place = shut ? AT_PIT : AT_HOME; }
            for (auto& a : s->actors) for (auto& o : s->actors) if (a != o) a->e.mind.relation(o->e.id).like = 0.3f, a->e.mind.relation(o->e.id).known = 0.6f;
            run(*s, 2);
            s->council.wait = 0;
            Fx fx;
            s->councilOpen(*s->actors[0], nullptr, fx);
            const size_t ring = s->council.ring.size();
            run(*s, 110, [&] { s->flies.clear(); return s->council.step < 0 && s->councils_ > 0; });      // (whoever is being bitten by flies gets up, and may well be right)
            printf("  council of %zu: %d wishes, %d yes %d worried %d no, settled %d (plan %d, %.0f%% for it), parties %d with %d, broken off %d\n", ring, s->wishes_, s->ayes_[0], s->ayes_[1], s->ayes_[2], s->settled_, int(s->council.board.now.plan), double(100 * s->agreed_ / std::max(1.f, float(s->settled_))), s->parties_, s->together_, s->broken_);
            CHECK(ring >= 4 && s->wishes_ >= int(ring) - 1 && s->settled_ == 1, "no council: %zu, %d, %d", ring, s->wishes_, s->settled_);
            bool doing = s->parties_ > 0 || !s->plans.empty();
            for (auto& a : s->actors) doing |= a->agreedT > 0;
            CHECK(doing, "and then nobody does anything");
            // left to themselves they find together too
            s = place(shut ? PIT : HOME);
            for (int i = 0; i < 5; i++) { Actor& a = s->spawn(make(350 + uint64_t(i) * 17 + uint64_t(shut)), shut ? vec3{-0.12f + 0.06f * float(i), 0, -0.10f} : vec3{0.25f + 0.05f * float(i), -0.125f, 0.12f}, 0); a.place = shut ? AT_PIT : AT_HOME, a.tour.rest = 300; }
            s->council.wait = 0;
            run(*s, 60, [&] { return s->councils_ > 0; });
            CHECK(s->councils_ > 0, "nobody ever calls the others together");
        }
    }
    if (on(6)) {  // communities out there: founded, asked, looked over, told, missed, thrown out
        auto s = place(HOME);
        s->watcher = {40, 20, 40};
        const int den = near({-45, -3.8f, -13}, Spot::Grounds);
        for (int n = 0; n < 12; n++) s->settle(make(1500 + uint64_t(n) * 29), n % 3 ? den : (den + 3 * n) % poi::OUTSIDE);
        for (int d = 0; d < 14; d++) { for (int i = 0; i < 6; i++) { s->beasts.clear(), s->beasts.push_back({}), s->beasts.back().p = {99, 0, 99}, s->beasts.back().fed = 1, roam(*s, 100); } s->day++; for (auto& a : s->rovers) a->e.mind.eat(5), a->e.blood = std::max(a->e.blood, 0.8f); }
        printf("  communities: %d founded, %zu there; asked %d, told %d, let in %d, sent away %d; %d meetings, %d not told in time, %d thrown out, %d places handed on, %d leaders followed, %d gave up\n", s->begun_, s->communes.size(), s->asked_, s->toldOf_, s->admitted_, s->refused_, s->meetings_, s->missedIt_, s->thrownOut_, s->spread_, s->successions_, s->dissolved_);
        CHECK(s->begun_ >= 1 && s->meetings_ >= 4, "%d founded, %d meetings", s->begun_, s->meetings_);
        CHECK(s->asked_ >= 1 && s->admitted_ >= 1, "nobody gets in: asked %d, admitted %d", s->asked_, s->admitted_);
        CHECK(s->missedIt_ >= 1, "everybody always knows of it");
        for (auto& c : s->communes) for (int id : c.barred) { CHECK(!c.mate(id), "one who was thrown out is in again"); }
        // who has been told of nothing three times is out, and never gets in again
        if (!s->communes.empty() && s->communes[0].all.size() > 1) {
            Commune& c = s->communes[0];
            const int id = c.all.back().id;
            Fx fx;
            s->expel(c, id, fx);
            CHECK(!c.mate(id) && std::count(c.barred.begin(), c.barred.end(), id), "not thrown out");
            for (int i = 0; i < 20; i++) { roam(*s, 20); CHECK(s->communes.empty() || !s->communes[0].mate(id) || s->communes[0].barred.empty(), "it is in again"); }
        }
    }
    if (on(7)) {  // thrown out, it comes home and begs with all its heart; one kind hand and it has a home again
        auto s = place(HOME);
        Actor& a = s->spawn(make(2100), {0.1f, -0.125f, 0.1f}, 0);
        a.place = AT_HOME, a.e.mind.trust = 0.5f, a.e.mind.trait[LOYAL] = 0.8f, a.e.mind.trait[PRIDE] = 0.2f;
        Fx fx;
        run(*s, 1), s->homeless(a, fx);
        CHECK(a.tour.begs, "too proud to beg");
        run(*s, 30);
        printf("  pleads %d times at %.2f\n", s->pleads_, double(s->foot(a).z));
        CHECK(s->pleads_ >= 2, "it does not beg: %d", s->pleads_);
        const float joy = a.e.mind.emo[JOY];
        a.caredT = 3, run(*s, 0.5f);
        CHECK(!a.tour.begs && s->takenBack_ == 1 && a.e.mind.emo[JOY] > joy, "kindness does not help");
    }
    if (on(8)) {  // all of that survives being written down
        auto s = place(HOME);
        s->settle(make(1), 20), s->settle(make(2), 40), roam(*s, 5);
        Commune c;
        c.id = 5, c.lead = s->rovers[0]->e.id, c.all = {{s->rovers[0]->e.id, 0, true, false}, {s->rovers[1]->e.id, 2, false, false}}, c.barred = {9}, s->communes = {c}, s->communeId_ = 5;
        s->rovers[0]->tour.gps = true;
        arc::Writer w;
        w(*s);
        auto q = std::make_unique<Stage>();
        q->tiles = &pool, q->nextId = &nextId;
        arc::Reader r(w.out);
        r(*q);
        CHECK(r.ok && q->rovers.size() == 2 && q->communes.size() == 1 && q->communes[0].barred.size() == 1 && q->rovers[0]->tour.gps && q->beasts.size() == s->beasts.size(), "it has been forgotten");
    }
    if (on(9)) {  // the state it lives in: dirt has no upper limit, hunger never kills, whoever has no eyes left does not know the way
        auto s = place(HOME);
        Actor& a = s->spawn(make(900), {-0.2f, -0.125f, 0}, 0);
        a.place = AT_HOME, a.e.mind.trait[CLEAN] = 0.5f, a.tour.rest = 1e6f;        // (it is not to go out just now)
        run(*s, 1);
        const float tidy = a.e.mind.squalor;
        float was = tidy;
        for (int k = 0; k < 4; k++) {
            for (int i = 0; i < 6 << k; i++) s->puddle(s->foot(a) + vec3{0.02f * std::sin(float(i * 2 + k)), 0, 0.03f * std::cos(float(i * 3))}, 0.12f * float(1 << k), -1);
            run(*s, 1);
            CHECK(a.e.mind.squalor > was * 1.15f || length(s->foot(a) - vec3{-0.2f, -0.125f, 0}) > 0.05f, "%d: %.0f after %.0f", k, double(a.e.mind.squalor), double(was));
            was = a.e.mind.squalor;
        }
        const float dirty = a.e.mind.stress;
        float worst = dirty, most = was, least = 1e9f;
        const vec3 from = s->foot(a);
        for (int k = 0; k < 15; k++) { s->puddle(s->foot(a) + vec3{0.01f, 0, 0.01f}, 1, -1), run(*s, 1), worst = std::max(worst, a.e.mind.stress), most = std::max(most, a.e.mind.squalor), least = std::min(least, a.e.mind.squalor); }
        printf("  dirt %.0f -> %.0f, stress %.1f -> %.1f in 15 s, went %.2f m away\n", double(tidy), double(most), double(dirty), double(worst), double(length(s->foot(a) - from)));
        CHECK(most > 100 && (worst > dirty + 0.5f || length(s->foot(a) - from) > 0.06f || least < 0.5f * most), "it does not mind the dirt: %.0f at the least", double(least));      // it suffers from it, or gets out of it
        // hunger: sixty days with nothing to eat
        auto h = place(PIT);
        Actor& b = h->spawn(make(901), {0, 0.001f, 0}, 0);
        b.place = AT_PIT;
        for (int d = 0; d < 60 && !b.e.dead; d++) b.e.mind.hunger += 2, b.e.blood = std::max(b.e.blood, 0.9f), run(*h, 0.5f);
        CHECK(!b.e.dead && b.e.mind.starved() > 1, "hunger: dead %d, %.1f", b.e.dead, double(b.e.mind.starved()));
        const float lonely = h->famished(b), hungry = b.e.mind.hunger, ml = b.e.volume;
        b.e.gouge({5, 30, 8}, 3, true);
        const float raw = b.e.nick[0].healed;
        Fx fx;
        h->regrow(b, 0.4f, fx);
        CHECK(lonely > 0.8f && b.e.mind.hunger < hungry - 5 && b.e.nick[0].healed > raw, "eating does not help: %.1f, %.1f -> %.1f, %.2f, %.1f", double(lonely), double(hungry), double(b.e.mind.hunger), double(b.e.nick[0].healed), double(ml));
        // the dark: the same walk with eyes and without
        float went[2] = {}, stress[2] = {};
        int falls[2] = {};
        for (int k = 0; k < 2; k++) for (int n = 0; n < 4; n++) {
            auto q = place(HOME);
            Actor& c = q->spawn(make(910 + uint64_t(n)), {-0.3f, -0.125f, 0}, 0);
            c.place = AT_HOME;
            if (k) c.e.eye[0].gone = c.e.eye[1].gone = true;
            run(*q, 0.5f);
            const float at = c.e.mind.stress;
            for (int i = 0; i < 40; i++) { if (!c.will.busy) q->queue(c, will::D_WANDER, -1, -1, true, {i & 1 ? -0.3f : 0.3f, -0.125f, 0.05f}, 0.026f), c.think = 0; const vec3 f = q->foot(c); run(*q, 0.5f); went[k] += length(q->foot(c) - f); }
            falls[k] += q->falls_, stress[k] += c.e.mind.stress - at;
        }
        printf("  with eyes %.2f m, without %.2f m and %d falls; stress %.1f and %.1f\n", double(went[0]), double(went[1]), falls[1], double(stress[0]), double(stress[1]));
        CHECK(went[1] < 0.75f * went[0] && falls[0] == 0 && falls[1] >= 2 && stress[1] > stress[0] + 2, "the blind walk like the others");
    }
    if (on(10)) {  // what is dear to it, and the dead one it will not leave
        {
            auto s = place(HOME);
            Actor &a = s->spawn(make(1000), {0, -0.125f, 0}, 0), &b = s->spawn(make(1001), {0.12f, -0.125f, 0}, 0);
            a.place = b.place = AT_HOME;
            Thing& t = s->put(Thing::Ball, {0.02f, -0.11f, 0.03f});
            const int id = t.id;
            run(*s, 1);
            a.dear.toy = id, a.dear.kind = Thing::Ball, a.dear.ofToy = 0.8f, a.e.mind.trait[TEMPER] = 0.8f;
            Thing* k = s->thing(id);
            k->holder = b.e.id, k->side = 0, b.item = id;
            float rage = 0;
            bool goes = false;
            run(*s, 14, [&] { rage = std::max(rage, a.e.mind.emo[RAGE] + a.e.mind.emo[ANGER]), goes |= a.will.busy && a.will.now.deed == will::D_RECLAIM; return s->returned_ > 0; });
            printf("  toy: anger %.2f, goes for it %d, has it back %d\n", double(rage), goes, s->returned_);
            CHECK(s->takings_ >= 1 && rage > 0.6f && goes, "it lets him have it");
        }
        int how[5] = {}, lives = 0, guarded = 0, robbed = 0, token = 0;
        float dragged = 0, despair = 0;
        for (int n = 0; n < 8; n++) {
            auto s = place(HOME);
            Actor &a = s->spawn(make(1010 + uint64_t(n)), {0, -0.125f, 0}, 0), &b = s->spawn(make(1030 + uint64_t(n)), {0.05f, -0.125f, 0}, 0);
            a.place = b.place = AT_HOME;
            Mind &m = a.e.mind, &q = b.e.mind;
            m.trait[LOYAL] = n < 5 ? 0.95f : 0.3f, m.trait[CLEAN] = 0.2f, m.trait[OBSESSIVE] = n < 5 ? 0.8f : n == 5 ? 0.9f : 0.2f, m.trait[CRUEL] = n == 5 ? 0.8f : 0.1f, m.trait[SUPERSTITIOUS] = n == 7 ? 1.f : 0.2f, m.hunger = n == 5 ? 9.f : 0.f;
            m.relation(b.e.id).like = q.relation(a.e.id).like = 1, m.relation(b.e.id).bond = q.relation(a.e.id).bond = 1;
            a.dear.place[HOME] = {-0.25f, -0.125f, 0.1f}, a.dear.ofPlace[HOME] = 0.6f;
            const int id = b.e.id;
            Fx fx;
            run(*s, 0.5f), s->kill(b, fx), s->bereave(b, -1);
            run(*s, 95, [&] { despair = std::max(despair, m.emo[DESPAIR]); return a.keep.how != life::Keep::None && (a.keep.how != life::Keep::Lives || s->hauled_ > 0.12f); });
            how[a.keep.how]++, dragged += s->hauled_;
            if (a.keep.how != life::Keep::Lives) { run(*s, 40); token += a.keep.token != 0 || s->tokens_ > 0 || s->communions_ > 0 || s->rites_ > 0; continue; }
            lives++;
            // now somebody comes and wants to take it away
            Actor* o = s->find(id);
            Hand h;
            h.there = true, h.tool = 0;
            m.emo[RAGE] = 0;
            float rage = 0;
            for (int i = 0; i < 120; i++) { Fx f2; h.p = s->boxOf(*o).c + vec3{0, 0.02f, 0}, s->fluids.clearFrame(), s->tick(1.f / 60, h, f2, nullptr), rage = std::max(rage, m.emo[RAGE]); }
            guarded += s->guardedDead_ > 0 && rage > 0.6f;
            std::erase_if(s->actors, [&](auto& x) { return x->e.id == id ? (s->removeBody(x->body), true) : false; });
            run(*s, 4);
            robbed += s->robbedDead_ > 0 && m.stress > 5;
        }
        printf("  the dead: lives with it %d, token %d, eaten %d, rite %d; dragged %.2f m, despair %.2f; guarded %d, robbed %d, others done %d\n", how[1], how[2], how[3], how[4], double(dragged), double(despair), guarded, robbed, token);
        CHECK(lives >= 3 && dragged > 0.3f && despair > 0.4f && guarded >= lives - 1 && robbed >= lives - 1, "it does not hold on to it");
        CHECK(how[0] <= 2 && token >= 1, "nobody keeps a token");
        // friends as they come, in all three places: some take a keepsake, others do not, and both can be told from what they are like
        int took = 0, still = 0, cloth = 0, piece = 0, moved = 0, missed = 0, near = 0;
        float yes = 0, no = 0;
        for (int n = 0; n < 24; n++) {
            auto s = place(n % 3);
            const float fy = n % 3 == HOME ? -0.125f : 0.002f;
            Actor &a = s->spawn(make(4100 + uint64_t(n) * 17), {-0.04f, fy, -0.02f}, 0), &b = s->spawn(make(4900 + uint64_t(n) * 13), {0.03f, fy, -0.02f}, 0);
            a.place = b.place = n % 3 == HOME ? AT_HOME : n % 3 == PIT ? AT_PIT : AT_LOOSE;
            Mind& m = a.e.mind;
            m.relation(b.e.id).like = b.e.mind.relation(a.e.id).like = 0.9f, m.relation(b.e.id).bond = b.e.mind.relation(a.e.id).bond = 0.7f + 0.3f * float(n % 4) / 3;
            const float soft = m.trait[LOYAL] + m.trait[EMPATHY] + m.trait[OBSESSIVE] + m.trait[SUPERSTITIOUS] - m.trait[RESILIENT] - m.trait[CRUEL];
            Fx fx;
            run(*s, 0.5f), s->kill(b, fx), s->bereave(b, -1);
            run(*s, 300, [&] { return a.relic || a.keep.token || a.e.dead; });
            const bool has = a.relic || a.keep.token;
            if (a.e.dead) continue;
            (has ? yes : no) += soft, near++;
            if (!has) continue;
            took++, cloth += a.relic != 0, piece += a.keep.token != 0;
            run(*s, 60);
            const int body = a.relic ? s->looseSleeve(a.relic) ? s->looseSleeve(a.relic)->body : -1 : a.keep.token && s->bit(a.keep.token) ? s->bit(a.keep.token)->body : -1;
            still += body >= 0 && length(s->phys.bodies[size_t(body)].p - s->shoulder(a)) < 0.04f;
            // it goes along to another place, and whoever takes it away hurts it
            const int id = a.e.id;
            auto t = place(HOME);
            auto up = s->take(id);
            Actor& c = t->spawn(std::move(up), {0, -0.125f, 0}, 0);
            c.place = AT_HOME, run(*t, 3);
            Loose* l = c.relic ? t->looseSleeve(c.relic) : nullptr;
            Bit* q = c.keep.token ? t->bit(c.keep.token) : nullptr;
            const int there = l ? l->body : q ? q->body : -1;
            moved += there >= 0 && length(t->phys.bodies[size_t(there)].p - t->shoulder(c)) < 0.04f;
            c.e.mind.emo[GRIEF] = 0;
            if (l) l->held = true;
            if (q) q->held = true;
            run(*t, 1), missed += !c.relic && !c.keep.token && c.e.mind.emo[GRIEF] > 0.2f;
        }
        printf("  a keepsake: %d of %d (%d sleeves, %d pieces), still carried after a minute %d, came along %d, missed when taken %d; tenderness %.2f with, %.2f without\n", took, near, cloth, piece, still, moved, missed, double(yes / float(std::max(took, 1))), double(no / float(std::max(near - took, 1))));
        CHECK(took >= 6 && took <= near - 3 && cloth >= 2 && piece >= 1, "it is always the same with them");
        CHECK(still >= took - 1 && moved == took && missed == took, "it is not really carried");
        CHECK(yes / float(std::max(took, 1)) > no / float(std::max(near - took, 1)) + 0.2f, "it cannot be told why");
    }
    if (on(11)) {  // the crumb server: one blow, one crumb; they take turns, share, or somebody keeps it to himself
        int shared = 0, bossed = 0, balls = 0, used = 0;
        for (int n = 0; n < 4 || (n < 16 && !(shared && bossed)); n++) {          // rare things: until they have been seen, but not for ever
            auto s = place(FACTORY);
            s->serverToys();
            for (int i = 0; i < 4; i++) {
                auto up = make(1100 + uint64_t(10 * n + i));
                up->homeOwned = false, up->e.mind.hunger = 5, up->e.mind.trait[GREED] = up->e.mind.trait[SELFISH] = up->e.mind.trait[DOMINANT] = n & 1 && i == 0 ? 1.f : 0.25f;
                if (!(n & 1)) up->e.mind.trait[EMPATHY] = 0.75f;
                Actor& a = s->spawn(std::move(up), s->inPen(vec3{0.16f + 0.04f * float(i), 0.007f, -0.06f}), 0);
                a.place = AT_TRAY, a.slot = i, a.passed = true;
            }
            size_t most = 0;
            bool boss = false, plays = false;
            run(*s, 130, [&] { most = std::max(most, s->server.line.size()), boss |= s->server.boss >= 0; for (auto& a : s->actors) plays |= a->will.busy && a->will.now.deed == will::D_PLAY; return false; });
            printf("  server %d: %d blows, %zu in the line, somebody keeps it %d, plays %d, handed on %d, driven off %d\n", n, s->server.hits, most, boss, plays, s->server.shared, s->server.fights);
            used += s->server.hits >= 6 && most >= 2;
            if (n == 3) CHECK(used >= 3, "nobody uses it: %d of 4", used);
            shared += s->server.shared, bossed += boss, balls += plays;
        }
        CHECK(shared >= 1 && bossed >= 1, "shared %d, kept %d", shared, bossed);
    }
    if (on(12)) {  // it speaks to him, and only of what is so; a transmitter; the works of a factory are what it is after there
        std::set<int> told, calls;
        int wrong = 0, answered = 0, n = 0;
        for (int k = 0; k < 6; k++) {
            auto s = place(HOME, k == 4 ? 1 : 0);
            s->eye = {0, 0.1f, 0.35f}, s->clockOf = k == 5 ? 20.f : 12.f;
            Actor& a = s->spawn(make(1200 + uint64_t(k)), {0, -0.125f, 0}, 0);
            a.place = AT_HOME;
            Mind& m = a.e.mind;
            m.trait[TALKATIVE] = 0.9f;
            if (k == 0) m.trust = 0.7f, s->feel(a, S_ATE_WHITE, 1, -1), a.sated[size_t(Care::Feed)] = 1, a.satedAt[size_t(Care::Feed)] = 0, m.add(JOY, 0.8f);
            if (k == 1) m.trust = -0.7f, m.belief[B_HAND_CRUEL] = 0.9f, m.add(FEAR, 0.6f);
            if (k == 2) m.hunger = 30, m.add(SADNESS, 0.4f);
            if (k == 3) a.e.eye[0].gone = a.e.eye[1].gone = true, m.add(SADNESS, 0.6f);
            if (k == 4) a.tour.gps = true, m.trait[TEMPER] = 0.9f, m.add(ANGER, 0.6f);
            for (int i = 0; i < 90 * 60; i++) {
                Fx fx;
                int was[55];
                std::copy_n(s->reasonsTold_, 55, was);
                const auto r = s->reasons(a);
                s->fluids.clearFrame(), s->tick(1.f / 60, {}, fx, nullptr);
                for (int j = 0; j < 55; j++) if (s->reasonsTold_[size_t(j)] != was[size_t(j)]) { n++, told.insert(j), wrong += r[size_t(j)] <= 0; }
                if (a.hopeT > 0 && a.hopeT < 20 && a.wishes >= 0) { for (Care c : {Care::Stroke, Care::Feed, Care::Wipe}) s->heardBy(a, c, fx); }
            }
            for (int j = 0; j < 8; j++) if (s->addressed_[size_t(j)]) calls.insert(j);
            answered += s->answeredHim_;
        }
        printf("  spoke to him %d times, %zu reasons, %zu feelings, never so %d, answered %d\n", n, told.size(), calls.size(), wrong, answered);
        CHECK(n >= 10 && told.size() >= 7 && calls.size() >= 4 && wrong == 0 && answered >= 2, "it does not talk to him");
        // what they are after
        auto s = place(FACTORY);
        Actor& a = s->spawn(make(1290), {0.05f, 0.001f, 0}, 0);
        a.place = AT_TABLE, s->aiming(a, 9);
        CHECK(a.aims.now == life::Goal::Box, "in the works it wants into the box, not %d", int(a.aims.now));
        auto p = place(PIT);
        Actor& b = p->spawn(make(1291), {0, 0.001f, 0}, 0);
        b.place = AT_PIT, b.e.blood = 0.5f, p->aiming(b, 9);
        CHECK(b.aims.now == life::Goal::Survive || b.aims.now == life::Goal::Lifted, "in the pit: %d", int(b.aims.now));
        // out of the hand into the open: a weight falls off it
        auto h = place(HOME);
        Actor& c = h->spawn(make(1292), {0.1f, -0.125f, 0.1f}, 0);
        c.place = AT_HOME, c.e.mind.stress = 40, c.e.mind.emo[FEAR] = 0.7f, c.penT = 60, c.freeT = 0;
        run(*h, 2);
        CHECK(h->freed_ == 1 && c.e.mind.stress < 26 && c.e.mind.emo[JOY] > 0.3f, "freedom is nothing to it: %d, %.0f, %.2f", h->freed_, double(c.e.mind.stress), double(c.e.mind.emo[JOY]));
    }
    if (on(13)) {  // what eats them: seen, hunted, held, dragged off, eaten slowly; friends fight for it or leave it; the small ones are killed and eaten
        using life::Beast;
        auto crowd = [&](Stage& s, int n, float brave, float loyal, bool armed, vec3 mid) {
            for (int i = 0; i < n; i++) {
                Actor& a = s.spawn(make(1400 + uint64_t(i) * 7), mid + vec3{0.05f * float(i % 4) - 0.075f, 0, 0.05f * float(i / 4)}, 0);
                a.place = s.site == HOME ? AT_HOME : AT_PIT;
                auto& T = a.e.mind.trait;
                T[BRAVADO] = T[VIGOUR] = brave, T[LOYAL] = T[EMPATHY] = loyal, T[COWARD] = 1 - brave, T[SELFISH] = 1 - loyal, a.e.mind.need[N_FOOD] = 0.6f;
                if (armed) { Thing& k = s.put(Thing::Blade, s.foot(a) + vec3{0, 0.03f, 0.02f}); k.holder = a.e.id, k.side = 0, a.item = k.id; }
            }
            if (loyal > 0.5f) for (auto& a : s.actors) for (auto& o : s.actors) if (a != o) { Relation& r = a->e.mind.relation(o->e.id); r.like = 0.8f, r.bond = 0.8f, r.known = 1; }
        };
        std::map<int, int> words;
        auto listen = [&](Stage& s) { s.onLine = [&](const Actor&, const Actor&, const Line& l) { words[int(l.move)]++; }; };
        auto report = [&](const char* what, Stage& s) {
            int dead = 0, hold = 0;
            for (auto& a : s.actors) dead += a->e.dead, hold += a->bind == 3;
            for (auto& a : s.actors) if (a->bind == 3) printf("    held: volume %.2f blood %.2f\n", double(a->e.volume), double(a->e.blood));
            printf("  %s: %d hunts, %d alarms, stood %d, gave it up %d, dragged %d, eaten %d, driven off %d, slain %d, eaten by them %d, poisoned %d, shaken off %d, pulled out %d, bites %d, blows %d; %zu there, %d dead, %d held; alarm %d stand %d prey %d\n", what, s.hunts_, s.alarms_, s.stood_,
                   s.abandoned_, s.dragged_, s.eaten_, s.repelled_, s.slain_, s.ate_, s.poisoned_, s.shaken_, s.pulled_, s.bitten_, s.blows_, s.actors.size(), dead, hold, s.uttered[size_t(Move::Alarm)], s.uttered[size_t(Move::Stand)], s.uttered[size_t(Move::Prey)]);
        };
        auto only = [&](Stage& s, int kind) { s.predators = true, s.huntersBorn(), std::erase_if(s.hunters, [&](const Beast& b) { return b.kind != kind; }); for (Beast& b : s.hunters) b.fed = b.parent < 0 ? 0.f : 1.f; };
        {   // timid and selfish ones, a giant spider
            auto s = place(PIT);
            crowd(*s, 7, 0.15f, 0.15f, false, {0.05f, 0.001f, -0.15f}), only(*s, Stage::GIANT), listen(*s);
            run(*s, 240, [&] { return s->eaten_ > 0; });
            report("the timid, a giant spider", *s);
            CHECK(s->alarms_ > 0 && s->dragged_ > 0 && s->eaten_ > 0, "it gets none of them: %d %d %d", s->alarms_, s->dragged_, s->eaten_);
        }
        {   // sworn friends with blades: not every time, but mostly
            int won = 0, stood = 0, freed = 0;
            for (int rep = 0; rep < 6; rep++) {
                auto s = place(PIT);
                s->rng = Rng(400 + uint64_t(rep));
                crowd(*s, 7, 0.95f, 0.95f, true, {0.05f, 0.001f, -0.15f}), only(*s, Stage::GIANT), listen(*s);
                run(*s, 120, [&] { return s->repelled_ > 0; });
                report("sworn friends with blades", *s);
                won += s->repelled_ > 0, stood += s->stood_ >= 3, freed += s->pulled_ + s->shaken_ > 0;
            }
            CHECK(won >= 4 && stood >= 5 && freed >= 3, "they do not win: %d of 6, stood %d, freed one %d", won, stood, freed);
        }
        for (int kind : {int(Stage::RAT), int(Stage::CAT)}) {
            auto s = place(kind == Stage::CAT ? FACTORY : PIT);
            crowd(*s, 6, 0.5f, 0.6f, false, kind == Stage::CAT ? vec3{-0.45f, 0.001f, 0.1f} : vec3{0.05f, 0.001f, -0.15f}), only(*s, kind), listen(*s);
            for (auto& a : s->actors) a->place = kind == Stage::CAT ? AT_LOOSE : AT_PIT;
            run(*s, 120, [&] { return s->repelled_ > 0 || (s->eaten_ > 0 && s->hunters[0].state == Beast::Brood); });
            report(kind == Stage::CAT ? "a stray cat in the hall" : "a rat", *s);
            CHECK(s->hunts_ > 0 && (s->repelled_ > 0 || s->dragged_ > 0 || s->shaken_ > 0), "nothing happens");
        }
        {   // the small ones: a fight for life and death, and then a feast; not every fight is won, but most are
            int feasts = 0;
            for (int rep = 0; rep < 5; rep++) {
                auto s = place(PIT);
                s->rng = Rng(900 + uint64_t(rep));
                crowd(*s, 5, 0.9f, 0.7f, false, {0.05f, 0.001f, -0.10f}), only(*s, Stage::VENOM), listen(*s);
                float joy = 0, food = 1;
                run(*s, 150, [&] { for (auto& a : s->actors) joy = std::max(joy, a->e.mind.emo[JOY]), food = std::min(food, a->e.mind.need[N_FOOD]); return s->slain_ > 1 && s->ate_ > 1 && joy > 0.7f && food < 0.1f; });
                report("venomous ants", *s);
                printf("    joy %.2f, hunger %.2f\n", double(joy), double(food));
                feasts += s->slain_ > 0 && s->ate_ > 0 && joy > 0.7f && food < 0.1f;
            }
            CHECK(feasts >= 4, "no feast: %d of 5", feasts);
        }
        {   // at home there is only the spider
            auto s = place(HOME);
            crowd(*s, 4, 0.3f, 0.5f, false, {-0.45f, -0.124f, 0.1f}), s->predators = true, listen(*s);
            s->beasts.push_back({}), s->beasts.back().id = 1, s->beasts.back().kind = 39, s->beasts.back().p = {99, -3.8f, 99};
            run(*s, 1);
            for (Beast& b : s->hunters) { CHECK(b.kind == Stage::HOUSE, "at home lives a %s", Stage::beastName(b.kind)); b.fed = b.parent < 0 ? 0.f : 1.f; }
            run(*s, 90, [&] { return s->dragged_ + s->repelled_ > 0; });
            report("at home", *s);
            CHECK(s->hunts_ > 0, "it does not come");
        }
    }
    printf("world: %s, %lld ms\n", bad ? "FAILED" : "ok", (long long)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
    return bad != 0;
}
