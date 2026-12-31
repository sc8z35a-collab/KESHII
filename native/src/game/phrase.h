// Puts Japanese together out of what is meant: any verb in any form, any name, place and time, in the way of speaking of whoever says it.
// There is no list of sentences here, and nothing asks whether something has been recorded.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace phrase {
enum Way : uint8_t { PLAIN, CHEEKY, WEEPER, TOUGH, GENTLE };                 // audio::Persona
// A word that bends, as it stands in a dictionary. '5' 歩く, '1' 食べる, 's' 掃除する, 'k' 来る, 'i' 痛い, 'n' 好き (だ), 'm' 歩き (ます)
struct Verb { std::string base; char kind = '5'; };
enum Form : uint8_t { DICT, PAST, TE, NEG, NEGPAST, WILL, DO, IF, STEM };      // 歩く 歩いた 歩いて 歩かない 歩かなかった 歩こう 歩け 歩いたら 歩き
std::string bend(const Verb& v, Form f);
Verb verb(std::string_view word);                                            // "助ける/1"; without a mark it is a '5'
Verb passive(const Verb& v);                                                 // なぐる → なぐられる
Verb able(const Verb& v);                                                    // → なぐれる
Verb lasting(const Verb& v);                                                 // → なぐってる
Verb wanting(const Verb& v);                                                 // → なぐりたい
Verb undone(const Verb& v);                                                  // → なぐっちゃう
Verb received(const Verb& v);                                                // → なぐってもらう
Verb given(const Verb& v);                                                   // → なぐってくれる
Verb polite(const Verb& v);                                                  // → なぐります
// What one does with a statement.
enum Turn : uint8_t { TELL, HEARD, GUESS, ASK, ORDER, BEG, PROPOSE, VOW, WISH, SORRY, SURE, MEAN, TURNS };
struct Said { Verb v; bool past = false, no = false; };
std::string close(const Said& s, Turn t, Way w, uint32_t dice);              // the predicate with its ending, to the full stop
std::string plain(const Said& s);                                            // the same in the middle of a sentence: before とき, のを, って
std::string cause(const Said& s, Way w);                                     // "...から、"
std::string but(const Said& s, Way w);                                       // "...けど、"
std::string self(Way w);
std::string you(Way w, float like);
std::string hungry(Way w);                                                    // "腹がへった" as each of them says it, up to the verb
Verb hunger(Way w);
bool name(std::string& s, std::string_view who);                                // puts his name where "that one" stands; false: nothing stands there
std::string count(int n, std::string_view unit = "つ");                       // 三つ, 五日
std::string ago(uint32_t then, uint32_t now);                                // both in thousandths of a day: さっき, きのうの夜, 三日前
}  // namespace phrase
