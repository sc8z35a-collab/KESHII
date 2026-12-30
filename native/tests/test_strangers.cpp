// Two who have never met. What does the one do when it sees the other: does it worry, speak, watch, help, keep away, or go for it (REQUIREMENTS 598)?
// Judged from outside only: what it does and whom it says what to. The same pairs in all three places and in different situations.
//   tstrangers [first seed] [seeds] [-v]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>

#include "assets.h"
#include "game/stage.h"
using namespace mind;
using namespace will;

enum Kind { WORRY, SPEAK, WATCH, HELP, AWAY, SCORN, BLOWS, TAKE, KINDS };
static const char* KIND[KINDS] = {"worry", "speak", "watch", "help", "away", "scorn", "blows", "take"};
enum Case { WELL, BLEEDS, CRIES, LIES, HUNGRY, BEATEN, SCARED, ARMED, CASES };
static const char* CASE[CASES] = {"both well", "it bleeds", "it cries", "it lies there", "it is hungry", "it is beaten", "it is scared", "it is armed"};

static int kindOf(Deed d) {
    switch (d) {
        case D_GREET: case D_CHAT: case D_RUMOUR: case D_TEACH: case D_PLAY: case D_ADVENTURE: case D_HUG: case D_SORRY: return SPEAK;
        case D_WATCH: return WATCH;
        case D_HELP: case D_SHARE: case D_NURSE: case D_DRESS: case D_LICKWOUND: case D_PUTTY: case D_DRAG: case D_SHIELD: case D_FREE: case D_ATTEND: case D_MEDIATE: case D_WARN: return HELP;
        case D_COMFORT: case D_CONSOLE: case D_CHECK: return WORRY;
        case D_FLEE: case D_RETREAT: return AWAY;
        case D_INSULT: case D_MOCK: case D_QUARREL: case D_THREAT: case D_GLARE: case D_VOW: return SCORN;
        case D_SHOVE: case D_FIGHT: case D_BULLY: case D_STAB: case D_GOUGE: case D_HUMILIATE: case D_SKIN: case D_SHOOT: case D_TRAP: case D_GRAPPLE: case D_HOLDARM: case D_HAULOFF: return BLOWS;
        case D_ROB: case D_STRIPROB: case D_LOOT: case D_TOLL: case D_BURGLE: case D_BORROW: case D_SWINDLE: return TAKE;
        case D_ASK: return WORRY;
        case D_EYE: return WATCH;
        case D_CALL: return HELP;
        case D_KEEPOFF: return AWAY;
        default: return -1;
    }
}

int main(int argc, char** argv) {
    openAssets();
    const int first = argc > 1 ? atoi(argv[1]) : 0, seeds = argc > 2 ? atoi(argv[2]) : 5;
    const bool loud = argc > 3 && !strcmp(argv[3], "-v");
    int one[CASES][KINDS + 1] = {}, all[CASES][KINDS] = {}, siteOne[3][KINDS + 1] = {}, runs = 0, bloody = 0, friendly = 0, sour = 0;
    std::map<int, std::set<int>> perSoul;                              // the same one in different situations: does it always do the same?
    std::map<std::string, int> deeds;
    double soft[KINDS + 1] = {}, hard[KINDS + 1] = {};
    int cnt[KINDS + 1] = {};
    for (int seed = first; seed < first + seeds; seed++)
        for (int site = 0; site < 3; site++)
            for (int c = 0; c < CASES; c++) {
                static TilePool pool;
                int next = 1;
                Stage s;
                s.tiles = &pool, s.nextId = &next, s.rng = Rng(31 + uint64_t(seed) * 7 + uint64_t(site)), s.eye = {0, 0.34f, 0.46f};
                if (site == HOME) s.buildHome(0); else s.build(Site(site));
                s.watcher = {0, 0.4f, 0.9f};
                auto put = [&](uint64_t k, vec3 p) -> Actor& {
                    auto a = std::make_unique<Actor>();
                    a->e.birth(next++, k, int(k % 20), 0.5f), a->e.months = 10 + float(k % 40), a->e.mind.social = 0.4f, a->place = site == HOME ? AT_HOME : site == PIT ? AT_PIT : AT_LOOSE, a->homeOwned = site == HOME;
                    return s.spawn(std::move(a), p, 0.3f);
                };
                const float fy = site == HOME ? -0.125f : 0.002f;
                Actor& a = put(90000 + uint64_t(seed) * 977, {-0.07f, fy, -0.02f});
                Actor& b = put(50000 + uint64_t(seed) * 389 + uint64_t(c) * 31, {0.07f, fy, -0.02f});
                Actor* d = c == BEATEN ? &put(70000 + uint64_t(seed) * 211, {0.10f, fy, -0.02f}) : nullptr;
                Mind& m = b.e.mind;
                const int ia = a.e.id, ib = b.e.id;
                a.purse = {0.4f, 0.8f}, b.purse = {0.1f, 0.2f};
                a.tour.rest = b.tour.rest = 300;                         // neither of them is about to set out for the town
                auto keep = [&](float t) {
                    if (c == BLEEDS && t == 0) b.e.gouge({4, 38, 6}, 3.5f, true), s.feel(b, S_CUT, 0.7f, -1, s.shoulder(b));
                    if (c == CRIES && t < 25) m.emo[SADNESS] = std::max(m.emo[SADNESS], 0.85f), m.phys[TEARS] = std::max(m.phys[TEARS], 0.7f);
                    if (c == LIES && t < 25) b.lying = true, m.pain[P_CHEST] = std::max(m.pain[P_CHEST], 0.7f);
                    if (c == HUNGRY) m.hunger = std::max(m.hunger, 9.f), b.purse = {0, 0};
                    if (c == BEATEN && d && t < 14 && !d->will.busy) { Offer o; o.deed = D_FIGHT, o.who = ib, o.at = s.foot(b), o.reach = 0.034f; d->e.mind.relation(ib).like = -0.9f, d->e.mind.emo[RAGE] = 0.9f, d->will.begin(o); }
                    if (c == SCARED && t < 20) m.emo[FEAR] = std::max(m.emo[FEAR], 0.8f);
                    if (c == ARMED && t == 0) { Thing& k = s.put(Thing::Blade, s.foot(b)); k.holder = ib, k.side = 0, b.item = k.id; }
                };
                int began = -1, was = -1, wasWho = -1;
                double saidAt = -100;
                std::array<bool, KINDS> did{};
                std::string tale;
                auto note = [&](int k, const std::string& what, float t) {
                    if (k < 0) return;
                    if (began < 0) began = k;
                    did[size_t(k)] = true;
                    if (loud) tale += " " + std::to_string(int(t)) + ":" + what;
                };
                float clock = 0;
                s.onLine = [&](const Actor& x, const Actor& y, const Line& l) {
                    if (x.e.id != ia || y.e.id != ib) return;
                    note(l.move == Move::AskState || l.move == Move::Care ? WORRY : l.move == Move::Scorn || l.move == Move::Tease ? SCORN : l.move < Move::Count ? SPEAK : -1, "'" + std::to_string(int(l.move)) + "." + std::to_string(l.arg) + "'", clock);
                };
                keep(0);
                const int secs = 45;
                bool blows = false;
                for (int i = 0; i < secs * 60; i++) {
                    const float t = clock = float(i) / 60;
                    if (i) keep(t);
                    Fx fx;
                    s.fluids.clearFrame(), s.tick(1.f / 60, {}, fx, nullptr);
                    Actor *pa = s.find(ia), *pb = s.find(ib);
                    if (!pa || !pb || pa->e.dead) break;
                    const int k = pa->will.busy ? int(pa->will.now.deed) : -1, w = pa->will.busy ? pa->will.now.who : -1;
                    if ((k != was || w != wasWho) && k >= 0 && (w == ib || (c == BEATEN && w == 3))) {
                        int q = kindOf(Deed(k));
                        if (w == 3 && c == BEATEN && (q == BLOWS || q == SCORN)) q = HELP;       // it goes between them
                        deeds[will::name(Deed(k))]++, note(q, will::name(Deed(k)), t);
                        blows |= q == BLOWS && w == ib;
                    }
                    was = k, wasWho = w;
                    // what it calls out by itself while it looks at the other
                    if (pa->speaking > 0 && !pa->spoke.empty()) {
                        const Actor::Spoke* last = nullptr;
                        for (auto& q : pa->spoke) if (q.at > 0 && (!last || q.at > last->at)) last = &q;
                        if (last && last->at > saidAt) {
                            saidAt = last->at;
                            const heart::Speech sp = heart::sense(last->t).speech;
                            using heart::Speech;
                            if (length(pa->regard - s.boxOf(*pb).c) < 0.08f || (pa->will.busy && pa->will.now.who == ib))
                                note(sp == Speech::Insult || sp == Speech::Mock || sp == Speech::Threat || sp == Speech::Accuse ? SCORN : sp == Speech::Comfort ? WORRY : sp == Speech::Greet || sp == Speech::Ask || sp == Speech::Offer ? SPEAK : -1, "\"" + std::to_string(int(last->t)) + "\"", t);
                        }
                    }
                }
                Actor *pa = s.find(ia), *pb = s.find(ib);
                const Relation* r = pa ? pa->e.mind.knows(ib) : nullptr;
                runs++, one[c][began < 0 ? KINDS : began]++, siteOne[site][began < 0 ? KINDS : began]++, bloody += blows, friendly += r && r->like > 0.08f, sour += r && r->like < -0.15f;
                for (int k = 0; k < KINDS; k++) all[c][k] += did[size_t(k)];
                perSoul[seed].insert(began);
                if (pa) soft[began < 0 ? KINDS : began] += pa->e.mind.trait[EMPATHY], hard[began < 0 ? KINDS : began] += pa->e.mind.trait[CRUEL] + pa->e.mind.trait[TEMPER], cnt[began < 0 ? KINDS : began]++;
                { printf("M %d %d %d %d %d %d %.3f", seed, site, c, began, int(blows), int(pb && pb->e.dead), r ? double(r->like) : 0); int bits = 0; for (int k = 0; k < KINDS; k++) bits |= int(did[size_t(k)]) << k; printf(" %d", bits); if (pa) for (int k : {int(EMPATHY), int(CRUEL), int(TEMPER), int(COWARD), int(CURIOUS), int(SOCIAL)}) printf(" %.2f", double(pa->e.mind.trait[size_t(k)])); printf("\n"); }
                if (loud) printf("%d %s, %s: %s |%s | like %.2f%s\n", seed, site == HOME ? "home" : site == PIT ? "pit" : "works", CASE[c], began < 0 ? "nothing" : KIND[began], tale.c_str(), r ? double(r->like) : 0, pb && pb->e.dead ? " (dead)" : "");
            }
    auto row = [&](const char* n, const int* v, int k) { printf("  %-14s", n); for (int i = 0; i < k; i++) printf(" %5d", v[i]); printf("\n"); };
    printf("first reaction  "); for (auto* k : KIND) printf(" %5s", k); printf("  none\n");
    int sum[KINDS + 1] = {};
    for (int c = 0; c < CASES; c++) { row(CASE[c], one[c], KINDS + 1); for (int k = 0; k <= KINDS; k++) sum[k] += one[c][k]; }
    row("ALL", sum, KINDS + 1);
    row("works", siteOne[0], KINDS + 1), row("pit", siteOne[1], KINDS + 1), row("home", siteOne[2], KINDS + 1);
    printf("at all in 45 s\n");
    for (int c = 0; c < CASES; c++) row(CASE[c], all[c], KINDS);
    printf("  empathy       "); for (int k = 0; k <= KINDS; k++) printf(" %5.2f", cnt[k] ? soft[k] / cnt[k] : 0); printf("\n  cruel+temper  "); for (int k = 0; k <= KINDS; k++) printf(" %5.2f", cnt[k] ? hard[k] / cnt[k] : 0);
    double kinds = 0;
    for (auto& [k, v] : perSoul) kinds += double(v.size());
    printf("\n%d meetings: blows in %d, like each other %d, dislike %d; one and the same: %.1f kinds of first reactions in %d situations\n", runs, bloody, friendly, sour, kinds / double(perSoul.size()), CASES * 3);
    std::multimap<int, std::string, std::greater<>> by;
    for (auto& [k, n] : deeds) by.insert({n, k});
    printf("deeds:"); for (auto& [n, k] : by) printf(" %s %d", k.c_str(), n); printf("\n");
    return 0;
}
