#include "audio/takes.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include <memory>

#include "opus.h"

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
    if (std::memcmp(head, "KTK2", 4) || n < 8 + size_t(head[1]) * sizeof(Row)) return false;
    const size_t was = rows_.size();
    rows_.resize(was + head[1]);
    std::memcpy(rows_.data() + was, p + 8, size_t(head[1]) * sizeof(Row));
    for (size_t i = was; i < rows_.size(); i++) {
        Row& r = rows_[i];
        r.file = uint32_t(files_.size());
        if (r.at + r.bytes > n || r.bytes < 10 || r.end > Comma) { rows_.resize(was); return false; }
    }
    files_.push_back({p, n});
    std::sort(rows_.begin(), rows_.end(), [](const Row& a, const Row& b) { return a.key != b.key ? a.key < b.key : a.voice != b.voice ? a.voice < b.voice : a.end < b.end; });
    return true;
}
// A question is asked, and what goes on does not end; a stop, a shout and a voice that trails off may stand in for each other.
int Takes::one(uint64_t key, End end) const {
    int best = -1, cost = 100;
    for (auto i = std::lower_bound(rows_.begin(), rows_.end(), key, [](const Row& r, uint64_t k) { return r.key < k; }); i != rows_.end() && i->key == key; ++i) {
        const int c = i->end == end ? 0 : (i->end == Ask) != (end == Ask) ? 9 : i->end == Comma ? 6 : end == Comma ? 4 : 1;
        if (c < cost) cost = c, best = int(i - rows_.begin());
    }
    return cost < 9 ? best : -1;
}
std::vector<voice::Part> Takes::find(std::string_view t) const {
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
        for (; j > i; j--) if (const uint64_t k = key(t.substr(cut[i], cut[j] - cut[i]), end); (got = one(k, end)) >= 0) break;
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
    // how much to leave out at the beginning, how many packets, how many samples; the length of every packet; the packets
    const uint8_t *p = f.p + r.at, *end = p + r.bytes;
    uint16_t skip = 0, packets = 0;
    uint32_t want = 0;
    std::memcpy(&skip, p, 2), std::memcpy(&packets, p + 2, 2), std::memcpy(&want, p + 4, 4), p += 8;
    std::vector<int> len(packets);
    for (int& l : len) { if (p >= end) return false; l = *p++; if (l & 128) { if (p >= end) return false; l = (l & 127) << 8 | *p++; } }
    int err = 0;
    const std::unique_ptr<OpusDecoder, void (*)(OpusDecoder*)> d(opus_decoder_create(48000, 1, &err), opus_decoder_destroy);
    if (!d || err != OPUS_OK || want > 48000u * 60) return false;
    std::vector<int16_t> pcm(size_t(skip) + want + 5760);
    size_t at = 0;
    for (int l : len) {
        if (l > end - p || at + 5760 > pcm.size()) break;
        const int n = opus_decode(d.get(), p, l, pcm.data() + at, 5760, 0);
        if (n < 0) return false;
        at += size_t(n), p += l;
    }
    if (at <= skip) return false;
    out.channels = 1, out.rate = 48000, out.s.assign(pcm.begin() + skip, pcm.begin() + std::ptrdiff_t(std::min(at, size_t(skip) + want)));
    return true;
}
}  // namespace audio
