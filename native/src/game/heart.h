// One heart for each of them. What it feels, about whom, and what it is after are worked out in a single place, and face,
// hands, voice, words and deeds are all read from there: none of them can say anything the others do not know about.
#pragma once
#include "audio/moods.h"
#include "audio/moves.h"
#include "audio/topics.h"
#include "sim/anim.h"
#include "sim/mien.h"
#include "sim/will.h"

namespace heart {
enum class Feel : uint8_t { Calm, Glad, Proud, Tender, Worried, Afraid, Pain, Grief, Angry, Spite, Ashamed, Sorry, Numb, Playful, Curious, Tired, Eager, Count };
constexpr int FEELS = int(Feel::Count);
const char* name(Feel f);
using Mask = uint32_t;
constexpr Mask one(Feel f) { return 1u << int(f); }
template <class... F>
constexpr Mask of(F... f) { return (one(f) | ...); }
constexpr Mask ANY = (1u << FEELS) - 1;

// Which feelings a face, a gesture, a cry, a deed can come out of. ANY: it belongs to the body, not to the heart.
Mask face(Mien m);
Mask hand(Act a);
Mask cry(Voice v);
Mask deed(will::Deed d);                // under which feelings one would begin that
Feel brings(will::Deed d);              // the feeling somebody has who is doing it; Count: whatever he feels anyway
Mask words(Topic t);                    // of a whole subject, before the single sentence is looked at
const moods::Mood& mood(Topic t, int odd);        // ... and of one sentence of it (Clip::odd)
Mask tone(char t);                                          // what one has to feel for words that sound like that (tools/voice/world.py)
Mask words(Move m, int arg);            // of a move in a conversation
const bool* faces(Feel f);              // for every Mien whether it can be worn with that
Act gesture(Feel f, int k);             // the k-th of what the hands do by themselves then
int gestures(Feel f);
Voice voice(Feel f);                    // and what escapes it
Mien look(Feel f, float power);         // the plain face of it
// Two feelings that cannot be in one breast at the same moment.
bool clash(Feel a, Feel b);

struct Heart {
    Feel feel = Feel::Calm;
    float power = 0;                    // 0 .. 1
    std::array<float, FEELS> score{};   // how much there is of each; what is felt is the strongest that holds
    int about = -1;                     // whom it is about; -1 nobody, or the hand
    float held = 0;                     // seconds since it turned
    float look = 0;                     // until it looks round again for whom it has to worry about
    int whom = -1;                      // the one near it who is worst off, among those it cares about ...
    float worry = 0;                    // ... and how much that weighs on it
    int prey = -1;                      // somebody it hates is in trouble
    float glee = 0;
    float tongue = 0;                   // for so long it has been saying what it no longer feels
    float slip = 0;                     // for so long face, hands, words and deed have not agreed (Stage::discord)
    bool allows(Mask m) const { return m & one(feel); }
};

// What deeds are, seen by the one they are done to.
enum class Sort : uint8_t { Own, Help, Harm, Take, Talk, Fun };
Sort sort(will::Deed d);

// ---- what somebody does with a sentence
enum class Speech : uint8_t { Say, Ask, Beg, Offer, Order, Threat, Insult, Mock, Comfort, Moan, News, Boast, Sorry, Thanks, Greet, Bye, Warn, Accuse, Refuse, Yield, Praise, Aside, Count };
enum class Hearer : uint8_t { One, Self, All, Human, Foe };
struct Sense { Speech speech = Speech::Say; Hearer to = Hearer::One; };
Sense sense(Topic t, int odd = 0);
}  // namespace heart
