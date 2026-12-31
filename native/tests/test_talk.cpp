// Conversations to read along: every line as its move, argument and the one it is about. tools/voice/read.py turns them into sentences.
#include "why.h"
#include "assets.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>

#include "game/stage.h"
#include "voices.h"

int main(int argc, char** argv) {
    openAssets();
    auto voices = std::make_unique<Voices>();
    if (!voices->open()) { printf("no words\n"); return 1; }
    const uint64_t seed = argc > 1 ? strtoull(argv[1], nullptr, 10) : 1;
    const float minutes = argc > 2 ? float(atof(argv[2])) : 4;
    const int where = argc > 3 ? atoi(argv[3]) : HOME;
    TilePool pool;
    int next = 100;
    Stage s;
    s.rng = Rng(seed), s.tiles = &pool, s.nextId = &next;
    voices->give(s);
    if (where == HOME) s.buildHome(2, false);
    else s.build(where);
    for (int i = 0; i < 6; i++) {
        auto a = std::make_unique<Actor>();
        a->e.birth(i + 1, seed * 131 + uint64_t(i), int(i) % 20, 0.5f);
        a->e.months = 34, a->e.mind.social = 0.4f, a->place = where == HOME ? mind::AT_HOME : mind::AT_PIT;
        a->purse = {s.rng.chance(0.5f) ? 0.6f : 0.f, s.rng.chance(0.6f) ? 0.9f : 0.1f};
        s.spawn(std::move(a), {-0.12f + 0.05f * float(i), where == HOME ? s.plan().level(0) : 0, where == HOME ? 0.02f : -0.2f}, s.rng.range(-1, 1));
    }
    // what some of them have been through before we look in
    if (where == HOME) {
        namespace T = says::Tide;
        const int EVENTS_[] = {T::CatChase, T::CrumbFound, T::HStroke, T::SpiderSeen, T::View, T::Lost, T::AntSeen, T::HCrush, T::Hideout, T::BadDream, T::Repelled, T::Robbed};
        for (int i = 0; i < 6; i++) for (int k = 0; k < 2; k++) {
            const int w = EVENTS_[(int(seed) * 5 + i * 2 + k) % 12];
            s.tide(*s.actors[size_t(i)], w, says::EVENTS[w].own ? s.actors[size_t(i)]->e.id : -1, {-1.36f + 6 * float(k), -3.8f * float(k), -6.0f - 8 * float(k)}, 0.6f + 0.3f * float(k));
        }
    }
    float clock = 0;
    std::map<uint64_t, int> pairs;
    int lines = 0;
    s.onLine = [&](const Actor& a, const Actor& o, const Line& l) {
        const uint64_t key = uint64_t(std::min(a.e.id, o.e.id)) << 32 | uint64_t(std::max(a.e.id, o.e.id));
        (void)key, lines++;
        float w[audio::PERSONAS];
        a.e.mind.persona(w);
        int p = 0;
        for (int i = 1; i < audio::PERSONAS; i++) if (w[i] > w[p]) p = i;
        printf("L %.1f %d %d %d %d %d %d %d %d %d %d %d\t%s\n", double(clock), a.e.id, o.e.id, int(l.move), l.arg, l.about, int(l.topic), p, l.link, l.subj, l.spot, l.so, a.words.c_str());
    };
    std::map<int, std::string> last;
    s.eye = {0, 0.15f, 0.5f}, s.lens = {0, 0.05f, 0};
    int words = 0, cries = 0;
    for (int i = 0; i < int(minutes * 3600); i++) {
        Fx fx;
        s.fluids.clearFrame();
        s.tick(1.f / 60, {}, fx, nullptr);
        SceneView v;
        if (i % 6 == 0) s.draw(v);
        clock += 1.f / 60;
        for (auto& q : fx.sounds) if (q.id == Snd::Count && q.clip != -2) cries++;
        for (auto& a : s.actors) {
            const std::string d = a->e.dead ? "dead" : a->will.busy ? will::name(a->will.now.deed) : "-";
            if (d != last[a->e.id]) last[a->e.id] = d, printf("D %.1f %d %s %d\n", double(clock), a->e.id, d.c_str(), a->will.busy ? a->will.now.who : -1);
        }
    }
    printf("W composed %d passed %d doubted %d farthest %d echoed %d bridged %d parts %d joint %d shelved %d resumed %d peace %d kinds %zu swayed %.2f\n", s.composed_, s.passed_, s.doubted_, s.farthest_, s.echoed_, s.bridged_, s.parts_, s.joint_, s.shelved_, s.resumed_, s.peaces_, s.kinds_.size(), double(s.swayed_));
    printf("E lines %d cries %d words %d alive %d\n", lines, cries, words, int(std::count_if(s.actors.begin(), s.actors.end(), [](auto& a) { return !a->e.dead; })));
}
