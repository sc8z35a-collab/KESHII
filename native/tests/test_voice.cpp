// Reading and speaking: every sentence of the script can be read, takes a sensible time, and comes out as sound that does what the body does to it.
#include <cmath>
#include <cstdio>
#include <set>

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
// How much of it is a string that swings: the best agreement of a stretch with itself a little later, averaged over the loud stretches.
static float string(const std::vector<int16_t>& s) {
    double sum = 0;
    int n = 0;
    for (size_t at = 0; at + 2700 < s.size(); at += 1600) {
        double e = 0;
        for (size_t i = 0; i < 1300; i++) e += double(s[at + i]) * double(s[at + i]);
        if (e / 1300 < 900.0 * 900.0) continue;
        double best = 0;
        for (size_t lag = 110; lag < 640; lag += 2) {
            double x = 0, y = 0;
            for (size_t i = 0; i < 1300; i += 2) x += double(s[at + i]) * double(s[at + i + lag]), y += double(s[at + i + lag]) * double(s[at + i + lag]);
            best = std::max(best, 4 * x / (e + 2 * y));      // (x and y are taken from every other sample, e from all of them)
        }
        sum += best, n++;
    }
    return n ? float(sum / n) : 0;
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
    // ---- speaking
    voice::Speaker sp;
    if (v.net.empty()) { printf("  no voices yet: only reading was checked\n"); return fails != 0; }
    CHECK(sp.open(v.words.data(), v.words.size(), v.net.data(), v.net.size()), "the voices do not open");
    if (fails) return 1;
    float sound = 0, spent = 0;
    for (int who = 0; who < 2; who++) {
        voice::Line l;
        l.text = "おまえが助けてくれなかったら、もう死んでたよ。", l.manner.voice = uint8_t(who), l.seed = 7;
        const auto a = sp.speak(l), b = sp.speak(l);
        CHECK(a && b && a->s == b->s, "the same words in the same breath sound different");
        if (!a || !b) continue;
        sound += a->sec + b->sec, spent += a->spent + b->spent;
        CHECK(a->sec > 1.5f && a->sec < 5 && power(a->s, 0, a->sec) > 0.03, "voice %d: %.2f s, loudness %.3f", who, double(a->sec), power(a->s, 0, a->sec));
        const float plain = string(a->s);
        CHECK(plain > 0.55f, "voice %d has no string in it: %.2f", who, double(plain));
        // it is ready when it was said to be
        for (float want : {a->sec * 0.9f, a->sec * 1.15f}) { l.sec = want; const auto c = sp.speak(l); CHECK(c && std::fabs(c->sec - want) < 0.12f * want, "%.2f s instead of %.2f", c ? double(c->sec) : 0, double(want)); }
        l.sec = 0;
        voice::Line w = l;
        w.state.whisper = 1;
        if (const auto c = sp.speak(w)) CHECK(string(c->s) < plain - 0.15f, "a whisper swings like a voice: %.2f and %.2f", double(string(c->s)), double(plain));
        w = l, w.state.gasp = 1;
        if (const auto c = sp.speak(w)) CHECK(c->sec > a->sec * 1.02f, "out of breath, and no pause: %.2f and %.2f s", double(c->sec), double(a->sec));
        w = l, w.state.stammer = 1;
        if (const auto c = sp.speak(w)) CHECK(c->sec > a->sec, "it does not stammer");
        // the mouth: in order, closed for m b p, as many shapes as there are sounds
        CHECK(a->lips.size() > 12, "only %zu shapes", a->lips.size());
        for (size_t i = 1; i < a->lips.size(); i++) CHECK(a->lips[i].t >= a->lips[i - 1].t && a->lips[i].t <= a->sec + 0.05f, "the lips run ahead");
        for (int k = 0; k < 9; k++) {                                     // whatever happens to it, there is a voice, and nothing breaks
            voice::Line x = l;
            x.seed = uint32_t(k), x.manner = {uint8_t(who), 0.8f + 0.05f * float(k), 0.1f * float(k), 0.1f * float(8 - k), 0.8f, 0.5f, 0.3f, 0.5f, 0.2f, 0, 1.5f};
            x.state = {{k == 0 ? 7.f : 0, k == 1 ? 7.f : 0, k == 2 ? 7.f : 0, k == 3 ? 7.f : 0, k == 4 ? 7.f : 0, k == 5 ? 7.f : 0}, k == 6 ? 1.f : 0, 1, k == 7 ? 1.f : 0, k == 8 ? 1.f : 0, 0.5f, 0.5f, 0.3f, 0.2f, 0.2f};
            const auto c = sp.speak(x);
            CHECK(c && c->sec > 1 && c->sec < 12 && power(c->s, 0, c->sec) > 0.02 && power(c->s, 0, c->sec) < 0.35, "voice %d state %d: %.2f s", who, k, c ? double(c->sec) : 0);
            if (c) sound += c->sec, spent += c->spent;
        }
    }
    printf("  %.1f s of speech in %.2f s: %.1f times as fast as it is spoken\n", double(sound), double(spent), double(sound / spent));
    if (!fails) printf("voice ok\n");
    return fails != 0;
}
