// Watches them from outside and writes down only what anybody could see and hear: what happens to whom, who does what to whom, which face, which
// gesture, which words. It asks none of the game's own tables whether that fits (heart.cpp, moods.h): tools/witness judges the tape by itself, and the
// same file is built against older versions of the game to compare them. Lines beginning with # are what goes on inside; they are only looked at
// afterwards, to tell a reason (hiding something, mixed feelings) from an accident.
//   twitness <scene> <minutes> <seed> [steps per second]
#include <cstdio>
#include <cstdlib>
#include <map>

#include "assets.h"
#include "game/rules.h"
#include "game/stage.h"
using namespace mind;

static float now = 0;
static std::map<const Mind*, int> whose;
static bool ours = false;              // the test itself did that
extern "C" void __real__ZN4mind4Mind4feelERKNS_5EventE(Mind*, const Event&);
extern "C" void __wrap__ZN4mind4Mind4feelERKNS_5EventE(Mind* m, const Event& e) {
    if (const auto w = whose.find(m); w != whose.end() && e.strength > 0.05f) printf("V %.2f %d %d %d %.2f %d\n", now, w->second, e.source, int(e.type), e.strength, int(ours));
    __real__ZN4mind4Mind4feelERKNS_5EventE(m, e);
}

int main(int argc, char** argv) {
    openAssets();
    const int scene = argc > 1 ? atoi(argv[1]) : 0;
    const float minutes = argc > 2 ? float(atof(argv[2])) : 7;
    const uint64_t seed = argc > 3 ? strtoull(argv[3], nullptr, 10) : 0;
    const int hz = argc > 4 ? atoi(argv[4]) : 60;
    TilePool pool;
    audio::Bank bank;
    Bytes all;
    for (int i = 0; i < 9; i++) { Bytes b = readAsset(i ? ("sounds" + std::to_string(i) + ".pack").c_str() : "sounds.pack"); if (b.empty()) break; all.insert(all.end(), b.begin(), b.end()); }
    if (!all.empty()) bank.open(std::move(all));
    if (!bank.ready()) { printf("no voices\n"); return 1; }
    int next = 1;
    Stage s;
    s.tiles = &pool, s.nextId = &next, s.rng = Rng(5000 + uint64_t(scene) * 97 + seed * 1009), s.bank = &bank;
    // 0..3 the scenes test_audit.cpp uses. 10.. scenes nothing has ever been adjusted with.
    const int site = scene == 2 || scene == 11 ? PIT : scene == 3 || scene == 14 ? FACTORY : HOME;
    const int n = scene == 11 ? 24 : scene == 12 ? 3 : scene == 15 ? 2 : scene == 17 ? 20 : 10;
    if (site == HOME) s.buildHome(scene == 17 ? 3 : 2, false); else s.build(site);
    for (int i = 0; i < n; i++) {
        auto a = std::make_unique<Actor>();
        a->e.birth(next++, 7100 + seed * 7919 + uint64_t(i + scene * 41) * 131, i % 20, 0.6f);
        a->e.months = 20 + 6 * float(i % 10), a->e.mind.social = 0.3f + 0.05f * float(i % 10), a->place = site == HOME ? AT_HOME : site == PIT ? AT_PIT : AT_LOOSE;
        a->purse = {i & 1 ? 0.6f : 0.f, i % 3 ? 0.9f : 0.1f};
        if (scene == 13) a->e.mind.trait[CRUEL] = a->e.mind.trait[DOMINANT] = i & 1 ? 0.95f : 0.05f, a->e.mind.trait[EMPATHY] = i & 1 ? 0.05f : 0.95f, a->e.mind.trait[TEMPER] = i & 1 ? 0.8f : 0.2f;
        if (scene == 16 || scene == 11) a->e.mind.hunger = 90, a->purse = {0, 0};
        const int col = i % 10, row = i / 10;
        s.spawn(std::move(a), {-0.20f + 0.042f * float(col), site == HOME ? s.plan().level(0) : 0, (site == HOME ? 0.02f : site == PIT ? -0.2f : -0.12f) + 0.05f * float(row)}, 0.6f * float(i % 5 - 2));
    }
    if (scene == 12) for (auto& a : s.actors) for (auto& b : s.actors) if (a != b) { Relation& r = a->e.mind.relation(b->e.id); r.like = 0.8f, r.bond = 0.85f, r.known = 1, r.named = true; }
    s.eye = {0, 0.15f, 0.5f}, s.lens = {0, 0.05f, 0};
    struct Seen { int deed = -1, who = -1, mien = -1, shown = -1, act = -1; float mienT = 0, said = 0, blood = 1; int wounds = 0; bool dead = false, talk = false; };
    std::map<int, Seen> seen;
    const float dt = 1.f / float(hz);
    auto who = [&](const Actor& a) { return a.e.id; };
    printf("C %d %.0f %d %d\n", scene, minutes, n, hz);
    for (auto& a : s.actors) {
        printf("N %d", who(*a));
        for (float t : a->e.mind.trait) printf(" %.2f", t);
        printf("\n");
    }
    auto ties = [&] {
        for (auto& a : s.actors) for (auto& b : s.actors) if (a != b) if (const Relation* r = a->e.mind.knows(b->e.id)) printf("R %.1f %d %d %.2f %.2f %.2f %d\n", now, who(*a), who(*b), r->like, r->bond, r->fear, int(r->kin));
    };
    ties();
    for (int i = 0; i < int(minutes * 60) * hz; i++) {
        now = float(i) * dt;
        whose.clear();
        for (auto& a : s.actors) whose[&a->e.mind] = a->e.id;
        Fx fx;
        Hand h;
        ours = true;
        const int k = i / (40 * hz);
        if (i % (40 * hz) == 25 * hz && s.actors.size() > 1) {            // something happens to one of them
            const int m = int(s.actors.size());
            Actor &a = *s.actors[size_t(k * 7 % m)], &b = *s.actors[size_t((k * 7 + 3) % m)];
            if (!a.e.dead && !b.e.dead && &a != &b) {
                if (scene >= 1 && scene <= 3) switch (k % 6) {
                    case 0: s.feel(a, S_PUNCHED, 0.7f, b.e.id, s.shoulder(b)); break;
                    case 1: s.feel(a, S_ROBBED, 0.8f, b.e.id, s.shoulder(b)); break;
                    case 2: a.e.gouge({4, 40, 6}, 3, true), s.feel(a, S_CUT, 0.8f, -1, s.shoulder(a)); break;
                    case 3: s.feel(a, S_HELPED, 0.8f, b.e.id, s.shoulder(b)); break;
                    case 4: s.feel(a, S_MOCKED, 0.8f, b.e.id, s.shoulder(b)); break;
                    default: if (k > 6 && m > 7) s.kill(b, fx);
                }
                if (scene == 10) switch (k % 4) {                          // he looks after them, and once he is rough
                    case 0: case 1: s.feel(a, S_STROKE, 0.8f, -1, s.shoulder(a)); break;
                    case 2: s.feel(a, S_WIPED, 0.7f, -1, s.shoulder(a)); break;
                    default: s.feel(a, S_POKE, 0.9f, -1, s.shoulder(a)); break;
                }
                if (scene == 12 && k == 2) a.e.gouge({4, 40, 6}, 5, true), s.feel(a, S_CUT, 1, -1, s.shoulder(a));
                if (scene == 12 && k == 6) s.kill(a, fx);
                if (scene == 15 && k % 3 == 1) s.feel(a, k & 1 ? S_ROBBED : S_HELPED, 0.8f, b.e.id, s.shoulder(b));
                if (scene == 14 && k % 3 == 2) s.feel(a, S_POKE, 0.8f, -1, s.shoulder(a));
            }
            if (b.will.busy && b.will.now.who == a.e.id) b.will.drop();
        }
        ours = false;
        if ((scene >= 1 && scene <= 3) || scene == 10 || scene == 14) if (std::fmod(now, 75.f) > 60) h.there = true, h.p = {0.1f * std::sin(now), 0.10f, 0.05f};
        s.fluids.clearFrame(), s.tick(dt, h, fx, nullptr);
        for (const SoundReq& q : fx.sounds) if (q.clip == -2) { if (Seen& e = seen[q.who]; e.said - now > 0.35f) printf("X %.2f %d %.2f\n", now, q.who, e.said - now), e.said = now; }
        for (auto& a : s.actors) {
            Seen& e = seen[who(*a)];
            if (a->e.dead) { if (!e.dead) printf("K %.2f %d\n", now, who(*a)), e.dead = true; continue; }
            const int d = a->will.busy ? int(a->will.now.deed) : -1, w = a->will.busy ? a->will.now.who : -1;
            if (d != e.deed || w != e.who) printf("D %.2f %d %d %s\n", now, who(*a), w, d < 0 ? "-" : will::name(will::Deed(d))), e.deed = d, e.who = w;
            if (int(a->a.mien) != e.mien) e.mien = int(a->a.mien), e.mienT = 0;
            else if ((e.mienT += dt) > 0.4f && e.shown != e.mien) printf("F %.2f %d %d\n", now, who(*a), e.mien), e.shown = e.mien;
            const int g = a->order.left > 0.2f && a->order.act != Act::Count ? int(a->order.act) : -1;
            if (g != e.act) { e.act = g; if (g >= 0) printf("G %.2f %d %d\n", now, who(*a), g); }
            if (a->speaking > 0.3f && !(e.talk && now < e.said) && a->clip >= 0 && a->clip < int(bank.size())) {
                const audio::Clip& c = bank[a->clip];
                printf("S %.2f %d %d %d %d %.2f\n", now, who(*a), a->voiced.empty() ? -1 : a->voiced.back().to, a->talking, a->clip, c.sec), e.said = now + a->speaking, e.talk = true;
            } else if (now >= e.said) e.talk = false;
            if (const int o = a->e.openWounds(); o != e.wounds || std::fabs(a->e.blood - e.blood) > 0.1f) printf("H %.2f %d %d %.2f\n", now, who(*a), o, a->e.blood), e.wounds = o, e.blood = a->e.blood;
            if (i % (hz / 4) == 0) {
                const heart::Heart& q = a->heart;
                int second = -1;
                float top = 0, hid = 0;
                for (int j = 0; j < int(std::size(q.score)); j++) if (j != int(q.feel) && q.score[j] > top) top = q.score[j], second = j;
                for (int j = 0; j < EMO_COUNT; j++) hid = std::max(hid, a->e.mind.emo[j] - a->e.mind.show(Emo(j)));
                printf("# %.2f %d %d %.2f %d %.2f %.2f %.2f\n", now, who(*a), int(q.feel), q.power, second, top, hid, a->e.mind.emo[PANIC]);
            }
        }
        if (i % (30 * hz) == 0 && i) ties();
    }
    return 0;
}
