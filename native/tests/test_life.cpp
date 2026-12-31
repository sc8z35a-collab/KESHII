// Life span, healing, starvation, illness: the biological ground rules.
#include <cstdio>

#include "why.h"
#include "sim/eraser.h"
using namespace mind;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d %s | ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); printf("\n"); } } while (0)

struct Life { float years, healthy; bool demented; float grey; };
static Life live(uint64_t seed, float white, float black, float filth, Place place) {
    Eraser e;
    e.birth(1, seed, 0, 0.6f);
    while (!e.dead) {
        e.night(place, filth, white, black, 5);
        if (!e.mind.sane()) { CHECK(false, "seed %d", int(seed)); break; }
        if (e.age > 10 * rules::YEAR) break;
    }
    return {e.age / rules::YEAR, std::min(e.healthy, e.age) / rules::YEAR, e.demented, 0};
}
int main() {
    float a = 0, b = 0, h = 0, hiA = 0, hiB = 0, hiH = 0;
    int demA = 0, demB = 0;
    const int N = 60;
    for (int i = 0; i < N; i++) {
        Life u = live(100 + uint64_t(i), 0, 0, 0.2f, AT_HOME), f = live(100 + uint64_t(i), rules::MEAL_ML, 0, 0.05f, AT_HOME);
        a += u.years / N, b += f.years / N, h += f.healthy / N;
        hiA = std::max(hiA, u.years), hiB = std::max(hiB, f.years), hiH = std::max(hiH, f.healthy);
        demA += u.demented, demB += f.demented;
    }
    printf("  life unfed %.2f y (max %.2f), fed %.2f y (max %.2f), healthy years when fed %.2f (max %.2f), dementia %d%% / %d%%\n", a, hiA, b, hiB, h, hiH, demA * 100 / N, demB * 100 / N);
    CHECK(hiA <= 4.02f && a > 3.7f, "unfed life");
    CHECK(hiB <= 6.51f && hiB > 6.2f && b > 5.5f, "fed life");
    CHECK(hiH <= 4.01f && h > 3.2f, "healthy years");
    CHECK(demA > N / 3 && demB < demA * 0.7f, "dementia is common in old age, less so when well fed: %d %d", demA, demB);

    // Pit life goes on whatever happens; nothing but age or injury ends it.
    Life p = live(7, 0, 0, 1, AT_PIT);
    CHECK(p.years > 3.5f, "pit %.2f", p.years);

    // Regrowth: only on crumbs, one to ten months, graphite turns it grey.
    for (int sz = 0; sz < 3; sz++) {
        Severed s;
        Eraser e, starving, blackFed;
        for (Eraser* x : {&e, &starving, &blackFed}) {
            x->birth(1, 42, 0, 0.9f);
            x->nick = {}, x->measure();
            float v0 = x->volume;
            if (sz == 0) CHECK(x->cut({0.6f, 0.8f, 0}, 62.5f, 1, s), "corner");
            if (sz == 1) CHECK(x->cut({0, -1, 0}, -9, 1, s), "base");
            if (sz == 2) CHECK(x->severArm(0, 0.3f, s), "arm");
            CHECK(x->volume <= v0, "lost");
        }
        int days = 0;
        auto whole = [&](const Eraser& x) { return sz == 2 ? x.arm[0].usable() : x.wound[0].d >= x.wound[0].full - 0.75f; };
        for (; days < 500 && !whole(e); days++) e.night(AT_HOME, 0.05f, rules::MEAL_ML, 0, 3);
        for (int d = 0; d < 330; d++) starving.night(AT_HOME, 0.05f, 0, 0, 3), blackFed.night(AT_HOME, 0.05f, 0, rules::MEAL_ML, 3);
        float grey = sz == 2 ? blackFed.arm[0].grey : blackFed.wound[0].grey;
        printf("  regrowth of %s: %d days; starving regrown: %d; on graphite grey %.2f\n", sz == 0 ? "a corner" : sz == 1 ? "the base" : "an arm", days, int(whole(starving)), grey);
        CHECK(days >= 28 && days <= 330, "%d", days);
        CHECK(!whole(starving), "no regrowth without food");
        CHECK(grey > 0.6f, "%.2f", grey);
    }

    // How much can go before it dies: a fifth to a third of the body.
    int survive20 = 0, survive36 = 0;
    for (int i = 0; i < 200; i++) {
        for (int k = 0; k < 2; k++) {
            Eraser e;
            e.birth(1, 900 + uint64_t(i), 0, 0.9f);
            e.nick = {}, e.measure();
            Severed s;
            e.cut({0, -1, 0}, k ? -70 * 0.38f : -70 * 0.18f, 0.5f, s);
            for (int t = 0; t < 60 * 60 && !e.dead; t++) e.bleed(1.f / 60);
            (k ? survive36 : survive20) += !e.dead && e.doom() < 1;
        }
    }
    printf("  survive losing 18%%: %d of 200, 38%%: %d of 200\n", survive20, survive36);
    CHECK(survive20 > 170 && survive36 == 0, "%d %d", survive20, survive36);

    // Quality spread of a day's production.
    int bad = 0, good = 0;
    for (int i = 0; i < 1000; i++) {
        Eraser e;
        e.birth(i, 31 + uint64_t(i) * 977, 0, 0.6f);
        bad += e.score() < 0.4f, good += e.score() > 0.75f;
    }
    printf("  production: %d%% poor, %d%% excellent\n", bad / 10, good / 10);
    CHECK(bad > 100 && bad < 350 && good > 100 && good < 400, "%d %d", bad, good);
    printf("life: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
