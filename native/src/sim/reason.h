// Why it does this and not that. No lots are drawn over what an eraser does, says, shows or feels: every such question is put to its
// Reason, and the answer follows from what it was born with, what it feels and needs at this moment, and what it has done just before.
//
//   builds(x)   something that happens so often in a second: the reasons for it add up, x at a time, until they suffice; then it starts again
//   due(p)      something that is likely to such a degree: it happens as often as that, and the more it has been put off the sooner
//   taste()     how much it is inclined to this, 0..1: what it was born with, bent by its mood; the same mood gives the same answer
//   turn(n)     one of n ways of equal worth: the one it is most inclined to and has not just used
//   range(a,b)  how long, how far, how much: the inclination too, but never twice the same in a row
//
// The question is recognised by the place in the program where it is asked. What is left to chance altogether is listed in docs/DESIGN.md:
// with what gifts one is born, how blood splashes and crumbs scatter, how a thing rings, and which of several recordings of the same
// words is heard.
#pragma once
#include "core/math.h"
#include <array>
#include <source_location>

class Reason {
  public:
    using Where = std::source_location;
    static constexpr int N = 48;
    bool ready() const { return seed_ != 1; }
    void born(uint64_t seed) { seed_ = uint32_t(seed ^ (seed >> 32)) * 2654435761u | 1; }
    // What there is in it at this moment, each about -1..1; `now` in seconds of its life.
    void state(const float* v, int n, float now);

    bool builds(float x, Where w = Where::current()) const;
    bool due(float p, Where w = Where::current()) const;
    float taste(Where w = Where::current()) const { return lean(key(w)); }
    float taste(int which, Where w = Where::current()) const { return lean(key(w) ^ uint32_t(which + 1) * 0x9E3779B1u); }
    int turn(int n, Where w = Where::current()) const;
    float range(float a, float b, Where w = Where::current()) const;
    float normal(Where w = Where::current()) const;
    vec3 dir(Where w = Where::current()) const;
    // The same with a name of its own instead of the place in the program.
    float lean(uint32_t k) const;                              // 0..1
    float fresh(uint32_t k) const;                             // 0 just done .. 1 long ago
    void done(uint32_t k) const;
    static uint32_t key(const Where& w);

  private:
    struct Cell { uint32_t k = 0; float v = 0, at = -1e9f; uint32_t n = 0; };
    Cell& cell(uint32_t k) const;
    uint32_t seed_ = 1;
    float now_ = 0, inv_ = 0;
    std::array<float, N> s_{};
    mutable std::array<Cell, 512> cells_{};
};
