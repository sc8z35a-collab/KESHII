// What it takes the others to be after, what it expects to come of a thing, and what they have been to it all its life (534, 535, 592).
#include <cstdio>
#include <memory>
#define private public
#include "game/stage.h"
#undef private
#include "voices.h"
using namespace mind;
using namespace will;
constexpr float DESK_Y = -0.125f;
static int bad = 0;
#define CHECK(c, ...) do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static TilePool pool;
static int next_ = 1;
struct Scene {
    std::unique_ptr<Stage> now = std::make_unique<Stage>();
    std::vector<Actor*> k;
    Fx fx;
    Scene(int n, uint64_t seed) {
        Stage& s = *now;
        s.tiles = &pool, s.nextId = &next_, s.rng = Rng(seed), s.eye = {0, 0.34f, 0.46f}, s.build(PIT);
        for (int i = 0; i < n; i++) {
            auto a = std::make_unique<Actor>();
            a->e.birth(next_++, seed * 100 + uint64_t(i) * 17, 3, 0.5f), a->e.months = 24, a->place = AT_PIT;
            k.push_back(&s.spawn(std::move(a), {-0.05f + 0.07f * float(i), DESK_Y + 0.002f, 0}, 0));
        }
        run(1);
    }
    void run(float secs) { for (int i = 0; i < int(secs * 60); i++) { Fx f; now->fluids.clearFrame(), now->tick(1.f / 60, {}, f, nullptr); } }
    // it has been so to it, many times, and long ago: nothing of it is left in the feelings of today
    void past(int who, int of, Stim s) {
        Actor& a = *k[size_t(who)];
        Context c;
        c.dt = 1.f / 60, c.place = AT_PIT;
        for (int i = 0; i < 12; i++) { c.now = uint32_t(i) * 1000 + 500, now->feel(a, s, 1, k[size_t(of)]->e.id); for (int n = 0; n < 400; n++) a.e.mind.tick(c); }      // once a day, and each time it has its attention
        Relation& r = a.e.mind.relation(k[size_t(of)]->e.id);
        r.like = r.harm = r.help = r.fear = r.bond = 0, r.tHurt = 9999;
        a.e.mind.emo.fill(0), a.e.mind.mood.fill(0);
        for (Reads& q : a.reads_) q = {};
    }
    Offer weighed(int who, int of, Deed d) { Offer o; o.deed = d, o.who = k[size_t(of)]->e.id, o.at = now->foot(*k[size_t(of)]), o.value = 0.5f; now->weigh(*k[size_t(who)], o); return o; }
};
int main() {
    openAssets();
    // ---- 592: who was good and who was bad to it counts all its life, in both directions
    {
        Scene s(4, 7);
        s.past(0, 1, S_PUNCHED), s.past(0, 2, S_NURSED);
        const Offer foe = s.weighed(0, 1, D_HELP), friend_ = s.weighed(0, 2, D_HELP), other = s.weighed(0, 3, D_HELP), hit = s.weighed(0, 2, D_FIGHT), hitOther = s.weighed(0, 3, D_FIGHT);
        printf("  thinks of the one who beat it once %.2f, of the one who nursed it %.2f, of a third one %.2f; what keeps it from hitting: %.2f, a third one %.2f\n", foe.like, friend_.like, other.like, hit.veto, hitOther.veto);
        CHECK(foe.like < other.like - 0.05f && friend_.like > other.like + 0.05f, "the past does not count");
        CHECK(hit.veto > hitOther.veto + 0.2f, "it would hit the one who has always been good to it");
    }
    // ---- 535: it goes by what it knows, never by what goes on in his head
    {
        Scene s(4, 11);
        Actor &a = *s.k[0], &b = *s.k[1];
        const Reads before = s.now->mindOf(a, b.e.id);
        b.will.now.deed = D_ROB, b.will.now.who = a.e.id, b.will.busy = true;
        for (Reads& q : a.reads_) q = {};
        const Reads same = s.now->mindOf(a, b.e.id);
        for (size_t i = 0; i < Reads::AIMS; i++) CHECK(std::fabs(before.aim[i] - same.aim[i]) < 1e-4f, "it reads his mind: %d %.3f %.3f", int(i), before.aim[i], same.aim[i]);
        b.will = {};
        s.past(0, 1, S_ROBBED), s.past(0, 2, S_NURSED), s.past(0, 3, S_PUNCHED);
        const Reads thief = s.now->mindOf(a, b.e.id), nurse = s.now->mindOf(a, s.k[2]->e.id), brute = s.now->mindOf(a, s.k[3]->e.id);
        CHECK(a.e.mind.annals.history(s.k[2]->e.id) > 0.2f, "it does not remember who nursed it");
        printf("  the thief will rob %.2f (before %.2f), the kind one will help %.2f, the brute will harm %.2f\n", thief.aim[Reads::Rob], before.aim[Reads::Rob], nurse.aim[Reads::Help], brute.aim[Reads::Harm]);
        CHECK(thief.aim[Reads::Rob] > before.aim[Reads::Rob] + 0.15f, "it has learnt nothing of the thief");
        CHECK(nurse.aim[Reads::Help] > brute.aim[Reads::Help] + 0.15f && brute.aim[Reads::Harm] > nurse.aim[Reads::Harm] + 0.15f, "it cannot tell the two apart");
        // the one it trusts hits it: that is a shock, and from then on it sees him with other eyes
        const int was = s.now->readWrong_;
        const float trusted = s.now->mindOf(a, s.k[2]->e.id).aim[Reads::Harm];
        for (int i = 0; i < 4; i++) s.now->feel(a, S_STABBED, 1, s.k[2]->e.id), s.now->lived_ += 0.1;
        CHECK(s.now->readWrong_ > was && a.gasp.who == s.k[2]->e.id, "it is not surprised");
        Context c;
        c.dt = 1.f / 60, c.place = AT_PIT, c.now = 12500;
        for (int i = 0; i < 120; i++) a.e.mind.tick(c);
        for (Reads& q : a.reads_) q.at = -1e9;
        const float now = s.now->mindOf(a, s.k[2]->e.id).aim[Reads::Harm];
        printf("  the kind one stabs it: expects harm of him %.2f -> %.2f\n", trusted, now);
        CHECK(now > trusted + 0.05f, "it has not changed its mind about him");
    }
    // ---- 534: it expects something of what it does; what it has lived through decides that, and the less a thing was expected the more is learnt
    {
        Scene s(3, 13);
        Actor& a = *s.k[0];
        s.past(0, 1, S_NURSED), s.past(0, 2, S_PUNCHED);
        Offer kind = s.weighed(0, 1, D_HELP), brute = s.weighed(0, 2, D_HELP);
        s.now->imagines(a, kind), s.now->imagines(a, brute);
        printf("  helping the kind one: expects %.2f (his part %.2f); the brute: %.2f (%.2f)\n", kind.guess, kind.react, brute.guess, brute.react);
        CHECK(kind.react > brute.react && kind.guess > brute.guess, "it expects the same of both");
        auto learns = [&](float guess) {
            Will w;
            w.now = kind, w.now.guess = guess, w.now.sure = 0.8f;
            w.finish(a.e.mind, -0.8f);
            return std::pair{w.skill.expects(D_HELP, kind.who, kind.place, kind.how), w.wonder};
        };
        const auto [dull, small] = learns(-0.8f);
        const auto [shock, great] = learns(0.8f);
        printf("  it fails: as expected %.3f (wonder %.2f), against all expectation %.3f (wonder %.2f)\n", dull, small, shock, great);
        CHECK(std::fabs(small) < 0.05f && great < -0.9f && shock < dull, "a surprise teaches nothing");
        a.will.wonder = -0.9f, a.gaspT = 1e3f;
        const int n = s.now->astonished_;
        s.now->surprised(a, 1.f / 60, s.fx);
        CHECK(s.now->astonished_ > n && a.wear == Mien::Shocked, "nothing is to be seen of it");
    }
    // ---- and in everyday life it is used
    {
        Scene s(6, 17);
        s.run(90);
        printf("  90 s, six of them: thought through %d, taken by surprise %d, judged rightly %d, wrongly %d\n", s.now->minded_too_, s.now->astonished_, s.now->readRight_, s.now->readWrong_);
        CHECK(s.now->minded_too_ > 30, "nobody thinks ahead");
    }
    printf("marks: %s\n", bad ? "FAILED" : "ok");
    return bad != 0;
}
