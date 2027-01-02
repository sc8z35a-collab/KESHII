// Says what nobody has recorded: any sentence, in the first voice, with what the heart and the body do to it just now.
#pragma once
#include "voice/speaker.h"
#include "voice/throat.h"

namespace voice {
class Live {
  public:
    bool open(const uint8_t* net, size_t n) { return throat_.open(net, n, 3); }
    bool ready() const { return throat_.ready(); }
    // 44100 a second; false: there is nothing in it that could be said. One thread at a time.
    bool speak(Reader& r, const Line& l, std::vector<int16_t>& out, Mime& m);

  private:
    Throat throat_;
};
}  // namespace voice
