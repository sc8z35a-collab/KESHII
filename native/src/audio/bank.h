// The sounds of the game (tools/voice/pack.py) and the sentences they have ready, as words (tools/voice/script.py).
#pragma once
#include <string_view>
#include <vector>

#include "audio/sounds.h"
#include "audio/topics.h"
#include "core/math.h"

namespace audio {
enum Kind : uint8_t { EFFECT, LAYER, SPOKEN, CRY, TALK, NAME, KINDS };      // TALK: id = says::BASE[move] + argument; NAME: id = which number
enum Persona : uint8_t { ANYONE, CHEEKY, WEEPER, TOUGH, GENTLE, PERSONAS };
struct Clip {
    uint32_t at = 0, bytes = 0;
    float sec = 0;                 // of a recording; how long a sentence takes is only known when it is spoken
    uint16_t id = 0;
    uint8_t kind = 0, voices = 0xff, who = 0, head = 0;   // voices: the bits of those who have recorded it; head: which of the shared stream headers comes before it
    uint8_t need = 0, odd = 0;     // what must be so for this sentence to be true (Claim in topics.h); the feeling it needs, if not that of its situation (moods.h)
    // ---- of a sentence
    uint8_t style = 0, loud = 0;   // 0 as usual, 1 angry, 2 disgusted, 3 afraid, 4 happy, 5 sad, 6 surprised; 0 as usual, 1 shouted, 2 under one's breath
    float weight = 0, pace = 1;    // how much of that, how fast
    bool worded() const { return kind == SPOKEN || kind == TALK || kind == NAME; }
    bool by(int voice) const { return voices >> voice & 1; }        // there is a recording of it in this voice
};
struct Pcm {
    std::vector<int16_t> s;
    int channels = 1, rate = 48000;
    int frames() const { return int(s.size()) / channels; }
};
class Takes;
class Bank {
  public:
    bool open(std::vector<uint8_t> file);                  // the recordings
    bool script(std::vector<uint8_t> file);                // after them: the sentences
    int voiced(const Takes& t, bool live = false);                            // then: the voices they are recorded in. What nobody has recorded nobody says. How many are left out
    std::string_view text(int i) const;                    // what it says; nothing if it is no sentence
    bool ready() const { return !clips_.empty(); }
    int size() const { return int(clips_.size()); }
    const Clip& operator[](int i) const { return clips_[size_t(i)]; }
    // Persona weights decide who would say it that way; -1 when there is nothing in this very voice.
    bool has(Kind k, int id, int voice) const { for (int i : of(k, id)) if (clips_[size_t(i)].by(voice)) return true; return false; }
    template <class Ok>
    int choose(Kind k, int id, int voice, const float persona[PERSONAS], Rng& rng, Ok&& ok) const {      // ok(i): how gladly this one is taken, 0: not at all
        float sum = 0;
        int got = -1;
        for (int i : of(k, id)) {
            const Clip& c = clips_[size_t(i)];
            if (!c.by(voice)) continue;
            const float x = (persona && c.who < PERSONAS ? persona[c.who] : 1.f) * ok(i);
            if (x > 0 && rng.f() * (sum += x) < x) got = i;
        }
        return got;
    }
    int pick(Kind k, int id, int voice, const float persona[PERSONAS], Rng& rng, int avoid = -1) const;
    const std::vector<int>& all(Kind k, int id) const { return of(k, id); }
    int variations(Kind k, int id) const { return int(of(k, id).size()); }
    bool decode(int i, Pcm& out) const;

  private:
    const std::vector<int>& of(Kind k, int id) const;
    std::vector<uint8_t> file_, script_;
    std::vector<Clip> clips_;
    std::vector<std::vector<uint8_t>> heads_;
    std::vector<std::vector<int>> by_[KINDS];
};
}  // namespace audio
