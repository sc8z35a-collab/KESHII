// Says what nobody has recorded: any sentence, in the first voice, with what the heart and the body do to it just now.
#pragma once
#include "voice/speaker.h"
#include "voice/throat.h"

namespace voice {
class Live {
  public:
    bool open(const uint8_t* net, size_t n) { return throat_.open(net, n, 3); }
    bool ready() const { return throat_.ready(); }
    // 44100 a second; false: there is nothing in it that could be said. One thread at a time. `out` and `m` have their full length before the first
    // piece is there; so_far(samples) after every piece, false from it: that is enough, it has been broken off.
    bool speak(Reader& r, const Line& l, std::vector<int16_t>& out, Mime& m, const std::function<bool(int)>& so_far = {});

  private:
    Throat throat_;
};
}  // namespace voice
