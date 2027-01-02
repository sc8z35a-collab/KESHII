// Why it does this and not that. No lots are drawn over what an eraser does, says, shows or feels: every such question is put to its
// Reason, and the answer follows from its character, from what it feels at this moment, and from how it has gone before.
//
//   pause(a,b)  how long: the pace it goes about things with (patience, impulse, age, tiredness, grief, anger, panic)
//   size(a,b)   how much, how hard, how far: the force there is in it (vigour, drama, pride, joy, rage; shame, weakness, exhaustion)
//   builds(x)   something that happens so often in a second: the reasons for it add up, x at a time, until they suffice; then it starts again
//   due(p)      something that is likely to such a degree: it happens as often as that; sooner with one that cannot keep still
//   turn(n)     one of n ways of equal worth: the one it is used to and has not just done
//   lean(k)     how much it likes the thing of that name, 0..1: born with it, and moved by experience
//   range(a,b)  where there is nothing to be weighed (which spot, which angle): somewhere else each time, evenly
//
// Experience: what it felt like a few seconds after it had done a thing one way rather than another stays with that way. What did it good
// becomes a habit, what hurt is dropped.
// A question is known by the function it is asked in, never by its line: moving lines about changes nobody (REQUIREMENTS 585). What is left
// to chance altogether is listed in docs/DESIGN.md: with what gifts one is born, how blood splashes and crumbs scatter, how a thing rings.
#pragma once
#include "core/math.h"
#include <array>
#include <source_location>

class Reason {
  public:
    // The name of a question: file, function and place within its line, worked out by the compiler.
    struct Place {
        uint32_t k;
        consteval Place(std::source_location w) : k(name(w)) {}
        static constexpr uint32_t name(const std::source_location& w) {
            uint32_t h = 2166136261u;
            const char* p = w.file_name();
            for (const char* q = p; *q; q++) if (*q == '/') p = q + 1;
            for (; *p; p++) h = (h ^ uint8_t(*p)) * 16777619u;
            for (const char* q = w.function_name(); *q; q++) h = (h ^ uint8_t(*q)) * 16777619u;
            return mix(h ^ w.column() * 40503u);
        }
    };
    using Loc = std::source_location;
    // How it is with it at this moment, each 0..1 with one half for a middling one on a middling day.
    struct Mood { float pace = 0.5f, force = 0.5f, restless = 0.5f; };
    bool ready() const { return seed_ != 1; }
    void born(uint64_t seed) { seed_ = uint32_t(seed ^ (seed >> 32)) * 2654435761u | 1; }
    void state(const Mood& m, float well, float now);          // well: how it feels about things, -1..1; now: seconds of its life
    const Mood& mood() const { return mood_; }

    float pause(float a, float b, Place w = Loc::current()) const;
    float size(float a, float b, Place w = Loc::current()) const;
    bool builds(float x, Place w = Loc::current()) const;
    bool due(float p, Place w = Loc::current()) const;
    int turn(int n, Place w = Loc::current()) const;
    float range(float a, float b, Place w = Loc::current()) const;
    float normal(Place w = Loc::current()) const;
    vec3 dir(Place w = Loc::current()) const;
    // The same with a name of its own instead of the place in the program.
    float lean(uint32_t k) const;                              // 0..1
    float fresh(uint32_t k) const;                             // 0 just done .. 1 long ago
    void done(uint32_t k) const;
    void learn(uint32_t k, float good) const;                  // it went so well, -1..1
    static constexpr uint32_t mix(uint32_t h) { h ^= h >> 16, h *= 0x7feb352du, h ^= h >> 15, h *= 0x846ca68bu; return h ^ (h >> 16); }

  private:
    struct Cell { uint32_t k = 0; float v = 0, at = -1e9f; uint32_t n = 0; float good = 0; };
    struct Tried { uint32_t k = 0; float at = 0, well = 0; };
    Cell& cell(uint32_t k) const;
    const Cell* known(uint32_t k) const;
    float bent(uint32_t k, float x) const;
    uint32_t seed_ = 1;
    float now_ = 0, well_ = 0;
    Mood mood_;
    mutable std::array<Cell, 512> cells_{};
    mutable std::array<Tried, 6> tried_{};                     // what it has just done one way and not another, and how it felt then
};
