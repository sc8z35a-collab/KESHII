// The laws, held against what has been measured. Every line: what it is, what comes out, what it should be, how far it may be off.
#include <cmath>
#include <cstdio>

#include "sim/nature.h"
using namespace nature;
using namespace phys;

static int fails = 0, looked = 0;
static void is(const char* what, float got, float want, float off) {
    looked++;
    const bool ok = std::fabs(got - want) <= off * std::fabs(want) + 1e-12f;
    if (!ok) fails++;
    if (!ok) printf("FAIL %s: %g, measured %g\n", what, double(got), double(want));
}
static void holds(const char* what, bool ok) { looked++; if (!ok) fails++, printf("FAIL %s\n", what); }

int main(int argc, char**) {
    // ---- in the air
    is("rain drop of 2 mm falls at", terminal(0.001f, 998), 6.5f, 0.08f);
    is("drizzle of 0.5 mm", terminal(0.00025f, 998), 2.06f, 0.10f);
    is("fog of 20 um", terminal(0.00001f, 998), 0.012f, 0.10f);
    is("drag of a ball at Re 100", dragged(100), 1.09f, 0.05f);
    {   // a drop shot sideways: no energy out of nothing, and it slows down
        vec3 v{3, 0, 0};
        for (int i = 0; i < 240; i++) { const float was = length(v); v += airDrag(v, 0.0004f, 1060) * (1 / 240.f); if (length(v) > was) fails++; }
        holds("a small drop is braked by the air", length(v) < 1.6f && length(v) > 0.2f);
    }
    is("wind of 20 m/s on 0.0021 m2", windForce(20, 0.0021f), 0.58f, 0.03f);
    // ---- touch
    is("rubber on dry steel", friction(M_RUBBER, M_METAL), 0.78f, 0.05f);
    is("steel on steel", friction(M_METAL, M_METAL), 0.45f, 0.30f);
    is("wood on wood", friction(M_WOOD, M_WOOD), 0.45f, 0.25f);
    holds("wet steel is slippery, wet concrete less so", friction(M_RUBBER, M_METAL, {1, 0}) < 0.55f * friction(M_RUBBER, M_METAL) && friction(M_RUBBER, M_CONCRETE, {1, 0}) > 0.6f * friction(M_RUBBER, M_CONCRETE));
    holds("blood is more slippery than water", friction(M_RUBBER, M_METAL, {0, 1}) < friction(M_RUBBER, M_METAL, {1, 0}));
    holds("the harder it strikes, the less comes back", rebound(M_RUBBER, M_CONCRETE, 5) < rebound(M_RUBBER, M_CONCRETE, 0.5f) && rebound(M_RUBBER, M_CONCRETE, 0.01f) < 0.05f);
    {
        const Blow a = blow(M_RUBBER, M_CONCRETE, 0.045f, 3.8f, 0.004f), b = blow(M_RUBBER, M_MAT, 0.045f, 3.8f, 0.004f);      // from a table 75 cm high
        is("energy of a fall from 74 cm", a.energy, 0.325f, 0.01f);
        holds("it takes a few thousandths of a second", a.time > 0.0008f && a.time < 0.012f);
        is("momentum is force times time", a.force * a.time * 0.55f, 2 * 0.045f * 3.8f, 0.05f);
        holds("on a mat it is softer", b.force < 0.6f * a.force && b.stress < 0.5f * a.stress);
    }
    // ---- strength
    Strength s;
    is("weight of an eraser", s.weight(), 0.441f, 0.01f);
    holds("it can push one of its own kind, but not five", shifts(s.push(), 0.045f, 0.78f) > 0 && shifts(s.push(), 0.225f, 0.78f) <= 0);
    holds("on wet steel its feet slip before its arms give out", spring(s, {1, 0.3f, 0}, 0.2f).x < 0.5f * spring(s, {1, 0.3f, 0}, 0.8f).x);
    holds("it gets up a ramp and not up a wall without a hold", climbs(s, 0.8f, 0.5f) > 1 && climbs({0.045f, 0.3f, 1}, 0.2f, 1.57f) < 1);
    // ---- liquids
    is("capillary length of water", capillary(of(WATER)), 0.00273f, 0.02f);
    is("puddle of water on wax", puddle(of(WATER), 1.85f), 0.0043f, 0.06f);
    is("drop off a tap of 4 mm", std::cbrt(hangs(of(WATER), 0.002f) * 3 / (4 * 3.14159f)), 0.00239f, 0.12f);
    is("out of a tank 1 m deep", outflow(998 * G, of(WATER)), 4.43f, 0.04f);
    is("blood, fast", thickness(BLOOD, 500), 0.0042f, 0.15f);
    is("blood, slow", thickness(BLOOD, 1), 0.017f, 0.35f);
    is("vein of 1 mm, 10 cm, 1 kPa", pipe(1000, 0.0005f, 0.1f, 0.0035f) * 1e6f, 0.0701f, 0.02f);
    is("a jet of 1 mm breaks after", breaksAfter(of(WATER), 0.001f, 0.0005f), 0.0100f, 0.25f);
    is("a 3 mm drop at 1 m/s spreads", spread(of(WATER), 0.001f, 1, 0.0015f, 1.4f), 2.9f, 0.25f);
    is("a blood drop from 1 m marks", 2 * 0.0018f * spread(of(BLOOD), 0.0042f, 4.0f, 0.0018f, 1.2f) * 1000, 14.f, 0.25f);
    holds("rain bursts on concrete, a tear set down does not", splash(of(WATER), 0.001f, 6, 6, 0.001f, 1e-4f).n > 0 && splash(of(TEARS), 0.0013f, 0.3f, 0.3f, 0.0006f, 1e-5f).n == 0);
    {
        const Crown c = splash(of(BLOOD), 0.004f, 5, 5, 0.002f, 1e-4f);
        holds("no more flies up than came down", c.n * std::pow(c.r / 0.002f, 3.f) < 0.65f);
    }
    is("film of water 0.1 mm down a wall", runs(of(WATER), 0.001f, 1e-4f, 1.5708f), 0.0326f, 0.03f);
    is("paper sucks up in 1 s", soaks(of(WATER), 0.001f, 3e-6f, 1.1f, 1), 0.0070f, 0.30f);
    is("sand of 0.2 mm sinks", sinks(0.0001f, 2650, of(WATER), 0.001f), 0.025f, 0.30f);
    holds("an eraser goes down in water, cork comes up", floats(1350, 998) > 0 && floats(240, 998) < 0);
    // ---- vapour and heat
    is("vapour pressure at 20", vapour(20), 2339, 0.01f);
    is("vapour pressure at 100", vapour(100), 101325, 0.03f);
    is("a wet table at 20, half humid", dries(20, 0.5f, 0) * 3600, 0.11f, 0.35f);                         // kg per m2 and hour
    holds("warm and windy dries faster", dries(40, 0.5f, 2) > 4 * dries(20, 0.5f, 0));
    is("air and radiation at 60", exchange(60, 20, 0.05f, 0, 0.93f), 14, 0.20f);
    is("touching steel at 60 with a warm body", touching(of(M_FLESH), 34, of(M_METAL), 60), 57.6f, 0.03f);
    holds("wood at 60 feels cooler", touching(of(M_FLESH), 34, of(M_WOOD), 60) < 45);
    holds("55 degrees: nothing after a second, a blister within the minute", burn(55, 1) < 0.2f && burn(55, 60) > 1);
    holds("70 degrees: at once", burn(70, 1) > 10);
    // ---- gases
    is("air at 20", density(Air{28.96f, 20}), 1.204f, 0.01f);
    is("steam at 100", density(Air{18.02f, 100}), 0.588f, 0.01f);
    {
        Cloud c{{}, {0.5f, 0, 0}, 0.003f, 1};
        float far = 0;
        for (int i = 0; i < 240; i++) drifts(c, FART, {}, 1 / 120.f), far = std::max(far, c.p.x);
        if (argc > 1) printf("%g m far, share %g, %g m up, %g m wide\n", double(far), double(c.share), double(c.p.y), double(c.r));
        holds("what they let go stays near, thins and rises", far < 0.12f && c.share < 0.05f && c.p.y > 0.002f && c.r > 0.015f);
        Cloud w{{}, {}, 0.004f, 1};
        for (int i = 0; i < 120; i++) drifts(w, STEAM, {0.5f, 0, 0}, 1 / 120.f);
        holds("the wind takes it along", w.p.x > 0.3f);
    }
    is("a fan of 30 cm at 3 m", jet(6, 0.3f, 3), 3.72f, 0.05f);
    // ---- waves, bubbles, paper, cold, edges
    is("the slowest ripple on water", ripple(of(WATER), 0.0171f), 0.232f, 0.02f);
    is("a wave of 1 m", ripple(of(WATER), 1), 1.25f, 0.02f);
    is("inside a soap bubble of 1 mm", bubble(of(SOAP), 0.001f), 4 * of(SOAP).tension / 0.001f, 0.001f);
    is("a hand's breadth of blood", column(of(BLOOD), 0.024f), 249, 0.02f);
    holds("soaked paper keeps a tenth of its strength", paper(1) < 0.12f && paper(0) > 0.99f);
    is("soft vinyl at freezing point", stiffens(0), 2.3f, 0.15f);
    holds("round an edge the deep sounds come, the high ones do not", shaded(0.05f, 100) > 2.5f * shaded(0.05f, 5000));
    is("a clap across the yard, 34 m", late(34.3f), 0.1f, 0.01f);
    is("over a candle of 80 W, 0.3 m up", plume(80, 0.3f), 1.2f, 0.25f);
    printf("%d laws looked at, %d wrong\n", looked, fails);
    return fails != 0;
}
