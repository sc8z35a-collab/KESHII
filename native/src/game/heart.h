// One heart for each of them. What it feels, about whom, and what it is after are worked out in a single place, and face,
// hands, voice, words and deeds are all read from there: none of them can say anything the others do not know about.
#pragma once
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
// Two feelings that cannot be in one breast at the same moment.
bool clash(Feel a, Feel b);

struct Heart {
    Feel feel = Feel::Calm;
    float power = 0;                    // 0 .. 1
    int about = -1;                     // whom it is about; -1 nobody, or the hand
    float held = 0;                     // seconds since it turned
    float look = 0;                     // until it looks round again for whom it has to worry about
    int whom = -1;                      // the one near it who is worst off, among those it cares about ...
    float worry = 0;                    // ... and how much that weighs on it
    int prey = -1;                      // somebody it hates is in trouble
    float glee = 0;
    bool allows(Mask m) const { return m & one(feel); }
};

// What deeds are, seen by the one they are done to.
enum class Sort : uint8_t { Own, Help, Harm, Take, Talk, Fun };
Sort sort(will::Deed d);

// ---- what somebody does with a sentence
enum class Speech : uint8_t { Say, Ask, Beg, Offer, Order, Threat, Insult, Mock, Comfort, Moan, News, Boast, Sorry, Thanks, Greet, Bye, Warn, Accuse, Refuse, Yield, Praise, Aside, Count };
struct Sense { Speech speech = Speech::Say; bool toOne = true; };     // toOne: it wants an answer from the one it is said to
Sense sense(Topic t);
}  // namespace heart
