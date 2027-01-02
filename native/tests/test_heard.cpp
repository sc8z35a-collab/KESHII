// What reaches the ear, with nobody doing anything or with a hand on one of them: sentences, cries, and how much of it is about or to the human
// (PROMISES 14 to 20). Built with -DOLD against 0.5 it counts the very same way there, so the two can be compared.
//   theard <0 works, 1 pit> <minutes> <seed> [touch]        touch: every twenty seconds somebody is lifted, stroked, or let fall
#include "assets.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#define private public
#include "game/game.h"
#undef private
#ifndef OLD
#include "voices.h"
#endif
using namespace mind;
using T = Topic;
static const std::set<int> TO_HIM = {int(T::HandNear), int(T::Grabbed), int(T::Plead), int(T::Thrown), int(T::SleeveTug), int(T::Stroked), int(T::Wiped), int(T::Poked), int(T::Scissors), int(T::Press), int(T::KnowCruel), int(T::KnowKind),
    int(T::Hate), int(T::Demand), int(T::Contrary), int(T::Pocket), int(T::NewHome), int(T::Shake), int(T::Rebel), int(T::Cleaning), int(T::Boss), int(T::WarnHand), int(T::WarnGun), int(T::Appeal), int(T::BoxWish), int(T::Negotiate),
    int(T::HotBeg), int(T::HumanOw), int(T::HumanStop), int(T::HumanWhy), int(T::HumanSwear), int(T::HumanSorry), int(T::StripBeg), int(T::StripHate), int(T::Passed), int(T::NotChosen), int(T::Trust), int(T::PullFree), int(T::Scissors),
    int(T::Pinned), int(T::Unsold), int(T::Dark), int(T::Cruel), int(T::Shot), int(T::Stabbed), int(T::Torn), int(T::PartLost)};
int main(int argc, char** argv) {
    openAssets();
#ifndef OLD
    g_mapAsset = [](const char* n, size_t& size) -> const uint8_t* {
        static std::deque<Bytes> kept;
        Bytes b;
        if (!g_readAsset(n, b) || b.empty()) return nullptr;
        kept.push_back(std::move(b));
        return size = kept.back().size(), kept.back().data();
    };
#endif
    const int pit = argc > 1 ? atoi(argv[1]) : 0;
    const float minutes = argc > 2 ? float(atof(argv[2])) : 3;
    const uint64_t seed = argc > 3 ? strtoull(argv[3], nullptr, 10) : 5;
    const bool touch = argc > 4;
    g_dataDir = getenv("KESHII_DATA") ? getenv("KESHII_DATA") : "/tmp";
    auto g = std::make_unique<Game>();
    g->init(nullptr, seed), g->resize(2400, 1080);
    for (const char* f : {"/save.bin", "/now.bin"}) remove((g_dataDir + f).c_str());
    g->begin(), g->paused = false;
#ifndef OLD
    // nothing recorded here (a machine without the packages): then whatever is in the script counts as recorded, and what is counted is what they want to say
    Voices script;
    if (!g->takes.ready() && script.open()) { std::swap(g->bank, script.bank); for (Stage* s : {&g->factory, &g->pit, &g->home}) s->takes = nullptr; }
#endif
    static SceneView v;
    std::map<int, float> until;                                        // whose mouth is busy till when
    int said = 0, cry = 0, him = 0, bare = 0, slice = 0, all[4] = {}, worst = 1 << 30;
    float t = 0, talk = 0, next = 10;
    int held = -1;
    std::map<std::string, int> which;
    std::map<int, int> cries;
    auto step = [&] {
        Fx fx;
        v = {};
#ifdef OLD
        g->frame(1.f / 60, v, fx, [&](int who) { return until.count(who) && until[who] > t ? 0.5f : 0.f; });
#else
        g->frame(1.f / 60, v, fx, [&](int who) { Mouth m; m.level = until.count(who) && until[who] > t ? 0.5f : 0.f; return m; });
#endif
        t += 1.f / 60;
        for (const SoundReq& s : fx.sounds) {
            if (s.id != Snd::Count || s.gain < 0.02f) continue;
            float sec = 1;
            int kind = audio::TALK, id = -1;
            if (s.clip >= 0) { const audio::Clip& c = g->bank[s.clip]; kind = c.kind, id = c.id, sec = c.sec; }
#ifndef OLD
            if (s.line) sec = s.line->sec;
            if (s.clip < 0 && !s.line) continue;
#endif
            until[s.who] = t + sec;
            if (kind == audio::CRY) { cry++, cries[id]++; continue; }
            if (kind != audio::TALK && kind != audio::SPOKEN) continue;
            said++, talk += sec;
            bool h = kind == audio::SPOKEN && TO_HIM.count(id);
#ifndef OLD
            const std::string w = s.line ? s.line->text : s.clip >= 0 ? std::string(g->bank.text(s.clip)) : "";
            for (const char* k : {"人間", "にんげん", "あんた、", "その手", "旦那", "おじさん", "はなせ", "はなして"}) h |= w.find(k) != std::string::npos;
            if (kind == audio::TALK && id >= 0) for (Move m : {Move::HuCall, Move::HuWhy, Move::HuWish, Move::OfHuman, Move::OfHumanBack}) h |= id >= says::BASE[int(m)] && id < says::BASE[int(m)] + says::ARGS[int(m)];
            which[w]++;
            // one breath may hold more than one sentence; in 0.5 every recording was one
            bool in = false; int n = 0;
            for (size_t i = 0; i + 2 < w.size() + 2; i++) { const std::string c = w.substr(i, 3); if (c == "。" || c == "！" || c == "？" || i >= w.size()) n += in, in = false, i += 2; else if ((w[i] & 0xc0) != 0x80 && c != "…") in = true; }
            said += std::max(n, 1) - 1;
#endif
            him += h;
        }
    };
    for (int i = 0; i < 240; i++) step();
#ifdef OLD
    if (pit) g->go(View::Pit);
#else
    if (pit) g->stand({{-90.232f, -5.45f, -40.0f}, 0, -0.35f});
#endif
    for (int i = 0; i < 360; i++) step();
    said = cry = him = 0, talk = 0, cries.clear();
    const float t0 = t;
    Rng r(seed);
    double heads = 0; int looks = 0;                                     // how many there are to say anything
    while (t - t0 < minutes * 60) {
        step();
        if (Stage& p = pit ? g->pit : g->factory; (looks++, true)) for (auto& a : p.actors) heads += !a->e.dead && !a->hidden;
        if (touch && t - t0 > next) {
            Stage& s = g->stage();
            if (held >= 0) { if (Actor* a = s.find(held)) { a->held = false, s.phys.bodies[size_t(a->body)].held = false; } held = -1, next += 14; }
            else {
                std::vector<Actor*> l;
                for (auto& a : s.actors) if (!a->e.dead && !a->hidden && (a->place == AT_BELT || a->place == AT_TRAY || pit)) l.push_back(a.get());
                next += 6;
                if (!l.empty()) { Actor& a = *l[size_t(r.below(int(l.size())))]; s.feel(a, r.f() < 0.4f ? S_STROKE : r.f() < 0.5f ? S_TOUCH : S_GRAB, 0.7f, -1, s.shoulder(a)); }
            }
        }
        if (minutes >= 10 && t - t0 > float(slice + 1) * 300 - 0.01f) {
            printf("  %d to %d min: %d sentences, %d cries, %d to or about him; %.1f of them\n", slice * 5, slice * 5 + 5, said - all[0], cry - all[1], him - all[2], heads / std::max(looks, 1)), heads = 0, looks = 0;
            worst = std::min(worst, said - all[0]), all[0] = said, all[1] = cry, all[2] = him, slice++;
        }
    }
    printf("%s %s %.0f min seed %llu%s: %.1f sentences a minute (%.0f %% of the time), %.1f cries, %.1f to or about him; %zu different ones\n",
#ifdef OLD
           "0.5",
#else
           "now",
#endif
           pit ? "pit" : "works", double(minutes), static_cast<unsigned long long>(seed), touch ? " touched" : "", double(said) / minutes, double(100 * talk / (60 * minutes)), double(cry) / minutes, double(him) / minutes, which.size());
    printf("  cries by kind:");
    for (auto& [k, n] : cries) printf(" %d:%d", k, n);
    printf("\n");
#ifndef OLD
    int gone = 0;
    for (Stage* s : {&g->factory, &g->pit, &g->home}) gone += s->unsaid_;
    if (g->takes.ready() && gone) printf("FAIL %d sentences were chosen and nobody has recorded them\n", gone), bare = 1;
    if (minutes >= 10 && worst < said / std::max(slice, 1) / 4) printf("FAIL it grows silent\n"), bare = 1;
    if (cry > said) printf("FAIL more cries than sentences\n"), bare = 1;
#endif
    return bare;
}
