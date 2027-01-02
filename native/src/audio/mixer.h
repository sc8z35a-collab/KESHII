// Mixes voices, effects and layers for two small loudspeakers or a pair of headphones.
// The game thread calls frame(); render() runs on the audio thread. In between one worker decodes the cries and noises, and another one
// the sentences, which are recordings too (audio/takes.h) or, where there is none, made on the spot (voice/live.h).
#pragma once
#include <atomic>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>

#include "audio/bank.h"
#include "audio/takes.h"
#include "voice/live.h"
#include "voice/speaker.h"

namespace audio {
constexpr int RATE = 48000;
// Where a mouth is just now, and what is around it. A voice goes on for seconds, and meanwhile its owner runs, falls, is picked up or shut in.
struct Spot {
    int who = -1;
    vec3 at, v;                    // m, m/s
    float wall = 0, hand = 0, water = 0;      // behind what (as SoundReq::wall), how much of the mouth fingers cover, how much of it is under water
    float away = 0;                // 0 speaks towards the ear .. 1 turns its back
    float shade = 0;               // how much longer the way round what stands in between is, m
    float jolt = 0;                // how hard its body is thrown about, g: the breath is pushed out of it and catches
};
struct Scene {
    std::vector<Spot> spots;
    float loops[int(Loop::Count)] = {};
    vec3 ear, right{1, 0, 0};
    float muffle = 0, gain = 1;
    int site = 0;                  // decides the echo
    int focus = -1;                // the one being listened to; the others murmur
    float zoom = 1;                // how much nearer the picture brings them
};
class Mixer {
  public:
    ~Mixer();
    void open(const Bank* b, bool threaded, const Takes* takes = nullptr, const std::vector<uint8_t>* words = nullptr, const uint8_t* net = nullptr, size_t netSize = 0);
    void frame(const std::vector<SoundReq>& reqs, const Scene& s);
    Mouth mouth(int who) const;    // what the mouth of somebody is doing right now
    // How the speaking goes: sentences heard, those that never were, seconds of sound in them, seconds it took to get them, the longest wait for one.
    struct Throat { std::atomic<int> said{0}, dropped{0}, waiting{0}; std::atomic<float> sound{0}, spent{0}, late{0}; };
    const Throat& throat() const { return throat_; }
    float voicing() const { return throat_.sound > 0 ? throat_.spent / throat_.sound : 0; }      // seconds of work for a second of speech
    void render(float* out, int frames);

  private:
    using Sound = std::shared_ptr<const Pcm>;
    struct Play { Sound pcm; SoundReq r; float gain = 1; bool voice = false; std::shared_ptr<const voice::Mime> mime; std::shared_ptr<std::atomic<int>> made; };      // made: how much of it is there already, while it is still being made
    struct Source {
        Play p;
        double at = 0;
        float l = 0, r = 0, lp = 0, lq = 0, hp = 0, hpIn = 0, fade = 1, fadeV = 0;
        float ra = 0, rb = 0, top = 0, bend = 1, press = 0, gulp = 0;       // the hollow it sounds in, how bright, how high, how hard pushed
        Spot spot;
        int late = 0;                                                          // samples until the sound has come all the way
        bool on = false, fresh = true;
    };
    struct Said { std::atomic<int> who{-1}; std::atomic<float> level{0}, beat{0}; std::atomic<uint8_t> lips{0}; };
    struct Asked { SoundReq r; double at = 0; };
    Sound fetch(int clip);
    void prepare(const SoundReq& r);
    void work();
    void speak(const Asked& q);
    void talk();
    void push(Play p);
    void echo(float in, float& l, float& r);
    void first(float in, float& l, float& r);      // what the nearest walls throw back at once

    const Bank* bank_ = nullptr;
    std::unordered_map<int, Sound> fixed_;                                 // effects, always there
    std::deque<std::pair<int, Sound>> recent_;                             // voices, the last ones used
    std::vector<int> effect_[int(Snd::Count)];
    Sound layer_[int(Loop::Count)];
    double layerAt_[int(Loop::Count)] = {};
    float layerNow_[int(Loop::Count)] = {};
    int lastEffect_[int(Snd::Count)] = {};
    Rng rng_{77};
    // game -> worker
    std::mutex m_;
    std::condition_variable cv_;
    std::deque<SoundReq> asked_;
    std::thread thread_, tongue_;
    // ---- the one that speaks
    const Takes* takes_ = nullptr;
    voice::Reader reader_;                                                 // for the shapes of the mouth
    voice::Live live_;
    std::mutex sm_, pm_;
    std::condition_variable scv_;
    std::deque<Asked> lines_;
    std::unordered_map<int, uint32_t> broken_;                             // how often somebody has been broken off
    Throat throat_;
    double clock_ = 0;
    bool stop_ = false, threaded_ = false;
    std::atomic<bool> loaded_{false};                                      // effects and layers stay as they are from then on
    // worker -> audio
    static constexpr int RING = 128;
    Play ring_[RING];
    std::atomic<uint32_t> head_{0}, tail_{0};
    // game -> audio
    std::atomic<float> loops_[int(Loop::Count)] = {}, ear_[6] = {}, muffle_{0}, gain_{1};
    std::atomic<int> site_{0}, focus_{-1};
    std::atomic<float> zoom_{1};
    std::mutex wm_;
    std::vector<Spot> spots_;                                              // written by the game, copied by the audio thread when nobody is at it
    // audio thread only
    std::vector<Spot> here_;
    std::vector<float> tap_;
    size_t tapAt_ = 0;
    float early_ = 0.2f, size_ = 1;
    static constexpr int SOURCES = 40;
    Source src_[SOURCES];
    float heart_ = 0, limit_ = 1, gainNow_ = 0, muffleL_ = 0, muffleR_ = 0, wet_ = 0.1f, decay_ = 0.7f, damp_ = 0.4f;
    std::vector<float> line_[8];
    size_t pos_[8] = {};
    float low_[8] = {};
    Sound beat_;
    Said said_[SOURCES];
};
}  // namespace audio
