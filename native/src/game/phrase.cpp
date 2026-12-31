#include "game/phrase.h"

#include <algorithm>
#include <array>

namespace phrase {
namespace {
using S = std::string;
using V = std::string_view;
bool ends(V s, V e) { return s.size() >= e.size() && s.substr(s.size() - e.size()) == e; }
V cut(V s, size_t n = 3) { return s.substr(0, s.size() - n); }
// The row of the last sound of a verb: a i u e o, て-form and た-form.
struct Row { V u, a, i, e, o, te, ta; };
constexpr Row ROWS[] = {{"く", "か", "き", "け", "こ", "いて", "いた"}, {"ぐ", "が", "ぎ", "げ", "ご", "いで", "いだ"}, {"す", "さ", "し", "せ", "そ", "して", "した"}, {"つ", "た", "ち", "て", "と", "って", "った"}, {"ぬ", "な", "に", "ね", "の", "んで", "んだ"},
                        {"ぶ", "ば", "び", "べ", "ぼ", "んで", "んだ"}, {"む", "ま", "み", "め", "も", "んで", "んだ"}, {"る", "ら", "り", "れ", "ろ", "って", "った"}, {"う", "わ", "い", "え", "お", "って", "った"}};
const Row& row(V base) { for (const Row& r : ROWS) if (ends(base, r.u)) return r; return ROWS[7]; }
S operator+(V a, V b) { S s(a); s += b; return s; }
}  // namespace

Verb verb(V w) {
    if (w.size() > 2 && w[w.size() - 2] == '/') return {S(w.substr(0, w.size() - 2)), w.back()};
    return {S(w), '5'};
}
S bend(const Verb& v, Form f) {
    const V b = v.base;
    switch (v.kind) {
        case '1': {
            const V r = cut(b);
            switch (f) { case DICT: return S(b); case PAST: return r + "た"; case TE: return r + "て"; case NEG: return r + "ない"; case NEGPAST: return r + "なかった"; case WILL: return r + "よう"; case DO: return ends(b, "くれる") ? S(r) : r + "ろ"; case IF: return r + "たら"; case STEM: return S(r); }
            break;
        }
        case 's': {                                                                     // ...する
            const V r = cut(b, 6);
            switch (f) { case DICT: return S(b); case PAST: return r + "した"; case TE: return r + "して"; case NEG: return r + "しない"; case NEGPAST: return r + "しなかった"; case WILL: return r + "しよう"; case DO: return r + "しろ"; case IF: return r + "したら"; case STEM: return r + "し"; }
            break;
        }
        case 'k': {                                                                     // ...来る
            const V r = cut(b, 6);
            switch (f) { case DICT: return r + "くる"; case PAST: return r + "きた"; case TE: return r + "きて"; case NEG: return r + "こない"; case NEGPAST: return r + "こなかった"; case WILL: return r + "こよう"; case DO: return r + "こい"; case IF: return r + "きたら"; case STEM: return r + "き"; }
            break;
        }
        case 'i': {                                                                     // ...い
            const V r = b == "いい" ? V("よ") : cut(b);
            switch (f) { case DICT: return S(b); case PAST: return r + "かった"; case TE: return r + "くて"; case NEG: return r + "くない"; case NEGPAST: return r + "くなかった"; case IF: return r + "かったら"; default: return r + "く"; }
        }
        case 'n':
            switch (f) { case DICT: return b + "だ"; case PAST: return b + "だった"; case TE: return b + "で"; case NEG: return b + "じゃない"; case NEGPAST: return b + "じゃなかった"; case IF: return b + "だったら"; default: return S(b); }
        case 'm':
            switch (f) { case DICT: return b + "ます"; case PAST: return b + "ました"; case TE: return b + "まして"; case NEG: return b + "ません"; case NEGPAST: return b + "ませんでした"; case WILL: return b + "ましょう"; case IF: return b + "ましたら"; case DO: return b + "なさい"; default: return S(b); }
        default: {
            if (b == "ある") switch (f) { case NEG: return "ない"; case NEGPAST: return "なかった"; default: break; }
            const Row& k = row(b);
            const V r = cut(b);
            const bool go = ends(b, "行く") || ends(b, "いく");                          // the one that says いって
            switch (f) { case DICT: return S(b); case PAST: return r + (go ? V("った") : k.ta); case TE: return r + (go ? V("って") : k.te); case NEG: return r + k.a + "ない"; case NEGPAST: return r + k.a + "なかった"; case WILL: return r + k.o + "う"; case DO: return r + k.e;
                         case IF: return r + (go ? V("ったら") : V(S(k.ta) + "ら")); case STEM: return r + k.i; }
        }
    }
    return S(b);
}
Verb passive(const Verb& v) {
    if (v.kind == '1') return {S(cut(v.base)) + "られる", '1'};
    if (v.kind == 's') return {S(cut(v.base, 6)) + "される", '1'};
    if (v.kind == 'k') return {S(cut(v.base, 6)) + "こられる", '1'};
    return {S(cut(v.base)) + S(row(v.base).a) + "れる", '1'};
}
Verb able(const Verb& v) {
    if (v.kind == '1') return {S(cut(v.base)) + "られる", '1'};
    if (v.kind == 's') return {S(cut(v.base, 6)) + "できる", '1'};
    if (v.kind == 'k') return {S(cut(v.base, 6)) + "こられる", '1'};
    return {S(cut(v.base)) + S(row(v.base).e) + "る", '1'};
}
Verb lasting(const Verb& v) { return {bend(v, TE) + "る", '1'}; }
Verb wanting(const Verb& v) { return {bend(v, STEM) + "たい", 'i'}; }
Verb undone(const Verb& v) { const S t = bend(v, TE); return {S(cut(t)) + (ends(t, "で") ? "じゃう" : "ちゃう"), '5'}; }
Verb received(const Verb& v) { return {bend(v, TE) + "もらう", '5'}; }
Verb given(const Verb& v) { return {bend(v, TE) + "くれる", '1'}; }
Verb polite(const Verb& v) { return v.kind == 'i' || v.kind == 'n' || v.kind == 'm' ? v : Verb{bend(v, STEM), 'm'}; }

S plain(const Said& s) { return bend(s.v, s.no ? s.past ? NEGPAST : NEG : s.past ? PAST : DICT); }
namespace {
// Before の, から, らしい a noun behaves differently from a verb.
struct Core { S full, bare; bool noun; };                 // noun: "好きだ" and "好き"
Core core(const Said& s) { const bool noun = s.v.kind == 'n' && !s.past && !s.no; return {plain(s), noun ? s.v.base : plain(s), noun}; }
S courteous(const Said& s) {
    if (s.v.kind == 'n') return s.no ? s.v.base + (s.past ? "じゃありませんでした" : "じゃありません") : s.v.base + (s.past ? "でした" : "です");
    if (s.v.kind == 'i') return plain(s) + "です";
    return plain({polite(s.v), s.past, s.no});
}
template <size_t N> S one(const std::array<V, N>& k, uint32_t dice) { return S(k[dice % N]); }
}  // namespace

S close(const Said& s, Turn t, Way w, uint32_t d) {
    const Core c = core(s);
    const V na = c.noun ? "な" : "", da = c.noun ? "だ" : "";
    d = (d ^ d >> 13) * 2654435761u >> 8;
    const auto end = [&](auto k) { return c.bare + one(k, d); };
    using A3 = std::array<V, 3>;
    using A4 = std::array<V, 4>;
    switch (t) {
        case TELL: case SURE: {
            if (w == GENTLE) return d % 3 == 0 ? c.bare + S(na) + "んです。" : courteous(s) + (d % 3 == 1 ? "。" : "よ。");
            if (c.noun) return w == CHEEKY ? end(A3{"だぜ。", "なんだよね。", "だもん。"}) : w == WEEPER ? end(A3{"なの……。", "なんだ……。", "だよ……。"}) : w == TOUGH ? end(A3{"だ。", "なんだよ。", "だぜ。"}) : end(A4{"だよ。", "なんだ。", "だ。", "なんだよ。"});
            return w == CHEEKY ? end(A4{"んだぜ。", "んだよね。", "んだってば。", "よ。"}) : w == WEEPER ? end(A3{"の……。", "んだ……。", "よ……。"}) : w == TOUGH ? end(A3{"んだよ。", "ぜ。", "。"}) : end(A4{"んだ。", "よ。", "んだよ。", "。"});
        }
        case HEARD:
            if (w == GENTLE) return d % 2 ? c.full + "そうです。" : c.bare + "らしいですよ。";
            return w == CHEEKY ? c.bare + (d % 2 ? S(na) + "んだってさ。" : S("らしいぜ。")) : w == WEEPER ? c.bare + (d % 2 ? S(na) + "んだって……。" : S("らしいの……。")) : w == TOUGH ? c.bare + (d % 2 ? S("らしいな。") : S(da) + "って話だ。") : c.bare + (d % 3 == 0 ? S("らしい。") : d % 3 == 1 ? S(na) + "んだって。" : S("らしいよ。"));
        case GUESS:
            if (w == GENTLE) return d % 2 ? c.bare + "かもしれません。" : c.bare + "でしょうね。";
            return w == CHEEKY ? end(A3{"かもね。", "っぽいな。", "んじゃねえの。"}) : w == WEEPER ? end(A3{"かもしれない……。", "のかな……。", "かも……。"}) : w == TOUGH ? end(A3{"だろうな。", "かもな。", "に決まってる。"}) : c.bare + (d % 3 == 0 ? S("かもしれない。") : d % 3 == 1 ? S("だろうな。") : S(da) + "と思う。");
        case ASK:
            if (w == GENTLE) return d % 2 || s.v.kind == 'i' ? c.bare + S(na) + "んですか？" : courteous(s) + "か？";
            return c.bare + (w == CHEEKY ? S(na) + (d % 2 ? "の？" : "わけ？") : w == WEEPER ? S(na) + "の……？" : w == TOUGH ? S(na) + (d % 2 ? "のか。" : "のかよ。") : S(na) + (d % 2 ? "の？" : "のか？"));
        case ORDER: {
            if (s.no) { const S k = bend(s.v, DICT); return w == GENTLE ? bend(s.v, NEG) + "でください。" : w == WEEPER ? bend(s.v, NEG) + "で……。" : w == TOUGH ? k + (d % 2 ? "な。" : "んじゃねえ。") : k + (d % 2 ? "なよ。" : "な。"); }
            const S te = bend(s.v, TE), go = bend(s.v, DO);
            return w == GENTLE ? te + "ください。" : w == WEEPER ? te + "……。" : w == TOUGH ? go + (d % 2 ? "。" : "よ。") : w == CHEEKY ? go + (d % 2 ? "って。" : "よ。") : d % 2 ? go + "。" : te + "くれ。";
        }
        case BEG: {
            const S te = s.no ? bend(s.v, NEG) + "で" : bend(s.v, TE);
            return w == GENTLE ? te + (d % 2 ? "くれませんか。" : "ください、お願いします。") : w == WEEPER ? te + (d % 2 ? "……おねがい……。" : "くれない……？") : w == TOUGH ? te + (d % 2 ? "くれ。" : "くれよ、たのむ。") : w == CHEEKY ? te + (d % 2 ? "くれよ、な？" : "ちょうだい。") : te + (d % 2 ? "くれないか。" : "くれよ、たのむから。");
        }
        case PROPOSE: {
            const S go = bend(s.v, WILL);
            return w == GENTLE ? bend(polite(s.v), NEG) + "か？" : w == WEEPER ? bend(s.v, NEG) + "……？" : w == TOUGH ? go + (d % 2 ? "ぜ。" : "や。") : w == CHEEKY ? go + (d % 2 ? "ぜ。" : "よ、な？") : d % 2 ? go + "。" : bend(s.v, NEG) + "か？";
        }
        case VOW: {
            const S te = bend(s.v, TE), k = plain(s);
            return w == GENTLE ? k + "つもりです。" : w == WEEPER ? k + "って、決めたの……。" : w == TOUGH ? (s.no ? k + "。ぜったいにだ。" : te + "やる。") : w == CHEEKY ? k + "からな、見てろよ。" : d % 2 ? k + "つもりだ。" : k + "って決めたんだ。";
        }
        case MEAN: {                                                             // what it means to do, said quietly and to nobody's face
            const S k = plain(s), go = bend(s.v, WILL);
            return w == GENTLE ? (s.no ? k + "ことにします。" : d % 2 ? bend(polite(s.v), DICT) + "。" : k + "つもりです。") : w == WEEPER ? k + (d % 2 ? "ね……。" : "ことにする……。") : w == TOUGH ? k + (d % 2 ? "。" : "ぞ。") : w == CHEEKY ? k + (d % 2 ? "わ。" : "ことにした。") : s.no ? k + "ことにする。" : d % 2 ? go + "と思う。" : k + "よ。";
        }
        case WISH: {
            const Said k{wanting(s.v), s.past, s.no};
            return w == TOUGH ? plain(k) + (d % 2 ? "もんだな。" : "。") : w == WEEPER ? plain(k) + "な……。" : w == GENTLE ? plain(k) + "です。" : w == CHEEKY ? plain(k) + (d % 2 ? "んだよな。" : "なあ。") : plain(k) + (d % 2 ? "んだ。" : "な。");
        }
        case SORRY: {
            const S te = s.no ? bend(s.v, NEG) + "くて" : bend(s.v, TE);
            return w == GENTLE ? te + "、すみませんでした。" : w == WEEPER ? te + "……ごめんね……。" : w == TOUGH ? te + "、わるかった。" : w == CHEEKY ? te + "、ごめんって。" : te + (d % 2 ? "、ごめん。" : "、わるかった。");
        }
        default: return c.full + "。";
    }
}
S cause(const Said& s, Way w) { const Core c = core(s); return w == GENTLE ? (c.noun ? c.bare + "なので、" : c.full + "ので、") : c.full + (w == TOUGH && c.noun ? "からな、" : "から、"); }
S but(const Said& s, Way w) { return w == GENTLE ? courteous(s) + "けど、" : plain(s) + "けど、"; }
S self(Way w) { return w == WEEPER ? "ぼく" : w == GENTLE ? "わたし" : "おれ"; }
S you(Way w, float like) { return w == WEEPER ? "きみ" : w == GENTLE ? "あなた" : w == TOUGH ? like < -0.25f ? "てめえ" : "おまえ" : w == CHEEKY && like < -0.25f ? "あんた" : "おまえ"; }
S hungry(Way w) { return w == WEEPER || w == GENTLE ? "おなかが" : "腹が"; }
Verb hunger(Way w) { return w == WEEPER || w == GENTLE ? Verb{"すく", '5'} : Verb{"へる", '5'}; }
bool name(S& s, V who) {
    size_t at = S::npos, n = 0;
    for (V he : {V("あいつ"), V("あの方"), V("あの子"), V("あの人"), V("そいつ")}) if (const size_t i = s.find(he); i < at) at = i, n = he.size();
    if (at == S::npos || who.empty()) return false;
    s.replace(at, n, who);
    return true;
}
S count(int n, V unit) {
    static constexpr V TSU[] = {"", "一つ", "二つ", "三つ", "四つ", "五つ", "六つ", "七つ", "八つ", "九つ", "十"};
    if (unit == "つ" && n >= 1 && n <= 10) return S(TSU[n]);
    return std::to_string(n) + S(unit == "つ" ? V("個") : unit);
}
S ago(uint32_t then, uint32_t now) {
    then = std::min(then, now);
    const uint32_t past = now - then;
    const int days = int(now / 1000) - int(then / 1000), hour = int(then % 1000) * 24 / 1000;
    if (past < 14) return "たったいま";
    if (past < 90) return "さっき";
    const V part = hour < 4 ? "夜中" : hour < 10 ? "朝" : hour < 12 ? "昼前" : hour < 15 ? "昼" : hour < 18 ? "夕方" : "夜";
    const int nowHour = int(now % 1000) * 24 / 1000;
    if (days <= 0) return hour < 4 ? S(nowHour < 6 ? "何時間か前" : "夜中") : hour < 10 ? nowHour < 10 ? "何時間か前" : "けさ" : past < 170 ? "何時間か前" : hour < 15 ? "きょうの" + S(part) : S(part);
    if (days == 1) return hour >= 18 || (nowHour < 5 && hour >= 15) ? "ゆうべ" : "きのうの" + S(part);
    if (days == 2) return "おとといの" + S(part);
    if (days < 7) return std::to_string(days) + "日前の" + S(part);
    if (days < 11) return "一週間ほど前";
    if (days < 25) return std::to_string((days + 3) / 7) + "週間前";
    if (days < 360) return days < 45 ? S("ひと月前") : std::to_string((days + 10) / 30) + "か月前";
    return days < 700 ? S("一年前") : S("もう何年も前");
}
}  // namespace phrase
