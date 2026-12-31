// The ways of their own (REQUIREMENTS 541-556): every one of them comes up by itself where it is strong, none where it is absent, and none of it runs away.
//   t_ways [minutes] [seed]
#include <cstdio>
#include <memory>
#define private public
#include "game/stage.h"
#undef private
#include "voices.h"
using namespace mind;
using will::Mark;
static int bad = 0;
#define CHECK(c, ...) do { if (!(c)) { bad++, printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)
int main(int argc, char** argv) {
    openAssets();
    const float minutes = argc > 1 ? float(atof(argv[1])) : 12;
    const int only = argc > 3 ? atoi(argv[3]) : -1;
    const uint64_t seed = argc > 2 ? strtoull(argv[2], nullptr, 10) : 1;
    TilePool pool;
    auto voices = std::make_unique<Voices>();
    CHECK(voices->open(), "no voices");
    int next = 1, regrets = 0, sum[24] = {};
    for (int p = 0; p < 3; p++) {                  // at home; the same, and nobody has ways of his own; the pit
        if (only >= 0 && p != only) continue;
        Stage s;
        s.tiles = &pool, s.nextId = &next, s.rng = Rng(500 + seed * 31 + uint64_t(p)), s.eye = {0, 0.15f, 0.5f}, voices->give(s);
        const int site = p == 2 ? PIT : HOME;
        if (site == HOME) s.buildHome(2, false); else s.build(site);
        for (int i = 0; i < 10; i++) {
            auto a = std::make_unique<Actor>();
            a->e.birth(next++, 8100 + seed * 7919 + uint64_t(i + p * 41) * 131, i, 0.6f);
            a->e.months = 24, a->e.mind.social = 0.5f, a->place = site == HOME ? AT_HOME : AT_PIT, a->purse = {0.3f, 0.6f};
            a->e.mind.trust = i & 1 ? 0.f : 0.3f;
            s.spawn(std::move(a), {-0.20f + 0.042f * float(i), site == HOME ? s.plan().level(0) : 0, site == HOME ? 0.02f : -0.2f}, 0.6f * float(i % 5 - 2));
        }
        for (int i = 0; i < 10; i++) {
            Actor &a = *s.actors[size_t(i)], &o = *s.actors[size_t(i ^ 1)];
            s.character(a), a.will.made = true;
            a.will.mark.fill(0);
            if (p != 1) for (int k = 0; k < 4; k++) a.will.mark[size_t((i * 4 + k) % will::MARKS)] = 0.9f;
            Relation& r = a.e.mind.relation(o.e.id);
            if (i < 8) r.like = 0.6f, r.bond = 0.55f, r.known = 1;
        }
        Hand h;
        const int steps = int(minutes * 60 * 60);
        for (int n = 0; n < steps; n++) {
            Fx fx;
            const float t = float(n) / 60;
            h.there = std::fmod(t, 60.f) < 30, h.p = s.shoulder(*s.actors[size_t(int(t / 60) % 10)]) + vec3{0, 0.06f, 0.16f};
            s.fluids.clearFrame(), s.tick(1.f / 60, h, fx, nullptr);
            if (n == steps / 3) for (int i = 0; i + 1 < 10; i++) { Actor &a = *s.actors[size_t(i)], &o = *s.actors[size_t(i + 1)]; a.e.mind.vexed(-1, 0.6f); if (i % 3 == 0) s.rumoured(o, o.e.id, a.e.id, says::News::Thief); }
            if (n == steps / 2) {      // one of the first pair dies, while the other runs away
                Actor &a = *s.actors[0], &o = *s.actors[1];
                a.e.mind.trait[EMPATHY] = 0.6f, a.fled = 1, s.kill(o, fx), a.fled = -1;
            }
        }
        const int got[] = {s.hidden_, s.leaked_, s.mixed_, s.grave_, s.paid_, s.decided_, s.explained_, s.excused_, s.claimed_, s.unsettled_, s.vented_, s.rued_, s.tested_, s.failed_test_, s.smeared_, s.passedOn_, s.denied_, s.askedWho_, s.greeted_, s.alone_, s.regretted_, s.confessed_, s.shunned_, s.silences_};
        static const char* NAME[] = {"hides", "leaks", "mixed", "grave", "pays", "decided", "explains", "excuses", "corner", "unsettled", "vents", "rues", "tests", "failed test", "smeared", "passed on", "denies", "asks who", "greeting", "alone", "regrets", "confesses", "shuns", "silent"};
        printf("%s:", p == 0 ? "home" : p == 1 ? "nobody has any" : "pit");
        for (int i = 0; i < 24; i++) { if (got[i]) printf(" %s %d", NAME[i], got[i]); if (p != 1) sum[i] += got[i]; }
        printf("   | said %d; slips %d, of these with a reason %d\n", s.uttered[int(Move::Ways)] + s.uttered[int(Move::Pet)], s.slips.all(), s.slips.mixed);
        if (p == 1) CHECK(!s.hidden_ && !s.paid_ && !s.excused_ && !s.claimed_ && !s.vented_ && !s.tested_ && !s.greeted_ && !s.silences_, "ways without the mark");
        else CHECK(s.grave_ < 10 * minutes / 3 && s.vented_ < 10 * minutes / 3 && s.tested_ < 10 * minutes / 3, "too much of it");
        regrets += int(s.actors[0]->ways.regrets.size());
        CHECK(s.actors[0]->ways.regrets.size() <= 2, "regrets without end");
    }
    CHECK(regrets > 0, "nobody regrets");
    for (int i : {0, 1, 2, 3, 5, 10, 12, 18, 20, 23}) CHECK(sum[i] > 0, "way %d never came up", i);
    printf(bad ? "%d FAILED\n" : "ok\n", bad);
    return bad != 0;
}
