// What they live for (REQUIREMENTS 528-530, 533, 536, 539, 540, 559, 562-564, 590).
//   test_dreams 0            the planner by itself
//   test_dreams 2 .. 5       kept through a save; five who are not alike; a population; the night and the next morning
//   test_dreams 1 <seed> <minutes> <where>   one group to read along: every wish, plan and conclusion, in words
#include "assets.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>

#define private public
#include "game/stage.h"
#undef private
#include "sim/wish.h"
#include "core/archive.h"
#include "voices.h"
using namespace will;

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d %s | ", __FILE__, __LINE__, #c); printf(__VA_ARGS__); printf("\n"); } } while (0)

static std::string text(const Plan& p) {
    std::string s;
    static const char* WITH[] = {"him", "friend", "anybody", "alone", "giant"};
    for (int i = 0; i < p.n; i++) { const Means& w = ways()[size_t(p.step[size_t(i)])]; s += std::string(i ? " > " : "") + (i == p.at ? "*" : "") + name(Deed(w.deed)) + "(" + WITH[int(w.with)] + ")"; }
    return s.empty() ? "-" : s;
}
// Every plan has to lead there: each step finds what it needs, and at the end it is so.
static bool holds(uint32_t goal, uint32_t facts, const Plan& p) {
    for (int i = 0; i < p.n; i++) { const Means& w = ways()[size_t(p.step[size_t(i)])]; if (w.needs & ~facts) return false; facts |= w.makes; }
    return (goal & ~facts) == 0;
}
static void planner() {
    const size_t n = ways().size();
    std::vector<float> even(n);
    for (size_t i = 0; i < n; i++) even[i] = 0.6f + 1.4f * (1 - ways()[i].sure);
    int longest = 0;
    for (int d = 1; d < DREAMS; d++) for (uint8_t where : {Means::Works, Means::Pit, Means::House}) {
        std::vector<float> cost = even;
        for (size_t i = 0; i < n; i++) if (!(ways()[i].where & where)) cost[i] = -1;
        Plan p;
        int used = 0;
        const bool any = devise(goal(Dream(d)), 0, cost, 5, 400, p, &used);
        CHECK(any, "%s cannot be reached at all in place %d", name(Dream(d)), where);
        CHECK(!any || holds(goal(Dream(d)), 0, p), "%s: the plan does not lead there: %s", name(Dream(d)), text(p).c_str());
        if (where == Means::House) printf("  %-9s %d thoughts, hope %.2f: %s\n", name(Dream(d)), used, double(p.hope), text(p).c_str());
        longest = std::max<int>(longest, p.n);
    }
    CHECK(longest >= 3, "nothing needs more than %d steps", longest);
    // at random: whatever is known, whatever is out of the question
    Rng r(5);
    int found = 0, bad = 0, cheaper = 0, better = 0;
    double worst = 0;
    for (int k = 0; k < 4000; k++) {
        std::vector<float> cost = even;
        for (float& c : cost) c = r.chance(0.35f) ? -1.f : c * r.range(0.5f, 1.6f);
        const uint32_t facts = uint32_t(r.below(1 << 30)) & uint32_t(r.below(1 << 30)), g = goal(Dream(1 + r.below(DREAMS - 1)));
        Plan p, q;
        const auto t = std::chrono::steady_clock::now();
        const bool a = devise(g, facts, cost, 3 + r.below(3), 20 + r.below(200), p);
        worst = std::max(worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count());
        if (a) found++, bad += !holds(g, facts, p);
        auto sum = [&](const Plan& z) { float c = 0; for (int i = 0; i < z.n; i++) c += cost[size_t(z.step[size_t(i)])]; return c; };
        const bool b = devise(g, facts, cost, 5, 800, q);
        if (a && b) cheaper += sum(q) > sum(p) + 1e-3f, better += sum(q) < sum(p) - 1e-3f;
        if (a) CHECK(b, "thinking longer finds nothing where thinking briefly did");
    }
    CHECK(!bad, "%d of %d plans do not lead there", bad, found);
    CHECK(!cheaper, "thinking longer made it worse %d times", cheaper);
    printf("  4000 at random: %d plans, %d better after thinking longer, slowest %.2f ms\n", found, better, worst);
}

struct Group {
    std::unique_ptr<Voices> voices;
    TilePool pool;
    int next = 100;
    Stage s;
    Group(uint64_t seed, int where, int n) {
        s.rng = Rng(seed), s.tiles = &pool, s.nextId = &next;
        if (where == HOME) s.buildHome(2, false); else s.build(where);
        for (int i = 0; i < n; i++) {
            auto a = std::make_unique<Actor>();
            a->e.birth(i + 1, seed * 131 + uint64_t(i), int(i) % 20, 0.5f);
            a->e.months = 34, a->e.mind.social = 0.4f, a->place = where == HOME ? mind::AT_HOME : mind::AT_PIT;
            a->purse = {s.rng.chance(0.5f) ? 0.6f : 0.f, s.rng.chance(0.6f) ? 0.9f : 0.1f};
            s.spawn(std::move(a), {-0.12f + 0.05f * float(i), where == HOME ? s.plan().level(0) : 0, where == HOME ? 0.02f : -0.2f}, s.rng.range(-1, 1));
        }
        if (auto v = std::make_unique<Voices>(); v->open()) voices = std::move(v), voices->give(s);
        s.eye = {0, 0.15f, 0.5f}, s.lens = {0, 0.05f, 0};
    }
    void run(float seconds) { for (int i = 0; i < int(seconds * 60); i++) { Fx fx; s.fluids.clearFrame(), s.tick(1.f / 60, {}, fx, nullptr); } }
};
static std::string cause(const mind::Trace& t) {
    if (!t.what) return "?";
    char b[96];
    snprintf(b, sizeof b, "what %d by %d to %d %+d x%d src %d", t.what, t.who, t.whom, t.valence, t.weight, t.src);
    return b;
}
static void read(int argc, char** argv) {
    const uint64_t seed = argc > 2 ? strtoull(argv[2], nullptr, 10) : 1;
    const float minutes = argc > 3 ? float(atof(argv[3])) : 6;
    const int where = argc > 4 ? atoi(argv[4]) : HOME, days = argc > 5 ? atoi(argv[5]) : 1;
    Group g(seed, where, 6);
    Stage& s = g.s;
    std::map<std::pair<int, int>, std::string> last;
    std::map<std::pair<int, int>, int> state;
    static const char* ST[] = {"alive", "FULFILLED", "given up", "turned"};
    float clock = 0;
    s.onLine = [&](const Actor& a, const Actor& o, const Line& l) { if (l.move == Move::Intro && l.arg >= int(says::Intro::DreamBox) && l.arg <= int(says::Intro::Years)) printf("%6.1f #%d to #%d: %s\n", double(clock), a.e.id, o.e.id, a.words.c_str()); };
    long toward = 0, all = 0;
    struct Step { long due = 0, may = 0, on = 0; };
    std::map<std::string, Step> due;
    for (int day = 0; day < days; day++) {
        for (int i = 0; i < int(minutes * 60 * 4); i++) {
            g.run(0.25f), clock += 0.25f;
            for (auto& a : s.actors) if (!a->e.dead) {
                all++, toward += a->will.busy && a->will.now.wish > 0;
                for (int k = 0; k < 4; k++) {
                    const Yearning& w = a->will.wishes[size_t(k)];
                    if (w.what == Dream::None) continue;
                    if (const Means* y = w.alive() ? w.plan.due() : nullptr) { Step& q = due[name(Deed(y->deed))]; q.due++, q.may += w.may, q.on += a->will.busy && a->will.now.deed == Deed(y->deed);
                        if (getenv("PULLS") && w.may && i % 8 == 0) {
                            std::vector<Offer> menu;
                            s.offers(*a, menu), s.seekOffers(*a, menu);
                            float best = -9, mine = -9; Deed b = D_REST; const Offer* m = nullptr;
                            for (const Offer& o : menu) { const float p = a->will.pull(a->e.mind, o); if (p > best) best = p, b = o.deed; if (o.deed == Deed(y->deed) && o.wish > 0 && p > mine) mine = p, m = &o; }
                            if (m) printf("PULL %s %.2f wish %.2f value %.2f like %.2f veto %.2f tired %.2f far %.2f | now %s %.2f | best %s %.2f\n", name(m->deed), double(mine), double(m->wish), double(m->value), double(m->like), double(m->veto), double(a->will.tired[m->deed]), double(m->far), a->will.busy ? name(a->will.now.deed) : "-", double(a->will.busy ? a->will.pull(a->e.mind, a->will.now) : 0), name(b), double(best));
                        } }
                    std::string t = std::string(name(w.what)) + " " + std::to_string(w.who) + (w.big ? " BIG " : " ") + text(w.plan);
                    std::string& o = last[{a->e.id, k}];
                    int& z = state[{a->e.id, k}];
                    if (t == o && z == int(w.state)) continue;
                    printf("%6.1f #%d %-8s about %2d %s power %.2f tries %d fails %d %s  [%s]%s%s\n", double(clock), a->e.id, name(w.what), w.who, w.big ? "BIG" : "   ", double(w.power), w.tries, w.fails, text(w.plan).c_str(), cause(w.why).c_str(), w.state ? "  -> " : "", w.state ? ST[int(w.state)] : "");
                    o = t, z = int(w.state);
                }
            }
        }
        if (day + 1 < days) {
            s.night(1, 1);
            for (auto& a : s.actors) for (const Insight& k : a->will.insights) if (k.at + 5 > a->e.mind.now()) printf("  night: #%d concludes %s about %d deed %s force %.2f from [%s]\n", a->e.id, name(k.kind), k.who, k.deed < DEED_COUNT ? name(Deed(k.deed)) : "-", double(k.force), cause(k.why).c_str());
        }
    }
    const auto& d = s.dreams_;
    printf("born %d big %d clash %d plans %d steps %.1f blank %d taken %d changed %d given up %d turned %d faded %d done %d nights %d said %d | %.1f %% of the time towards a wish\n", d.born, d.big, d.clash, d.plans, double(d.steps) / std::max(1, d.plans - d.blank), d.blank, d.taken, d.changed, d.given, d.turned, d.faded, d.done, d.nights, d.said, 100.0 * double(toward) / double(std::max(all, 1l)));
    for (int i = 1; i < DREAMS; i++) if (d.of[size_t(i)]) printf(" %s %d", name(Dream(i)), d.of[size_t(i)]);
    printf("\n");
    for (auto& [n, q] : due) printf("  due %-10s %5.0f s, possible %5.0f s, at it %5.0f s\n", n.c_str(), double(q.due) / 4, double(q.may) / 4, double(q.on) / 4);
}

// Everything of it is still there after the game has been put away and taken up again.
static void kept() {
    Group g(7, HOME, 5);
    Stage& s = g.s;
    Actor& a = *s.actors[0];
    for (int i = 0; i < 6; i++) s.feel(a, mind::S_ROBBED, 1, 2 + i % 2, s.shoulder(a)), g.run(4);
    a.will.insights.push_back({Insight::OtherWay, true, 3, D_ROB, 0.6f, {}, 77});
    a.will.later.push_back({D_SHARE, 1, 4, -1, 1234, 0.6f});
    g.run(25);
    int planned = 0;
    for (const Yearning& w : a.will.wishes) planned += w.plans > 0;
    CHECK(planned > 0, "robbed six times and nothing comes of it");
    arc::Writer o;
    o(a.will);
    Will b;
    arc::Reader r(o.out);
    r(b);
    CHECK(b.wishes[0].what == a.will.wishes[0].what, "wish");
    int same = 0, any = 0;
    for (int k = 0; k < 4; k++) {
        const Yearning &x = a.will.wishes[size_t(k)], &y = b.wishes[size_t(k)];
        any += x.what != Dream::None;
        same += x.what != Dream::None && x.what == y.what && x.who == y.who && x.power == y.power && x.big == y.big && x.why.what == y.why.what && x.why.at == y.why.at && text(x.plan) == text(y.plan) && x.got == y.got && x.fails == y.fails && x.shut == y.shut;
    }
    CHECK(any && same == any, "%d of %d wishes are the same", same, any);
    CHECK(b.insights.size() == a.will.insights.size() && b.insights.back().kind == Insight::OtherWay && b.insights.back().deed == D_ROB, "conclusions");
    CHECK(b.later.size() == a.will.later.size() && b.later.back().deed == D_SHARE && b.later.back().who == 4 && b.brought == a.will.brought, "what it still means to do");
    printf("  %d wishes, %zu conclusions and %zu things to do later survive\n", same, b.insights.size(), b.later.size());
}
// Five who are not alike, in the very same place, and the very same thing happens to all of them (562).
static void five() {
    struct Kind { const char* name; std::initializer_list<std::pair<mind::Trait, float>> t; int past; } K[] = {      // past: what it has been through; 0 nothing 1 was often saved by the others 2 was often beaten 3 nobody ever helped it 4 the hand was good to it
        {"avenger", {{mind::GRUDGE, .95f}, {mind::TEMPER, .85f}, {mind::PRIDE, .8f}, {mind::EMPATHY, .1f}, {mind::COWARD, .1f}, {mind::BRAVADO, .9f}, {mind::VIGOUR, .9f}, {mind::CLEVER, .3f}, {mind::POLITE, .1f}}, 2},
        {"schemer", {{mind::GRUDGE, .85f}, {mind::DECEIT, .95f}, {mind::CLEVER, .95f}, {mind::PATIENT, .8f}, {mind::COWARD, .5f}, {mind::EMPATHY, .1f}, {mind::TEMPER, .2f}, {mind::BRAVADO, .2f}, {mind::SOCIAL, .5f}}, 3},
        {"timid", {{mind::GRUDGE, .1f}, {mind::COWARD, .95f}, {mind::EMPATHY, .5f}, {mind::TOUCHY, .8f}, {mind::PRIDE, .1f}, {mind::BRAVADO, .02f}, {mind::DOMINANT, .1f}, {mind::GREED, .3f}, {mind::SOCIAL, .3f}}, 2},
        {"sociable", {{mind::GRUDGE, .15f}, {mind::SOCIAL, .95f}, {mind::LOYAL, .9f}, {mind::EMPATHY, .85f}, {mind::TRUSTING, .9f}, {mind::TALKATIVE, .9f}, {mind::PRIDE, .3f}, {mind::COWARD, .4f}}, 1},
        {"hoarder", {{mind::GREED, .98f}, {mind::CLEVER, .7f}, {mind::SELFISH, .95f}, {mind::GRUDGE, .3f}, {mind::STUBBORN, .8f}, {mind::PATIENT, .7f}, {mind::SOCIAL, .1f}, {mind::EMPATHY, .1f}, {mind::PRIDE, .2f}}, 3}};
    std::vector<std::map<std::string, float>> share;
    std::vector<std::string> first;
    for (const Kind& k : K) {
        std::map<std::string, float> of;
        std::string wish, words;
        for (uint64_t seed : {11ull, 12ull, 13ull}) {
            Group g(seed, HOME, 6);
            Stage& s = g.s;
            Actor& a = *s.actors[2];
            mind::Mind& m = a.e.mind;
            m.trait.fill(0.4f);
            for (auto [t, v] : k.t) m.trait[t] = v;
            a.will.made = false;
            Actor &friend_ = *s.actors[1], &thief = *s.actors[4];
            for (int i = 0; i < 4; i++) {
                if (k.past == 1) s.feel(a, mind::S_HELPED, 0.9f, friend_.e.id), s.closer(a, friend_, 0.2f);
                if (k.past == 2) s.feel(a, mind::S_PUNCHED, 0.8f, s.actors[5]->e.id);
                if (k.past == 4) s.feel(a, mind::S_STROKE, 0.9f, -1);
                g.run(3);
            }
            // and now: one of them takes everything away from it
            for (int i = 0; i < 2; i++) s.feel(a, mind::S_ROBBED, 1, thief.e.id, s.shoulder(a)), g.run(2);
            a.purse = {};
            if (getenv("SHOW")) for (const mind::Trace& t : m.annals.log) printf("   %s s%d trace %s dreams %.2f\n", k.name, int(seed), cause(t).c_str(), double(a.will.has(Mark::Dreams)));
            for (int i = 0; i < 180 * 4; i++) {
                g.run(0.25f);
                if (a.e.dead) break;
                if (getenv("SHOW") && i % 60 == 0) { printf("   %s s%d t%d arousal %.2f brood %.1f brought %u/%u |", k.name, int(seed), i / 4, double(m.arousal()), double(a.will.brood), a.will.brought, m.annals.lived); for (const Yearning& w : a.will.wishes) if (w.what != Dream::None) printf(" %s(%d) %.2f st%d %s;", name(w.what), w.who, double(w.power), int(w.state), text(w.plan).c_str()); printf("\n"); }
                if (a.will.busy && !Will::idle(a.will.now.deed)) of[name(a.will.now.deed)] += 0.25f;
                if (const Yearning* w = a.will.wishing(); w && wish.size() < 400) { const std::string t = std::string(name(w->what)) + ":" + text(w->plan); if (w->plan.n && w->plan.at == 0 && wish.find(t) == std::string::npos) wish += (wish.empty() ? "" : " | ") + t; }
                if (a.will.busy && a.will.now.wish > 0.15f && words.size() < 300) { const std::string w = s.because(a, a.will.now, nullptr, 0); if (!w.empty() && words.find(w) == std::string::npos) words += std::string(name(a.will.now.deed)) + "「" + w + "」 "; }
            }
        }
        float sum = 0;
        for (auto& [n, v] : of) sum += v;
        for (auto& [n, v] : of) v /= std::max(sum, 1.f);
        std::vector<std::pair<float, std::string>> top;
        for (auto& [n, v] : of) top.push_back({v, n});
        std::sort(top.rbegin(), top.rend());
        printf("  %-9s", k.name);
        for (size_t i = 0; i < std::min<size_t>(7, top.size()); i++) printf(" %s %.0f%%", top[i].second.c_str(), double(100 * top[i].first));
        printf("\n      wants %s\n      says %s\n", wish.c_str(), words.c_str());
        share.push_back(of), first.push_back(wish.substr(0, wish.find(':')));
    }
    // how much of what the one does the other does as well
    float most = 0, mean = 0;
    int n = 0;
    for (size_t i = 0; i < share.size(); i++) for (size_t j = 0; j < i; j++) {
        float same = 0;
        for (auto& [k, v] : share[i]) if (auto it = share[j].find(k); it != share[j].end()) same += std::min(v, it->second);
        most = std::max(most, same), mean += same, n++;
    }
    printf("  what two of them do alike: %.0f %% on average, %.0f %% at most\n", double(100 * mean / float(n)), double(100 * most));
    CHECK(mean / float(n) < 0.55f, "five different ones do much the same: %.2f", double(mean / float(n)));
    std::sort(first.begin(), first.end());
    CHECK(std::unique(first.begin(), first.end()) - first.begin() >= 3, "they all want the same");
}

// A whole population, two days: some want nothing, most want small things, a few have one big wish; wishes grow, come true, are given up,
// turn into others, stand in each other's way (529). Only those whose day was bad or good enough draw a conclusion from it (530).
static void crowd() {
    int none = 0, small = 0, big = 0, people = 0, nights = 0, slept = 0, foreign = 0;
    Stage::Dreams all;
    std::map<int, int> kinds;
    std::vector<std::pair<int, int>> jobs;
    for (int k = 0; k < 8; k++) jobs.push_back({k + 21, k % 2 ? PIT : HOME});
    for (auto [seed, where] : jobs) {
        Group g(uint64_t(seed), where, 6);
        Stage& s = g.s;
        for (int day = 0; day < 2; day++) {
            g.run(300);
            for (auto& a : s.actors) if (!a->e.dead) {
                bool b = false, any = false;
                for (const Yearning& w : a->will.wishes) {
                    b |= w.alive() && w.big, any |= w.alive();
                    // a plan holds only what it knows of: the one it is about, it has met or been told of
                    if (w.alive() && w.who >= 0 && !a->e.mind.knows(w.who) && !a->regards(w.who)) foreign++;
                }
                people++, big += b, small += any && !b, none += !any;
            }
            std::map<int, size_t> had;
            for (auto& a : s.actors) if (!a->e.dead) had[a->e.id] = a->will.insights.empty() ? 0 : a->will.insights.back().at;
            s.night(1, 1);
            for (auto& a : s.actors) if (!a->e.dead) { slept++; if (!a->will.insights.empty() && a->will.insights.back().at != had[a->e.id]) nights++, kinds[int(a->will.insights.back().kind)]++; }
        }
        const Stage::Dreams& d = s.dreams_;
        all.born += d.born, all.big += d.big, all.clash += d.clash, all.plans += d.plans, all.blank += d.blank, all.taken += d.taken, all.changed += d.changed, all.given += d.given, all.turned += d.turned, all.faded += d.faded, all.done += d.done, all.said += d.said;
        for (int i = 0; i < DREAMS; i++) all.of[size_t(i)] += d.of[size_t(i)];
    }
    printf("  of %d: %d want nothing in particular, %d small things, %d have a big wish; %d of %d nights end with a conclusion (", people, none, small, big, nights, slept);
    for (auto [k, n] : kinds) printf("%s %d ", name(Insight::Kind(k)), n);
    printf(")\n  born %d big %d clash %d plans %d (no way %d) steps taken %d changed %d given up %d turned %d faded %d come true %d told %d\n ", all.born, all.big, all.clash, all.plans, all.blank, all.taken, all.changed, all.given, all.turned, all.faded, all.done, all.said);
    int sorts = 0;
    for (int i = 1; i < DREAMS; i++) if (all.of[size_t(i)]) sorts++, printf(" %s %d", name(Dream(i)), all.of[size_t(i)]);
    printf("\n");
    // a big one is rare (about one in eighty has it at a given moment), so it is counted over the two days and not on the last evening only
    CHECK(none > people / 20 && small > people / 5 && all.big > 0 && big < people / 3, "none %d small %d big %d (%d in all) of %d", none, small, big, all.big, people);
    CHECK(sorts >= 10, "only %d kinds of wishes", sorts);
    CHECK(all.done > 0 && all.changed > 0 && all.clash > 0 && all.taken > all.done / 4, "done %d changed %d clash %d taken %d", all.done, all.changed, all.clash, all.taken);
    CHECK(nights > 0 && nights < slept * 6 / 10, "%d of %d nights are spent pondering", nights, slept);
    CHECK(!foreign, "%d wishes about somebody it has never heard of", foreign);
}
// What a bad day leaves behind, and what it had meant to do and did not get round to.
static void morning() {
    int drew = 0, calm = 0, wary = 0, back = 0, base = 0;
    for (uint64_t seed = 31; seed < 39; seed++) {
        float fear[2] = {};
        for (int bad = 0; bad < 2; bad++) {
            Group g(seed, HOME, 6);
            Stage& s = g.s;
            Actor &a = *s.actors[1], &o = *s.actors[4];
            g.run(5);
            if (bad) for (int i = 0; i < 4; i++) s.feel(a, mind::S_STABBED, 1, o.e.id, s.shoulder(a)), g.run(3);
            a.will.insights.clear();
            mind::Relation& r = a.e.mind.relation(o.e.id);
            const float f = r.fear, t = r.trust.pts;
            if (!bad) a.e.mind.annals.log.clear();                 // nothing at all has happened to it
            s.ponders(a);
            (bad ? drew : calm) += !a.will.insights.empty();
            fear[bad] = r.fear - f + (t - r.trust.pts) / 1000;
            if (bad && !a.will.insights.empty()) wary += a.will.insights.back().why.what == mind::S_STABBED && a.will.insights.back().who == o.e.id;
        }
        // "I still have to ...": it does it the next day, sooner than somebody who has nothing in mind
        for (int with = 0; with < 2; with++) {
            Group g(seed + 100, HOME, 6);
            Stage& s = g.s;
            Actor& a = *s.actors[2];
            if (with) a.will.later.push_back({D_CHERISH, 0, -1, -1, 1, 1.f}), a.will.later.push_back({D_GROOM, 0, -1, -1, 1, 1.f});
            s.night(1, 1);
            CHECK(!with || a.will.later.size() == 2, "forgotten overnight: %zu", a.will.later.size());
            bool did = false;
            for (int i = 0; i < 100 * 4 && !did; i++) g.run(0.25f), did = a.will.busy && (a.will.now.deed == D_CHERISH || a.will.now.deed == D_GROOM);
            (with ? back : base) += did;
        }
    }
    printf("  after a terrible day %d of 8 draw a conclusion, %d of them from what happened; after a day on which nothing happened %d; what was put off is done the next day by %d of 8, otherwise by %d\n", drew, wary, calm, back, base);
    CHECK(drew >= 6 && wary >= drew - 1 && calm == 0, "conclusions %d %d %d", drew, wary, calm);
    CHECK(back > base, "what it still had to do: %d, without %d", back, base);
}

// How much they think, and what comes of it (REQUIREMENTS 563, 564): the same houses with a quarter of the thoughts, with the usual ones, and with four times as many.
static void amount(float power, int from, int to) {
    Stage::Dreams all;
    long looks = 0, through = 0, deep = 0, tried = 0, came = 0, traps = 0, caught = 0;
    double ms = 0;
    int alive = 0, had = 0;
    float well = 0, blood = 0, lack = 0, hurt = 0;
    int looked = 0;
    for (int seed = from; seed < to; seed++) {
        Group g(uint64_t(seed) + 21, seed % 2 ? PIT : HOME, 8);
        Stage& s = g.s;
        Heads& h = s.ownHeads;
        h.power = power, h.reach = power;
        const auto t0 = std::chrono::steady_clock::now();
        for (int day = 0; day < 2; day++) { for (int t = 0; t < 24; t++) { g.run(10); for (auto& a : s.actors) if (!a->e.dead) { looked++; for (float x : a->e.mind.need) lack += x; hurt += a->e.mind.painTotal(); } } s.night(1, 1); }
        ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        const Stage::Dreams& d = s.dreams_;
        all.born += d.born, all.plans += d.plans, all.blank += d.blank, all.taken += d.taken, all.changed += d.changed, all.given += d.given, all.done += d.done;
        looks += h.looks, through += h.through, deep += h.deep;
        for (int k = 0; k < DEED_COUNT; k++) tried += s.came[k][0] + s.came[k][1], came += s.came[k][1];
        traps += s.counts[D_TRAP] + s.counts[D_STAB] + s.counts[D_SWINDLE], caught += s.came[D_TRAP][1] + s.came[D_STAB][1] + s.came[D_SWINDLE][1];
        for (auto& a : s.actors) { had++; if (a->e.dead) continue; alive++, well += a->e.mind.stress, blood += a->e.blood; }
    }
    printf("  power %.2f: thoughts %ld, looks %ld, plans %ld | wishes come true %d of %d (%.1f %%), steps %d, way changed %.1f %% of plans, given up %d | deeds that came off %.1f %% of %ld | traps that caught %ld of %ld | alive %d of %d, stress %.2f, blood %.2f | need %.3f, pain %.3f | %.2f ms a frame\n",
           double(power), through, looks, deep, all.done, all.born, 100.0 * all.done / std::max(all.born, 1), all.taken, 100.0 * all.changed / std::max(all.plans, 1), all.given, 100.0 * double(came) / double(std::max(tried, 1l)), tried, caught, traps, alive, had, double(well) / std::max(alive, 1), double(blood) / std::max(alive, 1), double(lack) / std::max(looked, 1), double(hurt) / std::max(looked, 1), ms / ((to - from) * 2 * 240 * 60));
}

int main(int argc, char** argv) {
    openAssets();
    const int part = argc > 1 ? atoi(argv[1]) : 0;
    if (part == 0) planner();
    if (part == 1) read(argc, argv);
    if (part == 2) kept();
    if (part == 3) five();
    if (part == 4) crowd();
    if (part == 5) morning();
    if (part == 6) amount(argc > 2 ? float(atof(argv[2])) : 1, argc > 3 ? atoi(argv[3]) : 0, argc > 4 ? atoi(argv[4]) : 2);
    printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails != 0;
}
