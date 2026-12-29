// Every recording of the game, in one file (tools/voice/pack.py).
#pragma once
#include <vector>

#include "audio/sounds.h"
#include "audio/topics.h"
#include "core/math.h"

namespace audio {
enum Kind : uint8_t { EFFECT, LAYER, SPOKEN, CRY, TALK, NAME, KINDS };      // TALK: id = says::BASE[move] + argument; NAME: id = which number
enum Persona : uint8_t { ANYONE, CHEEKY, WEEPER, TOUGH, GENTLE, PERSONAS };
struct Clip {
    uint32_t at = 0, bytes = 0;
    float sec = 0;
    uint16_t id = 0;
    uint8_t kind = 0, family = 255, who = 0, head = 0;   // head: which of the shared stream headers comes before it
    uint16_t level = 1000;         // thousandths
    float gain() const { return float(level) * 0.001f; }
};
static_assert(sizeof(Clip) == 20);
struct Pcm {
    std::vector<int16_t> s;
    int channels = 1, rate = 48000;
    int frames() const { return int(s.size()) / channels; }
};
class Bank {
  public:
    bool open(std::vector<uint8_t> file);
    bool ready() const { return !clips_.empty(); }
    int size() const { return int(clips_.size()); }
    const Clip& operator[](int i) const { return clips_[size_t(i)]; }
    // Persona weights decide who would say it that way; -1 when there is nothing in this very voice.
    bool has(Kind k, int id, int family) const { for (int i : of(k, id)) if (clips_[size_t(i)].family == family || clips_[size_t(i)].family == 255) return true; return false; }
    int pick(Kind k, int id, int family, const float persona[PERSONAS], Rng& rng, int avoid = -1) const;
    int variations(Kind k, int id) const { return int(of(k, id).size()); }
    bool decode(int i, Pcm& out) const;

  private:
    const std::vector<int>& of(Kind k, int id) const;
    std::vector<uint8_t> file_;
    std::vector<Clip> clips_;
    std::vector<std::vector<uint8_t>> heads_;
    std::vector<std::vector<int>> by_[KINDS];
};
}  // namespace audio
