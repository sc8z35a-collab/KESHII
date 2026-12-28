// The mind under normal use and under storms of simultaneous events.
#include <cstdio>
#include <map>

#include "sim/mind.h"
using namespace mind;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d %s | ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); printf("\n"); } } while (0)

static Context calm() { Context c; c.dt = 1.f / 60; c.place = AT_BELT; return c; }
static void run(Mind& m, Context c, float seconds) {
    for (int i = 0; i < int(seconds * 60); i++) m.tick(c);
}

// Hundreds of events in one frame, for a long time, in every combination: no NaN, no runaway, no flicker, full recovery.
static void storm() {
    for (uint64_t seed = 1; seed <= 24; seed++) {
        Mind m;
        m.birth(seed, seed % 6 == 0);
        Context c = calm();
        Rng r(seed);
        run(m, c, 2);
        int flips = 0, switches = 0;
        Flow last = m.traffic.flow();
        Stim lastFocus = S_NONE;
        const int N = 20 * 60;
        for (int i = 0; i < N; i++) {
            int n = 1 + r.below(60);
            for (int k = 0; k < n; k++) {
                Event e;
                e.type = Stim(1 + r.below(STIM_COUNT - 1));
                e.strength = r.f();
                e.source = r.below(4) ? -1 : r.below(200);
                e.part = Part(r.below(PART_COUNT));
                m.feel(e);
            }
            m.tick(c);
            if (!m.sane()) { CHECK(false, "seed %d frame %d", int(seed), i); return; }
            if (m.traffic.flow() != last) flips++, last = m.traffic.flow();
            if (m.traffic.focus().ev.type != lastFocus) switches++, lastFocus = m.traffic.focus().ev.type;
        }
        CHECK(flips < 40, "seed %d: protective state changed %d times in 20 s", int(seed), flips);
        CHECK(switches < 20 * 8, "seed %d: attention jumped %d times in 20 s", int(seed), switches);
        CHECK(m.relations.size() <= 40, "%zu", m.relations.size());
        CHECK(m.traffic.flow() != Flow::Clear, "seed %d: a storm must be felt", int(seed));
        run(m, c, 120);
        CHECK(m.traffic.load() < 0.05f && m.traffic.waiting() == 0, "seed %d load %f waiting %d", int(seed), m.traffic.load(), m.traffic.waiting());
        CHECK(m.arousal() < 0.45f, "seed %d still at %.2f", int(seed), m.arousal());
    }
}

// Broken input must not poison anything.
static void garbage() {
    Mind m;
    m.birth(5, false);
    Context c = calm();
    Event e;
    e.type = S_CUT;
    for (float s : {NAN, INFINITY, -INFINITY, -3.f, 1e30f}) e.strength = s, m.feel(e);
    e.type = Stim(250), e.strength = 1, m.feel(e);
    c.dt = 5;
    run(m, c, 1);
    CHECK(m.sane(), "garbage in");
}

// The same single event has its full effect with and without unrelated noise around it.
static void important_gets_through() {
    int heard = 0;
    for (uint64_t s = 0; s < 40; s++) {
        Mind m;
        m.birth(100 + s, false);
        Context c = calm();
        for (int i = 0; i < 600; i++) {
            for (int k = 0; k < 12; k++) m.feel(Stim(k % 2 ? S_NOISE : S_HAND_NEAR), 0.6f);
            if (i == 300) m.feel(S_BOXED, 1);
            m.tick(c);
            if (m.traffic.focus().ev.type == S_BOXED) { heard++; break; }
        }
    }
    CHECK(heard >= 38, "being boxed was noticed by %d of 40", heard);
}

// Population-level behaviour asked for in the requirements.
static void order_of_dread() {
    struct R { Stim s; double v; } list[] = {{S_SCISSORS_NEAR, 0}, {S_PRESS_NEAR, 0}, {S_CHUTE_NEAR, 0}, {S_LIFT, 0}, {S_SEALED, 0}};
    for (auto& r : list)
        for (uint64_t s = 0; s < 400; s++) {
            Mind m;
            m.birth(1000 + s, s % 8 == 0);
            Context c = calm();
            c.held = true;
            run(m, c, 0.5f);
            float peak = 0;
            for (int i = 0; i < 240; i++) {
                if (i % 20 == 0) m.feel(r.s, 1);
                m.tick(c);
                peak = std::max(peak, m.emo[FEAR] + m.emo[PANIC] + 0.8f * m.emo[DESPAIR]);
            }
            r.v += peak / 400;
        }
    printf("  dread: scissors %.3f > recycling %.3f > pit %.3f > inspection %.3f > shipping %.3f\n", list[0].v, list[1].v, list[2].v, list[3].v, list[4].v);
    for (int i = 0; i < 4; i++) CHECK(list[i].v > list[i + 1].v + 0.01, "order at %d", i);
}

static void resistance_spread() {
    int frantic = 0, limp = 0;
    double sum = 0;
    const int N = 400;
    for (uint64_t s = 0; s < uint64_t(N); s++) {
        Mind m;
        m.birth(5000 + s, false);
        Context c = calm();
        // some have been through a lot before they reach the press
        int history = int(s % 4);
        c.place = AT_PIT;
        for (int d = 0; d < history * 25; d++) {
            m.feel(S_PIT_ARRIVE, 0.6f);
            run(m, c, 0.4f);
            m.night(c);
        }
        c.held = true;
        float peak = 0;
        for (int i = 0; i < 180; i++) {
            if (i % 15 == 0) m.feel(S_PRESS_NEAR, 1);
            m.tick(c);
            peak = std::max(peak, m.resistance());
        }
        sum += peak;
        frantic += peak > 0.7f, limp += peak < 0.15f;
    }
    printf("  resistance at the press: mean %.2f, frantic %d%%, limp %d%%\n", sum / N, frantic * 100 / N, limp * 100 / N);
    CHECK(frantic > N / 6, "frantic %d", frantic);
    CHECK(limp > N / 14, "limp %d", limp);
}

static void ships_make_happy_and_strokes_teach() {
    double joy = 0, fear0 = 0, fear1 = 0;
    for (uint64_t s = 0; s < 200; s++) {
        Mind m;
        m.birth(9000 + s, false);
        Context c = calm();
        m.feel(S_SHIP_HINT, 1);
        float j = 0;
        for (int i = 0; i < 90; i++) m.tick(c), j = std::max(j, m.emo[JOY] + m.emo[HOPE]);
        joy += j / 200;
        auto dread = [&] {
            float f = 0;
            Context h = c;
            for (int i = 0; i < 120; i++) h.handDistance = 0.05f, m.tick(h), f = std::max(f, m.emo[FEAR]);
            return f;
        };
        run(m, c, 60);
        fear0 += dread() / 200;
        for (int k = 0; k < 60; k++) {
            m.feel(S_HAND_NEAR, 0.3f), m.feel(S_STROKE, 1);
            run(m, c, 2);
        }
        run(m, c, 60);
        fear1 += dread() / 200;
    }
    printf("  ship hint joy+hope %.2f; fear of a nearing hand %.3f -> %.3f after kind handling\n", joy, fear0, fear1);
    CHECK(joy > 0.35, "%.2f", joy);
    CHECK(fear1 < fear0 * 0.7, "%.3f -> %.3f", fear0, fear1);
}

static void quiet_ones_snap() {
    int snapped = 0;
    double before = 0, after = 0;
    for (uint64_t s = 0; s < 100; s++) {
        Mind m;
        m.birth(70000 + s, true);
        Context c = calm();
        for (int k = 0; k < 8; k++) m.feel(S_MOCKED, 1, 7), m.feel(S_SLEEVE_OFF, 1), run(m, c, 1.5f);
        before += m.show(ANGER) + m.show(RAGE);
        m.feel(S_CHUTE_DROP, 1);
        run(m, c, 0.5f);
        c.place = AT_PIT;
        m.feel(S_PIT_ARRIVE, 1);
        run(m, c, 2.5f);
        snapped += m.snapped;
        after += m.show(ANGER) + m.show(RAGE);
    }
    printf("  quiet ones: shown anger %.2f in the factory, %.2f in the pit\n", before / 100, after / 100);
    CHECK(snapped == 100, "%d", snapped);
    CHECK(after > before * 1.8, "%.2f %.2f", before, after);
}

static void social_takes_years() {
    Mind a;
    a.birth(3, false);
    Context c = calm();
    c.place = AT_HOME;
    float at[4];
    int k = 0;
    for (int day = 0; day <= 60 * 30; day++) {
        c.months = float(day) / 30;
        a.night(c);
        if (day == 30 || day == 360 || day == 900 || day == 1800) at[k++] = a.social;
    }
    printf("  social skill after 1/12/30/60 months: %.3f %.3f %.3f %.3f\n", at[0], at[1], at[2], at[3]);
    CHECK(at[1] < 0.1f && at[2] > at[1] * 2 && at[3] > 0.35f, "development");
}

int main() {
    storm();
    garbage();
    important_gets_through();
    order_of_dread();
    resistance_spread();
    ships_make_happy_and_strokes_teach();
    quiet_ones_snap();
    social_takes_years();
    printf("mind: %s\n", fails ? "FAILED" : "ok");
    return fails != 0;
}
