// Says a sentence: the words are read, given a mood and a body, and become sound on the spot. Nothing is recorded.
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "voice/net.h"
#include "voice/reader.h"

namespace voice {
enum Mood : uint8_t { ANGRY, DISGUSTED, AFRAID, HAPPY, SAD, SURPRISED, MOODS };
// What the mouth does while a symbol is said.
enum Lips : uint8_t { REST, A, I, U, E, O, PRESSED, HUM, TEETH, SHAPES };
struct Manner {                     // the habits of one throat, all its life
    uint8_t voice = 0;              // which of the two first voices
    float pace = 1;                 // how fast it talks
    float breathy = 0, creak = 0, hiss = 0, nasal = 0, dark = 0;      // air in the voice; a rattle at the end of sentences; sharp or dull s; through the nose; dull or bright
    float drawl = 0, clip = 0;      // draws out the last sound, or bites it off
    float even = 0;                 // -1 every sentence quite different, 1 always the same tune
    float pauses = 1;               // how long it stops at a comma
};
struct State {                      // what its body and heart do to the voice just now, 0 to 1 (moods as strong as they like: 1 clearly, 5 beside itself)
    float mood[MOODS] = {};
    float whisper = 0, tremble = 0, gasp = 0, sob = 0, strain = 0, hoarse = 0, drowsy = 0, stammer = 0, muffled = 0;
};
struct Line {
    std::string text;
    Manner manner;
    State state;
    float sec = 0;                  // how long it should take; 0: as long as it likes
    uint32_t seed = 1;
};
struct Voiced {
    std::vector<int16_t> s;         // 44100 a second
    struct Shape { float t; Lips lips; };
    std::vector<Shape> lips;        // from this moment on
    std::vector<float> beats;       // the syllables that carry the words
    float sec = 0, spent = 0;       // its length; how long the making took
};
class Speaker {
  public:
    bool open(const uint8_t* words, size_t nWords, const uint8_t* net, size_t nNet);
    bool ready() const { return net_.ready() && reader_.ready(); }
    std::shared_ptr<Voiced> speak(const Line& l);           // one thread at a time
    Reader& reader() { return reader_; }

  private:
    Reader reader_;
    Net net_;
};
float natural(const Spoken& s, float pace);                  // about how long it takes, without making it
}  // namespace voice
