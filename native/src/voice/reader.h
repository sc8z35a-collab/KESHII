// Reads a Japanese sentence as it is written and says how it is spoken: one symbol after another, each high or low.
// The words come from tools/voice/dict.py; how their accents run into each other is Open JTalk's (third_party/openjtalk).
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace voice {
struct Spoken {
    std::vector<uint8_t> ph, tone;      // symbol numbers of the reader's alphabet, 0 first and last; 0 low, 1 high
    int moras = 0;
};
enum Symbol : uint8_t { PAUSE = 0, NN = 5, LITTLE = 73, BANG = 103, WHAT = 104, COMMA = 106, STOP = 107, QUOTE = 108, DASH = 109 };
inline bool vowel(uint8_t p) { return p == 8 || p == 26 || p == 40 || p == 65 || p == 82; }                  // a e i o u
inline bool mark(uint8_t p) { return p == PAUSE || p >= BANG; }
class Reader {
  public:
    Reader();
    ~Reader();
    bool open(const uint8_t* p, size_t n);          // the bytes must stay where they are
    bool ready() const { return base_ != nullptr; }
    bool read(std::string_view text, Spoken& out);  // one thread at a time
    static std::string plain(std::string_view text);                    // numbers to words, signs to the few that are known
    std::vector<std::string> words(const std::string& wide) const;      // cut into words: "spelling,kind,...,reading,said,accent,chain"

  private:
    struct Talk;
    std::unique_ptr<Talk> talk_;
    const uint8_t* base_ = nullptr;
    const uint8_t* part_[9] = {};
    uint32_t bits_ = 0, ls_ = 0, kinds_ = 0;
};
}  // namespace voice
