// heard <seed> <seconds> <what> [pit]: plays like somebody does, and writes down whatever arrives at the player's ear. The same file is built against 0.5
// and against the newest state (build.sh), so that both are counted in the same way. what: idle (nobody touches anything) or play (picks up, strokes,
// shakes, throws, hurts, one after another, all the time).
#include "assets.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#define private public
#include "game/game.h"
#undef private
int main(int argc, char** argv) {
    openAssets();
    g_dataDir = "/nonexistent";
    auto g = std::make_unique<Game>();
    g->init(nullptr, uint64_t(atoi(argv[1])));
    const float secs = float(atof(argv[2]));
    const bool play = !strcmp(argv[3], "play"), pit = argc > 4 && !strcmp(argv[4], "pit");
    float t = -1, spoke = 0;
    vec2 finger{};
    int act = -1;
    auto step = [&] {
        Fx fx;
        SceneView v;
        g->frame(1.f / 60, v, fx, [](int) { return MOUTH; });
        t += 1.f / 60;
        if (t < 0) return;
        for (const SoundReq& r : fx.sounds) {
            if (r.id != Snd::Count || r.clip == -2 || !WORDY(r)) continue;
            const float d = length(r.at - g->ear), h = std::exp(-std::pow(std::max(d - 0.30f, 0.f) / 0.48f, 2.f)) * r.gain;
            if (h < 0.08f) continue;
            const audio::Clip* c = r.clip >= 0 ? &g->bank[r.clip] : nullptr;
            printf("%.1f\t%d\t%d\t%d\t%.2f\t%.1f\t%d\t%s\n", t, act, c ? int(c->kind) : -1, c ? int(c->id) : -1, h, SEC(r), r.who, TEXT(r).c_str());
            spoke += SEC(r);
        }
    };
    auto wait = [&](float s) { for (float e = t + s; t < e;) step(); };
    auto put = [&](int ph, vec2 p) { finger = p, g->touch(0, ph, p.x * 416, p.y * 416); };
    auto slide = [&](vec2 to, float s) { const vec2 from = finger; const int n = std::max(1, int(s * 60)); for (int i = 1; i <= n; i++) put(1, from + (to - from) * (float(i) / float(n))), step(); };
    auto near = [&](bool table) {                              // the one that is nearest to the player, and can be reached
        vec2 best{-1, -1};
        float d = 9;
        for (auto& a : g->stage().actors) {
            vec2 p{};
            if (a->hidden || a->e.dead || (table ? a->place != mind::AT_TABLE : a->place == mind::AT_TABLE && !pit) || !g->project(g->stage().boxOf(*a).c + vec3{0, 0.006f, 0}, p)) continue;
            if (p.x < 0.2f || p.x > g->aspect() - 0.2f || p.y < 0.1f || p.y > 0.95f) continue;
            if (const float k = length(g->stage().boxOf(*a).c - g->ear); k < d) d = k, best = p;
        }
        return best;
    };
    g->pw = 900, g->ph = 416;
    g->begin();
    for (int i = 0; i < 40 && (g->phase != Phase::Work || g->next_.on); i++) t = -1, wait(0.25f);
    t = -9;
    if (pit) g->go(View::Pit), wait(4);
    t = 0;
    if (!play) { act = 0; wait(secs); }
    const vec2 mid{1.08f, 0.55f}, up{1.08f, 0.38f};
    for (int k = 0; play && t < secs; k++) {
        act = 0, wait(9);                                      // looks on
        act = 1;                                               // picks one up, holds it before its face, and sets it down in the middle
        vec2 p = near(false);
        if (p.x < 0) { wait(6); continue; }
        put(0, p), wait(0.06f), slide(up, 0.9f), wait(5);
        if (k % 4 == 1) { act = 2; for (int i = 0; i < 8; i++) slide(up + vec2{i & 1 ? 0.12f : -0.12f, 0}, 0.09f); wait(2); }      // shakes it
        if (k % 4 == 3) { act = 3; for (int i = 0; i < 6; i++) put(1, finger + vec2{0.03f, 0.02f}), step(); put(2, finger), wait(6); continue; }      // throws it
        act = 1, slide(mid, 0.6f), wait(0.4f), put(2, finger), wait(4);
        p = near(!pit);
        if (p.x < 0) continue;
        if (k % 4 == 0) { act = 4; for (int j = 0; j < 3; j++) { put(0, p), step(), put(2, p), wait(1.2f); } wait(4); }            // pokes it
        if (k % 4 == 2) {                                      // hurts it
            act = 5;
            for (auto& a : g->stage().actors) if (vec2 q{}; !a->e.dead && !a->hidden && g->project(g->stage().boxOf(*a).c + vec3{0, 0.006f, 0}, q) && length(q - p) < 0.02f) { Fx fx; g->stage().hurt(*a, {-4, 34, 8}, 1.3f, fx), a->e.slash({-4, 34, 8}, {0, 0, 1}, normalize(vec3{0.5f, 1, 0}), 8, 4.5f); break; }
            wait(9);
        }
    }
    fprintf(stderr, "seed %s: %.0f s of voices in %.0f s\n", argv[1], spoke, t);
}
