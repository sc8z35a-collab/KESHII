// Why one of them does what it does: every decision with what weighed for it and against it, and what came next. WHY=<number> or WHY=all;
// WHY=sum: at the end, for every deed, how often it was open to them, how often it was chosen, and how much it fell short of what was chosen instead.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "sim/will.h"

inline int whyWho() { static const int w = getenv("WHY") ? (getenv("WHY")[0] == 'a' ? -2 : getenv("WHY")[0] == 's' ? -3 : atoi(getenv("WHY"))) : -1; return w; }
inline void tellWhy(const will::Will& w, const mind::Mind& m, const std::vector<will::Offer>& all) {
    using namespace will;
    if (whyWho() == -3) {
        static struct Sum { int open[DEED_COUNT] = {}, taken[DEED_COUNT] = {}, n = 0; double lag[DEED_COUNT] = {}; float least[DEED_COUNT]; Sum() { for (float& x : least) x = 9; }
            ~Sum() { printf("SUM %d decisions\n", n); for (int d = 0; d < DEED_COUNT; d++) if (open[d]) printf("  SUM %-10s open %5d chosen %4d  short of it by %.2f, at least %.2f\n", name(Deed(d)), open[d], taken[d], lag[d] / open[d], double(least[d])); } } sum;
        float top[DEED_COUNT];
        for (float& x : top) x = -9;
        for (const Offer& o : all) top[o.deed] = std::max(top[o.deed], w.pull(m, o));
        sum.n++, sum.taken[w.now.deed]++;
        for (int d = 0; d < DEED_COUNT; d++) if (top[d] > -9) { const float lag = top[w.now.deed] - top[d]; sum.open[d]++, sum.lag[d] += lag, sum.least[d] = std::min(sum.least[d], lag); }
        return;
    }
    if (whyWho() != -2 && m.self != whyWho()) return;
    std::vector<std::pair<float, const Offer*>> v;
    for (const Offer& o : all) v.push_back({w.pull(m, o), &o});
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first > b.first; });
    printf("WHY %d %s%s for %s %.2f (ease %.2f):", m.self, name(w.now.deed), w.torn ? " torn" : "", name(w.now.why < Want::Count ? w.now.why : Want::Fun), double(w.now.gain), double(w.wants.ease));
    int n = 0;
    for (auto& [s, o] : v) {
        if (n++ > 6 && !(getenv("DEED") && !strcmp(getenv("DEED"), name(o->deed)))) continue;
        printf(" | %s", name(o->deed));
        if (o->who >= 0) printf(">%d", o->who);
        printf(" %.2f v%.2f u%.2f", double(s), double(o->value), double(w.urge[o->deed]));
        for (const Nature::Good& g : nature(o->deed).good) if (g.care != Want::Count) if (const float x = (g.some + g.more * clampf(o->value, -0.6f, 1.6f)) * w.wants.of(g.care, m, *o); std::fabs(x) > 0.04f) printf(" %s%+.2f", name(g.care), double(x));
        for (int b = 0; b < BARS; b++) if (const float x = nature(o->deed).bar[size_t(b)] * w.wants.bar(Bar(b), m, *o); x > 0.04f) { static const char* B[] = {"scruple", "pity", "fright", "gloom", "heat", "sloth", "awe", "fond", "hate", "manners", "ache"}; printf(" %s-%.2f", B[b], double(x)); }
        if (o->veto > 0.01f) printf(" qualms-%.2f", double(o->veto));
        if (o->wish > 0.01f) printf(" wish+%.2f", double(o->wish));
        if (w.tired[o->deed] > 0.05f) printf(" tired%.2f", double(w.tired[o->deed]));
    }
    printf("\n");
}
struct AskWhy { AskWhy() { if (whyWho() != -1) will::Will::told = tellWhy; } };
inline AskWhy askWhy;
