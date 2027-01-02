// Everything they say, recorded beforehand in the one voice that all of them have, acted (tools/voice/act): which recording says which words. Made by tools/voice/act/pack_takes.py.
#pragma once
#include <atomic>
#include <cstdint>
#include <string_view>
#include <vector>

#include "audio/bank.h"
#include "voice/speaker.h"

namespace audio {
// How many sentences that nobody has recorded are waiting to be made on the spot (voice/live.h); -1: none can be.
inline std::atomic<int> g_making{-1};
class Takes {
  public:
    bool add(const uint8_t* p, size_t n);                  // one file; the bytes must stay where they are
    bool ready() const { return !rows_.empty(); }
    size_t size() const { return rows_.size(); }
    // The recordings that say these words one after another. The whole sentence at once where there is one, else as few as possible,
    // joined only where the sentence itself takes a breath. Empty: there are none.
    std::vector<voice::Part> find(std::string_view text) const;
    float sec(int i) const { return rows_[size_t(i)].sec; }
    bool decode(int i, Pcm& out) const;
    // Stops and commas are not said: they only tell how the voice ends.
    enum End : uint8_t { Stop, Ask, Shout, Trail, Comma };
    static uint64_t key(std::string_view text, End& end);
    static float length(const Takes* t, const std::vector<voice::Part>& p) { float s = 0; for (const auto& k : p) s += t->sec(k.take) + k.gap; return s; }

  private:
    struct Row { uint64_t key, at; uint32_t bytes; float sec; uint8_t end, voice, style, spare; uint32_t file; };
    static_assert(sizeof(Row) == 32);
    int one(uint64_t key, End end) const;
    std::vector<Row> rows_;                                // in the order of their keys
    struct File { const uint8_t* p; size_t n; };
    std::vector<File> files_;
};
}  // namespace audio
