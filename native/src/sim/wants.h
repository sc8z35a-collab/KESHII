// What one of them can care about, and what every deed is good for. This is the one place where feelings, needs and character turn into
// reasons to act (REQUIREMENTS 527-566, 583-595): a deed is never wanted for its own sake, but for what it brings about.
//
//   feelings, needs, character, what it knows of the other  ->  how much it cares, about what, about whom  (Wants)
//   deed  ->  what it brings about, what stands against it, how long it takes                               (nature)
//   wishes that last for days are cares, too: about one thing, one place or one person                     (wish.h)
//
// So there is always an answer to "why did it do that": the care that weighed most, and what gave rise to it.
#pragma once
#include "sim/mind.h"

namespace will {
enum Deed : uint8_t;
struct Offer;

enum class Want : uint8_t {
    Fed, Whole, Safe, Rest, Clean, Cover, Warm, Relief,             // the body
    Company, Close, Well, Even, Peace, Mourn, Power,                // the others: not alone; near this one; that one is well; quits; forgiven; the dead; to have somebody in its power
    Standing, Own, Place, Word,                                     // among them: looked up to; what belongs to it; ground of its own; its word kept
    Free, Box, Human,                                               // where life leads
    Know, Fun, Make, Tell, Quiet,                                   // the mind
    Weep, Wrath, Cheer,                                             // what has to come out
    Count
};
constexpr int WANTS = int(Want::Count);
const char* name(Want c);
// Is it about somebody? Then it is only as strong as what it feels for that one.
constexpr bool personal(Want c) { return c == Want::Close || c == Want::Well || c == Want::Even || c == Want::Peace || c == Want::Power; }

// What stands against a deed.
enum class Bar : uint8_t { Scruple, Pity, Fright, Gloom, Heat, Sloth, Awe, Fond, Hate, Manners, Ache, Count };
constexpr int BARS = int(Bar::Count);

struct Nature {
    struct Good { Want care = Want::Count; float some = 0, more = 0; };     // some: in any case; more: times what there is in it (Offer::value)
    float base = 0;
    std::array<Good, 4> good{};
    std::array<float, BARS> bar{};
    float lo = 2, hi = 6;                                           // seconds it is worth while for, once begun
};
const Nature& nature(Deed d);

// How much it cares, just now.
struct Wants {
    std::array<float, WANTS> much{};
    float hurt = 0;                                                 // as far as pain fills its head
    float hot = 0, fear = 0, dead = 0, cold = 0, pain = 0, strain = 0;
    float ease = 1;                                                 // how much room there is in its head for anything it does not have to do
    void look(const mind::Mind& m, const std::array<float, WANTS>& bent);
    float of(Want c, const mind::Mind& m, const Offer& o) const;    // about the one the offer is about
    float bar(Bar b, const mind::Mind& m, const Offer& o) const;
};
// What one of them cares about more than others do: two to four things, by what it is like and what it has been through; the rest less.
void bents(const mind::Mind& m, const std::array<float, WANTS>& grown, std::array<float, WANTS>& out);
}  // namespace will
