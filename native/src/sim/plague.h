// What makes them ill: six germs, the way each of them travels, and the fight inside the body.
#pragma once
#include <array>
#include <cstdint>

#include "core/math.h"

namespace plague {
enum Germ : uint8_t {
    Sniffle,       // in the air, everybody has it once; over in a few days
    Blaze,         // in the air and on the hands; days of high fever
    Spot,          // from skin to skin and out of clothes; spots, itching
    Gripe,         // in dirty food, puddles and what has been vomited
    Rust,          // from blood to blood; slow, and it hardly ever goes away by itself
    Wing,          // brought by flies
    GERMS
};
struct Kind {
    float air, touch, blood, thing, food, fly;     // how easily it passes on each of these ways
    float grow, kill, learn, lasts;                // per day: how fast it multiplies, how hard the defences hit it, how fast they learn; days they remember
    float harm;                                    // how ill it makes at its height
    float cough, sneeze, vomit, itch, heat, limp;  // what it looks like
};
const Kind& kind(int g);
// Wells and Riley: the chance to catch it from a dose is 1 - exp(-dose).
inline float catches(float dose) { return 1 - std::exp(-std::max(dose, 0.f)); }

struct Health {
    std::array<float, GERMS> load{};     // germs in the body, 0..1 of what it can carry
    std::array<float, GERMS> guard{};    // defences that know this one, 0..1
    std::array<float, GERMS> high{};     // days it has been bad
    std::array<float, GERMS> skin{};     // carried about on hands and skin: does no harm there, but gets everywhere
    uint8_t had = 0;                     // which it has been through

    // A dose reaches the inside. True: it has caught it.
    bool expose(int g, float dose, float strength, Rng& rng);
    // days of this fight. strength: 0 starved, cold and frightened .. 1 at its best
    void live(float days, float strength);
    float felt(int g) const;             // 0 nobody would notice .. 1 cannot stand up
    float shed(int g) const;             // how catching it is right now; before it is felt, too
    float sickness() const;
    float peril() const;                 // how close to the end, 0..1
    int worst() const;                   // the one that is felt most; -1: none
    bool any() const;
    float sign(float Kind::*k) const;    // how much of that can be seen
    void wash(float by) { for (float& s : skin) s *= 1 - by; }
    template <class A>
    void io(A& a) { a(load)(guard)(high)(skin)(had); }
};
}  // namespace plague
