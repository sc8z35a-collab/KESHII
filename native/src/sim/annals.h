// Everything an eraser has ever lived through, seen or been told, for a whole life: one line of 24 bytes for each. The short memory
// (Mind::memory) holds what it has on its mind today; this is where that comes from and goes to.
#pragma once
#include <array>
#include <cstdint>
#include <vector>

#include "sim/reason.h"

struct Rng;

namespace mind {

struct Trace {
    enum Src : uint8_t { Own, Saw, Told };
    static constexpr uint8_t DARK = 255;      // place or end unknown
    uint32_t at = 0;                          // thousandths of a day since the first one
    int32_t who = -1, whom = -1, from = -1;   // who did it (-1: the inspector or nobody); to whom; who told it
    uint8_t what = 0;                         // Stim
    int8_t valence = 0;                       // -100..100
    uint8_t weight = 0;                       // how deep it went
    uint8_t place = DARK;                     // site * 32 + the word for the place
    uint8_t src = Own, end = DARK;            // how it ended (says::PastEnd), as far as is known
    uint8_t times = 1, recalls = 0;
    int day() const { return int(at / 1000); }
    bool same(const Trace& o) const { return what == o.what && who == o.who && whom == o.whom; }
};
static_assert(sizeof(Trace) == 24);

// What a life has taught about somebody, summed up so that nobody has to go through all of it at every glance.
struct Regard { int32_t id = -1; float good = 0, bad = 0; uint32_t first = 0, last = 0, n = 0; float balance() const { return (good - bad) / (good + bad + 1.2f); } };

class Annals {
  public:
    static constexpr size_t CAP = 65536;      // 1.5 MB: more than three hundred events on every day of a life
    std::vector<Trace> log;
    std::vector<Regard> regard;
    std::array<std::array<float, 32>, 4> dread{}, home{};      // what happened to it at each place: harm, comfort
    std::array<float, 24> scar{};             // wounds of the soul, by Cue: they close slowly and open again
    uint32_t lived = 0;                       // everything ever noted, also what has been let go since

    // Returns the entry, new or not: what goes on and on is one memory that grows deeper.
    int note(const Trace& t, int cue);
    // What somebody told: only believed, and only as much of it as was said. Returns the entry.
    int learn(const Trace& t, float faith, int cue);
    const Regard* of(int id) const { for (const Regard& r : regard) if (r.id == id) return &r; return nullptr; }
    float history(int id) const { const Regard* r = of(id); return r ? r->balance() : 0; }
    // The strongest reminder: place (or -1), somebody (or -2), a kind of event (or 0). `fresh` makes what was recalled lately less likely.
    int recall(uint32_t now, int place, int who, int what, const Reason& why, float least = 40) const;
    int find(const Trace& t, uint32_t within = 400) const;
    void night(float resilience);
    template <class A> void io(A& a) { a(log)(regard)(dread)(home)(scar)(lived); }

  private:
    void condense();
    void sum(const Trace& t, float k);
};
}  // namespace mind
