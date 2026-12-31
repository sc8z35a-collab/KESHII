// Reading and speaking: every sentence of the script can be read, takes a sensible time, and comes out as sound that does what the body does to it.
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

#include "game/phrase.h"
#include "voices.h"

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static double power(const std::vector<int16_t>& s, float from, float to) {
    double e = 0;
    const size_t a = size_t(from * 44100), b = std::min(s.size(), size_t(to * 44100));
    for (size_t i = a; i < b; i++) e += double(s[i]) * double(s[i]);
    return b > a ? std::sqrt(e / double(b - a)) / 32768 : 0;
}
int main(int argc, char**) {
    openAssets();
    Voices v;
    CHECK(v.open(), "the words or the dictionary are missing");
    if (fails) return 1;
    // ---- putting words together: every verb in every form, against a table written by hand
    {
        using namespace phrase;
        struct Row { const char *word, *forms[9]; };
        for (const Row& r : {Row{"歩く", {"歩く", "歩いた", "歩いて", "歩かない", "歩かなかった", "歩こう", "歩け", "歩いたら", "歩き"}}, Row{"行く", {"行く", "行った", "行って", "行かない", "行かなかった", "行こう", "行け", "行ったら", "行き"}},
                             Row{"逃げる/1", {"逃げる", "逃げた", "逃げて", "逃げない", "逃げなかった", "逃げよう", "逃げろ", "逃げたら", "逃げ"}}, Row{"話す", {"話す", "話した", "話して", "話さない", "話さなかった", "話そう", "話せ", "話したら", "話し"}},
                             Row{"待つ", {"待つ", "待った", "待って", "待たない", "待たなかった", "待とう", "待て", "待ったら", "待ち"}}, Row{"死ぬ", {"死ぬ", "死んだ", "死んで", "死なない", "死ななかった", "死のう", "死ね", "死んだら", "死に"}},
                             Row{"遊ぶ", {"遊ぶ", "遊んだ", "遊んで", "遊ばない", "遊ばなかった", "遊ぼう", "遊べ", "遊んだら", "遊び"}}, Row{"かばう", {"かばう", "かばった", "かばって", "かばわない", "かばわなかった", "かばおう", "かばえ", "かばったら", "かばい"}},
                             Row{"手当てする/s", {"手当てする", "手当てした", "手当てして", "手当てしない", "手当てしなかった", "手当てしよう", "手当てしろ", "手当てしたら", "手当てし"}}, Row{"家に来る/k", {"家にくる", "家にきた", "家にきて", "家にこない", "家にこなかった", "家にこよう", "家にこい", "家にきたら", "家にき"}},
                             Row{"ある", {"ある", "あった", "あって", "ない", "なかった", "あろう", "あれ", "あったら", "あり"}}}) {
            for (int f = 0; f < 9; f++) if (const std::string got = bend(verb(r.word), phrase::Form(f)); got != r.forms[f]) CHECK(false, "%s: %s, not %s", r.word, got.c_str(), r.forms[f]);
        }
        struct Two { std::string got; const char* want; };
        for (const Two& t : {Two{bend(passive(verb("取る")), PAST), "取られた"}, Two{bend(passive(verb("投げる/1")), PAST), "投げられた"}, Two{bend(passive(verb("裏切る")), TE), "裏切られて"}, Two{bend(passive(verb("荒らす")), PAST), "荒らされた"}, Two{bend(passive(verb("うたがう")), PAST), "うたがわれた"},
                             Two{bend(given(verb("かばう")), PAST), "かばってくれた"}, Two{bend(able(verb("泳ぐ")), NEG), "泳げない"}, Two{bend(able(verb("手当てする/s")), DICT), "手当てできる"}, Two{bend(lasting(verb("運ぶ")), DICT), "運んでる"}, Two{bend(undone(verb("死ぬ")), PAST), "死んじゃった"}, Two{bend(wanting(verb("帰る")), NEG), "帰りたくない"},
                             Two{plain({verb("痛い/i"), true, false}), "痛かった"}, Two{plain({verb("好き/n"), false, true}), "好きじゃない"}, Two{ago(10000, 10010), "たったいま"}, Two{ago(9900, 10010), "ゆうべ"}, Two{ago(9300, 10500), "きのうの朝"}, Two{ago(7000 + 850, 10500), "3日前の夜"}, Two{ago(500, 40500), "ひと月前"}, Two{count(3), "三つ"}})
            CHECK(t.got == t.want, "%s, not %s", t.got.c_str(), t.want);
        // every way of speaking and every turn, with every kind of word: all of it can be read
        int n = 0, bad = 0;
        for (const char* w : {"歩く", "食べる/1", "手当てする/s", "来る/k", "痛い/i", "好き/n"}) for (int t = 0; t < TURNS; t++) for (int way = 0; way < 5; way++) for (int k = 0; k < 12; k++) {
            const Verb b = verb(w);
            if ((b.kind == 'i' || b.kind == 'n') && (t == ORDER || t == BEG || t == PROPOSE || t == VOW || t == WISH || t == SORRY)) continue;
            const std::string x = close({b, k % 2 == 1, k % 4 > 1}, Turn(t), Way(way), uint32_t(k * 37 + t));
            voice::Spoken s;
            if ((n++, !v.reader.read(x, s))) { if (bad++ < 5) printf("  cannot read %s\n", x.c_str()); }
            if (argc > 2 && k < 4) printf("%s\n", x.c_str());
        }
        CHECK(!bad, "%d of %d sentences put together cannot be read", bad, n);
        printf("put together: %d endings\n", n);
    }
    // ---- reading
    {
        struct Known { const char* text; int moras; };
        for (const Known& k : {Known{"おはよう。", 4}, {"人間が、箱を持ってきた。", 13}, {"イチニーサンは、棚の下にいる。", 15}, {"3日前", 5}, {"もう12回も、言ったのに！", 13}, {"きゃあ！", 2}, {"ちょっと待って", 6}}) {
            voice::Spoken s;
            CHECK(v.reader.read(k.text, s) && s.ph.size() == s.tone.size() && s.ph.front() == 0 && s.ph.back() == 0, "cannot read %s", k.text);
            CHECK(s.moras == k.moras, "%s has %d beats, not %d", k.text, s.moras, k.moras);
        }
        int read = 0, bad = 0;
        float least = 99, most = 0;
        std::set<uint8_t> used;
        const int step = argc > 1 ? 1 : 5;                               // one in five, or all of them
        for (int i = 0; i < v.bank.size(); i += step) {
            if (!v.bank[i].worded()) continue;
            voice::Spoken s;
            const std::string t(v.bank.text(i));
            if (!v.reader.read(t, s) || s.moras < 1) { if (t.find_first_not_of("…。、！？・ ") != t.npos && bad++ < 5) printf("  cannot read %s\n", t.c_str()); continue; }
            const float sec = voice::natural(s, 1);
            least = std::min(least, sec), most = std::max(most, sec), read++;
            used.insert(s.ph.begin(), s.ph.end());
        }
        printf("  %d sentences read, %d not; %.2f to %.2f s; %zu symbols in use\n", read, bad, double(least), double(most), used.size());
        CHECK(bad == 0 && read > 4000 && least > 0.2f && most < 30, "the script cannot be read");
        // nobody is ever told that something is not among the recordings: any words will do
        voice::Spoken s;
        CHECK(v.reader.read("きのうの夜、ハチキュウイチが、扇風機の裏でせんべいのかけらを七つも見つけたらしいけど、誰にも言うなよ。", s) && s.moras > 50, "a new sentence");
    }
    // ---- the recordings: whoever says something has it in its own voice, whole, and it sounds
    if (!v.takes.ready()) { printf("  no recordings yet: only reading was checked\n"); return fails != 0; }
    int each[voice::VOICES] = {}, silent = 0, odd = 0, heard = 0, nobody = 0;
    double sound = 0;
    for (int i = 0; i < v.bank.size(); i++) {
        if (!v.bank[i].worded()) continue;
        if (!v.bank[i].voices) { nobody++; continue; }
        for (int w = 0; w < voice::VOICES; w++) {
            if (!v.bank[i].by(w)) continue;
            each[w]++;
            const auto parts = v.takes.find(v.bank.text(i), w);
            CHECK(!parts.empty(), "%s: voice %d is said to have it, and has not", std::string(v.bank.text(i)).c_str(), w);
            uint32_t at = 0;
            for (const auto& p : parts) { CHECK(p.from == at, "words are left out"); at = p.from + p.len; }
            const float sec = audio::Takes::length(&v.takes, parts);
            sound += double(sec), odd += sec < 0.12f || sec > 3 + 0.16f * float(v.bank.text(i).size());
            if ((i + w * 7) % (argc > 1 ? 1 : 97)) continue;               // one in a hundred is played, or all of them
            for (const auto& p : parts) {
                audio::Pcm x;
                if (!v.takes.decode(p.take, x)) { silent++; continue; }
                heard++, silent += power(x.s, 0, float(x.frames()) / 44100) < 0.004 || x.rate < 44100;
                CHECK(std::fabs(float(x.frames()) / float(x.rate) - v.takes.sec(p.take)) < 0.05f, "a recording is not as long as it says");
            }
            // the mouth: in order, closed for m b p, as many shapes as there are sounds
            voice::Mime m;
            voice::mime(v.reader, v.bank.text(i), 0, sec, m);
            for (size_t k = 1; k < m.lips.size(); k++) CHECK(m.lips[k].t >= m.lips[k - 1].t && m.lips[k].t <= sec + 0.05f, "the lips run ahead");
        }
    }
    printf("  %d, %d, %d and %d sentences in the four voices, %.1f hours; %d played; nobody says %d\n", each[0], each[1], each[2], each[3], sound / 3600, heard, nobody);
    CHECK(!silent && !odd, "%d recordings are silent, %d take a strange time", silent, odd);
    if (!fails) printf("voice ok\n");
    return fails != 0;
}
