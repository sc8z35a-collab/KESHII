#include "audio/takes.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#define STB_VORBIS_HEADER_ONLY
#include "../third_party/stb_vorbis.c"

namespace audio {
struct Mark { std::string_view s; int end; };              // -1: only a space
static constexpr Mark MARKS[] = {{"、", Takes::Comma}, {"。", Takes::Stop}, {"？", Takes::Ask}, {"！", Takes::Shout}, {"…", Takes::Trail}, {"「", -1}, {"」", -1}, {"　", -1}, {" ", -1}, {"・", -1}};
static const Mark* markAt(std::string_view t, size_t i) {
    for (const Mark& m : MARKS) if (t.substr(i, m.s.size()) == m.s) return &m;
    return nullptr;
}
uint64_t Takes::key(std::string_view t, End& end) {
    uint64_t h = 1469598103934665603ull;
    end = Stop;
    bool ask = false, any = false;
    for (size_t i = 0; i < t.size();) {
        if (const Mark* m = markAt(t, i)) { if (m->end >= 0) { ask = (any && ask) || m->end == Ask, any = true, end = ask ? Ask : End(m->end); } i += m->s.size(); continue; }
        h = (h ^ uint8_t(t[i++])) * 1099511628211ull, end = Stop, any = ask = false;
    }
    return h;
}
bool Takes::add(const uint8_t* p, size_t n) {
    uint32_t head[2];
    if (n < 16) return false;
    std::memcpy(head, p, 8);
    if (std::memcmp(head, "KTK1", 4) || n < 8 + size_t(head[1]) * sizeof(Row) + 4) return false;
    File f{p, n, {}};
    size_t at = 8 + size_t(head[1]) * sizeof(Row);
    uint32_t k = 0;
    std::memcpy(&k, p + at, 4), at += 4;
    if (k > 256) return false;
    for (uint32_t i = 0, len = 0; i < k; i++) {
        if (at + 4 > n) return false;
        std::memcpy(&len, p + at, 4), at += 4;
        if (at + len > n) return false;
        f.heads.emplace_back(p + at, p + at + len), at += len;
    }
    const size_t was = rows_.size();
    rows_.resize(was + head[1]);
    std::memcpy(rows_.data() + was, p + 8, size_t(head[1]) * sizeof(Row));
    for (size_t i = was; i < rows_.size(); i++) {
        Row& r = rows_[i];
        r.file = uint32_t(files_.size());
        if (r.head >= f.heads.size() || r.at + r.bytes > n || r.end > Comma) { rows_.resize(was); return false; }
    }
    files_.push_back(std::move(f));
    std::sort(rows_.begin(), rows_.end(), [](const Row& a, const Row& b) { return a.key != b.key ? a.key < b.key : a.voice != b.voice ? a.voice < b.voice : a.end < b.end; });
    return true;
}
// A question is asked, and what goes on does not end; a stop, a shout and a voice that trails off may stand in for each other.
int Takes::one(uint64_t key, End end, int voice) const {
    int best = -1, cost = 100;
    for (auto i = std::lower_bound(rows_.begin(), rows_.end(), key, [](const Row& r, uint64_t k) { return r.key < k; }); i != rows_.end() && i->key == key; ++i) {
        if (i->voice != voice) continue;
        const int c = i->end == end ? 0 : (i->end == Ask) != (end == Ask) ? 9 : i->end == Comma ? 6 : end == Comma ? 4 : 1;
        if (c < cost) cost = c, best = int(i - rows_.begin());
    }
    return cost < 9 ? best : -1;
}
std::vector<voice::Part> Takes::find(std::string_view t, int voice) const {
    std::vector<uint32_t> cut{0};                          // where the sentence takes a breath
    for (size_t i = 0; i < t.size();) {
        const Mark* m = markAt(t, i);
        i += m ? m->s.size() : 1;
        if (m && m->end >= 0 && (i >= t.size() || !markAt(t, i) || markAt(t, i)->end < 0)) cut.push_back(uint32_t(i));
    }
    if (cut.back() != t.size()) cut.push_back(uint32_t(t.size()));
    std::vector<voice::Part> out;
    for (size_t i = 0; i + 1 < cut.size();) {
        size_t j = cut.size() - 1;
        int got = -1;
        End end = Stop;
        for (; j > i; j--) if (const uint64_t k = key(t.substr(cut[i], cut[j] - cut[i]), end); (got = one(k, end, voice)) >= 0) break;
        if (got < 0) return {};
        out.push_back({got, end == Comma ? 0.07f : end == Trail ? 0.34f : end == Ask ? 0.30f : 0.24f, cut[i], cut[j] - cut[i]}), i = j;
    }
    if (!out.empty()) out.back().gap = 0;
    return out;
}
bool Takes::decode(int i, Pcm& out) const {
    if (i < 0 || size_t(i) >= rows_.size()) return false;
    const Row& r = rows_[size_t(i)];
    const File& f = files_[r.file];
    std::vector<uint8_t> whole = f.heads[r.head];
    whole.insert(whole.end(), f.p + r.at, f.p + r.at + r.bytes);
    short* pcm = nullptr;
    int ch = 0, rate = 0, n = stb_vorbis_decode_memory(whole.data(), int(whole.size()), &ch, &rate, &pcm);
    if (n <= 0 || !pcm) return false;
    out.channels = ch, out.rate = rate, out.s.assign(pcm, pcm + size_t(n) * size_t(ch));
    std::free(pcm);
    return true;
}
}  // namespace audio
