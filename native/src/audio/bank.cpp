#include "audio/bank.h"

#include "audio/takes.h"

#include <cstdlib>
#include <cstring>

#define STB_VORBIS_HEADER_ONLY
#include "../third_party/stb_vorbis.c"

namespace audio {
struct Recorded { uint32_t at, bytes; float sec; uint16_t id; uint8_t kind, family, who, head, need, odd; };
static_assert(sizeof(Recorded) == 20);
bool Bank::open(std::vector<uint8_t> file) {
    file_ = std::move(file), clips_.clear(), heads_.clear(), [&] { for (auto& k : by_) k.clear(); }();
    uint32_t head[2];
    if (file_.size() < 8) return false;
    std::memcpy(head, file_.data(), 8);
    if (std::memcmp(head, "KSN4", 4) || file_.size() < 8 + size_t(head[1]) * sizeof(Recorded)) return false;
    clips_.resize(head[1]);
    for (size_t i = 0; i < clips_.size(); i++) {
        Recorded r;
        std::memcpy(&r, file_.data() + 8 + i * sizeof r, sizeof r);
        Clip& c = clips_[i];
        c.at = r.at, c.bytes = r.bytes, c.sec = r.sec, c.id = r.id, c.kind = r.kind, c.voices = r.family == 255 ? 0xff : r.family & 16 ? uint8_t(1u << (r.family & 3)) : uint8_t(5u << (r.family & 1)), c.who = r.who, c.head = r.head, c.need = r.need, c.odd = r.odd;
    }
    // every recording made with the same settings starts with the same 4 kB; they are kept once
    size_t at = 8 + clips_.size() * sizeof(Recorded);
    uint32_t n = 0;
    auto word = [&](uint32_t& w) { if (at + 4 > file_.size()) return false; std::memcpy(&w, file_.data() + at, 4); at += 4; return true; };
    if (!word(n) || n > 256) { clips_.clear(); return false; }
    for (uint32_t k = 0, len = 0; k < n; k++) {
        if (!word(len) || at + len > file_.size()) { clips_.clear(); return false; }
        heads_.emplace_back(file_.data() + at, file_.data() + at + len), at += len;
    }
    for (size_t i = 0; i < clips_.size(); i++) {
        if (clips_[i].kind > CRY || clips_[i].kind == SPOKEN) { clips_.clear(); return false; }      // a file from the time when sentences were recorded
        if (clips_[i].head >= heads_.size() || size_t(clips_[i].at) + clips_[i].bytes > file_.size() || clips_[i].kind >= KINDS) { clips_.clear(); return false; }
        auto& k = by_[clips_[i].kind];
        if (k.size() <= clips_[i].id) k.resize(clips_[i].id + size_t(1));
        k[clips_[i].id].push_back(int(i));
    }
    return true;
}
bool Bank::script(std::vector<uint8_t> file) {
    struct Row { uint32_t at; uint16_t len, id; uint8_t kind, who, need, odd, style, weight, pace, loud; };
    static_assert(sizeof(Row) == 16);
    uint32_t head[3];
    if (file.size() < 12) return false;
    std::memcpy(head, file.data(), 12);
    const size_t first = 12 + size_t(head[1]) * sizeof(Row);
    if (std::memcmp(head, "KSC1", 4) || file.size() != first + head[2]) return false;
    for (uint32_t i = 0; i < head[1]; i++) {
        Row r;
        std::memcpy(&r, file.data() + 12 + i * sizeof r, sizeof r);
        if (size_t(r.at) + r.len > head[2] || r.kind >= KINDS) return false;
        Clip c;
        c.at = uint32_t(first) + r.at, c.bytes = r.len, c.id = r.id, c.kind = r.kind, c.who = r.who, c.need = r.need, c.odd = r.odd, c.style = r.style, c.loud = r.loud, c.weight = float(r.weight) / 20, c.pace = float(r.pace) / 100;
        auto& k = by_[r.kind];
        if (k.size() <= r.id) k.resize(r.id + size_t(1));
        k[r.id].push_back(int(clips_.size())), clips_.push_back(c);
    }
    script_ = std::move(file);
    return true;
}
std::string_view Bank::text(int i) const {
    if (i < 0 || size_t(i) >= clips_.size() || !clips_[size_t(i)].worded()) return {};
    return {reinterpret_cast<const char*>(script_.data()) + clips_[size_t(i)].at, clips_[size_t(i)].bytes};
}
const std::vector<int>& Bank::of(Kind k, int id) const {
    static const std::vector<int> none;
    return id < 0 || size_t(id) >= by_[k].size() ? none : by_[k][size_t(id)];
}
int Bank::voiced(const Takes& t, bool live) {
    int without = 0;
    for (size_t i = 0; i < clips_.size(); i++) if (Clip& c = clips_[i]; c.worded()) {
        c.voices = 0;
        const bool there = t.size() && !t.find(text(int(i))).empty();
        if (there || live) c.voices = 0xff;                            // (live: what nobody has recorded is said all the same, voice/live.h)
        without += !there;
    }
    return without;
}
int Bank::pick(Kind k, int id, int voice, const float persona[PERSONAS], Rng& rng, int avoid) const {
    float sum = 0;
    const std::vector<int>& all = of(k, id);
    auto w = [&](int i) {
        const Clip& c = clips_[size_t(i)];
        if (!c.by(voice)) return 0.f;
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
    if (c.worded()) return false;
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
