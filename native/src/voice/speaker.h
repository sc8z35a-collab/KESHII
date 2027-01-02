// What they say has been recorded beforehand (audio/takes.h) or is made on the spot (live.h). Here is what belongs to it: the words, what the body does to them, and the
// shapes of the mouth, which follow from how the words are read.
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "voice/reader.h"

namespace voice {
enum : int { VOICES = 4 };           // light and cheeky, thin and timid, rough and deep, soft and quiet: in the order of audio::Persona
enum Mood : uint8_t { ANGRY, DISGUSTED, AFRAID, HAPPY, SAD, SURPRISED, MOODS };
// What the mouth does while a symbol is said.
enum Lips : uint8_t { REST, A, I, U, E, O, PRESSED, HUM, TEETH, SHAPES };
struct State {                      // what its body and heart do to the voice just now, 0 to 1 (moods as strong as they like: 1 clearly, 5 beside itself)
    float mood[MOODS] = {};
    float whisper = 0, tremble = 0, gasp = 0, sob = 0, strain = 0, hoarse = 0, drowsy = 0, stammer = 0, muffled = 0;
};
struct Part { int take = -1; float gap = 0; uint32_t from = 0, len = 0; };      // one recording, the pause after it, and which of the words it says
struct Line {
    std::string text;
    std::vector<Part> parts;        // the recordings, one after another; none: there is no recording of it, and it is made on the spot
    float sec = 0;                  // how long it takes
    State state;                    // for that: how it feels
    uint32_t seed = 1;
};
struct Mime {                       // what can be seen of it
    struct Shape { float t; Lips lips; };
    std::vector<Shape> lips;        // from this moment on
    std::vector<float> beats;       // the syllables that carry the words
};
Lips lipsOf(uint8_t ph);
float natural(const Spoken& s, float pace);                                     // about how long it takes to say that
void mime(Reader& r, std::string_view text, float at, float sec, Mime& m);      // adds the shapes of what is said from `at` on, for so long
}  // namespace voice
