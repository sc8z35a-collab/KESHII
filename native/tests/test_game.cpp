// The whole game without a screen: days, money, the way up, the market, the first generation, and storage.
#include "why.h"
#include "assets.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#define private public
#include "game/game.h"
#undef private
#include "game/state.h"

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
        g.frame(1.f / 60, view_, fx, [](int) { return Mouth{}; });
    }
}
static void until(Game& g, Phase p) { for (int i = 0; i < 40 && (g.phase != p || g.next_.on); i++) run(g, 0.25f); }
static std::unique_ptr<Game> fresh(uint64_t seed) {
    if (const char* other = getenv("SHIFT")) seed += strtoull(other, nullptr, 10) * 101;            // the same again with other people: is it a rule or luck?
    auto g = std::make_unique<Game>();
    g->init(nullptr, seed);
    remove((g_dataDir + "/save.bin").c_str()), remove((g_dataDir + "/now.bin").c_str());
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
    openAssets();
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
                g->go(Phase::Chair);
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
        g->phase = Phase::Work, g->visit(View::Bench), g->auditIn = 0, g->auditAt_ = g->clock + 1;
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
        CHECK(g->factory.actors.size() <= line, "the belt runs without current: %zu -> %zu (%.0f)", line, g->factory.actors.size(), belt);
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
        h->next_.on = h->next_.phase = true, h->next_.stay = false, h->next_.p = h->saved, h->next_.v = View::Bench, h->arrive(), run(*h, 5);
        CHECK(h->homeCount() == count, "somebody is missing after loading");
    }
    if (part(6)) {   // before his eyes: hidden flaws, his habits read, hope broken, the pocket; and the only way to end it
        auto g = fresh(9);
        run(*g, 6);
        Fx fx;
        std::vector<Actor*> k;
        for (auto& a : g->factory.actors) if (!a->e.dead && !a->hidden && a->e.hands()) k.push_back(a.get());
        CHECK(k.size() >= 5, "an empty belt");
        // ---- always the same after the same: they learn it
        for (int i = 0; i < 30; i++) for (Step w : {G_TABLE, G_STRIP, G_PULL, G_TRAY}) g->step(*k[0], w, fx);
        float sure = 0;
        k[1]->step = G_STRIP;
        const Step next = g->expected(*k[1], sure);
        float wise = 0;
        for (size_t i = 1; i < k.size(); i++) wise = std::max(wise, k[i]->wise);
        CHECK(next == G_PULL && sure > 0.5f && wise > 0.35f, "his habits are not seen: %d %.2f, wise %.2f", int(next), sure, wise);
        k[1]->wise = 0.8f, g->step(*k[1], G_PULL, fx);
        CHECK(k[1]->braced > 0.4f, "knows what comes and is not ready: %.2f", k[1]->braced);
        k[2]->step = G_STRIP, k[2]->wise = 0.8f, k[2]->e.mind.emo[FEAR] = 0, g->step(*k[2], G_THROW, fx);
        CHECK(k[2]->braced < 0.05f && k[2]->e.mind.emo[FEAR] > 0.03f, "something else, and it was ready for it: %.2f %.2f", k[2]->braced, k[2]->e.mind.emo[FEAR]);
        // ---- a flaw behind the hand
        int hid = 0, open = 0;
        for (int t = 0; t < 40; t++) {
            Actor& a = *k[3];
            a.e.mind.trait[DECEIT] = t % 2 ? 0.95f : 0.05f, a.e.mind.trait[DUTIFUL] = t % 2 ? 0.1f : 0.9f, a.e.shape = 0.4f, a.tellT = 0, a.sly = 0, a.e.mind.contrary = false;
            a.e.mind.emo[DESPAIR] = a.e.mind.emo[PANIC] = 0;
            g->wiles(1.f / 60, fx);
            (t % 2 ? hid : open) += a.sly > 0.05f;
        }
        CHECK(hid == 20 && open == 0, "liars %d of 20, honest ones %d", hid, open);
        k[3]->sly = 0.6f, k[3]->faked = true, k[3]->e.seenShape = 0.8f, k[3]->e.mind.emo[SHAME] = 0, g->unmask(*k[3], fx);
        CHECK(k[3]->sly == 0 && k[3]->e.seenShape < 0.6f && k[3]->e.mind.emo[SHAME] > 0.3f, "caught, and nothing comes of it");
        // ---- almost in the box, and then not
        Mind &hope = k[4]->e.mind;
        hope.contrary = false;
        const float trust = hope.trust, fair = hope.belief[B_FAIR];
        g->factory.feel(*k[4], S_PROMISE, 1);
        for (int i = 0; i < 120; i++) hope.tick(k[4]->e.context(AT_BELT));
        CHECK(hope.trust < trust - 0.01f || hope.belief[B_FAIR] < fair - 0.05f, "a broken promise means nothing: trust %.2f -> %.2f, fair %.2f -> %.2f", trust, hope.trust, fair, hope.belief[B_FAIR]);
        // ---- one who does not want into the box: the pocket is what it wants
        auto odd = g->make(0.7f, 20), plain = g->make(0.7f, 20);
        for (auto* a : {odd.get(), plain.get()}) a->e.mind.emo[JOY] = a->e.mind.emo[FEAR] = 0;
        odd->e.mind.contrary = true, plain->e.mind.contrary = false;
        auto happy = [&](Actor& a, int what) { Mind m = a.e.mind; m.feel(Stim(what), 1); for (int i = 0; i < 40; i++) m.tick(a.e.context(AT_BELT)); return m.emo[JOY] + m.emo[HOPE] + m.emo[RELIEF] - m.emo[FEAR] - m.emo[DISTRESS]; };
        CHECK(happy(*odd, S_POCKETED) > happy(*plain, S_POCKETED) && happy(*odd, S_BOXED) < happy(*plain, S_BOXED), "it wants what all of them want");
        int born = 0;
        for (int i = 0; i < 1500; i++) born += g->make(0.7f, 1)->e.mind.contrary;
        CHECK(born > 15 && born < 110, "%d of 1500 are born that way", born);
        // ---- the pocket: some rage in there, a palm calms them
        for (auto* a : {odd.get(), plain.get()}) a->place = AT_POCKET;
        plain->e.mind.trait[CLAUSTRO] = plain->e.mind.trait[COWARD] = 1, plain->e.mind.belief[B_HAND_KIND] = 0;
        Actor* wild = plain.get();
        g->pocket.push_back(std::move(odd)), g->pocket.push_back(std::move(plain));
        int voices = 0;
        for (int i = 0; i < 60 * 40; i++) { Fx q; g->pocketLife(1.f / 60, q); voices += q.buzz > 0.2f; }
        const float mad = wild->e.mind.emo[PANIC];
        Touch palm;
        palm.role = Touch::Button, palm.button = B_POCKET, palm.t = 1;
        g->touches.push_back(palm);
        int after = 0;
        for (int i = 0; i < 60 * 15; i++) { Fx q; g->pocketLife(1.f / 60, q); after += q.buzz > 0.2f; }
        g->touches.clear();
        printf("pocket: %d noises, panic %.2f, under the palm %d noises, panic %.2f; %d of 1500 do not want to be shipped\n", voices, mad, after, wild->e.mind.emo[PANIC], born);
        CHECK(voices >= 4 && mad > 0.4f && after == 0, "nothing stirs in the pocket");
        // ---- the morning he goes: only with all of them, and only by his own hand
        g->home.actors.clear();
        run(*g, 0.5f);
        Touch bye;
        bye.id = 77, bye.fresh = false, bye.role = Touch::Button, bye.button = B_LEAVE;
        const int living = g->homeCount();
        g->touches.push_back(bye);
        for (int i = 0; i < 60 * 6 && g->phase != Phase::Leave; i++) run(*g, 1.f / 30);
        until(*g, Phase::Leave);
        CHECK(living == 0 && g->phase == Phase::Leave, "the door does not open");
    }
    if (part(9)) {   // the work itself: from the belt over the table on the tray, from the tray into the carton; whoever stands on the tray counts
        auto g = fresh(9);
        run(*g, 1);
        auto lay = [&](Actor& a, vec3 at, int zone) {
            a.held = true, g->held = {}, g->held.kind = 1, g->held.id = a.e.id, g->held.at = at + vec3{0, 0.06f, 0}, g->held.t = 1, g->held.zone = zone;
            g->factory.phys.bodies[size_t(a.body)].p = g->held.at, g->factory.phys.bodies[size_t(a.body)].v = {};
            Fx fx;
            // a finger over the place, and his eyes on it
            const vec3 to = at + (zone == Z_CARTON ? STAND * vec3{0, 0.04f, 0} : vec3{0, 0.034f, 0}), r = to - g->cam.pos;
            g->eye_.yaw = std::atan2(r.x, -r.z), g->eye_.pitch = std::asin(r.y / length(r)), g->stand(g->eye_);
            Touch t;
            t.id = 5, t.role = Touch::Grab, t.fresh = false, g->project(to, t.p), g->touches.push_back(t), g->held.finger = 5;
            g->release({}, fx), g->touches.clear(), run(*g, 0.7f);
        };
        auto first = [&](int place) { Actor* b = nullptr; for (auto& a : g->factory.actors) if (a->place == place && !a->e.dead && !a->held && (!b || a->e.score() > b->e.score())) b = a.get(); return b; };
        int put = 0, boxed = 0, inside = 0;
        for (; put < 8; put++) { Actor* a = first(AT_BELT); if (!a) break; lay(*a, TRAY, Z_TRAY); }
        for (auto& a : g->factory.actors) inside += !a->held && g->factory.penned(vec3{g->factory.foot(*a).x, 0.007f, g->factory.foot(*a).z});
        const int tray = g->trayCount();
        CHECK(put == 8 && tray >= 5 && std::abs(tray - inside) <= 1, "%d put on the tray, %d stand there, %d count", put, inside, tray);
        for (int i = 0; i < 5; i++) if (Actor* a = first(AT_TRAY)) lay(*a, STAND_AT, Z_CARTON), boxed++;
        CHECK(boxed >= 5 && g->packed() >= 3, "%d put into the carton, %d in there", boxed, g->packed());
        CHECK(g->factory.actors.size() < 30, "the belt runs on: %zu", g->factory.actors.size());
        printf("work: %d on the tray of %d, %d of %d in the carton\n", tray, put, g->packed(), boxed);
    }
    if (part(8)) {   // a weapon as a present is never given back; and out of the pocket everything can follow
        auto g = fresh(31);
        run(*g, 3);
        g->home.actors.clear();
        Stage& h = g->home;
        for (int i = 0; i < 3; i++) {
            auto a = std::make_unique<Actor>();
            a->e.birth(700 + i, 8100 + uint64_t(i), i, 0.5f), a->e.months = 12, a->place = AT_HOME;
            h.spawn(std::move(a), {-0.04f + 0.04f * float(i), 0.002f, 0}, 0);
        }
        g->pocket.clear();
        for (int i = 0; i < 2; i++) { auto a = std::make_unique<Actor>(); a->e.birth(710 + i, 8200 + uint64_t(i), i, 0.5f), a->e.months = 12; g->pocket.push_back(std::move(a)); }
        g->next_ = {}, g->go(Phase::Home);
        until(*g, Phase::Home);
        CHECK(g->phase == Phase::Home, "not at home: %d", int(g->phase));
        Actor& w = *h.actors[0];
        w.e.mind.belief[B_HAND_CRUEL] = 0.1f;
        const float before = w.e.mind.trust;
        Thing& k = h.put(Thing::Needle, h.foot(w) + vec3{0, 0.05f, 0.02f});
        const int id = k.id;
        Fx fx;
        g->give(id, w, fx);
        const float after = w.e.mind.trust;
        CHECK(after > before + 0.1f && w.gifted == id && w.item == id, "a weapon as a present: trust %.2f -> %.2f", before, after);
        Touch t;
        t.kind = 10, t.target = id, t.p0 = t.p = {0.9f, 0.5f};
        for (int i = 0; i < 180; i++) { Fx q; CHECK(!g->wrest(t, w, q), "it lets go without a pull"); }
        t.p.x += 0.02f;
        for (int i = 0; i < 120; i++) { Fx q; CHECK(!g->wrest(t, w, q), "it lets go for a little pull"); }
        const int arms = int(w.e.arm[0].usable()) + int(w.e.arm[1].usable());
        t.p.x += 0.33f;
        int n = 0;
        for (; n < 60 * 8; n++) { Fx q; if (g->wrest(t, w, q)) break; }
        printf("a present: trust %.2f -> %.2f, torn away after %.1f s, trust %.2f, arms %d -> %d\n", before, after, n / 60.0, w.e.mind.trust, arms, int(w.e.arm[0].usable()) + int(w.e.arm[1].usable()));
        CHECK(n > 60 && n < 60 * 8 && w.e.mind.trust < after - 0.4f && int(w.e.arm[0].usable()) + int(w.e.arm[1].usable()) == arms - 1 && w.gifted < 0, "it can be had for nothing");
        // ---- out of the pocket, into the hand; and from there to wherever he likes
        Touch out;
        out.id = 5, out.p = out.p0 = {1.0f, 0.5f};
        const size_t was = h.actors.size();
        g->outOfPocket(out, fx);
        CHECK(g->pocket.size() == 1 && h.actors.size() == was + 1 && g->held.kind == 1, "nothing comes out: %zu left, %zu here, held %d", g->pocket.size(), h.actors.size(), g->held.kind);
        if (Actor* x = g->held.kind == 1 ? h.find(g->held.id) : nullptr) { g->drop({}, fx), run(*g, 1); CHECK(!x->e.dead && (x->place == AT_HOME || x->place == AT_LOOSE), "it is not at home: dead %d, place %d", x->e.dead, int(x->place)); }
    }
    if (part(7)) {   // a census of the line and of the house: what do they do there, all in all?
        int total[2][will::DEED_COUNT] = {};
        for (int seed = 0; seed < 3; seed++) {
            auto g = fresh(20 + uint64_t(seed));
            run(*g, 4);
            for (int i = 0; i < 3; i++) if (size_t(i) < g->factory.actors.size()) { Actor& a = *g->factory.actors[g->factory.actors.size() - 1 - size_t(i)]; g->factory.putAt(a, vec3{0.05f + 0.05f * float(i), 0.02f, 0.05f}, 0), a.place = AT_LOOSE; }
            run(*g, 110);
            for (int d = 0; d < will::DEED_COUNT; d++) total[0][d] += g->factory.counts[d];
            g->house = 3, g->feeder = true, g->feederWhite = 30, g->feederBlack = 15, g->jarWhite = 50;
            for (int i = 0; i < 10; i++) g->moveIn(g->make(0.75f, 40 + 15 * i));
            g->next_ = {}, g->go(Phase::Home), until(*g, Phase::Home), run(*g, 1);
            for (int i = 0; i < 4; i++) g->home.put(i % 2 ? Thing::Block : Thing::Ball, {0.05f * float(i) - 0.08f, 0.03f, 0.02f});
            for (auto& a : g->home.actors) a->purse = {4.f * float(a->e.id % 3), 3}, a->e.fedDays = float(a->e.id % 3);
            run(*g, 100);
            for (auto& a : g->home.actors) for (Relation& r : a->e.mind.relations) if (r.owes < 0.1f && a->e.id % 2) r.owes = 0.8f;
            run(*g, 60);
            for (int d = 0; d < will::DEED_COUNT; d++) total[1][d] += g->home.counts[d];
        }
        for (int k = 0; k < 2; k++) {                     // other people (SHIFT) do 32 to 57 kinds in this time
            int kinds = 0;
            printf(k ? "house: " : "line: ");
            for (int d = 0; d < will::DEED_COUNT; d++) if (total[k][d]) printf("%s %d  ", will::name(will::Deed(d)), total[k][d]), kinds++;
            printf("\n");
            CHECK(kinds >= (k ? 28 : 10), "%d kinds of doings %s", kinds, k ? "at home" : "on the line");
        }
    }
    if (part(10)) {   // time goes on where nobody looks, and it is the same time whether another core does it or this one
        auto g = fresh(77);
        for (int i = 0; i < 6; i++) g->moveIn(g->make(0.75f, 40 + 15 * i));
        run(*g, 20);
        const double h = g->home.unseen_, p = g->pit.unseen_, f = g->factory.unseen_;
        CHECK(h > 17 && p > 17 && f < 0.1, "while he works: home %.1f, pit %.1f of 20 s", h, p);
        // from here twice: once by itself, once with the other core
        Bytes from;
        std::vector<state::Entry> li[2][3];
        g->together(), state::keep(*g, from);
        for (int other = 0; other < 2; other++) {
            CHECK(state::back(*g, from.data(), from.size()), "cannot go back");
            for (int i = 0; i < 300; i++) { Fx fx; view_ = {}; g->frame(1.f / 60, view_, fx, [](int) { return Mouth{}; }); if (other) g->aside(); }
            g->together();
            Stage* all[] = {&g->factory, &g->pit, &g->home};
            for (int k = 0; k < 3; k++) state::list(*all[k], li[other][k]);
        }
        for (int k = 0; k < 3; k++) CHECK(std::equal(li[0][k].begin(), li[0][k].end(), li[1][k].begin(), li[1][k].end(), [](auto& x, auto& y) { return x.sum == y.sum; }), "place %d: another core, another story", k);
        g->next_ = {}, g->go(Phase::Home), run(*g, 12);
        CHECK(g->factory.unseen_ > 6 && g->pit.unseen_ > p + 6, "while he is at home: works %.1f, pit %.1f", g->factory.unseen_, g->pit.unseen_ - p);
        printf("unseen: home %.1f s, pit %.1f s, works %.1f s; %.2f ms a step\n", h, g->pit.unseen_, g->factory.unseen_, double(g->sideMs()));
    }
    printf("game: %s\n", bad ? "FAILED" : "ok");
    return bad != 0;
}
