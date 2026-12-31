// Time goes on where nobody looks: at home while he works, in the works and in the pit while he is at home (REQUIREMENTS 583), and it does so
// on another core while the picture is being drawn (532, 538, 584).
//
// The frame hands out what is owed (meanwhile), the platform lets the other core begin once nobody needs the places any more (aside), and the next frame waits for it to be done
// before it touches anything (together). Without the platform's word everything is done on the spot, in the same order: the tests see no difference.
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include "game/game.h"

struct Game::Side {
    std::thread t;
    std::mutex m;
    std::condition_variable go, done;
    bool work = false, stop = false;
};
constexpr float STEP = 1.f / 30;           // coarser than under his eyes: nobody sees the difference, and it is half the work

Game::Game() = default;
Game::~Game() {
    if (!aside_) return;
    { std::lock_guard<std::mutex> g(aside_->m); aside_->stop = true; }
    aside_->go.notify_all();
    if (aside_->t.joinable()) aside_->t.join();
}
// So much time has passed at the places he does not see.
void Game::meanwhile(float dt) {
    if (phase != Phase::Work && phase != Phase::Home) { for (float& x : unseen_) x = 0; return; }
    for (Stage* s : {&factory, &pit, &home}) {
        float& x = unseen_[size_t(s->site)];
        if (inSight(s->site)) { x = 0; continue; }
        s->clockOf = s->site == HOME && phase == Phase::Home ? hour_ : hour();
        x = std::min(x + dt, 0.10f);                 // a machine that cannot keep up loses a little of it there, and not here
        owedStep_ |= x >= STEP;
    }
}
void Game::elsewhere() {
    const auto t0 = std::chrono::steady_clock::now();
    for (Stage* s : {&factory, &pit, &home}) {
        float& x = unseen_[size_t(s->site)];
        if (x < STEP) continue;
        x -= STEP;
        const vec3 was = s->watcher;
        const size_t n = unheard_.sounds.size();
        s->fluids.clearFrame(), s->watcher = {0, 900, 0};
        s->tick(STEP, {}, unheard_, nullptr);
        owe(*s);
        if (s->site == PIT && pitAwake_ > 0 && site_ == FACTORY)      // what happens below is heard faintly through the shaft
            for (size_t i = n; i < unheard_.sounds.size(); i++) if (SoundReq q = unheard_.sounds[i]; q.gain > 0.25f) q.gain *= 0.16f, q.at = CHUTE + vec3{0, -0.15f, 0}, q.pitch *= 0.94f, faint_.push_back(q);
        s->watcher = was, s->unseen_ += double(STEP);
    }
    sideMs_ += (std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count() - sideMs_) * 0.05f;
    owedStep_ = false;
}
void Game::aside() {
    if (!owedStep_) return;
    if (!aside_) {
        aside_ = std::make_unique<Side>();
        aside_->t = std::thread([this] {
            Side& s = *aside_;
            for (;;) {
                std::unique_lock<std::mutex> g(s.m);
                s.go.wait(g, [&] { return s.work || s.stop; });
                if (s.stop) return;
                g.unlock();
                elsewhere();
                g.lock(), s.work = false, g.unlock(), s.done.notify_all();
            }
        });
    }
    { std::lock_guard<std::mutex> g(aside_->m); aside_->work = true; }
    aside_->go.notify_one();
}
// Nobody is at it any more, and what came of it is known here.
void Game::together() {
    if (aside_) { std::unique_lock<std::mutex> g(aside_->m); aside_->done.wait(g, [&] { return !aside_->work; }); }
    if (owedStep_) elsewhere();
    owedClear_.insert(owedClear_.end(), unheard_.clearTiles.begin(), unheard_.clearTiles.end());
    unheard_ = {};
}
// What the machine has to spare, 0 to 1 and above: of the time for one picture, and of the warmth it can stand. Thought grows and shrinks with it.
void Game::spare(float busy, float warm) {
    const float to = clampf(1.35f - 0.9f * busy, 0.35f, 1.5f) * (1 - 0.75f * sat((warm - 0.75f) / 0.25f));
    heads.power += (std::max(to, 0.25f) - heads.power) * 0.02f;
}
