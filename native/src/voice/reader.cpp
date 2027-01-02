#include "voice/reader.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

extern "C" {
#include "jpcommon.h"
#include "njd.h"
#include "text2mecab.h"
#include "mecab2njd.h"
#include "njd2jpcommon.h"
#include "njd_set_accent_phrase.h"
#include "njd_set_accent_type.h"
#include "njd_set_digit.h"
#include "njd_set_long_vowel.h"
#include "njd_set_pronunciation.h"
#include "njd_set_unvoiced_vowel.h"
}

namespace voice {
namespace {
struct Entry { uint16_t cls; int16_t cost; uint32_t feat; };
struct Class { uint16_t l, r; uint32_t name; };
enum { TABLE, ENTRIES, CLASSES, NAMES, FEATS, MATRIX, KINDS, CHARS, UNKNOWN, PARTS };
template <class T> const T* as(const uint8_t* p) { return reinterpret_cast<const T*>(p); }

void put(std::string& s, char32_t c) {
    if (c < 0x80) s += char(c);
    else if (c < 0x800) s += char(0xC0 | c >> 6), s += char(0x80 | (c & 63));
    else if (c < 0x10000) s += char(0xE0 | c >> 12), s += char(0x80 | (c >> 6 & 63)), s += char(0x80 | (c & 63));
    else s += char(0xF0 | c >> 18), s += char(0x80 | (c >> 12 & 63)), s += char(0x80 | (c >> 6 & 63)), s += char(0x80 | (c & 63));
}
char32_t take(const char*& p, const char* end) {
    const uint8_t c = uint8_t(*p++);
    const int n = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
    char32_t r = n == 0 ? c : n == 1 ? c & 31 : n == 2 ? c & 15 : c & 7;
    for (int i = 0; i < n && p < end; i++) r = r << 6 | (uint8_t(*p++) & 63);
    return r;
}
// 1234 -> 千二百三十四, as it is said
void number(std::string& out, std::u32string_view d) {
    static constexpr std::string_view ONE[] = {"零", "一", "二", "三", "四", "五", "六", "七", "八", "九"}, TEN[] = {"", "十", "百", "千"}, BIG[] = {"", "万", "億", "兆", "京"};
    while (d.size() > 1 && d[0] == '0') d.remove_prefix(1);
    if (d.size() > 20) { for (char32_t c : d) out += ONE[c - '0']; return; }
    if (d == U"0") { out += ONE[0]; return; }
    for (size_t left = d.size(); left > 0;) {
        const size_t n = (left - 1) % 4 + 1;
        bool some = false;
        for (size_t i = 0; i < n; i++, left--) {
            const int v = int(d[d.size() - left] - '0');
            if (!v) continue;
            const size_t t = n - 1 - i;
            some = true;
            if (v > 1 || t == 0) out += ONE[v];
            out += TEN[t];
        }
        if (some) out += BIG[left / 4];
    }
}
// a mora in katakana: consonant, vowel
struct Mora { std::string_view kana; uint8_t c, v; };
enum : uint8_t { N_ = 5, a = 8, b = 19, by = 20, ch = 22, d = 23, dy = 25, e = 26, f = 34, g = 35, gy = 36, h = 37, hy = 39, i = 40, j = 55, k = 57, ky = 58, m = 60, my = 61, n = 62, ny = 64, o = 65, p = 71, py = 72, q = 73, r = 74, ry = 75, s = 76, sh = 77, t = 78, ts = 80, ty = 81, u = 82, w = 97, y = 99, z = 100, V = 93, UNK = 111, NONE = 255 };
constexpr Mora MORAS[] = {
    {"ヴォ", V, o}, {"ヴェ", V, e}, {"ヴィ", V, i}, {"ヴァ", V, a}, {"ヴョ", by, o}, {"ヴュ", by, u}, {"ヴャ", by, a}, {"リョ", ry, o}, {"リュ", ry, u}, {"リャ", ry, a}, {"リェ", ry, e}, {"ミョ", my, o}, {"ミュ", my, u}, {"ミャ", my, a}, {"ミェ", my, e},
    {"フォ", f, o}, {"フェ", f, e}, {"フィ", f, i}, {"ファ", f, a}, {"ピョ", py, o}, {"ピュ", py, u}, {"ピャ", py, a}, {"ピェ", py, e}, {"ビョ", by, o}, {"ビュ", by, u}, {"ビャ", by, a}, {"ビェ", by, e}, {"ヒョ", hy, o}, {"ヒュ", hy, u}, {"ヒャ", hy, a}, {"ヒェ", hy, e},
    {"ニョ", ny, o}, {"ニュ", ny, u}, {"ニャ", ny, a}, {"ニェ", ny, e}, {"ドゥ", d, u}, {"トゥ", t, u}, {"デョ", dy, o}, {"デュ", dy, u}, {"デャ", dy, a}, {"ディ", d, i}, {"テョ", ty, o}, {"テュ", ty, u}, {"テャ", ty, a}, {"ティ", t, i},
    {"ツォ", ts, o}, {"ツェ", ts, e}, {"ツィ", ts, i}, {"ツァ", ts, a}, {"チョ", ch, o}, {"チュ", ch, u}, {"チャ", ch, a}, {"チェ", ch, e}, {"ズィ", z, i}, {"スィ", s, i}, {"ジョ", j, o}, {"ジュ", j, u}, {"ジャ", j, a}, {"ジェ", j, e}, {"ショ", sh, o}, {"シュ", sh, u}, {"シャ", sh, a}, {"シェ", sh, e},
    {"グヮ", g, a}, {"クヮ", k, a}, {"ギョ", gy, o}, {"ギュ", gy, u}, {"ギャ", gy, a}, {"ギェ", gy, e}, {"キョ", ky, o}, {"キュ", ky, u}, {"キャ", ky, a}, {"キェ", ky, e}, {"ウォ", w, o}, {"ウェ", w, e}, {"ウィ", w, i}, {"イェ", y, e},
    {"ヴ", V, u}, {"ン", NONE, N_}, {"ワ", w, a}, {"ロ", r, o}, {"レ", r, e}, {"ル", r, u}, {"リ", r, i}, {"ラ", r, a}, {"ヨ", y, o}, {"ユ", y, u}, {"ヤ", y, a}, {"モ", m, o}, {"メ", m, e}, {"ム", m, u}, {"ミ", m, i}, {"マ", m, a}, {"ポ", p, o}, {"ボ", b, o}, {"ホ", h, o}, {"ペ", p, e}, {"ベ", b, e}, {"ヘ", h, e},
    {"プ", p, u}, {"ブ", b, u}, {"フ", f, u}, {"ピ", p, i}, {"ビ", b, i}, {"ヒ", h, i}, {"パ", p, a}, {"バ", b, a}, {"ハ", h, a}, {"ノ", n, o}, {"ネ", n, e}, {"ヌ", n, u}, {"ニ", n, i}, {"ナ", n, a}, {"ド", d, o}, {"ト", t, o}, {"デ", d, e}, {"テ", t, e}, {"ツ", ts, u}, {"ッ", NONE, q}, {"チ", ch, i}, {"ダ", d, a}, {"タ", t, a},
    {"ゾ", z, o}, {"ソ", s, o}, {"ゼ", z, e}, {"セ", s, e}, {"ズ", z, u}, {"ス", s, u}, {"ジ", j, i}, {"シ", sh, i}, {"ザ", z, a}, {"サ", s, a}, {"ゴ", g, o}, {"コ", k, o}, {"ゲ", g, e}, {"ケ", k, e}, {"グ", g, u}, {"ク", k, u}, {"ギ", g, i}, {"キ", k, i}, {"ガ", g, a}, {"カ", k, a}, {"オ", NONE, o}, {"エ", NONE, e},
    {"ウ", NONE, u}, {"イ", NONE, i}, {"ア", NONE, a}, {"ヲ", NONE, o}, {"ヱ", NONE, e}, {"ヰ", NONE, i}, {"ヮ", w, a}, {"ョ", y, o}, {"ュ", y, u}, {"ヅ", z, u}, {"ヂ", j, i}, {"ヶ", k, e}, {"ャ", y, a}, {"ォ", NONE, o}, {"ェ", NONE, e}, {"ゥ", NONE, u}, {"ィ", NONE, i}, {"ァ", NONE, a}};
constexpr std::string_view LONG = "ー";
// the symbols as Open JTalk writes them
uint8_t symbol(std::string_view x) {
    static const std::map<std::string_view, uint8_t> M = {{"N", N_}, {"a", a}, {"b", b}, {"by", by}, {"ch", ch}, {"cl", q}, {"d", d}, {"dy", dy}, {"e", e}, {"f", f}, {"g", g}, {"gy", gy}, {"h", h}, {"hy", hy}, {"i", i}, {"j", j}, {"k", k}, {"ky", ky}, {"m", m}, {"my", my}, {"n", n}, {"ny", ny}, {"o", o}, {"p", p},
        {"py", py}, {"r", r}, {"ry", ry}, {"s", s}, {"sh", sh}, {"t", t}, {"ts", ts}, {"ty", ty}, {"u", u}, {"w", w}, {"y", y}, {"z", z}, {"A", a}, {"I", i}, {"U", u}, {"E", e}, {"O", o}, {"v", V}, {"gw", g}, {"kw", k}};
    auto g_ = M.find(x);
    return g_ == M.end() ? uint8_t(UNK) : g_->second;
}
uint8_t punct(char c) { return c == '!' ? BANG : c == '?' ? WHAT : c == ',' ? COMMA : c == '.' ? STOP : c == '\'' ? QUOTE : c == '-' ? DASH : NONE; }
}  // namespace

struct Reader::Talk {
    NJD njd;
    JPCommon common;
    Talk() { NJD_initialize(&njd), JPCommon_initialize(&common); }
    ~Talk() { NJD_clear(&njd), JPCommon_clear(&common); }
};
Reader::Reader() : talk_(std::make_unique<Talk>()) {}
Reader::~Reader() = default;

bool Reader::open(const uint8_t* p, size_t n) {
    base_ = nullptr;
    if (n < 128) return false;
    const uint32_t* h = as<uint32_t>(p);
    if (h[0] != 0x4349444B || h[1] != 1 || h[9] != PARTS) return false;
    size_t at = 128;
    for (int x = 0; x < PARTS; x++) part_[x] = p + at, at += h[10 + x];
    if (at != n) return false;
    bits_ = h[2], ls_ = h[5], kinds_ = h[8], base_ = p;
    return true;
}

std::string Reader::plain(std::string_view in) {
    std::u32string x;
    for (const char *p = in.data(), *end = p + in.size(); p < end;) {
        char32_t c = take(p, end);
        if (c >= 0xFF01 && c <= 0xFF5E) c -= 0xFEE0;                     // full width letters and signs
        x += c;
    }
    std::string out;
    for (size_t at = 0; at < x.size(); at++) {
        const char32_t c = x[at];
        if (c >= '0' && c <= '9') {
            size_t to = at;
            while (to < x.size() && x[to] >= '0' && x[to] <= '9') to++;
            number(out, std::u32string_view(x).substr(at, to - at));
            if (to + 1 < x.size() && x[to] == '.' && x[to + 1] >= '0' && x[to + 1] <= '9') {
                static constexpr std::string_view ONE[] = {"零", "一", "二", "三", "四", "五", "六", "七", "八", "九"};
                out += "点";
                for (to++; to < x.size() && x[to] >= '0' && x[to] <= '9'; to++) out += ONE[x[to] - '0'];
            }
            at = to - 1;
            continue;
        }
        switch (c) {
            case U'：': case U'；': case ':': case ';': case U'・': case U'、': case ',': case U'·': out += ','; break;
            case U'。': case '\n': case '.': case '$': out += '.'; break;
            case U'…': out += "..."; break;
            case U'“': case U'”': case '"': case U'‘': case U'’': case '\'': case '(': case ')': case U'《': case U'》': case U'【': case U'】': case '[': case ']': case U'「': case U'」': out += '\''; break;
            case U'‐': case U'‒': case U'–': case U'—': case U'―': case U'−': case U'─': case U'━': case '-': out += '-'; break;
            case '!': case '?': out += char(c); break;
            case '~': case U'〜': case U'～': out += LONG; break;
            default:
                if ((c >= 0x3040 && c <= 0x30FF && c != 0x3099 && c != 0x309A) || (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3400 && c <= 0x4DBF) || c == 0x3005 || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= 0x370 && c <= 0x3FF)) put(out, c);
        }
    }
    return out;
}

// The cheapest way through: every word costs something, and so does every pair of kinds next to each other.
std::vector<std::string> Reader::words(const std::string& s) const {
    struct Node { int from, len, begin; const Entry* e; const Class* c; int cost, prev, next; };           // next: the one that ends at the same place
    const Entry* entries = as<Entry>(part_[ENTRIES]);
    const Class* classes = as<Class>(part_[CLASSES]);
    const uint32_t *table = as<uint32_t>(part_[TABLE]), *kinds = as<uint32_t>(part_[KINDS]), *unknown = as<uint32_t>(part_[UNKNOWN]);
    const int16_t* matrix = as<int16_t>(part_[MATRIX]);
    const uint8_t* chars = part_[CHARS];
    const int L = int(s.size());
    static const Class EDGE = {0, 0, 0};
    std::vector<Node> nodes = {{0, 0, 0, nullptr, &EDGE, 0, -1, -1}};
    std::vector<int> ends(size_t(L) + 1, -1);
    ends[0] = 0;
    // a character: what it is (which kinds it belongs to: low 18 bits, its first kind: 8, how many of them make a word: 4, all of a run: 1, always tried: 1) and how long
    auto kind = [&](int at, int& len) -> uint32_t {
        if (at >= L) { len = 0; return 0; }
        const char *q_ = s.data() + at, *z_ = q_;
        const char32_t c = take(q_, s.data() + L);
        len = int(q_ - z_);
        return kinds[chars[c < 0xFFFF ? c : 0]];
    };
    int one = 0;
    const uint32_t space = [&] { return kinds[chars[0x20]]; }();
    std::vector<int> fresh;
    auto connect = [&](int at, Node x) {
        int best = INT_MAX, who = -1;
        for (int l = ends[size_t(at)]; l >= 0; l = nodes[size_t(l)].next) {
            const int c = nodes[size_t(l)].cost + matrix[nodes[size_t(l)].c->r + ls_ * x.c->l] + (x.e ? x.e->cost : 0);
            if (c < best) best = c, who = l;
        }
        x.cost = best, x.prev = who;
        return x;
    };
    for (int at = 0; at < L; at++) {
        if (ends[size_t(at)] < 0) continue;
        // spaces go with the word that follows them
        int b0 = at, len = 0;
        uint32_t k0 = kind(b0, len);
        while (b0 < L && (k0 & space & 0x3FFFF)) b0 += len, k0 = kind(b0, len);
        std::vector<Node> found;
        auto add = [&](uint32_t v, int to) { for (uint32_t x = v >> 8; x < (v >> 8) + (v & 255); x++) found.push_back({b0, to - b0, at, &entries[x], &classes[entries[x].cls], 0, -1, -1}); };
        uint64_t hash = 0xcbf29ce484222325ull;
        for (int to = b0; to < L && to - b0 < 63;) {
            hash = (hash ^ uint8_t(s[size_t(to++)])) * 0x100000001b3ull;
            if (to < L && (uint8_t(s[size_t(to)]) & 0xC0) == 0x80) continue;
            const uint64_t x = hash ^ hash >> 29;
            for (uint32_t i_ = uint32_t(x) & ((1u << bits_) - 1); table[2 * i_ + 1]; i_ = (i_ + 1) & ((1u << bits_) - 1))
                if (table[2 * i_] == uint32_t(x >> 32)) { add(table[2 * i_ + 1], to); break; }
        }
        if (b0 >= L) break;
        if (found.empty() || (k0 >> 31 & 1)) {                              // something no dictionary knows
            const uint32_t word = unknown[k0 >> 18 & 255];
            const int first = b0 + len;
            int run = -1;
            if (k0 >> 30 & 1) {
                int to = first, n_ = 0, l_ = 0;
                uint32_t k_ = k0;
                for (;;) {
                    if (to >= L) break;
                    const uint32_t x = kind(to, l_);
                    if (!(k_ & x & 0x3FFFF)) break;
                    to += l_, n_++, k_ = x;
                }
                if (n_ <= 24) add(word, to);
                run = to;
            }
            int to = first;
            for (uint32_t x = 1; x <= (k0 >> 26 & 15) && to <= L; x++) {
                if (to == run) continue;
                add(word, to);
                int l_ = 0;
                const uint32_t k_ = kind(to, l_);
                if (to >= L || !(k0 & k_ & 0x3FFFF)) break;
                to += l_;
            }
            if (found.empty()) add(word, first);
        }
        fresh.clear();
        for (size_t x = found.size(); x-- > 0;) {                           // the last one found comes first, as in the original
            Node nd = connect(at, found[x]);
            const int to = nd.from + nd.len;
            nd.next = ends[size_t(to)];
            nodes.push_back(nd), ends[size_t(to)] = int(nodes.size()) - 1;
        }
    }
    (void)one;
    int last = L;
    while (last > 0 && ends[size_t(last)] < 0) last--;
    const Node eos = connect(last, {last, 0, last, nullptr, &EDGE, 0, -1, -1});
    std::vector<std::string> out;
    for (int x = eos.prev; x > 0; x = nodes[size_t(x)].prev) {
        const Node& nd = nodes[size_t(x)];
        const std::string w_ = s.substr(size_t(nd.from), size_t(nd.len));
        std::string r_ = w_ + "," + as<char>(part_[NAMES] + nd.c->name) + ",";
        const char* f_ = as<char>(part_[FEATS] + nd.e->feat);
        r_ += *f_ ? std::string(f_) : w_, f_ += strlen(f_) + 1;
        std::string read, said;
        for (int turn = 0; turn < 2; turn++) {
            std::string& z_ = turn ? said : read;
            for (; *f_; f_++) {
                const uint8_t c = uint8_t(*f_);
                if (c >= 0x80) put(z_, char32_t(0x30A0 + c - 0x80));
                else if (c == 1) z_ += "’";
                else if (c == 2) { for (int g_ = 1; g_ < 4; g_++) if (f_[g_] != ' ') z_ += f_[g_]; f_ += 3; }
                else z_ += char(c);
            }
            f_++;
        }
        r_ += "," + read + "," + (said.empty() ? read : said) + "," + f_, f_ += strlen(f_) + 1;
        if (*f_) r_ += std::string(",") + f_;
        out.push_back(r_);
    }
    std::reverse(out.begin(), out.end());
    return out;
}

bool Reader::read(std::string_view text, Spoken& out) {
    out.ph.clear(), out.tone.clear(), out.moras = 0;
    if (!base_) return false;
    const std::string line = plain(text);
    if (line.empty() || line.size() > 2000) return false;
    char wide[8192];
    text2mecab(wide, line.c_str());
    std::vector<std::string> w_ = words(wide);
    if (w_.empty()) return false;
    std::vector<char*> raw;
    for (std::string& x : w_) raw.push_back(x.data());
    NJD& njd = talk_->njd;
    mecab2njd(&njd, raw.data(), int(raw.size()));
    njd_set_pronunciation(&njd), njd_set_digit(&njd), njd_set_accent_phrase(&njd), njd_set_accent_type(&njd), njd_set_unvoiced_vowel(&njd), njd_set_long_vowel(&njd);

    // the symbols, with the stops and marks where they were written
    std::vector<uint8_t> ph;
    std::vector<int> firsts;
    static constexpr uint8_t BAR = 254;
    for (NJDNode* q_ = njd.head; q_; q_ = q_->next) {
        std::string_view said = q_->pron ? q_->pron : "";
        const std::string spelt = plain(q_->string ? q_->string : "");
        std::vector<uint8_t> mine;
        if (said == "、" || said == "？") {
            for (const char* c = spelt.data(); c < spelt.data() + spelt.size();) { const char32_t x = take(c, spelt.data() + spelt.size()); mine.push_back(x < 128 && punct(char(x)) != NONE ? punct(char(x)) : uint8_t(QUOTE)); }
        } else while (!said.empty()) {
            if (said.starts_with("’")) { said.remove_prefix(3); continue; }
            if (said.starts_with(LONG)) { mine.push_back(mine.empty() || mine.back() == BAR ? BAR : mine.back()), said.remove_prefix(3); continue; }
            bool hit = false;
            for (const Mora& x : MORAS) if (said.starts_with(x.kana)) { if (x.c != NONE) mine.push_back(x.c); mine.push_back(x.v), said.remove_prefix(x.kana.size()), hit = true; break; }
            if (!hit) { const char *c = said.data(), *z_ = c; const char32_t x = take(c, z_ + said.size()); if (x < 128 && punct(char(x)) != NONE) mine.push_back(punct(char(x))); said.remove_prefix(size_t(c - z_)); }
        }
        // a stroke at the beginning of a word draws out the end of the one before
        for (uint8_t& x : mine) if (x == BAR) x = &x != mine.data() ? (&x)[-1] : !ph.empty() && (vowel(ph.back()) || ph.back() == NN) ? ph.back() : uint8_t(DASH);
        ph.insert(ph.end(), mine.begin(), mine.end());
    }

    // high and low, from the accents of the phrases
    njd2jpcommon(&talk_->common, &njd);
    JPCommon_make_label(&talk_->common);
    const int n_ = JPCommon_get_label_size(&talk_->common);
    char** label = JPCommon_get_label_feature(&talk_->common);
    struct L { std::string p3; int a1 = -50, a2 = -50, a3 = -50, f1 = -50; };
    std::vector<L> ls(size_t(std::max(n_, 0)));
    for (int x = 0; x < n_; x++) {
        const char *z_ = label[x], *c = strchr(z_, '-'), *pl = c ? strchr(c, '+') : nullptr;
        L& l = ls[size_t(x)];
        if (c && pl) l.p3.assign(c + 1, pl);
        if (const char* A_ = strstr(z_, "/A:")) { int v1, v2, v3; if (sscanf(A_, "/A:%d+%d+%d/", &v1, &v2, &v3) == 3) l.a1 = v1, l.a2 = v2, l.a3 = v3; }
        if (const char* F_ = strstr(z_, "/F:")) { int v; if (sscanf(F_, "/F:%d_", &v) == 1) l.f1 = v; }
    }
    std::vector<std::pair<uint8_t, int>> tones;
    size_t from = 0;
    int now = 0;
    auto close = [&] {
        int lo = 0;
        for (size_t x = from; x < tones.size(); x++) lo = std::min(lo, tones[x].second);
        for (size_t x = from; x < tones.size(); x++) tones[x].second = std::clamp(tones[x].second - lo, 0, 1);
        from = tones.size(), now = 0;
    };
    for (size_t x = 0; x < ls.size(); x++) {
        const L& l = ls[x];
        if (l.p3 == "sil" || l.p3 == "pau") { close(); continue; }
        const uint8_t y_ = symbol(l.p3);
        tones.push_back({y_, now});
        const int next = x + 1 < ls.size() ? ls[x + 1].a2 : -50;
        if (l.a3 == 1 && next == 1 && (vowel(y_) || y_ == NN || y_ == LITTLE)) close();
        else if (l.a1 == 0 && next == l.a2 + 1 && l.a2 != l.f1) now--;
        else if (l.a2 == 1 && next == 2) now++;
    }
    close();
    JPCommon_refresh(&talk_->common), NJD_refresh(&njd);

    out.ph.push_back(PAUSE), out.tone.push_back(0);
    size_t at = 0;
    for (uint8_t x : ph) {
        int tone = 0;
        if (at < tones.size() && tones[at].first == x) tone = tones[at++].second;
        out.ph.push_back(x), out.tone.push_back(uint8_t(tone));
        out.moras += vowel(x) || x == NN || x == LITTLE;
    }
    out.ph.push_back(PAUSE), out.tone.push_back(0);
    return out.moras > 0;
}
}  // namespace voice
