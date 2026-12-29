#include "audio/bank.h"

#include <cstdlib>
#include <cstring>

#define STB_VORBIS_HEADER_ONLY
#include "../third_party/stb_vorbis.c"

namespace audio {
bool Bank::open(std::vector<uint8_t> file) {
    file_ = std::move(file), clips_.clear(), heads_.clear(), [&] { for (auto& k : by_) k.clear(); }();
    uint32_t head[2];
    if (file_.size() < 8) return false;
    std::memcpy(head, file_.data(), 8);
    if (std::memcmp(head, "KSN4", 4) || file_.size() < 8 + size_t(head[1]) * sizeof(Clip)) return false;
    clips_.resize(head[1]);
    std::memcpy(clips_.data(), file_.data() + 8, clips_.size() * sizeof(Clip));
    // every recording made with the same settings starts with the same 4 kB; they are kept once
    size_t at = 8 + clips_.size() * sizeof(Clip);
    uint32_t n = 0;
    auto word = [&](uint32_t& w) { if (at + 4 > file_.size()) return false; std::memcpy(&w, file_.data() + at, 4); at += 4; return true; };
    if (!word(n) || n > 256) { clips_.clear(); return false; }
    for (uint32_t k = 0, len = 0; k < n; k++) {
        if (!word(len) || at + len > file_.size()) { clips_.clear(); return false; }
        heads_.emplace_back(file_.data() + at, file_.data() + at + len), at += len;
    }
    for (size_t i = 0; i < clips_.size(); i++) {
        if (clips_[i].head >= heads_.size() || size_t(clips_[i].at) + clips_[i].bytes > file_.size() || clips_[i].kind >= KINDS) { clips_.clear(); return false; }
        auto& k = by_[clips_[i].kind];
        if (k.size() <= clips_[i].id) k.resize(clips_[i].id + size_t(1));
        k[clips_[i].id].push_back(int(i));
    }
    return true;
}
const std::vector<int>& Bank::of(Kind k, int id) const {
    static const std::vector<int> none;
    return id < 0 || size_t(id) >= by_[k].size() ? none : by_[k][size_t(id)];
}
int Bank::pick(Kind k, int id, int family, const float persona[PERSONAS], Rng& rng, int avoid) const {
    float sum = 0;
    const std::vector<int>& all = of(k, id);
    auto w = [&](int i) {
        const Clip& c = clips_[size_t(i)];
        if (c.family != 255 && c.family != family) return 0.f;
        float x = persona && c.who < PERSONAS ? persona[c.who] : 1.f;
        return i == avoid ? x * 0.02f : x;
    };
    for (int i : all) sum += w(i);
    if (sum <= 0) return -1;                               // nobody ever speaks with somebody else's voice
    float r = rng.f() * sum;
    for (int i : all)
        if ((r -= w(i)) <= 0) return i;
    return all.back();
}
bool Bank::decode(int i, Pcm& out) const {
    const Clip& c = clips_[size_t(i)];
    short* pcm = nullptr;
    std::vector<uint8_t> whole = heads_[c.head];
    whole.insert(whole.end(), file_.begin() + c.at, file_.begin() + c.at + c.bytes);
    int ch = 0, rate = 0, n = stb_vorbis_decode_memory(whole.data(), int(whole.size()), &ch, &rate, &pcm);
    if (n <= 0 || !pcm) return false;
    out.channels = ch, out.rate = rate, out.s.assign(pcm, pcm + size_t(n) * size_t(ch));
    std::free(pcm);
    return true;
}
}  // namespace audio
